#include <at/attest/portabletest.h>
#include "rapidusportablefixture.h"
using namespace RapidusPortable;
bool ATTestAltirraRapidusInterfaces(ATPortableTestContext& context) {
	Machine f; ATDeviceInfo info {}; f.device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context,info.mpDef==&g_ATDeviceDefRapidus && (info.mpDef->mFlags&kATDeviceDefFlag_RebootOnPlug));
	const uint32 ids[]={ATRapidusDevice::kTypeID,IATDeviceScheduling::kTypeID,IATDeviceMemMap::kTypeID,IATDeviceFirmware::kTypeID,IATDeviceIndicators::kTypeID,IATDevicePBIConnection::kTypeID,IATDeviceSystemControl::kTypeID,IATDeviceDiagnostics::kTypeID};
	for(auto iid:ids) AT_PORTABLE_TEST_ASSERT(context,f.device->AsInterface(iid));
	AT_PORTABLE_TEST_ASSERT(context,!f.device->AsInterface(0x12345678)); return true;
}
bool ATTestAltirraRapidusMappedRange(ATPortableTestContext& context) {
	Machine f; uint32 lo=0,hi=0; AT_PORTABLE_TEST_ASSERT(context,f.device->GetMappedRange(0,lo,hi) && lo==0xD190 && hi==0xD1A0 && !f.device->GetMappedRange(1,lo,hi)); return true;
}
bool ATTestAltirraRapidusColdReset(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.core->mCPU.GetCPUMode()==kATCPUMode_6502 && f.core->mCPU.GetSubCycles()==1);
	const uint8 defaults[]={0xFF,0,0xFF,0,0}; for(unsigned i=0;i<5;++i) AT_PORTABLE_TEST_ASSERT(context,f.Reg(uint8(0x80+i))==defaults[i]);
	const char *signature="6S9038E "; for(unsigned i=0;i<8;++i) AT_PORTABLE_TEST_ASSERT(context,f.Read(0xFF0000+i)==uint8(signature[i]));
	f.Select(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD190)==0 && f.Read(0xD191)==0x40); return true;
}
bool ATTestAltirraRapidusFPGAConfig(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Write(0xD192,0xA5); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD191)==0x40);
	f.Write(0xD191,0x7D); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD191)==0x41);
	f.Write(0xD192,0); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD191)==0xC1);
	f.Write(0xD191,0x43); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD191)==0x43);
	f.Write(0xD192,0xFF); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD191)==0x43);
	f.Write(0xD191,0x40); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD192)==0xFF && f.Read(0xD193)==0xFF); return true;
}
bool ATTestAltirraRapidusFPGABank(ATPortableTestContext& context) {
	Machine f; f.Select();
	for(unsigned b=0;b<16;++b) { f.Write(0xD190,uint8(0xF0|b)); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD190)==(0x10|b));
		for(unsigned a:{0U,0x123U,0x3FFFU}) { const auto v=f.flash[0x40000+b*0x4000+a]; AT_PORTABLE_TEST_ASSERT(context,f.Read(0x4000+a)==v && f.Debug(0x4000+a)==v && f.core->mMemory.AnticReadByte(0x4000+a)==v); }
	}
	f.Write(0xD190,15); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x4000)==f.core->mRAM[0x4000]); return true;
}
bool ATTestAltirraRapidusPBIFirmware(ATPortableTestContext& context) {
	Machine f; f.Select(); for(unsigned i=0;i<0x800;++i) AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD800+i)==f.flash[0x1D800+i]);
	f.Accelerate(); f.Select(); for(unsigned i=0;i<0x800;++i) AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD800+i)==f.pbiROM[i]);
	f.Write(0xD800,0); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD800)==f.pbiROM[0]); return true;
}
bool ATTestAltirraRapidusPBIDeselect(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Write(0xD190,0x10); f.Select(0);
	AT_PORTABLE_TEST_ASSERT(context,!f.device->IsPBIOverlayActive() && !f.pbi.IsROMOverlayActive() && f.Read(0x4000)==f.core->mRAM[0x4000] && f.Read(0xD800)==0xE2);
	f.Select(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x4000)==f.flash[0x40000]);
	f.Accelerate(); AT_PORTABLE_TEST_ASSERT(context,!f.device->IsPBIOverlayActive() && !f.pbi.IsROMOverlayActive()); return true;
}
bool ATTestAltirraRapidusReturn6502(ATPortableTestContext& context) {
	Machine f; f.Accelerate(); AT_PORTABLE_TEST_ASSERT(context,f.core->mCPU.GetCPUMode()==kATCPUMode_65C816 && f.core->mCPU.GetSubCycles()==11);
	f.Reg(0x84,2); f.Select(); AT_PORTABLE_TEST_ASSERT(context,f.core->mCPU.GetCPUMode()==kATCPUMode_6502 && f.core->mCPU.GetSubCycles()==1 && !f.device->IsPBIOverlayActive());
	f.device->ColdReset(); f.Select(0); f.Select(); AT_PORTABLE_TEST_ASSERT(context,f.device->IsPBIOverlayActive() && f.Read(0xD191)==0x40); return true;
}
bool ATTestAltirraRapidusPBIStatus(ATPortableTestContext& context) {
	Machine f; ATPBIDeviceInfo info {}; f.device->GetPBIDeviceInfo(info); AT_PORTABLE_TEST_ASSERT(context,info.mDeviceId==1 && !info.mbHasIrq);
	for(unsigned v=0;v<256;++v) AT_PORTABLE_TEST_ASSERT(context,f.device->ReadPBIStatus(uint8(v),false)==v && f.device->ReadPBIStatus(uint8(v),true)==v);
	f.Select(); f.core->mRAM[0xD195]=0xA6; AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD195)==0xA6); f.Write(0xD195,0x59); AT_PORTABLE_TEST_ASSERT(context,f.core->mRAM[0xD195]==0x59);
	AT_PORTABLE_TEST_ASSERT(context,f.Reg(0x99)==0xFF && f.Reg(0x8E)==0); return true;
}
bool ATTestAltirraRapidusFirmwareMissing(ATPortableTestContext& context) {
	for(unsigned missing=0;missing<3;++missing) { Machine f(missing==1?512*1024:0,missing==0?0x800:0);
		AT_PORTABLE_TEST_ASSERT(context,f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::Missing);
		if(missing!=1) for(unsigned a:{0U,0x3FFFFU,0x7FFFFU}) AT_PORTABLE_TEST_ASSERT(context,f.Read(0xF00000+a)==0xFF);
	}
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::OK); return true;
}
bool ATTestAltirraRapidusFirmwareReload(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,!f.device->ReloadFirmware());
	f.flash[0x1234]^=0xFF; f.files.Write(L"RapidusFlash.rom",f.flash); AT_PORTABLE_TEST_ASSERT(context,f.device->ReloadFirmware() && f.Read(0xF01234)==f.flash[0x1234] && !f.device->ReloadFirmware());
	f.pbiROM[0]^=0xFF; f.files.Write(L"RapidusPBI.rom",f.pbiROM); AT_PORTABLE_TEST_ASSERT(context,f.device->ReloadFirmware()); f.Accelerate(); f.Select(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD800)==f.pbiROM[0]); return true;
}
bool ATTestAltirraRapidusFirmwareSave(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.SavedFirmware(3)==f.flash && f.SavedFirmware(4)==f.pbiROM);
	for(unsigned i:{0U,1U,2U,5U}) AT_PORTABLE_TEST_ASSERT(context,!f.device->GetWritableFirmwareDesc(i) && !f.device->IsWritableFirmwareDirty(i) && f.SavedFirmware(i).empty());
	AT_PORTABLE_TEST_ASSERT(context,f.device->GetWritableFirmwareDesc(3) && f.device->GetWritableFirmwareDesc(4));
	Machine shortROM(17,7); const auto a=shortROM.SavedFirmware(3),b=shortROM.SavedFirmware(4);
	AT_PORTABLE_TEST_ASSERT(context,a.size()==512*1024 && b.size()==0x800 && std::equal(shortROM.flash.begin(),shortROM.flash.end(),a.begin()) && std::all_of(a.begin()+17,a.end(),[](uint8 v){return v==0xFF;}) && std::all_of(b.begin()+7,b.end(),[](uint8 v){return v==0xFF;})); return true;
}
bool ATTestAltirraRapidusDiagnostics(ATPortableTestContext& context) {
	Machine f; f.EEPROMAddress(0); f.EEPROMWrite(0xA6); Text out; f.device->DumpStatus(out);
	AT_PORTABLE_TEST_ASSERT(context,out.value.find("Memory CR:")!=std::string::npos && out.value.find("EEPROM:")!=std::string::npos && out.value.find("00: A6")!=std::string::npos); return true;
}
bool ATTestAltirraRapidusShutdown(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Write(0xD190,0x1F); f.Reg(0x81,0x20); f.device->Shutdown(); f.device->Shutdown(); f.PortB(0xFE); f.Tick(10000);
	AT_PORTABLE_TEST_ASSERT(context,!f.pbi.IsROMOverlayActive() && !f.device->IsPBIOverlayActive() && f.Read(0xF00000)==0xFF && f.Read(0xFF0080)==0xFF);
	f.Stop(); f.Start(); f.Select(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD191)==0x40 && f.device->IsPBIOverlayActive()); return true;
}
bool ATTestAltirraRapidusUninitialized(ATPortableTestContext& context) {
	vdrefptr<ATRapidusDevice> d {new ATRapidusDevice}; d->ColdReset(); d->WarmReset(); d->SelectPBIDevice(true); d->Shutdown(); d->Shutdown();
	AT_PORTABLE_TEST_ASSERT(context,!d->IsPBIOverlayActive()); return true;
}
bool ATTestAltirraRapidusClock40MHz(ATPortableTestContext& context) {
	struct Restore { bool value=g_ATCVDevicesRapidus40MHz,overridden=g_ATCVDevicesRapidus40MHz.mbOverridden; ~Restore() { g_ATCVDevicesRapidus40MHz=value; g_ATCVDevicesRapidus40MHz.mbOverridden=overridden; } } restore;
	Machine f; g_ATCVDevicesRapidus40MHz=true; f.Accelerate(); AT_PORTABLE_TEST_ASSERT(context,f.core->mCPU.GetSubCycles()==23);
	g_ATCVDevicesRapidus40MHz=false; f.device->WarmReset(); AT_PORTABLE_TEST_ASSERT(context,f.core->mCPU.GetSubCycles()==11);
	f.Reg(0x84,2); AT_PORTABLE_TEST_ASSERT(context,f.core->mCPU.GetSubCycles()==1); return true;
}
bool ATTestAltirraRapidusDestruction(ATPortableTestContext& context) {
	Machine f; f.Stop(); vdrefptr<ATRapidusDevice> d {new ATRapidusDevice}; d->SetManager(&f.manager);
	d->InitScheduling(&f.core->mScheduler,&f.core->mScheduler); d->InitMemMap(&f.core->mMemory); d->InitFirmware(&f.firmware); d->InitPBI(&f.pbi); d->InitSystemControl(&f.control);
	d->Init(); d->ColdReset(); d->SelectPBIDevice(true); d->SetManager(nullptr); d=nullptr; f.PortB(0xFE); f.Tick(10000);
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0xF00000)==0xFF && f.Read(0xFF0080)==0xFF && !f.pbi.IsROMOverlayActive()); return true;
}
