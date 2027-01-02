#ifndef f_AT_KEYBOARDINPUT_MACOS_H
#define f_AT_KEYBOARDINPUT_MACOS_H

#include <keyboardoptions.h>
#include <vd2/system/function.h>
#include <vd2/system/refcount.h>
#include <vd2/system/vdtypes.h>
#include <vd2/system/vdstl.h>
#include <cstddef>

class ATSimulator;
struct ATNativeInputEvent;

struct ATMacKeyboardHostServices {
	vdfunction<void(uint8)> mpSetConsoleButtons;
	vdfunction<void(const wchar_t *)> mpStatusMessage;
	vdfunction<bool(const ATNativeInputEvent&)> mpHandleShortcut;
};

struct ATMacKeyboardKey {
	uint32 mInputCode=0;
	uint32 mVirtualKey=0;
	bool mbExtended=false;
};

ATMacKeyboardKey ATTranslateMacKeyboardKey(uint32 nativeCode);

class ATMacKeyboardInput : public IVDRefCount {
public:
	virtual void Attach(ATSimulator& simulator,const ATMacKeyboardHostServices& host)=0;
	virtual void Detach()=0;
	virtual bool HandleInput(const struct ATNativeInputEvent& event,bool enableKeyInput=true)=0;
	virtual void ReleaseAll()=0;
	virtual ATUIKeyboardOptions GetOptions() const=0;
	virtual bool SetOptions(const ATUIKeyboardOptions& options)=0;
	virtual bool SetCustomMap(const uint32 *mappings,size_t count)=0;
	virtual void GetCustomMap(vdfastvector<uint32>& mappings) const=0;
	virtual bool CopyToCustom()=0;
	virtual bool IsShiftDepressed() const=0;
};

vdrefptr<ATMacKeyboardInput> ATCreateMacKeyboardInput();

#endif
