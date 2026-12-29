//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2015 Avery Lee
//
//	This program is free software; you can redistribute it and/or modify
//	it under the terms of the GNU General Public License as published by
//	the Free Software Foundation; either version 2 of the License, or
//	(at your option) any later version.
//
//	This program is distributed in the hope that it will be useful,
//	but WITHOUT ANY WARRANTY; without even the implied warranty of
//	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//	GNU General Public License for more details.
//
//	You should have received a copy of the GNU General Public License
//	along with this program; if not, write to the Free Software
//	Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

#include <stdafx.h>
#include <utility>
#include <vd2/system/bitmath.h>
#include <vd2/system/date.h>
#include <vd2/system/error.h>
#include <vd2/system/filesys.h>
#include <vd2/system/hash.h>
#include <vd2/system/math.h>
#include <vd2/system/registry.h>
#include <vd2/system/time.h>
#include <vd2/VDDisplay/displaytypes.h>
#include <at/ataudio/audiooutput.h>
#include <at/atcore/media.h>
#include <at/atcore/enumparseimpl.h>
#include <at/atio/cassetteimage.h>
#include <at/atio/image.h>
#include <at/atui/uimanager.h>
#include "audiosampleplayer.h"
#include "autosavemanager.h"
#include "cartridge.h"
#include "cassette.h"
#include "debugger.h"
#include "devicemanager.h"
#include "disk.h"
#include "firmwaremanager.h"
#include "ide.h"
#include "idephysdisk.h"
#include "inputcontroller.h"
#include "inputdefs.h"
#include "inputmanager.h"
#include "joystick.h"
#include "settings.h"
#include "settingsmachine.h"
#include "settingsinputmaps.h"
#include "settingsdevices.h"
#include "settingsmedia.h"
#include "settingsacceleration.h"
#include "settingsdebugging.h"
#include "settingssound.h"
#include "settingscolor.h"
#include "simulator.h"
#include "uiaccessors.h"
#include "uiconfirm.h"
#include "uikeyboard.h"
#include "uimenu.h"
#include "uiportmenus.h"
#include "uitypes.h"

extern ATSimulator g_sim;
extern ATUIKeyboardOptions g_kbdOpts;
extern ATUIManager g_ATUIManager;

void ATSyncCPUHistoryState();
void ATUIUpdateSpeedTiming();
void ATUIResizeDisplay();

///////////////////////////////////////////////////////////////////////////

AT_DEFINE_ENUM_TABLE_BEGIN(VDDScreenMaskType)
	{ VDDScreenMaskType::None, "none" },
	{ VDDScreenMaskType::ApertureGrille, "aperture_grille" },
	{ VDDScreenMaskType::DotTriad, "dot_triad" },
	{ VDDScreenMaskType::SlotMask, "slot_mask" },
AT_DEFINE_ENUM_TABLE_END(VDDScreenMaskType, VDDScreenMaskType::None);

///////////////////////////////////////////////////////////////////////////

void ATSettingsExchangeBool(bool write, VDRegistryKey& key, const char *name, const vdfunction<bool()>& getter, const vdfunction<void(bool)>& setter) {
	if (write)
		key.setBool(name, getter());
	else
		setter(key.getBool(name, getter()));
}

void ATSettingsExchangeInt32(bool write, VDRegistryKey& key, const char *name, const vdfunction<sint32()>& getter, const vdfunction<void(sint32)>& setter) {
	if (write)
		key.setInt(name, getter());
	else
		setter(key.getInt(name, getter()));
}

template<class T>
void ATSettingsExchangeEnum(bool write, VDRegistryKey& key, const char *name, T count, const vdfunction<T()>& getter, const vdfunction<void(T)>& setter) {
	if (write)
		key.setInt(name, (int)getter());
	else
		setter((T)key.getEnumInt(name, (int)count, (int)getter()));
}

template<class T>
void ATSettingsExchangeEnum(bool write, VDRegistryKey& key, const char *name, const vdfunction<T()>& getter, const vdfunction<void(T)>& setter) {
	if (write)
		key.setString(name, ATEnumToString<T>(getter()));
	else {
		VDStringW s;
		key.getString(name, s);

		setter(ATParseEnum<T>(s).mValue);
	}
}

float ATSettingsGetFloat(VDRegistryKey& key, const char *name, float defaultValue) {
	int defaultInt = VDGetFloatAsInt(defaultValue);
	int currentInt = key.getInt(name, defaultInt);
	float currentValue = VDGetIntAsFloat(currentInt);

	return std::isfinite(currentValue) ? currentValue : defaultValue;
}

void ATSettingsExchangeFloat(bool write, VDRegistryKey& key, const char *name, const vdfunction<float()>& getter, const vdfunction<void(float)>& setter) {
	if (write)
		key.setInt(name, VDGetFloatAsInt(getter()));
	else
		setter(ATSettingsGetFloat(key, name, getter()));
}

///////////////////////////////////////////////////////////////////////////

void ATSettingsExchangeView(bool write, VDRegistryKey& key) {
	ATGTIAEmulator& gtia = g_sim.GetGTIA();

	ATSettingsExchangeEnum<ATDisplayFilterMode>(write, key, "Display: Filter mode", kATDisplayFilterModeCount, ATUIGetDisplayFilterMode, ATUISetDisplayFilterMode);
	ATSettingsExchangeInt32(write, key, "Display: Filter sharpness", ATUIGetViewFilterSharpness, ATUISetViewFilterSharpness);
	ATSettingsExchangeEnum<ATDisplayStretchMode>(write, key, "Display: Stretch mode", kATDisplayStretchModeCount, ATUIGetDisplayStretchMode, ATUISetDisplayStretchMode);
	ATSettingsExchangeBool(write, key, "Display: Show indicators", ATUIGetDisplayIndicators, ATUISetDisplayIndicators);
	ATSettingsExchangeBool(write, key, "Display: Indicator margin", ATUIGetDisplayPadIndicators, ATUISetDisplayPadIndicators);
	ATSettingsExchangeBool(write, key, "Display: Auto-hide pointer", ATUIGetPointerAutoHide, ATUISetPointerAutoHide);
	ATSettingsExchangeBool(write, key, "Display: Constrain pointer in full screen", ATUIGetConstrainMouseFullScreen, ATUISetConstrainMouseFullScreen);
	ATSettingsExchangeBool(write, key, "Display: Show target pointer", ATUIGetTargetPointerVisible, ATUISetTargetPointerVisible);
	ATSettingsExchangeBool(write, key, "Display: Show pad bounds", ATUIGetDrawPadBoundsEnabled, ATUISetDrawPadBoundsEnabled);
	ATSettingsExchangeBool(write, key, "Display: Show pad pointers", ATUIGetDrawPadPointersEnabled, ATUISetDrawPadPointersEnabled);

	if (write) {
		key.setString("Display: Custom effect path", g_ATUIManager.GetCustomEffectPath());
	} else {
		VDStringW path;
		key.getString("Display: Custom effect path", path);

		g_ATUIManager.SetCustomEffectPath(path.c_str(), false);
	}

	ATSettingsExchangeFloat(write, key, "Display: Zoom", ATUIGetDisplayZoom, ATUISetDisplayZoom);

	vdfloat2 pan = ATUIGetDisplayPanOffset();
	ATSettingsExchangeFloat(write, key, "Display: Pan X Offset", [&] { return pan.x; }, [&](float v) { pan.x = v; });
	ATSettingsExchangeFloat(write, key, "Display: Pan Y Offset", [&] { return pan.y; }, [&](float v) { pan.y = v; });
	ATUISetDisplayPanOffset(pan);

	ATSettingsExchangeBool(write, key, "View: Auto-hide menu", ATUIIsMenuAutoHideEnabled, ATUISetMenuAutoHideEnabled);
	ATSettingsExchangeBool(write, key, "View: Show FPS", ATUIGetShowFPS, ATUISetShowFPS);
	ATSettingsExchangeBool(write, key, "View: Vertical sync", [&]() { return gtia.IsVsyncEnabled(); }, [&](bool en) { gtia.SetVsyncEnabled(en); });

	if (write)
		key.setString("View: Alt output name", ATUIGetCurrentAltOutputName());
	else {
		VDStringA name;
		key.getString("View: Alt output name", name);

		ATUISetCurrentAltOutputName(name.c_str());
	}

	ATSettingsExchangeBool(write, key, "View: 80-column view enabled", ATUIGetAltViewEnabled, ATUISetAltViewEnabled);
	ATSettingsExchangeBool(write, key, "View: 80-column view autoswitching enabled", ATUIGetAltViewAutoswitchingEnabled, ATUISetAltViewAutoswitchingEnabled);

	ATSettingsExchangeEnum<ATArtifactMode>(write, key, "GTIA: Artifacting mode", ATArtifactMode::Count,
		[&]() { return gtia.GetArtifactingMode(); },
		[&](ATArtifactMode mode) { gtia.SetArtifactingMode(mode); });

	ATSettingsExchangeInt32(write, key, "GTIA: PAL phase",
		[&]() -> sint32 { return gtia.GetPALPhase(); },
		[&](sint32 v) { gtia.SetPALPhase(v); });

	ATSettingsExchangeEnum<ATGTIAEmulator::OverscanMode>(write, key, "GTIA: Overscan mode", ATGTIAEmulator::kOverscanCount,
		[&]() { return gtia.GetOverscanMode(); },
		[&](ATGTIAEmulator::OverscanMode mode) { gtia.SetOverscanMode(mode); });

	ATSettingsExchangeEnum<ATGTIAEmulator::VerticalOverscanMode>(write, key, "GTIA: Vertical overscan mode", ATGTIAEmulator::kVerticalOverscanCount,
		[&]() { return gtia.GetVerticalOverscanMode(); },
		[&](ATGTIAEmulator::VerticalOverscanMode mode) { gtia.SetVerticalOverscanMode(mode); });

	ATSettingsExchangeBool(write, key, "GTIA: PAL extended height",
		[&]() { return gtia.IsOverscanPALExtended(); },
		[&](bool en) { gtia.SetOverscanPALExtended(en); });

	ATSettingsExchangeBool(write, key, "GTIA: Frame blending",
		[&]() { return gtia.IsBlendModeEnabled(); },
		[&](bool en) { gtia.SetBlendModeEnabled(en); });

	ATSettingsExchangeBool(write, key, "GTIA: Linear frame blending",
		[&]() { return gtia.IsLinearBlendEnabled(); },
		[&](bool en) { gtia.SetLinearBlendEnabled(en); });

	ATSettingsExchangeBool(write, key, "GTIA: Mono persistence blending",
		[&]() { return gtia.IsBlendMonoPersistenceEnabled(); },
		[&](bool en) { gtia.SetBlendMonoPersistenceEnabled(en); });

	ATSettingsExchangeBool(write, key, "GTIA: Interlace",
		[&]() { return gtia.IsInterlaceEnabled(); },
		[&](bool en) { gtia.SetInterlaceEnabled(en); });

	ATSettingsExchangeEnum<ATVideoDeinterlaceMode>(write, key, "GTIA: Deinterlacing mode",
		[&] { return gtia.GetDeinterlaceMode(); },
		[&](ATVideoDeinterlaceMode mode) { gtia.SetDeinterlaceMode(mode); });

	ATSettingsExchangeBool(write, key, "GTIA: Scanlines",
		[&]() { return gtia.AreScanlinesEnabled(); },
		[&](bool en) { gtia.SetScanlinesEnabled(en); });

	ATSettingsExchangeEnum<ATMonitorMode>(write, key, "GTIA: Monitor mode", ATMonitorMode::Count,
		[&] { return gtia.GetMonitorMode(); },
		[&](ATMonitorMode mode) { gtia.SetMonitorMode(mode); });

	if (write) {
		key.setBool("Disk: Sector counter enabled", g_sim.IsDiskSectorCounterEnabled());

		const ATArtifactingParams& aparams = gtia.GetArtifactingParams();
		key.setInt("Scanline intensity", (int)(0.5f + aparams.mScanlineIntensity * 100.0f));
		key.setBool("ScreenFX: Bloom enable", aparams.mbEnableBloom);
		key.setBool("ScreenFX: Bloom scanline compensation", aparams.mbBloomScanlineCompensation);
		key.setInt("ScreenFX: Bloom V2.1 radius", (int)(0.5f + aparams.mBloomRadius * 1000.0f));
		key.setInt("ScreenFX: Bloom V2 direct intensity", (int)(0.5f + aparams.mBloomDirectIntensity * 100.0f));
		key.setInt("ScreenFX: Bloom V2 indirect intensity", (int)(0.5f + aparams.mBloomIndirectIntensity * 100.0f));
		key.setInt("ScreenFX: Distortion X View Angle", (int)(0.5f + aparams.mDistortionViewAngleX));
		key.setInt("ScreenFX: Distortion Y Ratio", (int)(0.5f + aparams.mDistortionYRatio * 100.0f));
		key.setBool("ScreenFX: Enable HDR", aparams.mbEnableHDR);

		VDStringA s;
		s.sprintf("%g", aparams.mSDRIntensity);
		key.setString("ScreenFX: SDR intensity", s.c_str());
		s.sprintf("%g", aparams.mHDRIntensity);
		key.setString("ScreenFX: HDR intensity", s.c_str());

		key.setBool("ScreenFX: Use system SDR intensity", aparams.mbUseSystemSDR);
		key.setBool("ScreenFX: Use system SDR intensity as HDR", aparams.mbUseSystemSDRAsHDR);

		const VDDScreenMaskParams& smparams = gtia.GetScreenMaskParams();

		key.setString("ScreenFX: Screen mask type", ATEnumToString(smparams.mType));

		s.sprintf("%g", smparams.mSourcePixelsPerDot);
		key.setString("ScreenFX: Screen mask ccs per dot", s.c_str());

		s.sprintf("%g", smparams.mOpenness);
		key.setString("ScreenFX: Screen mask openness", s.c_str());

		key.setBool("ScreenFX: Screen mask intensity compensation", smparams.mbScreenMaskIntensityCompensation);
	} else {
		g_sim.SetDiskSectorCounterEnabled(key.getBool("Disk: Sector counter enabled", g_sim.IsDiskSectorCounterEnabled()));

		ATUIResizeDisplay();

		ATArtifactingParams aparams = ATArtifactingParams::GetDefault();
		int sli = key.getInt("Scanline intensity", -1);
		if (sli >= 0 && sli <= 100)
			aparams.mScanlineIntensity = (float)sli / 100.0f;
		
		aparams.mbEnableBloom = key.getBool("ScreenFX: Bloom enable", aparams.mbEnableBloom);
		aparams.mbBloomScanlineCompensation = key.getBool("ScreenFX: Bloom scanline compensation", aparams.mbBloomScanlineCompensation);

		int br = key.getInt("ScreenFX: Bloom V2.1 radius", -1);
		if (br >= 1 && br < 10000)
			aparams.mBloomRadius = (float)br / 1000.0f;
		int bdi = key.getInt("ScreenFX: Bloom V2 direct intensity", -1);
		if (bdi >= 0 && bdi <= 200)
			aparams.mBloomDirectIntensity = (float)bdi / 100.0f;
		int bii = key.getInt("ScreenFX: Bloom V2 indirect intensity", -1);
		if (bii >= 0 && bii <= 200)
			aparams.mBloomIndirectIntensity = (float)bii / 100.0f;

		int disX = key.getInt("ScreenFX: Distortion X View Angle", -1);
		if (disX >= 0 && disX <= 180)
			aparams.mDistortionViewAngleX = (float)disX;

		int disY = key.getInt("ScreenFX: Distortion Y Ratio", -1);
		if (disY >= 0 && disY <= 100)
			aparams.mDistortionYRatio = (float)disY / 100.0f;

		aparams.mbEnableHDR = key.getBool("ScreenFX: Enable HDR", aparams.mbEnableHDR);

		VDStringA s;
		if (key.getString("ScreenFX: SDR intensity", s))
			aparams.mSDRIntensity = std::clamp((float)strtod(s.c_str(), nullptr), 1.0f, 10000.0f);

		if (key.getString("ScreenFX: HDR intensity", s))
			aparams.mHDRIntensity = std::clamp((float)strtod(s.c_str(), nullptr), 1.0f, 10000.0f);
		
		aparams.mbUseSystemSDR = key.getBool("ScreenFX: Use system SDR intensity", false);
		aparams.mbUseSystemSDRAsHDR = key.getBool("ScreenFX: Use system SDR intensity as HDR", false);

		gtia.SetArtifactingParams(aparams);

		VDDScreenMaskParams smparams = ATGTIAEmulator::GetDefaultScreenMaskParams();

		key.getString("ScreenFX: Screen mask type", s);
		smparams.mType = ATParseEnum<VDDScreenMaskType>(s).mValue;

		if (key.getString("ScreenFX: Screen mask ccs per dot", s))
			smparams.mSourcePixelsPerDot = std::clamp<float>((float)strtod(s.c_str(), nullptr), 0.01f, 10.0f);

		if (key.getString("ScreenFX: Screen mask openness", s))
			smparams.mOpenness = std::clamp<float>((float)strtod(s.c_str(), nullptr), 0.25f, 1.0f);

		smparams.mbScreenMaskIntensityCompensation = key.getBool("ScreenFX: Screen mask intensity compensation", smparams.mbScreenMaskIntensityCompensation);

		gtia.SetScreenMaskParams(smparams);
	}
}

void ATSettingsExchangeSpeed(bool write, VDRegistryKey& key) {
	if (write) {
		key.setInt("Speed: Frame rate modifier", VDRoundToInt((ATUIGetSpeedModifier() + 1.0f) * 100.0f));
		key.setInt("Speed: Frame rate mode", ATUIGetFrameRateMode());
		key.setInt("Speed: VSync adaptive", ATUIGetFrameRateVSyncAdaptive());
		key.setBool("Turbo mode", ATUIGetTurbo());
	} else {
		ATUISetSpeedModifier(key.getInt("Speed: Frame rate modifier", VDRoundToInt((ATUIGetSpeedModifier() + 1.0f) * 100.0f)) / 100.0f - 1.0f);
		ATUISetFrameRateMode((ATFrameRateMode)key.getEnumInt("Speed: Frame rate mode", kATFrameRateModeCount, ATUIGetFrameRateMode()));
		ATUISetFrameRateVSyncAdaptive(key.getBool("Speed: VSync adaptive", false));
		ATUISetTurbo(key.getBool("Turbo mode", ATUIGetTurbo()));
	}

	ATSettingsExchangeBool(write, key, "Speed: Enable rewind recording",
		[] { return g_sim.GetAutoSaveManager().GetRewindEnabled(); },
		[](bool en) { g_sim.GetAutoSaveManager().SetRewindEnabled(en); }
	);
}

void ATSettingsExchangeInput(bool write, VDRegistryKey& key) {
	// native mouse
	ATSettingsExchangeBool(write, key, "Mouse: Auto-capture", ATUIGetMouseAutoCapture, ATUISetMouseAutoCapture);

	ATSettingsExchangeBool(write, key, "Mouse: Use raw input API", ATUIGetRawInputEnabled, ATUISetRawInputEnabled);

	// light pen
	ATLightPenPort *lpp = g_sim.GetLightPenPort();
	const auto [gunX, gunY] = lpp->GetAdjust(false);
	const auto [penX, penY] = lpp->GetAdjust(true);
	if (write) {
		key.setInt("Light Gun: Adjust X 2", gunX);
		key.setInt("Light Gun: Adjust Y 2", gunY);
		key.setInt("Light Pen: Adjust X 2", penX);
		key.setInt("Light Pen: Adjust Y 2", penY);

		key.setString("Light Pen: Noise Mode", ATEnumToString(lpp->GetNoiseMode()));
	} else {
		lpp->SetAdjust(false, {key.getInt("Light Gun: Adjust X 2", gunX), key.getInt("Light Gun: Adjust Y 2", gunY)});
		lpp->SetAdjust(true,  {key.getInt("Light Pen: Adjust X 2", penX), key.getInt("Light Pen: Adjust Y 2", penY)});

		VDStringA noiseMode;
		key.getString("Light Pen: Noise Mode", noiseMode);
		lpp->SetNoiseMode(ATParseEnum<ATLightPenNoiseMode>(noiseMode).mValue);
	}

	// keyboard
	if (write) {
		{
			vdfastvector<uint32> km;
			ATUIGetCustomKeyMap(km);

			key.setBinary("Keyboard: Custom Layout", (const char *)km.data(), (int)(km.size() * sizeof(km[0])));
		}

		key.setBool("Keyboard: Raw mode", g_kbdOpts.mbRawKeys);
		key.setBool("Keyboard: Full raw mode", g_kbdOpts.mbFullRawKeys);
		key.setInt("Keyboard: Arrow key mode", g_kbdOpts.mArrowKeyMode);
		key.setInt("Keyboard: Layout mode", g_kbdOpts.mLayoutMode);
		key.setBool("Keyboard: Allow shift on cold reset", g_kbdOpts.mbAllowShiftOnColdReset);
		key.setBool("Keyboard: Enable function keys", g_kbdOpts.mbEnableFunctionKeys);
		key.setBool("Keyboard: Allow input map overlap", g_kbdOpts.mbAllowInputMapOverlap);
		key.setBool("Keyboard: Allow input map modifier overlap", g_kbdOpts.mbAllowInputMapModifierOverlap);
	} else {
		{
			int kmlen = key.getBinaryLength("Keyboard: Custom Layout");

			if (!(kmlen & 3) && kmlen < 0x10000) {
				vdblock<uint32> km(kmlen >> 2);
				if (key.getBinary("Keyboard: Custom Layout", (char *)km.data(), kmlen))
					ATUISetCustomKeyMap(km.data(), km.size());
			}
		}

		g_kbdOpts.mbRawKeys = key.getBool("Keyboard: Raw mode", g_kbdOpts.mbRawKeys);
		g_kbdOpts.mbFullRawKeys = key.getBool("Keyboard: Full raw mode", g_kbdOpts.mbFullRawKeys);
		g_kbdOpts.mArrowKeyMode = (ATUIKeyboardOptions::ArrowKeyMode)key.getEnumInt("Keyboard: Arrow key mode", ATUIKeyboardOptions::kAKMCount, g_kbdOpts.mArrowKeyMode);
		g_kbdOpts.mLayoutMode = (ATUIKeyboardOptions::LayoutMode)key.getEnumInt("Keyboard: Layout mode", ATUIKeyboardOptions::kLMCount, g_kbdOpts.mLayoutMode);
		g_kbdOpts.mbAllowShiftOnColdReset = key.getBool("Keyboard: Allow shift on cold reset", g_kbdOpts.mbAllowShiftOnColdReset);
		g_kbdOpts.mbEnableFunctionKeys = key.getBool("Keyboard: Enable function keys", g_kbdOpts.mbEnableFunctionKeys);
		g_kbdOpts.mbAllowInputMapOverlap = key.getBool("Keyboard: Allow input map overlap", g_kbdOpts.mbAllowInputMapOverlap);
		g_kbdOpts.mbAllowInputMapModifierOverlap = key.getBool("Keyboard: Allow input map modifier overlap", g_kbdOpts.mbAllowInputMapModifierOverlap);
		ATUIInitVirtualKeyMap(g_kbdOpts);
	}

	// joystick
	if (write) {
		const auto& joyxforms = g_sim.GetJoystickManager()->GetTransforms();
		key.setInt("Input: Stick analog dead zone", joyxforms.mStickAnalogDeadZone);
		key.setInt("Input: Stick digital dead zone", joyxforms.mStickDigitalDeadZone);
		key.setInt("Input: Stick analog power", VDGetFloatAsInt(joyxforms.mStickAnalogPower));
		key.setInt("Input: Trigger analog dead zone", joyxforms.mTriggerAnalogDeadZone);
		key.setInt("Input: Trigger digital dead zone", joyxforms.mTriggerDigitalDeadZone);
		key.setInt("Input: Trigger analog power", VDGetFloatAsInt(joyxforms.mTriggerAnalogPower));
	} else {
		ATJoystickTransforms joyxforms = g_sim.GetJoystickManager()->GetTransforms();
		joyxforms.mStickAnalogDeadZone = key.getInt("Input: Stick analog dead zone", joyxforms.mStickAnalogDeadZone);
		joyxforms.mStickDigitalDeadZone = key.getInt("Input: Stick digital dead zone", joyxforms.mStickDigitalDeadZone);
		joyxforms.mStickAnalogPower = VDGetIntAsFloat(key.getInt("Input: Stick analog power", VDGetFloatAsInt(joyxforms.mStickAnalogPower)));
		joyxforms.mTriggerAnalogDeadZone = key.getInt("Input: Trigger analog dead zone", joyxforms.mTriggerAnalogDeadZone);
		joyxforms.mTriggerDigitalDeadZone = key.getInt("Input: Trigger digital dead zone", joyxforms.mTriggerDigitalDeadZone);
		joyxforms.mTriggerAnalogPower = VDGetIntAsFloat(key.getInt("Input: Trigger analog power", VDGetFloatAsInt(joyxforms.mTriggerAnalogPower)));
		g_sim.GetJoystickManager()->SetTransforms(joyxforms);
	}

	// input map selections
	if (write) { 
		g_sim.GetInputManager()->SaveSelections(key);
	} else {
		auto defaultController = kATInputControllerType_None;

		if (g_sim.GetHardwareMode() == kATHardwareMode_5200)
			defaultController = kATInputControllerType_5200Controller;

		g_sim.GetInputManager()->LoadSelections(key, defaultController);
	}

	// pots
	ATSettingsExchangeBool(write, key, "Input: Allow immediate pot updates"
		, [] { return g_sim.GetPokey().IsImmediatePotUpdateEnabled(); }
		, [](bool enable) {
			g_sim.GetPokey().SetImmediatePotUpdateEnabled(enable);
		}
	);

	ATSettingsExchangeBool(write, key, "Input: Allow immediate light pen updates"
		, [] { return g_sim.GetLightPenPort()->GetImmediateUpdateEnabled(); }
		, [](bool enable) {
			g_sim.GetLightPenPort()->SetImmediateUpdateEnabled(enable);
		}
	);

	ATSettingsExchangeBool(write, key, "Input: Pot noise enabled"
		, [] { return g_sim.GetPotNoiseEnabled(); }
		, [](bool enable) { g_sim.SetPotNoiseEnabled(enable); }
	);
}

void ATSettingsExchangeInputMaps(bool write, VDRegistryKey& key) {
	ATSettingsExchangeInputMapDefinitions(*g_sim.GetInputManager(), write, key);
}

void ATSettingsExchangeHardware(bool write, VDRegistryKey& key) {
	ATSettingsExchangeMachineHardware(g_sim, write, key);
}

void ATSettingsExchangeFirmware(bool write, VDRegistryKey& key) {
	ATSettingsExchangeMachineFirmware(g_sim, write, key);
}

void ATSettingsExchangeAcceleration(bool write, VDRegistryKey& key) {
	ATSettingsAccelerationHost host;
	host.mpGetEnhancedTextMode = ATUIGetEnhancedTextMode;
	host.mpSetEnhancedTextMode = ATUISetEnhancedTextMode;
	ATSettingsExchangeAcceleration(g_sim, write, key, host);
}

void ATSettingsExchangeColor(bool write, VDRegistryKey& key) {
	ATSettingsExchangeGTIAColors(g_sim.GetGTIA(), write, key);
}

void ATSettingsExchangeSound(bool write, VDRegistryKey& key) {
	ATSettingsExchangeAudio(g_sim, write, key);
}

void ATSettingsExchangeEnvironment(bool write, VDRegistryKey& key) {
	if (write) {
		key.setBool("Pause when inactive", ATUIGetPauseWhenInactive());
		key.setInt("Auto-reset flags", ATUIGetResetFlags());
		key.setInt("Auto-reset flag mask", kATUIResetFlag_All);

		const char *wctemp = ATUIGetWindowCaptionTemplate();

		if (wctemp && *wctemp)
			key.setString("Window caption template", VDTextU8ToW(VDStringSpanA(wctemp)).c_str());
		else
			key.removeValue("Window caption template");
	} else {
		ATUISetPauseWhenInactive(key.getBool("Pause when inactive", ATUIGetPauseWhenInactive()));

		const uint32 resetFlags = key.getInt("Auto-reset flags");
		const uint32 resetFlagMask = key.getInt("Auto-reset flag mask");
		ATUISetResetFlags(kATUIResetFlag_Default ^ ((kATUIResetFlag_Default ^ resetFlags) & resetFlagMask));

		VDStringW s;
		key.getString("Window caption template", s);
		ATUISetWindowCaptionTemplate(VDTextWToU8(s).c_str());
	}
}

void ATSettingsExchangeBoot(bool write, VDRegistryKey& key) {
	if (write) {
		key.setInt("Unload on boot types", ATUIGetBootUnloadStorageMask());
		key.setInt("Unload on boot mask", kATStorageTypeMask_All);

		key.setString("ExeLoader: Mode", ATEnumToString(g_sim.GetHLEProgramLoadMode()));
		
		key.setBool("ExeLoader: Randomize launch delay", g_sim.IsRandomProgramLaunchDelayEnabled());
	} else {
		const uint32 bootUnloadFlags = key.getInt("Unload on boot types");
		const uint32 bootUnloadFlagMask = key.getInt("Unload on boot mask");
		ATUISetBootUnloadStorageMask(kATStorageTypeMask_All ^ ((kATStorageTypeMask_All ^ bootUnloadFlags) & bootUnloadFlagMask));

		VDStringA loadMode;
		key.getString("ExeLoader: Mode", loadMode);
		g_sim.SetHLEProgramLoadMode(ATParseEnum<ATHLEProgramLoadMode>(loadMode).mValue);

		g_sim.SetRandomProgramLaunchDelayEnabled(key.getBool("ExeLoader: Randomize launch delay", true));
	}
}

void ATSettingsExchangeDebugging(bool write, VDRegistryKey& key) {
	ATSettingsExchangeDebugging(g_sim, ATGetDebugger(), write, key, [] { ATSyncCPUHistoryState(); });
}

void ATSettingsExchangeDevices(bool write, VDRegistryKey& key) {
	ATSettingsExchangeDeviceTree(g_sim, write, key);
}

void ATSettingsExchangeStartupConfig(bool write, VDRegistryKey& key) {
	ATSettingsExchangeMachineStartupConfig(g_sim, write, key);
}

///////////////////////////////////////////////////////////////////////////

void ATSettingsExchangeMountedImages(bool write, VDRegistryKey& key) {
	ATSettingsExchangeMountedMedia(g_sim, write, key);
}

///////////////////////////////////////////////////////////////////////////

namespace {
	static const char *kSettingNamesROMImages[]={
		"OS-A",
		"OS-B",
		"XL",
		"XEGS",
		"Other",
		"5200",
		"Basic",
		"Game",
		"KMKJZIDE",
		"KMKJZIDEV2",
		"KMKJZIDEV2_SDX",
		"SIDE_SDX",
		"1200XL",
		"MyIDEII",
		"Ultimate1MB"
	};
}

void LoadBaselineSettings() {
	g_sim.GetDeviceManager()->RemoveAllDevices(false);

	g_sim.SetKernel(0);

	const uint32 profileId = ATSettingsGetCurrentProfileId();

	if (profileId == ATGetDefaultProfileId(kATDefaultProfile_XL)) {
		g_sim.SetHardwareMode(kATHardwareMode_800XL);
		g_sim.SetMemoryMode(kATMemoryMode_320K);
	} else if (profileId == ATGetDefaultProfileId(kATDefaultProfile_XEGS)) {
		g_sim.SetHardwareMode(kATHardwareMode_XEGS);
		g_sim.SetMemoryMode(kATMemoryMode_64K);
	} else if (profileId == ATGetDefaultProfileId(kATDefaultProfile_800)) {
		g_sim.SetHardwareMode(kATHardwareMode_800);
		g_sim.SetMemoryMode(kATMemoryMode_320K);
	} else if (profileId == ATGetDefaultProfileId(kATDefaultProfile_1200XL)) {
		g_sim.SetHardwareMode(kATHardwareMode_1200XL);
		g_sim.SetMemoryMode(kATMemoryMode_64K);
	} else if (profileId == ATGetDefaultProfileId(kATDefaultProfile_5200)) {
		g_sim.SetHardwareMode(kATHardwareMode_5200);
		g_sim.SetMemoryMode(kATMemoryMode_16K);

		g_sim.LoadCartridge5200Default();
	} else {
		g_sim.SetHardwareMode(kATHardwareMode_800XL);
		g_sim.SetMemoryMode(kATMemoryMode_320K);
	}

	g_sim.SetBASICEnabled(false);
	g_sim.SetVideoStandard(kATVideoStandard_NTSC);
	g_sim.SetCassetteSIOPatchEnabled(true);
	g_sim.SetCassetteAutoBootEnabled(true);
	g_sim.SetFPPatchEnabled(false);
	g_sim.SetFastBootEnabled(true);
	g_sim.SetDiskSIOPatchEnabled(true);
	g_sim.SetDiskSIOOverrideDetectEnabled(false);
	g_sim.SetSIOPatchEnabled(true);
	g_sim.SetSIOPBIPatchEnabled(false);
	g_sim.SetCIOPBIPatchEnabled(false);

	for(int i=0; i<15; ++i) {
		ATDiskInterface& diskIf = g_sim.GetDiskInterface(i);
		diskIf.SetAccurateSectorTimingEnabled(false);
		diskIf.SetDriveSoundsEnabled(false);

		ATDiskEmulator& disk = g_sim.GetDiskDrive(i);
		disk.SetEmulationMode(kATDiskEmulationMode_Generic);
	}

	g_sim.SetDualPokeysEnabled(false);

	ATUISetEnhancedTextMode(kATUIEnhancedTextMode_None);

	g_sim.SetMemoryClearMode(kATMemoryClearMode_DRAM1);
	g_kbdOpts.mbRawKeys = true;
	g_sim.SetKeyboardPresent(true);
	g_sim.SetForcedSelfTest(false);
}

void ATSettingsExchangeFullScreen(bool write, VDRegistryKey& key) {
	if (write) {
		key.setBool("Display: Full screen", ATUIGetFullscreen());
	} else {
		ATSetFullscreen(key.getBool("Display: Full screen"));
	}
}

namespace {
	struct ProfileCategoryHandler {
		ATSettingsCategory mCategory;
		void (*mpHandler)(bool, VDRegistryKey&);
	} kHandlers[] = {
		{ kATSettingsCategory_Hardware,			ATSettingsExchangeHardware },
		{ kATSettingsCategory_Firmware,			ATSettingsExchangeFirmware },
		{ kATSettingsCategory_Acceleration,		ATSettingsExchangeAcceleration },
		{ kATSettingsCategory_Debugging,		ATSettingsExchangeDebugging },
		{ kATSettingsCategory_Devices,			ATSettingsExchangeDevices },
		{ kATSettingsCategory_StartupConfig,	ATSettingsExchangeStartupConfig },
		{ kATSettingsCategory_Environment,		ATSettingsExchangeEnvironment },
		{ kATSettingsCategory_Color,			ATSettingsExchangeColor },
		{ kATSettingsCategory_View,				ATSettingsExchangeView },
		{ kATSettingsCategory_InputMaps,		ATSettingsExchangeInputMaps },	// must be before input to load selections
		{ kATSettingsCategory_Input,			ATSettingsExchangeInput },
		{ kATSettingsCategory_Speed,			ATSettingsExchangeSpeed },
		{ kATSettingsCategory_MountedImages,	ATSettingsExchangeMountedImages },
		{ kATSettingsCategory_FullScreen,		ATSettingsExchangeFullScreen },
		{ kATSettingsCategory_Sound,			ATSettingsExchangeSound },
		{ kATSettingsCategory_Boot,				ATSettingsExchangeBoot },
	};
}

void ATInitSettingsHostServices() {
	ATSettingsHostServices services;
	services.mpExchangeCategory = [](bool write, ATSettingsCategory category, VDRegistryKey& key) {
		for (const auto& entry : kHandlers) {
			if (entry.mCategory == category) {
				entry.mpHandler(write, key);
				return;
			}
		}
	};
	services.mpAfterLoad = [] { ATReloadPortMenus(); ATUIUpdateSpeedTiming(); };
	services.mpColdReset = [] { g_sim.ColdReset(); };
	ATSettingsSetHostServices(std::move(services));
}
