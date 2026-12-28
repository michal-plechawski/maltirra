#ifndef f_AT_JOYSTICK_MACOS_H
#define f_AT_JOYSTICK_MACOS_H

#include <joysticksource.h>
#include <vd2/system/vdtypes.h>

std::unique_ptr<IATJoystickSource> ATCreateMacJoystickSource();
VDStringW ATGetMacJoystickSourceStatus(const IATJoystickSource& source);

#endif
