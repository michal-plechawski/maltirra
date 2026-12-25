#ifndef f_AT_UIAUDIO_MACOS_H
#define f_AT_UIAUDIO_MACOS_H
#include <vd2/system/refcount.h>
#include <at/atnativeui/uinativewindow.h>
#include <uiaudio.h>
// Main-thread AppKit window or embedded child. Monitor/SID bindings are borrowed;
// detach before destruction. Wire ATAudioMonitor's production publication
// callback to SetAudioMonitor so Shutdown publishes a safe null binding.
// Update captures at machine-frame boundaries. Refresh/paint/resize use cached
// copies only. Closing stops scope requests; reopening preserves preferences.
class ATUIAudioWindowMac : public ATUINativeWindow {
public:
	virtual void SetAudioMonitor(bool secondary, ATAudioMonitor *monitor)=0;
	virtual void SetCyclesPerSecond(double rate)=0;
	virtual void SetAudioStatus(const ATUIAudioStatus *status)=0;
	virtual void SetSlightSID(ATSlightSIDEmulator *sid)=0;
	virtual void SetAudioDisplayEnabled(bool secondary,bool enabled)=0;
	virtual void SetAudioScopeEnabled(bool enabled)=0;
	virtual void AdjustScopeRate(int delta)=0;
	virtual void Update()=0;
	virtual void Refresh()=0;
	virtual ATUIAudioScopeModel& GetScope()=0;
};
vdrefptr<ATUIAudioWindowMac> ATCreateAudioWindowMac();
#endif
