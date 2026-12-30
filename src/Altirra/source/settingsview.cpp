// Altirra view and presentation profile settings exchange.
// Copyright (C) 2009-2015 Avery Lee
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

#include <settingsview.h>
#include <settingsvalueexchange.h>
#include <gtia.h>
#include <simulator.h>
#include <at/atcore/enumparseimpl.h>
#include <vd2/VDDisplay/displaytypes.h>
#include <vd2/system/Error.h>
#include <algorithm>
#include <cstdlib>

AT_DEFINE_ENUM_TABLE_BEGIN(VDDScreenMaskType)
	{ VDDScreenMaskType::None, "none" },
	{ VDDScreenMaskType::ApertureGrille, "aperture_grille" },
	{ VDDScreenMaskType::DotTriad, "dot_triad" },
	{ VDDScreenMaskType::SlotMask, "slot_mask" },
AT_DEFINE_ENUM_TABLE_END(VDDScreenMaskType, VDDScreenMaskType::None);

namespace {
void ValidateHost(const ATSettingsViewHost& host, bool write) {
	if (!host.mpGetFilterMode || !host.mpSetFilterMode
		|| !host.mpGetFilterSharpness || !host.mpSetFilterSharpness
		|| !host.mpGetStretchMode || !host.mpSetStretchMode
		|| !host.mpGetDisplayIndicators || !host.mpSetDisplayIndicators
		|| !host.mpGetIndicatorMargin || !host.mpSetIndicatorMargin
		|| !host.mpGetPointerAutoHide || !host.mpSetPointerAutoHide
		|| !host.mpGetConstrainPointerFullscreen || !host.mpSetConstrainPointerFullscreen
		|| !host.mpGetTargetPointerVisible || !host.mpSetTargetPointerVisible
		|| !host.mpGetPadBoundsVisible || !host.mpSetPadBoundsVisible
		|| !host.mpGetPadPointersVisible || !host.mpSetPadPointersVisible
		|| !host.mpGetCustomEffectPath || !host.mpSetCustomEffectPath
		|| !host.mpGetZoom || !host.mpSetZoom
		|| !host.mpGetPanOffset || !host.mpSetPanOffset
		|| !host.mpGetMenuAutoHide || !host.mpSetMenuAutoHide
		|| !host.mpGetShowFPS || !host.mpSetShowFPS
		|| !host.mpGetAltOutputName || !host.mpSetAltOutputName
		|| !host.mpGetAltViewEnabled || !host.mpSetAltViewEnabled
		|| !host.mpGetAltViewAutoswitchingEnabled || !host.mpSetAltViewAutoswitchingEnabled
		|| (!write && !host.mpResizeDisplay))
		throw MyError("The view settings exchange requires a complete native presentation host.");
}

float ParseFloatString(const VDStringA& value) {
	return static_cast<float>(std::strtod(value.c_str(), nullptr));
}
}

void ATSettingsExchangeView(ATSimulator& simulator, bool write, VDRegistryKey& key, const ATSettingsViewHost& host) {
	ValidateHost(host, write);
	ATGTIAEmulator& gtia = simulator.GetGTIA();

	ATSettingsValueExchange::Enum<ATDisplayFilterMode>(write, key, "Display: Filter mode", kATDisplayFilterModeCount,
		host.mpGetFilterMode, host.mpSetFilterMode);
	ATSettingsValueExchange::Int32(write, key, "Display: Filter sharpness", host.mpGetFilterSharpness, host.mpSetFilterSharpness);
	ATSettingsValueExchange::Enum<ATDisplayStretchMode>(write, key, "Display: Stretch mode", kATDisplayStretchModeCount,
		host.mpGetStretchMode, host.mpSetStretchMode);
	ATSettingsValueExchange::Bool(write, key, "Display: Show indicators", host.mpGetDisplayIndicators, host.mpSetDisplayIndicators);
	ATSettingsValueExchange::Bool(write, key, "Display: Indicator margin", host.mpGetIndicatorMargin, host.mpSetIndicatorMargin);
	ATSettingsValueExchange::Bool(write, key, "Display: Auto-hide pointer", host.mpGetPointerAutoHide, host.mpSetPointerAutoHide);
	ATSettingsValueExchange::Bool(write, key, "Display: Constrain pointer in full screen", host.mpGetConstrainPointerFullscreen, host.mpSetConstrainPointerFullscreen);
	ATSettingsValueExchange::Bool(write, key, "Display: Show target pointer", host.mpGetTargetPointerVisible, host.mpSetTargetPointerVisible);
	ATSettingsValueExchange::Bool(write, key, "Display: Show pad bounds", host.mpGetPadBoundsVisible, host.mpSetPadBoundsVisible);
	ATSettingsValueExchange::Bool(write, key, "Display: Show pad pointers", host.mpGetPadPointersVisible, host.mpSetPadPointersVisible);

	if (write) {
		const VDStringW path = host.mpGetCustomEffectPath();
		key.setString("Display: Custom effect path", path.c_str());
	} else {
		VDStringW path;
		key.getString("Display: Custom effect path", path);
		host.mpSetCustomEffectPath(path.c_str(), false);
	}

	ATSettingsValueExchange::Float(write, key, "Display: Zoom", host.mpGetZoom, host.mpSetZoom);
	vdfloat2 pan = host.mpGetPanOffset();
	ATSettingsValueExchange::Float(write, key, "Display: Pan X Offset", [&] { return pan.x; }, [&](float value) { pan.x = value; });
	ATSettingsValueExchange::Float(write, key, "Display: Pan Y Offset", [&] { return pan.y; }, [&](float value) { pan.y = value; });
	host.mpSetPanOffset(pan);

	ATSettingsValueExchange::Bool(write, key, "View: Auto-hide menu", host.mpGetMenuAutoHide, host.mpSetMenuAutoHide);
	ATSettingsValueExchange::Bool(write, key, "View: Show FPS", host.mpGetShowFPS, host.mpSetShowFPS);
	ATSettingsValueExchange::Bool(write, key, "View: Vertical sync",
		[&] { return gtia.IsVsyncEnabled(); }, [&](bool enabled) { gtia.SetVsyncEnabled(enabled); });

	if (write) {
		const VDStringA name = host.mpGetAltOutputName();
		key.setString("View: Alt output name", name.c_str());
	} else {
		VDStringA name;
		key.getString("View: Alt output name", name);
		host.mpSetAltOutputName(name.c_str());
	}
	ATSettingsValueExchange::Bool(write, key, "View: 80-column view enabled", host.mpGetAltViewEnabled, host.mpSetAltViewEnabled);
	ATSettingsValueExchange::Bool(write, key, "View: 80-column view autoswitching enabled",
		host.mpGetAltViewAutoswitchingEnabled, host.mpSetAltViewAutoswitchingEnabled);

	ATSettingsValueExchange::Enum<ATArtifactMode>(write, key, "GTIA: Artifacting mode", ATArtifactMode::Count,
		[&] { return gtia.GetArtifactingMode(); }, [&](ATArtifactMode mode) { gtia.SetArtifactingMode(mode); });
	ATSettingsValueExchange::Int32(write, key, "GTIA: PAL phase",
		[&] { return gtia.GetPALPhase(); }, [&](sint32 value) { gtia.SetPALPhase(value); });
	ATSettingsValueExchange::Enum<ATGTIAEmulator::OverscanMode>(write, key, "GTIA: Overscan mode", ATGTIAEmulator::kOverscanCount,
		[&] { return gtia.GetOverscanMode(); }, [&](ATGTIAEmulator::OverscanMode mode) { gtia.SetOverscanMode(mode); });
	ATSettingsValueExchange::Enum<ATGTIAEmulator::VerticalOverscanMode>(write, key, "GTIA: Vertical overscan mode", ATGTIAEmulator::kVerticalOverscanCount,
		[&] { return gtia.GetVerticalOverscanMode(); }, [&](ATGTIAEmulator::VerticalOverscanMode mode) { gtia.SetVerticalOverscanMode(mode); });
	ATSettingsValueExchange::Bool(write, key, "GTIA: PAL extended height",
		[&] { return gtia.IsOverscanPALExtended(); }, [&](bool enabled) { gtia.SetOverscanPALExtended(enabled); });
	ATSettingsValueExchange::Bool(write, key, "GTIA: Frame blending",
		[&] { return gtia.IsBlendModeEnabled(); }, [&](bool enabled) { gtia.SetBlendModeEnabled(enabled); });
	ATSettingsValueExchange::Bool(write, key, "GTIA: Linear frame blending",
		[&] { return gtia.IsLinearBlendEnabled(); }, [&](bool enabled) { gtia.SetLinearBlendEnabled(enabled); });
	ATSettingsValueExchange::Bool(write, key, "GTIA: Mono persistence blending",
		[&] { return gtia.IsBlendMonoPersistenceEnabled(); }, [&](bool enabled) { gtia.SetBlendMonoPersistenceEnabled(enabled); });
	ATSettingsValueExchange::Bool(write, key, "GTIA: Interlace",
		[&] { return gtia.IsInterlaceEnabled(); }, [&](bool enabled) { gtia.SetInterlaceEnabled(enabled); });
	ATSettingsValueExchange::Enum<ATVideoDeinterlaceMode>(write, key, "GTIA: Deinterlacing mode",
		[&] { return gtia.GetDeinterlaceMode(); }, [&](ATVideoDeinterlaceMode mode) { gtia.SetDeinterlaceMode(mode); });
	ATSettingsValueExchange::Bool(write, key, "GTIA: Scanlines",
		[&] { return gtia.AreScanlinesEnabled(); }, [&](bool enabled) { gtia.SetScanlinesEnabled(enabled); });
	ATSettingsValueExchange::Enum<ATMonitorMode>(write, key, "GTIA: Monitor mode", ATMonitorMode::Count,
		[&] { return gtia.GetMonitorMode(); }, [&](ATMonitorMode mode) { gtia.SetMonitorMode(mode); });

	if (write) {
		key.setBool("Disk: Sector counter enabled", simulator.IsDiskSectorCounterEnabled());

		const ATArtifactingParams& params = gtia.GetArtifactingParams();
		key.setInt("Scanline intensity", (int)(0.5f + params.mScanlineIntensity * 100.0f));
		key.setBool("ScreenFX: Bloom enable", params.mbEnableBloom);
		key.setBool("ScreenFX: Bloom scanline compensation", params.mbBloomScanlineCompensation);
		key.setInt("ScreenFX: Bloom V2.1 radius", (int)(0.5f + params.mBloomRadius * 1000.0f));
		key.setInt("ScreenFX: Bloom V2 direct intensity", (int)(0.5f + params.mBloomDirectIntensity * 100.0f));
		key.setInt("ScreenFX: Bloom V2 indirect intensity", (int)(0.5f + params.mBloomIndirectIntensity * 100.0f));
		key.setInt("ScreenFX: Distortion X View Angle", (int)(0.5f + params.mDistortionViewAngleX));
		key.setInt("ScreenFX: Distortion Y Ratio", (int)(0.5f + params.mDistortionYRatio * 100.0f));
		key.setBool("ScreenFX: Enable HDR", params.mbEnableHDR);

		VDStringA value;
		value.sprintf("%g", params.mSDRIntensity);
		key.setString("ScreenFX: SDR intensity", value.c_str());
		value.sprintf("%g", params.mHDRIntensity);
		key.setString("ScreenFX: HDR intensity", value.c_str());
		key.setBool("ScreenFX: Use system SDR intensity", params.mbUseSystemSDR);
		key.setBool("ScreenFX: Use system SDR intensity as HDR", params.mbUseSystemSDRAsHDR);

		const VDDScreenMaskParams& mask = gtia.GetScreenMaskParams();
		key.setString("ScreenFX: Screen mask type", ATEnumToString(mask.mType));
		value.sprintf("%g", mask.mSourcePixelsPerDot);
		key.setString("ScreenFX: Screen mask ccs per dot", value.c_str());
		value.sprintf("%g", mask.mOpenness);
		key.setString("ScreenFX: Screen mask openness", value.c_str());
		key.setBool("ScreenFX: Screen mask intensity compensation", mask.mbScreenMaskIntensityCompensation);
	} else {
		simulator.SetDiskSectorCounterEnabled(key.getBool("Disk: Sector counter enabled", simulator.IsDiskSectorCounterEnabled()));
		host.mpResizeDisplay();

		ATArtifactingParams params = ATArtifactingParams::GetDefault();
		const int scanlineIntensity = key.getInt("Scanline intensity", -1);
		if (scanlineIntensity >= 0 && scanlineIntensity <= 100)
			params.mScanlineIntensity = (float)scanlineIntensity / 100.0f;

		params.mbEnableBloom = key.getBool("ScreenFX: Bloom enable", params.mbEnableBloom);
		params.mbBloomScanlineCompensation = key.getBool("ScreenFX: Bloom scanline compensation", params.mbBloomScanlineCompensation);
		const int bloomRadius = key.getInt("ScreenFX: Bloom V2.1 radius", -1);
		if (bloomRadius >= 1 && bloomRadius < 10000)
			params.mBloomRadius = (float)bloomRadius / 1000.0f;
		const int bloomDirect = key.getInt("ScreenFX: Bloom V2 direct intensity", -1);
		if (bloomDirect >= 0 && bloomDirect <= 200)
			params.mBloomDirectIntensity = (float)bloomDirect / 100.0f;
		const int bloomIndirect = key.getInt("ScreenFX: Bloom V2 indirect intensity", -1);
		if (bloomIndirect >= 0 && bloomIndirect <= 200)
			params.mBloomIndirectIntensity = (float)bloomIndirect / 100.0f;
		const int distortionX = key.getInt("ScreenFX: Distortion X View Angle", -1);
		if (distortionX >= 0 && distortionX <= 180)
			params.mDistortionViewAngleX = (float)distortionX;
		const int distortionY = key.getInt("ScreenFX: Distortion Y Ratio", -1);
		if (distortionY >= 0 && distortionY <= 100)
			params.mDistortionYRatio = (float)distortionY / 100.0f;
		params.mbEnableHDR = key.getBool("ScreenFX: Enable HDR", params.mbEnableHDR);

		VDStringA value;
		if (key.getString("ScreenFX: SDR intensity", value))
			params.mSDRIntensity = std::clamp(ParseFloatString(value), 1.0f, 10000.0f);
		if (key.getString("ScreenFX: HDR intensity", value))
			params.mHDRIntensity = std::clamp(ParseFloatString(value), 1.0f, 10000.0f);
		params.mbUseSystemSDR = key.getBool("ScreenFX: Use system SDR intensity", false);
		params.mbUseSystemSDRAsHDR = key.getBool("ScreenFX: Use system SDR intensity as HDR", false);
		gtia.SetArtifactingParams(params);

		VDDScreenMaskParams mask = ATGTIAEmulator::GetDefaultScreenMaskParams();
		key.getString("ScreenFX: Screen mask type", value);
		mask.mType = ATParseEnum<VDDScreenMaskType>(value).mValue;
		if (key.getString("ScreenFX: Screen mask ccs per dot", value))
			mask.mSourcePixelsPerDot = std::clamp(ParseFloatString(value), 0.01f, 10.0f);
		if (key.getString("ScreenFX: Screen mask openness", value))
			mask.mOpenness = std::clamp(ParseFloatString(value), 0.25f, 1.0f);
		mask.mbScreenMaskIntensityCompensation = key.getBool("ScreenFX: Screen mask intensity compensation", mask.mbScreenMaskIntensityCompensation);
		gtia.SetScreenMaskParams(mask);
	}
}
