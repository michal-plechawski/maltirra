// Contracts for the original debugger expression parser and evaluator.
#include <at/attest/portabletest.h>
#include <at/atcore/address.h>
#include <debuggerexp.h>
#include <debugger.h>
#include <mmu.h>
#include <array>
#include <cstdio>
#include <cstring>
#include <limits>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "debugtargetportablefixture.h"
#include "simulatorportablefixture.h"

namespace {
using Node=std::unique_ptr<ATDebugExpNode>;
struct Target final : vdrefcounted<IATDebugTarget> {
	ATCPUExecState state {};
	ATDebugDisasmMode mode=kATDebugDisasmMode_6502;
	unsigned stateReads=0,normalReads=0;
	std::map<uint32,uint8> bytes;
	std::vector<uint32> reads;
	void *AsInterface(uint32) override { return nullptr; }
	const char *GetName() override { return "Expression boundary fixture"; }
	ATDebugDisasmMode GetDisasmMode() override { return mode; }
	float GetDisplayCPUClock() const override { return 1; }
	void GetExecState(ATCPUExecState& out) override { ++stateReads; out=state; }
	void SetExecState(const ATCPUExecState& in) override { state=in; }
	sint32 GetTimeSkew() override { return 0; }
	uint8 ReadByte(uint32 a) override { ++normalReads; return bytes[a]; }
	void ReadMemory(uint32 a,void *dst,uint32 n) override { for(uint32 i=0;i<n;++i) static_cast<uint8 *>(dst)[i]=ReadByte(a+i); }
	uint8 DebugReadByte(uint32 a) override { reads.push_back(a); return bytes[a]; }
	void DebugReadMemory(uint32 a,void *dst,uint32 n) override { for(uint32 i=0;i<n;++i) static_cast<uint8 *>(dst)[i]=DebugReadByte(a+i); }
	void WriteByte(uint32 a,uint8 v) override { bytes[a]=v; }
	void WriteMemory(uint32 a,const void *src,uint32 n) override { for(uint32 i=0;i<n;++i) bytes[a+i]=static_cast<const uint8 *>(src)[i]; }
};
struct Symbols final : IATDebuggerSymbolLookup {
	std::map<std::string,sint32> values {{"entry",0x2000},{"a",0x3456},{"module!label",0x4567},{"@loop",0x6789}};
	bool GetSourceFilePath(uint32,uint16,ATDebuggerSourceFileInfo&) override { return false; }
	bool LookupSymbol(uint32,uint32,ATSymbol&) override { return false; }
	bool LookupSymbol(uint32,uint32,ATDebuggerSymbol&) override { return false; }
	bool LookupLine(uint32,bool,uint32&,ATSourceLineInfo&) override { return false; }
	bool LookupFile(const wchar_t *,uint32&,uint16&) override { return false; }
	void GetLinesForFile(uint32,uint16,vdfastvector<ATSourceLineInfo>&) override {}
	sint32 ResolveSymbol(const char *s,bool,bool,bool) override { const auto it=values.find(s); return it==values.end() ? -1 : it->second; }
};
Node Parse(const char *text,IATDebuggerSymbolLookup *symbols=nullptr,ATDebuggerExprParseOpts opts={false,false},ATDebugExpEvalContext *immediate=nullptr) {
	return Node(ATDebuggerParseExpression(text,symbols,opts,immediate));
}
bool Value(const char *text,sint32 expected,const ATDebugExpEvalContext& ctx={},IATDebuggerSymbolLookup *symbols=nullptr,ATDebuggerExprParseOpts opts={false,false}) {
	try {
		auto node=Parse(text,symbols,opts); sint32 actual=0;
		if(node->Evaluate(actual,ctx) && actual==expected) return true;
		std::fprintf(stderr,"Expression '%s': expected %d, got %d or unavailable\n",text,expected,actual);
	} catch(const MyError& e) { std::fprintf(stderr,"Expression '%s': %s\n",text,e.c_str()); }
	return false;
}
bool Reject(const char *text,const ATDebuggerExprParseOpts& opts={false,false}) {
	try { auto node=Parse(text,nullptr,opts); std::fprintf(stderr,"Accepted malformed expression '%s'\n",text); return false; } catch(const ATDebuggerExprParseException&) { return true; }
}
struct Case { const char *text; sint32 expected; };
}

bool ATTestAltirraExpressionArithmetic(ATPortableTestContext& context) {
	for(auto c:{Case{"2+3*4",14},{"(2+3)*4",20},{"20-5-3",12},{"24/3/2",4},{"20%6",2},{"-7/3",-2},{"-7%3",-1},{"+7--3",10},{"10-(4-1)",7}})
		AT_PORTABLE_TEST_ASSERT(context,Value(c.text,c.expected));
	return true;
}
bool ATTestAltirraExpressionIntegerEdges(ATPortableTestContext& context) {
	constexpr sint32 min=std::numeric_limits<sint32>::min();
	for(auto c:{Case{"$7fffffff+1",min},{"$80000000-1",0x7fffffff},{"-$80000000",min},{"$ffffffff*$ffffffff",1},{"$80000000/-1",min},{"$80000000%-1",0},{"$100000000",0},{"%11111111111111111111111111111111",-1}})
		AT_PORTABLE_TEST_ASSERT(context,Value(c.text,c.expected));
	for(const char *s:{"1/0","1%0"}) { auto node=Parse(s); sint32 result=0x1234; AT_PORTABLE_TEST_ASSERT(context,!node->Evaluate(result,{}) && result==0x1234); }
	std::array<sint32,10> values {0x7fffffff,min}; ATDebugExpEvalContext ctx; ctx.mpTemporaries=values.data();
	for(auto c:{Case{"@t0+1",min},{"@t1-1",0x7fffffff},{"-@t1",min},{"@t0*@t0",1},{"@t1/-1",min},{"@t1%-1",0}})
		AT_PORTABLE_TEST_ASSERT(context,Value(c.text,c.expected,ctx));
	return true;
}
bool ATTestAltirraExpressionBases(ATPortableTestContext& context) {
	AT_PORTABLE_TEST_ASSERT(context,Value("$12|%0011",19) && Value("<$1234",0x34) && Value(">$1234",0x12));
	AT_PORTABLE_TEST_ASSERT(context,Value("10",16,{},nullptr,{true,false}));
	Symbols symbols;
	AT_PORTABLE_TEST_ASSERT(context,Value("face",0xface,{},&symbols,{false,true}));
	AT_PORTABLE_TEST_ASSERT(context,Value("100000000",-1,{},&symbols,{false,true}));
	AT_PORTABLE_TEST_ASSERT(context,Value("$12:3456",0x123456) && Value("18:13398",0x123456));
	AT_PORTABLE_TEST_ASSERT(context,Value("$12'3456",kATAddressSpace_PORTB+0x123456));
	return true;
}
bool ATTestAltirraExpressionLogical(ATPortableTestContext& context) {
	for(auto c:{Case{"1<2 and 3=3",1},{"0 or 7",1},{"!0",1},{"!5",0},{"!!5",1},{"2&3",2},{"2|4^1",7},{"2!=3",1},{"3<=3",1},{"4>=3",1},{"4>9",0},{"0 and (1/0)",0},{"1 or (1/0)",1}})
		AT_PORTABLE_TEST_ASSERT(context,Value(c.text,c.expected));
	return true;
}
bool ATTestAltirraExpressionConditional(ATPortableTestContext& context) {
	for(auto c:{Case{"0 ? 7 : 9",9},{"1 ? 2 : 0 ? 3 : 4",2},{"0 ? 1 : 0 ? 3 : 4",4},{"(0 ? 1 : 2) ? 3 : 4",3},{"1 ? 8 : 1/0",8}})
		AT_PORTABLE_TEST_ASSERT(context,Value(c.text,c.expected));
	// Adjacent digits around ':' retain the original banked-literal syntax.
	AT_PORTABLE_TEST_ASSERT(context,Value("1?2:3:4",0x20003));
	return true;
}
bool ATTestAltirraExpressionMissingContext(ATPortableTestContext& context) {
	ATDebugExpEvalContext ctx;
	for(const char *s:{"a","x","y","s","p","pc","db 0","dw 0","dsb 0","dsw 0","dsd 0","@ra","@t0","@frame","@clk","@cclk","@xpc","@tapepos","@hwwritereg(0)","@hpos","@vpos","@address","@read","@write","@value","@xbankreg","@xbankcpu","@xbankantic"}) {
		auto node=Parse(s); sint32 result=0x1234;
		AT_PORTABLE_TEST_ASSERT(context,!node->Evaluate(result,ctx) && result==0x1234);
	}
	return true;
}
bool ATTestAltirraExpressionRegistersAndCache(ATPortableTestContext& context) {
	auto target=vdmakerefptr(new Target); auto& r=target->state.m6502;
	r.mPC=0x2000; r.mA=2; r.mX=3; r.mY=4; r.mS=0xfd; r.mP=0x24;
	ATDebugExpEvalContext ctx; ctx.mpTarget=target;
	AT_PORTABLE_TEST_ASSERT(context,Value("pc+a+x+y+s+p",0x2000+2+3+4+0xfd+0x24,ctx) && target->stateReads==1);
	auto node=Parse("a+x"); target->stateReads=0; sint32 result;
	AT_PORTABLE_TEST_ASSERT(context,node->Evaluate(result,ctx) && result==5 && target->stateReads==1);
	r.mA=7; AT_PORTABLE_TEST_ASSERT(context,node->Evaluate(result,ctx) && result==10 && target->stateReads==2);
	target->mode=kATDebugDisasmMode_65C816; r.mAH=0x12; r.mXH=0x34; r.mYH=0x56;
	AT_PORTABLE_TEST_ASSERT(context,Value("a",0x1207,ctx) && Value("x",0x3403,ctx) && Value("y",0x5604,ctx));
	target->mode=kATDebugDisasmMode_Z80; target->state={}; target->state.mZ80.mPC=0x3456; target->state.mZ80.mA=0xa7; target->state.mZ80.mSP=0x89ab;
	AT_PORTABLE_TEST_ASSERT(context,Value("pc",0x3456,ctx) && Value("a",0xa7,ctx) && Value("s",0x89ab,ctx));
	for(const char *s:{"x","y","p"}) { auto n=Parse(s); AT_PORTABLE_TEST_ASSERT(context,!n->Evaluate(result,ctx)); }
	return true;
}
bool ATTestAltirraExpressionMemory(ATPortableTestContext& context) {
	auto target=vdmakerefptr(new Target); ATDebugExpEvalContext ctx; ctx.mpTarget=target;
	target->bytes={{0x1000,0x80},{0x1001,0xfe},{0x1002,0xdc},{0x1003,0xba},{kATAddressSpace_RAM+0x1234,0x59}};
	AT_PORTABLE_TEST_ASSERT(context,Value("db $1000",128,ctx) && Value("dsb $1000",-128,ctx));
	AT_PORTABLE_TEST_ASSERT(context,Value("dw $1000",0xfe80,ctx) && Value("dsw $1000",-384,ctx));
	AT_PORTABLE_TEST_ASSERT(context,Value("dsd $1000",sint32(0xbadcfe80),ctx));
	AT_PORTABLE_TEST_ASSERT(context,Value("db r:$1234",0x59,ctx) && !target->normalReads);
	return true;
}
bool ATTestAltirraExpressionMemoryBoundaries(ATPortableTestContext& context) {
	auto target=vdmakerefptr(new Target); ATDebugExpEvalContext ctx; ctx.mpTarget=target;
	target->bytes={{0x7ffffffe,0x12},{0x7fffffff,0x34},{0x80000000,0x56},{0x80000001,0x78},{0x7fffff,0xff},{0,0x80}};
	AT_PORTABLE_TEST_ASSERT(context,Value("dw $7fffffff",0x5634,ctx));
	AT_PORTABLE_TEST_ASSERT(context,Value("dsd $7ffffffe",0x78563412,ctx));
	AT_PORTABLE_TEST_ASSERT(context,Value("dsw -1",-32513,ctx));
	return true;
}
bool ATTestAltirraExpressionReturnAddresses(ATPortableTestContext& context) {
	auto target=vdmakerefptr(new Target); ATDebugExpEvalContext ctx; ctx.mpTarget=target;
	target->state.m6502.mS=0xff; target->bytes={{0x100,0x33},{0x101,0x12}};
	AT_PORTABLE_TEST_ASSERT(context,Value("@ra",0x1234,ctx));
	target->mode=kATDebugDisasmMode_65C816; target->state.m6502.mbEmulationFlag=false; target->state.m6502.mSH=0x20;
	target->bytes[0x2100]=0xff; target->bytes[0x2101]=0xff;
	AT_PORTABLE_TEST_ASSERT(context,Value("@ra",0,ctx));
	target->mode=kATDebugDisasmMode_Z80; target->state={}; target->state.mZ80.mSP=0xffff; target->bytes[0xffff]=0x34; target->bytes[0]=0x12;
	AT_PORTABLE_TEST_ASSERT(context,Value("@ra",0x1234,ctx));
	return true;
}
bool ATTestAltirraExpressionHostVariables(ATPortableTestContext& context) {
	ATDebugExpEvalContext ctx; std::array<sint32,10> temporaries {10,11,12,13,14,15,16,17,18,19}; ctx.mpTemporaries=temporaries.data();
	ctx.mAccessAddress=0xd234; ctx.mAccessValue=0xa6; ctx.mbAccessValid=ctx.mbAccessReadValid=ctx.mbAccessWriteValid=true;
	uint32 clock=0xfffffffe; ctx.mpClockFn=ctx.mpCpuClockFn=ctx.mpXPCFn=ctx.mpTapePosFn=[](void *p) { return *static_cast<uint32 *>(p); };
	ctx.mpClockFnData=ctx.mpCpuClockFnData=ctx.mpXPCFnData=ctx.mpTapePosData=&clock;
	uint32 hardware=0x5a;
	ctx.mpHwWriteRegFn=[](void *p,sint32 addr) { return sint32(*static_cast<uint32 *>(p)^uint32(addr)); }; ctx.mpHwWriteRegFnData=&hardware;
	AT_PORTABLE_TEST_ASSERT(context,Value("@t0+@t9",29,ctx) && Value("@address",0xd234,ctx) && Value("@read",0xd234,ctx) && Value("@write",0xd234,ctx) && Value("@value",0xa6,ctx));
	for(const char *s:{"@clk","@cclk","@xpc","@tapepos"}) AT_PORTABLE_TEST_ASSERT(context,Value(s,-2,ctx));
	AT_PORTABLE_TEST_ASSERT(context,Value("@hwwritereg($ff)",0xa5,ctx));
	hardware=0xffffffff; auto missing=Parse("@hwwritereg($ff)"); sint32 unavailable;
	AT_PORTABLE_TEST_ASSERT(context,!missing->Evaluate(unavailable,ctx));
	return true;
}
bool ATTestAltirraExpressionSymbolsAndSpaces(ATPortableTestContext& context) {
	Symbols symbols;
	for(auto c:{Case{"entry+4",0x2004},{"#a",0x3456},{"module!label",0x4567},{"#@loop",0x6789}}) AT_PORTABLE_TEST_ASSERT(context,Value(c.text,c.expected,{},&symbols));
	for(auto c:{Case{"r:$1234",kATAddressSpace_RAM+0x1234},{"rom:$e000",kATAddressSpace_ROM+0xe000},{"v:$1234",kATAddressSpace_VBXE+0x1234},{"n:$4000",kATAddressSpace_ANTIC+0x4000},{"x:$1234",kATAddressSpace_EXTRAM+0x1234},{"cart:$1234",kATAddressSpace_CART+0x1234},{"t:$1234",sint32(kATAddressSpace_CB+0x1234)}}) {
		auto node=Parse(c.text); sint32 value; AT_PORTABLE_TEST_ASSERT(context,node->IsAddress() && node->Evaluate(value,{}) && value==c.expected);
	}
	return true;
}
bool ATTestAltirraExpressionImmediate(ATPortableTestContext& context) {
	auto target=vdmakerefptr(new Target); ATDebugExpEvalContext ctx; ctx.mpTarget=target; target->state.m6502.mA=7;
	auto n=Parse("@(a+2)+a",nullptr,{false,false},&ctx); target->state.m6502.mA=3; sint32 result;
	AT_PORTABLE_TEST_ASSERT(context,n->Evaluate(result,ctx) && result==12);
	AT_PORTABLE_TEST_ASSERT(context,Reject("@(a)") && Reject("@(1"));
	return true;
}
bool ATTestAltirraExpressionMalformed(ATPortableTestContext& context) {
	for(const char *s:{""," ","1+","(1","1)","$","%","%102","1 2","no_symbol","@unknown","@t10","bogus:1","$100:1","1?2","1:2:3:4","db","@hwwritereg","1==1","1&&1","1||1"}) AT_PORTABLE_TEST_ASSERT(context,Reject(s));
	return true;
}
bool ATTestAltirraExpressionRoundTrip(ATPortableTestContext& context) {
	auto target=vdmakerefptr(new Target); ATDebugExpEvalContext ctx; ctx.mpTarget=target;
	for(const char *s:{"a-(x-y)","(a-x)-y","a/(x/y)","(a/x)/y","a*(x/y)","a%(x%y)","a<(x<y)","a+(x-y)","a ? x : y ? a : x","(a ? x : y) ? x : y","a and (x or y)","(a or x) and y","db (a+x)","r:(a+x)"}) {
		auto original=Parse(s); VDStringA text; original->ToString(text); auto round=Parse(text.c_str());
		for(auto values:{std::array<uint8,3>{2,1,2},{7,5,3},{0,3,7},{3,0,2}}) {
			auto& r=target->state.m6502; r.mA=values[0]; r.mX=values[1]; r.mY=values[2]; sint32 before=0,after=0;
			const bool okBefore=original->Evaluate(before,ctx),okAfter=round->Evaluate(after,ctx);
			if(okBefore!=okAfter || (okBefore && before!=after)) std::fprintf(stderr,"Roundtrip '%s' -> '%s': %d / %d\n",s,text.c_str(),before,after);
			AT_PORTABLE_TEST_ASSERT(context,okBefore==okAfter && (!okBefore || before==after));
		}
	}
	return true;
}
bool ATTestAltirraExpressionClone(ATPortableTestContext& context) {
	auto target=vdmakerefptr(new Target); auto& r=target->state.m6502; r.mA=2; r.mX=3; r.mY=4; r.mPC=0x2000; r.mS=0xfd;
	target->bytes={{2,0x80},{3,0xfe},{4,0xdc},{5,0xba}};
	ATDebugExpEvalContext ctx; ctx.mpTarget=target;
	for(const char *s:{"a+x","a-x","a*x","a/x","a%x","a&x","a|x","a^x","a and x","a or x","a<x","a<=x","a>x","a>=x","a=x","a!=x","-a","!a","db a","dsb a","dw a","dsw a","dsd a","<a",">a","pc","a","x","y","s","p","@read","@write","@address","@value","@hpos","@vpos","@xbankreg","@xbankcpu","@xbankantic","r:a","a ? x : y","@t9","@ra","@frame","@clk","@cclk","@xpc","@tapepos","@hwwritereg(a)"}) {
		auto original=Parse(s); Node clone(original->Clone()); VDStringA a,b; original->ToString(a); clone->ToString(b);
		AT_PORTABLE_TEST_ASSERT(context,a==b && original->mType==clone->mType && original->IsAddress()==clone->IsAddress());
		sint32 before=0x1234,after=0x1234; const bool available=original->Evaluate(before,ctx); original.reset();
		AT_PORTABLE_TEST_ASSERT(context,clone->Evaluate(after,ctx)==available && (!available || before==after));
	}
	return true;
}
bool ATTestAltirraExpressionInversion(ATPortableTestContext& context) {
	auto target=vdmakerefptr(new Target); ATDebugExpEvalContext ctx; ctx.mpTarget=target;
	for(const char *s:{"a ? 2 : 3","a ? x<y : x>y","(a<x) and (y!=0)","(a>=x) or (y=0)","a ? !x : !y","!a ? x : y"}) {
		auto original=Parse(s); Node inverse(ATDebuggerInvertExpression(original->Clone()));
		for(auto values:{std::array<uint8,3>{0,1,2},{1,2,1},{0,0,0},{1,0,0}}) {
			auto& r=target->state.m6502; r.mA=values[0]; r.mX=values[1]; r.mY=values[2]; sint32 a,b;
			const bool okA=original->Evaluate(a,ctx),okB=inverse->Evaluate(b,ctx);
			if(!okA || !okB || b!=!a) std::fprintf(stderr,"Inverse of '%s' with a=%u x=%u y=%u: %d / %d\n",s,values[0],values[1],values[2],a,b);
			AT_PORTABLE_TEST_ASSERT(context,okA && okB && b==!a);
		}
	}
	auto node=Parse("a ? x<y : x>y"); AT_PORTABLE_TEST_ASSERT(context,node->CanOptimizeInvert());
	ATDebugExpNode *replacement=nullptr;
	AT_PORTABLE_TEST_ASSERT(context,node->OptimizeInvert(&replacement) && replacement!=nullptr); Node owned(replacement); node.reset();
	return true;
}
bool ATTestAltirraExpressionExtractConditions(ATPortableTestContext& context) {
	auto node=Parse("a=7 and x=3 and y!=0"); ATDebugExpNode *rawConstant=nullptr,*rawRemainder=nullptr;
	AT_PORTABLE_TEST_ASSERT(context,node->ExtractEqConst(kATDebugExpNodeType_A,&rawConstant,&rawRemainder));
	Node constant(rawConstant),remainder(rawRemainder); node.reset(); sint32 result;
	AT_PORTABLE_TEST_ASSERT(context,constant->Evaluate(result,{}) && result==7 && remainder);
	auto target=vdmakerefptr(new Target); ATDebugExpEvalContext ctx; ctx.mpTarget=target; target->state.m6502.mX=3; target->state.m6502.mY=1;
	AT_PORTABLE_TEST_ASSERT(context,remainder->Evaluate(result,ctx) && result==1);
	for(const char *s:{"a<7 and x=3","7>a and x=3"}) {
		node=Parse(s); ATDebugExpNodeType op=kATDebugExpNodeType_None;
		AT_PORTABLE_TEST_ASSERT(context,node->ExtractRelConst(kATDebugExpNodeType_A,&rawConstant,&rawRemainder,&op) && op==kATDebugExpNodeType_LT);
		constant.reset(rawConstant); remainder.reset(rawRemainder); node.reset();
		AT_PORTABLE_TEST_ASSERT(context,constant->Evaluate(result,{}) && result==7 && remainder->Evaluate(result,ctx) && result==1);
	}
	return true;
}
bool ATTestAltirraExpressionProductionCPU(ATPortableTestContext& context) {
	DebugTargetPortable::Fixture f; f.core->Load(0x2000,{0xa9,0x37,0xa2,0x59,0xa0,0xa6,0x38,0xf8});
	for(unsigned i=0;i<5;++i) AT_PORTABLE_TEST_ASSERT(context,f.core->Step()==2);
	ATDebugExpEvalContext ctx; ctx.mpTarget=f.target.get();
	AT_PORTABLE_TEST_ASSERT(context,Value("a+x+y",0x37+0x59+0xa6,ctx) && Value("pc=$2008",1,ctx));
	f.InstallIO(); AT_PORTABLE_TEST_ASSERT(context,Value("db $d240",0x37,ctx) && Value("db $d240",0x37,ctx) && f.ioReads==0);
	return true;
}
bool ATTestAltirraExpressionProductionMachine(ATPortableTestContext& context) {
	ATSimulatorTest::Machine f; AT_PORTABLE_TEST_ASSERT(context,f.BootReady()); f.sim->Pause();
	ATDebugExpEvalContext ctx; ctx.mpTarget=f.sim->GetDebugTarget(); ctx.mpAntic=&f.sim->GetAntic(); ctx.mpMMU=f.sim->GetMMU();
	AT_PORTABLE_TEST_ASSERT(context,Value("@frame",sint32(f.sim->GetAntic().GetRawFrameCounter()),ctx) && Value("@hpos",f.sim->GetAntic().GetBeamX(),ctx) && Value("@vpos",f.sim->GetAntic().GetBeamY(),ctx));
	AT_PORTABLE_TEST_ASSERT(context,Value("@xbankreg",f.sim->GetMMU()->GetBankRegister(),ctx) && Value("dw $58",f.sim->DebugReadWord(0x58),ctx));
	return true;
}
