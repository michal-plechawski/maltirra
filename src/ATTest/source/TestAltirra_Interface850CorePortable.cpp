#include "interface850portablefixture.h"
using namespace Interface850Portable;

bool ATTestAltirraInterface850Interfaces(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); ATDeviceInfo info {}; f->device->GetDeviceInfo(info);
	const uint32 ids[]={IATDeviceScheduling::kTypeID,IATDeviceFirmware::kTypeID,IATDeviceParent::kTypeID,IATDeviceSIO::kTypeID,IATDeviceDiagnostics::kTypeID};
	for(uint32 id : ids)
		AT_PORTABLE_TEST_ASSERT(context, f->device->AsInterface(id));
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef==&g_ATDeviceDef850Full && !f->device->AsInterface(0));
	return true;
}
bool ATTestAltirraInterface850Buses(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();
	for(unsigned i=0;i<5;++i) {
		auto *bus=f->device->GetDeviceBus(i); VDStringA tag; tag.sprintf("serport%u",i+1);
		AT_PORTABLE_TEST_ASSERT(context, bus && !strcmp(bus->GetBusTag(),i==4 ? "parport" : tag.c_str()));
		AT_PORTABLE_TEST_ASSERT(context, !strcmp(bus->GetSupportedType(0),i==4 ? "parallel" : "serial") && !bus->GetSupportedType(1));
	}
	AT_PORTABLE_TEST_ASSERT(context, !f->device->GetDeviceBus(5)); return true;
}
bool ATTestAltirraInterface850Settings(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();
	for(unsigned port=0;port<4;++port) for(unsigned i=0;i<=16;++i) {
		f->Settings(port,i); ATPropertySet p; f->device->GetSettings(p); VDStringA key; key.sprintf("serbaud%u",port+1);
		AT_PORTABLE_TEST_ASSERT(context, p.GetInt32(key.c_str(),-1)==sint32(i));
	}
	ATPropertySet p; p.SetInt32("serbaud1",-9); p.SetInt32("serbaud2",99); p.SetInt32("serbaud3",8); p.SetInt32("serbaud4",0);
	f->device->SetSettings(p); ATPropertySet q; f->device->GetSettings(q);
	AT_PORTABLE_TEST_ASSERT(context, q.GetInt32("serbaud1",-1)==0 && q.GetInt32("serbaud2",-1)==16 && q.GetInt32("serbaud3",-1)==8 && q.GetInt32("serbaud4",-1)==0);
	return true;
}
bool ATTestAltirraInterface850Firmware(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();
	AT_PORTABLE_TEST_ASSERT(context, f->device->GetFirmwareStatus()==ATDeviceFirmwareStatus::OK && !f->device->ReloadFirmware());
	f->rom[5]^=0x5A; f->SaveROM(); AT_PORTABLE_TEST_ASSERT(context, f->device->ReloadFirmware() && f->device->ReadByte(0x1005)==f->rom[5]);
	AT_PORTABLE_TEST_ASSERT(context, !f->device->ReloadFirmware() && !f->device->GetWritableFirmwareDesc(0) && !f->device->IsWritableFirmwareDirty(0));
	VDRemoveFileEx(f->files.File(L"850.ROM").c_str()); f->device->ReloadFirmware();
	AT_PORTABLE_TEST_ASSERT(context, f->device->GetFirmwareStatus()==ATDeviceFirmwareStatus::Missing);
	f->files.Write(L"850.ROM",Bytes(4096,0xFF)); f->device->ReloadFirmware();
	AT_PORTABLE_TEST_ASSERT(context, f->device->GetFirmwareStatus()==ATDeviceFirmwareStatus::Missing);
	f->SaveROM(); f->device->ReloadFirmware(); AT_PORTABLE_TEST_ASSERT(context, f->device->GetFirmwareStatus()==ATDeviceFirmwareStatus::OK);
	return true;
}
bool ATTestAltirraInterface850ROMExecution(ATPortableTestContext& context) {
	for(uint16 entry : {uint16(0x1000),uint16(0xF000)}) {
		auto f=std::make_unique<Machine>(); Code c; c.Emit({0xA2,0x7F,0x9A}); c.Write(0x80,0xC3); c.Emit({0xA9,0x5A}); c.Halt(); f->Program(c,entry); f->Run(2000); auto s=f->State();
		AT_PORTABLE_TEST_ASSERT(context, s.m6502.mA==0x5A && s.m6502.mS==0x7F && f->RAM()==0xC3 && s.m6502.mPC==entry+10);
	}
	return true;
}
bool ATTestAltirraInterface850MemoryBanks(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto& d=*f->device;
	for(unsigned i=0;i<128;++i) { d.WriteByte(0x80+i,uint8(i*3)); d.WriteByte(0x100+i,uint8(i*7+1)); }
	for(unsigned i=0;i<128;++i) AT_PORTABLE_TEST_ASSERT(context, d.ReadByte(0x80+i)==uint8(i*3) && d.ReadByte(0x100+i)==uint8(i*7+1));
	return true;
}
bool ATTestAltirraInterface850MemoryAliases(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto& d=*f->device;
	for(unsigned i=0;i<128;++i) { d.WriteByte(0x80+i,uint8(i*3)); d.WriteByte(0x100+i,uint8(i*7+1)); }
	for(unsigned mirror=0;mirror<8;++mirror) for(unsigned page=0;page<8;++page) for(unsigned i=0;i<128;++i) {
		const uint16 base=uint16(mirror*0x2000+page*0x200);
		AT_PORTABLE_TEST_ASSERT(context, d.ReadByte(base+0x80+i)==uint8(i*3) && d.DebugReadByte(base+0x100+i)==uint8(i*7+1));
	}
	return true;
}
bool ATTestAltirraInterface850ROMMirrors(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto& d=*f->device;
	for(uint32 address=0;address<0x10000;++address) if(address&0x1000) {
		const uint8 expected=f->rom[address&0xFFF];
		AT_PORTABLE_TEST_ASSERT(context, d.ReadByte(address)==expected && d.DebugReadByte(address)==expected);
		d.WriteByte(address,uint8(~expected)); AT_PORTABLE_TEST_ASSERT(context, d.ReadByte(address)==expected);
	}
	return true;
}
bool ATTestAltirraInterface850RIOTRegisters(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto& d=*f->device;
	d.WriteByte(0x181,0x55); d.WriteByte(0x183,0xAA); d.WriteByte(1,0x03); d.WriteByte(3,0x12);
	for(unsigned mirror=0;mirror<8;++mirror) for(unsigned page=0;page<8;++page) for(unsigned alias=0;alias<4;++alias) {
		const uint16 base=uint16(mirror*0x2000+page*0x200+alias*8);
		AT_PORTABLE_TEST_ASSERT(context, d.ReadByte(base+0x181)==0x55 && d.ReadByte(base+0x183)==0xAA && d.ReadByte(base+1)==3 && d.ReadByte(base+3)==0x12);
	}
	return true;
}
bool ATTestAltirraInterface850RIOTTimers(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto& d=*f->device;
	for(uint16 base : {uint16(0),uint16(0x180)}) {
		d.WriteByte(base+0x1C,2); f->Run(100);
		AT_PORTABLE_TEST_ASSERT(context, (d.DebugReadByte(base+5)&0x80) && (d.DebugReadByte(base+5)&0x80));
		AT_PORTABLE_TEST_ASSERT(context, d.DebugReadByte(base+4)==d.ReadByte(base+4) && !(d.DebugReadByte(base+5)&0x80));
		d.WriteByte(base+0x1C,0xFF);
	}
	f->device->PeripheralColdReset(); f->Run(1000);
	AT_PORTABLE_TEST_ASSERT(context, !d.DebugReadByte(5) && !d.DebugReadByte(0x185));
	return true;
}
bool ATTestAltirraInterface850DebugHistory(ATPortableTestContext& context) {
	std::vector<bool> done; auto f=std::make_unique<Machine>(); Code c; c.Emit({0xA9,0x36,0xA9,0x79}); c.Halt(); f->Program(c); f->device->SetHistoryEnabled(true);
	AT_PORTABLE_TEST_ASSERT(context, f->device->StepInto([&](bool ok){done.push_back(ok);})); f->RunStep(done,1);
	AT_PORTABLE_TEST_ASSERT(context, done==std::vector<bool>{true} && f->State().m6502.mPC==0x1002 && f->State().m6502.mA==0x36);
	AT_PORTABLE_TEST_ASSERT(context, f->device->StepInto([&](bool ok){done.push_back(ok);})); f->RunStep(done,2);
	auto range=f->device->GetHistoryRange(); const ATCPUHistoryEntry *entry[1] {};
	AT_PORTABLE_TEST_ASSERT(context, done==(std::vector<bool>{true,true}) && f->State().m6502.mPC==0x1004 && f->State().m6502.mA==0x79);
	AT_PORTABLE_TEST_ASSERT(context, range.second && f->device->ExtractHistory(entry,range.second-1,1)==1 && entry[0]->mOpcode[0]==0xA9);
	return true;
}
bool ATTestAltirraInterface850StepOverOut(ATPortableTestContext& context) {
	for(uint16 entry : {uint16(0x1000),uint16(0xF000)}) for(bool stepOut : {false,true}) {
		std::vector<bool> done; auto f=std::make_unique<Machine>(); Code c; c.Emit({0xA9,0x11}); c.Ref(0x20,"sub"); c.Emit({0xEA}); c.Halt(); c.Label("sub"); c.Emit({0xA9,0x22,0x60}); f->Program(c,entry);
		auto s=f->State(); s.m6502.mS=0x7F; f->device->SetExecState(s);
		AT_PORTABLE_TEST_ASSERT(context, f->device->StepInto([&](bool ok){done.push_back(ok);})); f->RunStep(done,1);
		AT_PORTABLE_TEST_ASSERT(context, done==std::vector<bool>{true} && f->State().m6502.mPC==entry+2);
		if(stepOut) {
			AT_PORTABLE_TEST_ASSERT(context, f->device->StepInto([&](bool ok){done.push_back(ok);})); f->RunStep(done,2);
			AT_PORTABLE_TEST_ASSERT(context, done.size()==2 && done.back() && f->State().m6502.mPC==entry+9);
			AT_PORTABLE_TEST_ASSERT(context, f->device->StepOut([&](bool ok){done.push_back(ok);}));
		} else AT_PORTABLE_TEST_ASSERT(context, f->device->StepOver([&](bool ok){done.push_back(ok);}));
		const unsigned expected=stepOut ? 3 : 2; f->RunStep(done,expected);
		AT_PORTABLE_TEST_ASSERT(context, done.size()==expected && done.back() && f->State().m6502.mPC==entry+5 && f->State().m6502.mA==0x22);
	}
	return true;
}
