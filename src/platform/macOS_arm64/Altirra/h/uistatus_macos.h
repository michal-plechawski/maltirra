#ifndef f_AT_UISTATUS_MACOS_H
#define f_AT_UISTATUS_MACOS_H
#include <vd2/system/refcount.h>
#include <at/atnativeui/uinativewindow.h>
#include <uistatus.h>

// Native device-status window/child view. The complete emulator renderer also
// needs the separate video, audio-monitor and input/presentation components.
class ATUIStatusWindowMac : public ATUINativeWindow {
public:
	virtual ATUIStatusModel& GetStatus() = 0;
	virtual void Update() = 0;
	virtual void Refresh() = 0;
};
vdrefptr<ATUIStatusWindowMac> ATCreateStatusWindowMac(vdfunction<uint32()> clock={});
#endif
