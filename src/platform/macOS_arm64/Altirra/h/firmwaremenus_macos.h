#ifndef f_AT_FIRMWAREMENUS_MACOS_H
#define f_AT_FIRMWAREMENUS_MACOS_H

#include <vd2/system/refcount.h>

class ATMacApplication;

class ATMacFirmwareMenus : public IVDRefCount {
public:
	virtual void Attach(ATMacApplication& application, void *emulationMenu) = 0;
	virtual void Detach() = 0;
	virtual void Refresh() = 0;
};

vdrefptr<ATMacFirmwareMenus> ATCreateMacFirmwareMenus();

#endif
