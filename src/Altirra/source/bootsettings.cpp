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

#include <bootsettings.h>

namespace {
bool IsBootWhitespace(wchar_t c) {
	return c == L' ' || c == L'\t' || c == L'\n' || c == L'\r' || c == L'\f' || c == L'\v';
}
}

ATBootSeedEditResult ATApplyBootSeedEdit(const wchar_t *text, uint32 previousLockedSeed) {
	if (!text)
		return { false, previousLockedSeed };

	while (IsBootWhitespace(*text))
		++text;

	if (!*text)
		return { true, 0 };

	if (*text == L'+')
		++text;

	if (*text < L'0' || *text > L'9')
		return { false, previousLockedSeed };

	uint32 seed = 0;
	do {
		const uint32 digit = (uint32)(*text - L'0');
		if (seed > (0xFFFFFFFFU - digit) / 10)
			return { false, previousLockedSeed };
		seed = seed * 10 + digit;
		++text;
	} while (*text >= L'0' && *text <= L'9');

	if (*text || !seed)
		return { false, previousLockedSeed };

	return { true, seed == previousLockedSeed ? 0 : seed };
}

VDStringW ATBuildBootCurrentSeedCaption(uint32 seed) {
	VDStringW caption;
	caption.sprintf(L"Current seed: %u", (unsigned)seed);
	return caption;
}

VDStringW ATBuildBootNextSeedCaption(uint32 lockedSeed) {
	VDStringW caption;
	if (lockedSeed)
		caption.sprintf(L"Next seed: %u", (unsigned)lockedSeed);
	else
		caption = L"Next seed: Auto";
	return caption;
}
