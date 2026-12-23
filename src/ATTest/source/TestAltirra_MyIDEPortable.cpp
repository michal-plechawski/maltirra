#include <at/attest/portabletest.h>
#include "myideportablefixture.h"
using namespace MyIDEPortable;
bool ATTestAltirraMyIDEInterfaces(ATPortableTestContext& context) {
	for(unsigned model=0;model<4;++model) { Machine f(model); ATDeviceInfo info {}; f.device->GetDeviceInfo(info); AT_PORTABLE_TEST_ASSERT(context,info.mpDef==Definition(model) && f.device->IsUsingD5xx()==bool(model));
		for(uint32 id:{uint32(IATDeviceScheduling::kTypeID),uint32(IATDeviceMemMap::kTypeID),uint32(IATDeviceCartridge::kTypeID),uint32(IATDeviceIndicators::kTypeID),uint32(IATDeviceFirmware::kTypeID),uint32(IATDeviceParent::kTypeID),uint32(IATDeviceSnapshot::kTypeID),uint32(ATIDEEmulator::kTypeID)}) AT_PORTABLE_TEST_ASSERT(context,f.device->AsInterface(id));
		AT_PORTABLE_TEST_ASSERT(context,!f.device->AsInterface(0x12345678) && f.device->GetDeviceBus(0) && !f.device->GetDeviceBus(1));
	} return true;
}
bool ATTestAltirraMyIDEFactorySettings(ATPortableTestContext& context) {
	for(unsigned model:{2U,3U}) { Machine f(model,false); ATPropertySet p; f.device->GetSettings(p); AT_PORTABLE_TEST_ASSERT(context,p.GetUint32("cpldver")==model-1); } return true;
}
bool ATTestAltirraMyIDEMappings(ATPortableTestContext& context) {
	for(unsigned model=0;model<4;++model) { Machine f(model); uint32 lo=0,hi=0; AT_PORTABLE_TEST_ASSERT(context,f.device->GetMappedRange(0,lo,hi) && lo==f.Base() && hi==f.Base()+255 && !f.device->GetMappedRange(1,lo,hi)); } return true;
}
bool ATTestAltirraMyIDEChildren(ATPortableTestContext& context) {
	for(unsigned model=0;model<4;++model) { Machine f(model); vdfastvector<IATDevice *> children; f.device->GetChildDevices(children); AT_PORTABLE_TEST_ASSERT(context,children.empty());
		auto a=f.Disk(0x10),b=f.Disk(0x20),c=f.Disk(0x30); f.device->GetChildDevices(children); AT_PORTABLE_TEST_ASSERT(context,children.size()==(model<2 ? 2 : 1) && a->GetParent()==f.device.get() && !c->GetParent());
		f.device->RemoveChildDevice(a); AT_PORTABLE_TEST_ASSERT(context,!a->GetParent()); f.device->AddChildDevice(c); AT_PORTABLE_TEST_ASSERT(context,c->GetParent()==f.device.get());
		AT_PORTABLE_TEST_ASSERT(context,std::string(f.device->GetBusTag())=="idebus" && std::string(f.device->GetSupportedType(0))=="harddisk" && !f.device->GetSupportedType(1));
	} return true;
}
bool ATTestAltirraMyIDEOwnership(ATPortableTestContext& context) {
	Machine a(0),b(1); auto d=a.Disk(); a.device->AddChildDevice(d); b.device->AddChildDevice(d); a.device->AddChildDevice(nullptr); a.device->RemoveChildDevice(nullptr);
	vdfastvector<IATDevice *> children; a.device->GetChildDevices(children); AT_PORTABLE_TEST_ASSERT(context,children.size()==1 && d->GetParent()==a.device.get()); children.clear(); b.device->GetChildDevices(children); AT_PORTABLE_TEST_ASSERT(context,children.empty()); return true;
}
bool ATTestAltirraMyIDEReadWrite(ATPortableTestContext& context) {
	for(unsigned model=0;model<4;++model) { Machine f(model); auto d=f.Disk(); f.Power(); f.Format8(); f.LBA(1); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&8); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(0x37,1));
		f.LBA(3); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x30)&8); const auto out=Output(); f.Data(out); f.Wait(); AT_PORTABLE_TEST_ASSERT(context,f.Stored(*d,3)==out && !(f.Reg(7)&0x89));
	} return true;
}
bool ATTestAltirraMyIDEMultiSector(ATPortableTestContext& context) {
	for(unsigned model=0;model<4;++model) { Machine f(model); auto d=f.Disk(); f.Power(); f.Format8(); f.LBA(1,3); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x30)&8); const auto out=Output(3); f.Data(out); f.Wait(); f.LBA(1,3); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&8); AT_PORTABLE_TEST_ASSERT(context,f.Data(1536)==out && f.Stored(*d,1,3)==out); } return true;
}
bool ATTestAltirraMyIDEMasterSlave(ATPortableTestContext& context) {
	for(unsigned model:{0U,1U}) { Machine f(model); f.Disk(0x10); f.Disk(0x40); for(unsigned slot=0;slot<2;++slot) { f.Format8(slot); f.LBA(1,1,slot); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&8); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(slot ? 0x40 : 0x10,1)); } } return true;
}
bool ATTestAltirraMyIDESlaveOnly(ATPortableTestContext& context) {
	for(unsigned model:{0U,1U}) { Machine f(model); auto d=f.Disk(); f.Disk(0x40); f.device->RemoveChildDevice(d); f.Format8(1); f.LBA(1,1,1); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&8); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(0x40,1)); } return true;
}
bool ATTestAltirraMyIDEReadOnly(ATPortableTestContext& context) {
	for(unsigned model=0;model<4;++model) { Machine f(model); auto d=f.Disk(0x37,true); f.Power(); f.Format8(); f.LBA(1); AT_PORTABLE_TEST_ASSERT(context,(f.Command(0x30)&0x89)==1); f.Data(Output()); AT_PORTABLE_TEST_ASSERT(context,f.Stored(*d,1)==Machine::Expected(0x37,1)); } return true;
}
bool ATTestAltirraMyIDEWordPIO(ATPortableTestContext& context) {
	for(unsigned model=0;model<4;++model) { Machine f(model); f.Disk(); f.Power(); f.LBA(1); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&8); const auto all=Machine::Expected(0x37,1),low=f.Data(256); for(unsigned i=0;i<256;++i) AT_PORTABLE_TEST_ASSERT(context,low[i]==all[i*2]); AT_PORTABLE_TEST_ASSERT(context,!(f.Reg(7)&8)); } return true;
}
bool ATTestAltirraMyIDEDebugPeek(ATPortableTestContext& context) {
	for(unsigned model=0;model<4;++model) { Machine f(model); f.Disk(); f.Power(); f.Format8(); f.LBA(1); f.Command(0x20); for(unsigned i=0;i<8;++i) AT_PORTABLE_TEST_ASSERT(context,f.Debug(f.Base())==0x38); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(0x37,1)); } return true;
}
bool ATTestAltirraMyIDELegacyDecode(ATPortableTestContext& context) {
	for(unsigned model:{0U,1U}) { Machine f(model); f.Disk(); f.Format8(); f.LBA(1); f.Write(f.Base()+0xFF,0x20); AT_PORTABLE_TEST_ASSERT(context,!(f.Reg(7)&8) && f.Read(f.Base()+0xF8)==0xFF); f.Command(0x20); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(0x37,1)); } return true;
}
bool ATTestAltirraMyIDECPLDDataWindow(ATPortableTestContext& context) {
	Machine f(3); auto d=f.Disk(); f.Power(); f.Format8(); f.LBA(1); f.Command(0x20); for(unsigned i=0;i<8;++i) AT_PORTABLE_TEST_ASSERT(context,f.Debug(0xD540)==0x38); AT_PORTABLE_TEST_ASSERT(context,f.Data(512,0xD57F)==Machine::Expected(0x37,1));
	f.LBA(3); f.Command(0x30); const auto out=Output(); f.Data(out,0xD540); f.Wait(); AT_PORTABLE_TEST_ASSERT(context,f.Stored(*d,3)==out);
	Machine old(2); old.Disk(); old.Power(); old.Format8(); old.LBA(1); old.Command(0x20); AT_PORTABLE_TEST_ASSERT(context,old.Read(0xD540)==0xEA && old.Data(512)==Machine::Expected(0x37,1)); return true;
}
bool ATTestAltirraMyIDECFPowerSequence(ATPortableTestContext& context) {
	for(unsigned model:{2U,3U}) { Machine f(model); f.Disk(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD508)==0x9F && f.Reg(7)==0xFF); f.Write(0xD50E,3); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD508)==0xBF); f.Write(0xD50E,2); f.Write(0xD50E,3); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD508)==0xFF && f.Reg(7)==0x50); f.Write(0xD50E,2); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD508)==0xFF); f.Write(0xD50E,0); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD508)==0x9F && f.Reg(7)==0xFF); } return true;
}
bool ATTestAltirraMyIDEEmptyPowerLatches(ATPortableTestContext& context) {
	for(unsigned model:{2U,3U}) { Machine f(model); f.Write(0xD50E,3); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD508)==0x1F); f.Disk(); f.Write(0xD50E,3); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD508)==0x9F); f.Power(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD508)==0xFF); } return true;
}
bool ATTestAltirraMyIDEHotRemoval(ATPortableTestContext& context) {
	for(unsigned model:{2U,3U}) { Machine f(model); auto d=f.Disk(); f.Power(); f.Format8(); f.LBA(1); f.Command(0x20); f.device->RemoveChildDevice(d); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD508)==0x1F && f.Reg(0)==0xFF); f.device->AddChildDevice(d); f.Write(0xD50E,3); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD508)==0x9F); f.Power(); f.Format8(); f.LBA(1); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&8); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(0x37,1)); } return true;
}
bool ATTestAltirraMyIDEColdReset(ATPortableTestContext& context) {
	for(unsigned model=0;model<4;++model) { Machine f(model); f.Disk(); f.Power(); f.Format8(); f.LBA(1); f.Command(0x20); f.device->ColdReset(); f.Power(); AT_PORTABLE_TEST_ASSERT(context,!(f.Reg(7)&8)); f.LBA(1); f.Command(0x20); const auto low=f.Data(256),expected=Machine::Expected(0x37,1); for(unsigned i=0;i<256;++i) AT_PORTABLE_TEST_ASSERT(context,low[i]==expected[i*2]); AT_PORTABLE_TEST_ASSERT(context,!(f.Reg(7)&8)); } return true;
}
bool ATTestAltirraMyIDEInitIdempotent(ATPortableTestContext& context) {
	Machine f; f.Control(0x70); f.Page(false,3); f.Write(0xA123,0xA6); f.device->Init(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA123)==0xA6); return true;
}
bool ATTestAltirraMyIDEUninitialized(ATPortableTestContext& context) {
	for(unsigned model=0;model<4;++model) { Machine f(model,false); f.device->ColdReset(); f.device->Shutdown(); f.device->Shutdown(); AT_PORTABLE_TEST_ASSERT(context,f.Read(f.Base())==0xEA); } return true;
}
bool ATTestAltirraMyIDEMissingServices(ATPortableTestContext& context) {
	for(unsigned missing=0;missing<4;++missing) { Machine f(3,false); f.Bind(*f.device); if(missing==0) f.device->InitMemMap(nullptr); if(missing==1) f.device->InitScheduling(nullptr,nullptr); if(missing==2) f.device->InitFirmware(nullptr); if(missing==3) f.device->InitCartridge(nullptr); bool rejected=false; try { f.device->Init(); } catch(const MyError&) { rejected=true; } AT_PORTABLE_TEST_ASSERT(context,rejected); } return true;
}
bool ATTestAltirraMyIDERestart(ATPortableTestContext& context) {
	for(unsigned model=0;model<4;++model) { Machine f(model); auto d=f.Disk(); f.Stop(); AT_PORTABLE_TEST_ASSERT(context,!d->GetParent() && f.Read(f.Base())==0xEA); f.Restart(); f.device->AddChildDevice(d); f.Power(); f.Format8(); f.LBA(1); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&8); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(0x37,1)); ATPropertySet p; f.device->GetSettings(p); if(model>=2) AT_PORTABLE_TEST_ASSERT(context,p.GetUint32("cpldver")==model-1); } return true;
}
bool ATTestAltirraMyIDECartridgeRebind(ATPortableTestContext& context) {
	ATCartridgePort other; Machine f; f.device->InitCartridge(&f.port); f.device->InitCartridge(&other); AT_PORTABLE_TEST_ASSERT(context,!f.port.IsLeftMapped() && other.IsLeftMapped()); f.Stop(); AT_PORTABLE_TEST_ASSERT(context,!other.IsLeftMapped()); return true;
}
bool ATTestAltirraMyIDEDirectDestruction(ATPortableTestContext& context) {
	Machine f; f.Stop(); vdrefptr<IATDevice> d; g_ATDeviceDefMyIDE2.mpFactoryFn(Settings(3),~d); f.device=static_cast<ATMyIDEEmulator *>(d.get()); d=nullptr; f.device->SetManager(&f.manager); f.Bind(*f.device); f.device->Init(); auto disk=f.Disk(); f.Control(0); f.Unlock(0x80); f.Unlock(0x30); f.device=nullptr; f.Tick(1000);
	AT_PORTABLE_TEST_ASSERT(context,!disk->GetParent() && !f.port.IsLeftMapped() && f.Read(0xD500)==0xEA && f.Read(0xA000)==0xEA); return true;
}
