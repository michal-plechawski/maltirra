#include "drive815portablefixture.h"
using namespace Drive815Portable;
bool ATTestAltirra815SIOReceive(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->host->mManager.PokeyWriteSIO(0xA6,false,1000,0,false,false); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, f->device->ReadByte(0x382)&0x80); for(uint32 i=0;i<8;++i) { f->Run(1000); AT_PORTABLE_TEST_ASSERT(context, bool(f->device->ReadByte(0x382)&0x80)!=bool((0xA6>>i)&1)); } f->Run(1000); AT_PORTABLE_TEST_ASSERT(context, !(f->device->ReadByte(0x382)&0x80)); f->device->OnReceiveByte(0,false,0); f->Run(1000); AT_PORTABLE_TEST_ASSERT(context, !(f->device->ReadByte(0x382)&0x80)); return true;
}
bool ATTestAltirra815SIOTransmit(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->host->ReceiveClock(); Code c; c.Write(0x382,1); c.Write(0x383,1); for(uint32 i=0;i<10;++i) { c.Write(0x382,i==9 ? 1 : i==0 ? 0 : uint8((0xA6>>(i-1))&1)); c.bytes.insert(c.bytes.end(),49,0xEA); } c.Halt(); f->Program(c.bytes); AT_PORTABLE_TEST_ASSERT(context, f->host->Collect(4000)==Bytes{0xA6}); return true;
}
bool ATTestAltirra815CommandReset(ATPortableTestContext& context) {
	Config c; c.command=true; auto f=std::make_unique<Machine>(c); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, f->device->ReadByte(0x382)&0x40); f->host->mMachine.mChips.mPOKEY.SetCommandLine(false); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, f->device->ReadByte(0x382)&0x40); f->Run(400); AT_PORTABLE_TEST_ASSERT(context, !(f->device->ReadByte(0x382)&0x40)); f->device->OnReceiveByte(0,false,1000); f->Run(100); f->device->WarmReset(); AT_PORTABLE_TEST_ASSERT(context, !(f->device->ReadByte(0x382)&0x80)); f->host->mMachine.mChips.mPOKEY.SetCommandLine(true); f->device->PeripheralColdReset(); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, f->device->ReadByte(0x382)&0x40); return true;
}
bool ATTestAltirra815Audio(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); static_cast<IATDeviceAudioOutput *>(f->device->AsInterface(IATDeviceAudioOutput::kTypeID))->InitAudioOutput(&f->mixer); f->Slot().mDisk.SetDriveSoundsEnabled(false); f->Slot(1).mDisk.SetDriveSoundsEnabled(false); f->Motor(0,false); f->Motor(1,false); f->Motor(0,true); AT_PORTABLE_TEST_ASSERT(context, !DriveBasePortable::Audible(f->mixer.Render())); f->Slot(1).mDisk.SetDriveSoundsEnabled(true); AT_PORTABLE_TEST_ASSERT(context, !DriveBasePortable::Audible(f->mixer.Render())); f->Motor(1,true); AT_PORTABLE_TEST_ASSERT(context, DriveBasePortable::Audible(f->mixer.Render())); f->Motor(0,false); f->Motor(1,false); AT_PORTABLE_TEST_ASSERT(context, !DriveBasePortable::Audible(f->mixer.Render())); return true;
}
bool ATTestAltirra815ResetShutdown(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->device->WriteByte(0x50,0x37); f->device->OnReceiveByte(0,false,1000); f->Run(100); f->device->WarmReset(); AT_PORTABLE_TEST_ASSERT(context, f->device->ReadByte(0x50)==0x37 && !(f->device->ReadByte(0x382)&0x80)); f->device->PeripheralColdReset(); AT_PORTABLE_TEST_ASSERT(context, f->device->ReadByte(0x50)==0); f->device->OnReceiveByte(0xA6,false,93); for(uint16 a:{0x200,0x280,0x380}) f->device->WriteByte(a+0x1F,0xFF); f->device->SetHistoryEnabled(true); f->Stop(); for(uint32 d=0;d<2;++d) AT_PORTABLE_TEST_ASSERT(context, !f->Slot(d).mbMotor && f->Slot(d).mDisk.GetClientCount()==0); AT_PORTABLE_TEST_ASSERT(context, !f->device->GetHistoryEnabled()); f->device->Shutdown(); f->device=nullptr; f->host->Tick(400000); return true;
}
bool ATTestAltirra815ReloadTrace(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.Emit({0xA9,0x37}); c.Halt(); f->Program(c.bytes); f->Run(1000); AT_PORTABLE_TEST_ASSERT(context, f->State().m6502.mA==0x37); c.bytes[1]=0x68; f->Execute(c.bytes); f->Run(1000); AT_PORTABLE_TEST_ASSERT(context, f->State().m6502.mA==0x68); return true;
}
