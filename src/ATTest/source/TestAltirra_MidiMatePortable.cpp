#include <at/attest/portabletest.h>
#include <deque>
#include <at/atcore/device.h>
#include <at/atcore/deviceimpl.h>
#include <at/atcore/propertyset.h>
#include <at/atcore/deviceparent.h>
#include <at/atcore/deviceserial.h>
#include <at/atcore/devicesio.h>
#include "simulatorportablefixture.h"
#include <devicemanager.h>

extern const ATDeviceDefinition g_ATDeviceDefMidiMate;

namespace {
struct SerialProbe final : ATDeviceT<IATDeviceSerial> {
	void GetDeviceInfo(ATDeviceInfo& info) override {
		static const ATDeviceDefinition definition {"midimate-test-serial", nullptr, L"MidiMate serial test endpoint", nullptr};
		info.mpDef = &definition;
	}
	vdfunction<void()> mOnReadReady;
	uint32 mBaud = 0;
	uint8 mByte = 0;
	unsigned mWrites = 0;
	std::deque<uint8> mInput;
	void SetOnStatusChange(const vdfunction<void(const ATDeviceSerialStatus&)>&) override {}
	void SetTerminalState(const ATDeviceSerialTerminalState&) override {}
	ATDeviceSerialStatus GetStatus() override { return {}; }
	void SetOnReadReady(vdfunction<void()> fn) override { mOnReadReady = std::move(fn); }
	bool Read(uint32, uint8& byte, bool& framingError) override {
		if (mInput.empty()) return false;
		byte = mInput.front(); mInput.pop_front(); framingError = false; return true;
	}
	bool Read(uint32& baud, uint8& byte) override { bool framing = false; baud = 31250; return Read(baud, byte, framing); }
	void Write(uint32 baud, uint8 c) override { mBaud = baud; mByte = c; ++mWrites; }
	void FlushBuffers() override {}
	void Queue(uint8 byte) { mInput.push_back(byte); if (mOnReadReady) mOnReadReady(); }
};

void Advance(ATSimulatorTest::Machine& machine, uint32 cycles) {
	while (cycles--) ATSCHEDULER_ADVANCE(machine.sim->GetScheduler());
}
}

bool ATTestAltirraMidiMateFactoryAndBus(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	auto& manager = *machine.sim->GetDeviceManager();
	manager.AddDeviceDefinition(&g_ATDeviceDefMidiMate);
	IATDevice *device = manager.AddDevice(&g_ATDeviceDefMidiMate, ATPropertySet());
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	ATDeviceInfo info {};
	device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef == &g_ATDeviceDefMidiMate && std::string(info.mpDef->mpTag) == "midimate");
	AT_PORTABLE_TEST_ASSERT(context, device->AsInterface(IATDeviceSIO::kTypeID) && device->AsInterface(IATDeviceRawSIO::kTypeID));
	auto *parent = vdpoly_cast<IATDeviceParent *>(device);
	AT_PORTABLE_TEST_ASSERT(context, parent && parent->GetDeviceBus(0));
	auto *bus = parent->GetDeviceBus(0);
	AT_PORTABLE_TEST_ASSERT(context, std::string(bus->GetBusTag()) == "midiport" && std::wstring(bus->GetBusName()) == L"MIDI I/O port");
	manager.RemoveDevice(device);
	return true;
}

bool ATTestAltirraMidiMateMotorGateAndBaud(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	auto& manager = *machine.sim->GetDeviceManager();
	manager.AddDeviceDefinition(&g_ATDeviceDefMidiMate);
	IATDevice *device = manager.AddDevice(&g_ATDeviceDefMidiMate, ATPropertySet());
	vdrefptr<SerialProbe> child(new SerialProbe);
	vdpoly_cast<IATDeviceParent *>(device)->GetDeviceBus(0)->AddChildDevice(child);
	auto *raw = vdpoly_cast<IATDeviceRawSIO *>(device);
	raw->OnReceiveByte(0xB0, false, 57);
	AT_PORTABLE_TEST_ASSERT(context, child->mWrites == 0);
	raw->OnMotorStateChanged(true);
	raw->OnReceiveByte(0xB0, false, 57);
	AT_PORTABLE_TEST_ASSERT(context, child->mWrites == 1 && child->mByte == 0xB0 && child->mBaud == 31400);
	raw->OnReceiveByte(0x07, false, 0);
	AT_PORTABLE_TEST_ASSERT(context, child->mWrites == 1);
	raw->OnMotorStateChanged(false);
	raw->OnReceiveByte(0x07, false, 57);
	AT_PORTABLE_TEST_ASSERT(context, child->mWrites == 1);
	manager.RemoveDevice(device);
	return true;
}

bool ATTestAltirraMidiMateDetachAndRemoval(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	auto& manager = *machine.sim->GetDeviceManager();
	manager.AddDeviceDefinition(&g_ATDeviceDefMidiMate);
	IATDevice *device = manager.AddDevice(&g_ATDeviceDefMidiMate, ATPropertySet());
	auto *bus = vdpoly_cast<IATDeviceParent *>(device)->GetDeviceBus(0);
	vdrefptr<SerialProbe> first(new SerialProbe), second(new SerialProbe);
	bus->AddChildDevice(first);
	auto *raw = vdpoly_cast<IATDeviceRawSIO *>(device);
	raw->OnMotorStateChanged(true);
	raw->OnReceiveByte(0xC0, false, 57);
	AT_PORTABLE_TEST_ASSERT(context, first->mWrites == 1);
	bus->RemoveChildDevice(first);
	AT_PORTABLE_TEST_ASSERT(context, !first->mOnReadReady);
	bus->AddChildDevice(second);
	raw->OnReceiveByte(0x05, false, 57);
	AT_PORTABLE_TEST_ASSERT(context, second->mWrites == 1 && first->mWrites == 1);
	manager.RemoveDevice(device);
	AT_PORTABLE_TEST_ASSERT(context, !second->mOnReadReady);
	return true;
}

bool ATTestAltirraMidiMateReceiveThroughPokey(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	auto& manager = *machine.sim->GetDeviceManager();
	auto *device = manager.AddDevice(&g_ATDeviceDefMidiMate, {});
	vdrefptr<SerialProbe> child(new SerialProbe);
	vdpoly_cast<IATDeviceParent *>(device)->GetDeviceBus(0)->AddChildDevice(child);
	machine.sim->GetPokey().WriteByte(0x0F, 3); // external serial receive clock
	vdpoly_cast<IATDeviceRawSIO *>(device)->OnMotorStateChanged(true);
	child->Queue(0x37); child->Queue(0x68);
	Advance(machine, 560);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetPokey().ReadByte(0x0D) == 0x37);
	AT_PORTABLE_TEST_ASSERT(context, child->mInput.size() == 1);
	Advance(machine, 600);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetPokey().ReadByte(0x0D) == 0x68 && child->mInput.empty());
	manager.RemoveDevice(device);
	return true;
}

bool ATTestAltirraMidiMateRemovalWithPendingRead(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	auto& manager = *machine.sim->GetDeviceManager();
	auto *device = manager.AddDevice(&g_ATDeviceDefMidiMate, {});
	vdrefptr<SerialProbe> child(new SerialProbe);
	vdpoly_cast<IATDeviceParent *>(device)->GetDeviceBus(0)->AddChildDevice(child);
	child->Queue(0x37);
	manager.RemoveDevice(device);
	AT_PORTABLE_TEST_ASSERT(context, !child->mOnReadReady && child->GetParent() == nullptr);
	Advance(machine, 2000);
	AT_PORTABLE_TEST_ASSERT(context, child->mInput.size() == 1);
	return true;
}

bool ATTestAltirraMidiMateTransmitThroughPokey(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	auto& manager = *machine.sim->GetDeviceManager();
	auto *device = manager.AddDevice(&g_ATDeviceDefMidiMate, {});
	vdrefptr<SerialProbe> child(new SerialProbe);
	vdpoly_cast<IATDeviceParent *>(device)->GetDeviceBus(0)->AddChildDevice(child);
	vdpoly_cast<IATDeviceRawSIO *>(device)->OnMotorStateChanged(true);
	auto& pokey = machine.sim->GetPokey();
	pokey.WriteByte(0x0F, 3);
	pokey.WriteByte(0x0D, 0xC0);
	Advance(machine, 700);
	AT_PORTABLE_TEST_ASSERT(context, child->mWrites == 1 && child->mByte == 0xC0 && child->mBaud == 31400);
	pokey.WriteByte(0x0D, 5);
	Advance(machine, 700);
	AT_PORTABLE_TEST_ASSERT(context, child->mWrites == 2 && child->mByte == 5);
	manager.RemoveDevice(device);
	return true;
}
