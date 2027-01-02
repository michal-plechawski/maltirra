// Shared keyboard profile exchange, retaining the Windows binary format.
#ifndef f_AT_KEYBOARDSETTINGS_H
#define f_AT_KEYBOARDSETTINGS_H
#include <keyboardoptions.h>
#include <vd2/system/function.h>
#include <vd2/system/vdstl.h>
#include <cstddef>
class VDRegistryKey;
struct ATSettingsKeyboardHostServices {
	vdfunction<void(vdfastvector<uint32>&)> mpGetCustomKeyMap;
	vdfunction<void(const uint32 *,size_t)> mpSetCustomKeyMap;
	vdfunction<void(const ATUIKeyboardOptions&)> mpRebuildKeyboardMap;
};
void ATSettingsExchangeKeyboard(ATUIKeyboardOptions& options,const ATSettingsKeyboardHostServices& host,bool write,VDRegistryKey& key);
#endif
