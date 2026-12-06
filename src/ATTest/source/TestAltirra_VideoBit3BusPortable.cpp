// Portable integration tests for the production Bit 3 Full-View 80 bus.

#include <algorithm>
#include <cstring>

#include <at/attest/portabletest.h>
#include <at/atcore/devicevideo.h>
#include "videobit3portablefixture.h"

using VideoBit3Portable::Machine;

bool ATTestAltirraVideoBit3Interfaces(ATPortableTestContext& context) {
	Machine m;
	IATDeviceMemMap *memmap = vdpoly_cast<IATDeviceMemMap *>(m.device.get());
	IATDeviceFirmware *firmware = vdpoly_cast<IATDeviceFirmware *>(m.device.get());
	IATDeviceVideoOutput *video = vdpoly_cast<IATDeviceVideoOutput *>(m.device.get());
	AT_PORTABLE_TEST_ASSERT(context, memmap && firmware && video);
	ATDeviceInfo info {};
	m.device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef == &g_ATDeviceDefBit3FullView);
	uint32 lo = 0, hi = 0;
	AT_PORTABLE_TEST_ASSERT(context, memmap->GetMappedRange(0, lo, hi) && lo == 0xD508 && hi == 0xD508);
	AT_PORTABLE_TEST_ASSERT(context, memmap->GetMappedRange(1, lo, hi) && lo == 0xD580 && hi == 0xD58F);
	AT_PORTABLE_TEST_ASSERT(context, memmap->GetMappedRange(2, lo, hi) && lo == 0xD600 && hi == 0xD6FF);
	AT_PORTABLE_TEST_ASSERT(context, !memmap->GetMappedRange(3, lo, hi));
	AT_PORTABLE_TEST_ASSERT(context, !std::strcmp(video->GetName(), "bit3"));
	AT_PORTABLE_TEST_ASSERT(context, firmware->GetFirmwareStatus() == ATDeviceFirmwareStatus::OK);
	AT_PORTABLE_TEST_ASSERT(context, m.video.GetOutputCount() == 1);
	return true;
}

bool ATTestAltirraVideoBit3Firmware(ATPortableTestContext& context) {
	Machine m;
	IATDeviceFirmware *fw = vdpoly_cast<IATDeviceFirmware *>(m.device.get());
	AT_PORTABLE_TEST_ASSERT(context, fw && fw->GetFirmwareStatus() == ATDeviceFirmwareStatus::OK);
	AT_PORTABLE_TEST_ASSERT(context, !m.Reload());
	const uint8 initial = m.Read(0xD600);
	AT_PORTABLE_TEST_ASSERT(context, initial == m.rom[0]);
	m.rom[0] ^= 0x5A;
	AT_PORTABLE_TEST_ASSERT(context, m.Reload());
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD600) == m.rom[0] && m.rom[0] != initial);
	AT_PORTABLE_TEST_ASSERT(context, !m.Reload());
	VDRemoveFileEx(m.files.File(L"Bit3.ROM").c_str());
	fw->ReloadFirmware();
	AT_PORTABLE_TEST_ASSERT(context, fw->GetFirmwareStatus() == ATDeviceFirmwareStatus::Missing);
	m.SaveROMs();
	VDRemoveFileEx(m.files.File(L"Bit3Charset.ROM").c_str());
	fw->ReloadFirmware();
	AT_PORTABLE_TEST_ASSERT(context, fw->GetFirmwareStatus() == ATDeviceFirmwareStatus::Missing);
	VideoBit3Portable::Bytes invalid(4096, 0xFF);
	m.files.Write(L"Bit3.ROM", invalid);
	fw->ReloadFirmware();
	AT_PORTABLE_TEST_ASSERT(context, fw->GetFirmwareStatus() == ATDeviceFirmwareStatus::Invalid);
	// Restore valid firmware, then independently exercise an invalid charset.
	m.SaveROMs();
	VideoBit3Portable::Bytes invalidCharset(2048, 0xFF);
	m.files.Write(L"Bit3Charset.ROM", invalidCharset);
	fw->ReloadFirmware();
	AT_PORTABLE_TEST_ASSERT(context, fw->GetFirmwareStatus() == ATDeviceFirmwareStatus::Invalid);
	return true;
}

bool ATTestAltirraVideoBit3ROMBanks(ATPortableTestContext& context) {
	Machine m;
	for (unsigned bank = 0; bank < 16; ++bank) {
		const uint8 control = uint8((bank & 7) | ((bank & 8) ? 0x20 : 0));
		m.Control(control);
		for (unsigned byte = 0; byte < 0x100; ++byte) {
			const uint8 expected = m.rom[bank * 0x100 + byte];
			AT_PORTABLE_TEST_ASSERT(context, m.Read(uint16(0xD600 + byte)) == expected);
			AT_PORTABLE_TEST_ASSERT(context, m.DebugRead(uint16(0xD600 + byte)) == expected);
		}
		m.Write(0xD66B, uint8(m.rom[bank * 0x100 + 0x6B] ^ 0xFF));
		AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD66B) == m.rom[bank * 0x100 + 0x6B]);
	}
	return true;
}

bool ATTestAltirraVideoBit3RegistersAndVRAM(ATPortableTestContext& context) {
	Machine m;
	// Register reads use the selected CRTC register; debug reads must leave it and
	// the transparent-access pointer/latch untouched.
	m.Reg(14, 0x12);
	AT_PORTABLE_TEST_ASSERT(context, m.DebugRead(0xD581) == 0x12);
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD581) == 0x12);
	m.Reg(18, 0x3F); m.Reg(19, 0xFE);
	m.Write(0xD585, 0xA6);
	AT_PORTABLE_TEST_ASSERT(context, m.DebugRead(0xD583) == 0xFF);
	AT_PORTABLE_TEST_ASSERT(context, m.DebugRead(0xD583) == 0xFF);
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD581) == 0xFF);
	m.Address(0x3FFF); m.Write(0xD585, 0xA7);
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD581) == 0x00); // 14-bit update address wraps
	// D585 writes current VRAM address, increments modulo 14 bits, and mirrors
	// the physical 2 KiB character RAM into both halves of the device VRAM.
	m.Address(0x07FF); m.Write(0xD585, 0x51);
	AT_PORTABLE_TEST_ASSERT(context, m.DebugRead(0xD583) == 0xFF);
	m.Write(0xD585, 0x52);
	AT_PORTABLE_TEST_ASSERT(context, m.DebugRead(0xD583) == 0xFF);
	m.Address(0); m.Write(0xD580,0x1F);
	AT_PORTABLE_TEST_ASSERT(context, m.DebugRead(0xD583) == 0x52);
	// D583 returns the old prefetch latch, then fetches at the current pointer
	// and increments it. Debug reads do not perform that transition.
	m.Address(0x0010); m.VRAM(0x0010, 0x31); m.VRAM(0x0011, 0x42);
	m.Address(0x0010); m.Write(0xD580, 0x1F);
	AT_PORTABLE_TEST_ASSERT(context, m.DebugRead(0xD583) == 0x31);
	AT_PORTABLE_TEST_ASSERT(context, m.DebugRead(0xD583) == 0x31);
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD583) == 0x31);
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD583) == 0x31);
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD583) == 0x42);
	m.Write(0xD580, 19);
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD581) == 0x13); // pointer advanced to $0013
	return true;
}

bool ATTestAltirraVideoBit3ControlStatus(ATPortableTestContext& context) {
	Machine m;
	const auto& initial = m.device->GetVideoInfo();
	const uint32 changes = initial.mFrameBufferChangeCount;
	AT_PORTABLE_TEST_ASSERT(context, !initial.mbSignalPassThrough);
	m.Control(0x08);
	AT_PORTABLE_TEST_ASSERT(context, m.device->GetVideoInfo().mbSignalPassThrough);
	AT_PORTABLE_TEST_ASSERT(context, m.device->GetVideoInfo().mFrameBufferChangeCount > changes);
	m.Control(0x18);
	AT_PORTABLE_TEST_ASSERT(context, !m.device->GetVideoInfo().mbSignalPassThrough);
	m.Configure();
	AT_PORTABLE_TEST_ASSERT(context, m.device->GetActivityCounter() > 0);
	m.video.ResetActivityCounters();
	AT_PORTABLE_TEST_ASSERT(context, m.video.CheckForNewlyActiveOutputs() == -1);
	m.Reg(2,95);
	AT_PORTABLE_TEST_ASSERT(context, m.video.CheckForNewlyActiveOutputs() == 0 && m.video.CheckForNewlyActiveOutputs() == -1);
	// The configured CRTC frame is 114*262 cycles, with horizontal display
	// ending at cycle 80. Align to blanking so the latch duration is deterministic.
	constexpr uint64 frameCycles = 114 * 262;
	auto align = [&m](uint32 phase) {
		const uint32 current = uint32(m.core->mFastScheduler.GetTick64() % frameCycles);
		const uint32 delta = (phase + frameCycles - current) % frameCycles;
		m.Advance(delta);
	};
	align(100);
	m.Address(0x0020);
	m.Write(0xD585, 0x77);
	uint8 status = m.DebugRead(0xD580);
	AT_PORTABLE_TEST_ASSERT(context, !(status & 0x80));
	m.Advance(7);
	status = m.DebugRead(0xD580);
	AT_PORTABLE_TEST_ASSERT(context, !(status & 0x80));
	m.Advance(1);
	status = m.DebugRead(0xD580);
	AT_PORTABLE_TEST_ASSERT(context, status & 0x40);
	AT_PORTABLE_TEST_ASSERT(context, status & 0x80);

	align(100);
	m.Write(0xD580, 0x1F);
	status = m.DebugRead(0xD580);
	AT_PORTABLE_TEST_ASSERT(context, !(status & 0x80));
	m.Advance(3);
	AT_PORTABLE_TEST_ASSERT(context, !(m.DebugRead(0xD580) & 0x80));
	m.Advance(1);
	AT_PORTABLE_TEST_ASSERT(context, m.DebugRead(0xD580) & 0x80);

	align(240 * 114 - 1);
	status = m.DebugRead(0xD580);
	AT_PORTABLE_TEST_ASSERT(context, !(status & 0x20) && (status & 0x40));
	align(240 * 114);
	AT_PORTABLE_TEST_ASSERT(context, (m.DebugRead(0xD580) & 0x20) && (m.DebugRead(0xD580) & 0x40));
	align(frameCycles - 1);
	AT_PORTABLE_TEST_ASSERT(context, (m.DebugRead(0xD580) & 0x20) && (m.DebugRead(0xD580) & 0x40));
	align(0);
	AT_PORTABLE_TEST_ASSERT(context, !(m.DebugRead(0xD580) & 0x20));
	return true;
}

namespace {
	void EmitStore(std::vector<uint8>& code, uint16 address, uint8 value) {
		code.push_back(0xA9); code.push_back(value);
		code.push_back(0x8D); code.push_back(uint8(address)); code.push_back(uint8(address >> 8));
	}
}

bool ATTestAltirraVideoBit3CPUROM(ATPortableTestContext& context) {
	Machine m;
	std::fill(m.rom.begin(), m.rom.end(), 0xEA);
	std::vector<uint8> bank0;
	EmitStore(bank0, 0xD580, 18); EmitStore(bank0, 0xD581, 0);
	EmitStore(bank0, 0xD580, 19); EmitStore(bank0, 0xD581, 0);
	EmitStore(bank0, 0xD585, 0x5A);
	EmitStore(bank0, 0xD508, 0x01); // switch to bank 1 while executing bank 0
	const unsigned handoff = unsigned(bank0.size());
	AT_PORTABLE_TEST_ASSERT(context, handoff < 0x100);
	std::copy(bank0.begin(), bank0.end(), m.rom.begin());
	std::vector<uint8> bank1;
	// Execution continues at the same aperture offset in the newly selected bank.
	EmitStore(bank1, 0xD580, 19); EmitStore(bank1, 0xD581, 1);
	EmitStore(bank1, 0xD585, 0xA5);
	const uint16 bank1Loop = uint16(0xD600 + handoff + bank1.size());
	bank1.insert(bank1.end(), {0x4C, uint8(bank1Loop), uint8(bank1Loop >> 8)});
	AT_PORTABLE_TEST_ASSERT(context, handoff+bank1.size() <= 0x100);
	std::copy(bank1.begin(), bank1.end(), m.rom.begin() + 0x100 + handoff);
	AT_PORTABLE_TEST_ASSERT(context, m.Reload());
	m.core->Load(0x2000, {0xA9, 0x00, 0x8D, 0x08, 0xD5, 0x4C, 0x00, 0xD6});
	m.core->Prepare(kATCPUMode_6502, 0x2000);
	AT_PORTABLE_TEST_ASSERT(context, m.core->RunCycles(3000));
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD581) == 2);
	auto peekVRAM = [&m](uint16 address) {
		m.Address(address);
		m.Write(0xD580, 0x1F);
		return m.DebugRead(0xD583);
	};
	AT_PORTABLE_TEST_ASSERT(context, peekVRAM(0) == 0x5A);
	AT_PORTABLE_TEST_ASSERT(context, peekVRAM(1) == 0xA5);
	AT_PORTABLE_TEST_ASSERT(context, peekVRAM(2) == 0xFF);
	return true;
}

bool ATTestAltirraVideoBit3ResetShutdown(ATPortableTestContext& context) {
	Machine m;
	m.Control(5);
	m.VRAM(0x20, 0x77);
	m.Reset();
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD600) == m.rom[0]); // reset selected bank to zero
	AT_PORTABLE_TEST_ASSERT(context, m.DebugRead(0xD580) & 0x80);
	m.Address(0x20);
	m.Write(0xD580, 0x1F);
	AT_PORTABLE_TEST_ASSERT(context, m.DebugRead(0xD583) == 0xFF);
	AT_PORTABLE_TEST_ASSERT(context, m.video.GetOutputCount() == 1);
	m.Stop();
	AT_PORTABLE_TEST_ASSERT(context, m.video.GetOutputCount() == 0);
	m.device->Shutdown();
	m.device->Shutdown();
	m.Write(0xD580, 0x14); m.Write(0xD581, 0x22);
	m.Write(0xD600, 0x11);
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD600) == 0x11); // firmware layer unregistered
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD580) == 0x14); // register layer unregistered
	AT_PORTABLE_TEST_ASSERT(context, m.Read(0xD581) == 0x22);
	return true;
}
