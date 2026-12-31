#ifndef f_AT_SYSTEMSETTINGS_MACOS_H
#define f_AT_SYSTEMSETTINGS_MACOS_H

#include <vd2/system/refcount.h>

class ATMacSystemSettings : public IVDRefCount {
public:
	virtual void Attach(void *parentWindow, void *settingsMenu) = 0;
	virtual void Detach() = 0;
	virtual void Show() = 0;
	virtual void Hide() = 0;
	virtual bool IsVisible() const = 0;
	virtual void *GetWindowHandle() const = 0;
	virtual void *GetSettingsMenu() const = 0;
};

vdrefptr<ATMacSystemSettings> ATCreateMacSystemSettings();

#endif
