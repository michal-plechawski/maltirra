#include "drive815portablefixture.h"
#include <cstdio>
using namespace Drive815Portable;
namespace {
	bool Read(Machine& f,uint32 drive,const Bytes& expected) {
		if(!f.Lock(drive)) return false; f.Execute(ReadSectorROM()); f.Run(400000); const uint16 crc=ATComputeCRC16(ATAdvanceCRC16(0xCDB4,0xFB),expected.data(),uint32(expected.size()));
		const auto actual=f.ReadRAM(); const bool ok=actual==expected && f.device->ReadByte(0x185)==uint8(crc>>8) && f.device->ReadByte(0x186)==uint8(crc);
		if(!ok) printf("815 read: drive=%u PC=%04X header=%02X/%02X/%02X/%02X CRC=%02X%02X expected=%04X\n",drive,unsigned(f.State().m6502.mPC),unsigned(f.device->ReadByte(0x180)),unsigned(f.device->ReadByte(0x181)),unsigned(f.device->ReadByte(0x182)),unsigned(f.device->ReadByte(0x183)),unsigned(f.device->ReadByte(0x185)),unsigned(f.device->ReadByte(0x186)),unsigned(crc));
		return ok;
	}
	bool WriteSector(bool invert) {
		for(uint32 d=0;d<2;++d) { Config c; c.invert=invert; auto f=std::make_unique<Machine>(c); const auto old=f->Stored(363,1-d); f->Head(d); f->Align(f->SectorStart(363,d)); MFM field; field.Field(Bytes(256,0x5A)); f->WriteRaw(field.bytes,d);
			ATDiskVirtualSectorInfo v {}; f->Image(d).GetVirtualSectorInfo(363,v); ATDiskPhysicalSectorInfo p {}; if(v.mNumPhysSectors) f->Image(d).GetPhysicalSectorInfo(v.mStartPhysSector,p);
			if(f->Stored(363,d)!=Bytes(256,invert ? 0xA5 : 0x5A) || !(p.mFDCStatus&8) || f->Stored(363,1-d)!=old || !f->Image(d).IsDirty()) return false;
		} return true;
	}
}
bool ATTestAltirra815ReceiveClock(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); AT_PORTABLE_TEST_ASSERT(context, f->Lock(0) && !(f->device->ReadByte(0x380)&0x80)); return true;
}
bool ATTestAltirra815FIFO(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto reference=std::make_unique<Machine>(); AT_PORTABLE_TEST_ASSERT(context, f->Lock(0) && reference->Lock(0));
	// An overflow must retain the last three bytes with the same bit phase as a continuously serviced receiver.
	for(uint32 gap:{211U,997U,2003U,407U,3011U}) {
		Bytes expected; for(uint32 i=0;i<gap;++i) { reference->Run(1); if(reference->device->ReadByte(0x100)&0x80) expected.push_back(reference->device->ReadByte(0x101)); }
		f->Run(gap); Bytes actual; while(f->device->ReadByte(0x100)&0x80) { const uint8 peek=f->device->DebugReadByte(0x101); AT_PORTABLE_TEST_ASSERT(context, f->device->DebugReadByte(0x101)==peek); actual.push_back(f->device->ReadByte(0x101)); }
		AT_PORTABLE_TEST_ASSERT(context, expected.size()>=3 && actual==Bytes(expected.end()-3,expected.end()));
	}
	f->device->WriteByte(0x100,0x80); AT_PORTABLE_TEST_ASSERT(context, !(f->device->ReadByte(0x100)&0x80)); return true;
}
bool ATTestAltirra815MotorStop(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); AT_PORTABLE_TEST_ASSERT(context, f->Lock(0)); f->Motor(0,false); while(f->device->ReadByte(0x100)&0x80) f->device->ReadByte(0x101); f->Run(1000); AT_PORTABLE_TEST_ASSERT(context, !(f->device->ReadByte(0x100)&0x80) && !f->Slot().mbMotor); return true;
}
bool ATTestAltirra815ReadSector(ATPortableTestContext& context) {
	for(uint32 d=0;d<2;++d) { auto f=std::make_unique<Machine>(); Bytes data(256); for(uint32 i=0;i<256;++i) data[i]=uint8(i*17+9+d); f->Fill(363,data,d); AT_PORTABLE_TEST_ASSERT(context, Read(*f,d,data)); } return true;
}
bool ATTestAltirra815ReadInverted(ATPortableTestContext& context) {
	Config c; c.invert=true; auto f=std::make_unique<Machine>(c); f->Fill(363,Bytes(256,0x37)); AT_PORTABLE_TEST_ASSERT(context, Read(*f,0,Bytes(256,0xC8))); return true;
}
bool ATTestAltirra815WriteSector(ATPortableTestContext& context) { AT_PORTABLE_TEST_ASSERT(context, WriteSector(false)); return true; }
bool ATTestAltirra815WriteInverted(ATPortableTestContext& context) { AT_PORTABLE_TEST_ASSERT(context, WriteSector(true)); return true; }
bool ATTestAltirra815FormatTrack(ATPortableTestContext& context) {
	for(uint32 d=0;d<2;++d) for(bool good:{false,true}) { auto f=std::make_unique<Machine>(); MFM record; record.Sector(20,4,Bytes(256,0x5A),good); const auto old=f->Stored(363,1-d); f->WriteRaw(record.bytes,d); ATDiskVirtualSectorInfo v {}; f->Image(d).GetVirtualSectorInfo(363,v); AT_PORTABLE_TEST_ASSERT(context, v.mNumPhysSectors==1); ATDiskPhysicalSectorInfo p {}; f->Image(d).GetPhysicalSectorInfo(v.mStartPhysSector,p); AT_PORTABLE_TEST_ASSERT(context, f->Stored(363,d)==Bytes(256,0x5A) && bool(p.mFDCStatus&8)==good && f->Stored(363,1-d)==old); } return true;
}
bool ATTestAltirra815FormatGeometry(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Fill(21,Bytes(256,0x37)); f->StepTo(0,0); MFM track; for(uint8 s=1;s<=18;++s) track.Sector(0,s,Bytes(256,s)); f->WriteRaw(track.bytes); AT_PORTABLE_TEST_ASSERT(context, f->Image().GetGeometry().mSectorsPerTrack==18 && f->Stored(21)==Bytes(256,0x37) && f->Stored(3)==Bytes(256,4)); return true;
}
bool ATTestAltirra815FormatProtection(ATPortableTestContext& context) {
	for(auto mode:{kATMediaWriteMode_RO,kATMediaWriteMode_VRWSafe}) { auto f=std::make_unique<Machine>(); auto old=f->Stored(363); f->Slot().mDisk.SetWriteMode(mode); MFM record; record.Sector(20,4,Bytes(256,0x5A)); f->WriteRaw(record.bytes); AT_PORTABLE_TEST_ASSERT(context, f->Stored(363)==old); } return true;
}
bool ATTestAltirra815CrossDriveWrite(ATPortableTestContext& context) {
	for(bool cross:{false,true}) { auto f=std::make_unique<Machine>(); if(cross) { f->StepTo(1,21); f->Head(0); } MFM record; record.Sector(cross ? 21 : 20,4,Bytes(256,0x68)); f->WriteRaw(record.bytes,1,false); AT_PORTABLE_TEST_ASSERT(context, f->Stored((cross ? 21 : 20)*18+3,1)==Bytes(256,0x68) && f->Stored(363)==Bytes(256,0)); } return true;
}
bool ATTestAltirra815WriteBounds(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Fill(363,Bytes(256,0x37)); const auto old=f->Stored(363); MFM record; record.Sector(20,4,Bytes(256,0x5A)); Bytes malformed(record.bytes.begin(),record.bytes.begin()+22); malformed.insert(malformed.begin()+1,0); f->WriteRaw(malformed); AT_PORTABLE_TEST_ASSERT(context, f->Image().GetGeometry().mSectorsPerTrack==18 && f->Stored(363)==old); record.bytes.resize(14); f->WriteRaw(record.bytes); AT_PORTABLE_TEST_ASSERT(context, f->Stored(363)==old); f->WriteRaw(Bytes(26140,0xAA)); AT_PORTABLE_TEST_ASSERT(context, f->Stored(363)==old); return true;
}
bool ATTestAltirra815MediaInvalidation(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Fill(363,Bytes(256,0x37)); AT_PORTABLE_TEST_ASSERT(context, Read(*f,0,Bytes(256,0x37))); f->Slot().Write(0x68,363); f->Slot().mDisk.OnDiskChanged(false); AT_PORTABLE_TEST_ASSERT(context, Read(*f,0,Bytes(256,0x68))); f->Slot().mDisk.UnloadDisk(); AT_PORTABLE_TEST_ASSERT(context, !f->Lock(0)); return true;
}
