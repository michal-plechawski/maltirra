// Native AppKit frontend for the complete shared debugger engine.
#ifndef f_AT_DEBUGGER_MACOS_H
#define f_AT_DEBUGGER_MACOS_H
#include <debuggerhost.h>
#include <vd2/system/vdtypes.h>

struct ATMacDebuggerHostServices {
	// Synchronous dispatch under the application's machine-operation guard.
	// The application keeps the simulator alive until the action returns.
	vdfunction<void(const vdfunction<void()>&)> mpRunMachineAction;
	vdfunction<void(bool)> mpSetFullscreen;
	bool mbAllowFilePanels=true;
};
class ATMacDebugger : public IVDRefCount {
public:
	virtual void Attach(ATSimulator& simulator,const ATMacDebuggerHostServices& host)=0;
	virtual void Detach()=0;
	virtual IATDebugger& GetDebugger()=0;
	virtual vdrefptr<IATDebuggerSession> GetSession() const=0;
	virtual void Break()=0;
	virtual void Execute(const char *command)=0;
	virtual void Tick()=0;
	virtual void Show()=0;
	virtual void Hide()=0;
	virtual bool IsVisible() const=0;
	// Borrowed NSWindow; null until first shown, invalid after Detach.
	virtual VDGUIHandle GetWindowHandle() const=0;
};
vdrefptr<ATMacDebugger> ATCreateMacDebugger();
#endif
