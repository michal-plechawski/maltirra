#ifndef f_AT_UICONFVALIDATION_H
#define f_AT_UICONFVALIDATION_H

#include <vd2/system/vdtypes.h>

// Parses a complete decimal field. On failure, the output value is unchanged.
bool ATUIConfigTryParseInt(const wchar_t *text, sint32 minimum, sint32 maximum, sint32& value);

#endif
