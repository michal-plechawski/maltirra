#include <at/attest/portabletest.h>
#include "v3021portablefixture.h"
using namespace V3021Portable;
bool ATTestEmulationV3021Init(ATPortableTestContext& context) {
	Bus f; AT_PORTABLE_TEST_ASSERT(context,f.Save()==Bytes(10,0xFF) && f.Save(true)==Bytes(10,0xFF) && !f.rtc.DebugReadBit() && !f.rtc.ReadBit() && !f.calendarReads); f.Write(7,0xA6); f.rtc.Init(); AT_PORTABLE_TEST_ASSERT(context,f.Save()==Bytes(10,0xFF) && f.Save(true)==Bytes(10,0xFF)); return true;
}
bool ATTestEmulationV3021Constructor(ATPortableTestContext& context) {
	ATRTCV3021Emulator rtc; ATRTCV3021Emulator::NVState s {}; rtc.Save(s,false); AT_PORTABLE_TEST_ASSERT(context,std::all_of(std::begin(s.mData),std::end(s.mData),[](uint8 v){return v==0xFF;}) && !rtc.DebugReadBit()); return true;
}
bool ATTestEmulationV3021Storage(ATPortableTestContext& context) {
	Bus f; const Bytes b={0xA6,0x59,0x37,0xE2,0x75,0xC3,0x18,0x90,0x01,0x80}; f.Load(b); AT_PORTABLE_TEST_ASSERT(context,f.Save()==b && f.Save(true)==b && f.Registers()==b && !f.calendarReads); return true;
}
bool ATTestEmulationV3021AddressAndData(ATPortableTestContext& context) {
	Bus f; for(unsigned a=0;a<10;++a) for(unsigned v=0;v<256;++v) { f.Write(uint8(a),uint8(v)); AT_PORTABLE_TEST_ASSERT(context,f.Read(uint8(a))==v && f.Save(true)[a]==v); } AT_PORTABLE_TEST_ASSERT(context,!f.calendarReads); return true;
}
bool ATTestEmulationV3021BitOrder(ATPortableTestContext& context) {
	Bus f; f.rtc.WriteBit(true); f.rtc.WriteBit(false); f.rtc.WriteBit(true); f.rtc.WriteBit(false); const bool bits[]={false,true,true,false,false,true,false,true}; for(bool b:bits) f.rtc.WriteBit(b); AT_PORTABLE_TEST_ASSERT(context,f.Save()[5]==0xA6 && f.Read(5)==0xA6 && f.Read(10)==0xFF); return true;
}
bool ATTestEmulationV3021Reserved(ATPortableTestContext& context) {
	Bus f; const auto original=f.Save(); for(uint8 a:{uint8(10),uint8(11),uint8(12),uint8(13)}) { for(uint8 v:{uint8(0),uint8(0xA6),uint8(0xFF)}) { f.Write(a,v); AT_PORTABLE_TEST_ASSERT(context,f.Read(a)==0xFF && f.Save()==original && f.Save(true)==original); } } AT_PORTABLE_TEST_ASSERT(context,!f.calendarReads); return true;
}
bool ATTestEmulationV3021DebugRead(ATPortableTestContext& context) {
	Bus f; f.Write(3,0xA6); f.Address(3); for(unsigned b=0;b<8;++b) { const bool expected=(0xA6&(1U<<b))!=0; for(unsigned i=0;i<5;++i) AT_PORTABLE_TEST_ASSERT(context,f.rtc.DebugReadBit()==expected); AT_PORTABLE_TEST_ASSERT(context,f.rtc.ReadBit()==expected); } AT_PORTABLE_TEST_ASSERT(context,!f.rtc.DebugReadBit() && !f.calendarReads); return true;
}
bool ATTestEmulationV3021PartialAddress(ATPortableTestContext& context) {
	for(unsigned count=0;count<4;++count) { Bus f; f.Write(2,0x59); for(unsigned b=0;b<count;++b) f.rtc.WriteBit(true); AT_PORTABLE_TEST_ASSERT(context,!f.rtc.ReadBit()); f.Write(2,0xA6); AT_PORTABLE_TEST_ASSERT(context,f.Read(2)==0xA6 && f.Read(9)==0xFF); } return true;
}
bool ATTestEmulationV3021PartialWrite(ATPortableTestContext& context) {
	for(unsigned count=0;count<8;++count) { Bus f; f.Write(6,0x59); f.Address(6); for(unsigned b=0;b<count;++b) f.rtc.WriteBit((0xA6&(1U<<b))!=0); AT_PORTABLE_TEST_ASSERT(context,f.Save()[6]==0x59 && f.Save(true)[6]==0x59); for(unsigned b=count;b<8;++b) f.rtc.WriteBit((0xA6&(1U<<b))!=0); AT_PORTABLE_TEST_ASSERT(context,f.Read(6)==0xA6 && f.Save(true)[6]==0xA6); } return true;
}
bool ATTestEmulationV3021EightReadSync(ATPortableTestContext& context) {
	for(unsigned phase=0;phase<12;++phase) { Bus f; f.Write(4,0x59); for(unsigned b=0;b<std::min(phase,4U);++b) f.rtc.WriteBit((4&(1U<<b))!=0); for(unsigned b=4;b<phase;++b) f.rtc.ReadBit(); f.Sync(); f.Write(4,0xA6); AT_PORTABLE_TEST_ASSERT(context,f.Read(4)==0xA6); } return true;
}
bool ATTestEmulationV3021DebugPartialAddress(ATPortableTestContext& context) {
	Bus f; f.Write(5,0xA6); f.rtc.WriteBit(true); f.rtc.WriteBit(false); for(unsigned i=0;i<10;++i) AT_PORTABLE_TEST_ASSERT(context,!f.rtc.DebugReadBit()); f.rtc.WriteBit(true); f.rtc.WriteBit(false); AT_PORTABLE_TEST_ASSERT(context,f.Receive()==0xA6); return true;
}
bool ATTestEmulationV3021Calendar(ATPortableTestContext& context) {
	Bus f; f.Command(15); AT_PORTABLE_TEST_ASSERT(context,f.Registers()==Bytes({0,0xFF,0x47,0x58,0x23,0x29,2,0x24,4,9}) && f.calendarReads==1); f.Command(15); AT_PORTABLE_TEST_ASSERT(context,f.Read(1)==0 && f.calendarReads==2); return true;
}
bool ATTestEmulationV3021CalendarLatch(ATPortableTestContext& context) {
	Bus f; f.Command(15); f.now.tm_sec=1; f.now.tm_min=2; f.now.tm_hour=3; AT_PORTABLE_TEST_ASSERT(context,f.Read(2)==0x47 && f.Read(3)==0x58 && f.Read(4)==0x23 && f.calendarReads==1); f.Command(15); AT_PORTABLE_TEST_ASSERT(context,f.Read(2)==1 && f.Read(3)==2 && f.Read(4)==3 && f.Read(1)==7 && f.calendarReads==2); return true;
}
bool ATTestEmulationV3021Weekdays(ATPortableTestContext& context) {
	Bus f; for(unsigned d=0;d<7;++d) { f.now.tm_wday=int(d); f.Command(15); AT_PORTABLE_TEST_ASSERT(context,f.Read(8)==(d ? d : 7)); } return true;
}
bool ATTestEmulationV3021YearBoundary(ATPortableTestContext& context) {
	struct Date { int year,month,day,yday,wday; uint8 week; }; const Date dates[]={
		{2015,12,31,364,4,0},{2016,1,1,0,5,0},{2016,1,4,3,1,1},{2018,12,31,364,1,1},
		{2020,12,28,362,1,0},{2021,1,3,2,0,0},{2021,1,4,3,1,1},{2023,1,1,0,0,0x52},
		{2024,1,1,0,1,1},{2026,12,23,356,3,0x52},{1900,12,31,364,1,1},{2000,1,1,0,6,0x52},
		{2000,12,31,365,0,0x52},{2100,12,31,364,5,0x52},{2101,1,1,0,6,0x52},
		{2400,1,1,0,6,0x52},{2401,1,1,0,1,1}
	};
	for(const auto& d:dates) { Bus f; f.now.tm_year=d.year-1900; f.now.tm_mon=d.month-1; f.now.tm_mday=d.day; f.now.tm_yday=d.yday; f.now.tm_wday=d.wday; f.Command(15); AT_PORTABLE_TEST_ASSERT(context,f.Read(9)==d.week); } return true;
}
bool ATTestEmulationV3021ChangedFlags(ATPortableTestContext& context) {
	Bus f; f.Command(15); f.now.tm_sec=48; f.Command(15); AT_PORTABLE_TEST_ASSERT(context,f.Read(1)==1); f.now.tm_min=59; f.Command(15); AT_PORTABLE_TEST_ASSERT(context,f.Read(1)==2); f.now.tm_hour=22; f.Command(15); AT_PORTABLE_TEST_ASSERT(context,f.Read(1)==4); f.Command(15); AT_PORTABLE_TEST_ASSERT(context,f.Read(1)==0); return true;
}
bool ATTestEmulationV3021Shadow(ATPortableTestContext& context) {
	Bus f; const Bytes b={0xA6,0x59,0x37,0xE2,0x75,0xC3,0x18,0x90,0x01,0x80}; f.Load(b); f.Command(15); AT_PORTABLE_TEST_ASSERT(context,f.Save()!=b && f.Save(true)==b); f.rtc.Restore(); AT_PORTABLE_TEST_ASSERT(context,f.Save()==b && f.Save(true)==b); return true;
}
bool ATTestEmulationV3021ShadowWrites(ATPortableTestContext& context) {
	Bus f; f.Load(Bytes(10,0xA6)); f.Command(15); f.Write(3,0x59); f.Write(8,0x37); f.Command(15); f.rtc.Restore(); auto expected=Bytes(10,0xA6); expected[3]=0x59; expected[8]=0x37; AT_PORTABLE_TEST_ASSERT(context,f.Save()==expected && f.Save(true)==expected); return true;
}
bool ATTestEmulationV3021TimeSetLock(ATPortableTestContext& context) {
	Bus f; f.Write(0,0x10); f.Write(1,0xA6); f.Command(14); AT_PORTABLE_TEST_ASSERT(context,f.Read(1)==0xA6 && !f.calendarReads); f.Write(0,0); f.Command(14); AT_PORTABLE_TEST_ASSERT(context,f.Read(1)==0 && f.Save(true)[1]==0xA6 && !f.calendarReads); return true;
}
bool ATTestEmulationV3021CommandBoundary(ATPortableTestContext& context) {
	Bus f; f.Command(15); f.Write(9,0xA6); AT_PORTABLE_TEST_ASSERT(context,f.Read(9)==0xA6 && f.calendarReads==1); f.Write(0,0); f.Command(14); f.Write(2,0x59); AT_PORTABLE_TEST_ASSERT(context,f.Read(2)==0x59 && f.calendarReads==1); return true;
}
bool ATTestEmulationV3021SaveDoesNotAdvance(ATPortableTestContext& context) {
	Bus f; f.Write(7,0xA6); f.Address(7); AT_PORTABLE_TEST_ASSERT(context,!f.rtc.ReadBit()); const auto saved=f.Save(),shadow=f.Save(true); AT_PORTABLE_TEST_ASSERT(context,saved==shadow && f.rtc.ReadBit()); uint8 tail=0; for(unsigned b=2;b<8;++b) if(f.rtc.ReadBit()) tail|=uint8(1U<<b); AT_PORTABLE_TEST_ASSERT(context,tail==0xA4); return true;
}
bool ATTestEmulationV3021HostClock(ATPortableTestContext& context) {
	Bus f; f.rtc.SetTimeProvider({}); f.Command(15); const auto v=f.Registers(); const auto valid=[](uint8 x,unsigned lo,unsigned hi){const unsigned n=(x>>4)*10+(x&15);return (x&15)<10 && (x>>4)<10 && n>=lo && n<=hi;}; AT_PORTABLE_TEST_ASSERT(context,valid(v[2],0,59) && valid(v[3],0,59) && valid(v[4],0,23) && valid(v[5],1,31) && valid(v[6],1,12) && valid(v[7],0,99) && valid(v[8],1,7) && valid(v[9],0,52) && !f.calendarReads); return true;
}
