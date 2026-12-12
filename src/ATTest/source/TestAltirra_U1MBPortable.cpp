#include <at/attest/portabletest.h>
#include "u1mbportablefixture.h"
using namespace U1MBPortable;
bool ATTestAltirraU1MBInterfaces(ATPortableTestContext& context) {
	Machine f; const uint32 ids[]={IATDeviceCartridge::kTypeID,IATDeviceSystemControl::kTypeID,IATDeviceSnapshot::kTypeID}; for(uint32 iid:ids) AT_PORTABLE_TEST_ASSERT(context,f.device->AsInterface(iid));
	AT_PORTABLE_TEST_ASSERT(context,!f.device->AsInterface(0x12345678)); return true;
}
bool ATTestAltirraU1MBResetDefaults(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.control.preLocked && f.device->IsLeftCartActive() && f.device->GetVBXEPage()==0xD6 && !f.device->IsSoundBoardEnabled());
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==f.rom[0] && f.Read(0xC000)==f.rom[0x50000] && f.Read(0xD800)==f.rom[0x51800] && f.Read(0xD383)==0x80);
	AT_PORTABLE_TEST_ASSERT(context,f.control.stereo.OrDefaultFalse() && f.control.covox.OrDefaultFalse() && !f.device->IsPBIOverlayActive()); return true;
}
bool ATTestAltirraU1MBSdxBanks(ATPortableTestContext& context) {
	Machine f; for(unsigned b=0;b<64;++b) { f.SDX(uint8(b)); for(unsigned a:{0U,0x123U,0x1FFFU}) AT_PORTABLE_TEST_ASSERT(context,f.Read(uint16(0xA000+a))==f.rom[(b<<13)+a] && f.Debug(uint16(0xA000+a))==f.rom[(b<<13)+a]); }
	f.SDX(0x80); AT_PORTABLE_TEST_ASSERT(context,!f.device->IsLeftCartActive() && f.Read(0xA000)==f.core->mRAM[0xA000]); return true;
}
bool ATTestAltirraU1MBMemoryModes(ATPortableTestContext& context) {
	const ATMemoryMode modes[]={kATMemoryMode_64K,kATMemoryMode_320K,kATMemoryMode_576K_Compy,kATMemoryMode_1088K};
	for(unsigned mode=0;mode<4;++mode) { Machine f; auto reference=std::make_unique<MMUPortableFixture>(kATHardwareMode_130XE,modes[mode]); f.UCTL(uint8(mode));
		for(unsigned pb=0;pb<256;++pb) { f.PortB(uint8(pb)); reference->mMMU.SetBankRegister(uint8(pb)); AT_PORTABLE_TEST_ASSERT(context,f.core->mMMU.GetCPUBankBase()==reference->mMMU.GetCPUBankBase() && f.core->mMMU.GetAnticBankBase()==reference->mMMU.GetAnticBankBase());
			AT_PORTABLE_TEST_ASSERT(context,f.Read(0x4000)==reference->mMemory.ReadByte(0x4000) && f.core->mMemory.AnticReadByte(0x4000)==reference->mMemory.AnticReadByte(0x4000));
		}
	}
	return true;
}
bool ATTestAltirraU1MBKernelBanks(ATPortableTestContext& context) {
	for(unsigned b=0;b<4;++b) { Machine f; f.UCTL(uint8(0x83+(b<<2))); AT_PORTABLE_TEST_ASSERT(context,!f.control.preLocked && !f.control.highPriority);
		for(unsigned a:{0xC000U,0xCFFFU,0xD800U,0xFFFFU}) AT_PORTABLE_TEST_ASSERT(context,f.Read(uint16(a))==f.rom[0x70000+(b<<14)+a-0xC000]);
		f.PortB(0x7F); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x5000)==f.rom[0x71000+(b<<14)]); f.PortB(0xFE); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xC000)==f.core->mRAM[0xC000]);
	}
	return true;
}
bool ATTestAltirraU1MBBasicBanks(ATPortableTestContext& context) {
	for(unsigned b=0;b<4;++b) { Machine f; f.SDX(0x80); f.UPBI(uint8(b<<4)); f.UCTL(0x83); f.PortB(0xFD);
		for(unsigned a:{0U,0x123U,0x1FFFU}) AT_PORTABLE_TEST_ASSERT(context,f.Read(uint16(0xA000+a))==f.rom[0x60000+(b<<13)+a]);
	}
	return true;
}
bool ATTestAltirraU1MBGameBanks(ATPortableTestContext& context) {
	for(unsigned b=0;b<4;++b) { Machine f(kATFlashType_A29040,true,kATHardwareMode_XEGS); f.SDX(0x80); f.UPBI(uint8(b<<6)); f.UCTL(0x83); f.PortB(0xBF);
		AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==f.rom[0x68000+(b<<13)]); f.PortB(0xBD); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==f.rom[0x60000]);
	}
	return true;
}
bool ATTestAltirraU1MBPreLockBanks(ATPortableTestContext& context) {
	Machine f; f.SDX(0x83); f.PortB(0xFD); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==f.rom[0x6000] && f.Read(0xC000)==f.rom[0x50000]);
	f.UPBI(0xF0); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==f.rom[0x6000]); f.UCTL(0x8B); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==f.rom[0x66000] && f.Read(0xC000)==f.rom[0x78000]); return true;
}
bool ATTestAltirraU1MBConfigLock(ATPortableTestContext& context) {
	Machine f; f.UAUX(0x53); f.UPBI(0x30); f.UCTL(0x8F); const auto page=f.device->GetVBXEPage();
	f.UCTL(0); f.UAUX(0x20); f.UPBI(0); f.Write(0xD383,0); AT_PORTABLE_TEST_ASSERT(context,!f.control.preLocked && f.Read(0xC000)==f.rom[0x7C000] && f.device->GetVBXEPage()==page && f.device->IsSoundBoardEnabled() && f.Read(0xD383)==0x80);
	f.device->WarmReset(); f.UAUX(0x20); AT_PORTABLE_TEST_ASSERT(context,f.control.preLocked && !f.device->GetVBXEPage()); return true;
}
bool ATTestAltirraU1MBColdFlag(ATPortableTestContext& context) {
	Machine f; f.Write(0xD383,0x7F); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD383)==0); f.device->WarmReset(); AT_PORTABLE_TEST_ASSERT(context,!f.Read(0xD383));
	f.device->ColdReset(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD383)==0x80); f.Write(0xD383,0xFF); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD383)==0x80); return true;
}
bool ATTestAltirraU1MBSignalsAndPages(ATPortableTestContext& context) {
	Machine f; const auto v=f.vbxeChanges,s=f.sbChanges; f.UAUX(0x50);
	AT_PORTABLE_TEST_ASSERT(context,!f.control.stereo.OrDefaultFalse() && !f.control.covox.OrDefaultFalse() && f.device->GetVBXEPage()==0xD7 && f.device->IsSoundBoardEnabled() && f.vbxeChanges==v+1 && f.sbChanges==s+1);
	f.UAUX(0x50); AT_PORTABLE_TEST_ASSERT(context,f.vbxeChanges==v+1 && f.sbChanges==s+1); f.UAUX(0x23); AT_PORTABLE_TEST_ASSERT(context,f.control.stereo.OrDefaultFalse() && f.control.covox.OrDefaultFalse() && !f.device->GetVBXEPage() && !f.device->IsSoundBoardEnabled()); return true;
}
bool ATTestAltirraU1MBIORAM(ATPortableTestContext& context) {
	Machine f; f.UCTL(0x43); AT_PORTABLE_TEST_ASSERT(context,!f.device->GetVBXEPage()); f.Write(0xD600,0xA6); f.Write(0xD7FF,0x59);
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD600)==0xA6 && f.Read(0xD7FF)==0x59 && f.core->mRAM[0xD600]==0xA6); f.UCTL(3); AT_PORTABLE_TEST_ASSERT(context,f.device->GetVBXEPage()==0xD6); return true;
}
bool ATTestAltirraU1MBPIADecode(ATPortableTestContext& context) {
	Machine f; f.Write(0xD303,4); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD303)==f.core->mPIA.ReadByte(3));
	for(uint16 a:{uint16(0xD380),uint16(0xD381),uint16(0xD382),uint16(0xD3FF)}) AT_PORTABLE_TEST_ASSERT(context,f.Read(a)==0xFF);
	f.Write(0xD3C3,0); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD303)==f.core->mPIA.DebugReadByte(3)); return true;
}
bool ATTestAltirraU1MBPBIMapping(ATPortableTestContext& context) {
	for(unsigned id=0;id<4;++id) { Machine f; const auto mask=uint8(1U<<(2*id)); f.UPBI(uint8(4+id)); f.UCTL(0x83); f.Select(mask); AT_PORTABLE_TEST_ASSERT(context,f.device->IsPBIOverlayActive() && f.pbi.IsROMOverlayActive() && !f.device->GetVBXEPage());
		for(unsigned b=0;b<4;++b) { f.Write(0xD1BF,uint8(0xFC|b)); for(unsigned a:{0U,0x123U,0x7FFU}) AT_PORTABLE_TEST_ASSERT(context,f.Read(uint16(0xD800+a))==f.rom[0x59800+(b<<13)+a]); }
		f.Select(0); AT_PORTABLE_TEST_ASSERT(context,!f.device->IsPBIOverlayActive() && f.Read(0xD800)==f.rom[0x71800] && f.device->GetVBXEPage()==0xD6);
	}
	return true;
}
bool ATTestAltirraU1MBPBIRAM(ATPortableTestContext& context) {
	Machine f; f.UPBI(4); f.UCTL(0x83); f.Select(); for(uint16 a:{uint16(0xD100),uint16(0xD1BE),uint16(0xD500),uint16(0xD5BE),uint16(0xD600),uint16(0xD7FF)}) { f.Write(a,0xA6); AT_PORTABLE_TEST_ASSERT(context,f.Read(a)==0xA6 && f.core->mRAM[a]==0xA6); }
	f.Select(0); f.Write(0xD5E0,2); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==f.rom[0x4000]); return true;
}
bool ATTestAltirraU1MBExternalCart(ATPortableTestContext& context) {
	Machine f; f.AttachCart(true); AT_PORTABLE_TEST_ASSERT(context,(f.Read(0xD384)&0x40)!=0 && f.Read(0x8000)==f.core->mRAM[0x8000]); f.SDX(0x80);
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0x8000)==0xA6 && f.Read(0xA000)==0x59 && !f.device->IsLeftCartActive()); f.SDX(0xC0);
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0x8000)==f.core->mRAM[0x8000] && f.Read(0xA000)==f.core->mRAM[0xA000]); f.UCTL(0x13); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==0x59); return true;
}
bool ATTestAltirraU1MBPBIButton(ATPortableTestContext& context) {
	Machine f; f.AttachCart(true); f.UPBI(8); f.SDX(0x80); AT_PORTABLE_TEST_ASSERT(context,(f.Read(0xD384)&0xC0)==0xC0 && f.Read(0x8000)==0xA6 && f.Read(0xA000)==f.core->mRAM[0xA000]); return true;
}
bool ATTestAltirraU1MBWarmReset(ATPortableTestContext& context) {
	Machine f; f.SDX(0x85); f.UCTL(0x83); f.device->WarmReset(); AT_PORTABLE_TEST_ASSERT(context,f.control.preLocked && !f.device->IsLeftCartActive() && f.Read(0xC000)==f.rom[0x50000]); f.SDX(3); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==f.rom[0x6000]); return true;
}
bool ATTestAltirraU1MBCPU(ATPortableTestContext& context) {
	Machine f; const uint8 code[]={0xA9,5,0x8D,0xE0,0xD5,0xAD,0,0xA0,0x8D,0,0x60,0xA9,0x83,0x8D,0x80,0xD3,0xAD,0,0xC0,0x8D,1,0x60,0x4C,0x16,0x20};
	std::copy(std::begin(code),std::end(code),f.core->mRAM.begin()+0x2000); f.core->mCPU.SetPC(0x2000); AT_PORTABLE_TEST_ASSERT(context,f.core->RunCycles(1000) && f.core->mRAM[0x6000]==f.rom[0xA000] && f.core->mRAM[0x6001]==f.rom[0x70000]); return true;
}
bool ATTestAltirraU1MBShutdown(ATPortableTestContext& context) {
	Machine f; f.UPBI(4); f.UCTL(0x83); f.Select(); f.Stop(); f.Tick(10000); f.PortB(0xFF); AT_PORTABLE_TEST_ASSERT(context,!f.pbi.IsROMOverlayActive() && !f.control.preLocked && f.Read(0xC000)==0xC1 && f.Read(0xA000)==f.core->mRAM[0xA000]); return true;
}
bool ATTestAltirraU1MBUninitialized(ATPortableTestContext& context) {
	auto d=std::make_unique<ATUltimate1MBEmulator>(); d->ColdReset(); d->WarmReset(); d->Shutdown(); d->Shutdown(); AT_PORTABLE_TEST_ASSERT(context,!d->IsPBIOverlayActive()); return true;
}
bool ATTestAltirraU1MBDestruction(ATPortableTestContext& context) {
	Machine f; f.control.OverrideKernelMapping(f.device.get(),nullptr,0,false); f.device.reset(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==f.core->mRAM[0xA000]); f.PortB(0xFE); f.Tick(10000); return true;
}
