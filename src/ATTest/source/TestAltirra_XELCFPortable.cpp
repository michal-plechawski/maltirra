#include <at/attest/portabletest.h>
#include "xelcfportablefixture.h"
using namespace XELCFPortable;
bool ATTestAltirraXELCFInterfaces(ATPortableTestContext& context) {
	for(bool v3:{false,true}) { Machine f(v3); ATDeviceInfo info {}; f.device->GetDeviceInfo(info);
		AT_PORTABLE_TEST_ASSERT(context,info.mpDef==(v3?&g_ATDeviceDefXELCF3:&g_ATDeviceDefXELCF));
		const uint32 ids[]={IATDeviceScheduling::kTypeID,IATDeviceMemMap::kTypeID,IATDeviceIndicators::kTypeID,IATDeviceParent::kTypeID,IATDeviceSnapshot::kTypeID,ATIDEEmulator::kTypeID};
		for(auto iid:ids) AT_PORTABLE_TEST_ASSERT(context,f.device->AsInterface(iid));
		AT_PORTABLE_TEST_ASSERT(context,bool(f.device->AsInterface(IATDeviceButtons::kTypeID))==v3 && !f.device->AsInterface(0x12345678));
		AT_PORTABLE_TEST_ASSERT(context,f.device->GetDeviceBus(0) && !f.device->GetDeviceBus(1));
	}
	return true;
}
bool ATTestAltirraXELCFMappedRanges(ATPortableTestContext& context) {
	Machine f; uint32 lo=0,hi=0; AT_PORTABLE_TEST_ASSERT(context,f.device->GetMappedRange(0,lo,hi) && lo==0xD1C0 && hi==0xD1C7);
	AT_PORTABLE_TEST_ASSERT(context,f.device->GetMappedRange(1,lo,hi) && lo==0xD1E0 && hi==0xD1E7 && !f.device->GetMappedRange(2,lo,hi)); return true;
}
bool ATTestAltirraXELCFEmptyBus(ATPortableTestContext& context) {
	for(bool v3:{false,true}) { Machine f(v3); vdfastvector<IATDevice *> children; f.device->GetChildDevices(children);
		AT_PORTABLE_TEST_ASSERT(context,children.empty());
		for(unsigned r=0;r<8;++r) AT_PORTABLE_TEST_ASSERT(context,f.Reg(uint8(r))==0xFF && f.Read(uint16(0xD1C0+r))==(v3?0xBF:0xFF));
	}
	return true;
}
bool ATTestAltirraXELCFChildren(ATPortableTestContext& context) {
	Machine f; auto a=f.Disk(0x10),b=f.Disk(0x20),c=f.Disk(0x30); vdfastvector<IATDevice *> children; f.device->GetChildDevices(children);
	AT_PORTABLE_TEST_ASSERT(context,children.size()==2 && children[0]==static_cast<IATDevice *>(a.get()) && children[1]==static_cast<IATDevice *>(b.get()) && !c->GetParent());
	f.device->RemoveChildDevice(a); children.clear(); f.device->GetChildDevices(children);
	AT_PORTABLE_TEST_ASSERT(context,children.size()==1 && children[0]==static_cast<IATDevice *>(b.get()) && !a->GetParent());
	f.device->AddChildDevice(c); AT_PORTABLE_TEST_ASSERT(context,c->GetParent()==f.device.get()); return true;
}
bool ATTestAltirraXELCFOwnership(ATPortableTestContext& context) {
	Machine a,b; auto disk=a.Disk(); a.device->AddChildDevice(disk); b.device->AddChildDevice(disk); a.device->AddChildDevice(nullptr); a.device->RemoveChildDevice(nullptr);
	vdfastvector<IATDevice *> children; a.device->GetChildDevices(children); AT_PORTABLE_TEST_ASSERT(context,children.size()==1 && disk->GetParent()==a.device.get());
	children.clear(); b.device->GetChildDevices(children); AT_PORTABLE_TEST_ASSERT(context,children.empty()); return true;
}
bool ATTestAltirraXELCFReadWrite(ATPortableTestContext& context) {
	for(bool v3:{false,true}) { Machine f(v3); auto d=f.Disk(); f.Format8(); f.LBA(1);
		AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&8); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(0x37,1));
		f.LBA(3); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x30)&8); auto data=Output(); f.Data(data); f.Wait();
		AT_PORTABLE_TEST_ASSERT(context,f.Stored(*d,3)==data && !(f.Reg(7)&0x89));
	}
	return true;
}
bool ATTestAltirraXELCFMultiSector(ATPortableTestContext& context) {
	Machine f; auto d=f.Disk(); f.Format8(); f.LBA(1,3); f.Command(0x30); auto data=Output(3); f.Data(data); f.Wait();
	f.LBA(1,3); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&8); AT_PORTABLE_TEST_ASSERT(context,f.Data(3*512)==data && f.Stored(*d,1,3)==data); return true;
}
bool ATTestAltirraXELCFReadOnly(ATPortableTestContext& context) {
	Machine f; auto d=f.Disk(0x37,true); f.Format8(); f.LBA(1);
	AT_PORTABLE_TEST_ASSERT(context,(f.Command(0x30)&0x89)==1); f.Data(Output()); AT_PORTABLE_TEST_ASSERT(context,f.Stored(*d,1)==Machine::Expected(0x37,1)); return true;
}
bool ATTestAltirraXELCFMasterSlave(ATPortableTestContext& context) {
	Machine f; f.Disk(0x10); f.Disk(0x40);
	for(unsigned slot=0;slot<2;++slot) { f.Format8(slot); f.LBA(1,1,slot); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&8);
		AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(slot?0x40:0x10,1));
	}
	return true;
}
bool ATTestAltirraXELCFSlaveOnly(ATPortableTestContext& context) {
	Machine f; auto a=f.Disk(0x10); f.Disk(0x40); f.device->RemoveChildDevice(a); f.Format8(1); f.LBA(1,1,1);
	AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&8); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(0x40,1)); return true;
}
bool ATTestAltirraXELCFDebugPeek(ATPortableTestContext& context) {
	for(bool v3:{false,true}) { Machine f(v3); f.Disk(); f.Format8(); f.LBA(1); f.Command(0x20);
		for(unsigned i=0;i<8;++i) { AT_PORTABLE_TEST_ASSERT(context,f.Debug(0xD1E0)==0x38); f.Debug(uint16(0xD1C0+i)); }
		AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(0x37,1));
	}
	return true;
}
bool ATTestAltirraXELCFResetRead(ATPortableTestContext& context) {
	for(bool v3:{false,true}) for(unsigned r=0;r<8;++r) { Machine f(v3); f.Disk(); f.Format8(); f.LBA(1); f.Command(0x20); f.Read(uint16(0xD1C0+r));
		AT_PORTABLE_TEST_ASSERT(context,bool(f.Reg(7)&8)==v3);
	}
	return true;
}
bool ATTestAltirraXELCFResetWrite(ATPortableTestContext& context) {
	for(bool v3:{false,true}) for(uint8 value:{uint8(0),uint8(1)}) { Machine f(v3); f.Disk(); f.Format8(); f.LBA(1); f.Command(0x20); f.Write(0xD1C0,value);
		AT_PORTABLE_TEST_ASSERT(context,bool(f.Reg(7)&8)==(v3 && value));
	}
	return true;
}
bool ATTestAltirraXELCFResetSelection(ATPortableTestContext& context) {
	for(bool v3:{false,true}) { Machine f(v3); f.Disk(0x10); f.Disk(0x40); f.Select(1); if(v3) f.Write(0xD1C0,0); else f.Read(0xD1C0);
		AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&8); AT_PORTABLE_TEST_ASSERT(context,f.Reg(0)==0x10);
	}
	return true;
}
bool ATTestAltirraXELCFSwapLatch(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.device->GetSupportedButtons()==(UINT32_C(1)<<kATDeviceButton_XELCFSwap) && f.Read(0xD1C0)==0xBF);
	f.device->ActivateButton(kATDeviceButton_XELCFSwap,true); f.device->ActivateButton(kATDeviceButton_XELCFSwap,false);
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD1C0)==0x3F && !f.device->IsButtonDepressed(kATDeviceButton_XELCFSwap));
	f.Write(0xD1C0,1); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD1C0)==0xBF);
	Machine v2(false); v2.device->ActivateButton(kATDeviceButton_XELCFSwap,true);
	AT_PORTABLE_TEST_ASSERT(context,!v2.device->GetSupportedButtons() && !v2.device->IsButtonDepressed(kATDeviceButton_XELCFSwap)); return true;
}
bool ATTestAltirraXELCFSwapHeld(ATPortableTestContext& context) {
	Machine f; f.device->ActivateButton(kATDeviceButton_XELCFSwap,true); f.Write(0xD1C0,1);
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD1C0)==0x3F && f.device->IsButtonDepressed(kATDeviceButton_XELCFSwap));
	f.device->ColdReset(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD1C0)==0x3F);
	f.device->ActivateButton(kATDeviceButton_XELCFSwap,false); f.Write(0xD1C0,1); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD1C0)==0xBF); return true;
}
bool ATTestAltirraXELCFCPU(ATPortableTestContext& context) {
	Machine f; f.Disk(); f.Format8(); f.LBA(1);
	f.core->Load(0x2000,{0xA9,0x20,0x8D,0xE7,0xD1,0xAD,0xE7,0xD1,0x30,0xFB,0xAD,0xE0,0xD1,0x8D,0,0x60,0x4C,0x10,0x20}); f.core->Prepare();
	AT_PORTABLE_TEST_ASSERT(context,f.core->RunCycles(1000)); AT_PORTABLE_TEST_ASSERT(context,f.core->mRAM[0x6000]==0x38); return true;
}
bool ATTestAltirraXELCFPassThrough(ATPortableTestContext& context) {
	Machine f; f.core->mRAM[0xD1D0]=0x69; AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD1D0)==0x69);
	f.Write(0xD1D0,0xA6); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD1D0)==0xA6);
	f.Write(0xD1E6,0xE0); AT_PORTABLE_TEST_ASSERT(context,f.core->mRAM[0xD1E6]==0xE0); return true;
}
bool ATTestAltirraXELCFShutdown(ATPortableTestContext& context) {
	Machine f; auto d=f.Disk(); f.Format8(); f.LBA(1); f.Command(0x20); f.device->ActivateButton(kATDeviceButton_XELCFSwap,true);
	f.device->Shutdown(); f.device->Shutdown(); f.Tick(10000);
	AT_PORTABLE_TEST_ASSERT(context,!d->GetParent() && !f.device->IsButtonDepressed(kATDeviceButton_XELCFSwap) && f.Read(0xD1C0)==0xEA); f.Stop(); return true;
}
bool ATTestAltirraXELCFUninitialized(ATPortableTestContext& context) {
	vdrefptr<ATXELCFEmulator> d {new ATXELCFEmulator(true)}; d->ColdReset(); d->Shutdown(); d->Shutdown();
	AT_PORTABLE_TEST_ASSERT(context,!d->IsButtonDepressed(kATDeviceButton_XELCFSwap)); return true;
}
bool ATTestAltirraXELCFNoIndicators(ATPortableTestContext& context) {
	Machine f(true,false); f.Disk(); f.Format8(); f.LBA(1); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&8);
	AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(0x37,1)); return true;
}
