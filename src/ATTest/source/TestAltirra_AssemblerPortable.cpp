// Golden instruction bytes, assembler transactions and execution on real CPUs.
#include <at/attest/portabletest.h>
#include "assemblerportablefixture.h"
#include "maincpuportablefixture.h"
#include "simulatorportablefixture.h"
#include <at/atdebugger/target.h>
#include <array>
#include <cstring>
#include <memory>
#include <limits>
using namespace ATAssemblerTest;

bool ATTestAltirraAssemblerLifecycle(ATPortableTestContext& context) {
	Fixture f; AT_PORTABLE_TEST_ASSERT(context,!f.command->IsBusy() && f.Prompt()=="2000");
	AT_PORTABLE_TEST_ASSERT(context,f.Line("; comment") && f.writes.empty() && f.Prompt()=="2000");
	AT_PORTABLE_TEST_ASSERT(context,!f.Line("   ") && f.writes.empty());
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("NOP",{0xea}) && f.Prompt()=="2001");
	f.output.clear(); f.command->EndCommand(); AT_PORTABLE_TEST_ASSERT(context,f.output=="2001: end\n");
	for(unsigned missing=0;missing<3;++missing) {
		auto services=f.Services(); if(missing==0) services.mpDefineSymbol={}; if(missing==1) services.mpResolveSymbol={}; if(missing==2) services.mpWriteMemory={};
		vdrefptr<IATDebuggerActiveCommand> cmd; bool rejected=false;
		try { ATCreateDebuggerCmdAssemble(0x2000,services,~cmd); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && !cmd);
	}
	vdrefptr<IATDebuggerActiveCommand> unbound; ATCreateDebuggerCmdAssemble(0x2000,~unbound); bool rejected=false;
	try { unbound->ProcessSubCommand("NOP"); } catch(const MyError&) { rejected=true; }
	AT_PORTABLE_TEST_ASSERT(context,rejected);
	return true;
}
bool ATTestAltirraAssembler6502(ATPortableTestContext& context) {
	Fixture f;
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("lda #$12",{0xa9,0x12}) && f.Encodes("STA $34",{0x85,0x34}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("LDA $1234",{0xad,0x34,0x12}) && f.Encodes("LDA $34,X",{0xb5,0x34}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("LDA $1234,X",{0xbd,0x34,0x12}) && f.Encodes("LDA $1234,Y",{0xb9,0x34,0x12}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("LDA ($20,X)",{0xa1,0x20}) && f.Encodes("LDA ($20),Y",{0xb1,0x20}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("LDX $20,Y",{0xb6,0x20}) && f.Encodes("LDY $20,X",{0xb4,0x20}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("JMP ($1234)",{0x6c,0x34,0x12}) && f.Encodes("ASL",{0x0a}) && f.Encodes("RTS",{0x60}));
	return true;
}
bool ATTestAltirraAssembler65C02(ATPortableTestContext& context) {
	Fixture f;
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("STZ $20",{0x64,0x20}) && f.Encodes("STZ $1234",{0x9c,0x34,0x12}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("LDA ($20)",{0xb2,0x20}) && f.Encodes("JMP ($1234,X)",{0x7c,0x34,0x12}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("PHX",{0xda}) && f.Encodes("PLY",{0x7a}) && f.Encodes("TSB $20",{0x04,0x20}));
	return true;
}
bool ATTestAltirraAssembler65C816(ATPortableTestContext& context) {
	Fixture f;
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("LDA $123456",{0xaf,0x56,0x34,0x12}) && f.Encodes("LDA $123456,X",{0xbf,0x56,0x34,0x12}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("LDA [$20]",{0xa7,0x20}) && f.Encodes("LDA [$20],Y",{0xb7,0x20}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("LDA $20,S",{0xa3,0x20}) && f.Encodes("LDA ($20,S),Y",{0xb3,0x20}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("JML $123456",{0x5c,0x56,0x34,0x12}) && f.Encodes("JSL $123456",{0x22,0x56,0x34,0x12}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("JMP [$1234]",{0xdc,0x34,0x12}) && f.Encodes("MVN $01,$02",{0x54,0x02,0x01}) && f.Encodes("MVP $01,$02",{0x44,0x02,0x01}));
	return true;
}
bool ATTestAltirraAssemblerWidths(ATPortableTestContext& context) {
	Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Line("LONGA ON") && f.Prompt()=="2000/M" && f.writes.empty());
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("LDA #$1234",{0xa9,0x34,0x12}) && f.Encodes("REP #$30",{0xc2,0x30}));
	AT_PORTABLE_TEST_ASSERT(context,f.Line("LONGI ON") && f.Encodes("LDX #$5678",{0xa2,0x78,0x56}));
	AT_PORTABLE_TEST_ASSERT(context,f.Line("LONGA OFF") && f.Encodes("LDA #$12",{0xa9,0x12}) && f.Encodes("LDY #$1234",{0xa0,0x34,0x12}));
	AT_PORTABLE_TEST_ASSERT(context,f.Line("LONGI OFF") && !f.Line("LDX #$1234") && f.writes.empty());
	return true;
}
bool ATTestAltirraAssemblerBranches(ATPortableTestContext& context) {
	Fixture f;
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("BNE $2004",{0xd0,0x02}));
	AT_PORTABLE_TEST_ASSERT(context,f.At(0x2000) && f.Encodes("BNE $1f82",{0xd0,0x80}));
	AT_PORTABLE_TEST_ASSERT(context,f.At(0x2000) && f.Encodes("BNE $2081",{0xd0,0x7f}));
	AT_PORTABLE_TEST_ASSERT(context,f.At(0x2000) && !f.Line("BNE $2082") && f.writes.empty() && f.Prompt()=="2000");
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("BRA $2100",{0x82,0xfd,0x00}));
	AT_PORTABLE_TEST_ASSERT(context,f.At(0x2000) && f.Encodes("BRL $2005",{0x82,0x02,0x00}));
	AT_PORTABLE_TEST_ASSERT(context,f.At(0xfffe) && f.Encodes("BNE $0000",{0xd0,0x00}));
	AT_PORTABLE_TEST_ASSERT(context,f.At(0x120000) && !f.Line("BNE $110010") && !f.Line("BRL $110010") && f.writes.empty());
	return true;
}
bool ATTestAltirraAssemblerLabels(ATPortableTestContext& context) {
	Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Line("start: LDA #$12") && f.symbols.at("start")==0x2000);
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("JMP start",{0x4c,0x00,0x20}));
	f.symbols["q"]=0x34;
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("LDA q",{0xa5,0x34}) && f.Encodes("LDA q+1",{0xa5,0x35}));
	AT_PORTABLE_TEST_ASSERT(context,f.At(0x2100) && f.Encodes("here: BNE hErE",{0xd0,0xfe}) && f.symbols.at("here")==0x2100);
	AT_PORTABLE_TEST_ASSERT(context,f.Line("only:") && f.writes.empty() && f.symbols.at("only")==0x2102);
	return true;
}
bool ATTestAltirraAssemblerExpressions(ATPortableTestContext& context) {
	Fixture f;
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("LDA #<(2+3*4)",{0xa9,0x0e}) && f.Encodes("LDA #>(($1234+4))",{0xa9,0x12}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("LDA #(20-5-3)",{0xa9,0x0c}) && f.Encodes("LDA #(24/3/2)",{0xa9,0x04}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("LDA #<($7fffffff+1)",{0xa9,0}) && f.Encodes("LDA #<(-$80000000)",{0xa9,0}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("LDA #<(4294967295*4294967295)",{0xa9,1}));
	AT_PORTABLE_TEST_ASSERT(context,f.At(0x2000) && f.Encodes("JMP *+3",{0x4c,0x03,0x20}));
	for(const char *s:{"LDA #(1/0)","LDA #(","LDA #$","LDA #()","LDA #(1+)","LDA #unknown"}) AT_PORTABLE_TEST_ASSERT(context,!f.Line(s) && f.writes.empty());
	return true;
}
bool ATTestAltirraAssemblerOriginAndStacking(ATPortableTestContext& context) {
	Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.At(0x123456) && f.Prompt()=="12:3456" && f.Encodes("NOP",{0xea}));
	AT_PORTABLE_TEST_ASSERT(context,f.At(0x2000) && f.Encodes("LDA:STA $40",{0xa5,0x40,0x85,0x40}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("CLC:ADC #1",{0x18,0x69,0x01}));
	AT_PORTABLE_TEST_ASSERT(context,!f.Line("ORG:NOP $3000") && f.writes.empty());
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("LDA $20,X++",{0xb5,0x20,0xe8,0xe8}) && f.Encodes("LDA ($20),Y+",{0xb1,0x20,0xc8}));
	return true;
}
bool ATTestAltirraAssemblerRepeatPseudos(ATPortableTestContext& context) {
	Fixture f;
	const char *names[]={"REQ","RNE","RPL","RMI","RCC","RCS","RVC","RVS"};
	const uint8 opcodes[]={0xf0,0xd0,0x10,0x30,0x90,0xb0,0x50,0x70};
	for(unsigned i=0;i<8;++i) AT_PORTABLE_TEST_ASSERT(context,f.At(0x2000) && f.Encodes(names[i],{opcodes[i],0xfe}));
	return true;
}
bool ATTestAltirraAssemblerSkipPseudos(ATPortableTestContext& context) {
	Fixture f;
	const char *names[]={"SEQ:NOP","SNE:NOP","SPL:NOP","SMI:NOP","SCC:NOP","SCS:NOP","SVC:NOP","SVS:NOP"};
	const uint8 opcodes[]={0xf0,0xd0,0x10,0x30,0x90,0xb0,0x50,0x70};
	for(unsigned i=0;i<8;++i) AT_PORTABLE_TEST_ASSERT(context,f.Encodes(names[i],{opcodes[i],1,0xea}));
	return true;
}
bool ATTestAltirraAssemblerJumpPseudos(ATPortableTestContext& context) {
	Fixture f;
	const char *names[]={"JEQ","JNE","JPL","JMI","JCC","JCS","JVC","JVS"};
	const uint8 opcodes[]={0xf0,0xd0,0x10,0x30,0x90,0xb0,0x50,0x70};
	for(unsigned i=0;i<8;++i) {
		char text[64]; std::snprintf(text,sizeof text,"%s $2008",names[i]);
		AT_PORTABLE_TEST_ASSERT(context,f.At(0x2000) && f.Encodes(text,{opcodes[i],6}));
		std::snprintf(text,sizeof text,"%s $2100",names[i]);
		AT_PORTABLE_TEST_ASSERT(context,f.At(0x2000) && f.Encodes(text,{uint8(opcodes[i]^0x20),3,0x4c,0x00,0x21}));
	}
	return true;
}
bool ATTestAltirraAssemblerArithmeticPseudos(ATPortableTestContext& context) {
	Fixture f;
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("ADD #1",{0x18,0x69,1}) && f.Encodes("SUB #1",{0x38,0xe9,1}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("ADB $10 $20 $30",{0x18,0xa5,0x10,0x65,0x20,0x85,0x30}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("SBB $10 $20 $30",{0x38,0xa5,0x10,0xe5,0x20,0x85,0x30}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("ADW $10 $20 $30",{0x18,0xa5,0x10,0x65,0x20,0x85,0x30,0xa5,0x11,0x65,0x21,0x85,0x31}));
	return true;
}
bool ATTestAltirraAssemblerMoves(ATPortableTestContext& context) {
	Fixture f;
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("MVA #$12 $30",{0xa9,0x12,0x85,0x30}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("MWA #$1234 $30",{0xa9,0x34,0x85,0x30,0xa9,0x12,0x85,0x31}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("MWA $ff $3000",{0xad,0xff,0,0x8d,0,0x30,0xad,0,1,0x8d,1,0x30}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("MWA $10,X+ $20",{0xb5,0x10,0x85,0x20,0xb5,0x11,0x85,0x21,0xe8,0xe8}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("PHR",{0x48,0x8a,0x48,0x98,0x48}) && f.Encodes("PLR",{0x68,0xa8,0x68,0xaa,0x68}));
	return true;
}
bool ATTestAltirraAssemblerWideCompare(ATPortableTestContext& context) {
	Fixture f;
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("CPB $10 $20",{0xa5,0x10,0xc5,0x20}));
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("CPW $10 $20",{0xa5,0x11,0xc5,0x21,0xd0,4,0xa5,0x10,0xc5,0x20}));
	AT_PORTABLE_TEST_ASSERT(context,!f.Line("CPW $10,X+ $20") && f.writes.empty());
	return true;
}
bool ATTestAltirraAssemblerErrorsAtomic(ATPortableTestContext& context) {
	Fixture f; const auto prompt=f.Prompt();
	for(const char *s:{"LDA #$100","LDA #1 garbage","JMP ($20),Y","LDA ($1000),Y","LDA ($20,Z)","LDA [$20","LDA $100,S","LDA:STA #1","SEQ","LDA $10,X+++","LDA $10,$100","BOGUS"})
		AT_PORTABLE_TEST_ASSERT(context,!f.Line(s) && f.writes.empty() && f.Prompt()==prompt);
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("NOP",{0xea}));
	return true;
}
bool ATTestAltirraAssemblerMetadataAtomic(ATPortableTestContext& context) {
	Fixture f;
	AT_PORTABLE_TEST_ASSERT(context,!f.Line("failed: LDA #$100") && f.definitions.empty() && f.symbols.empty());
	AT_PORTABLE_TEST_ASSERT(context,!f.Line("LONGA ON trailing") && f.Prompt()=="2000");
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("LDA #$12",{0xa9,0x12}) && !f.Line("LDA #$1234") && f.writes.empty());
	AT_PORTABLE_TEST_ASSERT(context,!f.Line("LONGI ON trailing") && f.Encodes("LDX #$12",{0xa2,0x12}));
	return true;
}
bool ATTestAltirraAssemblerReentry(ATPortableTestContext& context) {
	Fixture f; bool entered=false,rejected=false;
	f.resolver=[&](const char *) -> sint32 { if(!entered) { entered=true; try { f.command->ProcessSubCommand("NOP"); } catch(const MyError&) { rejected=true; } } return 0x3000; };
	AT_PORTABLE_TEST_ASSERT(context,f.Encodes("JMP entry",{0x4c,0,0x30}) && entered && rejected);
	return true;
}
bool ATTestAltirraAssemblerReleaseDuringOutput(ATPortableTestContext& context) {
	Fixture f; auto *command=f.command.get();
	f.outputHook=[&](const char *) { f.command=nullptr; };
	AT_PORTABLE_TEST_ASSERT(context,command->ProcessSubCommand("LDA #$12") && !f.command && f.writes.size()==1 && (f.writes[0].bytes==std::vector<uint8>{0xa9,0x12}));
	return true;
}
bool ATTestAltirraAssemblerProductionCPU(ATPortableTestContext& context) {
	Fixture f; auto cpu=std::make_unique<MainCPUPortableFixture>();
	f.writer=[&](uint32 a,const void *data,uint32 n) { for(uint32 i=0;i<n;++i) cpu->mRAM[(a+i)&0xffffff]=static_cast<const uint8 *>(data)[i]; };
	for(const char *s:{"LDA #$37","STA $7000","LDX #3","INX","RTS"}) AT_PORTABLE_TEST_ASSERT(context,f.Line(s));
	for(unsigned i=0;i<4;++i) AT_PORTABLE_TEST_ASSERT(context,cpu->Step()>0);
	AT_PORTABLE_TEST_ASSERT(context,cpu->mRAM[0x7000]==0x37 && cpu->mCPU.GetX()==4 && cpu->mCPU.GetA()==0x37);
	return true;
}
bool ATTestAltirraAssemblerProductionArithmetic(ATPortableTestContext& context) {
	Fixture f; auto cpu=std::make_unique<MainCPUPortableFixture>();
	f.writer=[&](uint32 a,const void *data,uint32 n) { for(uint32 i=0;i<n;++i) cpu->mRAM[(a+i)&0xffffff]=static_cast<const uint8 *>(data)[i]; };
	for(const char *s:{"LDA #7","SUB #2","STA $7000","LDA #$ff","ADD #2","STA $7001","JMP *"}) AT_PORTABLE_TEST_ASSERT(context,f.Line(s));
	AT_PORTABLE_TEST_ASSERT(context,cpu->RunCycles(100) && cpu->mRAM[0x7000]==5 && cpu->mRAM[0x7001]==1);
	return true;
}
bool ATTestAltirraAssemblerProductionWide(ATPortableTestContext& context) {
	Fixture f; auto cpu=std::make_unique<MainCPUPortableFixture>();
	f.writer=[&](uint32 a,const void *data,uint32 n) { for(uint32 i=0;i<n;++i) cpu->mRAM[(a+i)&0xffffff]=static_cast<const uint8 *>(data)[i]; };
	struct Wide { const char *line; uint32 width; bool decrement; };
	for(auto spec:{Wide{"INW $7000",2,false},{"INL $7000",3,false},{"IND $7000",4,false},{"DEW $7000",2,true},{"DEL $7000",3,true},{"DED $7000",4,true}}) {
		AT_PORTABLE_TEST_ASSERT(context,f.At(0x2000) && f.Line(spec.line) && f.Line("JMP *"));
		const uint32 mask=spec.width==4 ? 0xffffffffU : (1U<<(8*spec.width))-1;
		for(uint32 value:{0U,1U,0xffU,0x100U,0xffffU,0x10000U,0xffffffU,0xffffffffU}) {
			cpu->Prepare(kATCPUMode_6502,0x2000,1,false,0x25); cpu->mCPU.SetA(0x5a); cpu->mCPU.SetX(0x37); cpu->mCPU.SetY(0x68);
			for(uint32 i=0;i<spec.width;++i) cpu->mRAM[0x7000+i]=uint8(value>>(8*i));
			cpu->mRAM[0x7000+spec.width]=0xa6;
			AT_PORTABLE_TEST_ASSERT(context,cpu->RunCycles(300));
			uint32 actual=0; for(uint32 i=0;i<spec.width;++i) actual|=uint32(cpu->mRAM[0x7000+i])<<(8*i);
			AT_PORTABLE_TEST_ASSERT(context,actual==((spec.decrement ? value-1 : value+1)&mask));
			AT_PORTABLE_TEST_ASSERT(context,cpu->mRAM[0x7000+spec.width]==0xa6 && cpu->mCPU.GetA()==0x5a && cpu->mCPU.GetX()==0x37 && cpu->mCPU.GetY()==0x68 && cpu->mCPU.GetS()==0xfd && (cpu->mCPU.GetP()&1));
		}
	}
	return true;
}
bool ATTestAltirraAssemblerProductionPostincrement(ATPortableTestContext& context) {
	Fixture f; auto cpu=std::make_unique<MainCPUPortableFixture>();
	f.writer=[&](uint32 a,const void *data,uint32 n) { for(uint32 i=0;i<n;++i) cpu->mRAM[(a+i)&0xffffff]=static_cast<const uint8 *>(data)[i]; };
	AT_PORTABLE_TEST_ASSERT(context,f.Line("INW $10,X+") && f.Line("JMP *"));
	for(uint8 low:{uint8(0),uint8(0xff)}) {
		cpu->Prepare(); cpu->mRAM[0x10]=low; cpu->mRAM[0x11]=2; cpu->mRAM[0x12]=0x55;
		AT_PORTABLE_TEST_ASSERT(context,cpu->RunCycles(150) && cpu->mCPU.GetX()==2 && cpu->mRAM[0x10]==uint8(low+1) && cpu->mRAM[0x11]==uint8(low==0xff ? 3 : 2) && cpu->mRAM[0x12]==0x55);
	}
	return true;
}
bool ATTestAltirraAssemblerProductionMachine(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine; AT_PORTABLE_TEST_ASSERT(context,machine.BootReady()); machine.sim->Pause();
	Fixture f; f.writer=[&](uint32 a,const void *data,uint32 n) { for(uint32 i=0;i<n;++i) machine.sim->DebugGlobalWriteByte(a+i,static_cast<const uint8 *>(data)[i]); };
	for(const char *s:{"LDA #$5a","STA $7000","JMP *"}) AT_PORTABLE_TEST_ASSERT(context,f.Line(s));
	ATCPUExecState state {}; auto *target=machine.sim->GetDebugTarget(); target->GetExecState(state); state.m6502.mPC=0x2000; target->SetExecState(state); machine.sim->Resume();
	AT_PORTABLE_TEST_ASSERT(context,machine.Frames(3) && machine.sim->DebugReadByte(0x7000)==0x5a);
	return true;
}
