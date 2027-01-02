#ifndef f_VD2_DITA_ACCEL_MACOS_H
#define f_VD2_DITA_ACCEL_MACOS_H

#include <vd2/system/vdtypes.h>

// Translates a macOS hardware key code to the corresponding Windows-compatible
// virtual-key code. Unknown keys return zero and clear extended.
uint32 VDUIGetVirtualKeyForMacKey(uint32 nativeCode,bool& extended);

#endif
