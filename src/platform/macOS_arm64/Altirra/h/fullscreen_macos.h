#ifndef f_AT_FULLSCREEN_MACOS_H
#define f_AT_FULLSCREEN_MACOS_H

#include <vd2/system/function.h>
#include <vd2/system/refcount.h>
#include <at/atnativeui/uinativewindow.h>

class ATMacFullscreenController : public IVDRefCount {
public:
	virtual bool Attach(VDGUIHandle window,const vdfunction<void()>& stateChanged)=0;
	virtual void Detach()=0;
	virtual void SetRequested(bool enabled)=0;
	virtual bool GetRequested() const=0;
	virtual bool IsActualFullscreen() const=0;
	virtual bool IsTransitioning() const=0;
	virtual void Update()=0;
};

vdrefptr<ATMacFullscreenController> ATCreateMacFullscreenController();

#endif
