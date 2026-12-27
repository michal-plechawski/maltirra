// Initial portable contracts for the production XEP80 device.
#include <array>
#include <algorithm>
#include <string>
#include <vector>
#include <at/attest/portabletest.h>
#include <at/atcore/device.h>
#include <at/atcore/devicevideo.h>
#include <at/atcore/propertyset.h>
#include <at/atcore/scheduler.h>
#include <devicemanager.h>
#include <pia.h>
#include "simulatorportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefXEP80;

namespace {
IATDevice *AddXEP80(ATDeviceManager& manager, const ATPropertySet& settings = {}) {
	return manager.AddDevice(&g_ATDeviceDefXEP80, settings);
}

void AdvanceXEPClock(ATScheduler *scheduler, uint32 cycles) {
	while (cycles--)
		ATSCHEDULER_ADVANCE(scheduler);
}

void SetXEPTX(ATPIAEmulator& pia, bool portB, bool high) {
	pia.WriteByte(portB ? 1 : 0, high ? 0x10 : 0x00);
}

void SendXEPWord(ATPIAEmulator& pia, ATScheduler *scheduler, uint16 word, bool portB = false) {
	SetXEPTX(pia, portB, false); // start bit
	AdvanceXEPClock(scheduler, 114);
	for (uint32 bit = 0; bit < 9; ++bit) {
		SetXEPTX(pia, portB, (word & (1U << bit)) != 0);
		AdvanceXEPClock(scheduler, 114);
	}
	SetXEPTX(pia, portB, true); // stop bit
	AdvanceXEPClock(scheduler, 228);
}
}

bool ATTestAltirraXEP80FactoryAndSettings(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	ATDeviceManager& manager = *machine.sim->GetDeviceManager();
	manager.AddDeviceDefinition(&g_ATDeviceDefXEP80);
	IATDevice *device = AddXEP80(manager);
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	ATDeviceInfo info {};
	device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef == &g_ATDeviceDefXEP80);
	ATPropertySet settings;
	device->GetSettings(settings);
	AT_PORTABLE_TEST_ASSERT(context, settings.GetUint32("port", 0) == 2);
	settings.SetUint32("port", 4);
	AT_PORTABLE_TEST_ASSERT(context, device->SetSettings(settings));
	device->GetSettings(settings);
	AT_PORTABLE_TEST_ASSERT(context, settings.GetUint32("port", 0) == 4);
	settings.SetUint32("port", 0);
	AT_PORTABLE_TEST_ASSERT(context, device->SetSettings(settings));
	device->GetSettings(settings);
	AT_PORTABLE_TEST_ASSERT(context, settings.GetUint32("port", 0) == 4);
	manager.RemoveDevice(device);

	ATPropertySet initial;
	initial.SetUint32("port", 3);
	device = AddXEP80(manager, initial);
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	device->GetSettings(settings);
	AT_PORTABLE_TEST_ASSERT(context, settings.GetUint32("port", 0) == 3);
	manager.RemoveDevice(device);
	return true;
}

bool ATTestAltirraXEP80VideoOutputResetContract(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	ATDeviceManager& manager = *machine.sim->GetDeviceManager();
	manager.AddDeviceDefinition(&g_ATDeviceDefXEP80);
	IATDevice *device = AddXEP80(manager);
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	auto *video = static_cast<IATDeviceVideoOutput *>(device->AsInterface(IATDeviceVideoOutput::kTypeID));
	AT_PORTABLE_TEST_ASSERT(context, video != nullptr);
	AT_PORTABLE_TEST_ASSERT(context, std::string(video->GetName()) == "xep80" && std::wstring(video->GetDisplayName()) == L"XEP80");
	video->UpdateFrame();
	const VDPixmap& frame = video->GetFrameBuffer();
	AT_PORTABLE_TEST_ASSERT(context, frame.data != nullptr && frame.w == 560 && frame.h == 250 && frame.pitch >= (frame.w + 7) / 8);
	const ATDeviceVideoInfo& initial = video->GetVideoInfo();
	AT_PORTABLE_TEST_ASSERT(context, initial.mbSignalValid && initial.mTextColumns == 80 && initial.mTextRows == 25);
	AT_PORTABLE_TEST_ASSERT(context, initial.mFrameBufferLayoutChangeCount != 0);
	std::array<uint8, 256> text {};
	const int columns = initial.mTextColumns;
	AT_PORTABLE_TEST_ASSERT(context, columns <= int(text.size()));
	AT_PORTABLE_TEST_ASSERT(context, video->ReadRawText(text.data(), 0, 0, columns) == columns);
	AT_PORTABLE_TEST_ASSERT(context, std::all_of(text.begin(), text.begin() + columns, [](uint8 c) { return c == 0x9B; }));

	device->ColdReset();
	video->UpdateFrame();
	const ATDeviceVideoInfo& reset = video->GetVideoInfo();
	AT_PORTABLE_TEST_ASSERT(context, reset.mTextColumns > 0 && reset.mTextRows > 0);
	AT_PORTABLE_TEST_ASSERT(context, video->ReadRawText(text.data(), 0, 0, reset.mTextColumns) == reset.mTextColumns);
	AT_PORTABLE_TEST_ASSERT(context, video->PixelToCaretPos({0, 0}).x == 0);
	AT_PORTABLE_TEST_ASSERT(context, video->CharToPixelRect({0, 0, 1, 1}).right > 0);
	manager.RemoveDevice(device);
	return true;
}

bool ATTestAltirraXEP80PIATextAndReset(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	ATDeviceManager& manager = *machine.sim->GetDeviceManager();
	manager.AddDeviceDefinition(&g_ATDeviceDefXEP80);
	IATDevice *device = AddXEP80(manager);
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	auto *video = static_cast<IATDeviceVideoOutput *>(device->AsInterface(IATDeviceVideoOutput::kTypeID));
	AT_PORTABLE_TEST_ASSERT(context, video != nullptr);
	auto& pia = machine.sim->GetPIA();
	video->UpdateFrame();
	const VDPixmap& initialFrame = video->GetFrameBuffer();
	AT_PORTABLE_TEST_ASSERT(context, initialFrame.data != nullptr && initialFrame.pitch > 0 && initialFrame.h > 0);
	std::vector<uint8> blankFrame(static_cast<const uint8 *>(initialFrame.data), static_cast<const uint8 *>(initialFrame.data) + initialFrame.pitch * initialFrame.h);
	const uint8 control = pia.ReadByte(2) & 0x3F;
	pia.WriteByte(2, uint8(control & ~4));
	pia.WriteByte(0, 0x10); // Port 2 TX is PA4.
	pia.WriteByte(2, uint8(control | 4));
	SetXEPTX(pia, false, true);
	ATScheduler *scheduler = machine.sim->GetScheduler();
	SendXEPWord(pia, scheduler, 'A');
	SendXEPWord(pia, scheduler, 'B');
	std::array<uint8, 2> chars {};
	AT_PORTABLE_TEST_ASSERT(context, video->ReadRawText(chars.data(), 0, 0, 2) == 2);
	AT_PORTABLE_TEST_ASSERT(context, chars[0] == 'A' && chars[1] == 'B');
	video->UpdateFrame();
	const VDPixmap& textFrame = video->GetFrameBuffer();
	AT_PORTABLE_TEST_ASSERT(context, textFrame.data != nullptr && blankFrame.size() == size_t(textFrame.pitch * textFrame.h));
	AT_PORTABLE_TEST_ASSERT(context, !std::equal(blankFrame.begin(), blankFrame.end(), static_cast<const uint8 *>(textFrame.data)));
	AdvanceXEPClock(scheduler, 4000); // wait for the XEP80 cursor reply
	SendXEPWord(pia, scheduler, 0x1C2); // master reset command
	AT_PORTABLE_TEST_ASSERT(context, video->ReadRawText(chars.data(), 0, 0, 2) == 2);
	AT_PORTABLE_TEST_ASSERT(context, chars[0] == 0x9B && chars[1] == 0x9B);
	manager.RemoveDevice(device);
	return true;
}

bool ATTestAltirraXEP80PortFourRouting(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	ATDeviceManager& manager = *machine.sim->GetDeviceManager();
	manager.AddDeviceDefinition(&g_ATDeviceDefXEP80);
	ATPropertySet settings;
	settings.SetUint32("port", 4);
	IATDevice *device = AddXEP80(manager, settings);
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	auto *video = static_cast<IATDeviceVideoOutput *>(device->AsInterface(IATDeviceVideoOutput::kTypeID));
	AT_PORTABLE_TEST_ASSERT(context, video != nullptr);
	auto& pia = machine.sim->GetPIA();
	const uint8 control = pia.ReadByte(3) & 0x3F;
	pia.WriteByte(3, uint8(control & ~4));
	pia.WriteByte(1, 0x10); // Port 4 TX is PB4.
	pia.WriteByte(3, uint8(control | 4));
	SetXEPTX(pia, true, true);
	ATScheduler *scheduler = machine.sim->GetScheduler();
	SendXEPWord(pia, scheduler, 'C'); // Wrong port must not affect XEP80.
	std::array<uint8, 1> text {};
	AT_PORTABLE_TEST_ASSERT(context, video->ReadRawText(text.data(), 0, 0, 1) == 1 && text[0] == 0x9B);
	SendXEPWord(pia, scheduler, 'D', true);
	AT_PORTABLE_TEST_ASSERT(context, video->ReadRawText(text.data(), 0, 0, 1) == 1 && text[0] == 'D');
	manager.RemoveDevice(device);
	return true;
}
