#ifndef f_AT_UIRENDER_MACOS_H
#define f_AT_UIRENDER_MACOS_H
#include <uirender.h>
#include <uiaudio_macos.h>
#include <uistatus_macos.h>

// AppKit implementation of the complete machine presentation interface. Call
// Attach with the native main view; the renderer keeps cached state before UI
// attachment. All methods run on the machine/UI thread.
class ATUIRendererMac : public IATUIRenderer {
public:
	virtual void Attach(VDGUIHandle parent,bool persistLayout=true)=0;
	virtual void Destroy()=0;
	virtual void Refresh()=0;
	virtual VDGUIHandle GetView() const=0;
	virtual ATUIStatusWindowMac& GetStatusWindow()=0;
	virtual ATUIAudioWindowMac& GetAudioWindow()=0;
	virtual void ShowAudioWindow(bool visible)=0;
};
vdrefptr<ATUIRendererMac> ATCreateUIRendererMac();
#endif
