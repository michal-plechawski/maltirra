#include <at/attest/portabletest.h>
#include "side3portablefixture.h"
#include "simulatorportablefixture.h"
using namespace SIDE3Portable;

bool ATTestAltirraSIDE3FactorySettings(ATPortableTestContext& context) {
	ATPropertySet settings;
	settings.SetUint32("version", 14);
	settings.SetBool("recovery", true);
	settings.SetBool("led_enable", false);
	Machine f(settings);
	ATDeviceInfo info {};
	f.device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef == &g_ATDeviceDefSIDE3);
	ATPropertySet actual;
	f.device->GetSettings(actual);
	AT_PORTABLE_TEST_ASSERT(context, actual.GetUint32("version") == 14 && actual.GetBool("recovery") && !actual.GetBool("led_enable"));
	AT_PORTABLE_TEST_ASSERT(context, f.Reg(2) == 0x14 && !(f.Reg(10) & 0x0F));
	return true;
}

bool ATTestAltirraSIDE3RegisterBanks(ATPortableTestContext& context) {
	Machine f;
	AT_PORTABLE_TEST_ASSERT(context, f.Reg(13) == 'S' && f.Reg(14) == 'S' && f.Reg(15) == 'D');
	AT_PORTABLE_TEST_ASSERT(context, f.Reg(12) & 0x10);
	f.Mode(0);
	AT_PORTABLE_TEST_ASSERT(context, !(f.Reg(12) & 0x10));
	f.Mode(3);
	for (uint8 i = 0; i < 12; ++i) AT_PORTABLE_TEST_ASSERT(context, f.Reg(i) == 0);
	f.Mode(1); f.Reg(10, 0xA5);
	f.Mode(0); AT_PORTABLE_TEST_ASSERT(context, f.Reg(10) != 0xA5);
	f.Mode(1); AT_PORTABLE_TEST_ASSERT(context, f.Reg(10) == 0xA5);
	return true;
}

bool ATTestAltirraSIDE3RAMBanking(ATPortableTestContext& context) {
	Machine f;
	f.RAM();
	f.Reg(6, 2); f.Reg(7, 3);
	f.Write(0x8000, 0x12); f.Write(0xA000, 0x34);
	f.Reg(6, 3); f.Reg(7, 2);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0x8000) == 0x34 && f.Read(0xA000) == 0x12);
	f.Reg(11, 3);
	f.Write(0x8000, 0x56); f.Write(0xA000, 0x78);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0x8000) == 0x34 && f.Read(0xA000) == 0x12);
	return true;
}

bool ATTestAltirraSIDE3RAMAperture(ATPortableTestContext& context) {
	Machine f;
	f.RAM();
	f.Reg(6, 0xFF); f.Reg(13, 0x40);
	AT_PORTABLE_TEST_ASSERT(context, f.Reg(13) == 'R');
	f.Write(0x9507, 0xA9);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xD507) == 0xA9);
	f.Write(0xD507, 0x73);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0x9507) == 0x73);
	f.Reg(11, 4); f.Write(0xD507, 0x18);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0x9507) == 0x73);
	return true;
}

bool ATTestAltirraSIDE3MemoryDMA(ATPortableTestContext& context) {
	Machine f;
	f.RAM();
	for (uint16 i = 0; i < 64; ++i) f.Write(uint16(0x8100 + i), uint8(i + 0x20));
	f.DMA(0x100, 0x300, 64, 0x3F, 0x80);
	f.Tick(128);
	AT_PORTABLE_TEST_ASSERT(context, !(f.Reg(0) & 0x80));
	f.Mode(0);
	for (uint16 i = 0; i < 64; ++i)
		AT_PORTABLE_TEST_ASSERT(context, f.Read(uint16(0x8300 + i)) == uint8(((i + 0x20) & 0x3F) ^ 0x80));
	return true;
}

bool ATTestAltirraSIDE3SDRead(ATPortableTestContext& context) {
	Machine f;
	auto disk = f.Disk();
	AT_PORTABLE_TEST_ASSERT(context, f.StartSD());
	AT_PORTABLE_TEST_ASSERT(context, f.SDCommand(17, 3) == 0 && f.SPI(0xFF) == 0xFE);
	Bytes data(512);
	for (auto& byte : data) byte = f.SPI(0xFF);
	for (size_t i = 0; i < data.size(); ++i)
		AT_PORTABLE_TEST_ASSERT(context, data[i] == uint8(i * 13 + 0x37));
	const uint16 crc = ATComputeCRC16(0, data.data(), data.size());
	const uint8 crcHi = f.SPI(0xFF), crcLo = f.SPI(0xFF);
	AT_PORTABLE_TEST_ASSERT(context, crcHi == uint8(crc >> 8) && crcLo == uint8(crc));
	return true;
}

bool ATTestAltirraSIDE3SDWrite(ATPortableTestContext& context) {
	Machine f;
	auto disk = f.Disk();
	AT_PORTABLE_TEST_ASSERT(context, f.StartSD());
	AT_PORTABLE_TEST_ASSERT(context, f.SDCommand(24, 5) == 0);
	f.SPI(0xFE);
	Bytes expected(512), actual(512);
	for (size_t i = 0; i < expected.size(); ++i) { expected[i] = uint8(i * 7 + 0x4B); f.SPI(expected[i]); }
	f.SPI(0xFF); f.SPI(0xFF);
	AT_PORTABLE_TEST_ASSERT(context, f.SPI(0xFF) == 0xFF && (f.SPI(0xFF) & 0x1F) == 5);
	disk->ReadSectors(actual.data(), 5, 1);
	AT_PORTABLE_TEST_ASSERT(context, actual == expected);
	return true;
}

bool ATTestAltirraSIDE3RTC(ATPortableTestContext& context) {
	Machine f;
	f.RTCSelect(); f.SPI(0x12); f.SPI(0x20); f.SPI(0x42); f.SPI(0x17);
	f.RTCSelect(); f.SPI(0x13); f.SPI(0x20);
	AT_PORTABLE_TEST_ASSERT(context, f.SPI(0) == 0x42 && f.SPI(0) == 0x17);
	f.device->ColdReset();
	f.RTCSelect(); f.SPI(0x13); f.SPI(0x20);
	AT_PORTABLE_TEST_ASSERT(context, f.SPI(0) == 0x42 && f.SPI(0) == 0x17);
	return true;
}

bool ATTestAltirraSIDE3Snapshot(ATPortableTestContext& context) {
	Machine f;
	f.RAM(); f.Reg(6, 5); f.Reg(7, 6);
	f.Write(0x8000, 0x69); f.Write(0xA000, 0x87);
	ATSnapshotContext snapshot;
	auto state = f.device->SaveState(snapshot);
	AT_PORTABLE_TEST_ASSERT(context, state != nullptr);
	state = CartridgeStateRoundTrip(*state);
	f.device->ColdReset();
	f.device->LoadState(state, snapshot);
	AT_PORTABLE_TEST_ASSERT(context, f.Reg(6) == 5 && f.Reg(7) == 6);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0x8000) == 0x69 && f.Read(0xA000) == 0x87);
	return true;
}

bool ATTestAltirraSIDE3CPU(ATPortableTestContext& context) {
	Machine f;
	f.RAM();
	f.core->Load(0x2000, {0xA9, 0x5A, 0x8D, 0x00, 0x80, 0xAD, 0x00, 0xA0, 0x8D, 0x00, 0x60, 0x4C, 0x0B, 0x20});
	f.core->Prepare();
	AT_PORTABLE_TEST_ASSERT(context, f.core->RunCycles(100) && f.core->mRAM[0x6000] == 0x5A);
	return true;
}

bool ATTestAltirraSIDE3EightMegabyteRAM(ATPortableTestContext& context) {
	ATPropertySet settings;
	settings.SetUint32("version", 14);
	Machine f(settings);
	f.RAM();
	f.Reg(11, 0x10); f.Write(0x8000, 0x6C);
	f.Reg(11, 0); AT_PORTABLE_TEST_ASSERT(context, f.Read(0x8000) == 0xFF);
	f.Write(0x8000, 0x1B);
	f.Reg(11, 0x10); AT_PORTABLE_TEST_ASSERT(context, f.Read(0x8000) == 0x6C);
	return true;
}

bool ATTestAltirraSIDE3FlashBanking(ATPortableTestContext& context) {
	Machine f;
	Bytes rom(0x800000, 0xFF);
	for (uint32 bank = 0; bank < 1024; ++bank) { rom[bank * 8192] = uint8(bank); rom[bank * 8192 + 1] = uint8(bank >> 8); }
	f.files.Write(L"side3.rom", rom);
	ATFirmwareInfo info {};
	info.mType = kATFirmwareType_SIDE3; info.mPath = f.files.File(L"side3.rom"); info.mName = L"Generated SIDE3 test firmware";
	f.firmware.AddFirmware(info);
	f.firmware.SetDefaultFirmware(info.mType, ATGetFirmwareIdFromPath(info.mPath.c_str()));
	AT_PORTABLE_TEST_ASSERT(context, f.device->ReloadFirmware() && f.device->GetFirmwareStatus() == ATDeviceFirmwareStatus::OK);
	f.Reg(10, 0x5C); f.Reg(8, 3); f.Reg(9, 7);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0x8000) == 3 && f.Read(0x8001) == 1);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xA000) == 7 && f.Read(0xA001) == 1);
	f.device->SetSDXEnabled(true); f.device->ResetCartBank();
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xA000) == 0xC0 && f.Read(0xA001) == 3);
	return true;
}

bool ATTestAltirraSIDE3SDMultiple(ATPortableTestContext& context) {
	Machine f;
	auto disk = f.Disk();
	AT_PORTABLE_TEST_ASSERT(context, f.StartSD() && f.SDCommand(18, 1022) == 0);
	for (uint32 sector : {1022U, 1023U}) {
		uint8 token = 0xFF;
		for (unsigned wait = 0; wait < 8 && token == 0xFF; ++wait) token = f.SPI(0xFF);
		AT_PORTABLE_TEST_ASSERT(context, token == 0xFE);
		for (size_t i = 0; i < 512; ++i)
			AT_PORTABLE_TEST_ASSERT(context, f.SPI(0xFF) == Machine::Pattern(sector, i));
		f.SPI(0xFF); f.SPI(0xFF);
	}
	return true;
}

bool ATTestAltirraSIDE3SDReadOnly(ATPortableTestContext& context) {
	Machine f;
	auto disk = f.Disk(true);
	AT_PORTABLE_TEST_ASSERT(context, f.StartSD() && (f.Reg(3) & 0x40));
	AT_PORTABLE_TEST_ASSERT(context, f.SDCommand(24, 3) == 0);
	f.SPI(0xFE);
	for (unsigned i = 0; i < 514; ++i) f.SPI(0xFF);
	AT_PORTABLE_TEST_ASSERT(context, f.SPI(0xFF) == 0xFF && (f.SPI(0xFF) & 0x1F) == 0x0D);
	Bytes actual(512); disk->ReadSectors(actual.data(), 3, 1);
	for (size_t i = 0; i < actual.size(); ++i)
		AT_PORTABLE_TEST_ASSERT(context, actual[i] == Machine::Pattern(3, i));
	return true;
}

bool ATTestAltirraSIDE3SDReadDMA(ATPortableTestContext& context) {
	Machine f;
	auto disk = f.Disk();
	f.RAM();
	AT_PORTABLE_TEST_ASSERT(context, f.StartSD());
	AT_PORTABLE_TEST_ASSERT(context, f.SDCommand(17, 3) == 0 && f.SPI(0xFF) == 0xFE);
	f.SPI(0xFF); // preload the first data byte into the shared SPI shifter
	f.DMA(0, 0x400, 512, 0xFF, 0, 0);
	f.Tick(512);
	AT_PORTABLE_TEST_ASSERT(context, !(f.Reg(0) & 0x80));
	f.Mode(0);
	for (uint16 i = 0; i < 512; ++i)
		AT_PORTABLE_TEST_ASSERT(context, f.Read(uint16(0x8400 + i)) == Machine::Pattern(3, i));
	return true;
}

bool ATTestAltirraSIDE3SnapshotDMA(ATPortableTestContext& context) {
	Machine f;
	f.RAM();
	for (uint16 i = 0; i < 256; ++i) f.Write(uint16(0x8100 + i), uint8(i ^ 0xA5));
	f.DMA(0x100, 0x400, 256);
	f.Tick(32);
	ATSnapshotContext snapshot;
	auto state = f.device->SaveState(snapshot);
	state = CartridgeStateRoundTrip(*state);
	f.device->ColdReset(); f.device->LoadState(state, snapshot);
	f.Tick(512);
	AT_PORTABLE_TEST_ASSERT(context, !(f.Reg(0) & 0x80));
	f.Mode(0);
	for (uint16 i = 0; i < 256; ++i)
		AT_PORTABLE_TEST_ASSERT(context, f.Read(uint16(0x8400 + i)) == uint8(i ^ 0xA5));
	return true;
}

bool ATTestAltirraSIDE3RTCProfile(ATPortableTestContext& context) {
	Machine f;
	f.RTCSelect(); f.SPI(0x12); f.SPI(0x20); f.SPI(0x29);
	VDRegistryAppKey profile("SIDE3 portable RTC");
	f.manager.SaveSettings(profile);
	AT_PORTABLE_TEST_ASSERT(context, profile.getBinaryLength("SIDE 3 clock") == sizeof(ATRTCMCP7951XEmulator::NVState));
	f.manager.RemoveDevice(f.device);
	ATRTCMCP7951XEmulator::NVState stored {};
	AT_PORTABLE_TEST_ASSERT(context, f.manager.LoadNVRAM("SIDE 3 clock", &stored, sizeof stored) && stored.mRAM[0x20] == 0x29);
	f.manager.AddDevice(f.device);
	f.RTCSelect(); f.SPI(0x13); f.SPI(0x20);
	AT_PORTABLE_TEST_ASSERT(context, f.SPI(0) == 0x29);
	return true;
}

bool ATTestAltirraSIDE3FullMachine(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	auto& manager = *machine.sim->GetDeviceManager();
	manager.AddDeviceDefinition(&g_ATDeviceDefSIDE3);
	IATDevice *device = manager.AddDevice("side3", {});
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	auto& memory = *machine.sim->GetMemoryManager();
	AT_PORTABLE_TEST_ASSERT(context, memory.ReadByte(0xD5FD) == 'S' && memory.ReadByte(0xD5FF) == 'D');
	memory.WriteByte(0xD5FC, 0); memory.WriteByte(0xD5FB, 0); memory.WriteByte(0xD5FA, 3);
	memory.WriteByte(0x8000, 0xB6);
	AT_PORTABLE_TEST_ASSERT(context, memory.ReadByte(0xA000) == 0xB6);
	manager.RemoveDevice(device);
	AT_PORTABLE_TEST_ASSERT(context, !manager.GetDeviceByTag("side3"));
	return true;
}
