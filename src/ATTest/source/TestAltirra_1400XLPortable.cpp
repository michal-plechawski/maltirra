#include <at/attest/portabletest.h>
#include "hardware1400portablefixture.h"
using namespace Hardware1400Portable;

bool ATTestAltirra1400XLInterfaces(ATPortableTestContext& context) {
	Machine f; ATDeviceInfo info {}; f.device->GetDeviceInfo(info);
	const uint32 interfaces[] = {IATDeviceFirmware::kTypeID, IATDeviceMemMap::kTypeID, AT1400XLDevice::kTypeID};
	for (uint32 id : interfaces)
		AT_PORTABLE_TEST_ASSERT(context, f.device->AsInterface(id));
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef == &g_ATDeviceDef1400XL && (info.mpDef->mFlags & kATDeviceDefFlag_Internal));
	AT_PORTABLE_TEST_ASSERT(context, !f.device->AsInterface(0x12345678) && !f.device->AsInterface(IATDevicePBIConnection::kTypeID));
	uint32 lo = 123, hi = 456;
	AT_PORTABLE_TEST_ASSERT(context, !f.device->GetMappedRange(0, lo, hi) && lo == 123 && hi == 456);
	return true;
}
bool ATTestAltirra1400XLSettings(ATPortableTestContext& context) {
	Machine f; ATPropertySet settings; f.device->GetSettings(settings);
	settings.SetBool("telnet", false); settings.SetBool("outbound", false);
	AT_PORTABLE_TEST_ASSERT(context, f.device->SetSettings(settings));
	ATPropertySet actual; f.device->GetSettings(actual);
	AT_PORTABLE_TEST_ASSERT(context, !actual.GetBool("telnet") && !actual.GetBool("outbound"));
	return true;
}
bool ATTestAltirra1400XLFirmwareBanks(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.device->GetFirmwareStatus() == ATDeviceFirmwareStatus::OK);
	for (uint8 selection : {uint8(0x80), uint8(2)}) {
		f.Select(selection); AT_PORTABLE_TEST_ASSERT(context, f.pbi.IsROMOverlayActive());
		for (unsigned a = 0; a < 2048; ++a) {
			const uint8 expected = f.rom[(selection == 2 ? 2048 : 0) + a];
			AT_PORTABLE_TEST_ASSERT(context, f.Read(uint16(0xD800 + a)) == expected && f.Debug(uint16(0xD800 + a)) == expected && f.core->mMemory.AnticReadByte(0xD800 + a) == expected);
		}
	}
	f.Select(0); AT_PORTABLE_TEST_ASSERT(context, !f.pbi.IsROMOverlayActive() && f.Read(0xD803) == 0xE2);
	return true;
}
bool ATTestAltirra1400XLFirmwareReadOnly(ATPortableTestContext& context) {
	Machine f; for (uint8 selection : {uint8(0x80), uint8(2)}) {
		f.Select(selection); const uint8 before = f.Read(0xDA37); f.Write(0xDA37, uint8(~before));
		AT_PORTABLE_TEST_ASSERT(context, f.Read(0xDA37) == before);
	}
	AT_PORTABLE_TEST_ASSERT(context, !f.device->GetWritableFirmwareDesc(0) && !f.device->IsWritableFirmwareDirty(0));
	VDMemoryBufferStream output; f.device->SaveWritableFirmware(0, output);
	AT_PORTABLE_TEST_ASSERT(context, output.GetBuffer().empty()); return true;
}
bool ATTestAltirra1400XLFirmwareMissing(ATPortableTestContext& context) {
	Machine f(false); AT_PORTABLE_TEST_ASSERT(context, f.device->GetFirmwareStatus() == ATDeviceFirmwareStatus::Missing); return true;
}
bool ATTestAltirra1400XLFirmwareReload(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context, !f.Reload());
	f.rom[7] ^= 0xFF; f.rom[2055] ^= 0x5A; AT_PORTABLE_TEST_ASSERT(context, f.Reload());
	f.Select(); AT_PORTABLE_TEST_ASSERT(context, f.Read(0xD807) == f.rom[7]);
	f.Select(2); AT_PORTABLE_TEST_ASSERT(context, f.Read(0xD807) == f.rom[2055] && !f.Reload()); return true;
}
bool ATTestAltirra1400XLFirmwareInvalid(ATPortableTestContext& context) {
	Machine f; for (unsigned index : {3U, 11U}) {
		f.rom[index] ^= 1; f.Reload(); AT_PORTABLE_TEST_ASSERT(context, f.device->GetFirmwareStatus() == ATDeviceFirmwareStatus::Invalid);
		f.rom[index] ^= 1; f.Reload(); AT_PORTABLE_TEST_ASSERT(context, f.device->GetFirmwareStatus() == ATDeviceFirmwareStatus::OK);
	}
	return true;
}
bool ATTestAltirra1400XLFirmwareUnavailable(ATPortableTestContext& context) {
	Machine f; VDRemoveFileEx(f.files.File(L"1400XL.ROM").c_str()); f.device->ReloadFirmware();
	AT_PORTABLE_TEST_ASSERT(context, f.device->GetFirmwareStatus() != ATDeviceFirmwareStatus::OK); return true;
}
bool ATTestAltirra1400XLFirmwareTruncated(ATPortableTestContext& context) {
	Machine f; f.rom.resize(8); f.Reload();
	AT_PORTABLE_TEST_ASSERT(context, f.device->GetFirmwareStatus() == ATDeviceFirmwareStatus::Invalid); return true;
}
bool ATTestAltirra1400XLSelection(ATPortableTestContext& context) {
	Machine f; for (unsigned mask = 0; mask < 256; ++mask) {
		f.Select(uint8(mask)); const bool v = (mask & 0x80) != 0;
		const bool t = mask >= 2 && mask < 4;
		AT_PORTABLE_TEST_ASSERT(context, f.pbi.IsROMOverlayActive() == (v || t));
		AT_PORTABLE_TEST_ASSERT(context, f.Read(0xD803) == (v ? f.rom[3] : t ? f.rom[2051] : 0xE2));
	}
	return true;
}
bool ATTestAltirra1400XLPreselected(ATPortableTestContext& context) {
	for (uint8 selection : {uint8(0x80), uint8(2)}) {
		Machine f(true, selection); AT_PORTABLE_TEST_ASSERT(context, f.pbi.IsROMOverlayActive() && f.Read(0xD803) == f.rom[selection == 2 ? 2051 : 3]);
	}
	return true;
}
bool ATTestAltirra1400XLVotraxDelays(ATPortableTestContext& context) {
	Machine f; f.Select();
	for (unsigned phoneme = 0; phoneme < 64; ++phoneme) {
		f.Strobe(uint8(phoneme)); AT_PORTABLE_TEST_ASSERT(context, !(f.Status() & 0x80) && !f.irq.Asserted());
		f.Advance(PhonemeCycles(phoneme) - 1); AT_PORTABLE_TEST_ASSERT(context, !(f.Status() & 0x80) && !f.irq.Asserted());
		f.Advance(1); AT_PORTABLE_TEST_ASSERT(context, (f.Status() & 0x80) && f.irq.Asserted());
	}
	return true;
}
bool ATTestAltirra1400XLVotraxLatch(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Write(0xD100, 0xC0 | 36); f.Write(0xD104, 0xFF);
	f.Advance(PhonemeCycles(36) - 1); AT_PORTABLE_TEST_ASSERT(context, !f.irq.Asserted());
	f.Write(0xD100, 0x80 | 3); f.Advance(1); AT_PORTABLE_TEST_ASSERT(context, f.irq.Asserted());
	f.Write(0xD104, 0xFF); f.Advance(PhonemeCycles(3) - 1); AT_PORTABLE_TEST_ASSERT(context, !f.irq.Asserted());
	f.Advance(1); AT_PORTABLE_TEST_ASSERT(context, f.irq.Asserted()); return true;
}
bool ATTestAltirra1400XLVotraxRestrobe(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Strobe(3); f.Advance(1000); f.Strobe(36);
	f.Advance(PhonemeCycles(3)); AT_PORTABLE_TEST_ASSERT(context, !f.irq.Asserted() && !(f.Status() & 0x80));
	f.Advance(PhonemeCycles(36) - PhonemeCycles(3)); AT_PORTABLE_TEST_ASSERT(context, f.irq.Asserted()); return true;
}
bool ATTestAltirra1400XLVotraxEnablePending(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Strobe(7, false); f.Advance(1000); f.Write(0xD100, 0x80);
	f.Advance(PhonemeCycles(7) - 1001); AT_PORTABLE_TEST_ASSERT(context, !f.irq.Asserted());
	f.Advance(1); AT_PORTABLE_TEST_ASSERT(context, f.irq.Asserted()); return true;
}
bool ATTestAltirra1400XLVotraxDisable(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Strobe(7); f.Write(0xD100, 0); f.Advance(PhonemeCycles(7));
	AT_PORTABLE_TEST_ASSERT(context, !f.irq.Asserted() && (f.Status() & 0x80));
	f.Write(0xD100, 0x80); AT_PORTABLE_TEST_ASSERT(context, f.irq.Asserted());
	f.Write(0xD100, 0); AT_PORTABLE_TEST_ASSERT(context, !f.irq.Asserted()); return true;
}
bool ATTestAltirra1400XLVotraxStatus(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Strobe(3); f.Advance(PhonemeCycles(3));
	for (unsigned i = 0; i < 10; ++i) AT_PORTABLE_TEST_ASSERT(context, (f.Debug(0xD1FF) & 0x80) && (f.Read(0xD1FF) & 0x80) && f.irq.Asserted());
	f.Select(0); AT_PORTABLE_TEST_ASSERT(context, (f.Status() & 0x80) && f.irq.Asserted()); return true;
}
bool ATTestAltirra1400XLVotraxWriteMirrors(ATPortableTestContext& context) {
	Machine f; f.Select();
	for (unsigned high = 0; high < 0xF0; high += 0x20) for (unsigned low = 0; low < 4; ++low) {
		f.Write(uint16(0xD100 + high + low), 0x80 | 3); f.Write(uint16(0xD104 + high + low), 0);
		f.Advance(PhonemeCycles(3) - 1); AT_PORTABLE_TEST_ASSERT(context, !f.irq.Asserted());
		f.Advance(1); AT_PORTABLE_TEST_ASSERT(context, f.irq.Asserted());
	}
	return true;
}
bool ATTestAltirra1400XLRegisterDecode(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Write(0xD110, 0x80); f.Write(0xD114, 0); f.Advance(500000);
	AT_PORTABLE_TEST_ASSERT(context, !f.irq.Asserted());
	f.Write(0xD108, 0x80); AT_PORTABLE_TEST_ASSERT(context, !f.device->GetDiskAttnState());
	f.Select(2); f.Write(0xD100, 0x80); AT_PORTABLE_TEST_ASSERT(context, !f.irq.Asserted());
	for (uint32 address : {0xD100U,0xD108U,0xD110U,0xD12CU,0xD1FCU}) AT_PORTABLE_TEST_ASSERT(context, f.device->DebugReadByte(address) == -1 && f.device->ReadByte(address) == -1);
	f.Write(0xD12F, 0x16); AT_PORTABLE_TEST_ASSERT(context, f.Debug(0xD10F) == 0x16); return true;
}
bool ATTestAltirra1400XLAddressBounds(ATPortableTestContext& context) {
	Machine f; f.Select(2);
	AT_PORTABLE_TEST_ASSERT(context, f.device->DebugReadByte(0xCFFF) == -1 && f.device->ReadByte(0xCFFF) == -1);
	f.device->WriteByte(0xCFE8, 0x80); AT_PORTABLE_TEST_ASSERT(context, !f.device->GetDiskAttnState()); return true;
}
bool ATTestAltirra1400XLDiskAttention(ATPortableTestContext& context) {
	Machine f; f.Select(2); std::vector<bool> states; f.device->SetOnDiskAttn([&](bool state) { states.push_back(state); });
	f.Write(0xD108, 0x80); f.Write(0xD109, 0x80); f.Write(0xD10B, 0);
	AT_PORTABLE_TEST_ASSERT(context, states == std::vector<bool>({false,true,false}) && !f.device->GetDiskAttnState());
	f.device->SetOnDiskAttn({}); f.Write(0xD108, 0x80); AT_PORTABLE_TEST_ASSERT(context, f.device->GetDiskAttnState() && states.size() == 3); return true;
}
bool ATTestAltirra1400XLAudioGates(ATPortableTestContext& context) {
	Machine f; f.Select(2);
	for (unsigned value = 0; value < 256; ++value) {
		f.Write(0xD108, uint8(value)); f.Write(0xD108, uint8(value));
		const bool blocked = (value & 4) && (value & 0x28) != 0x28;
		AT_PORTABLE_TEST_ASSERT(context, f.audio.blocks == unsigned(blocked) && bool(f.audio.tap) == ((value & 0x30) == 0x30));
	}
	f.Stop(); AT_PORTABLE_TEST_ASSERT(context, !f.audio.blocks && !f.audio.tap); return true;
}
bool ATTestAltirra1400XLDialTone(ATPortableTestContext& context) {
	Machine f; f.Select(2); f.Write(0xD108, 0x10);
	AT_PORTABLE_TEST_ASSERT(context, ModemSoundPortable::Matches(f.AudioFrame(), {{350,.5},{440,.5}}));
	f.Write(0xD108, 0); f.Advance(1000000); AT_PORTABLE_TEST_ASSERT(context, ModemSoundPortable::Matches(f.AudioFrame(), {})); return true;
}
bool ATTestAltirra1400XLACIARegisters(ATPortableTestContext& context) {
	Machine f; f.Select(2);
	AT_PORTABLE_TEST_ASSERT(context, f.Debug(0xD10C) == 0 && f.Debug(0xD10D) == 0x70 && f.Debug(0xD10E) == 0 && f.Debug(0xD10F) == 0);
	for (unsigned c = 0; c < 256; ++c) { f.Write(0xD10F, uint8(c)); AT_PORTABLE_TEST_ASSERT(context, f.Read(0xD10F) == c); }
	f.Write(0xD10E, 9); AT_PORTABLE_TEST_ASSERT(context, f.Read(0xD10E) == 9);
	f.Write(0xD10D, 0); AT_PORTABLE_TEST_ASSERT(context, f.Read(0xD10E) == 0); return true;
}
bool ATTestAltirra1400XLACIATransmitIRQ(ATPortableTestContext& context) {
	Machine f; f.Serial(5); f.Write(0xD10C, 0xA6); f.Advance(100000);
	AT_PORTABLE_TEST_ASSERT(context, f.irq.Asserted() && (f.Status() & 2) && (f.Debug(0xD10D) & 0x90) == 0x90);
	AT_PORTABLE_TEST_ASSERT(context, (f.Read(0xD10D) & 0x80) && !f.irq.Asserted() && !(f.Status() & 2)); return true;
}
bool ATTestAltirra1400XLCombinedIRQ(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Write(0xD100, 0x80); f.Serial(5); f.Write(0xD10C, 0xA6); f.Advance(100000);
	AT_PORTABLE_TEST_ASSERT(context, f.irq.Asserted() && f.Status() == 0x82);
	f.Read(0xD10D); AT_PORTABLE_TEST_ASSERT(context, f.irq.Asserted() && f.Status() == 0x80);
	f.Select(); f.Write(0xD100, 0); AT_PORTABLE_TEST_ASSERT(context, !f.irq.Asserted()); return true;
}
bool ATTestAltirra1400XLWarmReset(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Strobe(36); f.Select(2); f.Write(0xD108, 0x94); f.Serial(5); f.Write(0xD10C, 0xA6);
	f.device->WarmReset(); f.Advance(PhonemeCycles(36));
	AT_PORTABLE_TEST_ASSERT(context, !f.irq.Asserted() && !f.audio.blocks && !f.device->GetDiskAttnState() && !f.Debug(0xD10E) && !f.Debug(0xD10F)); return true;
}
bool ATTestAltirra1400XLResetPhoneme(ATPortableTestContext& context) {
	for (bool cold : {false,true}) {
		Machine f; f.Select(); f.Strobe(36); f.Advance(1000);
		if (cold) f.device->ColdReset(); else f.device->WarmReset();
		AT_PORTABLE_TEST_ASSERT(context, !(f.Status() & 0x80) && !f.irq.Asserted());
		f.Advance(PhonemeCycles(36) - 1000); AT_PORTABLE_TEST_ASSERT(context, (f.Status() & 0x80) && !f.irq.Asserted());
		f.Write(0xD104, 0); f.Advance(PhonemeCycles(0) - 1); AT_PORTABLE_TEST_ASSERT(context, !(f.Status() & 0x80));
		f.Advance(1); AT_PORTABLE_TEST_ASSERT(context, (f.Status() & 0x80));
	}
	return true;
}
bool ATTestAltirra1400XLShutdownPending(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Strobe(36); f.Select(2); f.Write(0xD108, 0x34);
	f.Stop(); f.Advance(1000000); f.device->Shutdown();
	AT_PORTABLE_TEST_ASSERT(context, !f.irq.Asserted() && !f.pbi.IsROMOverlayActive() && !f.audio.blocks && !f.audio.tap && f.Read(0xD803) == 0xE2); return true;
}
bool ATTestAltirra1400XLShutdownAsserted(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Write(0xD100, 0x80); AT_PORTABLE_TEST_ASSERT(context, f.irq.Asserted());
	f.Stop(); AT_PORTABLE_TEST_ASSERT(context, !f.irq.Asserted()); return true;
}
bool ATTestAltirra1400XLCPU(ATPortableTestContext& context) {
	Machine f; const uint8 code[] = {0xA9,0x80,0x8D,0xFF,0xD1,0xAD,3,0xD8,0x8D,0,0x60,0xA9,2,0x8D,0xFF,0xD1,0xAD,3,0xD8,0x8D,1,0x60,0x4C,24,0x20};
	std::copy(std::begin(code), std::end(code), f.core->mRAM.begin() + 0x2000);
	AT_PORTABLE_TEST_ASSERT(context, f.core->RunCycles(1000) && f.core->mRAM[0x6000] == f.rom[3] && f.core->mRAM[0x6001] == f.rom[2051]); return true;
}
