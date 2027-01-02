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

#include <keyboardlayout.h>
#include <algorithm>

namespace {

enum : uint32 {
	kVK_BACK = 0x08,
	kVK_CANCEL = 0x03,
	kVK_CAPITAL = 0x14,
	kVK_DELETE = 0x2E,
	kVK_DOWN = 0x28,
	kVK_END = 0x23,
	kVK_ESCAPE = 0x1B,
	kVK_F1 = 0x70,
	kVK_F2 = 0x71,
	kVK_F3 = 0x72,
	kVK_F4 = 0x73,
	kVK_F5 = 0x74,
	kVK_F6 = 0x75,
	kVK_F7 = 0x76,
	kVK_F8 = 0x77,
	kVK_F9 = 0x78,
	kVK_F10 = 0x79,
	kVK_F11 = 0x7A,
	kVK_F12 = 0x7B,
	kVK_HOME = 0x24,
	kVK_INSERT = 0x2D,
	kVK_LEFT = 0x25,
	kVK_NEXT = 0x22,
	kVK_OEM_1 = 0xBA,
	kVK_OEM_2 = 0xBF,
	kVK_OEM_4 = 0xDB,
	kVK_OEM_5 = 0xDC,
	kVK_OEM_6 = 0xDD,
	kVK_OEM_7 = 0xDE,
	kVK_OEM_COMMA = 0xBC,
	kVK_OEM_MINUS = 0xBD,
	kVK_OEM_PERIOD = 0xBE,
	kVK_OEM_PLUS = 0xBB,
	kVK_PAUSE = 0x13,
	kVK_PRIOR = 0x21,
	kVK_RETURN = 0x0D,
	kVK_RIGHT = 0x27,
	kVK_SPACE = 0x20,
	kVK_TAB = 0x09,
	kVK_UP = 0x26
};

enum : uint32 {
	kShift = kATUIKeyboardMappingModifier_Shift,
	kCtrl = kATUIKeyboardMappingModifier_Ctrl,
	kAlt = kATUIKeyboardMappingModifier_Alt,
	kExtended = kATUIKeyboardMappingModifier_Extended
};

#define VKEYMAP(vkey, mods, sc) (((vkey) << 9) + (mods) + (sc))

#define VKEYMAP_CSALL(vkey, sc) \
	VKEYMAP((vkey), 0, (sc)), \
	VKEYMAP((vkey), kShift, (sc) + 0x40), \
	VKEYMAP((vkey), kCtrl, (sc) + 0x80), \
	VKEYMAP((vkey), kCtrl + kShift, (sc) + 0xC0)

#define VKEYMAP_CSXOR(vkey, sc) \
	VKEYMAP((vkey), 0, (sc)), \
	VKEYMAP((vkey), kShift, (sc) + 0x40), \
	VKEYMAP((vkey), kCtrl, (sc) + 0x80)

#define VKEYMAP_C(vkey, sc) \
	VKEYMAP((vkey), kCtrl, (sc) + 0x80)

#define VKEYMAP_C_SALL(vkey, sc) \
	VKEYMAP((vkey), kCtrl, (sc) + 0x80), \
	VKEYMAP((vkey), kCtrl + kShift, (sc) + 0xC0)

static const uint32 g_ATDefaultVKeyMap[]={
	VKEYMAP_CSALL(kVK_TAB,		0x2C),	// Tab
	VKEYMAP_CSALL(kVK_BACK,		0x34),	// Backspace
	VKEYMAP_CSALL(kVK_RETURN,	0x0C),	// Enter
	VKEYMAP(kVK_RETURN, kExtended, 0x0C),	// keypad Enter
	VKEYMAP(kVK_RETURN, kExtended + kShift, 0x4C),	// keypad Enter
	VKEYMAP(kVK_RETURN, kExtended + kCtrl, 0x8C),	// keypad Enter
	VKEYMAP(kVK_RETURN, kExtended + kCtrl + kShift, 0xCC),	// keypad Enter
	VKEYMAP_CSALL(kVK_ESCAPE,	0x1C),	// Esc
	VKEYMAP_CSALL(kVK_END,		0x27),	// Fuji
	VKEYMAP_CSXOR(kVK_F6,		0x11),	// Help
	VKEYMAP(kVK_OEM_1, kCtrl,	0x82),	// ;:
	//VKEYMAP(kVK_OEM_1, kCtrl + kShift, 0xC2),	// ;:
	VKEYMAP(kVK_OEM_PLUS, kCtrl,			0x86),	// +
	//VKEYMAP(kVK_OEM_PLUS, kCtrl + kShift,0xC6),	// +
	VKEYMAP(kVK_OEM_4, kCtrl,			0xE0),	// [{
	VKEYMAP(kVK_OEM_4, kCtrl + kShift,	0xE0),	// [{
	VKEYMAP(kVK_OEM_5, kCtrl,			0x9C),	// Ctrl+\| -> Ctrl+Esc
	VKEYMAP(kVK_OEM_5, kCtrl + kShift,	0xDC),	// Ctrl+Shift+\| -> Ctrl+Shift+Esc
	VKEYMAP(kVK_OEM_6, kCtrl,			0xE2),	// ]}
	VKEYMAP(kVK_OEM_6, kCtrl + kShift,	0xE2),	// ]}
	VKEYMAP(kVK_OEM_COMMA, kCtrl,		0xA0),	// Ctrl+,
	VKEYMAP(kVK_OEM_PERIOD, kCtrl,		0xA2),	// Ctrl+,
	VKEYMAP(kVK_OEM_2, kCtrl,			0xA6),	// Ctrl+/
	VKEYMAP(kVK_OEM_2, kCtrl + kShift,	0xE6),	// Ctrl+?
	VKEYMAP(kVK_HOME,	0,				0x76),	// Home -> Shift+< (Clear)
	VKEYMAP(kVK_HOME,	kShift,			0x76),	// Shift+Home -> Shift+< (Clear)
	VKEYMAP(kVK_HOME,	kCtrl,			0xB6),	// Ctrl+Home -> Shift+< (Clear)
	VKEYMAP(kVK_HOME,	kCtrl + kShift,	0xF6),	// Ctrl+Shift+Home -> Shift+< (Clear)
	VKEYMAP(kVK_DELETE,	0,				0xB4),	// Delete -> Ctrl+Backspace
	VKEYMAP(kVK_DELETE,	kShift,			0x74),	// Shift+Delete -> Shift+Backspace
	VKEYMAP(kVK_DELETE,	kCtrl,			0xF4),	// Shift+Delete -> Ctrl+Shift+Backspace
	VKEYMAP(kVK_DELETE,	kCtrl + kShift,	0xF4),	// Ctrl+Shift+Delete -> Ctrl+Shift+Backspace
	VKEYMAP(kVK_INSERT,	0,				0xB7),	// Insert -> Ctrl+>
	VKEYMAP(kVK_INSERT,	kShift,			0x77),	// Shift+Insert -> Shift+> (Insert)
	VKEYMAP(kVK_INSERT,	kCtrl,			0xF7),	// Shift+Insert -> Ctrl+Shift+>
	VKEYMAP(kVK_INSERT,	kCtrl + kShift,	0xF7),	// Ctrl+Shift+Insert -> Ctrl+Shift+>
	VKEYMAP(kVK_SPACE,	kShift,			0x61),	// Shift+Space
	VKEYMAP(kVK_SPACE,	kCtrl,			0xA1),	// Ctrl+Space
	VKEYMAP(kVK_SPACE,	kCtrl + kShift,	0xE1),	// Ctrl+Shift+Space

	VKEYMAP_C_SALL('A', 0x3F),
	VKEYMAP_C     ('B', 0x15),
	VKEYMAP_C     ('C', 0x12),
	VKEYMAP_C_SALL('D', 0x3A),
	VKEYMAP_C_SALL('E', 0x2A),
	VKEYMAP_C_SALL('F', 0x38),
	VKEYMAP_C_SALL('G', 0x3D),
	VKEYMAP_C_SALL('H', 0x39),
	VKEYMAP_C_SALL('I', 0x0D),
	VKEYMAP_C     ('J', 0x01),
	VKEYMAP_C     ('K', 0x05),
	VKEYMAP_C     ('L', 0x00),
	VKEYMAP_C_SALL('M', 0x25),
	VKEYMAP_C_SALL('N', 0x23),
	VKEYMAP_C_SALL('O', 0x08),
	VKEYMAP_C_SALL('P', 0x0A),
	VKEYMAP_C_SALL('Q', 0x2F),
	VKEYMAP_C_SALL('R', 0x28),
	VKEYMAP_C_SALL('S', 0x3E),
	VKEYMAP_C_SALL('T', 0x2D),
	VKEYMAP_C_SALL('U', 0x0B),
	VKEYMAP_C     ('V', 0x10),
	VKEYMAP_C_SALL('W', 0x2E),
	VKEYMAP_C     ('X', 0x16),
	VKEYMAP_C_SALL('Y', 0x2B),
	VKEYMAP_C     ('Z', 0x17),
	VKEYMAP_C_SALL('0', 0x32),
	VKEYMAP_C_SALL('1', 0x1F),
	VKEYMAP_C_SALL('2', 0x1E),
	VKEYMAP_C_SALL('3', 0x1A),
	VKEYMAP_C_SALL('4', 0x18),
	VKEYMAP_C_SALL('5', 0x1D),
	VKEYMAP_C_SALL('6', 0x1B),
	VKEYMAP_C_SALL('7', 0x33),
	VKEYMAP_C_SALL('8', 0x35),
	VKEYMAP_C_SALL('9', 0x30),

	VKEYMAP_CSALL(kVK_CAPITAL, 0x3C),

	VKEYMAP('0',	kCtrl + kShift + kAlt,	0xF2),	// Ctrl+Shift+Alt+0 (workaround for Windows 10+ stealing this key)
};

static const uint32 g_ATRawVKeyMap[]={
	VKEYMAP_CSXOR('L', 0x00),
	VKEYMAP_CSXOR('J', 0x01),
	VKEYMAP_CSXOR(kVK_OEM_1, 0x02),	// ;:
	VKEYMAP_CSXOR('K', 0x05),
	VKEYMAP_CSXOR(kVK_OEM_7, 0x06),	// '"
	VKEYMAP_CSXOR(kVK_OEM_5, 0x07),	// \|
	VKEYMAP_CSALL('O', 0x08),
	VKEYMAP_CSALL('P', 0x0A),
	VKEYMAP_CSALL('U', 0x0B),
	VKEYMAP_CSALL(kVK_RETURN, 0x0C),	// Enter
	VKEYMAP(kVK_RETURN, kExtended, 0x0C),	// keypad Enter
	VKEYMAP(kVK_RETURN, kExtended + kShift, 0x4C),	// keypad Enter
	VKEYMAP(kVK_RETURN, kExtended + kCtrl, 0x8C),	// keypad Enter
	VKEYMAP(kVK_RETURN, kExtended + kCtrl + kShift, 0xCC),	// keypad Enter
	VKEYMAP_CSALL('I', 0x0D),
	VKEYMAP_CSALL(kVK_OEM_4, 0x0E),	// [{
	VKEYMAP_CSALL(kVK_OEM_6, 0x0F),	// ]}

	VKEYMAP_CSXOR('V', 0x10),
	VKEYMAP_CSXOR(kVK_F6, 0x11),	// Help
	VKEYMAP_CSXOR('C', 0x12),
	VKEYMAP_CSXOR('B', 0x15),
	VKEYMAP_CSXOR('X', 0x16),
	VKEYMAP_CSXOR('Z', 0x17),
	VKEYMAP_CSALL('4', 0x18),
	VKEYMAP_CSALL('3', 0x1A),
	VKEYMAP_CSALL('6', 0x1B),
	VKEYMAP_CSALL(kVK_ESCAPE, 0x1C),	// Esc
	VKEYMAP_CSALL('5', 0x1D),
	VKEYMAP_CSALL('2', 0x1E),
	VKEYMAP_CSALL('1', 0x1F),

	VKEYMAP_CSALL(kVK_OEM_COMMA, 0x20),	// ,<
	VKEYMAP_CSALL(kVK_SPACE,		0x21),	// Space
	VKEYMAP_CSALL(kVK_OEM_PERIOD, 0x22),	// .>
	VKEYMAP_CSALL('N', 0x23),
	VKEYMAP_CSALL('M', 0x25),
	VKEYMAP_CSALL(kVK_OEM_2, 0x26),	// /?
	VKEYMAP_CSALL(kVK_END, 0x27),	// Fuji
	VKEYMAP_CSALL('R', 0x28),
	VKEYMAP_CSALL('E', 0x2A),
	VKEYMAP_CSALL('Y', 0x2B),
	VKEYMAP_CSALL(kVK_TAB, 0x2C),	// Tab
	VKEYMAP_CSALL('T', 0x2D),
	VKEYMAP_CSALL('W', 0x2E),
	VKEYMAP_CSALL('Q', 0x2F),

	VKEYMAP_CSALL('9', 0x30),
	VKEYMAP_CSALL('0', 0x32),
	VKEYMAP_CSALL('7', 0x33),
	VKEYMAP_CSALL(kVK_BACK, 0x34),	// Backspace
	VKEYMAP_CSALL('8', 0x35),
	VKEYMAP_CSALL(kVK_OEM_MINUS, 0x36),	// -_
	VKEYMAP_CSALL(kVK_OEM_PLUS, 0x37),	// +=
	VKEYMAP_CSALL('F', 0x38),
	VKEYMAP_CSALL('H', 0x39),
	VKEYMAP_CSALL('D', 0x3A),
	VKEYMAP_CSALL(kVK_CAPITAL, 0x3C),
	VKEYMAP_CSALL('G', 0x3D),
	VKEYMAP_CSALL('S', 0x3E),
	VKEYMAP_CSALL('A', 0x3F),

	VKEYMAP('0',	kCtrl + kShift + kAlt,	0xF2),	// Ctrl+Shift+Alt+0 (workaround for Windows 10+ stealing this key)
};

static const uint32 g_ATDefaultVKeyMapCommonSSO[]={
	VKEYMAP(kVK_F2, 0, kATUIKeyScanCode_Start),
	VKEYMAP(kVK_F2, kShift, kATUIKeyScanCode_Start),
	VKEYMAP(kVK_F2, kCtrl, kATUIKeyScanCode_Start),
	VKEYMAP(kVK_F2, kCtrl + kShift, kATUIKeyScanCode_Start),
	VKEYMAP(kVK_F3, 0, kATUIKeyScanCode_Select),
	VKEYMAP(kVK_F3, kShift, kATUIKeyScanCode_Select),
	VKEYMAP(kVK_F3, kCtrl, kATUIKeyScanCode_Select),
	VKEYMAP(kVK_F3, kCtrl + kShift, kATUIKeyScanCode_Select),
	VKEYMAP(kVK_F4, 0, kATUIKeyScanCode_Option),
	VKEYMAP(kVK_F4, kShift, kATUIKeyScanCode_Option),
	VKEYMAP(kVK_F4, kCtrl, kATUIKeyScanCode_Option),
	VKEYMAP(kVK_F4, kCtrl + kShift, kATUIKeyScanCode_Option),
};

static const uint32 g_ATDefaultVKeyMapCommonBreak[]={
	VKEYMAP(kVK_F7, 0, kATUIKeyScanCode_Break),
	VKEYMAP(kVK_F7, kShift, kATUIKeyScanCode_Break),
	VKEYMAP(kVK_F7, kCtrl, kATUIKeyScanCode_Break),
	VKEYMAP(kVK_F7, kCtrl + kShift, kATUIKeyScanCode_Break),
	VKEYMAP(kVK_PAUSE, 0, kATUIKeyScanCode_Break),
	VKEYMAP(kVK_PAUSE, kShift, kATUIKeyScanCode_Break),
	VKEYMAP(kVK_PAUSE, kCtrl, kATUIKeyScanCode_Break),
	VKEYMAP(kVK_PAUSE, kCtrl + kShift, kATUIKeyScanCode_Break),
	VKEYMAP(kVK_CANCEL, 0, kATUIKeyScanCode_Break),
	VKEYMAP(kVK_CANCEL, kShift, kATUIKeyScanCode_Break),
	VKEYMAP(kVK_CANCEL, kCtrl, kATUIKeyScanCode_Break),
	VKEYMAP(kVK_CANCEL, kCtrl + kShift, kATUIKeyScanCode_Break),
};

static const uint32 g_ATDefaultVKeyMapFKey[]={
	VKEYMAP_CSXOR(kVK_F1, 0x03),
	VKEYMAP_CSXOR(kVK_F2, 0x04),
	VKEYMAP_CSXOR(kVK_F3, 0x13),
	VKEYMAP_CSXOR(kVK_F4, 0x14),
};

#undef VKEYMAP
#undef VKEYMAP_CSALL
#undef VKEYMAP_CSXOR
#undef VKEYMAP_C
#undef VKEYMAP_C_SALL



void RegisterMappings(vdfastvector<uint32>& dst, const uint32 *mappings, size_t count) {
	for(size_t i = 0; i < count; ++i) {
		uint32 mapping = mappings[i];

		// Force the extended flag for keys that need it.
		switch((mapping >> 9) & 0xFFFF) {
			case kVK_INSERT:
			case kVK_DELETE:
			case kVK_HOME:
			case kVK_END:
			case kVK_NEXT:
			case kVK_PRIOR:
			case kVK_LEFT:
			case kVK_RIGHT:
			case kVK_UP:
			case kVK_DOWN:
				mapping |= kExtended;
				break;
		}

		dst.push_back(mapping);
	}
}

}

ATUIKeyboardOptions ATGetDefaultKeyboardOptions() {
	ATUIKeyboardOptions options {};
	options.mbRawKeys = true;
	options.mbAllowInputMapModifierOverlap = true;
	return options;
}

bool ATIsValidKeyboardOptions(const ATUIKeyboardOptions& options) {
	return options.mArrowKeyMode >= ATUIKeyboardOptions::kAKM_InvertCtrl
		&& options.mArrowKeyMode < ATUIKeyboardOptions::kAKMCount
		&& options.mLayoutMode >= ATUIKeyboardOptions::kLM_Natural
		&& options.mLayoutMode < ATUIKeyboardOptions::kLMCount;
}

bool ATIsValidScanCode(uint32 c) {
	if(c >= 0x100)
		return c <= kATUIKeyScanCodeLast;

	switch(c & 0x3F) {
		case 0x09:
		case 0x19:
		case 0x24:
		case 0x29:
		case 0x31:
		case 0x3B:
			return false;

		default:
			return true;
	}
}

void ATUIGetDefaultKeyMap(const ATUIKeyboardOptions& options, vdfastvector<uint32>& mappings) {
	mappings.clear();
	if(!ATIsValidKeyboardOptions(options) || options.mLayoutMode == ATUIKeyboardOptions::kLM_Custom)
		return;

	if(options.mLayoutMode == ATUIKeyboardOptions::kLM_Raw) {
		RegisterMappings(mappings, g_ATRawVKeyMap, vdcountof(g_ATRawVKeyMap));
	} else {
		RegisterMappings(mappings, g_ATDefaultVKeyMap, vdcountof(g_ATDefaultVKeyMap));
	}

	RegisterMappings(mappings, g_ATDefaultVKeyMapCommonBreak, vdcountof(g_ATDefaultVKeyMapCommonBreak));
	if(options.mbEnableFunctionKeys)
		RegisterMappings(mappings, g_ATDefaultVKeyMapFKey, vdcountof(g_ATDefaultVKeyMapFKey));
	else
		RegisterMappings(mappings, g_ATDefaultVKeyMapCommonSSO, vdcountof(g_ATDefaultVKeyMapCommonSSO));

	static const uint8 kArrowVKs[4] = { kVK_UP, kVK_DOWN, kVK_LEFT, kVK_RIGHT };
	static const uint8 kArrowKCs[4] = { 0x0E, 0x0F, 0x06, 0x07 };
	static const uint8 kCtrlShiftMasks[][4] = {
		{ 0x80, 0xC0, 0x00, 0x40 },
		{ 0x80, 0x40, 0x80, 0xC0 },
		{ 0x00, 0x40, 0x80, 0xC0 }
	};
	static_assert(vdcountof(kCtrlShiftMasks) == ATUIKeyboardOptions::kAKMCount);
	const uint8 *const ctrlShiftMasks = kCtrlShiftMasks[options.mArrowKeyMode];

	for(int i = 0; i < 4; ++i) {
		for(int j = 0; j < 4; ++j) {
			const uint8 scanCode = kArrowKCs[i] | ctrlShiftMasks[j];
			const uint32 modifiers = (j << 25) + kATUIKeyboardMappingModifier_Extended;
			mappings.push_back(ATUIPackKeyboardMapping(scanCode, kArrowVKs[i], modifiers));
			mappings.push_back(ATUIPackKeyboardMapping(scanCode, kArrowVKs[i], modifiers + kATUIKeyboardMappingModifier_Alt));
		}
	}

	for(const auto& mapping : ATUIGetDefaultCharacterMappings())
		mappings.push_back((uint32(mapping.character) << 9) + mapping.scanCode + kATUIKeyboardMappingModifier_Cooked);

	mappings.erase(
		std::remove_if(
			mappings.begin(), mappings.end(),
			[](uint32 mapping) { return !ATIsValidScanCode((uint8)mapping); }),
		mappings.end());
	std::sort(mappings.begin(), mappings.end());
}

void ATKeyboardLayout::Rebuild(const ATUIKeyboardOptions& options) {
	if(!ATIsValidKeyboardOptions(options))
		return;

	if(options.mLayoutMode == ATUIKeyboardOptions::kLM_Custom) {
		mbCustomMapEnabled = true;
	} else {
		ATUIGetDefaultKeyMap(options, mDefaultMap);
		mbCustomMapEnabled = false;
	}
}

bool ATKeyboardLayout::SetCustomMap(const uint32 *mappings, size_t count) {
	if(count && !mappings)
		return false;

	if(!count)
		mCustomMap.clear();
	else
		mCustomMap.assign(mappings, mappings + count);

	std::sort(mCustomMap.begin(), mCustomMap.end());
	return true;
}

void ATKeyboardLayout::GetCustomMap(vdfastvector<uint32>& mappings) const {
	mappings = mCustomMap;
}

const vdfastvector<uint32>& ATKeyboardLayout::GetCurrentMap() const {
	return mbCustomMapEnabled ? mCustomMap : mDefaultMap;
}

bool ATKeyboardLayout::GetScanCodeForKeyInput(uint32 keyInputCode, uint32& scanCode) const {
	const auto& keyMap = GetCurrentMap();
	auto it = std::lower_bound(keyMap.begin(), keyMap.end(), keyInputCode);
	if(it == keyMap.end() || (*it & 0xFFFFFE00) != keyInputCode)
		return false;

	scanCode = *it & 0x1FF;
	return true;
}

bool ATKeyboardLayout::GetScanCodeForVirtualKey(uint32 virtualKey, bool alt, bool ctrl, bool shift, bool extended, uint32& scanCode) const {
	if(virtualKey >= 0x10000)
		return false;

	uint32 keyInputCode = virtualKey << 9;
	if(alt)
		keyInputCode += kAlt;
	if(ctrl)
		keyInputCode += kCtrl;
	if(shift)
		keyInputCode += kShift;
	if(extended)
		keyInputCode += kExtended;

	return GetScanCodeForKeyInput(keyInputCode, scanCode);
}

bool ATKeyboardLayout::GetScanCodeForCharacter32(uint32 character, uint32& scanCode) const {
	if(character >= 0x10000)
		return false;

	const uint32 keyInputCode = ATUIPackKeyboardMapping(0, character, kATUIKeyboardMappingModifier_Cooked);
	return GetScanCodeForKeyInput(keyInputCode, scanCode);
}
