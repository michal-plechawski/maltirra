//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2010 Avery Lee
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

#ifndef f_AT_KEYBOARDLAYOUT_H
#define f_AT_KEYBOARDLAYOUT_H

#include <keyboardoptions.h>
#include <keyboardmap.h>
#include <vd2/system/vdstl.h>
#include <cstddef>

// Packed profile mapping format: modifier bits 31..25, key/character bits 24..9,
// and the Atari scan code in bits 8..0.
enum ATUIKeyboardMappingModifier : uint32 {
	kATUIKeyboardMappingModifier_Shift = 0x02000000,
	kATUIKeyboardMappingModifier_Ctrl = 0x04000000,
	kATUIKeyboardMappingModifier_Alt = 0x08000000,
	kATUIKeyboardMappingModifier_Extended = 0x10000000,
	kATUIKeyboardMappingModifier_Cooked = 0x20000000
};

inline uint32 ATUIPackKeyboardMapping(uint32 scancode, uint32 vk, uint32 modifiers) {
	return scancode + (vk << 9) + modifiers;
}

ATUIKeyboardOptions ATGetDefaultKeyboardOptions();
bool ATIsValidKeyboardOptions(const ATUIKeyboardOptions& options);
void ATUIGetDefaultKeyMap(const ATUIKeyboardOptions& options, vdfastvector<uint32>& mappings);
bool ATIsValidScanCode(uint32 scanCode);

class ATKeyboardLayout {
public:
	void Rebuild(const ATUIKeyboardOptions& options);
	bool SetCustomMap(const uint32 *mappings, size_t count);
	void GetCustomMap(vdfastvector<uint32>& mappings) const;
	const vdfastvector<uint32>& GetCurrentMap() const;
	bool GetScanCodeForKeyInput(uint32 keyInputCode, uint32& scanCode) const;
	bool GetScanCodeForVirtualKey(uint32 virtualKey, bool alt, bool ctrl, bool shift, bool extended, uint32& scanCode) const;
	bool GetScanCodeForCharacter32(uint32 character, uint32& scanCode) const;

private:
	vdfastvector<uint32> mDefaultMap;
	vdfastvector<uint32> mCustomMap;
	bool mbCustomMapEnabled = false;
};

#endif
