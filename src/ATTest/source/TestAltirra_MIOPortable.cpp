#include <at/attest/portabletest.h>
#include "mioportablefixture.h"
using namespace MIOPortable;

bool ATTestAltirraMIOInterfaces(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();
	const uint32 ids[]={IATDeviceMemMap::kTypeID,IATDeviceFirmware::kTypeID,IATDeviceIRQSource::kTypeID,IATDeviceScheduling::kTypeID,IATDeviceParent::kTypeID,IATDeviceIndicators::kTypeID,IATDeviceSnapshot::kTypeID};
	for(uint32 iid:ids)
		AT_PORTABLE_TEST_ASSERT(context,f->device->AsInterface(iid));
	ATDeviceInfo info {}; f->device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context,info.mpDef==&g_ATDeviceDefMIO && !f->device->AsInterface(0x12345678));
	for(unsigned i=0;i<3;++i) AT_PORTABLE_TEST_ASSERT(context,f->device->GetDeviceBus(i));
	AT_PORTABLE_TEST_ASSERT(context,!f->device->GetDeviceBus(3)); return true;
}
bool ATTestAltirraMIOSettings(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); ATPropertySet p;
	f->device->GetSettings(p); AT_PORTABLE_TEST_ASSERT(context,f->device->SetSettings(p)); return true;
}
bool ATTestAltirraMIOMappedRanges(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); uint32 lo=0,hi=0;
	AT_PORTABLE_TEST_ASSERT(context,f->device->GetMappedRange(0,lo,hi) && lo==0xD100 && hi==0xD1FF);
	AT_PORTABLE_TEST_ASSERT(context,f->device->GetMappedRange(1,lo,hi) && lo==0xD600 && hi==0xD6FF);
	AT_PORTABLE_TEST_ASSERT(context,f->device->GetMappedRange(2,lo,hi) && lo==0xD800 && hi==0xDFFF);
	AT_PORTABLE_TEST_ASSERT(context,!f->device->GetMappedRange(3,lo,hi)); return true;
}
bool ATTestAltirraMIOFirmwareBanks(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();
	for(int bank=0;bank<4;++bank) { f->Bank(bank);
		for(unsigned offset:{0,3,255,256,2047}) AT_PORTABLE_TEST_ASSERT(context,f->Read(uint16(0xD800+offset))==f->rom[bank*2048+offset]);
	}
	f->Bank(-1); AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD800)==0xEA); return true;
}
bool ATTestAltirraMIOFirmwareDecode(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();
	for(unsigned mask=1;mask<16;++mask) {
		// ROM address pins: A11=/D0*/D2 and A12=/D0*/D1.
		f->Write(0xD1FF,uint8(mask<<2)); const unsigned bank=(mask&1)?0:((mask&4)?0:1)+((mask&2)?0:2);
		AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD800)==f->rom[bank*2048]);
	}
	return true;
}
bool ATTestAltirraMIOFirmwareEPROM(ATPortableTestContext& context) {
	for(uint8 blank:{uint8(0),uint8(0xFF)}) {
		auto f=std::make_unique<Machine>(16384); std::fill_n(f->rom.begin(),8192,blank); f->Reload();
		for(int bank=0;bank<4;++bank) { f->Bank(bank); AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD800)==f->rom[8192+bank*2048]); }
	}
	auto f=std::make_unique<Machine>(16384); f->Bank(0);
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD800)==f->rom[0]); return true;
}
bool ATTestAltirraMIOFirmwareReload(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Bank(2); const uint8 c=f->Read(0xD800); f->rom[4096]^=0xFF;
	AT_PORTABLE_TEST_ASSERT(context,f->Reload() && f->Read(0xD800)==uint8(~c));
	AT_PORTABLE_TEST_ASSERT(context,!f->Reload()); return true;
}
bool ATTestAltirraMIOFirmwareMissing(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(0); f->Bank(0); const auto c=f->Read(0xD800);
	AT_PORTABLE_TEST_ASSERT(context,f->device->GetFirmwareStatus()==ATDeviceFirmwareStatus::Missing);
	AT_PORTABLE_TEST_ASSERT(context,f->firmware.GetCompatibleFirmware(kATFirmwareType_MIO)==kATFirmwareId_NoMIO);
	AT_PORTABLE_TEST_ASSERT(context,!f->device->ReloadFirmware() && f->Read(0xD800)==c); return true;
}
bool ATTestAltirraMIORAM(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();
	for(unsigned page=0;page<4096;++page) { f->Page(page); f->Write(0xD600,uint8(page)); f->Write(0xD6FF,uint8(page>>8)); }
	for(unsigned page=0;page<4096;++page) { f->Page(page); AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==uint8(page) && f->Read(0xD6FF)==uint8(page>>8)); }
	f->Page(0x1000); AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==0 && f->Read(0xD6FF)==0); return true;
}
bool ATTestAltirraMIORAMEnable(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Page(0xABC); f->Write(0xD600,0xA6); f->Page(0xABC,false);
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==0xEA); f->Write(0xD600,0x69);
	f->Page(0xABC); AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==0xA6);
	f->Page(0xABC,false); AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==0x69); return true;
}
bool ATTestAltirraMIORAMReset(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Page(0xFED); f->Write(0xD600,0xA6); f->device->WarmReset();
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==0xEA); f->Page(0xFED);
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==0xA6); f->device->ColdReset(); f->Page(0xFED);
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==0); return true;
}
bool ATTestAltirraMIORegisterAliases(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();
	for(unsigned base=0xD1C0;base<0xD1E0;base+=4) { f->Write(uint16(base+3),uint8(base)); AT_PORTABLE_TEST_ASSERT(context,f->Debug(kACIA+3)==uint8(base)); }
	for(unsigned base=0xD1E0;base<0xD200;base+=4) {
		f->Write(uint16(base),uint8(base)); f->Write(uint16(base+2),0x6A); f->Write(0xD600,uint8(base));
		f->Page(0xA00+uint8(base)); AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==uint8(base));
		f->Write(uint16(base+3),0x20); AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD800)==f->rom[6144]);
	}
	return true;
}
bool ATTestAltirraMIOPassThrough(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->core->mRAM[0xD110]=0x69;
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD110)==0x69); f->Write(0xD110,0xA6);
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD110)==0xA6); f->core->mRAM[0xD1E0]=0x37;
	AT_PORTABLE_TEST_ASSERT(context,f->Debug(0xD1E0)==0x37);
	f->Bank(1); const auto value=f->Read(0xD800); f->Write(0xD800,uint8(~value));
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD800)==value); return true;
}
bool ATTestAltirraMIOCPU(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();
	f->core->Load(0x2000,{0xA9,0x10,0x8D,0xFF,0xD1,0xAD,0,0xD8,0x8D,0,0x60,0x4C,0x0B,0x20});
	f->core->Prepare(); AT_PORTABLE_TEST_ASSERT(context,f->core->RunCycles(100));
	AT_PORTABLE_TEST_ASSERT(context,f->core->mRAM[0x6000]==f->rom[4096]); return true;
}
bool ATTestAltirraMIOShutdown(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto serial=f->AttachSerial(); f->SerialMode(); f->Write(kACIA,0xA6); f->Control(0xC0);
	AT_PORTABLE_TEST_ASSERT(context,f->irqTarget.active); f->device->Shutdown(); f->device->Shutdown(); f->Advance(10000);
	AT_PORTABLE_TEST_ASSERT(context,!f->irqTarget.active && serial->sent.empty() && !serial->onRead && !serial->onStatus);
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD800)==0xEA && f->Read(0xD600)==0xEA); f->Stop(); return true;
}
bool ATTestAltirraMIOUninitialized(ATPortableTestContext& context) {
	vdrefptr<ATMIOEmulator> d {new ATMIOEmulator}; d->Shutdown(); d->Shutdown();
	AT_PORTABLE_TEST_ASSERT(context,d->GetFirmwareStatus()==ATDeviceFirmwareStatus::Missing);
	AT_PORTABLE_TEST_ASSERT(context,!d->ReloadFirmware()); return true;
}
