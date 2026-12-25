// Shared Atari keyboard mappings, derived from uikeyboard.cpp.
// Copyright (C) 2008-2025 Avery Lee. GPL v2 or later.
#include <keyboardmap.h>
#include <array>

static constexpr ATUICharacterKeyMapping kATUIDefaultCharToScanCodeMappings[] {
	{ 'l', 0x00 },
	{ 'L', 0x40 },

	{ 'j', 0x01 },
	{ 'J', 0x41 },

	{ ';', 0x02 },
	{ ':', 0x42 },

	{ 'k', 0x05 },
	{ 'K', 0x45 },

	{ '+', 0x06 },
	{ '\\', 0x46 },

	{ '*', 0x07 },
	{ '^', 0x47 },

	{ 'o', 0x08 },
	{ 'O', 0x48 },

	{ 'p', 0x0A },
	{ 'P', 0x4A },

	{ 'u', 0x0B },
	{ 'U', 0x4B },

	{ 'i', 0x0D },
	{ 'I', 0x4D },

	{ '-', 0x0E },
	{ '_', 0x4E },

	{ '=', 0x0F },
	{ '|', 0x4F },

	{ 'v', 0x10 },
	{ 'V', 0x50 },

	{ 'c', 0x12 },
	{ 'C', 0x52 },

	{ 'b', 0x15 },
	{ 'B', 0x55 },

	{ 'x', 0x16 },
	{ 'X', 0x56 },

	{ 'z', 0x17 },
	{ 'Z', 0x57 },

	{ '4', 0x18 },
	{ '$', 0x58 },

	{ '3', 0x1A },
	{ '#', 0x5A },

	{ '6', 0x1B },
	{ '&', 0x5B },

	{ '5', 0x1D },
	{ '%', 0x5D },

	{ '2', 0x1E },
	{ '"', 0x5E },

	{ '1', 0x1F },
	{ '!', 0x5F },

	{ ',', 0x20 },
	{ '[', 0x60 },

	{ ' ', 0x21 },

	{ '.', 0x22 },
	{ ']', 0x62 },

	{ 'n', 0x23 },
	{ 'N', 0x63 },

	{ 'm', 0x25 },
	{ 'M', 0x65 },

	{ '/', 0x26 },
	{ '?', 0x66 },

	{ 'r', 0x28 },
	{ 'R', 0x68 },

	{ 'e', 0x2A },
	{ 'E', 0x6A },

	{ 'y', 0x2B },
	{ 'Y', 0x6B },

	{ 't', 0x2D },
	{ 'T', 0x6D },

	{ 'w', 0x2E },
	{ 'W', 0x6E },

	{ 'q', 0x2F },
	{ 'Q', 0x6F },

	{ '9', 0x30 },
	{ '(', 0x70 },

	{ '0', 0x32 },
	{ ')', 0x72 },

	{ '7', 0x33 },
	{ '\'', 0x73 },

	{ '8', 0x35 },
	{ '@', 0x75 },

	{ '<', 0x36 },
	{ '>', 0x37 },

	{ 'f', 0x38 },
	{ 'F', 0x78 },

	{ 'h', 0x39 },
	{ 'H', 0x79 },

	{ 'd', 0x3A },
	{ 'D', 0x7A },

	{ 'g', 0x3D },
	{ 'G', 0x7D },

	{ 's', 0x3E },
	{ 'S', 0x7E },

	{ 'a', 0x3F },
	{ 'A', 0x7F },

	{ '`', 0x27 },
	{ '~', 0x67 },

	{ 0x00E1, 0xA0 },	// $00: latin small letter A with acute
	{ 0x00F9, 0xBF },	// $01: latin small letter U with grave
	{ 0x00D1, 0x95 },	// $02: latin capital letter N with tilde
	{ 0x00C9, 0x92 },	// $03: latin capital letter E with acute
	{ 0x00E7, 0xBA },	// $04: latin small letter C with cedilla
	{ 0x00F4, 0xAA },	// $05: latin small letter O with circumflex
	{ 0x00F2, 0xB8 },	// $06: latin small letter O with grave
	{ 0x00EC, 0xBD },	// $07: latin small letter I with grave
	{ 0x00A3, 0xB9 },	// $08: pound sign
	{ 0x00EF, 0x8D },	// $09: latin small letter I with diaeresis
	{ 0x00FC, 0x81 },	// $0A: latin small letter U with diaeresis
	{ 0x00E4, 0x85 },	// $0B: latin small letter A with diaeresis
	{ 0x00D6, 0x80 },	// $0C: latin capital letter O with diaeresis
	{ 0x00FA, 0xA5 },	// $0D: latin small letter U with acute
	{ 0x00F3, 0xA3 },	// $0E: latin small letter O with acute
	{ 0x00F6, 0x88 },	// $0F: latin small letter O with diaeresis
	{ 0x00DC, 0x8A },	// $10: latin capital letter U with diaeresis
	{ 0x00E2, 0xAF },	// $11: latin small letter A with circumflex
	{ 0x00FB, 0xA8 },	// $12: latin small letter U with circumflex
	{ 0x00EE, 0xBE },	// $13: latin small letter I with circumflex
	{ 0x00E9, 0xAD },	// $14: latin small letter E with acute
	{ 0x00E8, 0x8B },	// $15: latin small letter E with grave
	{ 0x00F1, 0x90 },	// $16: latin small letter N with tilde
	{ 0x00EA, 0xAE },	// $17: latin small letter E with circumflex
	{ 0x00E5, 0x96 },	// $18: latin small letter A with ring above
	{ 0x00E0, 0xAB },	// $19: latin small letter A with grave
	{ 0x00C5, 0x97 },	// $1A: latin capital letter A with ring above

	{ 0x00A1, 0xA2 },	// $60: inverted exclamation mark
	{ 0x00C4, 0x82 },	// $7B: latin capital letter A with diaeresis
};


namespace {
constexpr auto kCharToScanCode=[] {
	std::array<uint8,256> result {};
	result.fill(0xFF);
	for(const auto& entry:kATUIDefaultCharToScanCodeMappings) result[entry.character]=entry.scanCode;
	return result;
}();
}
std::span<const ATUICharacterKeyMapping> ATUIGetDefaultCharacterMappings() {
	return kATUIDefaultCharToScanCodeMappings;
}
bool ATUIGetDefaultScanCodeForCharacter(uint32 c32, uint8& ch) {
	if (c32 < 0x100) {
		const uint8 scanCode = kCharToScanCode[c32];

		if (scanCode != 0xFF) {
			ch = scanCode;
			return true;
		}
	}

	// try to map some Unicode characters as well
	switch(c32) {
		case 0x2665: ch = 0xA0; return true;	// Ctrl+,  heart
		case 0x251C: ch = 0xBF; return true;	// Ctrl+A  vertical tee right
		case 0x2595: ch = 0x95; return true;	// Ctrl+B  vertical bar right
		case 0x2518: ch = 0x92; return true;	// Ctrl+C  top-left elbow
		case 0x2524: ch = 0xBA; return true;	// Ctrl+D  vertical tee left
		case 0x2510: ch = 0xAA; return true;	// Ctrl+E  bottom-left elbow
		case 0x2571: ch = 0xB8; return true;	// Ctrl+F  forward diagonal
		case 0x2572: ch = 0xBD; return true;	// Ctrl+G  backwards diagonal
		case 0x25E2: ch = 0xB9; return true;	// Ctrl+H  lower right filled triangle
		case 0x2597: ch = 0x8D; return true;	// Ctrl+I  lower right quadrant
		case 0x25E3: ch = 0x81; return true;	// Ctrl+J  lower left filled triangle
		case 0x259D: ch = 0x85; return true;	// Ctrl+K  quadrant upper right
		case 0x2598: ch = 0x80; return true;	// Ctrl+L  quadrant upper left
		case 0x2594: ch = 0xA5; return true;	// Ctrl+M  top quarter
		case 0x2582: ch = 0xA3; return true;	// Ctrl+N  bottom quarter
		case 0x2596: ch = 0x88; return true;	// Ctrl+O  lower left quadrant

		case 0x2663: ch = 0x8A; return true;	// Ctrl+P  club
		case 0x250C: ch = 0xAF; return true;	// Ctrl+Q  lower-right elbow
		case 0x2500: ch = 0xA8; return true;	// Ctrl+R  horizontal bar
		case 0x253C: ch = 0xBE; return true;	// Ctrl+S  four-way
		case 0x2022: ch = 0xAD; return true;	// Ctrl+T  filled circle
		case 0x2584: ch = 0x8B; return true;	// Ctrl+U  lower half
		case 0x258E: ch = 0x90; return true;	// Ctrl+V  left quarter
		case 0x252C: ch = 0xAE; return true;	// Ctrl+W  horizontal tee down
		case 0x2534: ch = 0x96; return true;	// Ctrl+X  horizontal tee up
		case 0x258C: ch = 0xAB; return true;	// Ctrl+Y  left side
		case 0x2514: ch = 0x97; return true;	// Ctrl+Z  top-right elbow
		case 0x241B: ch = 0x1C; return true;	// Esc     escape
		case 0x2191: ch = 0x8E; return true;	// up arrow
		case 0x2193: ch = 0x8F; return true;	// down arrow
		case 0x2190: ch = 0x86; return true;	// left arrow
		case 0x2192: ch = 0x87; return true;	// right arrow

		case 0x2666: ch = 0x61; return true;	// Ctrl+.  black diamond suit

		case 0x2660: ch = 0x82; return true;	// Ctrl+;  spade
		case 0x21B0: ch = 0x76; return true;	// Clear   curved arrow up-left
		case 0x25C0: ch = 0x34; return true;	// Back    tall left arrow
		case 0x25B6: ch = 0x2C; return true;	// Tab     tall right arrow
	}

	return false;
}

bool ATUIGetTextScanCode(uint32 character, bool control, uint8& scanCode) {
	if(control) {
		uint32 letter=character;
		if(letter>=1 && letter<=26) letter+='a'-1;
		if(letter>='A' && letter<='Z') letter+='a'-'A';
		uint8 base;
		if(ATUIGetDefaultScanCodeForCharacter(letter,base)) {
			scanCode=uint8(base|0x80);
			return true;
		}
		return false;
	}
	switch(character) {
		case '\r': case '\n': scanCode=0x0C; return true;
		case '\t': scanCode=0x2C; return true;
		case '\b': case 0x7F: scanCode=0x34; return true;
		case 0x1B: scanCode=0x1C; return true;
	}
	return ATUIGetDefaultScanCodeForCharacter(character,scanCode);
}
const wchar_t *ATUIGetNameForKeyCode(uint32 c) {
	switch(c) {
	case kATUIKeyScanCode_Start: return L"Start";
	case kATUIKeyScanCode_Select: return L"Select";
	case kATUIKeyScanCode_Option: return L"Option";
	case kATUIKeyScanCode_Break: return L"Break";

	case 0x3F: return L"A";
	case 0x15: return L"B";
	case 0x12: return L"C";
	case 0x3A: return L"D";
	case 0x2A: return L"E";
	case 0x38: return L"F";
	case 0x3D: return L"G";
	case 0x39: return L"H";
	case 0x0D: return L"I";
	case 0x01: return L"J";
	case 0x05: return L"K";
	case 0x00: return L"L";
	case 0x25: return L"M";
	case 0x23: return L"N";
	case 0x08: return L"O";
	case 0x0A: return L"P";
	case 0x2F: return L"Q";
	case 0x28: return L"R";
	case 0x3E: return L"S";
	case 0x2D: return L"T";
	case 0x0B: return L"U";
	case 0x10: return L"V";
	case 0x2E: return L"W";
	case 0x16: return L"X";
	case 0x2B: return L"Y";
	case 0x17: return L"Z";
	case 0x1F: return L"1";
	case 0x1E: return L"2";
	case 0x1A: return L"3";
	case 0x18: return L"4";
	case 0x1D: return L"5";
	case 0x1B: return L"6";
	case 0x33: return L"7";
	case 0x35: return L"8";
	case 0x30: return L"9";
	case 0x32: return L"0";
	case 0x03: return L"F1";
	case 0x04: return L"F2";
	case 0x13: return L"F3";
	case 0x14: return L"F4";
	case 0x22: return L".";
	case 0x20: return L",";
	case 0x02: return L";";
	case 0x06: return L"+";
	case 0x07: return L"*";
	case 0x0E: return L"-";
	case 0x0F: return L"=";
	case 0x26: return L"/";
	case 0x36: return L"<";
	case 0x37: return L">";
	case 0x21: return L"Space";
	case 0x0C: return L"Enter";
	case 0x34: return L"Backspace";
	case 0x1C: return L"Esc";
	case 0x2C: return L"Tab";
	case 0x27: return L"Invert (Fuji)";
	case 0x11: return L"Help";
	case 0x3C: return L"Caps";
	case 0x7F: return L"Shift+A";
	case 0x55: return L"Shift+B";
	case 0x52: return L"Shift+C";
	case 0x7A: return L"Shift+D";
	case 0x6A: return L"Shift+E";
	case 0x78: return L"Shift+F";
	case 0x7D: return L"Shift+G";
	case 0x79: return L"Shift+H";
	case 0x4D: return L"Shift+I";
	case 0x41: return L"Shift+J";
	case 0x45: return L"Shift+K";
	case 0x40: return L"Shift+L";
	case 0x65: return L"Shift+M";
	case 0x63: return L"Shift+N";
	case 0x48: return L"Shift+O";
	case 0x4A: return L"Shift+P";
	case 0x6F: return L"Shift+Q";
	case 0x68: return L"Shift+R";
	case 0x7E: return L"Shift+S";
	case 0x6D: return L"Shift+T";
	case 0x4B: return L"Shift+U";
	case 0x50: return L"Shift+V";
	case 0x6E: return L"Shift+W";
	case 0x56: return L"Shift+X";
	case 0x6B: return L"Shift+Y";
	case 0x57: return L"Shift+Z";
	case 0x5F: return L"Shift+1 (!)";
	case 0x5E: return L"Shift+2 (\")";
	case 0x5A: return L"Shift+3 (#)";
	case 0x58: return L"Shift+4 ($)";
	case 0x5D: return L"Shift+5 (%)";
	case 0x5B: return L"Shift+6 (&)";
	case 0x73: return L"Shift+7 (')";
	case 0x75: return L"Shift+8 (@)";
	case 0x70: return L"Shift+9 (()";
	case 0x72: return L"Shift+0 ())";
	case 0x43: return L"Shift+F1";
	case 0x44: return L"Shift+F2";
	case 0x53: return L"Shift+F3";
	case 0x54: return L"Shift+F4";
	case 0x60: return L"Shift+, ([)";
	case 0x62: return L"Shift+. (])";
	case 0x42: return L"Shift+; (:)";
	case 0x46: return L"Shift++ (\\)";
	case 0x47: return L"Shift+* (^)";
	case 0x4E: return L"Shift+- (_)";
	case 0x4F: return L"Shift+= (|)";
	case 0x66: return L"Shift+/ (?)";
	case 0x76: return L"Shift+< (Clear)";
	case 0x77: return L"Shift+> (Insert Line)";
	case 0x61: return L"Shift+Space";
	case 0x4C: return L"Shift+Enter";
	case 0x74: return L"Shift+Back (Delete Line)";
	case 0x5C: return L"Shift+Esc";
	case 0x6C: return L"Shift+Tab";
	case 0x67: return L"Shift+Invert (Fuji)";
	case 0x51: return L"Shift+Help";
	case 0x7C: return L"Shift+Caps";
	case 0xBF: return L"Ctrl+A";
	case 0x95: return L"Ctrl+B";
	case 0x92: return L"Ctrl+C";
	case 0xBA: return L"Ctrl+D";
	case 0xAA: return L"Ctrl+E";
	case 0xB8: return L"Ctrl+F";
	case 0xBD: return L"Ctrl+G";
	case 0xB9: return L"Ctrl+H";
	case 0x8D: return L"Ctrl+I";
	case 0x81: return L"Ctrl+J";
	case 0x85: return L"Ctrl+K";
	case 0x80: return L"Ctrl+L";
	case 0xA5: return L"Ctrl+M";
	case 0xA3: return L"Ctrl+N";
	case 0x88: return L"Ctrl+O";
	case 0x8A: return L"Ctrl+P";
	case 0xAF: return L"Ctrl+Q";
	case 0xA8: return L"Ctrl+R";
	case 0xBE: return L"Ctrl+S";
	case 0xAD: return L"Ctrl+T";
	case 0x8B: return L"Ctrl+U";
	case 0x90: return L"Ctrl+V";
	case 0xAE: return L"Ctrl+W";
	case 0x96: return L"Ctrl+X";
	case 0xAB: return L"Ctrl+Y";
	case 0x97: return L"Ctrl+Z";
	case 0x9F: return L"Ctrl+1";
	case 0x9E: return L"Ctrl+2";
	case 0x9A: return L"Ctrl+3";
	case 0x98: return L"Ctrl+4";
	case 0x9D: return L"Ctrl+5";
	case 0x9B: return L"Ctrl+6";
	case 0xB3: return L"Ctrl+7";
	case 0xB5: return L"Ctrl+8";
	case 0xB0: return L"Ctrl+9";
	case 0xB2: return L"Ctrl+0";
	case 0x83: return L"Ctrl+F1";
	case 0x84: return L"Ctrl+F2";
	case 0x93: return L"Ctrl+F3";
	case 0x94: return L"Ctrl+F4";
	case 0xA0: return L"Ctrl+,";
	case 0xA2: return L"Ctrl+.";
	case 0x82: return L"Ctrl+;";
	case 0x86: return L"Ctrl++ (Left)";
	case 0x87: return L"Ctrl+* (Right)";
	case 0x8E: return L"Ctrl+- (Up)";
	case 0x8F: return L"Ctrl+= (Down)";
	case 0xA6: return L"Ctrl+/";
	case 0xB6: return L"Ctrl+<";
	case 0xB7: return L"Ctrl+> (Insert Char)";
	case 0xA1: return L"Ctrl+Space";
	case 0x8C: return L"Ctrl+Enter";
	case 0xB4: return L"Ctrl+Back (Delete Char)";
	case 0x9C: return L"Ctrl+Esc";
	case 0xAC: return L"Ctrl+Tab";
	case 0xA7: return L"Ctrl+Invert (Fuji)";
	case 0x91: return L"Ctrl+Help";
	case 0xBC: return L"Ctrl+Caps";
	case 0xFF: return L"Ctrl+Shift+A";
	case 0xD5: return L"Ctrl+Shift+B";
	case 0xD2: return L"Ctrl+Shift+C";
	case 0xFA: return L"Ctrl+Shift+D";
	case 0xEA: return L"Ctrl+Shift+E";
	case 0xF8: return L"Ctrl+Shift+F";
	case 0xFD: return L"Ctrl+Shift+G";
	case 0xF9: return L"Ctrl+Shift+H";
	case 0xCD: return L"Ctrl+Shift+I";
	case 0xC1: return L"Ctrl+Shift+J";
	case 0xC5: return L"Ctrl+Shift+K";
	case 0xC0: return L"Ctrl+Shift+L";
	case 0xE5: return L"Ctrl+Shift+M";
	case 0xE3: return L"Ctrl+Shift+N";
	case 0xC8: return L"Ctrl+Shift+O";
	case 0xCA: return L"Ctrl+Shift+P";
	case 0xEF: return L"Ctrl+Shift+Q";
	case 0xE8: return L"Ctrl+Shift+R";
	case 0xFE: return L"Ctrl+Shift+S";
	case 0xED: return L"Ctrl+Shift+T";
	case 0xCB: return L"Ctrl+Shift+U";
	case 0xD0: return L"Ctrl+Shift+V";
	case 0xEE: return L"Ctrl+Shift+W";
	case 0xD6: return L"Ctrl+Shift+X";
	case 0xEB: return L"Ctrl+Shift+Y";
	case 0xD7: return L"Ctrl+Shift+Z";
	case 0xDF: return L"Ctrl+Shift+1";
	case 0xDE: return L"Ctrl+Shift+2";
	case 0xDA: return L"Ctrl+Shift+3";
	case 0xD8: return L"Ctrl+Shift+4";
	case 0xDD: return L"Ctrl+Shift+5";
	case 0xDB: return L"Ctrl+Shift+6";
	case 0xF3: return L"Ctrl+Shift+7";
	case 0xF5: return L"Ctrl+Shift+8";
	case 0xF0: return L"Ctrl+Shift+9";
	case 0xF2: return L"Ctrl+Shift+0";
	case 0xC3: return L"Ctrl+Shift+F1";
	case 0xC4: return L"Ctrl+Shift+F2";
	case 0xD3: return L"Ctrl+Shift+F3";
	case 0xD4: return L"Ctrl+Shift+F4";
	case 0xE0: return L"Ctrl+Shift+,";
	case 0xE2: return L"Ctrl+Shift+.";
	case 0xC2: return L"Ctrl+Shift+;";
	case 0xC6: return L"Ctrl+Shift++";
	case 0xC7: return L"Ctrl+Shift+*";
	case 0xCE: return L"Ctrl+Shift+-";
	case 0xCF: return L"Ctrl+Shift+=";
	case 0xE6: return L"Ctrl+Shift+/";
	case 0xF6: return L"Ctrl+Shift+<";
	case 0xF7: return L"Ctrl+Shift+>";
	case 0xE1: return L"Ctrl+Shift+Space";
	case 0xCC: return L"Ctrl+Shift+Enter";
	case 0xF4: return L"Ctrl+Shift+Backspace";
	case 0xDC: return L"Ctrl+Shift+Esc";
	case 0xEC: return L"Ctrl+Shift+Tab";
	case 0xE7: return L"Ctrl+Shift+Invert (Fuji)";
	case 0xD1: return L"Ctrl+Help";
	case 0xFC: return L"Ctrl+Shift+Caps";
	default:
		return nullptr;
	}
}
