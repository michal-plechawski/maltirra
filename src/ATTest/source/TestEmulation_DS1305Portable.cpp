#include <at/attest/portabletest.h>
#include "ds1305portablefixture.h"
using namespace DS1305Portable;
bool ATTestEmulationDS1305Init(ATPortableTestContext& context) {
	Bus f; AT_PORTABLE_TEST_ASSERT(context,f.rtc.ReadState()); const auto v=f.Save(); AT_PORTABLE_TEST_ASSERT(context,std::all_of(v.begin(),v.end(),[](uint8 x){return !x;})); return true;
}
bool ATTestEmulationDS1305Storage(ATPortableTestContext& context) {
	Bus f; auto v=f.Save(); for(unsigned i=0;i<v.size();++i) v[i]=uint8(0x37+i*13); f.rtc.Load(v.data()); AT_PORTABLE_TEST_ASSERT(context,f.Save()==v);
	f.rtc.ColdReset(); AT_PORTABLE_TEST_ASSERT(context,f.Save()==v); f.rtc.Init(); const auto cleared=f.Save(); AT_PORTABLE_TEST_ASSERT(context,std::all_of(cleared.begin(),cleared.end(),[](uint8 x){return !x;})); return true;
}
bool ATTestEmulationDS1305UserRAM(ATPortableTestContext& context) {
	for(bool idle:{false,true}) { Bus f(idle); for(unsigned i=0;i<96;++i) f.Write(uint8(0x20+i),uint8(i^0xA6));
		for(unsigned i=0;i<96;++i) AT_PORTABLE_TEST_ASSERT(context,f.Read(uint8(0x20+i))==uint8(i^0xA6));
		AT_PORTABLE_TEST_ASSERT(context,!f.calendarReads);
	}
	return true;
}
bool ATTestEmulationDS1305BitOrder(ATPortableTestContext& context) {
	for(bool idle:{false,true}) { Bus f(idle); const Bytes data={0x80,1,0xA6,0x59,0,0xFF,0x37,0xEC}; f.Write(0x31,data); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x31,unsigned(data.size()))==data); }
	return true;
}
bool ATTestEmulationDS1305Burst(ATPortableTestContext& context) {
	for(bool idle:{false,true}) { Bus f(idle); Bytes data(96); for(unsigned i=0;i<data.size();++i) data[i]=uint8(0x37+i*13); f.Write(0x20,data);
		AT_PORTABLE_TEST_ASSERT(context,f.Read(0x20,96)==data); const auto stored=f.Save(); AT_PORTABLE_TEST_ASSERT(context,std::equal(data.begin(),data.end(),stored.begin()+0x12));
	}
	return true;
}
bool ATTestEmulationDS1305RAMWrap(ATPortableTestContext& context) {
	for(bool idle:{false,true}) { Bus f(idle); f.Write(0x7F,Bytes{0xA6,0x59,0x37}); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x7F,3)==Bytes({0xA6,0x59,0x37}) && f.Read(0x20)==0x59);
		Bytes data(289); for(unsigned i=0;i<data.size();++i) data[i]=uint8(i); f.Write(0x20,data); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x20)==32 && f.Read(0x21)==193 && f.Read(0x7F)==31);
	}
	return true;
}
bool ATTestEmulationDS1305ClockWrap(ATPortableTestContext& context) {
	for(bool idle:{false,true}) { Bus f(idle); f.Write(0x1F,Bytes{0xA6,0x59,0x37}); const auto stored=f.Save(); AT_PORTABLE_TEST_ASSERT(context,stored[0]==0x59 && stored[1]==0x37);
		AT_PORTABLE_TEST_ASSERT(context,f.Read(0x1F,4)==Bytes({0,0x47,0x58,0x23}) && f.calendarReads==1);
	}
	return true;
}
bool ATTestEmulationDS1305Disabled(ATPortableTestContext& context) {
	Bus f; for(unsigned i=0;i<64;++i) { f.rtc.WriteState(false,bool(i&1),true); AT_PORTABLE_TEST_ASSERT(context,f.rtc.ReadState()); }
	const auto stored=f.Save(); AT_PORTABLE_TEST_ASSERT(context,std::all_of(stored.begin(),stored.end(),[](uint8 x){return !x;})); f.Write(0x20,0xA6); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x20)==0xA6); return true;
}
bool ATTestEmulationDS1305AddressAbort(ATPortableTestContext& context) {
	for(bool idle:{false,true}) for(unsigned bits=0;bits<8;++bits) { Bus f(idle); f.rtc.WriteState(true,idle,false); for(unsigned b=0;b<bits;++b) f.Bit(true); f.End();
		f.Write(0x20,0xA6); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x20)==0xA6 && f.Read(0x7F)==0);
	}
	return true;
}
bool ATTestEmulationDS1305DataAbort(ATPortableTestContext& context) {
	for(bool idle:{false,true}) for(unsigned bits=0;bits<8;++bits) { Bus f(idle); f.Write(0x20,0x59); f.Begin(0xA0); for(unsigned b=0;b<bits;++b) f.Bit(true); f.End();
		AT_PORTABLE_TEST_ASSERT(context,f.Read(0x20)==0x59); f.Write(0x20,0xA6); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x20)==0xA6);
	}
	return true;
}
bool ATTestEmulationDS1305NoClockEdge(ATPortableTestContext& context) {
	for(bool idle:{false,true}) { Bus f(idle); f.Begin(0xA0);
		for(unsigned b=0;b<8;++b) { const bool v=(0xA6&(0x80>>b))!=0; f.rtc.WriteState(true,!idle,v); f.rtc.WriteState(true,!idle,!v); f.rtc.WriteState(true,idle,v); f.rtc.WriteState(true,idle,!v); }
		f.End(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x20)==0xA6);
	}
	return true;
}
bool ATTestEmulationDS1305ReadLine(ATPortableTestContext& context) {
	for(bool idle:{false,true}) { Bus f(idle); f.Write(0x20,0xA6); f.Begin(0x20); AT_PORTABLE_TEST_ASSERT(context,f.rtc.ReadState());
		for(unsigned b=0;b<8;++b) { f.rtc.WriteState(true,!idle,false); const bool bit=(0xA6&(0x80>>b))!=0; for(unsigned repeat=0;repeat<3;++repeat) AT_PORTABLE_TEST_ASSERT(context,f.rtc.ReadState()==bit); f.rtc.WriteState(true,idle,false); }
		f.End(); AT_PORTABLE_TEST_ASSERT(context,f.rtc.ReadState());
	}
	return true;
}
bool ATTestEmulationDS1305Clock24(ATPortableTestContext& context) {
	Bus f; for(unsigned h=0;h<24;++h) { f.now.tm_hour=int(h); const auto v=f.Read(0,7); AT_PORTABLE_TEST_ASSERT(context,v==Bytes({0x47,0x58,uint8((h/10)*16+h%10),5,0x29,2,0x24})); }
	AT_PORTABLE_TEST_ASSERT(context,f.calendarReads==24); return true;
}
bool ATTestEmulationDS1305Clock12(ATPortableTestContext& context) {
	for(bool idle:{false,true}) { Bus f(idle); f.Write(2,0x40);
		for(unsigned h=0;h<24;++h) { f.now.tm_hour=int(h); const unsigned hour=h%12?h%12:12; const uint8 expected=uint8(0x40|(h>=12?0x20:0)|(hour/10)*16|hour%10);
			AT_PORTABLE_TEST_ASSERT(context,f.Read(2)==expected && f.Read(2)==expected);
		}
		f.rtc.ColdReset(); AT_PORTABLE_TEST_ASSERT(context,f.Read(2)==0x71);
	}
	return true;
}
bool ATTestEmulationDS1305Calendar(ATPortableTestContext& context) {
	Bus f; f.now.tm_year=199; f.now.tm_mon=11; f.now.tm_mday=31; f.now.tm_wday=0; f.now.tm_hour=f.now.tm_min=f.now.tm_sec=0;
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0,7)==Bytes({0,0,0,1,0x31,0x12,0x99})); f.now.tm_year=200; f.now.tm_mon=0; f.now.tm_mday=1; f.now.tm_wday=1;
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0,7)==Bytes({0,0,0,2,1,1,0})); return true;
}
bool ATTestEmulationDS1305ClockSnapshot(ATPortableTestContext& context) {
	Bus f; f.Begin(0); AT_PORTABLE_TEST_ASSERT(context,f.Receive()==0x47 && f.calendarReads==1); f.now.tm_sec=1; f.now.tm_min=2; f.now.tm_hour=3;
	AT_PORTABLE_TEST_ASSERT(context,f.Receive()==0x58 && f.Receive()==0x23 && f.calendarReads==1); f.End(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0,3)==Bytes({1,2,3}) && f.calendarReads==2); return true;
}
bool ATTestEmulationDS1305AlarmPreservation(ATPortableTestContext& context) {
	Bus f; const Bytes alarms={0x56,0x34,0x61,0x87,0x12,0x45,0x52,7}; f.Write(7,alarms); f.Read(0,7);
	AT_PORTABLE_TEST_ASSERT(context,f.Read(7,8)==alarms); const auto stored=f.Save(); AT_PORTABLE_TEST_ASSERT(context,std::equal(alarms.begin(),alarms.end(),stored.begin()+7)); return true;
}
bool ATTestEmulationDS1305Registers(ATPortableTestContext& context) {
	Bus f; f.Write(0,Bytes{0xFF,0xFF,0x7F,7,0x31,0x12,0x99}); auto stored=f.Save(); AT_PORTABLE_TEST_ASSERT(context,stored[0]==0x7F && stored[1]==0x7F && stored[2]==0x7F && stored[3]==7 && stored[4]==0x31 && stored[5]==0x12 && stored[6]==0x99);
	f.Write(0x0F,0x87); f.Write(0x11,0xA5); stored=f.Save(); AT_PORTABLE_TEST_ASSERT(context,stored[0x0F]==0x87 && stored[0x11]==0xA5);
	for(unsigned a=0x12;a<0x20;++a) { f.Write(uint8(a),0xFF); AT_PORTABLE_TEST_ASSERT(context,f.Read(uint8(a))==0); } return true;
}
bool ATTestEmulationDS1305StatusReadOnly(ATPortableTestContext& context) {
	Bus f; auto stored=f.Save(); stored[0x10]=3; f.rtc.Load(stored.data()); f.Write(0x10,0xFF); AT_PORTABLE_TEST_ASSERT(context,f.Save()[0x10]==3); return true;
}
bool ATTestEmulationDS1305ColdReset(ATPortableTestContext& context) {
	for(bool idle:{false,true}) { Bus f(idle); f.Write(0x20,0xA6); f.Begin(0xA1); f.Bit(true); f.rtc.ColdReset(); AT_PORTABLE_TEST_ASSERT(context,f.rtc.ReadState() && f.Read(0x20)==0xA6 && !f.Read(0x21)); }
	return true;
}
bool ATTestEmulationDS1305HostClock(ATPortableTestContext& context) {
	Bus f; f.rtc.SetTimeProvider({}); const auto v=f.Read(0,7);
	const auto valid=[](uint8 x,unsigned lo,unsigned hi){const unsigned n=(x>>4)*10+(x&15);return (x&15)<10 && (x>>4)<10 && n>=lo && n<=hi;};
	AT_PORTABLE_TEST_ASSERT(context,valid(v[0],0,59) && valid(v[1],0,59) && valid(v[2],0,23) && v[3]>=1 && v[3]<=7 && valid(v[4],1,31) && valid(v[5],1,12) && valid(v[6],0,99) && !f.calendarReads); return true;
}
bool ATTestEmulationDS1305Diagnostics(ATPortableTestContext& context) {
	Bus f; f.Write(0x20,0xA6); f.Begin(0x20); f.rtc.WriteState(true,!f.idle,false); const bool bit=f.rtc.ReadState(); Text out; f.rtc.DumpStatus(out);
	AT_PORTABLE_TEST_ASSERT(context,out.value.find("DS1305 status:")!=std::string::npos && out.value.find("User NVRAM:")!=std::string::npos && out.value.find("20: A6")!=std::string::npos && f.rtc.ReadState()==bit && !f.calendarReads); return true;
}
