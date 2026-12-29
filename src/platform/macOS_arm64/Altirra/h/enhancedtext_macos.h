// AppKit enhanced-text surface and virtual-terminal input.
#ifndef f_AT_ENHANCEDTEXT_MACOS_H
#define f_AT_ENHANCEDTEXT_MACOS_H
#include <at/atnativeui/uinativewindow.h>
#include <at/atnativeui/nativeinput.h>
#include <uiaccessors.h>
#include <vd2/system/function.h>
#include <vd2/system/refcount.h>
#include <string>
class ATSimulator;
struct ATMacEnhancedTextHost {
	vdfunction<void(bool enabled)> mpSetVideoEnabled;
};
class ATMacEnhancedText : public IVDRefCount {
public:
	virtual void Attach(ATSimulator& simulator,VDGUIHandle parentView,const ATMacEnhancedTextHost& host)=0;
	virtual void Detach()=0;
	virtual ATUIEnhancedTextMode GetMode() const=0;
	virtual void SetMode(ATUIEnhancedTextMode mode)=0;
	virtual void SetFrame(const vdrect32& frame)=0;
	virtual void Refresh()=0;
	virtual bool HandleInput(const ATNativeInputEvent& event)=0;
	virtual void Paste(const std::u32string& text)=0;
	virtual std::u32string GetText() const=0;
	virtual VDGUIHandle GetView() const=0;
};
vdrefptr<ATMacEnhancedText> ATCreateMacEnhancedText();
#endif
