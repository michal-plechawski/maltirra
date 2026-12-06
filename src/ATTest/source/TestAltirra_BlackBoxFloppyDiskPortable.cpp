#include "blackboxfloppyportablefixture.h"
#include <cstdio>
using namespace BlackBoxFloppyPortable;
namespace {
	Bytes ReadSector(Machine& f,unsigned sector=4,unsigned size=128) {
		f.Reg(1,0); f.Reg(2,uint8(sector)); f.Reg(0,0x88); Bytes result;
		// Atari disk-image bytes have opposite polarity to the raw FDC data stream.
		for(unsigned i=0;i<size && f.WaitDRQ();++i) { result.push_back(uint8(~f.Reg(3))); f.Run(1); }
		f.WaitIRQ(); return result;
	}
	bool WriteSector(Machine& f,const Bytes& data,unsigned sector=4) {
		f.Reg(1,0); f.Reg(2,uint8(sector)); f.Reg(0,0xA8);
		for(uint8 byte:data) { if(!f.WaitDRQ()) return false; f.Reg(3,uint8(~byte)); f.Run(1); }
		return f.WaitIRQ();
	}
}
bool ATTestAltirraBlackBoxFloppyRead(ATPortableTestContext& context) {
	for(bool mfm : {false,true}) for(bool fast : {false,true}) {
		Config c; c.size=mfm ? 256 : 128; auto f=std::make_unique<Machine>(c); Bytes data(c.size); for(unsigned i=0;i<c.size;++i) data[i]=uint8(i*17+0x37);
		f->Fill(4,data); f->Select(0,mfm,false,fast);
		const auto result=ReadSector(*f,4,c.size);
		if(result!=data) std::printf("Read mfm=%d fast=%d size=%zu first=%02X wanted=%02X status=%02X\n",mfm,fast,result.size(),result.empty() ? 0 : result[0],data[0],f->device->DebugReadByte(0xC00));
		AT_PORTABLE_TEST_ASSERT(context, result==data && f->FDC().GetIrqStatus() && !(f->device->DebugReadByte(0xC00)&0x1C));
		AT_PORTABLE_TEST_ASSERT(context, f->device->DebugReadByte(0xA00)&0x40); f->Reg(0); AT_PORTABLE_TEST_ASSERT(context, !f->FDC().GetIrqStatus());
	}
	return true;
}
bool ATTestAltirraBlackBoxFloppyWrite(ATPortableTestContext& context) {
	for(bool mfm : {false,true}) {
		Config c; c.size=mfm ? 256 : 128; auto f=std::make_unique<Machine>(c); Bytes data(c.size); for(unsigned i=0;i<c.size;++i) data[i]=uint8(i*7+0xA6); f->Select(0,mfm);
		const bool complete=WriteSector(*f,data);
		if(!complete || f->Stored(4)!=data) std::printf("Write mfm=%d done=%d first=%02X wanted=%02X status=%02X\n",mfm,complete,f->Stored(4)[0],data[0],f->device->DebugReadByte(0xC00));
		AT_PORTABLE_TEST_ASSERT(context, complete && f->Stored(4)==data && !(f->device->DebugReadByte(0xC00)&0x5C));
	}
	return true;
}
bool ATTestAltirraBlackBoxFloppyCPUTransfer(ATPortableTestContext& context) {
	for(bool write : {false,true}) for(bool mfm : {false,true}) {
		Config c; c.size=mfm ? 256 : 128; auto f=std::make_unique<Machine>(c); Bytes data(c.size); for(unsigned i=0;i<c.size;++i) data[i]=uint8(i*29+0x5A);
		if(!write) f->Fill(4,data);
		f->Program(Transfer(write,c.size)); for(unsigned i=0;i<c.size;++i) f->device->WriteByte(0x200+i,write ? uint8(~data[i]) : 0xCD); f->Select(0,mfm); f->Run(1500000);
		AT_PORTABLE_TEST_ASSERT(context, f->FDC().GetIrqStatus() && !(f->device->DebugReadByte(0xC00)&0x5C));
		if(write) AT_PORTABLE_TEST_ASSERT(context, f->Stored(4)==data);
		else for(unsigned i=0;i<c.size;++i) AT_PORTABLE_TEST_ASSERT(context, f->device->ReadByte(0x200+i)==uint8(~data[i]));
	}
	return true;
}
bool ATTestAltirraBlackBoxFloppyDriveSelect(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();
	for(unsigned i=0;i<4;++i) f->Fill(4,Bytes(128,uint8(0x37+i)),i);
	for(int i=0;i<4;++i) { f->Select(i); AT_PORTABLE_TEST_ASSERT(context, ReadSector(*f)==Bytes(128,uint8(0x37+i))); }
	for(unsigned select=0;select<16;++select) if(select!=1 && select!=2 && select!=4 && select!=8) {
		f->device->WriteByteVIA(0,uint8(0xF0|(select^8))); f->Reg(0,0xD0); f->Reg(1,0); f->Reg(2,4); f->Reg(0,0x88); f->Run(2500000);
		AT_PORTABLE_TEST_ASSERT(context, !f->FDC().GetDrqStatus());
	}
	return true;
}
bool ATTestAltirraBlackBoxFloppySideMappings(ATPortableTestContext& context) {
	for(unsigned type=0;type<7;++type) for(unsigned mapping=0;mapping<3;++mapping) {
		Config c; c.sides=2; c.tracks=type==6 ? 77 : (type==2 || type>=3) ? 80 : 40; c.types[0]=ATBlackBoxFloppyType(type); c.mappings[0]=ATBlackBoxFloppyMappingType(mapping);
		auto f=std::make_unique<Machine>(c); const unsigned logical=mapping==1 ? c.tracks*18+4 : c.tracks*36-3-(mapping==2 ? 1 : 0); Bytes data(128); for(unsigned i=0;i<128;++i) data[i]=uint8(i+type*17+mapping*31);
		f->Fill(logical,data); f->Select(0,false,true);
		AT_PORTABLE_TEST_ASSERT(context, ReadSector(*f)==data);
	}
	return true;
}
bool ATTestAltirraBlackBoxFloppyWriteProtect(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Bytes original(128,0x37); f->Fill(4,original); f->Select(); f->Slot().mDisk.SetWriteMode(kATMediaWriteMode_RO); f->Reg(2,4); f->Reg(0,0xA8);
	AT_PORTABLE_TEST_ASSERT(context, f->WaitIRQ() && (f->device->DebugReadByte(0xC00)&0x40) && f->Stored(4)==original);
	f->Slot().mDisk.SetWriteMode(kATMediaWriteMode_VRW); AT_PORTABLE_TEST_ASSERT(context, WriteSector(*f,Bytes(128,0xA6)) && f->Stored(4)==Bytes(128,0xA6));
	return true;
}
bool ATTestAltirraBlackBoxFloppyMediaChange(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Select(); f->Slot().mDisk.UnloadDisk();
	f->Reg(2,4); f->Reg(0,0x88); f->Run(2500000); AT_PORTABLE_TEST_ASSERT(context, !f->FDC().GetDrqStatus()); f->Reg(0,0xD0);
	ATDiskGeometryInfo g {}; g.mSectorSize=128; g.mBootSectorCount=3; g.mTrackCount=40; g.mSideCount=1; g.mSectorsPerTrack=18; g.mTotalSectorCount=720; f->Slot().mDisk.CreateDisk(g); f->Fill(4,Bytes(128,0x69));
	AT_PORTABLE_TEST_ASSERT(context, ReadSector(*f)==Bytes(128,0x69)); return true;
}
bool ATTestAltirraBlackBoxFloppySeek(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Select();
	for(unsigned i=1;i<=5;++i) { f->Reg(0,0x58); AT_PORTABLE_TEST_ASSERT(context, f->WaitIRQ() && f->Reg(1)==i && !(f->device->DebugReadByte(0xC00)&4)); f->Reg(0); }
	f->Reg(0,0x08); AT_PORTABLE_TEST_ASSERT(context, f->WaitIRQ() && f->Reg(1)==0 && (f->device->DebugReadByte(0xC00)&4));
	return true;
}
bool ATTestAltirraBlackBoxFloppyManualIndex(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Select(); f->Reg(0,0xD0); f->device->WriteByteVIA(12,0xE0);
	AT_PORTABLE_TEST_ASSERT(context, !(f->device->DebugReadByte(0xC00)&2));
	for(unsigned i=1;i<=8;++i) {
		f->device->WriteByteVIA(0,uint8(f->control&0x7F)); f->device->WriteByteVIA(0,f->control);
		AT_PORTABLE_TEST_ASSERT(context, bool(f->device->DebugReadByte(0xC00)&2)==bool(i&2));
	}
	f->device->ColdReset(); AT_PORTABLE_TEST_ASSERT(context, !(f->device->DebugReadByte(0xC00)&2));
	return true;
}
bool ATTestAltirraBlackBoxFloppyLiveRemap(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Fill(4,Bytes(128,0x37)); f->Select(); AT_PORTABLE_TEST_ASSERT(context, ReadSector(*f)==Bytes(128,0x37));
	f->config.slots[0]=15; auto& slot=f->disks.Slot(14); slot.Write(0xA6,3); f->device->SetSettings(Machine::Settings(f->config));
	AT_PORTABLE_TEST_ASSERT(context, ReadSector(*f)==Bytes(128,0xA6) && !f->disks.Slot(0).mDisk.GetClientCount() && slot.mDisk.GetClientCount()==1);
	return true;
}
bool ATTestAltirraBlackBoxFloppyFastSync(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.Label("loop"); c.Emit({0xEE,0,2}); c.Jump("loop"); f->Program(c);
	f->device->ReadByteVIA(1); const uint8 before=f->device->ReadByte(0x200); f->host->Tick(200);
	AT_PORTABLE_TEST_ASSERT(context, f->device->DebugReadByte(0x200)!=before);
	f->device->Shutdown(); f->closed=true; f->host->Tick(10000); return true;
}

bool ATTestAltirraBlackBoxFloppyAudioToggle(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Select(); f->Slot().mDisk.SetDriveSoundsEnabled(false); f->Reg(0,0x88); f->Run(100);
	auto now=[&]{return f->scheduling.GetMachineScheduler()->GetTick64();};
	AT_PORTABLE_TEST_ASSERT(context, !f->mixer.actual.Audible(now())); f->Run(7168);
	f->Slot().mDisk.SetDriveSoundsEnabled(true); AT_PORTABLE_TEST_ASSERT(context, f->mixer.actual.Audible(now())); f->Run(7168);
	f->Slot().mDisk.SetDriveSoundsEnabled(false); AT_PORTABLE_TEST_ASSERT(context, !f->mixer.actual.Audible(now()));
	return true;
}
