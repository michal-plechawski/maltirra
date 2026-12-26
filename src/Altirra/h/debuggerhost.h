// Host binding and ownership for the complete original debugger engine.
#ifndef f_AT_DEBUGGERHOST_H
#define f_AT_DEBUGGERHOST_H
#include <vd2/system/function.h>
#include <vd2/system/refcount.h>
#include <vd2/system/vdtypes.h>
class ATSimulator;
class IATDebugger;
class IATDebuggerSymbolLookup;
class IATUIDebuggerConsoleWindow;
struct ATDebuggerSourceFileInfo;
struct ATDebuggerHostServices {
	// The machine/captures outlive attachment and any active call. Sessions run
	// on their machine's thread; callbacks may nest a different session.
	// Detach during ExecuteCommand/Tick is applied when that call returns.
	// OpenSource receives the original resolved file information and a zero-based line.
	ATSimulator *mpSimulator=nullptr;
	// Optional session output, borrowed for the attachment lifetime. The legacy
	// singleton leaves this null to use the existing native console.
	IATUIDebuggerConsoleWindow *mpConsoleOutput=nullptr;
	vdfunction<bool()> mpIsConsoleActive;
	vdfunction<void()> mpOpenConsole;
	vdfunction<void(bool)> mpSetFullscreen;
	vdfunction<bool()> mpCheckBreak;
	vdfunction<void()> mpActivateDisassembly;
	vdfunction<bool(const ATDebuggerSourceFileInfo&,uint32)> mpOpenSource;
};
class IATDebuggerSession : public IVDRefCount {
public:
	virtual void Attach(const ATDebuggerHostServices& host)=0;
	virtual void Detach()=0;
	virtual bool IsAttached() const=0;
	// Borrowed interfaces retain the complete original API and command registry.
	// Hold a session reference across direct calls; do not detach from their
	// synchronous callbacks. ExecuteCommand/Tick provide the deferred guard.
	virtual IATDebugger& GetDebugger()=0;
	virtual IATDebuggerSymbolLookup& GetSymbolLookup()=0;
	virtual void ExecuteCommand(const char *text,bool echo=true)=0;
	virtual bool Tick()=0;
};
vdrefptr<IATDebuggerSession> ATCreateDebuggerSession();
// Binding used by the existing Windows singleton entry point.
void ATInitDebugger(const ATDebuggerHostServices& host);
void ATShutdownDebugger();
#endif
