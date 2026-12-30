// Altirra view and presentation profile settings exchange.
#ifndef f_AT_SETTINGSVIEW_H
#define f_AT_SETTINGSVIEW_H

#include <vd2/system/VDString.h>
#include <vd2/system/function.h>
#include <vd2/system/registry.h>
#include <vd2/system/vectors.h>
#include <uitypes.h>

class ATSimulator;

struct ATSettingsViewHost {
	vdfunction<ATDisplayFilterMode()> mpGetFilterMode;
	vdfunction<void(ATDisplayFilterMode)> mpSetFilterMode;
	vdfunction<sint32()> mpGetFilterSharpness;
	vdfunction<void(sint32)> mpSetFilterSharpness;
	vdfunction<ATDisplayStretchMode()> mpGetStretchMode;
	vdfunction<void(ATDisplayStretchMode)> mpSetStretchMode;
	vdfunction<bool()> mpGetDisplayIndicators;
	vdfunction<void(bool)> mpSetDisplayIndicators;
	vdfunction<bool()> mpGetIndicatorMargin;
	vdfunction<void(bool)> mpSetIndicatorMargin;
	vdfunction<bool()> mpGetPointerAutoHide;
	vdfunction<void(bool)> mpSetPointerAutoHide;
	vdfunction<bool()> mpGetConstrainPointerFullscreen;
	vdfunction<void(bool)> mpSetConstrainPointerFullscreen;
	vdfunction<bool()> mpGetTargetPointerVisible;
	vdfunction<void(bool)> mpSetTargetPointerVisible;
	vdfunction<bool()> mpGetPadBoundsVisible;
	vdfunction<void(bool)> mpSetPadBoundsVisible;
	vdfunction<bool()> mpGetPadPointersVisible;
	vdfunction<void(bool)> mpSetPadPointersVisible;
	vdfunction<VDStringW()> mpGetCustomEffectPath;
	vdfunction<void(const wchar_t *, bool)> mpSetCustomEffectPath;
	vdfunction<float()> mpGetZoom;
	vdfunction<void(float)> mpSetZoom;
	vdfunction<vdfloat2()> mpGetPanOffset;
	vdfunction<void(vdfloat2)> mpSetPanOffset;
	vdfunction<bool()> mpGetMenuAutoHide;
	vdfunction<void(bool)> mpSetMenuAutoHide;
	vdfunction<bool()> mpGetShowFPS;
	vdfunction<void(bool)> mpSetShowFPS;
	vdfunction<VDStringA()> mpGetAltOutputName;
	vdfunction<void(const char *)> mpSetAltOutputName;
	vdfunction<bool()> mpGetAltViewEnabled;
	vdfunction<void(bool)> mpSetAltViewEnabled;
	vdfunction<bool()> mpGetAltViewAutoswitchingEnabled;
	vdfunction<void(bool)> mpSetAltViewAutoswitchingEnabled;
	vdfunction<void()> mpResizeDisplay;
};

void ATSettingsExchangeView(ATSimulator& simulator, bool write, VDRegistryKey& key, const ATSettingsViewHost& host);

#endif
