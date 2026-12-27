// Portable contracts for the original networked CSS Multiplexer device.
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <memory>
#include <thread>

#include <at/atcore/asyncdispatcherimpl.h>
#include <at/atcore/devicecart.h>
#include <at/atcore/devicesnapshot.h>
#include <at/atcore/propertyset.h>
#include <at/atcore/timerservice.h>
#include <at/atemulation/via.h>
#include <at/atnetworksockets/nativesockets.h>
#include <at/attest/portabletest.h>
#include <vd2/system/process.h>
#include <vd2/system/strutil.h>
#include <vd2/system/time.h>
#include <devicemanager.h>
#include <memorymanager.h>
#include "modemtcptestpeer.h"
#include "simulatorportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefMultiplexer;

namespace {
	using namespace std::chrono_literals;

	struct MultiplexerMachine {
		ModemTCPPortable::SocketSystemScope sockets;
		std::unique_ptr<ATSimulatorTest::Machine> machine = std::make_unique<ATSimulatorTest::Machine>();
		IATDevice *device = nullptr;

		IATDevice *Add(const ATPropertySet& settings) {
			device = machine->sim->GetDeviceManager()->AddDevice(&g_ATDeviceDefMultiplexer, settings);
			return device;
		}

		void Remove() {
			if (device) {
				machine->sim->GetDeviceManager()->RemoveDevice(device);
				device = nullptr;
			}
		}

		~MultiplexerMachine() { Remove(); }
	};

	struct CCTLUnderlay {
		ATMemoryManager& memory;
		std::array<uint8, 256> bytes;
		ATMemoryLayer *layer;
		explicit CCTLUnderlay(ATMemoryManager& m) : memory(m) {
			bytes.fill(0x6E);
			layer = memory.CreateLayer(kATMemoryPri_Cartridge2 - 1, bytes.data(), 0xD5, 1, false);
			memory.EnableLayer(layer, true);
		}
		~CCTLUnderlay() { memory.DeleteLayer(layer); }
	};

	template<class Predicate>
	bool WaitProductAndPeer(ATSimulator& sim, ModemTCPPortable::NativePeer& peer, Predicate&& predicate, uint32 timeoutMs = 3000) {
		const uint32 deadline = VDGetCurrentTick() + timeoutMs;
		for (;;) {
			sim.OnWake();
			peer.mDispatcher.RunCallbacks();
			if (predicate())
				return true;
			const uint32 now = VDGetCurrentTick();
			if ((sint32)(deadline - now) <= 0)
				return false;
			peer.mSignal.tryWait(std::min<uint32>(deadline - now, 10));
			std::this_thread::sleep_for(1ms);
		}
	}

	bool WaitForPeerRemoteClose(ATSimulator& sim, ModemTCPPortable::NativePeer& peer, uint32 timeoutMs = 3000) {
		return WaitProductAndPeer(sim, peer, [&] {
			return peer.mClientStatus.mbRemoteClosed || peer.mClientStatus.mbClosed || peer.mClientStatus.mError != ATSocketError::None;
		}, timeoutMs) && (peer.mClientStatus.mbRemoteClosed || peer.mClientStatus.mbClosed || peer.mClientStatus.mError != ATSocketError::None);
	}

	vdrefptr<IATListenSocket> MakeMultiplexerTestListener(uint16& port) {
		// Multiplexer clamps to 49151, so reserve a real IPv6 localhost port below that ceiling.
		static uint32 sequence = 0;
		const uint32 first = 10000 + (VDGetCurrentProcessId() * 131U + ++sequence * 127U) % 30000;
		for (uint32 probe = 0; probe < 100; ++probe) {
			const uint16 candidate = uint16(first + probe);
			vdrefptr<IATListenSocket> socket = ATNetListen(ATSocketAddress::CreateLocalhostIPv6(candidate), true);
			if (!socket)
				continue;

			const uint32 deadline = VDGetCurrentTick() + 1000;
			while (!socket->GetLocalAddress().mPort && (sint32)(deadline - VDGetCurrentTick()) > 0)
				std::this_thread::sleep_for(1ms);
			if (socket->GetLocalAddress().mPort != candidate) {
				socket->CloseSocket(true);
				continue;
			}

			port = candidate;
			return socket;
		}

		return nullptr;
	}

	uint16 ReserveMultiplexerTestPort() {
		uint16 port = 0;
		vdrefptr<IATListenSocket> socket = MakeMultiplexerTestListener(port);
		if (!socket)
			return 0;

		socket->CloseSocket(true);
		const uint32 deadline = VDGetCurrentTick() + 1000;
		while (!socket->GetSocketStatus().mbClosed && (sint32)(deadline - VDGetCurrentTick()) > 0)
			std::this_thread::sleep_for(1ms);
		return socket->GetSocketStatus().mbClosed ? port : 0;
	}

	struct WakeReset {
		MultiplexerMachine& machine;
		~WakeReset() { machine.Remove(); machine.machine->sim->SetWakeFunction({}); }
	};

	bool ConnectToProduct(ModemTCPPortable::NativePeer& peer, uint16 port) {
		const uint32 deadline = VDGetCurrentTick() + 3000;
		while ((sint32)(deadline - VDGetCurrentTick()) > 0) {
			if (peer.Connect(ATSocketAddressType::IPv6, port, 250))
				return true;
			std::this_thread::sleep_for(2ms);
		}
		return false;
	}

	bool WaitForProductWake(VDSignal& signal, uint32 timeoutMs = 3000) {
		const uint32 deadline = VDGetCurrentTick() + timeoutMs;
		for (;;) {
			if (signal.tryWait(10))
				return true;
			if ((sint32)(deadline - VDGetCurrentTick()) <= 0)
				return false;
		}
	}
}

bool ATTestDevicesMultiplexerSettings(ATPortableTestContext& context) {
	vdrefptr<IATDevice> device;
	ATPropertySet settings;
	settings.SetInt32("device_id", 0);
	settings.SetInt32("port", 900);
	settings.SetString("host_address", L"127.0.0.1");
	g_ATDeviceDefMultiplexer.mpFactoryFn(settings, ~device);
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);

	ATDeviceInfo info {};
	device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef == &g_ATDeviceDefMultiplexer);
	ATPropertySet actual;
	device->GetSettings(actual);
	AT_PORTABLE_TEST_ASSERT(context, actual.GetInt32("device_id", -1) == 0 && actual.GetInt32("port", 0) == 1024);
	AT_PORTABLE_TEST_ASSERT(context, VDStringW(actual.GetString("host_address", L"")) == L"127.0.0.1");
	VDStringW blurb;
	device->GetSettingsBlurb(blurb);
	AT_PORTABLE_TEST_ASSERT(context, blurb.find(L"client ID 0 connecting to 127.0.0.1:1024") != blurb.npos);

	settings.SetInt32("device_id", 9);
	settings.SetInt32("port", 60000);
	settings.SetString("host_address", L"127.0.0.1");
	settings.SetBool("allow_external", true);
	AT_PORTABLE_TEST_ASSERT(context, device->SetSettings(settings));
	device->GetSettings(actual);
	AT_PORTABLE_TEST_ASSERT(context, actual.GetInt32("device_id", 0) == 1 && actual.GetInt32("port", 0) == 49151);
	AT_PORTABLE_TEST_ASSERT(context, VDStringW(actual.GetString("host_address", L"")) == L"127.0.0.1" && actual.GetInt32("allow_external", 0) != 0);
	blurb.clear();
	device->GetSettingsBlurb(blurb);
	AT_PORTABLE_TEST_ASSERT(context, blurb.find(L"client ID 1 connecting to 127.0.0.1:49151") != blurb.npos);
	// Settings emitted by the device must survive a complete save/reload cycle.
	AT_PORTABLE_TEST_ASSERT(context, device->SetSettings(actual));
	device->GetSettings(actual);
	AT_PORTABLE_TEST_ASSERT(context, actual.GetBool("allow_external", false));
	return true;
}

bool ATTestDevicesMultiplexerRealCCTLVIA(ATPortableTestContext& context) {
	MultiplexerMachine host;
	CCTLUnderlay underlay(*host.machine->sim->GetMemoryManager());
	const uint16 port = ReserveMultiplexerTestPort();
	AT_PORTABLE_TEST_ASSERT(context, port >= 1024);
	ATPropertySet settings;
	settings.SetInt32("device_id", -1);
	settings.SetInt32("port", port);
	AT_PORTABLE_TEST_ASSERT(context, host.Add(settings) != nullptr);

	// Access the mapped $D570-$D57F VIA through the simulator memory manager.
	ATMemoryManager *memory = host.machine->sim->GetMemoryManager();
	memory->WriteByte(0xD573, 0xFF); // DDRA: drive all eight PA bits
	memory->WriteByte(0xD571, 0xA5); // ORA
	AT_PORTABLE_TEST_ASSERT(context, host.machine->sim->DebugReadByte(0xD571) == 0xA5);
	memory->WriteByte(0xD573, 0x00); // make PA inputs
	AT_PORTABLE_TEST_ASSERT(context, host.machine->sim->DebugReadByte(0xD571) == 0xFF);
	memory->WriteByte(0xD573, 0xFF);
	AT_PORTABLE_TEST_ASSERT(context, host.machine->sim->DebugReadByte(0xD571) == 0xA5);
	auto *cart = static_cast<IATDeviceCartridge *>(host.device->AsInterface(IATDeviceCartridge::kTypeID));
	AT_PORTABLE_TEST_ASSERT(context, cart && !cart->IsLeftCartActive());
	AT_PORTABLE_TEST_ASSERT(context, host.machine->sim->DebugReadByte(0xD56F) == 0x6E && host.machine->sim->DebugReadByte(0xD580) == 0x6E);
	memory->WriteByte(0xD568, 0x5C);
	AT_PORTABLE_TEST_ASSERT(context, host.machine->sim->DebugReadByte(0xD568) == 0x5C);
	cart->SetCartEnables(false, false, false);
	AT_PORTABLE_TEST_ASSERT(context, host.machine->sim->DebugReadByte(0xD573) == 0x6E);
	cart->SetCartEnables(false, false, true);
	AT_PORTABLE_TEST_ASSERT(context, host.machine->sim->DebugReadByte(0xD573) == 0xFF);
	host.Remove();
	AT_PORTABLE_TEST_ASSERT(context, host.machine->sim->DebugReadByte(0xD571) == 0x6E && host.machine->sim->DebugReadByte(0xD573) == 0x6E);
	return true;
}

bool ATTestDevicesMultiplexerFullMachine6502(ATPortableTestContext& context) {
	MultiplexerMachine host;
	AT_PORTABLE_TEST_ASSERT(context, host.machine->BootReady());
	auto& sim = *host.machine->sim;
	sim.Suspend();
	CCTLUnderlay underlay(*sim.GetMemoryManager());
	const uint16 port = ReserveMultiplexerTestPort();
	AT_PORTABLE_TEST_ASSERT(context, port != 0);
	ATPropertySet settings;
	settings.SetInt32("device_id", -1);
	settings.SetInt32("port", port);
	AT_PORTABLE_TEST_ASSERT(context, host.Add(settings));
	const uint8 code[] {
		0xA9,0xF0,0x8D,0x73,0xD5,0xA9,0xA5,0x8D,0x71,0xD5,
		0xAD,0x73,0xD5,0x8D,0x00,0x70,0xAD,0x71,0xD5,0x8D,0x01,0x70,
		0xA9,0xA5,0x8D,0x02,0x70,0x4C,0x1B,0x20
	};
	for (uint32 i = 0; i < sizeof code; ++i)
		sim.DebugGlobalWriteByte(0x2000 + i, code[i]);
	auto run = [&] {
		sim.DebugGlobalWriteByte(0x7002, 0);
		sim.DebugGlobalWriteByte(0xD40E, 0);
		sim.GetCPU().WarmReset(); sim.GetCPU().SetS(0xFD); sim.GetCPU().SetP(0x24); sim.GetCPU().SetPC(0x2000); sim.Resume();
		for (unsigned i = 0; i < 10 && sim.DebugReadByte(0x7002) != 0xA5; ++i)
			if (!host.machine->Frames(1)) return false;
		sim.Suspend();
		return sim.DebugReadByte(0x7002) == 0xA5;
	};
	AT_PORTABLE_TEST_ASSERT(context, run() && sim.DebugReadByte(0x7000) == 0xF0 && sim.DebugReadByte(0x7001) == 0xAF);
	host.Remove();
	AT_PORTABLE_TEST_ASSERT(context, run() && sim.DebugReadByte(0x7000) == 0xF0 && sim.DebugReadByte(0x7001) == 0xA5);
	return true;
}

bool ATTestDevicesMultiplexerHostRejectsInvalidSIODeviceId(ATPortableTestContext& context) {
	MultiplexerMachine host;
	const uint16 port = ReserveMultiplexerTestPort();
	AT_PORTABLE_TEST_ASSERT(context, port >= 1024);
	ATPropertySet settings;
	settings.SetInt32("device_id", -1);
	settings.SetInt32("port", port);
	AT_PORTABLE_TEST_ASSERT(context, host.Add(settings) != nullptr);

	ModemTCPPortable::NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, ConnectToProduct(peer, port));
	// Production wire frame: command 0xA0, request id, one-hot SIO device id, 13-byte DCB.
	// Device id 0x03 is invalid; the host drops this connection after the complete DCB arrives.
	static constexpr uint8 invalidSIOCommand[16] {
		0xA0, 0x17, 0x03,
		0x31, 0x52, 0x53, 0x40, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00
	};
	AT_PORTABLE_TEST_ASSERT(context, peer.SendClient(invalidSIOCommand, sizeof invalidSIOCommand));
	AT_PORTABLE_TEST_ASSERT(context, WaitForPeerRemoteClose(*host.machine->sim, peer));
	return true;
}

bool ATTestDevicesMultiplexerRemoveWithPendingSocketCallbacks(ATPortableTestContext& context) {
	// Queue a real network event without dispatching it, remove the device, then drain
	// the production simulator dispatcher. Repeat to exercise the worker/teardown race.
	for (uint32 attempt = 0; attempt < 8; ++attempt) {
		MultiplexerMachine machine;
		const uint16 port = ReserveMultiplexerTestPort();
		AT_PORTABLE_TEST_ASSERT(context, port != 0);
		ATPropertySet settings;
		settings.SetInt32("device_id", -1);
		settings.SetInt32("port", port);
		AT_PORTABLE_TEST_ASSERT(context, machine.Add(settings) != nullptr);

		VDSignal wake;
		std::atomic<uint32> callbackQueued = 0;
		machine.machine->sim->SetWakeFunction([&] { ++callbackQueued; wake.signal(); });
		WakeReset resetWake {machine};
		ModemTCPPortable::NativePeer peer;
		AT_PORTABLE_TEST_ASSERT(context, ConnectToProduct(peer, port));
		AT_PORTABLE_TEST_ASSERT(context, WaitForProductWake(wake));
		AT_PORTABLE_TEST_ASSERT(context, callbackQueued.load() != 0);
		machine.Remove();
		machine.machine->sim->OnWake();
		machine.machine->sim->SetWakeFunction({});

		// Exercise the client-side pending connect/status callback as well.
		uint16 clientPort = 0;
		vdrefptr<IATListenSocket> remote = MakeMultiplexerTestListener(clientPort);
		AT_PORTABLE_TEST_ASSERT(context, remote && clientPort != 0);
		ATPropertySet clientSettings;
		clientSettings.SetInt32("device_id", 2);
		clientSettings.SetInt32("port", clientPort);
		clientSettings.SetString("host_address", L"::1");
		VDSignal clientWake;
		std::atomic<uint32> clientCallbacksQueued = 0;
		machine.machine->sim->SetWakeFunction([&] { ++clientCallbacksQueued; clientWake.signal(); });
		WakeReset resetClientWake {machine};
		AT_PORTABLE_TEST_ASSERT(context, machine.Add(clientSettings) != nullptr);
		AT_PORTABLE_TEST_ASSERT(context, WaitForProductWake(clientWake));
		AT_PORTABLE_TEST_ASSERT(context, clientCallbacksQueued.load() != 0);
		machine.Remove();
		machine.machine->sim->OnWake();
		machine.machine->sim->SetWakeFunction({});
	}
	return true;
}
