#include "blackboxfloppyportablefixture.h"
using namespace BlackBoxFloppyPortable;

bool ATTestAltirraBlackBoxFloppyInterfaces(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); ATDeviceInfo info {}; f->device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef==&g_ATDeviceDefBlackBoxFloppy && f->device->AsInterface(ATBlackBoxFloppyEmulator::kTypeID)==f->device.get());
	AT_PORTABLE_TEST_ASSERT(context, f->device->AsInterface(IATDeviceScheduling::kTypeID) && f->device->AsInterface(IATDeviceFirmware::kTypeID) && f->device->AsInterface(IATDeviceDiskDrive::kTypeID) && f->device->AsInterface(ATVIA6522Emulator::kTypeID) && f->device->AsInterface(ATFDCEmulator::kTypeID) && !f->device->AsInterface(0));
	return true;
}
bool ATTestAltirraBlackBoxFloppyFirmware(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); AT_PORTABLE_TEST_ASSERT(context, f->device->GetFirmwareStatus()==ATDeviceFirmwareStatus::OK && !f->device->ReloadFirmware());
	f->rom[5]^=0x5A; f->SaveROM(); AT_PORTABLE_TEST_ASSERT(context, f->device->ReloadFirmware() && f->device->ReadByte(0x1005)==f->rom[5] && !f->device->ReloadFirmware());
	VDRemoveFileEx(f->files.File(L"BlackBoxFloppy.ROM").c_str()); f->device->ReloadFirmware();
	AT_PORTABLE_TEST_ASSERT(context, f->device->GetFirmwareStatus()==ATDeviceFirmwareStatus::Missing && !f->device->GetWritableFirmwareDesc(0) && !f->device->IsWritableFirmwareDirty(0));
	return true;
}
bool ATTestAltirraBlackBoxFloppyCPU(ATPortableTestContext& context) {
	for(uint16 base : {uint16(0x1000),uint16(0xF000)}) {
		auto f=std::make_unique<Machine>(); Code c; c.Write(0x237,0xA6); c.Emit({0xA9,0x37}); c.Halt(); f->Program(c,base); f->Run(1000);
		AT_PORTABLE_TEST_ASSERT(context, f->State().m6502.mA==0x37 && f->device->ReadByte(0x237)==0xA6 && f->State().m6502.mPC==base+7);
	}
	return true;
}
bool ATTestAltirraBlackBoxFloppyMemory(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto& d=*f->device;
	for(unsigned i=0;i<2048;++i) d.WriteByte(i,uint8(i*7+i/256));
	for(unsigned mirror=0;mirror<8;++mirror) {
		const uint32 base=mirror*0x2000;
		for(unsigned i=0;i<2048;++i) AT_PORTABLE_TEST_ASSERT(context, d.ReadByte(base+i)==uint8(i*7+i/256));
		for(unsigned i=0;i<4096;++i) { d.WriteByte(base+0x1000+i,uint8(~f->rom[i])); AT_PORTABLE_TEST_ASSERT(context, d.ReadByte(base+0x1000+i)==f->rom[i]); }
		for(unsigned i=0;i<512;++i) { d.WriteByte(base+0xE00+i,0); AT_PORTABLE_TEST_ASSERT(context, d.ReadByte(base+0xE00+i)==0xFF); }
	}
	return true;
}
bool ATTestAltirraBlackBoxFloppySettings(ATPortableTestContext& context) {
	Config c; c.slots={1,0,9,15}; c.types={ATBlackBoxFloppyType::FiveInch360K,ATBlackBoxFloppyType::ThreeInch720K,ATBlackBoxFloppyType::FiveInch12M,ATBlackBoxFloppyType::EightInch1M}; c.mappings={ATBlackBoxFloppyMappingType::XF551,ATBlackBoxFloppyMappingType::ATR8000,ATBlackBoxFloppyMappingType::Percom,ATBlackBoxFloppyMappingType::ATR8000}; auto f=std::make_unique<Machine>(c);
	ATPropertySet p; f->device->GetSettings(p);
	for(unsigned i=0;i<4;++i) { VDStringA key; key.sprintf("driveslot%u",i); AT_PORTABLE_TEST_ASSERT(context, p.GetInt32(key.c_str(),0)==c.slots[i]); key.sprintf("drivetype%u",i); AT_PORTABLE_TEST_ASSERT(context, p.GetEnum(key.c_str(),ATBlackBoxFloppyType::FiveInch180K)==c.types[i]); key.sprintf("drivemapping%u",i); AT_PORTABLE_TEST_ASSERT(context, p.GetEnum(key.c_str(),ATBlackBoxFloppyMappingType::XF551)==c.mappings[i]); }
	f->device->SetSettings(p); ATPropertySet invalid=p; invalid.SetInt32("driveslot0",-1); invalid.SetInt32("driveslot2",16); f->device->SetSettings(invalid); ATPropertySet out; f->device->GetSettings(out);
	AT_PORTABLE_TEST_ASSERT(context, out.GetInt32("driveslot0",0)==0 && out.GetInt32("driveslot2",0)==0);
	return true;
}
bool ATTestAltirraBlackBoxFloppyMappings(ATPortableTestContext& context) {
	Config c; c.slots={0,3,0,15}; auto f=std::make_unique<Machine>(c);
	AT_PORTABLE_TEST_ASSERT(context, f->disks.requested==(std::vector<uint32>{2,14}));
	for(unsigned i=0;i<2;++i) { auto client=f->device->GetDiskInterfaceClient(i); AT_PORTABLE_TEST_ASSERT(context, client.mpClient==f->device.get() && client.mInterfaceIndex==(i ? 14U : 2U)); }
	AT_PORTABLE_TEST_ASSERT(context, !f->device->GetDiskInterfaceClient(2).mpClient && f->disks.Slot(2).mDisk.GetClientCount()==1 && f->disks.Slot(14).mDisk.GetClientCount()==1);
	c.slots={1,0,0,0}; f->device->SetSettings(Machine::Settings(c));
	AT_PORTABLE_TEST_ASSERT(context, !f->disks.Slot(2).mDisk.GetClientCount() && !f->disks.Slot(14).mDisk.GetClientCount() && f->disks.Slot(0).mDisk.GetClientCount()==1);
	f->Stop(); AT_PORTABLE_TEST_ASSERT(context, !f->disks.Slot(0).mDisk.GetClientCount() && !f->device->GetDiskInterfaceClient(0).mpClient);
	return true;
}
bool ATTestAltirraBlackBoxFloppyHandshake(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->device->WriteByteVIA(3,0xFF); f->device->WriteByteVIA(1,0xA6); f->device->WriteByteVIA(13,0x7F);
	AT_PORTABLE_TEST_ASSERT(context, f->device->DebugReadByte(0x800)==0xA6 && !(f->device->DebugReadByteVIA(13)&2));
	AT_PORTABLE_TEST_ASSERT(context, f->device->ReadByte(0x9FF)==0xA6 && (f->device->DebugReadByteVIA(13)&2));
	f->device->WriteByteVIA(3,0); f->device->WriteByteVIA(11,1);
	for(unsigned i=0;i<256;++i) { f->device->WriteByte(0x800+(i&0x1FF),uint8(i)); AT_PORTABLE_TEST_ASSERT(context, f->device->ReadByteVIA(1)==i && !(f->device->DebugReadByteVIA(13)&2)); }
	return true;
}
bool ATTestAltirraBlackBoxFloppyIRQ(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->device->WriteByteVIA(14,0x82);
	AT_PORTABLE_TEST_ASSERT(context, !f->irqTarget.asserted); f->device->DebugReadByte(0x800); AT_PORTABLE_TEST_ASSERT(context, !f->irqTarget.asserted);
	f->device->ReadByte(0x800); AT_PORTABLE_TEST_ASSERT(context, f->irqTarget.asserted && (f->device->DebugReadByteVIA(13)&0x82)==0x82);
	f->device->ReadByteVIA(1); AT_PORTABLE_TEST_ASSERT(context, !f->irqTarget.asserted);
	f->device->ReadByte(0x800); f->device->WriteByteVIA(14,2); AT_PORTABLE_TEST_ASSERT(context, !f->irqTarget.asserted && (f->device->DebugReadByteVIA(13)&2));
	f->device->WriteByteVIA(14,0x82); AT_PORTABLE_TEST_ASSERT(context, f->irqTarget.asserted); f->Stop(); AT_PORTABLE_TEST_ASSERT(context, !f->irqTarget.asserted);
	return true;
}
bool ATTestAltirraBlackBoxFloppyStatus(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->device->WriteByteVIA(2,0x60);
	for(unsigned bits=0;bits<16;++bits) {
		f->device->WriteByteVIA(0,uint8((bits&1 ? 0x20 : 0)|(bits&2 ? 0x40 : 0)));
		f->device->WriteByteVIA(12,uint8((bits&4 ? 0x0E : 0x0C)|(bits&8 ? 0xE0 : 0xC0)));
		const uint8 expected=uint8(0x30|(bits&1 ? 8 : 0)|(bits&2 ? 2 : 0)|(bits&4 ? 1 : 0)|(bits&8 ? 4 : 0));
		AT_PORTABLE_TEST_ASSERT(context, (f->device->DebugReadByte(0xAFF)&0x3F)==expected);
	}
	return true;
}
bool ATTestAltirraBlackBoxFloppyRegisterAliases(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Reg(1,0xA6); f->Reg(2,0x37); f->Reg(3,0x69);
	for(unsigned mirror=0;mirror<8;++mirror) for(unsigned offset=0;offset<512;offset+=4) {
		const uint16 base=uint16(mirror*0x2000+0xC00+offset);
		AT_PORTABLE_TEST_ASSERT(context, f->device->DebugReadByte(base+1)==0xA6 && f->device->DebugReadByte(base+2)==0x37 && f->device->DebugReadByte(base+3)==0x69);
	}
	return true;
}
bool ATTestAltirraBlackBoxFloppyReset(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->device->WriteByteVIA(14,0x82); f->device->ReadByte(0x800); AT_PORTABLE_TEST_ASSERT(context, f->irqTarget.asserted);
	f->device->WriteByte(0x100,0x37); f->device->WarmReset(); f->Run(1000);
	AT_PORTABLE_TEST_ASSERT(context, !f->irqTarget.asserted && !f->device->DebugReadByteVIA(13) && f->device->ReadByte(0x100)==0x37 && (f->State().m6502.mPC&0x1FFF)==0x1000);
	f->device->ColdReset(); f->Run(1000); AT_PORTABLE_TEST_ASSERT(context, !f->FDC().GetIrqStatus() && !f->FDC().GetDrqStatus());
	return true;
}
bool ATTestAltirraBlackBoxFloppyDebug(ATPortableTestContext& context) {
	for(uint16 base : {uint16(0x1000),uint16(0xF000)}) for(bool stepOut : {false,true}) {
		std::vector<bool> done; auto f=std::make_unique<Machine>(); Code c; c.Emit({0xA9,0x11}); c.Ref(0x20,"sub"); c.Emit({0xEA}); c.Halt(); c.Label("sub"); c.Emit({0xA9,0x22,0x60}); f->Program(c,base); f->device->SetHistoryEnabled(true);
		AT_PORTABLE_TEST_ASSERT(context, f->device->StepInto([&](bool ok){done.push_back(ok);})); f->RunStep(done,1); AT_PORTABLE_TEST_ASSERT(context, done==std::vector<bool>{true} && f->State().m6502.mPC==base+2);
		if(stepOut) { AT_PORTABLE_TEST_ASSERT(context, f->device->StepInto([&](bool ok){done.push_back(ok);})); f->RunStep(done,2); AT_PORTABLE_TEST_ASSERT(context, done.size()==2 && done.back() && f->State().m6502.mPC==base+9); AT_PORTABLE_TEST_ASSERT(context, f->device->StepOut([&](bool ok){done.push_back(ok);})); }
		else AT_PORTABLE_TEST_ASSERT(context, f->device->StepOver([&](bool ok){done.push_back(ok);}));
		const unsigned count=stepOut ? 3 : 2; f->RunStep(done,count); const auto range=f->device->GetHistoryRange(); const ATCPUHistoryEntry *entry[1] {};
		AT_PORTABLE_TEST_ASSERT(context, done.size()==count && done.back() && f->State().m6502.mA==0x22 && f->State().m6502.mPC==base+5 && range.second && f->device->ExtractHistory(entry,range.second-1,1)==1);
	}
	return true;
}
bool ATTestAltirraBlackBoxFloppyShutdown(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Select(); f->Reg(0,0x88); f->device->WriteByteVIA(14,0xC0); f->device->WriteByteVIA(4,5); f->device->WriteByteVIA(5,0); f->Run(100); f->device->SetHistoryEnabled(true); f->Stop();
	AT_PORTABLE_TEST_ASSERT(context, !f->irqTarget.asserted && !f->device->GetHistoryEnabled());
	for(unsigned i=0;i<4;++i) AT_PORTABLE_TEST_ASSERT(context, !f->disks.Slot(i).mDisk.GetClientCount());
	f->device->Shutdown(); f->device=nullptr; f->host->Tick(100000); vdrefptr<ATBlackBoxFloppyEmulator> raw {new ATBlackBoxFloppyEmulator}; raw->Shutdown(); raw=nullptr;
	return true;
}
