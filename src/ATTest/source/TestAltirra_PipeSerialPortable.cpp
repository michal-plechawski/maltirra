#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <string>
#include <thread>
#include <vector>

#include <at/atcore/asyncdispatcherimpl.h>
#include <at/atcore/deviceserial.h>
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <vd2/system/time.h>
#include <devicemanager.h>
#include <pipeserial.h>
#include "pipeserialportablepeer.h"

extern const ATDeviceDefinition g_ATDeviceDefPipeSerial;

namespace {
	using namespace std::chrono_literals;

	VDStringW NewPipeName(const wchar_t *prefix = L"ATTestPipe") {
		static std::atomic<uint32> sequence { 0 };
		VDStringW name;
		name.sprintf(L"%ls_%u_%llu_%u", prefix,
			(unsigned)VDGetCurrentProcessId(),
			(unsigned long long)VDGetCurrentTick64(),
			(unsigned)++sequence);
		return name;
	}

	struct Machine {
		VDSignal wake;
		ATAsyncDispatcher dispatcher;
		ATDeviceManager manager;
		vdrefptr<IATDevice> device;
		IATDeviceSerial *serial = nullptr;

		Machine() {
			dispatcher.SetWakeCallback([this] { wake.signal(); });
			manager.Init();
			manager.RegisterService<IATAsyncDispatcher>(&dispatcher);
			manager.AddDeviceDefinition(&g_ATDeviceDefPipeSerial);
		}

		bool Add(const wchar_t *name, bool setName = true, bool setBaud = true, uint32 baud = 31250) {
			ATPropertySet settings;
			if (setName) settings.SetString("pipe_name", name);
			if (setBaud) settings.SetUint32("baud_rate", baud);
			device = manager.AddDevice(&g_ATDeviceDefPipeSerial, settings);
			serial = device ? static_cast<IATDeviceSerial *>(device->AsInterface(IATDeviceSerial::kTypeID)) : nullptr;
			return serial != nullptr;
		}

		~Machine() {
			manager.RemoveAllDevices(true);
			device = nullptr;
			serial = nullptr;
			dispatcher.RunCallbacks();
		}
	};

	template<class Predicate>
	bool WaitFor(Machine& machine, Predicate&& predicate, uint32 timeoutMs = 3000) {
		const uint32 deadline = VDGetCurrentTick() + timeoutMs;
		for (;;) {
			machine.dispatcher.RunCallbacks();
			if (predicate()) return true;
			const uint32 now = VDGetCurrentTick();
			if ((sint32)(deadline - now) <= 0) return false;
			machine.wake.tryWait(std::min<uint32>(deadline - now, 10));
		}
	}

	bool WaitConnected(Machine& machine, bool connected, uint32 timeoutMs = 3000) {
		return WaitFor(machine, [&] {
			VDStringW error;
			return machine.device->GetErrorStatus(0, error) != connected;
		}, timeoutMs);
	}

	bool ReadExact(Machine& machine, const uint8 *expected, size_t size, uint32 baud, bool framing = false, uint32 timeoutMs = 3000) {
		const uint32 deadline = VDGetCurrentTick() + timeoutMs;
		size_t offset = 0;
		while (offset < size) {
			machine.dispatcher.RunCallbacks();
			uint8 byte = 0;
			bool framingError = false;
			if (machine.serial->Read(baud, byte, framingError)) {
				if (byte != expected[offset] || framingError != framing) return false;
				++offset;
				continue;
			}
			const uint32 now = VDGetCurrentTick();
			if ((sint32)(deadline - now) <= 0) return false;
			machine.wake.tryWait(std::min<uint32>(deadline - now, 10));
		}
		uint8 extra = 0;
		bool framingError = false;
		return !machine.serial->Read(baud, extra, framingError);
	}

	bool SendAndRead(Machine& machine, PipeSerialPortable::Peer& peer, const uint8 *bytes, size_t size, uint32 baud = 9600) {
		return peer.Send(bytes, size) && ReadExact(machine, bytes, size, baud);
	}

	bool PeerReads(PipeSerialPortable::Peer& peer, const uint8 *expected, size_t size) {
		std::vector<uint8> received(size);
		return peer.Receive(received.data(), received.size()) &&
			std::equal(received.begin(), received.end(), expected);
	}

	struct ReadReadyReset {
		IATDeviceSerial *serial;
		~ReadReadyReset() { if (serial) serial->SetOnReadReady({}); }
	};
}

bool ATTestAltirraPipeSerialFactorySettings(ATPortableTestContext& context) {
	const VDStringW name = NewPipeName();
	vdrefptr<IATDevice> defaultDevice;
	g_ATDeviceDefPipeSerial.mpFactoryFn(ATPropertySet(), ~defaultDevice);
	AT_PORTABLE_TEST_ASSERT(context, defaultDevice != nullptr);
	AT_PORTABLE_TEST_ASSERT(context, defaultDevice->SetSettings(ATPropertySet()));
	ATPropertySet settings;
	defaultDevice->GetSettings(settings);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(settings.GetString("pipe_name", L""), L"AltirraSerial"));
	AT_PORTABLE_TEST_ASSERT(context, settings.GetUint32("baud_rate", 0) == 31250);
	defaultDevice->Shutdown();

	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.Add(name.c_str(), true, false));
	machine.device->GetSettings(settings);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(settings.GetString("pipe_name", L""), name.c_str()));
	AT_PORTABLE_TEST_ASSERT(context, settings.GetUint32("baud_rate", 0) == 31250);

	AT_PORTABLE_TEST_ASSERT(context, machine.device->SetSettings([&] {
		ATPropertySet p;
		p.SetString("pipe_name", name.c_str());
		p.SetUint32("baud_rate", 0);
		return p;
	}()));
	machine.device->GetSettings(settings);
	AT_PORTABLE_TEST_ASSERT(context, settings.GetUint32("baud_rate", 0) == 1);

	ATPropertySet high;
	high.SetString("pipe_name", name.c_str());
	high.SetUint32("baud_rate", 2000000);
	AT_PORTABLE_TEST_ASSERT(context, machine.device->SetSettings(high));
	machine.device->GetSettings(settings);
	AT_PORTABLE_TEST_ASSERT(context, settings.GetUint32("baud_rate", 0) == 1000000);
	return true;
}

bool ATTestAltirraPipeSerialNameErrors(ATPortableTestContext& context) {
	for (const wchar_t *name : { L".", L"bad/name", L"bad\\name", L"" }) {
		Machine machine;
		AT_PORTABLE_TEST_ASSERT(context, machine.Add(name));
		VDStringW error;
		AT_PORTABLE_TEST_ASSERT(context, machine.device->GetErrorStatus(0, error));
		AT_PORTABLE_TEST_ASSERT(context, !error.empty());
	}
	return true;
}

bool ATTestAltirraPipeSerialRXTXAndFraming(ATPortableTestContext& context) {
	const VDStringW name = NewPipeName();
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.Add(name.c_str(), true, true, 9600));
	PipeSerialPortable::Peer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.Connect(name.c_str()));
	AT_PORTABLE_TEST_ASSERT(context, WaitConnected(machine, true));

	const std::array<uint8, 3> input { 0x00, 0x41, 0xFF };
	AT_PORTABLE_TEST_ASSERT(context, SendAndRead(machine, peer, input.data(), input.size()));
	uint8 byte = 0;
	bool framing = true;
	AT_PORTABLE_TEST_ASSERT(context, !machine.serial->Read(9600, byte, framing) && !framing);

	const uint8 thresholdByte = 0x5C;
	AT_PORTABLE_TEST_ASSERT(context, peer.Send(&thresholdByte, 1));
	uint32 receiveBaud = 0;
	AT_PORTABLE_TEST_ASSERT(context, WaitFor(machine, [&] { return machine.serial->Read(receiveBaud, byte); }));
	AT_PORTABLE_TEST_ASSERT(context, receiveBaud == 9600 && byte == thresholdByte);
	framing = true;
	AT_PORTABLE_TEST_ASSERT(context, peer.Send(&thresholdByte, 1));
	AT_PORTABLE_TEST_ASSERT(context, WaitFor(machine, [&] {
		return machine.serial->Read(10081, byte, framing);
	}));
	AT_PORTABLE_TEST_ASSERT(context, byte == 'U' && framing);

	const std::array<uint8, 3> expected { 0x00, 0x7F, 0xFF };
	machine.serial->Write(9600, expected[0]);
	machine.serial->Write(10080, expected[1]);
	machine.serial->Write(0, expected[2]);
	machine.serial->Write(10081, 0x55);
	AT_PORTABLE_TEST_ASSERT(context, PeerReads(peer, expected.data(), expected.size()));
	uint8 extra = 0;
	AT_PORTABLE_TEST_ASSERT(context, !peer.Receive(&extra, 1, 80));
	return true;
}

bool ATTestAltirraPipeSerialRingWrapAndReadReady(ATPortableTestContext& context) {
	const VDStringW name = NewPipeName();
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.Add(name.c_str(), true, true, 9600));
	PipeSerialPortable::Peer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.Connect(name.c_str()));
	AT_PORTABLE_TEST_ASSERT(context, WaitConnected(machine, true));

	uint32 ready = 0;
	machine.serial->SetOnReadReady([&] { ++ready; });
	ReadReadyReset reset { machine.serial };
	std::array<uint8, 64> tx {};
	for (unsigned batch = 0; batch < 5; ++batch) {
		for (unsigned i = 0; i < tx.size(); ++i)
			tx[i] = (uint8)(batch * 64 + i);
		const uint32 readyBefore = ready;
		AT_PORTABLE_TEST_ASSERT(context, peer.Send(tx.data(), tx.size()));
		AT_PORTABLE_TEST_ASSERT(context, WaitFor(machine, [&] { return ready > readyBefore; }));
		AT_PORTABLE_TEST_ASSERT(context, ReadExact(machine, tx.data(), tx.size(), 9600));
	}

	for (unsigned batch = 0; batch < 5; ++batch) {
		for (unsigned i = 0; i < tx.size(); ++i)
			tx[i] = (uint8)(255 - batch * 64 - i);
		for (uint8 c : tx) machine.serial->Write(9600, c);
		AT_PORTABLE_TEST_ASSERT(context, PeerReads(peer, tx.data(), tx.size()));
	}
	return true;
}

bool ATTestAltirraPipeSerialFlushAndColdReset(ATPortableTestContext& context) {
	const VDStringW name = NewPipeName();
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.Add(name.c_str(), true, true, 9600));
	PipeSerialPortable::Peer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.Connect(name.c_str()));
	AT_PORTABLE_TEST_ASSERT(context, WaitConnected(machine, true));

	uint32 ready = 0;
	machine.serial->SetOnReadReady([&] { ++ready; });
	ReadReadyReset reset { machine.serial };
	const uint8 flushByte = 0x63;
	AT_PORTABLE_TEST_ASSERT(context, peer.Send(&flushByte, 1));
	AT_PORTABLE_TEST_ASSERT(context, WaitFor(machine, [&] { return ready == 1; }));
	machine.serial->FlushBuffers();
	uint32 baud = 0;
	uint8 byte = 0;
	AT_PORTABLE_TEST_ASSERT(context, !machine.serial->Read(baud, byte));

	const uint8 resetByte = 0x74;
	AT_PORTABLE_TEST_ASSERT(context, peer.Send(&resetByte, 1));
	AT_PORTABLE_TEST_ASSERT(context, WaitFor(machine, [&] { return ready == 2; }));
	machine.device->ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, !machine.serial->Read(baud, byte));
	return true;
}

bool ATTestAltirraPipeSerialFullRXBuffer(ATPortableTestContext& context) {
	const VDStringW name = NewPipeName();
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.Add(name.c_str(), true, true, 9600));
	PipeSerialPortable::Peer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.Connect(name.c_str()) && WaitConnected(machine, true));
	std::array<uint8, 256> bytes {};
	for (unsigned i = 0; i < bytes.size(); ++i) bytes[i] = uint8(i ^ 0x5A);
	AT_PORTABLE_TEST_ASSERT(context, peer.Send(bytes.data(), bytes.size()));
	// Let the receiver fill before the emulated program begins consuming.
	WaitFor(machine, [] { return false; }, 50);
	AT_PORTABLE_TEST_ASSERT(context, ReadExact(machine, bytes.data(), bytes.size(), 9600));
	AT_PORTABLE_TEST_ASSERT(context, SendAndRead(machine, peer, bytes.data(), 64));
	return true;
}

bool ATTestAltirraPipeSerialDisconnectReconnectAndRename(ATPortableTestContext& context) {
	const VDStringW firstName = NewPipeName(L"ATTestPipeReconnect");
	const VDStringW secondName = NewPipeName(L"ATTestPipeRenamed");
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.Add(firstName.c_str(), true, true, 9600));
	PipeSerialPortable::Peer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.Connect(firstName.c_str()));
	AT_PORTABLE_TEST_ASSERT(context, WaitConnected(machine, true));
	peer.Close();
	AT_PORTABLE_TEST_ASSERT(context, WaitConnected(machine, false));
	AT_PORTABLE_TEST_ASSERT(context, peer.Connect(firstName.c_str()));
	AT_PORTABLE_TEST_ASSERT(context, WaitConnected(machine, true));

	ATPropertySet settings;
	settings.SetString("pipe_name", secondName.c_str());
	settings.SetUint32("baud_rate", 9600);
	AT_PORTABLE_TEST_ASSERT(context, machine.device->SetSettings(settings));
	AT_PORTABLE_TEST_ASSERT(context, peer.WaitDisconnected());
	AT_PORTABLE_TEST_ASSERT(context, peer.Connect(secondName.c_str()));
	AT_PORTABLE_TEST_ASSERT(context, WaitConnected(machine, true));
	const uint8 bytes[] { 0x12, 0x00, 0xEF };
	AT_PORTABLE_TEST_ASSERT(context, SendAndRead(machine, peer, bytes, sizeof bytes));
	return true;
}

bool ATTestAltirraPipeSerialCallbackRemoval(ATPortableTestContext& context) {
	const VDStringW name = NewPipeName();
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.Add(name.c_str(), true, true, 9600));
	PipeSerialPortable::Peer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.Connect(name.c_str()));
	AT_PORTABLE_TEST_ASSERT(context, WaitConnected(machine, true));
	uint32 callbackCount = 0;
	machine.serial->SetOnReadReady([&] {
		++callbackCount;
		machine.serial->SetOnReadReady({});
	});
	const uint8 byte = 0x5E;
	AT_PORTABLE_TEST_ASSERT(context, peer.Send(&byte, 1));
	AT_PORTABLE_TEST_ASSERT(context, WaitFor(machine, [&] { return callbackCount != 0; }));
	AT_PORTABLE_TEST_ASSERT(context, ReadExact(machine, &byte, 1, 9600));
	AT_PORTABLE_TEST_ASSERT(context, peer.Send(&byte, 1));
	WaitFor(machine, [&] { return false; }, 50);
	AT_PORTABLE_TEST_ASSERT(context, callbackCount == 1);
	return true;
}

bool ATTestAltirraPipeSerialRemoveWithPendingCallback(ATPortableTestContext& context) {
	const VDStringW name = NewPipeName();
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.Add(name.c_str(), true, true, 9600));
	PipeSerialPortable::Peer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.Connect(name.c_str()));
	AT_PORTABLE_TEST_ASSERT(context, WaitConnected(machine, true));
	uint32 callbackCount = 0;
	machine.serial->SetOnReadReady([&] { ++callbackCount; });
	const uint8 byte = 0x37;
	machine.wake.tryWait(0);
	AT_PORTABLE_TEST_ASSERT(context, peer.Send(&byte, 1));
	AT_PORTABLE_TEST_ASSERT(context, machine.wake.tryWait(3000));
	machine.device->Shutdown();
	AT_PORTABLE_TEST_ASSERT(context, peer.WaitDisconnected());
	machine.dispatcher.RunCallbacks();
	AT_PORTABLE_TEST_ASSERT(context, callbackCount == 0);
	return true;
}

bool ATTestAltirraPipeSerialRemoveFromReadReady(ATPortableTestContext& context) {
	const VDStringW name = NewPipeName();
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.Add(name.c_str(), true, true, 9600));
	PipeSerialPortable::Peer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.Connect(name.c_str()));
	AT_PORTABLE_TEST_ASSERT(context, WaitConnected(machine, true));
	IATDevice *removedDevice = machine.device;
	uint32 callbackCount = 0;
	machine.serial->SetOnReadReady([&] {
		++callbackCount;
		machine.manager.RemoveDevice(removedDevice);
		machine.device = nullptr;
		machine.serial = nullptr;
	});
	const uint8 byte = 0x28;
	AT_PORTABLE_TEST_ASSERT(context, peer.Send(&byte, 1));
	AT_PORTABLE_TEST_ASSERT(context, WaitFor(machine, [&] { return callbackCount == 1; }));
	AT_PORTABLE_TEST_ASSERT(context, peer.WaitDisconnected());
	machine.dispatcher.RunCallbacks();
	AT_PORTABLE_TEST_ASSERT(context, callbackCount == 1 && machine.manager.GetDeviceCount() == 0);
	return true;
}
