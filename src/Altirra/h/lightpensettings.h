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

#ifndef f_AT_LIGHTPENSETTINGS_H
#define f_AT_LIGHTPENSETTINGS_H

#include <lightpen.h>

class VDRegistryKey;

struct ATLightPenSettings {
	vdint2 mGunAdjust {};
	vdint2 mPenAdjust {};
	ATLightPenNoiseMode mNoiseMode = ATLightPenNoiseMode::None;
};

ATLightPenSettings ATGetLightPenSettings(const ATLightPenPort& port);
bool ATApplyLightPenSettings(ATLightPenPort& port, const ATLightPenSettings& settings);
bool ATParseLightPenSettings(const wchar_t *gunX, const wchar_t *gunY, const wchar_t *penX, const wchar_t *penY, int noiseIndex, ATLightPenSettings& out, unsigned *invalidField = nullptr);
const wchar_t *ATGetLightPenNoiseModeLabel(int index);
void ATSettingsExchangeLightPenOptions(ATLightPenPort& port, bool write, VDRegistryKey& key);

#endif
