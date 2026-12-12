#include <at/attest/portabletest.h>
#include "pbidiskportablefixture.h"
using namespace PBIDiskPortable;
bool ATTestAltirraPBIDiskInterfaces(ATPortableTestContext& context) {
	auto f=std::make_unique<CioMachine>(); ATDeviceInfo info {}; f->mount.device->GetDeviceInfo(info);
	const uint32 ids[]={IATDeviceMemMap::kTypeID,IATDevicePBIConnection::kTypeID,IATDeviceSIO::kTypeID};
	for(auto iid:ids) AT_PORTABLE_TEST_ASSERT(context,f->mount.device->AsInterface(iid));
	AT_PORTABLE_TEST_ASSERT(context,info.mpDef==&g_ATDeviceDefPBIDisk && f->mount.device->IsSaveStateAgnostic() && !f->mount.device->AsInterface(0x12345678));
	AT_PORTABLE_TEST_ASSERT(context,(info.mpDef->mFlags&(kATDeviceDefFlag_Internal|kATDeviceDefFlag_Hidden))==(kATDeviceDefFlag_Internal|kATDeviceDefFlag_Hidden)); return true;
}
bool ATTestAltirraPBIDiskFirmware(ATPortableTestContext& context) {
	auto f=std::make_unique<CioMachine>();
	AT_PORTABLE_TEST_ASSERT(context,f->cio.Mem(0xD803)==0x80 && f->cio.Mem(0xD80B)==0x91 && f->cio.Mem(0xD805)==0x4C && f->cio.Mem(0xD808)==0x4C);
	for(unsigned i=0;i<6;++i) { const auto entry=f->Entry(i); AT_PORTABLE_TEST_ASSERT(context,entry>=0xD800 && entry<0xDC00 && f->cio.Mem(entry)==0x8D && f->cio.Word(entry+1)==0xDCE0+i); }
	for(unsigned a=0xDC00;a<0xE000;++a) AT_PORTABLE_TEST_ASSERT(context,f->cio.Mem(uint16(a))==0xFF); return true;
}
bool ATTestAltirraPBIDiskMappedRange(ATPortableTestContext& context) {
	auto f=std::make_unique<CioMachine>(); uint32 lo=0,hi=0;
	AT_PORTABLE_TEST_ASSERT(context,f->mount.device->GetMappedRange(0,lo,hi) && lo==0xD800 && hi==0xDFFF && !f->mount.device->GetMappedRange(1,lo,hi)); return true;
}
bool ATTestAltirraPBIDiskStatus(ATPortableTestContext& context) {
	auto f=std::make_unique<CioMachine>(); ATPBIDeviceInfo info {}; f->mount.device->GetPBIDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context,info.mDeviceId==0x80 && !info.mbHasIrq);
	for(unsigned v=0;v<256;++v) for(bool debug:{false,true}) AT_PORTABLE_TEST_ASSERT(context,f->mount.device->ReadPBIStatus(uint8(v),debug)==v); return true;
}
bool ATTestAltirraPBIDiskSelection(ATPortableTestContext& context) {
	auto f=std::make_unique<CioMachine>(); const auto signature=f->cio.Mem(0xD803); f->mount.Select(0);
	AT_PORTABLE_TEST_ASSERT(context,!f->mount.device->IsPBIOverlayActive() && !f->mount.pbi.IsROMOverlayActive() && f->cio.Mem(0xD803)==0xEA);
	f->mount.Select(0x81); AT_PORTABLE_TEST_ASSERT(context,f->mount.device->IsPBIOverlayActive() && f->cio.Mem(0xD803)==signature);
	f->mount.Select(1); AT_PORTABLE_TEST_ASSERT(context,!f->mount.device->IsPBIOverlayActive()); return true;
}
bool ATTestAltirraPBIDiskControlWrites(ATPortableTestContext& context) {
	auto f=std::make_unique<CioMachine>(); f->cio.h.mMMU.SetBankRegister(0xFE); // expose underlying RAM when the PBI overlay is deselected
	f->cio.h.mRAM[0xDCE7]=0x69; f->cio.Mem(0xDCE7,0xA6);
	AT_PORTABLE_TEST_ASSERT(context,f->cio.h.mRAM[0xDCE7]==0x69); f->mount.Select(0); f->cio.Mem(0xDCE7,0xA6);
	AT_PORTABLE_TEST_ASSERT(context,f->cio.h.mRAM[0xDCE7]==0xA6); return true;
}
bool ATTestAltirraPBIDiskReadOnly(ATPortableTestContext& context) {
	auto f=std::make_unique<CioMachine>(); const auto c=f->cio.Mem(0xD803); f->cio.Mem(0xD803,uint8(~c));
	AT_PORTABLE_TEST_ASSERT(context,f->cio.Mem(0xD803)==c); return true;
}
bool ATTestAltirraPBIDiskReset(ATPortableTestContext& context) {
	auto f=std::make_unique<CioMachine>(); f->mount.pbi.WarmReset(); AT_PORTABLE_TEST_ASSERT(context,!f->mount.device->IsPBIOverlayActive());
	f->mount.Select(); f->mount.pbi.ColdReset(); AT_PORTABLE_TEST_ASSERT(context,!f->mount.device->IsPBIOverlayActive()); return true;
}
bool ATTestAltirraPBIDiskMissingServices(ATPortableTestContext& context) {
	auto f=std::make_unique<CIOPortable::Machine>(); Mount mount(f->h.mMemory,f->h.mIRQ); mount.Select();
	for(unsigned i=0;i<7;++i) f->Mem(uint16(0xDCE0+i),0xA6); f->Mem(0xDCEF,0x69);
	AT_PORTABLE_TEST_ASSERT(context,f->Mem(0xD803)==0x80); return true;
}
bool ATTestAltirraPBIDiskShutdown(ATPortableTestContext& context) {
	auto f=std::make_unique<CioMachine>(); f->mount.device->Shutdown(); f->mount.device->Shutdown();
	AT_PORTABLE_TEST_ASSERT(context,!f->mount.pbi.IsROMOverlayActive() && !f->mount.device->IsPBIOverlayActive() && f->cio.Mem(0xD803)==0xEA); f->mount.Stop(); return true;
}
bool ATTestAltirraPBIDiskUninitialized(ATPortableTestContext& context) {
	vdrefptr<ATPBIDiskEmulator> d {new ATPBIDiskEmulator}; d->SelectPBIDevice(true); d->Shutdown(); d->Shutdown();
	AT_PORTABLE_TEST_ASSERT(context,!d->IsPBIOverlayActive() && d->IsSaveStateAgnostic()); return true;
}
bool ATTestAltirraPBIDiskInitOrder(ATPortableTestContext& context) {
	auto f=std::make_unique<CIOPortable::Machine>(); ATPBIManager pbi; pbi.Init(&f->h.mMemory,&f->h.mIRQ); pbi.Select(0x80);
	vdrefptr<ATPBIDiskEmulator> d {new ATPBIDiskEmulator}; d->InitPBI(&pbi); d->InitMemMap(&f->h.mMemory);
	AT_PORTABLE_TEST_ASSERT(context,d->IsPBIOverlayActive() && f->Mem(0xD803)==0x80); d->Shutdown(); pbi.Shutdown(); return true;
}
