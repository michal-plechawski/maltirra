// Portable integration tests for the production 1090 PBI video card and bus.

#include <array>
#include <cstring>

#include <at/attest/portabletest.h>
#include <at/atcore/devicepbi.h>
#include <at/atcore/devicevideo.h>
#include <memorymanager.h>
#include "video1090portablefixture.h"

using Video1090Portable::Machine;

bool ATTestAltirraVideo1090Interfaces(ATPortableTestContext& context) {
	Machine m;
	IATDeviceMemMap *memmap = vdpoly_cast<IATDeviceMemMap *>(m.device.get());
	IATDeviceFirmware *firmware = vdpoly_cast<IATDeviceFirmware *>(m.device.get());
	IATDeviceVideoOutput *video = vdpoly_cast<IATDeviceVideoOutput *>(m.device.get());
	IATDevicePBIConnection *pbiConnection = vdpoly_cast<IATDevicePBIConnection *>(m.device.get());
	AT_PORTABLE_TEST_ASSERT(context, memmap && firmware && video && pbiConnection);
	AT_PORTABLE_TEST_ASSERT(context, !std::strcmp(video->GetName(), "1090"));
	ATDeviceInfo info {};
	m.device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef == &g_ATDeviceDef1090);
	uint32 lo = 0, hi = 0;
	AT_PORTABLE_TEST_ASSERT(context, memmap->GetMappedRange(0, lo, hi) && lo == 0xD1FA && hi == 0xD1FF);
	AT_PORTABLE_TEST_ASSERT(context, !memmap->GetMappedRange(1, lo, hi));
	ATPBIDeviceInfo pbiInfo {};
	m.device->GetPBIDeviceInfo(pbiInfo);
	AT_PORTABLE_TEST_ASSERT(context, pbiInfo.mDeviceId == 0x02 && !pbiInfo.mbHasIrq);
	AT_PORTABLE_TEST_ASSERT(context, firmware->GetFirmwareStatus() == ATDeviceFirmwareStatus::OK);
	return true;
}

bool ATTestAltirraVideo1090Firmware(ATPortableTestContext& context) {
	Machine m;
	IATDeviceFirmware *fw = vdpoly_cast<IATDeviceFirmware *>(m.device.get());
	AT_PORTABLE_TEST_ASSERT(context, fw && fw->GetFirmwareStatus() == ATDeviceFirmwareStatus::OK);
	AT_PORTABLE_TEST_ASSERT(context, !m.Reload());
	AT_PORTABLE_TEST_ASSERT(context, m.DebugRead(0xD800) == m.core->mRAM[0xD800]);
	m.Select();
	AT_PORTABLE_TEST_ASSERT(context, m.DebugRead(0xD800) == m.rom[0]);
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD800) == m.rom[0]);
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xDFFF) == m.rom[0x7FF]);
	const uint8 old = m.rom[0];
	m.rom[0] ^= 0x5A;
	AT_PORTABLE_TEST_ASSERT(context, m.Reload());
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD800) == m.rom[0] && m.rom[0] != old);
	AT_PORTABLE_TEST_ASSERT(context, !m.Reload());
	VDRemoveFileEx(m.files.File(L"1090.ROM").c_str());
	fw->ReloadFirmware();
	AT_PORTABLE_TEST_ASSERT(context, fw->GetFirmwareStatus() == ATDeviceFirmwareStatus::Missing);
	Video1090Portable::Bytes invalidROM(2048, 0xFF);
	m.files.Write(L"1090.ROM", invalidROM);
	fw->ReloadFirmware();
	AT_PORTABLE_TEST_ASSERT(context, fw->GetFirmwareStatus() == ATDeviceFirmwareStatus::Invalid);
	return true;
}

bool ATTestAltirraVideo1090PBI(ATPortableTestContext& context) {
	Machine m;
	AT_PORTABLE_TEST_ASSERT(context, m.pbi.GetSelectRegister() == 0);
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD800) != m.rom[0]);
	m.Select();
	AT_PORTABLE_TEST_ASSERT(context, m.pbi.GetSelectRegister() == 2);
	AT_PORTABLE_TEST_ASSERT(context, m.device->IsPBIOverlayActive());
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD800) == m.rom[0]);
	const uint8 romValue = m.Read(0xD800);
	m.Write(0xD800, uint8(romValue ^ 0xFF));
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD800) == romValue);
	m.Select(false);
	AT_PORTABLE_TEST_ASSERT(context, m.pbi.GetSelectRegister() == 0);
	AT_PORTABLE_TEST_ASSERT(context, !m.device->IsPBIOverlayActive());
	AT_PORTABLE_TEST_ASSERT(context, m.device->ReadPBIStatus(0xA5, false) == 0xA5);
	AT_PORTABLE_TEST_ASSERT(context, m.device->ReadPBIStatus(0x5A, true) == 0x5A);
	return true;
}

bool ATTestAltirraVideo1090Registers(ATPortableTestContext& context) {
	Machine m;
	m.Select();
	m.Reg(14, 0x12);
	m.Reg(15, 0x34);
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD1FB) == 0x34);
	m.Write(0xD1FA, 14);
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD1FB) == 0x12);
	m.Write(0xD1FA, 0x2E);
	m.Write(0xD1FB, 0xFF);
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD1FB) == 0x3F); // R14 is a 14-bit address high byte
	m.Write(0xD1FA, 0x2F); // selected register index is five bits wide
	m.Write(0xD1FB, 0xFF);
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD1FB) == 0xFF); // R15 is the address low byte
	AT_PORTABLE_TEST_ASSERT(context, m.device->GetDisplayName()[0] == L'1');
	AT_PORTABLE_TEST_ASSERT(context, m.device->GetActivityCounter() > 0);
	return true;
}

bool ATTestAltirraVideo1090VRAMApertures(ATPortableTestContext& context) {
	Machine m;
	m.Configure();
	for (unsigned bank = 0; bank < 32; ++bank) {
		const uint16 base = uint16(bank * 0x800);
		m.Bank(uint16(base + 0x67)); // D1FC stores only address bits 15:11
		const uint8 value = uint8(0x31 + bank);
		m.VRAM(0x67, value);
		AT_PORTABLE_TEST_ASSERT(context, m.core->mRAM[base + 0x67] == value);
		AT_PORTABLE_TEST_ASSERT(context, m.FrameByte(23, 8) == Video1090Portable::Glyph(value, 0));
	}
	m.Bank(0x4000);
	m.VRAM(0x123, 0xA6);
	AT_PORTABLE_TEST_ASSERT(context, m.core->mRAM[0x4123] == 0xA6);
	m.Bank(0x6000);
	// The old aperture now resolves to base RAM; it cannot change the card VRAM.
	m.Write(0x4123, 0x5C);
	AT_PORTABLE_TEST_ASSERT(context, m.core->mRAM[0x4123] == 0x5C);
	AT_PORTABLE_TEST_ASSERT(context, m.core->mRAM[0x6123] != 0x5C);
	uint8 text = 0;
	AT_PORTABLE_TEST_ASSERT(context, m.device->ReadRawText(&text, 51, 3, 1) == 1);
	AT_PORTABLE_TEST_ASSERT(context, text == Video1090Portable::ATASCII(0xA6));
	m.VRAM(0x123, 0xD7);
	AT_PORTABLE_TEST_ASSERT(context, m.core->mRAM[0x6123] == 0xD7);
	AT_PORTABLE_TEST_ASSERT(context, m.device->ReadRawText(&text, 51, 3, 1) == 1);
	AT_PORTABLE_TEST_ASSERT(context, text == Video1090Portable::ATASCII(0xD7));
	return true;
}

bool ATTestAltirraVideo1090Activity(ATPortableTestContext& context) {
	Machine m;
	AT_PORTABLE_TEST_ASSERT(context, m.video.GetOutputCount() == 1);
	AT_PORTABLE_TEST_ASSERT(context, m.video.CheckForNewlyActiveOutputs() == -1);
	m.Reg(0, 0x71);
	AT_PORTABLE_TEST_ASSERT(context, m.device->GetActivityCounter() > 0);
	AT_PORTABLE_TEST_ASSERT(context, m.video.CheckForNewlyActiveOutputs() == 0);
	AT_PORTABLE_TEST_ASSERT(context, m.video.CheckForNewlyActiveOutputs() == -1);
	return true;
}

namespace {
	void EmitStoreImmediate(std::vector<uint8>& code, uint16 address, uint8 value) {
		code.push_back(0xA9); code.push_back(value); // LDA #value
		code.push_back(0x8D); code.push_back(uint8(address)); code.push_back(uint8(address >> 8)); // STA address
	}
}

bool ATTestAltirraVideo1090CPUFirmware(ATPortableTestContext& context) {
	Machine m;
	std::vector<uint8> code;
	EmitStoreImmediate(code, 0xD1FF, 0x02); // select the 1090 ROM
	EmitStoreImmediate(code, 0xD1FC, 0x40); // bank aperture at $4000
	m.Bank(0x4000);
	EmitStoreImmediate(code, 0x4000, 0x5A); // glyph at VRAM address zero
	EmitStoreImmediate(code, 0xD1FA, 0); EmitStoreImmediate(code, 0xD1FB, 113);
	EmitStoreImmediate(code, 0xD1FA, 1); EmitStoreImmediate(code, 0xD1FB, 80);
	EmitStoreImmediate(code, 0xD1FA, 4); EmitStoreImmediate(code, 0xD1FB, 31);
	EmitStoreImmediate(code, 0xD1FA, 5); EmitStoreImmediate(code, 0xD1FB, 6);
	EmitStoreImmediate(code, 0xD1FA, 6); EmitStoreImmediate(code, 0xD1FB, 24);
	EmitStoreImmediate(code, 0xD1FA, 9); EmitStoreImmediate(code, 0xD1FB, 7);
	const uint16 loop = uint16(0xD800 + code.size());
	code.insert(code.end(), {0x4C, uint8(loop), uint8(loop >> 8)}); // JMP loop
	std::fill(m.rom.begin(), m.rom.end(), 0xEA);
	std::copy(code.begin(), code.end(), m.rom.begin());
	AT_PORTABLE_TEST_ASSERT(context, m.Reload());
	// Start in RAM: select the card ROM, then transfer execution to its program.
	m.core->Load(0x2000, {0xA9, 0x02, 0x8D, 0xFF, 0xD1, 0x4C, 0x00, 0xD8});
	m.core->Prepare(kATCPUMode_6502, 0x2000);
	AT_PORTABLE_TEST_ASSERT(context, m.core->RunCycles(2500));
	AT_PORTABLE_TEST_ASSERT(context, m.core->mRAM[0x4000] == 0x5A);
	AT_PORTABLE_TEST_ASSERT(context, m.FrameByte(0, 0) == Video1090Portable::Glyph(0x5A, 0));
	return true;
}

bool ATTestAltirraVideo1090ResetShutdown(ATPortableTestContext& context) {
	Machine m;
	m.Select();
	m.Bank(0x4000);
	m.VRAM(0x20, 0x77);
	m.Reset();
	AT_PORTABLE_TEST_ASSERT(context, m.pbi.GetSelectRegister() == 0);
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0x4000) == m.core->mRAM[0x4000]);
	m.Stop();
	AT_PORTABLE_TEST_ASSERT(context, m.video.GetOutputCount() == 0);
	AT_PORTABLE_TEST_ASSERT(context, m.pbi.GetSelectRegister() == 0);
	m.Write(0xD1FA, 14);
	m.Write(0xD1FB, 0x42);
	m.Write(0x4000, 0x91);
	AT_PORTABLE_TEST_ASSERT(context, m.core->mRAM[0x4000] == 0x91);
	m.Stop(); // repeated teardown is harmless
	m.device->Shutdown();
	m.device = nullptr;
	m.Write(0xD1FB, 0x42);
	m.Write(0x4000, 0x73);
	AT_PORTABLE_TEST_ASSERT(context, m.core->mRAM[0x4000] == 0x73);
	AT_PORTABLE_TEST_ASSERT(context, m.video.GetOutputCount() == 0);
	return true;
}
