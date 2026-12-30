// Shared session-level profile settings exchange.
#ifndef f_AT_SETTINGSSESSION_H
#define f_AT_SETTINGSSESSION_H
#include <constants.h>
#include <uitypes.h>
#include <vd2/system/function.h>
#include <string>
class ATSimulator;
class VDRegistryKey;

struct ATSettingsSpeedSessionHost {
	vdfunction<float()> mpGetSpeedModifier;
	vdfunction<void(float)> mpSetSpeedModifier;
	vdfunction<ATFrameRateMode()> mpGetFrameRateMode;
	vdfunction<void(ATFrameRateMode)> mpSetFrameRateMode;
	vdfunction<bool()> mpGetAdaptiveVSync;
	vdfunction<void(bool)> mpSetAdaptiveVSync;
	vdfunction<bool()> mpGetTurbo;
	vdfunction<void(bool)> mpSetTurbo;
};

struct ATSettingsEnvironmentSessionHost {
	vdfunction<bool()> mpGetPauseWhenInactive;
	vdfunction<void(bool)> mpSetPauseWhenInactive;
	vdfunction<uint32()> mpGetResetFlags;
	vdfunction<void(uint32)> mpSetResetFlags;
	vdfunction<std::string()> mpGetWindowCaptionTemplate;
	vdfunction<void(const std::string&)> mpSetWindowCaptionTemplate;
};

struct ATSettingsBootSessionHost {
	vdfunction<uint32()> mpGetBootUnloadStorageMask;
	vdfunction<void(uint32)> mpSetBootUnloadStorageMask;
};

struct ATSettingsFullscreenSessionHost {
	vdfunction<bool()> mpGetFullscreen;
	vdfunction<void(bool)> mpSetFullscreen;
};

void ATSettingsExchangeSpeedSession(ATSimulator& simulator,bool write,VDRegistryKey& key,const ATSettingsSpeedSessionHost& host);
void ATSettingsExchangeEnvironmentSession(bool write,VDRegistryKey& key,const ATSettingsEnvironmentSessionHost& host);
void ATSettingsExchangeBootSession(ATSimulator& simulator,bool write,VDRegistryKey& key,const ATSettingsBootSessionHost& host);
void ATSettingsExchangeFullscreenSession(bool write,VDRegistryKey& key,const ATSettingsFullscreenSessionHost& host);
#endif
