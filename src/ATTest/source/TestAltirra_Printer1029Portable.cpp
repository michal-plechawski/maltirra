#include "printer1029portablefixture.h"
#include <cstdio>
using namespace Printer1029Portable;

bool ATTestAltirraPrinter1029Interfaces(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto& d=*f->device; ATDeviceInfo info {}; d.GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, !strcmp(info.mpDef->mpTag,"1029full") && d.AsInterface(IATDeviceFirmware::kTypeID) && d.AsInterface(IATDeviceSIO::kTypeID) && d.AsInterface(IATDeviceScheduling::kTypeID) && !d.AsInterface(0));
	AT_PORTABLE_TEST_ASSERT(context, d.GetDisasmMode()==kATDebugDisasmMode_8048 && d.GetDisplayCPUClock()==10000000 && d.GetDebugTarget(0)==static_cast<IATDebugTarget *>(&d) && !d.GetDebugTarget(1) && f->manager.GetDeviceCount()==1);
	return true;
}

bool ATTestAltirraPrinter1029Firmware(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto& d=*f->device;
	AT_PORTABLE_TEST_ASSERT(context, d.GetFirmwareStatus()==ATDeviceFirmwareStatus::OK && !d.ReloadFirmware() && !d.GetWritableFirmwareDesc(0) && !d.IsWritableFirmwareDirty(0));
	Code c; c.Direct(0x30,0x67); c.Halt(); f->Program(c); f->Run(200);
	AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x30)==0x67);
	VDRemoveFileEx(f->files.File(L"1029.ROM").c_str()); d.ReloadFirmware();
	AT_PORTABLE_TEST_ASSERT(context, d.GetFirmwareStatus()==ATDeviceFirmwareStatus::Missing);
	return true;
}

bool ATTestAltirraPrinter1029CPU(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.Emit({0x23,0x37,0x03,5}); c.Store(0x30); c.Halt(); f->Program(c); f->Run(200);
	AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x30)==0x3C);
	auto s=f->State(); s.m8048.mPC=0xB65; s.m8048.mA=0x68; s.m8048.mPSW=0x98; s.m8048.mReg[1][0]=0x57; f->device->SetExecState(s);
	const auto after=f->State();
	AT_PORTABLE_TEST_ASSERT(context, after.m8048.mPC==0xB65 && after.m8048.mA==0x68 && after.m8048.mPSW==0x98 && f->RAM(0x18)==0x57);
	return true;
}

bool ATTestAltirraPrinter1029ROMBanks(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.Emit({0xF5,0x64,0}); f->Program(c);
	f->Vector(0xB00,Bytes{0x23,0x6A,0xB8,0x30,0xA0,0x64,5}); f->Run(200);
	AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x30)==0x6A && f->State().m8048.mPC==0xB05 && f->device->ReadByte(0xB00)==0x23);
	f->device->WriteByte(0xB00,0x12);
	AT_PORTABLE_TEST_ASSERT(context, f->device->ReadByte(0xB00)==0x23);
	return true;
}

bool ATTestAltirraPrinter1029Memory(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c;
	for(uint8 bank=0;bank<4;++bank) { c.Port(1,0xFC|bank); c.Emit({0xB8,0x37,0x23,uint8(0x12+bank),0x90}); }
	for(uint8 bank=0;bank<4;++bank) { c.Port(1,0xFC|bank); c.Emit({0xB8,0x37,0x80}); c.Store(0x30+bank); }
	c.Halt(); f->Program(c); f->Run(1000);
	for(uint8 bank=0;bank<4;++bank) AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x30+bank)==0xF2+bank && f->device->ReadByte(0x2037+256*bank)==0xF2+bank);
	f->device->PeripheralColdReset();
	for(uint32 i=0;i<1024;++i) AT_PORTABLE_TEST_ASSERT(context, f->device->ReadByte(0x2000+i)==0xFF);
	return true;
}

bool ATTestAltirraPrinter1029Ports(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.Port(0,0xFD); c.ReadPort(0,0x30); c.Port(1,0xF6); c.ReadPort(1,0x31); c.Halt(); f->Program(c); f->Run(200);
	AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x30)==0xFD && f->RAM(0x31)==0xF6);
	f->Command(true); f->Run(100); Code read; read.ReadPort(1,0x32); read.Halt(); f->Execute(read); f->Run(100);
	AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x32)==0xB6);
	return true;
}

bool ATTestAltirraPrinter1029PrinterSpec(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();
	AT_PORTABLE_TEST_ASSERT(context, f->output.GetGraphicalOutputCount()==1 && f->mixer.actual.adds==1);
	const auto& out=f->output.GetGraphicalOutput(0); const auto& g=out.GetGraphicsSpec();
	AT_PORTABLE_TEST_ASSERT(context, std::wstring(out.GetName())==L"1029 80-Column Printer (full emulation)" && Near(g.mPageWidthMM,215.9f) && Near(g.mPageVBorderMM,8) && Near(g.mDotRadiusMM,0.28f) && Near(g.mVerticalDotPitchMM,0.44704f) && g.mNumPins==7 && g.mbBit0Top && f->Columns().empty());
	return true;
}

bool ATTestAltirraPrinter1029MotionHold(ATPortableTestContext& context) {
	for(bool idleFirst:{false,true}) {
		auto f=std::make_unique<Machine>(); Code c;
		if(idleFirst) c.Delay(3,100);
		c.Port(0,0x7F); c.Delay(); c.Delay(5,222); c.Nops(100); c.Port(0,0xFF);
		c.Delay(10,80); c.Pin(); c.Halt(); f->Program(c); f->Run(400000);
		const auto dots=f->Columns();
		// 133418 machine cycles of forward movement, then a stationary pause.
		const float expected=(133418.0f-130000.0f)*25.4f/(60*2222);
		AT_PORTABLE_TEST_ASSERT(context, dots.size()==1 && dots[0].pins==1 && Near(dots[0].x,expected,0.002f) && Near(dots[0].y,8));
	}
	return true;
}

bool ATTestAltirraPrinter1029HeadHome(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.ReadPort(1,0x30); c.Port(0,0x7F); c.Delay(5,200); c.ReadPort(1,0x31); c.Port(0,0xFF); c.Port(0,0xDF); c.Delay(5,200); c.ReadPort(1,0x32); c.Halt();
	f->Program(c); f->Run(15000);
	AT_PORTABLE_TEST_ASSERT(context, (f->RAM(0x30)&0x80) && !(f->RAM(0x31)&0x80) && (f->RAM(0x32)&0x80));
	AT_PORTABLE_TEST_ASSERT(context, f->mixer.probe.Count(kATAudioSampleId_Printer1029Platen)==1 && f->mixer.probe.Count(kATAudioSampleId_Printer1029Retract)==1 && f->mixer.probe.Count(kATAudioSampleId_Printer1029Home)==1);
	return true;
}

bool ATTestAltirraPrinter1029RetractCancel(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.Port(0,0x7F); c.Delay(20,200); c.Port(0,0xFF); c.Port(0,0xDF); c.Delay(2,200); c.Port(0,0xFF); c.Halt(); f->Program(c); f->Run(50000);
	AT_PORTABLE_TEST_ASSERT(context, f->mixer.probe.Count(kATAudioSampleId_Printer1029Retract)==1 && !f->mixer.probe.Count(kATAudioSampleId_Printer1029Home));
	Code resume; resume.Port(0,0xDF); resume.Delay(10,200); resume.ReadPort(1,0x30); resume.Halt(); f->Execute(resume); f->Run(20000);
	AT_PORTABLE_TEST_ASSERT(context, f->mixer.probe.Count(kATAudioSampleId_Printer1029Retract)==2 && f->mixer.probe.Count(kATAudioSampleId_Printer1029Home)==1 && (f->RAM(0x30)&0x80));
	return true;
}

bool ATTestAltirraPrinter1029RetractReset(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.Port(0,0x7F); c.Delay(20,200); c.Port(0,0xFF); c.Port(0,0xDF); c.Halt(); f->Program(c); f->Run(24000);
	AT_PORTABLE_TEST_ASSERT(context, f->mixer.probe.Count(kATAudioSampleId_Printer1029Retract)==1 && !f->mixer.probe.Count(kATAudioSampleId_Printer1029Home));
	Code idle; idle.Halt(); f->Program(idle); f->Run(30000);
	AT_PORTABLE_TEST_ASSERT(context, !f->mixer.probe.Count(kATAudioSampleId_Printer1029Home) && f->State().m8048.mP1==0xFF);
	return true;
}

bool ATTestAltirraPrinter1029DotWaveform(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.Port(0,0x7F);
	// Sample well inside each high pulse, low interval and inter-column gap.
	const unsigned phases[]={30,100,275,400,1500,1800,2250}; unsigned elapsed=0;
	for(unsigned i=0;i<7;++i) {
		unsigned delay=phases[i]-elapsed;
		if(delay>=810) { c.Delay(2,200); delay-=810; }
		c.Nops(delay); c.Emit({0x23,0}); const auto store="store"+std::to_string(i); c.Branch(0x46,store); c.Emit({0x23,1}); c.Label(store); c.Store(0x30+i);
		// Low path is two cycles shorter; a full phase sample is still far from an edge.
		elapsed=phases[i]+9;
	}
	c.Halt(); f->Program(c); f->Run(10000);
	const uint8 expected[]={1,0,1,0,1,0,1};
	for(unsigned i=0;i<7;++i) AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x30+i)==expected[i]);
	return true;
}

bool ATTestAltirraPrinter1029DotCounter(ATPortableTestContext& context) {
	auto hardware=std::make_unique<Machine>(); hardware->Program(Counter());
	auto software=std::make_unique<Machine>(); software->Program(Counter(true));
	const uint64 hstart=hardware->Time(),sstart=software->Time();
	for(unsigned groups:{1U,5U,39U,80U}) {
		const uint32 hostCycles=uint32(std::ceil((groups*2222.0+220)*1789772.5/(10000000.0/15)));
		hardware->Until(hstart+hostCycles); software->Until(sstart+hostCycles);
		if(hardware->RAM(0x30)!=uint8(7*groups+1) || software->RAM(0x30)!=hardware->RAM(0x30))
			std::fprintf(stderr,"DOT groups=%u hardware=%u polling=%u expected=%u\n",groups,unsigned(hardware->RAM(0x30)),unsigned(software->RAM(0x30)),unsigned(uint8(7*groups+1)));
		AT_PORTABLE_TEST_ASSERT(context, hardware->RAM(0x30)==uint8(7*groups+1) && software->RAM(0x30)==hardware->RAM(0x30));
	}
	return true;
}

bool ATTestAltirraPrinter1029DotCounterStop(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Program(Counter()); f->Run(40000);
	Code stop; stop.Emit({0x65,0x42}); stop.Store(0x31); stop.Halt(); f->Execute(stop); f->Run(20000);
	Code sample; sample.Emit({0x42}); sample.Store(0x32); sample.Halt(); f->Execute(sample); f->Run(200);
	AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x31)==f->RAM(0x32) && f->RAM(0x31)>0);
	Code resume; resume.Emit({0x45}); resume.Label("count"); resume.Emit({0x42}); resume.Store(0x33); resume.Jump("count"); f->Execute(resume); f->Run(20000);
	AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x33)!=f->RAM(0x32));
	Code motorOff; motorOff.Port(0,0xFF); motorOff.Emit({0x42}); motorOff.Store(0x34); motorOff.Label("count"); motorOff.Emit({0x42}); motorOff.Store(0x35); motorOff.Jump("count"); f->Execute(motorOff); f->Run(20000);
	AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x34)==f->RAM(0x35));
	return true;
}

bool ATTestAltirraPrinter1029DotCounterReset(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Program(Counter()); f->Run(40000);
	Code idle; idle.Port(0,0x7F); idle.Delay(10,200); idle.Emit({0x42}); idle.Store(0x30); idle.Halt(); f->Program(idle); f->Run(20000);
	AT_PORTABLE_TEST_ASSERT(context, !f->RAM(0x30));
	f->Program(Counter()); f->Run(40000); const uint8 count=f->RAM(0x30);
	auto fresh=std::make_unique<Machine>(); fresh->Program(Counter()); fresh->Run(40000);
	AT_PORTABLE_TEST_ASSERT(context, count==fresh->RAM(0x30) && count>0);
	return true;
}

namespace {
	void Feed(Code& c,unsigned count,bool reverse=false,unsigned initial=0) {
		const uint8 phases[]={0,1,3,2}; c.Port(0,0xE3|(phases[initial]<<2));
		for(unsigned i=1;i<=count;++i) c.Port(0,0xE3|(phases[(initial+(reverse ? 4-i%4 : i))%4]<<2));
	}
}

bool ATTestAltirraPrinter1029PaperForward(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.Pin(); Feed(c,16); c.Pin(); c.Halt(); f->Program(c); f->Run(1000); const auto dots=f->Columns();
	AT_PORTABLE_TEST_ASSERT(context, dots.size()==2 && Near(dots[0].y,8) && Near(dots[1].y,8+7*0.44704f));
	return true;
}

bool ATTestAltirraPrinter1029PaperReverse(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; Feed(c,16); c.Pin(); Feed(c,16,true); c.Pin(); c.Halt(); f->Program(c); f->Run(1000); const auto dots=f->Columns();
	AT_PORTABLE_TEST_ASSERT(context, dots.size()==2 && Near(dots[0].y,8) && Near(dots[1].y,8+7*0.44704f));
	return true;
}

bool ATTestAltirraPrinter1029PaperPower(ATPortableTestContext& context) {
	for(unsigned initial=0;initial<4;++initial) {
		auto f=std::make_unique<Machine>(); Code c;
		for(uint8 phase:{0,1,3,2,0}) c.Port(0,0xF3|(phase<<2));
		Feed(c,1,false,initial); c.Pin(); c.Halt(); f->Program(c); f->Run(1000); const auto dots=f->Columns();
		AT_PORTABLE_TEST_ASSERT(context, dots.size()==1 && Near(dots[0].y,8+7*0.44704f/16));
	}
	return true;
}

bool ATTestAltirraPrinter1029PinColumns(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); const uint64 start=f->Time(); Code c; c.Port(0,0x7F); c.Nops(20);
	for(unsigned i=0;i<7;++i) { if(i) c.Nops(237); c.Port(0,0x3F); c.Port(0,0x7F); }
	c.Halt(); f->Program(c); f->Run(5000); const auto dots=f->Columns();
	AT_PORTABLE_TEST_ASSERT(context, dots.size()==7);
	for(unsigned i=0;i<7;++i) AT_PORTABLE_TEST_ASSERT(context, dots[i].pins==(1U<<i) && Near(dots[i].x,(24.0f-130000)*25.4f/(60*2222),0.002f));
	AT_PORTABLE_TEST_ASSERT(context, f->mixer.probe.Count(kATAudioSampleId_Printer1029Pin)==7 && f->mixer.actual.Audible(start));
	return true;
}

bool ATTestAltirraPrinter1029PinGap(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.Port(0,0x7F); c.Delay(4,200); c.Nops(178); c.Port(0,0x3F); c.Port(0,0x3F); c.Halt(); f->Program(c); f->Run(10000);
	AT_PORTABLE_TEST_ASSERT(context, f->Columns().empty() && f->mixer.probe.Count(kATAudioSampleId_Printer1029Pin)==1);
	return true;
}
