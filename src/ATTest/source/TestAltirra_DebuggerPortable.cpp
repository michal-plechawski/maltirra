// Complete debugger command effects, real execution, and independent machine bindings.
#include <at/attest/portabletest.h>
#include "debuggerportablefixture.h"
#include "dragoncartportablefixture.h"
#include <at/atcore/ksyms.h>
#include <vd2/system/strutil.h>
#include <thread>
#include <devicemanager.h>
#include <at/atcore/propertyset.h>
extern const ATDeviceDefinition g_ATDeviceDefDiskDriveIndusGT;
using namespace ATDebuggerTest;

bool ATTestAltirraDebuggerHostValidation(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>();
	for(unsigned missing=0;missing<7;++missing) {
		auto session=ATCreateDebuggerSession(); auto host=f->Host();
		switch(missing) { case 0: host.mpSimulator=nullptr; break; case 1: host.mpIsConsoleActive={}; break; case 2: host.mpOpenConsole={}; break; case 3: host.mpSetFullscreen={}; break; case 4: host.mpCheckBreak={}; break; case 5: host.mpActivateDisassembly={}; break; case 6: host.mpOpenSource={}; break; }
		bool threw=false; try { session->Attach(host); } catch(const MyError&) { threw=true; }
		AT_PORTABLE_TEST_ASSERT(context,threw && !session->IsAttached() && !session->GetDebugger().IsRunning());
	}
	return true;
}
bool ATTestAltirraDebuggerBinding(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); AT_PORTABLE_TEST_ASSERT(context,f->session->IsAttached() && f->Debugger().GetTarget()==f->Sim().GetDebugTarget() && f->Sim().GetDebugger()==&f->Debugger());
	Capture capture(f->output); f->Debugger().ShowBannerOnce(); const auto text=f->output.text; f->Debugger().ShowBannerOnce(); AT_PORTABLE_TEST_ASSERT(context,text.find("Altirra Debugger")!=std::string::npos && text==f->output.text);
	return true;
}
bool ATTestAltirraDebuggerMemoryCommands(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); AT_PORTABLE_TEST_ASSERT(context,f->Exec("e $7000 $11 $22 $33") && f->Read(0x7000)==0x11 && f->Read(0x7002)==0x33);
	AT_PORTABLE_TEST_ASSERT(context,f->Exec("ew $7004 $1234 $ABCD") && f->Read(0x7004)==0x34 && f->Read(0x7005)==0x12 && f->Read(0x7006)==0xcd && f->Read(0x7007)==0xab);
	AT_PORTABLE_TEST_ASSERT(context,f->Exec("db $7000 L8") && f->output.text.find("11 22 33")!=std::string::npos);
	return true;
}
bool ATTestAltirraDebuggerFill(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); AT_PORTABLE_TEST_ASSERT(context,f->Exec("f $7000 L8 $11 $22"));
	for(unsigned i=0;i<8;++i) AT_PORTABLE_TEST_ASSERT(context,f->Read(0x7000+i)==(i&1 ? 0x22 : 0x11));
	return true;
}
bool ATTestAltirraDebuggerRegisters(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); AT_PORTABLE_TEST_ASSERT(context,f->Exec("r a $42") && f->Exec("r x $17") && f->Exec("r pc $2000"));
	ATCPUExecState state {}; f->Debugger().GetTarget()->GetExecState(state); AT_PORTABLE_TEST_ASSERT(context,state.m6502.mA==0x42 && state.m6502.mX==0x17 && f->Debugger().GetPC()==0x2000);
	return true;
}
bool ATTestAltirraDebuggerSymbols(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); AT_PORTABLE_TEST_ASSERT(context,f->Exec("ya TEST $7000") && f->Exec("e TEST $A5") && f->Read(0x7000)==0xa5);
	AT_PORTABLE_TEST_ASSERT(context,f->Debugger().ResolveSymbol("TEST",false,false,false)==0x7000 && f->Exec("yc") && f->Debugger().ResolveSymbol("TEST",false,false,false)<0);
	return true;
}
bool ATTestAltirraDebuggerAliases(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); AT_PORTABLE_TEST_ASSERT(context,f->Exec("as put e") && f->Exec("put $7000 $A5") && f->Read(0x7000)==0xa5);
	AT_PORTABLE_TEST_ASSERT(context,f->Exec("al") && f->output.text.find("put")!=std::string::npos && f->Exec("ac") && !f->Debugger().IsCommandAliasPresent("put"));
	return true;
}
bool ATTestAltirraDebuggerQueue(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Write(0x7000,0); f->Write(0x7001,0); f->Debugger().QueueCommand("e $7000 $A5",false); f->Debugger().QueueCommand("e $7001 $5A",false);
	f->Debugger().Run(kATDebugSrcMode_Disasm); AT_PORTABLE_TEST_ASSERT(context,!f->session->Tick() && f->Read(0x7000)==0 && f->Read(0x7001)==0);
	f->Debugger().Stop(); for(unsigned i=0;i<32 && f->Debugger().AreCommandsQueued();++i) f->session->Tick();
	AT_PORTABLE_TEST_ASSERT(context,!f->Debugger().AreCommandsQueued() && f->Read(0x7000)==0xa5 && f->Read(0x7001)==0x5a);
	return true;
}
bool ATTestAltirraDebuggerAssembler(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); AT_PORTABLE_TEST_ASSERT(context,f->Exec("a $2000") && f->Exec("LDA #$17") && f->Exec("STA $7000") && f->Exec(""));
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0x2000)==0xa9 && f->Read(0x2001)==0x17 && f->Read(0x2002)==0x8d && f->Read(0x2004)==0x70);
	return true;
}
bool ATTestAltirraDebuggerPCBreakpoint(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Program({0xa9,0x5a,0x8d,0x00,0x70,0x4c,0x00,0x20}); f->Write(0x7000,0);
	AT_PORTABLE_TEST_ASSERT(context,f->Exec("bp $2002") && f->Exec("g") && f->UntilStopped() && f->Debugger().GetPC()==0x2002 && f->Read(0x7000)==0 && f->Sim().GetCPU().GetA()==0x5a);
	return true;
}
bool ATTestAltirraDebuggerCurrentPCSkip(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Program({0xa9,0x5a,0x8d,0x00,0x70,0x4c,0x00,0x20}); f->Write(0x7000,0);
	// SetPC prepares ReadOpcodeNoBreak so continuing can leave a current breakpoint.
	AT_PORTABLE_TEST_ASSERT(context,f->Exec("bp $2000") && f->Exec("g") && f->UntilStopped() && f->Debugger().GetPC()==0x2000 && f->Read(0x7000)==0x5a);
	return true;
}
bool ATTestAltirraDebuggerAccessBreakpoint(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Program({0xa9,0x5a,0x8d,0x00,0x70,0x4c,0x00,0x20}); f->Write(0x7000,0);
	AT_PORTABLE_TEST_ASSERT(context,f->Exec("ba w $7000") && f->Exec("g") && f->UntilStopped() && f->Read(0x7000)==0x5a);
	return true;
}
bool ATTestAltirraDebuggerConditionalBreakpoint(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Program({0xa9,0x41,0xa9,0x42,0xea,0x4c,0x04,0x20});
	AT_PORTABLE_TEST_ASSERT(context,f->Exec("bx \"a = $42\"") && f->Exec("g") && f->UntilStopped() && f->Sim().GetCPU().GetA()==0x42 && f->Debugger().GetPC()==0x2004);
	return true;
}
bool ATTestAltirraDebuggerOneShot(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Program({0xa9,0x5a,0x8d,0x00,0x70,0x4c,0x00,0x20}); f->Write(0x7000,0);
	AT_PORTABLE_TEST_ASSERT(context,f->Exec("bp -o $2000") && f->Exec("g") && f->UntilStopped() && f->Breakpoints().empty());
	AT_PORTABLE_TEST_ASSERT(context,f->Exec("g")); f->Advance(); AT_PORTABLE_TEST_ASSERT(context,f->Sim().IsRunning() && f->Read(0x7000)==0x5a); f->Debugger().Stop();
	return true;
}
bool ATTestAltirraDebuggerStepInto(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Program({0xa9,0x17,0x8d,0x00,0x70,0x4c,0x05,0x20});
	AT_PORTABLE_TEST_ASSERT(context,f->Exec("t") && f->UntilStopped() && f->Sim().GetCPU().GetA()==0x17 && f->Debugger().GetPC()==0x2002);
	AT_PORTABLE_TEST_ASSERT(context,f->Exec("t") && f->UntilStopped() && f->Read(0x7000)==0x17 && f->Debugger().GetPC()==0x2005);
	return true;
}
bool ATTestAltirraDebuggerStepOver(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Program({0x20,0x00,0x21,0xea,0x4c,0x03,0x20}); f->Write(0x2100,0xa9); f->Write(0x2101,3); f->Write(0x2102,0x60);
	AT_PORTABLE_TEST_ASSERT(context,f->Exec("o") && f->UntilStopped() && f->Debugger().GetPC()==0x2003 && f->Sim().GetCPU().GetA()==3);
	return true;
}
bool ATTestAltirraDebuggerStepOut(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Program({0x20,0x00,0x21,0xea,0x4c,0x03,0x20}); f->Write(0x2100,0xa9); f->Write(0x2101,3); f->Write(0x2102,0x60);
	AT_PORTABLE_TEST_ASSERT(context,f->Exec("bp $2100") && f->Exec("g") && f->UntilStopped()); f->Debugger().ClearAllBreakpoints(); f->Debugger().StepOut(kATDebugSrcMode_Disasm);
	AT_PORTABLE_TEST_ASSERT(context,f->UntilStopped() && f->Debugger().GetPC()==0x2003 && f->Sim().GetCPU().GetA()==3);
	return true;
}
bool ATTestAltirraDebuggerRunCycles(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Program({0xea,0x4c,0x00,0x20}); const uint32 start=f->Sim().GetScheduler()->GetTick();
	AT_PORTABLE_TEST_ASSERT(context,f->Exec("gcr $14") && f->UntilStopped()); const uint32 delta=f->Sim().GetScheduler()->GetTick()-start;
	AT_PORTABLE_TEST_ASSERT(context,delta>=20 && delta<100);
	return true;
}
bool ATTestAltirraDebuggerInvalidInput(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Write(0x7000,0); AT_PORTABLE_TEST_ASSERT(context,!f->Exec("e $7000 $11 $100") && f->Read(0x7000)==0);
	const auto pc=f->Debugger().GetPC(); AT_PORTABLE_TEST_ASSERT(context,f->Exec("r nonexistent $12") && f->output.text.find("Unknown register 'nonexistent'")!=std::string::npos && f->Debugger().GetPC()==pc && !f->Exec(".command_that_does_not_exist"));
	return true;
}
bool ATTestAltirraDebuggerCancellation(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->cancelAfter=1; AT_PORTABLE_TEST_ASSERT(context,f->Exec("db $0000 L$1000") && f->breakPolls==1 && f->output.text.size()<4096);
	return true;
}
bool ATTestAltirraDebuggerTwoMachines(ATPortableTestContext& context) {
	auto a=std::make_unique<Fixture>(),b=std::make_unique<Fixture>(); AT_PORTABLE_TEST_ASSERT(context,a->Exec("e $7000 $11") && b->Exec("e $7000 $22") && a->Read(0x7000)==0x11 && b->Read(0x7000)==0x22);
	AT_PORTABLE_TEST_ASSERT(context,a->Exec("r a $31") && b->Exec("r a $42") && a->Sim().GetCPU().GetA()==0x31 && b->Sim().GetCPU().GetA()==0x42);
	a->Program({0xa9,0x11}); b->Program({0xa2,0x22});
	AT_PORTABLE_TEST_ASSERT(context,a->Exec("r") && b->Exec("r") && a->output.text.find("LDA #$11")!=std::string::npos && b->output.text.find("LDX #$22")!=std::string::npos && a->output.text.find("LDX #$22")==std::string::npos);
	AT_PORTABLE_TEST_ASSERT(context,a->Exec("ya PRIVATE $7001") && a->Debugger().ResolveSymbol("PRIVATE",false,false,false)==0x7001 && b->Debugger().ResolveSymbol("PRIVATE",false,false,false)<0);
	return true;
}
bool ATTestAltirraDebuggerReturnedContext(ATPortableTestContext& context) {
	auto a=std::make_unique<Fixture>(),b=std::make_unique<Fixture>(); AT_PORTABLE_TEST_ASSERT(context,a->Exec("r a $31") && b->Exec("r a $42"));
	const auto first=a->Debugger().GetEvalContext(); const auto second=b->Debugger().GetEvalContext();
	AT_PORTABLE_TEST_ASSERT(context,first.mpTarget==a->Sim().GetDebugTarget() && second.mpTarget==b->Sim().GetDebugTarget() && first.mpTarget!=second.mpTarget);
	AT_PORTABLE_TEST_ASSERT(context,first.mpClockFn(first.mpClockFnData)==a->Sim().GetScheduler()->GetTick() && second.mpClockFn(second.mpClockFnData)==b->Sim().GetScheduler()->GetTick());
	sint32 value=0; auto options=a->Debugger().GetExprOpts(); vdautoptr<ATDebugExpNode> literal(ATDebuggerParseExpression("a",&a->session->GetSymbolLookup(),options));
	AT_PORTABLE_TEST_ASSERT(context,literal->Evaluate(value,first) && value==10); options.mbAllowUntaggedHex=false;
	vdautoptr<ATDebugExpNode> expr(ATDebuggerParseExpression("a",&a->session->GetSymbolLookup(),options));
	AT_PORTABLE_TEST_ASSERT(context,expr->Evaluate(value,first) && value==0x31 && expr->Evaluate(value,second) && value==0x42);
	return true;
}
bool ATTestAltirraDebuggerNestedSessions(ATPortableTestContext& context) {
	auto a=std::make_unique<Fixture>(),b=std::make_unique<Fixture>(); bool nested=false,ok=false;
	a->output.hook=[&](const char *) { if(!nested) { nested=true; ok=b->Exec("e $7000 $22"); } };
	AT_PORTABLE_TEST_ASSERT(context,a->Exec("f $7000 L4 $11") && nested && ok && a->Read(0x7000)==0x11 && b->Read(0x7000)==0x22);
	return true;
}
bool ATTestAltirraDebuggerReleaseDuringOutput(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); auto *session=f->session.get(); Capture capture(f->output);
	f->output.hook=[&](const char *) { f->session=nullptr; }; session->ExecuteCommand("e $7000 $A5",true);
	AT_PORTABLE_TEST_ASSERT(context,!f->session && f->Read(0x7000)==0xa5); f->output.hook={}; f->Sim().GetEventManager()->NotifyEvent(kATSimEvent_ColdReset);
	return true;
}
bool ATTestAltirraDebuggerDeferredDetach(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->output.hook=[&](const char *) { f->session->Detach(); };
	AT_PORTABLE_TEST_ASSERT(context,f->Exec("f $7000 L4 $77") && !f->session->IsAttached() && f->Read(0x7000)==0x77);
	f->output.hook={}; f->Sim().GetEventManager()->NotifyEvent(kATSimEvent_ColdReset); AT_PORTABLE_TEST_ASSERT(context,!f->session->Tick());
	return true;
}
bool ATTestAltirraDebuggerDestructorUnregister(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->session=nullptr; f->Sim().GetEventManager()->NotifyEvent(kATSimEvent_ColdReset); f->Sim().NotifyEvent(kATSimEvent_StateLoaded);
	AT_PORTABLE_TEST_ASSERT(context,f->Sim().GetDebugger()==nullptr);
	return true;
}
bool ATTestAltirraDebuggerClients(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); struct Client final : IATDebuggerClient { IATDebugger *debugger; unsigned updates=0,events=0; uint16 pc=0; void OnDebuggerSystemStateUpdate(const ATDebuggerSystemState&) override { ++updates; pc=debugger->GetPC(); } void OnDebuggerEvent(ATDebugEvent) override { ++events; } } client;
	client.debugger=&f->Debugger(); struct Registration { IATDebugger& debugger; IATDebuggerClient& client; ~Registration() { debugger.RemoveClient(&client); } } registration {f->Debugger(),client};
	f->Debugger().AddClient(&client,true); f->Debugger().SetPC(0x2000); f->Debugger().RequestClientUpdate(&client);
	AT_PORTABLE_TEST_ASSERT(context,client.updates>0 && client.pc==0x2000); return true;
}
bool ATTestAltirraDebuggerConsoleHost(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Program({0xa9,0x5a,0x8d,0x00,0x70,0x4c,0x00,0x20}); f->consoleActive=false;
	AT_PORTABLE_TEST_ASSERT(context,f->Exec("bp $2002") && f->Exec("g") && f->UntilStopped() && f->opens==1 && f->fullscreen.size()==1 && !f->fullscreen[0]);
	return true;
}
namespace {
	void WriteText(const VDStringW& path,const std::string& text) { VDFile file(path.c_str(),nsVDFile::kWrite|nsVDFile::kCreateAlways); file.write(text.data(),uint32(text.size())); }
	VDStringW SymbolSourcePath(VDStringW path) { for(auto& c:path) if(c==L'/') c=L'\\'; return path; }
	uint32 LoadSource(Fixture& f,const VDStringW& listing,const VDStringW& source) {
		WriteText(source,"STA $7000\n"); const VDStringA encoded=VDTextWToA(source);
		WriteText(listing,std::string("mads 2.0\nSource: ")+encoded.c_str()+"\n    1 2002 8D 00 70  STA $7000\n");
		return f.Debugger().LoadSymbols(listing.c_str(),true,nullptr,true);
	}
}
bool ATTestAltirraDebuggerSourceNavigation(ATPortableTestContext& context) {
	ATDragonCartTest::Sandbox files; const auto listing=files.File(L"navigation.lst"),source=files.File(L"navigation.asm"); auto f=std::make_unique<Fixture>();
	const auto module=LoadSource(*f,listing,source); uint32 actual=0; ATSourceLineInfo line {}; ATDebuggerSourceFileInfo info;
	AT_PORTABLE_TEST_ASSERT(context,f->session->GetSymbolLookup().LookupLine(0x2002,false,actual,line) && actual==module && line.mLine==1 && f->session->GetSymbolLookup().GetSourceFilePath(module,line.mFileId,info) && info.mSourcePath==SymbolSourcePath(source));
	f->Program({0xa9,0x5a,0x8d,0x00,0x70,0x4c,0x00,0x20}); AT_PORTABLE_TEST_ASSERT(context,f->Exec("bp $2002")); f->Debugger().Run(kATDebugSrcMode_Source);
	AT_PORTABLE_TEST_ASSERT(context,f->UntilStopped() && f->sourceOpens==1 && f->sourceLine==0 && f->source.mSourcePath==SymbolSourcePath(source) && f->source.mModulePath==listing);
	return true;
}
bool ATTestAltirraDebuggerSourceRejected(ATPortableTestContext& context) {
	ATDragonCartTest::Sandbox files; const auto listing=files.File(L"ignored.lst"),source=files.File(L"ignored.asm"); auto f=std::make_unique<Fixture>(); LoadSource(*f,listing,source); f->acceptSource=false;
	f->Program({0xa9,0x5a,0x8d,0x00,0x70,0x4c,0x00,0x20}); AT_PORTABLE_TEST_ASSERT(context,f->Exec("bp $2002")); f->Debugger().Run(kATDebugSrcMode_Source);
	AT_PORTABLE_TEST_ASSERT(context,f->UntilStopped() && f->sourceOpens==1); f->Debugger().Run(kATDebugSrcMode_Source);
	AT_PORTABLE_TEST_ASSERT(context,f->UntilStopped() && f->sourceOpens==1);
	return true;
}
bool ATTestAltirraDebuggerOutputRouting(ATPortableTestContext& context) {
	auto a=std::make_unique<Fixture>(),b=std::make_unique<Fixture>(); Output outer; Capture capture(outer);
	a->session->ExecuteCommand("e $7000 $A5",true); b->session->ExecuteCommand("e $7000 $5A",true); ATConsoleWrite("outer");
	AT_PORTABLE_TEST_ASSERT(context,a->output.text.find("$A5")!=std::string::npos && a->output.text.find("$5A")==std::string::npos && b->output.text.find("$5A")!=std::string::npos && outer.text=="outer");
	return true;
}
bool ATTestAltirraDebuggerNestedOutputRouting(ATPortableTestContext& context) {
	auto a=std::make_unique<Fixture>(),b=std::make_unique<Fixture>(); bool nested=false;
	a->output.hook=[&](const char *) { if(!nested) { nested=true; b->session->ExecuteCommand("e $7000 $5A",true); } };
	a->session->ExecuteCommand("e $7000 $A5",true); a->output.hook={};
	AT_PORTABLE_TEST_ASSERT(context,nested && a->Read(0x7000)==0xa5 && b->Read(0x7000)==0x5a && a->output.text.find("$5A")==std::string::npos && b->output.text.find("$A5")==std::string::npos);
	return true;
}
bool ATTestAltirraDebuggerBreakpointOutputRouting(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Program({0xa9,0x5a,0x8d,0x00,0x70,0x4c,0x00,0x20}); AT_PORTABLE_TEST_ASSERT(context,f->Exec("bp $2002") && f->Exec("g"));
	f->output.text.clear(); Output outer; Capture capture(outer);
	for(unsigned i=0;i<256 && f->Sim().IsRunning();++i) { f->Sim().Advance(false); f->session->Tick(); }
	AT_PORTABLE_TEST_ASSERT(context,!f->Sim().IsRunning() && f->output.text.find("Breakpoint")!=std::string::npos && outer.text.empty());
	return true;
}
bool ATTestAltirraDebuggerThreadOutput(ATPortableTestContext& context) {
	Output main,worker; Capture capture(main);
	std::thread thread([&] { Capture nested(worker); ATConsoleWrite("worker"); }); ATConsoleWrite("main"); thread.join();
	AT_PORTABLE_TEST_ASSERT(context,main.text=="main" && worker.text=="worker"); return true;
}
bool ATTestAltirraDebuggerTargetRemoval(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Program({0xa9,0x55,0x4c,0x00,0x20}); auto& manager=*f->Sim().GetDeviceManager(); ATPropertySet settings;
	auto *first=manager.AddDevice(&g_ATDeviceDefDiskDriveIndusGT,settings); settings.SetUint32("id",1); auto *second=manager.AddDevice(&g_ATDeviceDefDiskDriveIndusGT,settings);
	vdfastvector<IATDebugTarget *> targets; f->Debugger().GetTargetList(targets); AT_PORTABLE_TEST_ASSERT(context,targets.size()==3 && targets[1] && targets[2] && targets[1]!=targets[2] && f->Debugger().SetTarget(2));
	AT_PORTABLE_TEST_ASSERT(context,f->Debugger().AddWatch(0,1)==0); auto *remaining=targets[2]; manager.RemoveDevice(first);
	targets.clear(); f->Debugger().GetTargetList(targets); ATDebuggerWatchInfo watch {};
	AT_PORTABLE_TEST_ASSERT(context,targets.size()==3 && !targets[1] && targets[2]==remaining && f->Debugger().GetTargetIndex()==2 && f->Debugger().GetWatchInfo(0,watch) && watch.mTargetIndex==2);
	manager.RemoveDevice(second); targets.clear(); f->Debugger().GetTargetList(targets);
	AT_PORTABLE_TEST_ASSERT(context,targets.size()==1 && targets[0]==f->Sim().GetDebugTarget() && f->Debugger().GetTargetIndex()==0 && f->Debugger().GetFrameExtPC()==0x2000 && f->Debugger().GetExtPC()==0x2000 && !f->Debugger().GetWatchInfo(0,watch));
	return true;
}
