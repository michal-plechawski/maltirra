#ifndef f_AT_KEYBOARDSHORTCUTS_MACOS_H
#define f_AT_KEYBOARDSHORTCUTS_MACOS_H

#include <keyboardaccelerators.h>
#include <at/atnativeui/nativeinput.h>
#include <vd2/system/function.h>
#include <vd2/system/refcount.h>
#include <vd2/system/vdtypes.h>

struct ATMacKeyboardShortcutsHostServices {
	vdfunction<void(const char *)> mpExecuteCommand;
};

class ATMacKeyboardShortcuts : public IVDRefCount {
public:
	virtual void Attach(const ATMacKeyboardShortcutsHostServices& host)=0;
	virtual void Detach()=0;
	virtual bool HandleInput(const ATNativeInputEvent& event,ATUIAccelContext context=kATUIAccelContext_Display)=0;
	virtual void ReleaseAll()=0;
	virtual const ATKeyboardAccelerators& GetAccelerators() const=0;
	virtual void SetAccelerators(const ATKeyboardAccelerators& accelerators)=0;
};

vdrefptr<ATMacKeyboardShortcuts> ATCreateMacKeyboardShortcuts();

#endif
