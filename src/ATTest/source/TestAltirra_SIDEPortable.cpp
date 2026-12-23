#include <at/attest/portabletest.h>
#include "sideportablefixture.h"
using namespace SIDEPortable;
bool ATTestAltirraSIDEInterfaces(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2); ATDeviceInfo info {}; f.device->GetDeviceInfo(info); AT_PORTABLE_TEST_ASSERT(context,info.mpDef==(v2 ? &g_ATDeviceDefSIDE2 : &g_ATDeviceDefSIDE));
		for(uint32 id:{uint32(IATDeviceScheduling::kTypeID),uint32(IATDeviceMemMap::kTypeID),uint32(IATDeviceCartridge::kTypeID),uint32(IATDeviceIndicators::kTypeID),uint32(IATDeviceFirmware::kTypeID),uint32(IATDeviceParent::kTypeID),uint32(IATDeviceDiagnostics::kTypeID),uint32(IATDeviceButtons::kTypeID),uint32(IATDeviceSnapshot::kTypeID),uint32(ATIDEEmulator::kTypeID)}) AT_PORTABLE_TEST_ASSERT(context,f.device->AsInterface(id));
		AT_PORTABLE_TEST_ASSERT(context,!f.device->AsInterface(0x12345678) && f.device->GetDeviceBus(0) && !f.device->GetDeviceBus(1));
	} return true;
}
bool ATTestAltirraSIDEIdentity(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD5FC)==' ' && f.Read(0xD5FD)=='I' && f.Read(0xD5FE)=='D' && f.Read(0xD5FF)=='E' && f.Read(0xD5F8)==(v2 ? 0x32 : 0xEA)); f.device->SetSDXEnabled(true); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD5FC)=='S'); uint32 lo=0,hi=0; AT_PORTABLE_TEST_ASSERT(context,f.device->GetMappedRange(0,lo,hi) && lo==0xD5E0 && hi==0xD5FF && !f.device->GetMappedRange(1,lo,hi)); } return true;
}
bool ATTestAltirraSIDEEmptyBus(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2); vdfastvector<IATDevice *> children; f.device->GetChildDevices(children); AT_PORTABLE_TEST_ASSERT(context,children.empty()); for(unsigned r=0;r<8;++r) AT_PORTABLE_TEST_ASSERT(context,f.Reg(uint8(r))==0xFF && f.Debug(uint16(0xD5F0+r))==0xFF); f.Write(0xD5F9,1); if(v2) AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD5F9)==1); } return true;
}
bool ATTestAltirraSIDEChildren(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2); auto a=f.Disk(),b=f.Disk(0x40); vdfastvector<IATDevice *> children; f.device->GetChildDevices(children); AT_PORTABLE_TEST_ASSERT(context,children.size()==1 && children[0]==static_cast<IATDevice *>(a.get()) && !b->GetParent()); f.device->RemoveChildDevice(a); f.device->AddChildDevice(b); AT_PORTABLE_TEST_ASSERT(context,!a->GetParent() && b->GetParent()==f.device.get()); AT_PORTABLE_TEST_ASSERT(context,std::string(f.device->GetBusTag())=="idebus" && std::string(f.device->GetSupportedType(0))=="harddisk" && !f.device->GetSupportedType(1)); } return true;
}
bool ATTestAltirraSIDEOwnership(ATPortableTestContext& context) {
	Machine a,b; auto d=a.Disk(); a.device->AddChildDevice(d); b.device->AddChildDevice(d); a.device->AddChildDevice(nullptr); a.device->RemoveChildDevice(nullptr); b.device->RemoveChildDevice(nullptr); vdfastvector<IATDevice *> children; b.device->GetChildDevices(children); AT_PORTABLE_TEST_ASSERT(context,children.empty() && d->GetParent()==a.device.get()); return true;
}
bool ATTestAltirraSIDEReadWrite(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2); auto d=f.Disk(); f.Ready(); f.Format8(); f.LBA(1); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&8); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(0x37,1)); f.LBA(3); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x30)&8); const auto out=Output(); f.Data(out); f.Wait(); AT_PORTABLE_TEST_ASSERT(context,f.Stored(*d,3)==out && !(f.Reg(7)&0x89)); } return true;
}
bool ATTestAltirraSIDEMultiSector(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2); auto d=f.Disk(); f.Ready(); f.Format8(); f.LBA(1,3); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x30)&8); const auto out=Output(3); f.Data(out); f.Wait(); f.LBA(1,3); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&8); AT_PORTABLE_TEST_ASSERT(context,f.Data(1536)==out && f.Stored(*d,1,3)==out); } return true;
}
bool ATTestAltirraSIDEReadOnly(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2); auto d=f.Disk(0x37,true); f.Ready(); f.Format8(); f.LBA(1); AT_PORTABLE_TEST_ASSERT(context,(f.Command(0x30)&0x89)==1); f.Data(Output()); AT_PORTABLE_TEST_ASSERT(context,f.Stored(*d,1)==Machine::Expected(0x37,1)); } return true;
}
bool ATTestAltirraSIDEWordPIO(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2); f.Disk(); f.Ready(); f.LBA(1); f.Command(0x20); const auto all=Machine::Expected(0x37,1),low=f.Data(256); for(unsigned i=0;i<256;++i) AT_PORTABLE_TEST_ASSERT(context,low[i]==all[i*2]); AT_PORTABLE_TEST_ASSERT(context,!(f.Reg(7)&8)); } return true;
}
bool ATTestAltirraSIDEDebugPeek(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2); f.Disk(); f.Ready(); f.Format8(); f.LBA(1); f.Command(0x20); for(unsigned i=0;i<8;++i) AT_PORTABLE_TEST_ASSERT(context,f.Debug(0xD5F0)==0x38); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(0x37,1)); } return true;
}
bool ATTestAltirraSIDEResetAliases(ATPortableTestContext& context) {
	for(bool v2:{false,true}) for(uint16 a:{uint16(0xD5F8),uint16(0xD5F9),uint16(0xD5FA),uint16(0xD5FB)}) { Machine f(v2); f.Disk(); f.Write(a,1); AT_PORTABLE_TEST_ASSERT(context,f.Reg(7)==((!v2 || a==0xD5F8) ? 0x50 : 0xD0)); } return true;
}
bool ATTestAltirraSIDEIDEDisable(ATPortableTestContext& context) {
	Machine f; f.Disk(); f.Ready(); for(uint16 a:{uint16(0xD5F8),uint16(0xD5F9),uint16(0xD5FA),uint16(0xD5FB)}) { f.Write(a,0x81); AT_PORTABLE_TEST_ASSERT(context,f.Reg(7)==0xEA && f.Debug(0xD5F7)==0xEA); f.Write(a,1); AT_PORTABLE_TEST_ASSERT(context,f.Reg(7)==0x50); } return true;
}
bool ATTestAltirraSIDEHotRemoval(ATPortableTestContext& context) {
	Machine f; auto d=f.Disk(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD5F9)==1); f.Write(0xD5F9,1); f.Ready(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD5F9)==0); f.Format8(); f.LBA(1); f.Command(0x20); f.device->RemoveChildDevice(d); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD5F9)==1 && f.Reg(0)==0xFF); f.Write(0xD5F9,1); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD5F9)==1); f.device->AddChildDevice(d); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD5F9)==1); f.Write(0xD5F9,1); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD5F9)==0); return true;
}
bool ATTestAltirraSIDEColdReset(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2); f.Disk(); f.Ready(); f.Format8(); f.LBA(1); f.Command(0x20); f.device->ColdReset(); AT_PORTABLE_TEST_ASSERT(context,f.Reg(0)==0xD0 && f.Read(0xA000)==Machine::Pattern(32*8192)); f.Ready(); AT_PORTABLE_TEST_ASSERT(context,!(f.Reg(7)&8)); if(v2) AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD5F9)==0); } return true;
}
bool ATTestAltirraSIDECPU(ATPortableTestContext& context) {
	Machine f; f.Disk(); f.Ready(); f.Format8(); f.LBA(1); f.core->Load(0x2000,{0xA9,0x20,0x8D,0xF7,0xD5,0xAD,0xF7,0xD5,0x30,0xFB,0xAD,0xF0,0xD5,0x8D,0,0x60,0x4C,0x10,0x20}); f.core->Prepare(); AT_PORTABLE_TEST_ASSERT(context,f.core->RunCycles(1000) && f.core->mRAM[0x6000]==0x38); return true;
}
bool ATTestAltirraSIDEInitIdempotent(ATPortableTestContext& context) {
	Machine f; f.device->SetSDXEnabled(true); f.SDX(17); f.device->Init(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==Machine::Pattern(17*8192)); f.Stop(); VDRegistryAppKey profile("SIDE idempotent shutdown"); f.manager.SaveSettings(profile); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==0xEA); return true;
}
bool ATTestAltirraSIDEUninitialized(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2,false); f.device->SetSDXEnabled(true); f.device->ResetCartBank(); f.device->ColdReset(); f.device->Shutdown(); f.device->Shutdown(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==0xEA); } return true;
}
bool ATTestAltirraSIDEMissingServices(ATPortableTestContext& context) {
	for(unsigned missing=0;missing<5;++missing) { Machine f(true,false); f.device->SetManager(&f.manager); f.Bind(*f.device); if(missing==0) f.device->InitMemMap(nullptr); if(missing==1) f.device->InitScheduling(nullptr,nullptr); if(missing==2) f.device->InitFirmware(nullptr); if(missing==3) f.device->InitCartridge(nullptr); if(missing==4) f.manager.RegisterService<IATDeviceStorageManager>(nullptr); bool rejected=false; try { f.device->Init(); } catch(const MyError&) { rejected=true; } AT_PORTABLE_TEST_ASSERT(context,rejected); } return true;
}
bool ATTestAltirraSIDERestart(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2); auto d=f.Disk(); f.Stop(); AT_PORTABLE_TEST_ASSERT(context,!d->GetParent() && !f.port.IsLeftMapped()); f.Restart(); f.device->AddChildDevice(d); f.Ready(); f.Format8(); f.LBA(1); f.Command(0x20); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(0x37,1)); } return true;
}
bool ATTestAltirraSIDECartridgeRebind(ATPortableTestContext& context) {
	ATCartridgePort other; Machine f; f.device->InitCartridge(&f.port); f.device->InitCartridge(&other); AT_PORTABLE_TEST_ASSERT(context,!f.port.IsLeftMapped() && other.IsLeftMapped()); f.Stop(); AT_PORTABLE_TEST_ASSERT(context,!other.IsLeftMapped()); return true;
}
bool ATTestAltirraSIDEInitialCCTLGate(ATPortableTestContext& context) {
	Machine f(true,false); f.device->SetManager(&f.manager); f.Bind(*f.device); f.port.EnableCarts(true,true,false); f.device->Init(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD5FC)==0xEA); f.port.EnableCarts(true,true,true); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD5FC)==' '); return true;
}
bool ATTestAltirraSIDEDirectDestruction(ATPortableTestContext& context) {
	Machine f; f.Stop(); vdrefptr<IATDevice> d; g_ATDeviceDefSIDE2.mpFactoryFn({},~d); f.device=static_cast<ATSIDEEmulator *>(d.get()); d=nullptr; f.device->SetManager(&f.manager); f.Bind(*f.device); f.device->Init(); f.device->ColdReset(); auto disk=f.Disk(); f.Unlock(0x80); f.Unlock(0x30); f.device=nullptr; f.Tick(1000); VDRegistryAppKey profile("SIDE destruction"); f.manager.SaveSettings(profile); AT_PORTABLE_TEST_ASSERT(context,!disk->GetParent() && !f.port.IsLeftMapped() && f.Read(0xD5FC)==0xEA && f.Read(0xA000)==0xEA); return true;
}
