#include "drive815portablefixture.h"
using namespace Drive815Portable;
bool ATTestAltirra815Interfaces(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto& d=*f->device; ATDeviceInfo info {}; d.GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, !strcmp(info.mpDef->mpTag,"diskdrive815") && d.AsInterface(IATDeviceFirmware::kTypeID) && d.AsInterface(IATDeviceDiskDrive::kTypeID) && d.AsInterface(IATDeviceSIO::kTypeID) && d.AsInterface(IATDeviceAudioOutput::kTypeID) && d.AsInterface(ATRIOT6532Emulator::kTypeID) && !d.AsInterface(0));
	AT_PORTABLE_TEST_ASSERT(context, d.GetDisasmMode()==kATDebugDisasmMode_6502 && d.GetDisplayCPUClock()==2000000 && !d.GetComputerPowerOnDelay() && d.GetDebugTarget(0)==static_cast<IATDebugTarget *>(&d) && !d.GetDebugTarget(1));
	AT_PORTABLE_TEST_ASSERT(context, d.GetDiskInterfaceClient(0).mInterfaceIndex==0 && d.GetDiskInterfaceClient(1).mpClient==static_cast<IATDiskInterfaceClient *>(&d) && d.GetDiskInterfaceClient(1).mInterfaceIndex==1 && !d.GetDiskInterfaceClient(2).mpClient); return true;
}
bool ATTestAltirra815Settings(ATPortableTestContext& context) {
	Config c; c.id=3; c.invert=true; auto f=std::make_unique<Machine>(c); ATPropertySet p; f->device->GetSettings(p); VDStringW text; f->device->GetSettingsBlurb(text); AT_PORTABLE_TEST_ASSERT(context, p.GetUint32("id",99)==2 && p.GetBool("accurate_invert",false) && text==L"D3-4:" && f->disks.requested==(std::vector<uint32>{2,3})); AT_PORTABLE_TEST_ASSERT(context, f->device->SetSettings(p)); p.SetUint32("id",6); p.SetBool("accurate_invert",false); AT_PORTABLE_TEST_ASSERT(context, !f->device->SetSettings(p)); ATPropertySet next; f->device->GetSettings(next); AT_PORTABLE_TEST_ASSERT(context, !next.GetBool("accurate_invert",true)); return true;
}
bool ATTestAltirra815Firmware(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); AT_PORTABLE_TEST_ASSERT(context, f->device->GetFirmwareStatus()==ATDeviceFirmwareStatus::OK && !f->device->ReloadFirmware() && !f->device->GetWritableFirmwareDesc(0) && !f->device->IsWritableFirmwareDirty(0)); Code c; c.Emit({0xA9,0x67}); c.Halt(); f->Program(c.bytes); f->Run(1000); AT_PORTABLE_TEST_ASSERT(context, f->State().m6502.mA==0x67); VDRemoveFileEx(f->files.File(L"815.ROM").c_str()); f->device->ReloadFirmware(); AT_PORTABLE_TEST_ASSERT(context, f->device->GetFirmwareStatus()==ATDeviceFirmwareStatus::Missing); return true;
}
bool ATTestAltirra815CPU(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.Write(0x50,0x37); c.Emit({0xA2,0x67,0xA0,0x68,0x18,0x69,5}); c.Halt(); f->Program(c.bytes); f->Run(1000); auto s=f->State(); AT_PORTABLE_TEST_ASSERT(context, f->device->ReadByte(0x50)==0x37 && s.m6502.mA==0x3C && s.m6502.mX==0x67 && s.m6502.mY==0x68); s.m6502.mA=0x79; f->device->SetExecState(s); AT_PORTABLE_TEST_ASSERT(context, f->State().m6502.mA==0x79); return true;
}
bool ATTestAltirra815Memory(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto& d=*f->device; d.WriteByte(0x40,0x37); d.WriteByte(0xC0,0x68); d.WriteByte(0x1C0,0x79); AT_PORTABLE_TEST_ASSERT(context, d.ReadByte(0x2040)==0x37 && d.ReadByte(0x20C0)==0x68 && d.ReadByte(0xE1C0)==0x79); d.WriteByte(0x1C00,0x12); AT_PORTABLE_TEST_ASSERT(context, d.ReadByte(0x1C00)==0x4C && d.ReadByte(0x1400)==0x4C && d.ReadByte(0xFC00)==0x4C && d.ReadByte(0x400)==0xFF); return true;
}
bool ATTestAltirra815Geometry(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); AT_PORTABLE_TEST_ASSERT(context, f->device->IsImageSupported(f->Image())); for(uint32 kind=0;kind<6;++kind) { auto g=f->Image().GetGeometry(); if(kind==0) g.mbHighDensity=true; if(kind==1) g.mbMFM=false; if(kind==2) g.mSectorSize=512; if(kind==3) g.mSectorsPerTrack=19; if(kind==4) g.mTrackCount=41; if(kind==5) g.mSideCount=2; g.mTotalSectorCount=g.mTrackCount*g.mSideCount*g.mSectorsPerTrack; vdrefptr<IATDiskImage> image; ATCreateDiskImage(g,~image); AT_PORTABLE_TEST_ASSERT(context, !f->device->IsImageSupported(*image)); } return true;
}
bool ATTestAltirra815DebugHistory(ATPortableTestContext& context) {
	std::vector<bool> done; auto f=std::make_unique<Machine>(); Code c; c.Emit({0xA9,0x67}); c.Halt(); f->Program(c.bytes); f->device->SetHistoryEnabled(true); uint16 pc=0; AT_PORTABLE_TEST_ASSERT(context, f->device->StepInto([&](bool ok) { done.push_back(ok); pc=f->State().m6502.mPC; })); f->Run(1000); auto range=f->device->GetHistoryRange(); const ATCPUHistoryEntry *entry[1] {}; AT_PORTABLE_TEST_ASSERT(context, done==std::vector<bool>{true} && pc==0x1C02 && range.second>0 && f->device->ExtractHistory(entry,range.second-1,1)==1); return true;
}
bool ATTestAltirra815DriveIDs(ATPortableTestContext& context) {
	const uint8 codes[]={0x81,0x80,1,0}; for(uint32 id=0;id<8;id+=2) { Config c; c.id=id; auto f=std::make_unique<Machine>(c); AT_PORTABLE_TEST_ASSERT(context, (f->device->ReadByte(0x200)&0x81)==codes[id/2] && f->Slot().mDisk.GetClientCount()==1 && f->Slot(1).mDisk.GetClientCount()==1); } return true;
}
bool ATTestAltirra815Motors(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); for(uint32 d=0;d<2;++d) f->Motor(d,false); AT_PORTABLE_TEST_ASSERT(context, !f->Slot().mbMotor && !f->Slot(1).mbMotor); f->Motor(1,true); AT_PORTABLE_TEST_ASSERT(context, !f->Slot().mbMotor && f->Slot(1).mbMotor); f->Motor(0,true); AT_PORTABLE_TEST_ASSERT(context, f->Slot().mbMotor && f->Slot(1).mbMotor); return true;
}
bool ATTestAltirra815Steppers(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->StepTo(0,21); AT_PORTABLE_TEST_ASSERT(context, f->Slot().mCounter==21); f->StepTo(1,19); AT_PORTABLE_TEST_ASSERT(context, f->Slot(1).mCounter==19 && f->Slot().mCounter==21); f->StepTo(0,0); f->device->WriteByte(0x382,0x30); AT_PORTABLE_TEST_ASSERT(context, f->Slot().mCounter==0); f->StepTo(1,45); f->device->WriteByte(0x202,0x18); AT_PORTABLE_TEST_ASSERT(context, f->Slot(1).mCounter==45); return true;
}
bool ATTestAltirra815RIOTTimers(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); for(uint16 a:{0x200,0x280,0x380}) f->device->WriteByte(a+0x14,100); f->Run(20); for(uint16 a:{0x200,0x280,0x380}) { const uint8 timer=f->device->DebugReadByte(a+4); AT_PORTABLE_TEST_ASSERT(context, timer>70 && timer<90); } f->Run(100); for(uint16 a:{0x200,0x280,0x380}) AT_PORTABLE_TEST_ASSERT(context, f->device->DebugReadByte(a+5)&0x80); return true;
}
bool ATTestAltirra815WriteProtect(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); AT_PORTABLE_TEST_ASSERT(context, !(f->device->ReadByte(0x380)&0x11)); f->Slot().mDisk.SetWriteMode(kATMediaWriteMode_RO); AT_PORTABLE_TEST_ASSERT(context, (f->device->ReadByte(0x380)&0x11)==0x10); f->Slot(1).mDisk.SetWriteMode(kATMediaWriteMode_RO); AT_PORTABLE_TEST_ASSERT(context, (f->device->ReadByte(0x380)&0x11)==0x11); f->Slot().mDisk.SetWriteMode(kATMediaWriteMode_VRW); AT_PORTABLE_TEST_ASSERT(context, (f->device->ReadByte(0x380)&0x11)==1); return true;
}
bool ATTestAltirra815SSDARegisters(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); AT_PORTABLE_TEST_ASSERT(context, (f->device->ReadByte(0x100)&0xC8)==0x48); f->device->WriteByte(0x100,3); for(uint8 v:{0x37,0x68,0x79}) f->device->WriteByte(0x101,v); AT_PORTABLE_TEST_ASSERT(context, !(f->device->ReadByte(0x100)&0x40)); f->device->PeripheralColdReset(); AT_PORTABLE_TEST_ASSERT(context, (f->device->ReadByte(0x100)&0xC8)==0x48); f->device->WriteByte(0x100,3); for(uint8 v:{0x37,0x68,0x79}) f->device->WriteByte(0x101,v); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, (f->device->ReadByte(0x100)&0x48)==0x48); return true;
}
