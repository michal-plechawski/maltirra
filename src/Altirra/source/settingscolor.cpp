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

#include <settingscolor.h>
#include <at/atcore/enumparseimpl.h>
#include <vd2/system/bitmath.h>
#include <vd2/system/math.h>
#include <vd2/system/registry.h>
#include <gtia.h>
#include <cmath>

namespace {

float GetSettingsFloat(VDRegistryKey& key, const char *name, float defaultValue) {
	const int defaultInt = VDGetFloatAsInt(defaultValue);
	const int currentInt = key.getInt(name, defaultInt);
	const float currentValue = VDGetIntAsFloat(currentInt);
	return std::isfinite(currentValue) ? currentValue : defaultValue;
}

void LoadNamedColorParams(VDRegistryKey& key, ATNamedColorParams& colorParams) {
	colorParams.mPresetTag.clear();
	const bool presetNameValid = key.getString("Preset Tag", colorParams.mPresetTag);

	const sint32 presetIndex = colorParams.mPresetTag.empty() ? -1 : ATGetColorPresetIndexByTag(colorParams.mPresetTag.c_str());

	if (presetIndex >= 0) {
		static_cast<ATColorParams&>(colorParams) = ATGetColorPresetByIndex(presetIndex);
	} else {
		const float kUnsetFloat = -1e+10f;
		const float hueStart = GetSettingsFloat(key, "Hue Start", kUnsetFloat);

		if (hueStart > kUnsetFloat) {
			colorParams.mHueStart = hueStart;
			colorParams.mHueRange = GetSettingsFloat(key, "Hue Range", colorParams.mHueRange);
			colorParams.mBrightness = GetSettingsFloat(key, "Brightness", colorParams.mBrightness);
			colorParams.mContrast = GetSettingsFloat(key, "Contrast", colorParams.mContrast);
			colorParams.mSaturation = GetSettingsFloat(key, "Saturation", colorParams.mSaturation);
			colorParams.mGammaCorrect = GetSettingsFloat(key, "Gamma Correction2", colorParams.mGammaCorrect);

			// Artifact hue is stored negated for compatibility reasons.
			colorParams.mArtifactHue = -GetSettingsFloat(key, "Artifact Hue", -colorParams.mArtifactHue);

			colorParams.mArtifactSat = GetSettingsFloat(key, "Artifact Saturation", colorParams.mArtifactSat);
			colorParams.mArtifactSharpness = GetSettingsFloat(key, "Artifact Sharpness", colorParams.mArtifactSharpness);

			colorParams.mIntensityScale = GetSettingsFloat(key, "Intensity Scale", colorParams.mIntensityScale);
			colorParams.mRedShift = GetSettingsFloat(key, "Red Shift", colorParams.mRedShift);
			colorParams.mRedScale = GetSettingsFloat(key, "Red Scale", colorParams.mRedScale);
			colorParams.mGrnShift = GetSettingsFloat(key, "Green Shift", colorParams.mGrnShift);
			colorParams.mGrnScale = GetSettingsFloat(key, "Green Scale", colorParams.mGrnScale);
			colorParams.mBluShift = GetSettingsFloat(key, "Blue Shift", colorParams.mBluShift);
			colorParams.mBluScale = GetSettingsFloat(key, "Blue Scale", colorParams.mBluScale);

			colorParams.mbUsePALQuirks = key.getBool("PAL quirks", colorParams.mbUsePALQuirks);
			colorParams.mLumaRampMode = (ATLumaRampMode)key.getEnumInt("Luma ramp mode", (int)kATLumaRampModeCount, (int)colorParams.mLumaRampMode);

			VDStringA matchingMode;
			key.getString("Color matching mode", matchingMode);
			colorParams.mColorMatchingMode = ATParseEnum<ATColorMatchingMode>(matchingMode).mValue;

			// Convert from old PAL quirks hue start values to new encoding.
			if (colorParams.mbUsePALQuirks) {
				colorParams.mHueStart += colorParams.mHueRange * (2.0f / 15.0f) - 33.0f;
				colorParams.mHueStart = roundf(colorParams.mHueStart * 1000.0f) / 1000.0f;
			}
		}

		if (!presetNameValid) {
			for(uint32 i = 0, n = ATGetColorPresetCount(); i < n; ++i) {
				if (ATGetColorPresetByIndex(i).IsSimilar(colorParams)) {
					colorParams.mPresetTag = ATGetColorPresetTagByIndex(i);
					break;
				}
			}
		}
	}
}

void SaveNamedColorParams(VDRegistryKey& key, const ATNamedColorParams& colorParams) {
	key.setString("Preset Tag", colorParams.mPresetTag.c_str());

	// Convert from new PAL quirks hue start values to old encoding.
	float encodedHueStart = colorParams.mHueStart;
	if (colorParams.mbUsePALQuirks) {
		encodedHueStart += 33.0f - colorParams.mHueRange * (2.0f / 15.0f);
		encodedHueStart = roundf(encodedHueStart * 1000.0f) / 1000.0f;
	}

	key.setInt("Hue Start", VDGetFloatAsInt(encodedHueStart));
	key.setInt("Hue Range", VDGetFloatAsInt(colorParams.mHueRange));
	key.setInt("Brightness", VDGetFloatAsInt(colorParams.mBrightness));
	key.setInt("Contrast", VDGetFloatAsInt(colorParams.mContrast));
	key.setInt("Saturation", VDGetFloatAsInt(colorParams.mSaturation));
	key.setInt("Gamma Correction2", VDGetFloatAsInt(colorParams.mGammaCorrect));

	// Artifact hue is stored negated for compatibility reasons.
	key.setInt("Artifact Hue", VDGetFloatAsInt(-colorParams.mArtifactHue));

	key.setInt("Artifact Saturation", VDGetFloatAsInt(colorParams.mArtifactSat));
	key.setInt("Artifact Sharpness", VDGetFloatAsInt(colorParams.mArtifactSharpness));

	key.setInt("Intensity Scale", VDGetFloatAsInt(colorParams.mIntensityScale));
	key.setInt("Red Shift", VDGetFloatAsInt(colorParams.mRedShift));
	key.setInt("Red Scale", VDGetFloatAsInt(colorParams.mRedScale));
	key.setInt("Green Shift", VDGetFloatAsInt(colorParams.mGrnShift));
	key.setInt("Green Scale", VDGetFloatAsInt(colorParams.mGrnScale));
	key.setInt("Blue Shift", VDGetFloatAsInt(colorParams.mBluShift));
	key.setInt("Blue Scale", VDGetFloatAsInt(colorParams.mBluScale));

	key.setBool("PAL quirks", colorParams.mbUsePALQuirks);
	key.setInt("Luma ramp mode", colorParams.mLumaRampMode);
	key.setString("Color matching mode", ATEnumToString(colorParams.mColorMatchingMode));
}

}

void ATSettingsExchangeGTIAColors(ATGTIAEmulator& gtia, bool write, VDRegistryKey& key) {
	if (write) {
		const ATColorSettings colors = gtia.GetColorSettings();

		VDRegistryKey colorsKey(key, "Colors", true);
		VDRegistryKey ntscKey(colorsKey, "NTSC");
		SaveNamedColorParams(ntscKey, colors.mNTSCParams);

		VDRegistryKey palKey(colorsKey, "PAL");
		SaveNamedColorParams(palKey, colors.mPALParams);
		colorsKey.setBool("Use separate color profiles", colors.mbUsePALParams);
	} else {
		VDRegistryKey colorsKey(key, "Colors", false);
		ATColorSettings colors = gtia.GetDefaultColorSettings();

		VDRegistryKey ntscKey(colorsKey, "NTSC", false);
		LoadNamedColorParams(ntscKey, colors.mNTSCParams);

		VDRegistryKey palKey(colorsKey, "PAL", false);
		LoadNamedColorParams(palKey, colors.mPALParams);
		colors.mbUsePALParams = colorsKey.getBool("Use separate color profiles", colors.mbUsePALParams);
		gtia.SetColorSettings(colors);
	}
}
