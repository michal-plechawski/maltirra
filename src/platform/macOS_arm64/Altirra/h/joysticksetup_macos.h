#ifndef f_AT_JOYSTICKSETUP_MACOS_H
#define f_AT_JOYSTICKSETUP_MACOS_H

#include <vd2/system/function.h>
#include <vd2/system/refcount.h>
#include <joystick.h>

class ATInputManager;

struct ATMacJoystickSetupHostServices {
	vdfunction<void(const vdfunction<void()>&)> mpRunMachineAction;
	vdfunction<void(const ATJoystickTransforms&)> mpTransformsAccepted;
};

class ATMacJoystickSetupUI : public IVDRefCount {
public:
	virtual void Attach(IATJoystickManager& joystickManager, ATInputManager& inputManager,
		const ATMacJoystickSetupHostServices& host) = 0;
	virtual void Show() = 0;
	virtual void Detach() = 0;
	virtual bool IsVisible() const = 0;
};

vdrefptr<ATMacJoystickSetupUI> ATCreateMacJoystickSetupUI();

#endif
