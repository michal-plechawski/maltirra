#include <at/attest/portabletest.h>
#include "kmkjzportablefixture.h"
using namespace KMKJZPortable;

bool ATTestAltirraKMKJZV1Banks(ATPortableTestContext& context) {
	Machine f(false); f.Select();
	for (unsigned bank=0; bank<2; ++bank) {
		f.Write(bank ? 0xD1A0 : 0xD1C0, 0);
		for (unsigned off : {0U,0x123U,0x5FFU})
			AT_PORTABLE_TEST_ASSERT(context, f.Read(uint16(0xD800+off))==Machine::Pattern(bank*0x600+off));
		f.Write(0xDE00,uint8(0xA6+bank)); f.Write(0xDFFF,uint8(0x59+bank));
	}
	for (unsigned bank=0; bank<2; ++bank) {
		f.Write(bank ? 0xD1A0 : 0xD1C0,0);
		AT_PORTABLE_TEST_ASSERT(context, f.Read(0xDE00)==uint8(0xA6+bank) && f.Read(0xDFFF)==uint8(0x59+bank));
	}
	f.device->WarmReset();
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xDE00)==0xA6 && f.Read(0xD800)==Machine::Pattern(0));
	return true;
}
bool ATTestAltirraKMKJZMainBanks(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Write(0xDE00,0xA6);
	for (unsigned bank=0; bank<64; ++bank) {
		f.Write(0xD1FC,uint8(bank|0xC0));
		for (unsigned off : {0U,0x123U,0x5FFU})
			AT_PORTABLE_TEST_ASSERT(context, f.Read(uint16(0xD800+off))==Machine::Pattern(bank*2048+off));
		AT_PORTABLE_TEST_ASSERT(context, f.Read(0xDE00)==0xA6);
	}
	return true;
}
bool ATTestAltirraKMKJZRAMBanks(ATPortableTestContext& context) {
	Machine f; f.Select();
	for (unsigned bank=0; bank<64; ++bank) {
		f.Write(0xD1FD,uint8(bank|0xC0));
		AT_PORTABLE_TEST_ASSERT(context, f.Read(0xDE00)==0xFF && f.Read(0xDFFF)==0xFF);
		f.Write(0xDE00,uint8(0xA6^bank)); f.Write(0xDFFF,uint8(0x59^bank));
	}
	f.device->WarmReset();
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xDE00)==0xA6);
	for (unsigned bank=0; bank<64; ++bank) {
		f.Write(0xD1FD,uint8(bank));
		AT_PORTABLE_TEST_ASSERT(context, f.Read(0xDE00)==uint8(0xA6^bank) && f.Read(0xDFFF)==uint8(0x59^bank));
	}
	f.device->ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xDE00)==0xFF && f.Read(0xDFFF)==0xFF);
	return true;
}
bool ATTestAltirraKMKJZSDXBanks(ATPortableTestContext& context) {
	Machine f;
	for (unsigned bank=0; bank<64; ++bank) {
		// SDX is controlled independently of PBI selection.
		f.Write(0xD1FE,uint8(bank));
		for (unsigned off : {0U,0x123U,0x1FFFU})
			AT_PORTABLE_TEST_ASSERT(context, f.Read(uint16(0xA000+off))==Machine::SDXPattern(bank*8192+off));
	}
	f.Select(); f.Write(0xD1FE,37); f.device->WarmReset();
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xA123)==Machine::SDXPattern(37*8192+0x123));
	f.device->ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xA123)==Machine::SDXPattern(0x123));
	return true;
}
bool ATTestAltirraKMKJZCartPassThrough(ATPortableTestContext& context) {
	Machine f; f.AttachCart();
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xA000)==Machine::SDXPattern(0) && f.port.IsLeftMapped());
	f.Write(0xD1FE,0x80);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xA000)==0xA6 && f.port.IsLeftMapped());
	f.Write(0xD1FE,0x81);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xA000)==0xEA && !f.port.IsLeftMapped());
	f.Write(0xD1FE,0);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xA000)==Machine::SDXPattern(0));
	return true;
}
bool ATTestAltirraKMKJZCartGating(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Unlock(0x90,true); f.Write(0xD1FE,0);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xA000)==1);
	f.port.EnableCarts(false,true,true);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xA000)==0xEA && f.core->mMemory.AnticReadByte(0xA000)==0xEA);
	f.port.EnableCarts(true,false,false);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xA000)==1 && f.core->mMemory.AnticReadByte(0xA000)==1);
	f.Deselect();
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xA000)==1);
	return true;
}
bool ATTestAltirraKMKJZMainFlashID(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Unlock(0x90); f.Write(0xD1FC,0);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xD800)==1 && f.Debug(0xD801)==0x20 && f.core->mMemory.AnticReadByte(0xD800)==1);
	f.FlashWrite(0,0xF0);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xD800)==Machine::Pattern(0));
	return true;
}
bool ATTestAltirraKMKJZFlashPBIIsolation(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Unlock(0x90); f.Write(0xD1FC,0); f.Deselect();
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xD800)==0xEA && f.Debug(0xD800)==0xEA && f.core->mMemory.AnticReadByte(0xD800)==0xEA);
	f.Write(0xD800,0x37); f.Select();
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xD800)==1);
	f.FlashWrite(0,0xF0); f.Deselect();
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xD800)==0x37);
	return true;
}
bool ATTestAltirraKMKJZSDXFlashID(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Unlock(0x90,true); f.Write(0xD1FE,0);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xA000)==1 && f.Debug(0xA001)==0xA4);
	f.FlashWrite(0,0xF0,true);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xA000)==Machine::SDXPattern(0));
	return true;
}
bool ATTestAltirraKMKJZFlashProgram(ATPortableTestContext& context) {
	for (bool sparta : {false,true}) {
		Machine f; f.Select(); const unsigned a=0x18456;
		f.Program(a,0x37,sparta);
		const uint16 window=uint16(sparta ? 0xA000+(a&8191) : 0xD800+(a&2047));
		const auto expected=uint8((sparta ? Machine::SDXPattern(a) : Machine::Pattern(a))&0x37);
		AT_PORTABLE_TEST_ASSERT(context, f.Read(window)==expected && f.device->IsWritableFirmwareDirty(sparta ? 1 : 0) && f.indicators.mWrites>0);
	}
	return true;
}
bool ATTestAltirraKMKJZFlashErase(ATPortableTestContext& context) {
	for (bool sparta : {false,true}) {
		Machine f; f.Select(); f.Unlock(0x80,sparta);
		f.FlashWrite(sparta ? 0x555 : 0x5555,0xAA,sparta);
		f.FlashWrite(sparta ? 0x2AA : 0x2AAA,0x55,sparta); f.FlashWrite(0,0x30,sparta);
		const uint16 window=sparta ? 0xA000 : 0xD800;
		const auto a=f.Debug(window);
		AT_PORTABLE_TEST_ASSERT(context, f.Debug(window)==a && f.Debug(window)==a);
		const auto b=f.Read(window),c=f.Read(window);
		AT_PORTABLE_TEST_ASSERT(context, (b^c)==0x44);
		f.Tick(200);
		AT_PORTABLE_TEST_ASSERT(context, f.Read(window)==0xFF && f.device->IsWritableFirmwareDirty(sparta ? 1 : 0));
		// Adjacent sectors remain intact (16KB main, 64KB SDX).
		f.Write(sparta ? 0xD1FE : 0xD1FC,8);
		AT_PORTABLE_TEST_ASSERT(context, f.Read(window)==(sparta ? Machine::SDXPattern(0x10000) : Machine::Pattern(0x4000)));
	}
	return true;
}
bool ATTestAltirraKMKJZFlashReset(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Unlock(0x90); f.Unlock(0x90,true);
	f.device->ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, f.Read(0xD800)==Machine::Pattern(0) && f.Read(0xA000)==Machine::SDXPattern(0));
	return true;
}
bool ATTestAltirraKMKJZFirmware(ATPortableTestContext& context) {
	for (unsigned mask=0; mask<4; ++mask) {
		Machine f(true,L"d",0,true,true,mask);
		AT_PORTABLE_TEST_ASSERT(context, (f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::OK)==(mask==3));
		f.device->SetSettings(f.Properties(true,false,false));
		AT_PORTABLE_TEST_ASSERT(context, (f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::OK)==bool(mask&1));
	}
	for (unsigned mask : {0U,1U}) {
		Machine f(false,L"d",0,true,true,mask);
		AT_PORTABLE_TEST_ASSERT(context, (f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::OK)==bool(mask));
	}
	return true;
}
bool ATTestAltirraKMKJZFirmwareReload(ATPortableTestContext& context) {
	Machine f; f.Select();
	AT_PORTABLE_TEST_ASSERT(context, !f.device->ReloadFirmware());
	f.flash[0x123]^=0xA6; f.Install(L"IDE.rom",f.flash,kATFirmwareType_KMKJZIDE2);
	f.sdx[0x456]^=0x59; f.Install(L"SDX.rom",f.sdx,kATFirmwareType_KMKJZIDE2_SDX);
	AT_PORTABLE_TEST_ASSERT(context, f.device->ReloadFirmware() && f.Read(0xD923)==f.flash[0x123] && f.Read(0xA456)==f.sdx[0x456] && !f.device->ReloadFirmware());
	return true;
}
bool ATTestAltirraKMKJZFirmwareSave(ATPortableTestContext& context) {
	for (bool v2 : {false,true}) {
		Machine f(v2); f.Select();
		VDMemoryBufferStream main,sdx,invalid;
		f.device->SaveWritableFirmware(0,main); f.device->SaveWritableFirmware(1,sdx); f.device->SaveWritableFirmware(2,invalid);
		AT_PORTABLE_TEST_ASSERT(context, main.GetBuffer().size()==(v2 ? 0x20000U : 0xC00U) && std::equal(main.GetBuffer().begin(),main.GetBuffer().end(),f.flash.begin()) && invalid.GetBuffer().empty() && !f.device->GetWritableFirmwareDesc(2));
		AT_PORTABLE_TEST_ASSERT(context, sdx.GetBuffer().size()==(v2 ? 0x80000U : 0U) && bool(f.device->GetWritableFirmwareDesc(1))==v2);
	}
	Machine f; f.Select(); f.Program(0x18456,0x37); f.Program(0x18456,0x59,true);
	VDMemoryBufferStream main,sdx; f.device->SaveWritableFirmware(0,main);
	AT_PORTABLE_TEST_ASSERT(context, !f.device->IsMainFlashDirty() && f.device->IsSDXFlashDirty() && main.GetBuffer()[0x18456]==(Machine::Pattern(0x18456)&0x37));
	f.device->SaveWritableFirmware(1,sdx);
	AT_PORTABLE_TEST_ASSERT(context, !f.device->IsSDXFlashDirty() && sdx.GetBuffer()[0x18456]==(Machine::SDXPattern(0x18456)&0x59));
	return true;
}
bool ATTestAltirraKMKJZNoIndicators(ATPortableTestContext& context) {
	Machine f(true,L"d",0,true,false,0); f.Select();
	f.Program(0x18456,0xA6);
	AT_PORTABLE_TEST_ASSERT(context, f.device->IsMainFlashDirty() && f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::Missing);
	f.Program(0x18456,0x59,true);
	AT_PORTABLE_TEST_ASSERT(context, f.device->IsSDXFlashDirty() && f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::OK && f.Read(0xA456)==0x59);
	return true;
}
bool ATTestAltirraKMKJZWriteProtectGPIO(ATPortableTestContext& context) {
	for (const wchar_t *rev : {L"d",L"s",L"e"}) {
		Machine f(true,rev,3); auto d=f.Disk(); f.Select();
		f.device->SetSettings(f.Properties(true,true));
		AT_PORTABLE_TEST_ASSERT(context, f.Read(rev[0]==L'e' ? 0xD1FA : 0xD1FC)==(rev[0]==L'e' ? 0xDF : 0xF7));
		// The physical switch is a firmware GPIO, not an ATA write gate.
		f.LBA(1); f.Command(0x30); const auto bytes=Output(); f.Data(bytes); f.Wait();
		AT_PORTABLE_TEST_ASSERT(context, f.Stored(*d,1)==bytes);
	}
	return true;
}
bool ATTestAltirraKMKJZCPU(ATPortableTestContext& context) {
	Machine f; f.Disk(); f.Select(); f.LBA(1); f.Command(0x20);
	// The real 6502 drains a 16-bit PIO sector into RAM, low then high latch.
	f.core->Load(0x2000,{0xA2,0,0xAD,0x10,0xD1,0x9D,0x00,0x30,0xAD,0x00,0xD1,0x9D,0x00,0x31,0xE8,0xD0,0xF1,0x4C,0x11,0x20});
	f.core->Prepare();
	AT_PORTABLE_TEST_ASSERT(context, f.core->RunCycles(6500) && !(f.Reg(7)&8));
	const auto expected=Machine::Expected(0x37,1);
	for (unsigned i=0; i<256; ++i)
		AT_PORTABLE_TEST_ASSERT(context, f.core->mRAM[0x3000+i]==expected[2*i] && f.core->mRAM[0x3100+i]==expected[2*i+1]);
	return true;
}
