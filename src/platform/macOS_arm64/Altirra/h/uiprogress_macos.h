// Native AppKit implementation of the existing core progress-handler contract.
#ifndef f_AT_UIPROGRESS_MACOS_H
#define f_AT_UIPROGRESS_MACOS_H
#include <at/atcore/progress.h>
#include <vd2/system/vdtypes.h>
#include <memory>

class ATMacProgressHandler : public IATProgressHandler {
public:
	virtual ~ATMacProgressHandler()=default;
	// Close/reset synchronous UI at the end of its owning application operation.
	virtual void Reset()=0;
};

// Create/destroy on the main thread. Off-main RunTask returns false for core fallback.
// Null uses the current ATNativeUI progress parent when a session begins.
std::unique_ptr<ATMacProgressHandler> ATCreateMacProgressHandler(VDGUIHandle parent=nullptr);
#endif
