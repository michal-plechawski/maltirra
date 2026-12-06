#include <at/attest/portabletest.h>
#include "blackboxportablefixture.h"
using namespace BlackBoxPortable;

bool ATTestAltirraBlackBoxInterfaces(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();
	const uint32 ids[]={IATDeviceMemMap::kTypeID,IATDeviceFirmware::kTypeID,IATDeviceIRQSource::kTypeID,IATDeviceScheduling::kTypeID,IATDeviceButtons::kTypeID,IATDeviceParent::kTypeID,IATDeviceSnapshot::kTypeID,ATVIA6522Emulator::kTypeID};
	for(uint32 iid:ids)
		AT_PORTABLE_TEST_ASSERT(context,f->device->AsInterface(iid));
	ATDeviceInfo info {}; f->device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context,info.mpDef==&g_ATDeviceDefBlackBox && !f->device->AsInterface(0x12345678));
	for(unsigned i=0;i<4;++i) AT_PORTABLE_TEST_ASSERT(context,f->device->GetDeviceBus(i));
	AT_PORTABLE_TEST_ASSERT(context,!f->device->GetDeviceBus(4)); return true;
}
bool ATTestAltirraBlackBoxSettings(ATPortableTestContext& context) {
	for(unsigned ram:{8,32,64}) { Config c; c.ramSize=ram; c.dips=0x65; c.blockSize=256;
		auto f=std::make_unique<Machine>(c); ATPropertySet p; f->device->GetSettings(p);
		AT_PORTABLE_TEST_ASSERT(context,p.GetUint32("ramsize")==ram && p.GetUint32("dipsw")==0x65 && p.GetUint32("blksize")==256);
	}
	return true;
}
bool ATTestAltirraBlackBoxMappedRanges(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); uint32 lo=0,hi=0;
	AT_PORTABLE_TEST_ASSERT(context,f->device->GetMappedRange(0,lo,hi) && lo==0xD100 && hi==0xD1FF);
	AT_PORTABLE_TEST_ASSERT(context,f->device->GetMappedRange(1,lo,hi) && lo==0xD600 && hi==0xD6FF);
	AT_PORTABLE_TEST_ASSERT(context,f->device->GetMappedRange(2,lo,hi) && lo==0xD800 && hi==0xDFFF);
	AT_PORTABLE_TEST_ASSERT(context,!f->device->GetMappedRange(3,lo,hi)); return true;
}
bool ATTestAltirraBlackBoxFirmwareBanks(ATPortableTestContext& context) {
	for(unsigned size:{16384,32768,65536}) {
		Config c; c.romSize=size; auto f=std::make_unique<Machine>(c);
		AT_PORTABLE_TEST_ASSERT(context,f->device->GetFirmwareStatus()==ATDeviceFirmwareStatus::OK);
		for(bool high:{false,true}) for(unsigned bank=1;bank<16;++bank) { f->Bank(uint8(bank),high);
			for(unsigned offset:{0,3,255,256,2047}) AT_PORTABLE_TEST_ASSERT(context,f->Read(uint16(0xD800+offset))==f->rom[((high?0x8000:0)+bank*2048+offset)%size]);
		}
		f->Bank(0); AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD800)==0xEA);
	}
	return true;
}
bool ATTestAltirraBlackBoxFirmwareRotation(ATPortableTestContext& context) {
	for(unsigned signature:{0x17,0x8B,0xFF}) {
		Config c; c.romSize=16384; auto f=std::make_unique<Machine>(c);
		for(unsigned bank=0;bank<8;++bank) if(signature&(1U<<bank)) { auto *p=f->rom.data()+bank*2048; p[3]=0x80; p[5]=p[8]=0x4C; p[11]=0x91; }
		f->Reload();
		for(unsigned bank:{1,2,4,8}) { f->Bank(uint8(bank)); const unsigned original=(bank+(signature==0x8B?7:0))%8;
			AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD800)==f->rom[original*2048]);
		}
	}
	return true;
}
bool ATTestAltirraBlackBoxFirmwareReload(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Bank(1); const auto old=f->Read(0xD800);
	f->rom[2048]^=0xFF; AT_PORTABLE_TEST_ASSERT(context,f->Reload() && f->Read(0xD800)==uint8(~old));
	AT_PORTABLE_TEST_ASSERT(context,!f->Reload()); return true;
}
bool ATTestAltirraBlackBoxFirmwareMissing(ATPortableTestContext& context) {
	Config c; c.romSize=0; auto f=std::make_unique<Machine>(c); f->Bank(1);
	AT_PORTABLE_TEST_ASSERT(context,f->device->GetFirmwareStatus()==ATDeviceFirmwareStatus::Missing);
	// FirmwareManager intentionally supplies the built-in NoFirmware PBI ROM;
	// missing firmware does not imply a physically blank $FF-filled EPROM.
	const auto byte=f->Read(0xD800);
	AT_PORTABLE_TEST_ASSERT(context,f->firmware.GetCompatibleFirmware(kATFirmwareType_BlackBox)==kATFirmwareId_NoBlackBox);
	AT_PORTABLE_TEST_ASSERT(context,!f->device->ReloadFirmware() && f->Read(0xD800)==byte); return true;
}
bool ATTestAltirraBlackBoxRAM(ATPortableTestContext& context) {
	for(unsigned size:{8,32,64}) { Config c; c.ramSize=size; auto f=std::make_unique<Machine>(c); const unsigned pages=size*4;
		for(unsigned p=0;p<pages;++p) { f->Page(uint8(p&127),p>=128); f->Write(0xD600,uint8(p)); f->Write(0xD6FF,uint8(p^0xA6)); }
		for(unsigned p=0;p<pages;++p) { f->Page(uint8(p&127),p>=128); AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==uint8(p) && f->Read(0xD6FF)==uint8(p^0xA6)); }
		f->Page(uint8(pages)); AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==0);
	}
	return true;
}
bool ATTestAltirraBlackBoxRAMLiveSettings(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Page(0x7F,true); f->Write(0xD600,0xA6);
	f->Page(0x1F); f->Write(0xD600,0x69); f->Page(0x7F,true);
	ATPropertySet p; f->device->GetSettings(p); p.SetUint32("ramsize",8); f->device->SetSettings(p);
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==0x69);
	p.SetUint32("ramsize",64); f->device->SetSettings(p);
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==0xA6); return true;
}
bool ATTestAltirraBlackBoxRAMReset(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Page(7); f->Write(0xD600,0xA6); f->device->WarmReset(); f->Page(7);
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==0xA6);
	f->device->ColdReset(); f->Page(7); AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==0); return true;
}
bool ATTestAltirraBlackBoxRegisterAliases(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();
	for(unsigned base=0xD120;base<0xD140;base+=4) { f->Write(uint16(base+3),0x1F); AT_PORTABLE_TEST_ASSERT(context,f->Debug(0xD123)==0x1F); }
	for(unsigned base:{0xD150,0xD170}) { const auto v=uint8(base); f->Write(uint16(base+3),v); AT_PORTABLE_TEST_ASSERT(context,f->DebugVIA(3)==v); }
	f->PIA(2,0x38); f->PIA(0,0x69); AT_PORTABLE_TEST_ASSERT(context,f->Debug(0xD180)==0x69 && f->Debug(0xD181)==0x38);
	f->PIA(3,0x38); f->PIA(1,0x37); AT_PORTABLE_TEST_ASSERT(context,f->Debug(0xD182)==0x37 && f->Debug(0xD183)==0x38); return true;
}
bool ATTestAltirraBlackBoxPassThrough(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->core->mRAM[0xD110]=0x69;
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD110)==0x69); f->Write(0xD110,0xA6);
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD110)==0xA6);
	f->Bank(1); const auto value=f->Read(0xD800); f->Write(0xD800,uint8(~value));
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD800)==value); return true;
}
bool ATTestAltirraBlackBoxCPU(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Page(0);
	f->core->Load(0x2000,{0xA9,1,0x8D,0xC0,0xD1,0xAD,0,0xD8,0x8D,0,0x60,0x4C,0x0B,0x20});
	f->core->Prepare(); AT_PORTABLE_TEST_ASSERT(context,f->core->RunCycles(100));
	AT_PORTABLE_TEST_ASSERT(context,f->core->mRAM[0x6000]==f->rom[2048]); return true;
}
bool ATTestAltirraBlackBoxButtons(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->VIA(14,0x90);
	AT_PORTABLE_TEST_ASSERT(context,!f->device->IsButtonDepressed(kATDeviceButton_BlackBoxMenu));
	f->device->ActivateButton(kATDeviceButton_BlackBoxMenu,true);
	AT_PORTABLE_TEST_ASSERT(context,f->device->IsButtonDepressed(kATDeviceButton_BlackBoxMenu) && !(f->Read(0xD1C0)&8) && f->irqTarget.active);
	f->VIA(0); f->Advance(169999);
	AT_PORTABLE_TEST_ASSERT(context,f->device->IsButtonDepressed(kATDeviceButton_BlackBoxMenu));
	f->Advance(1); AT_PORTABLE_TEST_ASSERT(context,!f->device->IsButtonDepressed(kATDeviceButton_BlackBoxMenu) && (f->Read(0xD1C0)&8)); return true;
}
bool ATTestAltirraBlackBoxButtonOverlap(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->VIA(12,0x10); f->VIA(14,0x90);
	f->device->ActivateButton(kATDeviceButton_BlackBoxMenu,true); f->Advance(1000); f->device->ActivateButton(kATDeviceButton_BlackBoxDumpScreen,true);
	f->Advance(169000); AT_PORTABLE_TEST_ASSERT(context,!f->irqTarget.active && (f->Read(0xD1C0)&0x0C)==8);
	f->Advance(1000); AT_PORTABLE_TEST_ASSERT(context,f->irqTarget.active && (f->Read(0xD1C0)&0x0C)==0x0C); return true;
}
bool ATTestAltirraBlackBoxShutdown(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->VIA(14,0xC0); f->VIA(4,4); f->VIA(5,0);
	f->Advance(5); AT_PORTABLE_TEST_ASSERT(context,f->irqTarget.active);
	f->device->ActivateButton(kATDeviceButton_BlackBoxMenu,true); f->device->Shutdown(); f->device->Shutdown(); f->Advance(200000);
	AT_PORTABLE_TEST_ASSERT(context,!f->irqTarget.active && f->Read(0xD600)==0xEA && f->Read(0xD800)==0xEA);
	AT_PORTABLE_TEST_ASSERT(context,!f->device->IsButtonDepressed(kATDeviceButton_BlackBoxMenu));
	f->Stop(); return true;
}
bool ATTestAltirraBlackBoxUninitialized(ATPortableTestContext& context) {
	vdrefptr<ATBlackBoxEmulator> d {new ATBlackBoxEmulator}; Config c; c.dips=0x65;
	d->SetSettings(Machine::Settings(c)); d->Shutdown(); d->Shutdown();
	ATPropertySet p; d->GetSettings(p);
	AT_PORTABLE_TEST_ASSERT(context,p.GetUint32("dipsw")==0x65 && p.GetUint32("ramsize")==64 && !d->IsButtonDepressed(kATDeviceButton_BlackBoxMenu)); return true;
}
