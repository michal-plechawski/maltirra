// Isolated contracts for the original networked serial device.

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <memory>
#include <thread>

#include <at/atcore/asyncdispatcherimpl.h>
#include <at/atcore/deviceserial.h>
#include <at/atcore/propertyset.h>
#include <at/atcore/timerservice.h>
#include <at/atnetworksockets/nativesockets.h>
#include <at/attest/portabletest.h>
#include <vd2/system/thread.h>
#include <vd2/system/time.h>
#include <vd2/system/strutil.h>
#include <devicemanager.h>
#include "modemtcptestpeer.h"
#include "debuggerlogportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefNetSerial;
extern ATLogChannel g_ATLCNetSerial;

namespace {
	using namespace std::chrono_literals;

	template<class Predicate>
	bool WaitFor(ATAsyncDispatcher& dispatcher, VDSignal& signal, Predicate&& predicate, uint32 timeoutMs = 3000) {
		const uint32 deadline = VDGetCurrentTick() + timeoutMs;
		for (;;) {
			dispatcher.RunCallbacks();
			if (predicate())
				return true;
			const uint32 now = VDGetCurrentTick();
			if ((sint32)(deadline - now) <= 0)
				return false;
			signal.tryWait(std::min<uint32>(deadline - now, 20));
		}
	}

	struct Machine {
		ModemTCPPortable::SocketSystemScope sockets;
		VDSignal wake;
		ATAsyncDispatcher dispatcher;
		std::unique_ptr<IATTimerService> timer;
		ATDeviceManager manager;
		vdrefptr<IATDevice> device;
		IATDeviceSerial *serial = nullptr;

		Machine() {
			dispatcher.SetWakeCallback([this] { wake.signal(); });
			timer.reset(ATCreateTimerService(dispatcher));
			manager.Init();
			manager.RegisterService<IATAsyncDispatcher>(&dispatcher);
			manager.RegisterService<IATTimerService>(timer.get());
			manager.AddDeviceDefinition(&g_ATDeviceDefNetSerial);
		}

		bool Add(const ATPropertySet& settings) {
			device = manager.AddDevice("netserial", settings);
			serial = device ? static_cast<IATDeviceSerial *>(device->AsInterface(IATDeviceSerial::kTypeID)) : nullptr;
			return serial != nullptr;
		}

		~Machine() {
			manager.RemoveAllDevices(true);
			device = nullptr;
			serial = nullptr;
			timer.reset();
		}
	};

	struct ReadReadyReset {
		IATDeviceSerial *mpSerial;
		~ReadReadyReset() { if (mpSerial) mpSerial->SetOnReadReady({}); }
		void Clear() { if (mpSerial) mpSerial->SetOnReadReady({}); mpSerial = nullptr; }
	};

	struct StatusReset {
		IATDeviceSerial *mpSerial;
		~StatusReset() { if (mpSerial) mpSerial->SetOnStatusChange({}); }
	};

	bool ReadSerialExact(Machine& machine, const uint8 *expected, uint32 len, uint32 baud, bool expectFraming = false, uint32 timeoutMs = 3000) {
		uint32 offset = 0;
		const uint32 deadline = VDGetCurrentTick() + timeoutMs;
		while (offset < len) {
			machine.dispatcher.RunCallbacks();
			uint8 byte = 0;
			bool framing = false;
			if (machine.serial->Read(baud, byte, framing)) {
				if (framing != expectFraming || byte != expected[offset])
					return false;
				++offset;
				continue;
			}
			const uint32 now = VDGetCurrentTick();
			if ((sint32)(deadline - now) <= 0)
				return false;
			machine.wake.tryWait(std::min<uint32>(deadline - now, 10));
		}
		return true;
	}

	bool ReadPeerExact(ModemTCPPortable::NativePeer& peer, bool serverSide, uint8 *dst, uint32 len, uint32 timeoutMs = 3000) {
		uint32 offset = 0;
		const uint32 deadline = VDGetCurrentTick() + timeoutMs;
		while (offset < len) {
			peer.mDispatcher.RunCallbacks();
			const uint32 actual = serverSide
				? peer.ReadServer(dst + offset, len - offset)
				: peer.ReadClient(dst + offset, len - offset);
			offset += actual;
			if (offset == len)
				return true;
			const uint32 now = VDGetCurrentTick();
			if ((sint32)(deadline - now) <= 0)
				return false;
			peer.mSignal.tryWait(std::min<uint32>(deadline - now, 10));
		}
		return true;
	}

	bool PeerHasNoClientData(ModemTCPPortable::NativePeer& peer, uint32 timeoutMs = 80) {
		const uint32 deadline = VDGetCurrentTick() + timeoutMs;
		for (;;) {
			peer.mDispatcher.RunCallbacks();
			uint8 byte = 0;
			if (peer.mpClient->Recv(&byte, 1) > 0)
				return false;
			const ATSocketStatus status = peer.mpClient->GetSocketStatus();
			if (status.mbClosed || status.mbRemoteClosed || status.mError != ATSocketError::None)
				return false;
			const uint32 now = VDGetCurrentTick();
			if ((sint32)(deadline - now) <= 0)
				return true;
			peer.mSignal.tryWait(std::min<uint32>(deadline - now, 5));
		}
	}

	bool ListenSettings(ATPropertySet& settings, uint16 port, uint32 baud = 9600) {
		settings.SetBool("listen", true);
		settings.SetUint32("port", port);
		settings.SetUint32("baud_rate", baud);
		return true;
	}

	bool ConnectToListenDevice(Machine& machine, ModemTCPPortable::NativePeer& peer, uint16 port) {
		// Listener creation is asynchronous and the serial interface does not
		// expose its bound address. Retry only our own pending localhost listener.
		const uint32 deadline = VDGetCurrentTick() + 3000;
		for (;;) {
			machine.dispatcher.RunCallbacks();
			const uint32 now = VDGetCurrentTick();
			if ((sint32)(deadline - now) <= 0)
				return false;
			// Use the full remaining deadline for an in-progress connection. A
			// short timeout followed by a forced close creates a second incoming
			// client while NetSerial may still be processing the first one's close.
			if (peer.Connect(ATSocketAddressType::IPv4, port, deadline - now))
				return true;
			if (peer.mpClient) {
				const auto status = peer.mpClient->GetSocketStatus();
				if (!status.mbClosed && status.mError == ATSocketError::None)
					return false;
			}
			machine.wake.tryWait(5);
		}
	}

	bool WaitForClientClose(ModemTCPPortable::NativePeer& peer, uint32 timeoutMs = 3000) {
		const uint32 deadline = VDGetCurrentTick() + timeoutMs;
		for (;;) {
			peer.mDispatcher.RunCallbacks();
			if (peer.mClientStatus.mbClosed || peer.mClientStatus.mbRemoteClosed || peer.mClientStatus.mError != ATSocketError::None)
				return true;
			const uint32 now = VDGetCurrentTick();
			if ((sint32)(deadline - now) <= 0)
				return false;
			peer.mSignal.tryWait(std::min<uint32>(deadline - now, 20));
		}
	}
}

bool ATTestDevicesNetSerialSettingsAndPortBounds(ATPortableTestContext& context) {
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.sockets.mbInitialized && machine.timer != nullptr);
	ATPropertySet settings;
	ListenSettings(settings, 0, 0);
	AT_PORTABLE_TEST_ASSERT(context, machine.Add(settings));
	ATPropertySet actual;
	machine.device->GetSettings(actual);
	AT_PORTABLE_TEST_ASSERT(context, actual.GetBool("listen", false) && actual.GetUint32("port", 1) == 0 && actual.GetUint32("baud_rate", 0) == 1);
	VDStringW blurb;
	machine.device->GetSettingsBlurb(blurb);
	AT_PORTABLE_TEST_ASSERT(context, blurb.find(L"listen on port 0/tcp at 1 baud") != blurb.npos);
	VDStringW error;
	AT_PORTABLE_TEST_ASSERT(context, machine.device->GetErrorStatus(0, error) && error == L"No incoming connection");
	AT_PORTABLE_TEST_ASSERT(context, machine.device->GetErrorStatus(1, error) && error == L"Cannot bind IPv4 socket");
	AT_PORTABLE_TEST_ASSERT(context, machine.device->GetErrorStatus(2, error) && error == L"Cannot bind IPv6 socket");
	AT_PORTABLE_TEST_ASSERT(context, !machine.device->GetErrorStatus(3, error));

	settings.SetUint32("port", 65536);
	settings.SetUint32("baud_rate", 1000001);
	AT_PORTABLE_TEST_ASSERT(context, machine.device->SetSettings(settings));
	machine.device->GetSettings(actual);
	AT_PORTABLE_TEST_ASSERT(context, actual.GetUint32("port", 0) == 65536 && actual.GetUint32("baud_rate", 0) == 1000000);
	AT_PORTABLE_TEST_ASSERT(context, machine.device->GetErrorStatus(1, error) && error == L"Cannot bind IPv4 socket");
	AT_PORTABLE_TEST_ASSERT(context, machine.device->GetErrorStatus(2, error) && error == L"Cannot bind IPv6 socket");
	return true;
}

bool ATTestDevicesNetSerialLoopbackTransferAndFraming(ATPortableTestContext& context) {
	DebuggerLogPortable::Fixture log;
	const bool previousLogState = g_ATLCNetSerial.IsEnabled();
	struct RestoreLog { bool enabled; ~RestoreLog() { g_ATLCNetSerial.SetEnabled(enabled); } } restore {previousLogState};
	g_ATLCNetSerial.SetEnabled(true);
	for (unsigned attempt = 0; attempt < 32; ++attempt) {
		Machine machine;
		AT_PORTABLE_TEST_ASSERT(context, machine.sockets.mbInitialized);
		const uint16 port = ModemTCPPortable::ReserveLocalPort(ATSocketAddressType::IPv4);
		AT_PORTABLE_TEST_ASSERT(context, port != 0);
		ATPropertySet settings;
		ListenSettings(settings, port);
		AT_PORTABLE_TEST_ASSERT(context, machine.Add(settings));
		ModemTCPPortable::NativePeer peer;
		AT_PORTABLE_TEST_ASSERT(context, ConnectToListenDevice(machine, peer, port));

		uint32 ready = 0;
		uint32 statusChanges = 0;
		machine.serial->SetOnStatusChange([&](const ATDeviceSerialStatus&) { ++statusChanges; });
		StatusReset statusReset {machine.serial};
		machine.serial->SetTerminalState({false, false});
		const ATDeviceSerialStatus initialStatus = machine.serial->GetStatus();
		AT_PORTABLE_TEST_ASSERT(context, !initialStatus.mbCarrierDetect && !initialStatus.mbClearToSend && !initialStatus.mbDataSetReady && !initialStatus.mbHighSpeed && !initialStatus.mbRinging);
		machine.serial->SetOnReadReady([&] { ++ready; });
		ReadReadyReset readyReset {machine.serial};
		static constexpr uint8 inbound[] {0x41, 0x00, 0xFF};
		const uint32 started = VDGetCurrentTick();
		AT_PORTABLE_TEST_ASSERT(context, peer.SendClient(inbound, sizeof inbound));
		const bool notified = WaitFor(machine.dispatcher, machine.wake, [&] { return ready != 0; });
		if (!notified) {
			for (const auto& line : log.secondary)
				std::fprintf(stderr, "NetSerial trace: %s", line.c_str());
			VDStringW error;
			const bool hasError = machine.device->GetErrorStatus(0, error);
			const auto status = peer.mpClient->GetSocketStatus();
			uint32 receivedBaud = 0;
			uint8 receivedByte = 0;
			const bool readable = machine.serial->Read(receivedBaud, receivedByte);
			std::fprintf(stderr, "NetSerial ready timeout: attempt=%u elapsed=%u port=%u clientPort=%u deviceError=%d:%s peerError=%u closed=%d remoteClosed=%d peerReadable=%d serialReadable=%d byte=%02X baud=%u\n",
				attempt, VDGetCurrentTick() - started, unsigned(port), unsigned(peer.ClientLocalAddress().mPort), int(hasError), VDTextWToU8(error.c_str(), -1).c_str(),
				unsigned(status.mError), int(status.mbClosed), int(status.mbRemoteClosed), int(status.mbCanRead), int(readable), unsigned(receivedByte), receivedBaud);
		}
		AT_PORTABLE_TEST_ASSERT(context, notified);
		AT_PORTABLE_TEST_ASSERT(context, ReadSerialExact(machine, inbound, sizeof inbound, 9600));
		machine.dispatcher.RunCallbacks();
		AT_PORTABLE_TEST_ASSERT(context, ready != 0);
		uint32 baud = 0;
		uint8 byte = 0;
		AT_PORTABLE_TEST_ASSERT(context, !machine.serial->Read(baud, byte));

		machine.serial->Write(9600, 0x51);
		uint8 received = 0;
		AT_PORTABLE_TEST_ASSERT(context, ReadPeerExact(peer, false, &received, 1) && received == 0x51);
		machine.serial->Write(10080, 0x52); // exactly five percent: accepted
		AT_PORTABLE_TEST_ASSERT(context, ReadPeerExact(peer, false, &received, 1) && received == 0x52);
		machine.serial->Write(10081, 0x53); // greater than five percent: dropped
		AT_PORTABLE_TEST_ASSERT(context, PeerHasNoClientData(peer));

		static constexpr uint8 badBaud[] {0x61};
		AT_PORTABLE_TEST_ASSERT(context, peer.SendClient(badBaud, sizeof badBaud));
		static constexpr uint8 framingReplacement[] {'U'};
		AT_PORTABLE_TEST_ASSERT(context, ReadSerialExact(machine, framingReplacement, sizeof framingReplacement, 10081, true));
		AT_PORTABLE_TEST_ASSERT(context, statusChanges == 0);
	}
	return true;
}

bool ATTestDevicesNetSerialConnectModeBidirectionalAndBaudZero(ATPortableTestContext& context) {
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.sockets.mbInitialized);
	ModemTCPPortable::NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener(ATSocketAddressType::IPv4));
	const uint16 port = peer.mpListener->GetLocalAddress().mPort;
	AT_PORTABLE_TEST_ASSERT(context, port != 0);
	ATPropertySet settings;
	settings.SetString("connect_addr", L"127.0.0.1");
	settings.SetUint32("port", port);
	settings.SetUint32("baud_rate", 57600);
	AT_PORTABLE_TEST_ASSERT(context, machine.Add(settings));
	AT_PORTABLE_TEST_ASSERT(context, peer.EnsureServer());
	VDStringW error;
	AT_PORTABLE_TEST_ASSERT(context, WaitFor(machine.dispatcher, machine.wake, [&] { return !machine.device->GetErrorStatus(0, error); }));

	static constexpr uint8 fromDevice[] {0xA1,0x00,0xFE};
	for (uint8 byte : fromDevice)
		machine.serial->Write(0, byte); // baud zero bypasses transmit baud filtering
	uint8 received[sizeof fromDevice] {};
	AT_PORTABLE_TEST_ASSERT(context, ReadPeerExact(peer, true, received, sizeof received));
	AT_PORTABLE_TEST_ASSERT(context, std::equal(std::begin(fromDevice), std::end(fromDevice), std::begin(received)));

	uint32 ready = 0;
	machine.serial->SetOnReadReady([&] { ++ready; });
	ReadReadyReset readyReset {machine.serial};
	static constexpr uint8 fromPeer[] {0x31,0x32,0x33};
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(fromPeer, sizeof fromPeer));
	AT_PORTABLE_TEST_ASSERT(context, WaitFor(machine.dispatcher, machine.wake, [&] { return ready != 0; }));
	AT_PORTABLE_TEST_ASSERT(context, ReadSerialExact(machine, fromPeer, sizeof fromPeer, 57600));
	machine.dispatcher.RunCallbacks();
	AT_PORTABLE_TEST_ASSERT(context, ready != 0);
	return true;
}

bool ATTestDevicesNetSerialFlushResetAndShutdownCallbacks(ATPortableTestContext& context) {
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.sockets.mbInitialized);
	const uint16 port = ModemTCPPortable::ReserveLocalPort(ATSocketAddressType::IPv4);
	AT_PORTABLE_TEST_ASSERT(context, port != 0);
	ATPropertySet settings;
	ListenSettings(settings, port);
	AT_PORTABLE_TEST_ASSERT(context, machine.Add(settings));
	ModemTCPPortable::NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, ConnectToListenDevice(machine, peer, port));
	uint32 ready = 0;
	machine.serial->SetOnReadReady([&] { ++ready; });
	ReadReadyReset readyReset {machine.serial};
	static constexpr uint8 bytes[] {0x10,0x20,0x30};
	AT_PORTABLE_TEST_ASSERT(context, peer.SendClient(bytes, sizeof bytes));
	AT_PORTABLE_TEST_ASSERT(context, WaitFor(machine.dispatcher, machine.wake, [&] { return ready != 0; }));
	machine.serial->FlushBuffers();
	uint32 baud = 0;
	uint8 byte = 0;
	AT_PORTABLE_TEST_ASSERT(context, !machine.serial->Read(baud, byte));

	const uint32 readyBeforeReset = ready;
	AT_PORTABLE_TEST_ASSERT(context, peer.SendClient(bytes, sizeof bytes));
	AT_PORTABLE_TEST_ASSERT(context, WaitFor(machine.dispatcher, machine.wake, [&] { return ready > readyBeforeReset; }));
	machine.device->ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, !machine.serial->Read(baud, byte));

	machine.device->Shutdown();
	AT_PORTABLE_TEST_ASSERT(context, WaitForClientClose(peer));
	machine.dispatcher.RunCallbacks();
	const uint32 afterShutdown = ready;
	machine.device->Init();
	const uint16 newPort = ModemTCPPortable::ReserveLocalPort(ATSocketAddressType::IPv4);
	AT_PORTABLE_TEST_ASSERT(context, newPort != 0);
	settings.SetUint32("port", newPort);
	AT_PORTABLE_TEST_ASSERT(context, machine.device->SetSettings(settings));
	VDStringW error;
	AT_PORTABLE_TEST_ASSERT(context, !machine.device->GetErrorStatus(1, error));
	machine.dispatcher.RunCallbacks();
	AT_PORTABLE_TEST_ASSERT(context, ready == afterShutdown);
	ModemTCPPortable::NativePeer reopened;
	AT_PORTABLE_TEST_ASSERT(context, ConnectToListenDevice(machine, reopened, newPort));
	static constexpr uint8 afterReinit[] {0x71,0x72};
	AT_PORTABLE_TEST_ASSERT(context, reopened.SendClient(afterReinit, sizeof afterReinit));
	AT_PORTABLE_TEST_ASSERT(context, ReadSerialExact(machine, afterReinit, sizeof afterReinit, 9600));
	return true;
}

bool ATTestDevicesNetSerialRemovalWithPendingSocketClose(ATPortableTestContext& context) {
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.sockets.mbInitialized);
	const uint16 port = ModemTCPPortable::ReserveLocalPort(ATSocketAddressType::IPv4);
	AT_PORTABLE_TEST_ASSERT(context, port != 0);
	ATPropertySet settings;
	ListenSettings(settings, port);
	AT_PORTABLE_TEST_ASSERT(context, machine.Add(settings));
	ModemTCPPortable::NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, ConnectToListenDevice(machine, peer, port));
	{
		uint32 calls = 0;
		machine.serial->SetOnReadReady([&] { ++calls; });
		ReadReadyReset callbackReset {machine.serial};
		static constexpr uint8 byte = 0x44;
		AT_PORTABLE_TEST_ASSERT(context, peer.SendClient(&byte, 1));
		AT_PORTABLE_TEST_ASSERT(context, WaitFor(machine.dispatcher, machine.wake, [&] { return calls != 0; }));
		AT_PORTABLE_TEST_ASSERT(context, ReadSerialExact(machine, &byte, 1, 9600));
		machine.dispatcher.RunCallbacks();
		AT_PORTABLE_TEST_ASSERT(context, calls != 0);
	}
	// The native socket callback installed by the production device still captures its raw `this`.
	machine.manager.RemoveDevice(machine.device);
	machine.device = nullptr;
	machine.serial = nullptr;
	AT_PORTABLE_TEST_ASSERT(context, WaitForClientClose(peer));
	machine.dispatcher.RunCallbacks();
	AT_PORTABLE_TEST_ASSERT(context, machine.manager.GetDeviceCount() == 0);
	return true;
}
