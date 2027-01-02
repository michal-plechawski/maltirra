//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2022 Avery Lee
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

#include <lightpensettings.h>
#include <settingsvalueexchange.h>
#include <vd2/system/registry.h>
#include <limits>

namespace {
bool IsSettingsWhitespace(wchar_t c) {
	return c == L' ' || c == L'\t' || c == L'\n' || c == L'\r' || c == L'\f' || c == L'\v';
}

bool ParseSigned32(const wchar_t *text, sint32& value) {
	if (!text)
		return false;

	while (IsSettingsWhitespace(*text))
		++text;

	bool negative = false;
	if (*text == L'+' || *text == L'-') {
		negative = *text == L'-';
		++text;
	}

	if (*text < L'0' || *text > L'9')
		return false;

	const uint64 limit = negative ? 0x80000000ULL : 0x7FFFFFFFULL;
	uint64 magnitude = 0;
	do {
		const uint64 digit = (uint64)(*text - L'0');
		if (magnitude > (limit - digit) / 10)
			return false;
		magnitude = magnitude * 10 + digit;
		++text;
	} while (*text >= L'0' && *text <= L'9');

	while (IsSettingsWhitespace(*text))
		++text;
	if (*text)
		return false;

	if (negative) {
		if (magnitude == 0x80000000ULL)
			value = std::numeric_limits<sint32>::min();
		else
			value = -(sint32)magnitude;
	} else
		value = (sint32)magnitude;

	return true;
}

bool IsValidNoiseMode(ATLightPenNoiseMode mode) {
	return mode == ATLightPenNoiseMode::None || mode == ATLightPenNoiseMode::Low || mode == ATLightPenNoiseMode::High;
}
}

ATLightPenSettings ATGetLightPenSettings(const ATLightPenPort& port) {
	ATLightPenSettings settings;
	settings.mGunAdjust = port.GetAdjust(false);
	settings.mPenAdjust = port.GetAdjust(true);
	settings.mNoiseMode = port.GetNoiseMode();
	return settings;
}

bool ATApplyLightPenSettings(ATLightPenPort& port, const ATLightPenSettings& settings) {
	if (!IsValidNoiseMode(settings.mNoiseMode))
		return false;

	port.SetAdjust(false, settings.mGunAdjust);
	port.SetAdjust(true, settings.mPenAdjust);
	port.SetNoiseMode(settings.mNoiseMode);
	return true;
}

bool ATParseLightPenSettings(const wchar_t *gunX, const wchar_t *gunY, const wchar_t *penX, const wchar_t *penY, int noiseIndex, ATLightPenSettings& out, unsigned *invalidField) {
	sint32 values[4];
	const wchar_t *const texts[4] = { gunX, gunY, penX, penY };
	for (unsigned i = 0; i < 4; ++i) {
		if (!ParseSigned32(texts[i], values[i])) {
			if (invalidField)
				*invalidField = i;
			return false;
		}
	}

	if (noiseIndex < 0 || noiseIndex >= 3) {
		if (invalidField)
			*invalidField = 4;
		return false;
	}

	ATLightPenSettings parsed;
	parsed.mGunAdjust = vdint2(values[0], values[1]);
	parsed.mPenAdjust = vdint2(values[2], values[3]);
	parsed.mNoiseMode = (ATLightPenNoiseMode)noiseIndex;
	out = parsed;
	if (invalidField)
		*invalidField = 0xFFFFFFFFU;
	return true;
}

const wchar_t *ATGetLightPenNoiseModeLabel(int index) {
	static const wchar_t *const kLabels[] = {
		L"None",
		L"Low (CX-75 + 800)",
		L"High (CX-75 + XL/XE)"
	};
	return index >= 0 && index < 3 ? kLabels[index] : nullptr;
}

void ATSettingsExchangeLightPenOptions(ATLightPenPort& port, bool write, VDRegistryKey& key) {
	ATLightPenSettings settings = ATGetLightPenSettings(port);
	ATSettingsValueExchange::Int32(write, key, "Light Gun: Adjust X 2",
		[&] { return settings.mGunAdjust.x; }, [&](sint32 value) { settings.mGunAdjust.x = value; });
	ATSettingsValueExchange::Int32(write, key, "Light Gun: Adjust Y 2",
		[&] { return settings.mGunAdjust.y; }, [&](sint32 value) { settings.mGunAdjust.y = value; });
	ATSettingsValueExchange::Int32(write, key, "Light Pen: Adjust X 2",
		[&] { return settings.mPenAdjust.x; }, [&](sint32 value) { settings.mPenAdjust.x = value; });
	ATSettingsValueExchange::Int32(write, key, "Light Pen: Adjust Y 2",
		[&] { return settings.mPenAdjust.y; }, [&](sint32 value) { settings.mPenAdjust.y = value; });
	ATSettingsValueExchange::Enum<ATLightPenNoiseMode>(write, key, "Light Pen: Noise Mode",
		[&] { return settings.mNoiseMode; }, [&](ATLightPenNoiseMode value) { settings.mNoiseMode = value; });

	if (!write)
		ATApplyLightPenSettings(port, settings);
}
