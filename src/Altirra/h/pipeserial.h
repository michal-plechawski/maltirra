// Host transport for the local byte-stream serial device.
#ifndef f_AT_PIPESERIAL_H
#define f_AT_PIPESERIAL_H

#include <vd2/system/function.h>
#include <vd2/system/refcount.h>
#include <vd2/system/unknown.h>
#include <vd2/system/VDString.h>

class IATAsyncDispatcher;

struct ATPipeSerialEngineState {
	bool mbConnected = false;
	bool mbReadable = false;
	VDStringW mError;
};

class IATPipeSerialControl : public IVDUnknown {
public:
	static constexpr uint32 kTypeID = "ATPipeSerialControl"_vdtypeid;
	// An idle listener has no startup error even before a client connects.
	virtual bool GetStartupError(VDStringW& error) = 0;
};

class IATPipeSerialEngine : public IVDRefCount {
public:
	// Each engine listens once. Notifications are queued on the emulation
	// dispatcher. Shutdown stops the worker and cancels all notifications.
	virtual bool Init(const wchar_t *path, IATAsyncDispatcher& dispatcher, vdfunction<void()> changed) = 0;
	virtual void Shutdown() = 0;
	virtual ATPipeSerialEngineState GetState() = 0;
	virtual bool Read(uint8& byte) = 0;
	virtual void Write(uint8 byte) = 0;
};

// Name validation and serial timing belong to the shared device; the host
// chooses the endpoint path and implements one connected byte-stream client.
VDStringW ATGetPipeSerialPath(const wchar_t *name);
vdrefptr<IATPipeSerialEngine> ATCreatePipeSerialEngine();

#endif
