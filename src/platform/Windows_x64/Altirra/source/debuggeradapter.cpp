// Existing Windows application services for the shared full debugger engine.
#include <debuggerhost.h>
#include <simulator.h>
#include <at/atnativeui/uiframe.h>
#include "console.h"
extern ATSimulator g_sim;
void ATSetFullscreen(bool enabled);
bool ATConsoleCheckBreak();

void ATInitDebugger() {
	ATDebuggerHostServices host;
	host.mpSimulator=&g_sim;
	host.mpIsConsoleActive=[] { return ATIsDebugConsoleActive(); };
	host.mpOpenConsole=[] { ATOpenConsole(); };
	host.mpSetFullscreen=[](bool value) { ATSetFullscreen(value); };
	host.mpCheckBreak=[] { return ATConsoleCheckBreak(); };
	host.mpActivateDisassembly=[] { if(ATGetUIPane(kATUIPaneId_Disassembly)) ATActivateUIPane(kATUIPaneId_Disassembly,true); };
	host.mpOpenSource=[](const ATDebuggerSourceFileInfo& file,uint32 line) { auto *window=ATOpenSourceWindow(file); if(!window) return false; window->ActivateLine(line); return true; };
	ATInitDebugger(host);
}
