// Shared acceleration-related settings exchange.
#ifndef f_AT_SETTINGSACCELERATION_H
#define f_AT_SETTINGSACCELERATION_H
#include <uiaccessors.h>
#include <vd2/system/function.h>
class ATSimulator;
class VDRegistryKey;
struct ATSettingsAccelerationHost {
	vdfunction<ATUIEnhancedTextMode()> mpGetEnhancedTextMode;
	vdfunction<void(ATUIEnhancedTextMode)> mpSetEnhancedTextMode;
};
void ATSettingsExchangeAcceleration(ATSimulator& simulator, bool write, VDRegistryKey& key, const ATSettingsAccelerationHost& host);
#endif
