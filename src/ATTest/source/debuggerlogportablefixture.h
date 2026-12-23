#ifndef f_ATTEST_DEBUGGERLOGPORTABLEFIXTURE_H
#define f_ATTEST_DEBUGGERLOGPORTABLEFIXTURE_H
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <debuggerlog.h>
#include <consoletext.h>
namespace DebuggerLogPortable {
inline ATLogChannel& Channel() { static ATLogChannel channel(false,false,"LOG","Portable debugger logger"); return channel; }
struct Fixture final : IATUIDebuggerConsoleWindow {
	Fixture() : previous(ATConsoleSetTextOutput(this)),oldFlags(Channel().GetTagFlags()),oldEnabled(Channel().IsEnabled()) {
		Channel().SetEnabled(true); Channel().SetTagFlags(0);
		data.mFrame=12; data.mVPos=34; data.mHPos=56; data.mRawTick=0x89ABCDEF;
		data.mbCassetteLoaded=true; data.mCassettePosition=62.125f; data.mSimulatedSeconds=123.25;
		Start();
	}
	~Fixture() { ATShutdownDebuggerLogging(); ATConsoleSetTextOutput(previous); Channel().SetTagFlags(oldFlags); Channel().SetEnabled(oldEnabled); }
	void Start() {
		ATInitDebuggerLogging([this](const char *s) { secondary.emplace_back(s); if(secondaryHook) secondaryHook(s); },
			[this](uint32 flags,ATDebuggerLogContext& out) { requested.push_back(flags); out=data; return available; });
	}
	void Write(const char *s) override { console.emplace_back(s); if(consoleHook) consoleHook(s); }
	void ShowEnd() override { ++shows; }
	IATUIDebuggerConsoleWindow *previous;
	uint32 oldFlags; bool oldEnabled;
	ATDebuggerLogContext data {};
	uint32 available=15,shows=0;
	std::vector<std::string> console,secondary;
	std::vector<uint32> requested;
	std::function<void(const char *)> consoleHook,secondaryHook;
};
}
#endif
