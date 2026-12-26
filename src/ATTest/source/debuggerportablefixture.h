// Test-only hosts around the complete original debugger and a booted real machine.
#ifndef f_ATTEST_DEBUGGERPORTABLEFIXTURE_H
#define f_ATTEST_DEBUGGERPORTABLEFIXTURE_H
#include <debugger.h>
#include <debuggerhost.h>
#include <debuggerexp.h>
#include <consoletext.h>
#include <cpu.h>
#include <simeventmanager.h>
#include <at/atcpu/execstate.h>
#include <at/atdebugger/target.h>
#include <at/atdebugger/symbols.h>
#include <vd2/system/error.h>
#include <functional>
#include <initializer_list>
#include <memory>
#include <string>
#include <vector>
#include "simulatorportablefixture.h"

namespace ATDebuggerTest {
struct Output final : IATUIDebuggerConsoleWindow {
	std::string text;
	std::function<void(const char *)> hook;
	void Write(const char *s) override { text+=s; if(hook) hook(s); }
	void ShowEnd() override {}
};
struct Capture {
	IATUIDebuggerConsoleWindow *previous;
	explicit Capture(Output& output) : previous(ATConsoleSetTextOutput(&output)) {}
	~Capture() { ATConsoleSetTextOutput(previous); }
};
struct Fixture {
	Output output;
	std::unique_ptr<ATSimulatorTest::Machine> machine;
	vdrefptr<IATDebuggerSession> session=ATCreateDebuggerSession();
	bool consoleActive=true,acceptSource=true;
	uint32 opens=0,disassembly=0,sourceOpens=0,sourceLine=~uint32(0),breakPolls=0,cancelAfter=0;
	std::vector<bool> fullscreen;
	ATDebuggerSourceFileInfo source;
	Fixture() {
		Capture capture(output);
		machine=std::make_unique<ATSimulatorTest::Machine>([this]() -> IATDebugger * { return session ? &session->GetDebugger() : nullptr; });
		try {
			session->Attach(Host());
			if(!machine->BootReady()) throw MyError("The debugger test machine did not boot to BASIC.");
			Debugger().SetEnabled(true); Debugger().Stop(); session->Tick(); output.text.clear();
		} catch(...) { session->Detach(); throw; }
	}
	~Fixture() { output.hook={}; if(session) session->Detach(); machine.reset(); }
	IATDebugger& Debugger() { return session->GetDebugger(); }
	ATSimulator& Sim() { return *machine->sim; }
	ATDebuggerHostServices Host() {
		ATDebuggerHostServices host; host.mpSimulator=&Sim(); host.mpConsoleOutput=&output;
		host.mpIsConsoleActive=[this] { return consoleActive; };
		host.mpOpenConsole=[this] { ++opens; consoleActive=true; };
		host.mpSetFullscreen=[this](bool v) { fullscreen.push_back(v); };
		host.mpCheckBreak=[this] { ++breakPolls; return cancelAfter && breakPolls>=cancelAfter; };
		host.mpActivateDisassembly=[this] { ++disassembly; };
		host.mpOpenSource=[this](const ATDebuggerSourceFileInfo& file,uint32 line) { ++sourceOpens; source=file; sourceLine=line; return acceptSource; };
		return host;
	}
	bool Exec(const char *s,bool echo=false) {
		Capture capture(output); output.text.clear();
		try { session->ExecuteCommand(s,echo); } catch(const MyError& e) { output.text+="ERROR: "; output.text+=e.c_str(); return false; }
		return output.text.find("ERROR:")==std::string::npos && output.text.find("Unrecognized command '")==std::string::npos;
	}
	uint8 Read(uint32 address) { return Sim().DebugGlobalReadByte(address); }
	void Write(uint32 address,uint8 value) { Sim().DebugGlobalWriteByte(address,value); }
	void Program(std::initializer_list<uint8> code,uint16 address=0x2000) {
		for(auto byte:code) Write(address++,byte);
		Debugger().SetPC(uint16(address-code.size()));
		ATCPUExecState state {}; Debugger().GetTarget()->GetExecState(state); state.m6502.mP=0x24; Debugger().GetTarget()->SetExecState(state);
	}
	bool UntilStopped(uint32 steps=256) {
		Capture capture(output);
		for(uint32 i=0;i<steps;++i) { if(!Sim().IsRunning()) { if(session) session->Tick(); return true; } Sim().Advance(false); if(session) session->Tick(); }
		return !Sim().IsRunning();
	}
	void Advance(uint32 steps=4) { Capture capture(output); for(uint32 i=0;i<steps && Sim().IsRunning();++i) { Sim().Advance(false); if(session) session->Tick(); } }
	std::vector<uint32> Breakpoints() { vdfastvector<uint32> ids; Debugger().GetBreakpointList(ids,nullptr); return {ids.begin(),ids.end()}; }
};
}
#endif
