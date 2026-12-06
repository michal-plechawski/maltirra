#include "8051portablefixture.h"
#include <at/atcpu/history.h>
using namespace MCS51Portable;
namespace {
	void Start(Machine& f,unsigned timer,uint8 mode,uint8 high,uint8 low) { f.WriteSFR(0x89,uint8(mode<<(timer*4)));f.WriteSFR(uint8(0x8C+timer),high);f.WriteSFR(uint8(0x8A+timer),low);f.WriteSFR(0x88,uint8(0x10<<(timer*2))); }
	void Stop(Machine& f,unsigned timer) { f.Program({0xC2,uint8(0x8C+timer*2)});f.Run(1); }
}
bool ATTestCoProc8051TimerWidths(ATPortableTestContext& context) {
	for(unsigned timer=0;timer<2;++timer)for(unsigned mode=0;mode<2;++mode) {auto f=std::make_unique<Machine>();Start(*f,timer,uint8(mode),0x12,0xF8);f->Nops(9);Stop(*f,timer);AT_PORTABLE_TEST_ASSERT(context,f->ReadSFR(uint8(0x8C+timer))==0x13&&f->ReadSFR(uint8(0x8A+timer))==(mode?0x02:0xE2));}return true;
}
bool ATTestCoProc8051TimerReload(ATPortableTestContext& context) {
	for(unsigned timer=0;timer<2;++timer) {auto f=std::make_unique<Machine>();Start(*f,timer,2,0xFC,0xFE);f->Nops(8);Stop(*f,timer);AT_PORTABLE_TEST_ASSERT(context,f->ReadSFR(uint8(0x8A+timer))==0xFF&&f->ReadSFR(uint8(0x8C+timer))==0xFC&&(f->ReadSFR(0x88)&(0x20<<(timer*2))));}return true;
}
bool ATTestCoProc8051TimerSplit(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();f->WriteSFR(0x89,0x33);f->WriteSFR(0x8A,0xFE);f->WriteSFR(0x8C,0xFD);f->WriteSFR(0x8B,0x67);f->WriteSFR(0x88,0x50);f->Nops(4);f->Program({0xC2,0x8C,0xC2,0x8E});f->Run(2);AT_PORTABLE_TEST_ASSERT(context,f->ReadSFR(0x8A)==3&&f->ReadSFR(0x8C)==3&&f->ReadSFR(0x8B)==0x67&&(f->ReadSFR(0x88)&0xA0)==0xA0);return true;
}
bool ATTestCoProc8051TimerBaudSplit(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();f->WriteSFR(0x89,0x33);f->WriteSFR(0x8D,0xFA);f->WriteSFR(0x8B,0xFC);f->WriteSFR(0x89,0x23);f->Nops(10);f->WriteSFR(0x89,0x33);AT_PORTABLE_TEST_ASSERT(context,f->ReadSFR(0x8B)==0xFC&&f->ReadSFR(0x8D)==0xFA&&!(f->ReadSFR(0x88)&0x80));return true;
}
bool ATTestCoProc8051TimerGate(ATPortableTestContext& context) {
	for(unsigned timer=0;timer<2;++timer) {auto f=std::make_unique<Machine>();Start(*f,timer,9,0,0);if(timer)f->cpu.AssertIrq1();else f->cpu.AssertIrq();f->Nops(5);AT_PORTABLE_TEST_ASSERT(context,f->ReadSFR(uint8(0x8A+timer))==0);if(timer)f->cpu.NegateIrq1();else f->cpu.NegateIrq();f->Nops(7);if(timer)f->cpu.AssertIrq1();else f->cpu.AssertIrq();f->Nops(3);AT_PORTABLE_TEST_ASSERT(context,f->ReadSFR(uint8(0x8A+timer))==7);}return true;
}
bool ATTestCoProc8051TimerCounters(ATPortableTestContext& context) {
	for(unsigned timer=0;timer<2;++timer) {auto f=std::make_unique<Machine>();Start(*f,timer,5,0,0);bool& pin=timer?f->t1:f->t0;for(unsigned i=0;i<5;++i){pin=false;f->Nops(1);pin=true;f->Nops(1);}AT_PORTABLE_TEST_ASSERT(context,f->ReadSFR(uint8(0x8A+timer))==5);pin=false;f->Nops(4);AT_PORTABLE_TEST_ASSERT(context,f->ReadSFR(uint8(0x8A+timer))==6);f->Nops(8);AT_PORTABLE_TEST_ASSERT(context,f->ReadSFR(uint8(0x8A+timer))==6);}return true;
}
bool ATTestCoProc8051TimerIRQ(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();f->Put(0x0B,{0xE5,0x88,0xF5,0x42,0x05,0x40,0x32});f->Put(0x1B,{0x05,0x41,0x32});f->WriteSFR(0x88,0xA0);f->WriteSFR(0xA8,0x8A);f->Program({0x80,0xFE});f->Run(60);AT_PORTABLE_TEST_ASSERT(context,f->cpu.ReadByte(0x40)==1&&f->cpu.ReadByte(0x41)==1&&(f->cpu.ReadByte(0x42)&0x80)&&!(f->ReadSFR(0x88)&0xA0));return true;
}
bool ATTestCoProc8051InterruptCycles(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();f->WriteSFR(0x89,1);f->WriteSFR(0x88,0x11);f->WriteSFR(0xA8,0x81);f->Nops(1);f->WriteSFR(0x8A,0);f->Program({0x80,0xFE});const auto start=f->cpu.GetTime();f->cpu.AssertIrq();f->Run(1);AT_PORTABLE_TEST_ASSERT(context,f->State().m8051.mPC==0x100&&f->cpu.GetSP()==7&&f->cpu.GetTime()==start+1);f->Run(1);AT_PORTABLE_TEST_ASSERT(context,f->State().m8051.mPC==3&&f->cpu.GetSP()==9&&f->cpu.GetTime()==start+2&&f->cpu.ReadByte(8)==0&&f->cpu.ReadByte(9)==1);AT_PORTABLE_TEST_ASSERT(context,f->ReadSFR(0x8A)==3);return true;
}
bool ATTestCoProc8051PartialCycles(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();Start(*f,1,1,0,0);auto s=f->State();s.m8051.mPC=0x100;s.m8051.mA=0xA5;s.m8051.mB=7;f->cpu.SetExecState(s);f->Put(0x100,{0x84});const uint32 start=f->cpu.GetTime();for(unsigned i=1;i<=3;++i){f->Run(1);AT_PORTABLE_TEST_ASSERT(context,f->State().m8051.mPC==0x100&&f->State().m8051.mA==0xA5&&f->cpu.GetTime()==start+i);}f->Run(1);AT_PORTABLE_TEST_ASSERT(context,f->State().m8051.mA==0xA5/7&&f->State().m8051.mPC==0x101);f->WriteSFR(0x88,0);AT_PORTABLE_TEST_ASSERT(context,f->ReadSFR(0x8B)==6);f->Program({0x84});f->Run(1);const auto time=f->cpu.GetTime();f->cpu.WarmReset();AT_PORTABLE_TEST_ASSERT(context,f->cpu.GetTime()==time&&f->State().m8051.mPC==0);f->Program({0});f->Run(1);AT_PORTABLE_TEST_ASSERT(context,f->State().m8051.mPC==0x101);return true;
}
bool ATTestCoProc8051TimerWrites(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();Start(*f,0,1,0,0);f->Nops(3);f->WriteSFR(0x8A,0xF0);f->Nops(2);Stop(*f,0);AT_PORTABLE_TEST_ASSERT(context,f->ReadSFR(0x8A)==0xF3&&f->ReadSFR(0x8C)==0);return true;
}
bool ATTestCoProc8051INT1(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();f->Put(0x13,{0x05,0x40,0x32});f->WriteSFR(0x88,4);f->WriteSFR(0xA8,0x84);f->Program({0x80,0xFE});f->cpu.AssertIrq1();f->Run(40);AT_PORTABLE_TEST_ASSERT(context,f->cpu.ReadByte(0x40)==1);f->cpu.AssertIrq1();f->Run(20);AT_PORTABLE_TEST_ASSERT(context,f->cpu.ReadByte(0x40)==1);f->cpu.NegateIrq1();f->cpu.AssertIrq1();f->Run(40);AT_PORTABLE_TEST_ASSERT(context,f->cpu.ReadByte(0x40)==2);return true;
}
bool ATTestCoProc8051HistoryWrap(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();auto history=std::make_unique<ATCPUHistoryEntry[]>(131072);f->cpu.SetHistoryBuffer(history.get());auto s=f->State();s.m8051.mPC=0xFFFF;s.m8051.mP1=0xA6;s.m8051.mP2=0xB7;f->cpu.SetExecState(s);f->Put(0xFFFF,{2,1,0x23});const auto start=f->cpu.GetTime();f->Run(2);AT_PORTABLE_TEST_ASSERT(context,f->State().m8051.mPC==0x123&&f->cpu.GetHistoryCounter()==1&&history[0].mCycle==start&&history[0].mOpcode[0]==2&&history[0].mOpcode[1]==1&&history[0].mOpcode[2]==0x23&&history[0].m8051_P1==0xA6&&history[0].m8051_P2==0xB7);f->cpu.SetHistoryBuffer(nullptr);return true;
}
