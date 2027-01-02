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

#include <keyboardcustomize.h>
#include <vd2/vdjson/jsonreader.h>
#include <vd2/vdjson/jsonwriter.h>
#include <vd2/vdjson/jsonoutput.h>
#include <vd2/vdjson/jsonvalue.h>
#include <algorithm>
#include <array>
#include <cwchar>
#include <cwctype>
#include <iterator>
#include <string>

namespace {

static constexpr uint32 kKeyboardEditorScanCodes[] = {
	kATUIKeyScanCode_Start,
	kATUIKeyScanCode_Select,
	kATUIKeyScanCode_Option,
	kATUIKeyScanCode_Break,

	0x3F,	// A
	0x15,	// B
	0x12,	// C
	0x3A,	// D
	0x2A,	// E
	0x38,	// F
	0x3D,	// G
	0x39,	// H
	0x0D,	// I
	0x01,	// J
	0x05,	// K
	0x00,	// L
	0x25,	// M
	0x23,	// N
	0x08,	// O
	0x0A,	// P
	0x2F,	// Q
	0x28,	// R
	0x3E,	// S
	0x2D,	// T
	0x0B,	// U
	0x10,	// V
	0x2E,	// W
	0x16,	// X
	0x2B,	// Y
	0x17,	// Z
	0x1F,	// 1
	0x1E,	// 2
	0x1A,	// 3
	0x18,	// 4
	0x1D,	// 5
	0x1B,	// 6
	0x33,	// 7
	0x35,	// 8
	0x30,	// 9
	0x32,	// 0
	0x03,	// F1
	0x04,	// F2
	0x13,	// F3
	0x14,	// F4
	0x22,	// .
	0x20,	// ,
	0x02,	// ;
	0x06,	// +
	0x07,	// *
	0x0E,	// -
	0x0F,	// =
	0x26,	// /
	0x36,	// <
	0x37,	// >
	0x21,	// Space
	0x0C,	// Enter
	0x34,	// Backspace
	0x1C,	// Esc
	0x2C,	// Tab
	0x27,	// Invert (Fuji)
	0x11,	// Help
	0x3C,	// Caps

	0x7F,	// Shift+A
	0x55,	// Shift+B
	0x52,	// Shift+C
	0x7A,	// Shift+D
	0x6A,	// Shift+E
	0x78,	// Shift+F
	0x7D,	// Shift+G
	0x79,	// Shift+H
	0x4D,	// Shift+I
	0x41,	// Shift+J
	0x45,	// Shift+K
	0x40,	// Shift+L
	0x65,	// Shift+M
	0x63,	// Shift+N
	0x48,	// Shift+O
	0x4A,	// Shift+P
	0x6F,	// Shift+Q
	0x68,	// Shift+R
	0x7E,	// Shift+S
	0x6D,	// Shift+T
	0x4B,	// Shift+U
	0x50,	// Shift+V
	0x6E,	// Shift+W
	0x56,	// Shift+X
	0x6B,	// Shift+Y
	0x57,	// Shift+Z

	0x5F,	// Shift+1 (!)
	0x5E,	// Shift+2 (\")
	0x5A,	// Shift+3 (#)
	0x58,	// Shift+4 ($)
	0x5D,	// Shift+5 (%)
	0x5B,	// Shift+6 (&)
	0x73,	// Shift+7 (')
	0x75,	// Shift+8 (@)
	0x70,	// Shift+9 (()
	0x72,	// Shift+0 ())

	0x43,	// Shift+F1
	0x44,	// Shift+F2
	0x53,	// Shift+F3
	0x54,	// Shift+F4

	0x60,	// Shift+, ([)
	0x62,	// Shift+. (])
	0x42,	// Shift+; (:)
	0x46,	// Shift++ (\\)
	0x47,	// Shift+* (^)
	0x4E,	// Shift+- (_)
	0x4F,	// Shift+= (|)
	0x66,	// Shift+/ (?)
	0x76,	// Shift+< (Clear)
	0x77,	// Shift+> (Insert)
	0x61,	// Shift+Space
	0x4C,	// Shift+Enter
	0x74,	// Shift+Backspace
	0x5C,	// Shift+Esc
	0x6C,	// Shift+Tab
	0x67,	// Shift+Invert (Fuji)
	0x51,	// Shift+Help
	0x7C,	// Shift+Caps

	0xBF,	// Ctrl+A
	0x95,	// Ctrl+B
	0x92,	// Ctrl+C
	0xBA,	// Ctrl+D
	0xAA,	// Ctrl+E
	0xB8,	// Ctrl+F
	0xBD,	// Ctrl+G
	0xB9,	// Ctrl+H
	0x8D,	// Ctrl+I
	0x81,	// Ctrl+J
	0x85,	// Ctrl+K
	0x80,	// Ctrl+L
	0xA5,	// Ctrl+M
	0xA3,	// Ctrl+N
	0x88,	// Ctrl+O
	0x8A,	// Ctrl+P
	0xAF,	// Ctrl+Q
	0xA8,	// Ctrl+R
	0xBE,	// Ctrl+S
	0xAD,	// Ctrl+T
	0x8B,	// Ctrl+U
	0x90,	// Ctrl+V
	0xAE,	// Ctrl+W
	0x96,	// Ctrl+X
	0xAB,	// Ctrl+Y
	0x97,	// Ctrl+Z

	0x9F,	// Ctrl+1
	0x9E,	// Ctrl+2
	0x9A,	// Ctrl+3
	0x98,	// Ctrl+4
	0x9D,	// Ctrl+5
	0x9B,	// Ctrl+6
	0xB3,	// Ctrl+7
	0xB5,	// Ctrl+8
	0xB0,	// Ctrl+9
	0xB2,	// Ctrl+0

	0x83,	// Ctrl+F1
	0x84,	// Ctrl+F2
	0x93,	// Ctrl+F3
	0x94,	// Ctrl+F4

	0xA0,	// Ctrl+,
	0xA2,	// Ctrl+.
	0x82,	// Ctrl+;
	0x86,	// Ctrl++ (Left)
	0x87,	// Ctrl+* (Right)
	0x8E,	// Ctrl+- (Up)
	0x8F,	// Ctrl+= (Down)
	0xA6,	// Ctrl+/
	0xB6,	// Ctrl+<
	0xB7,	// Ctrl+>
	0xA1,	// Ctrl+Space
	0x8C,	// Ctrl+Enter
	0xB4,	// Ctrl+Backspace
	0x9C,	// Ctrl+Esc
	0xAC,	// Ctrl+Tab
	0xA7,	// Ctrl+Invert (Fuji)
	0x91,	// Ctrl+Help
	0xBC,	// Ctrl+Caps

	0xFF,	// Ctrl+Shift+A
	0xD5,	// Ctrl+Shift+B
	0xD2,	// Ctrl+Shift+C
	0xFA,	// Ctrl+Shift+D
	0xEA,	// Ctrl+Shift+E
	0xF8,	// Ctrl+Shift+F
	0xFD,	// Ctrl+Shift+G
	0xF9,	// Ctrl+Shift+H
	0xCD,	// Ctrl+Shift+I
	0xC1,	// Ctrl+Shift+J
	0xC5,	// Ctrl+Shift+K
	0xC0,	// Ctrl+Shift+L
	0xE5,	// Ctrl+Shift+M
	0xE3,	// Ctrl+Shift+N
	0xC8,	// Ctrl+Shift+O
	0xCA,	// Ctrl+Shift+P
	0xEF,	// Ctrl+Shift+Q
	0xE8,	// Ctrl+Shift+R
	0xFE,	// Ctrl+Shift+S
	0xED,	// Ctrl+Shift+T
	0xCB,	// Ctrl+Shift+U
	0xD0,	// Ctrl+Shift+V
	0xEE,	// Ctrl+Shift+W
	0xD6,	// Ctrl+Shift+X
	0xEB,	// Ctrl+Shift+Y
	0xD7,	// Ctrl+Shift+Z
	0xDF,	// Ctrl+Shift+1
	0xDE,	// Ctrl+Shift+2
	0xDA,	// Ctrl+Shift+3
	0xD8,	// Ctrl+Shift+4
	0xDD,	// Ctrl+Shift+5
	0xDB,	// Ctrl+Shift+6
	0xF3,	// Ctrl+Shift+7
	0xF5,	// Ctrl+Shift+8
	0xF0,	// Ctrl+Shift+9
	0xF2,	// Ctrl+Shift+0
	0xC3,	// Ctrl+Shift+F1
	0xC4,	// Ctrl+Shift+F2
	0xD3,	// Ctrl+Shift+F3
	0xD4,	// Ctrl+Shift+F4
	0xE0,	// Ctrl+Shift+,
	0xE2,	// Ctrl+Shift+.
	0xC2,	// Ctrl+Shift+;
	0xC6,	// Ctrl+Shift++
	0xC7,	// Ctrl+Shift+*
	0xCE,	// Ctrl+Shift+-
	0xCF,	// Ctrl+Shift+=
	0xE6,	// Ctrl+Shift+/
	0xF6,	// Ctrl+Shift+<
	0xF7,	// Ctrl+Shift+>
	0xE1,	// Ctrl+Shift+Space
	0xCC,	// Ctrl+Shift+Enter
	0xF4,	// Ctrl+Shift+Backspace
	0xDC,	// Ctrl+Shift+Esc
	0xEC,	// Ctrl+Shift+Tab
	0xE7,	// Ctrl+Shift+Invert (Fuji)
	0xD1,	// Ctrl+Help
	0xFC,	// Ctrl+Shift+Caps
};

static_assert(std::size(kKeyboardEditorScanCodes) < 0xFFFF);


constexpr size_t kKeyboardMapMaxSize = 0x1000000;
constexpr uint32 kKeyboardMappingSourceMask = 0xFFFFFE00;
constexpr uint32 kKeyboardMappingAllowedSourceBits = 0x3FFFFE00;

bool IsPrintableASCII(uint32 c) {
	return c >= 0x20 && c < 0x7F;
}

bool IsVKStringCode(uint32 c) {
	return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z');
}

const std::array<uint16, 512>& GetKeyboardEditorScanCodeIndices() {
	static const std::array<uint16, 512> indices = [] {
		std::array<uint16, 512> result;
		result.fill(static_cast<uint16>(std::size(kKeyboardEditorScanCodes)));

		for(size_t i = 0; i < std::size(kKeyboardEditorScanCodes); ++i) {
			const uint32 scanCode = kKeyboardEditorScanCodes[i];
			if(scanCode < result.size())
				result[scanCode] = static_cast<uint16>(i);
		}

		return result;
	}();
	return indices;
}

}

std::span<const uint32> ATGetKeyboardEditorScanCodes() {
	return kKeyboardEditorScanCodes;
}

size_t ATGetKeyboardEditorScanCodeIndex(uint32 scanCode) {
	if(scanCode >= 512)
		return std::size(kKeyboardEditorScanCodes);

	return GetKeyboardEditorScanCodeIndices()[scanCode];
}

bool ATCompareKeyboardEditorMappings(uint32 a, uint32 b) {
	const size_t indexA = ATGetKeyboardEditorScanCodeIndex(a & 0x1FF);
	const size_t indexB = ATGetKeyboardEditorScanCodeIndex(b & 0x1FF);
	return indexA != indexB ? indexA < indexB : a < b;
}

void ATSortKeyboardEditorMappings(vdfastvector<uint32>& mappings) {
	std::sort(mappings.begin(), mappings.end(), ATCompareKeyboardEditorMappings);
}

bool ATIsKeyboardEditorScanCodeMapped(std::span<const uint32> mappings, uint32 scanCode) {
	return std::find_if(mappings.begin(), mappings.end(), [scanCode](uint32 mapping) {
		return (mapping & 0x1FF) == scanCode;
	}) != mappings.end();
}

void ATFilterKeyboardEditorScanCodes(const wchar_t *filter, vdfastvector<uint32>& indices) {
	indices.clear();

	std::wstring searchText = filter ? filter : L"";
	std::transform(searchText.begin(), searchText.end(), searchText.begin(), [](wchar_t c) {
		return std::towlower(c);
	});

	for(size_t i = 0; i < std::size(kKeyboardEditorScanCodes); ++i) {
		const wchar_t *label = ATUIGetNameForKeyCode(kKeyboardEditorScanCodes[i]);
		if(!label)
			continue;

		if(!searchText.empty()) {
			std::wstring lowerLabel(label);
			std::transform(lowerLabel.begin(), lowerLabel.end(), lowerLabel.begin(), [](wchar_t c) {
				return std::towlower(c);
			});

			if(lowerLabel.find(searchText) == std::wstring::npos)
				continue;
		}

		indices.push_back(static_cast<uint32>(i));
	}
}

size_t ATBindKeyboardEditorMapping(vdfastvector<uint32>& mappings, uint32 inputBase, uint32 scanCode) {
	if(!inputBase || (inputBase & 0x1FF) || (inputBase & ~kKeyboardMappingAllowedSourceBits) || !((inputBase >> 9) & 0xFFFF))
		return size_t(-1);

	const size_t scanCodeIndex = ATGetKeyboardEditorScanCodeIndex(scanCode);
	if(scanCodeIndex == std::size(kKeyboardEditorScanCodes))
		return size_t(-1);

	const uint32 source = inputBase & kKeyboardMappingSourceMask;
	mappings.erase(
		std::remove_if(mappings.begin(), mappings.end(), [source](uint32 mapping) {
			return (mapping & kKeyboardMappingSourceMask) == source;
		}),
		mappings.end());

	const uint32 mapping = inputBase + scanCode;
	ATSortKeyboardEditorMappings(mappings);
	const auto it = std::lower_bound(mappings.begin(), mappings.end(), mapping, ATCompareKeyboardEditorMappings);
	const size_t index = static_cast<size_t>(it - mappings.begin());
	mappings.insert(it, mapping);
	return index;
}

bool ATRemoveKeyboardEditorMapping(vdfastvector<uint32>& mappings, size_t index) {
	if(index >= mappings.size())
		return false;

	mappings.erase(mappings.begin() + index);
	return true;
}

bool ATReadKeyboardMap(const char *data, size_t size, vdfastvector<uint32>& mappings) {
	if(!data || size > kKeyboardMapMaxSize)
		return false;

	VDJSONReader reader;
	VDJSONDocument document;
	if(!reader.Parse(data, size, document))
		return false;

	const auto& rootNode = document.Root();
	if(!rootNode.IsObject())
		return false;

	const auto typeNode = rootNode[".type"];
	if(!typeNode.IsString() || std::wcscmp(typeNode.AsString(), L"keymap"))
		return false;

	const auto mappingsNode = rootNode["mappings"];
	if(!mappingsNode.IsArray())
		return false;

	vdfastvector<uint32> parsedMappings;
	for(size_t i = 0; i < mappingsNode.GetArrayLength(); ++i) {
		const auto mappingNode = mappingsNode[i];
		if(!mappingNode.IsObject())
			return false;

		const auto scanCodeNode = mappingNode["scancode"];
		if(!scanCodeNode.IsValid())
			return false;

		// Keep the legacy AsInt64 coercion: a present non-integer scan code reads as zero.
		const sint64 scanCode = scanCodeNode.AsInt64();
		if(scanCode < 0 || scanCode > 511 || !ATIsValidScanCode(static_cast<uint32>(scanCode)))
			continue;

		const auto charNode = mappingNode["char"];
		if(charNode.IsValid()) {
			uint32 charCode = 0;
			if(charNode.IsString()) {
				const wchar_t *text = charNode.AsString();
				if(!text[0] || text[1] || static_cast<uint32>(text[0]) > 0xFFFF)
					return false;
				charCode = static_cast<uint16>(text[0]);
			} else if(charNode.IsInt()) {
				const sint64 value = charNode.AsInt64();
				if(value < 0 || value >= 65535)
					continue;
				charCode = static_cast<uint16>(value);
			} else {
				return false;
			}

			parsedMappings.push_back(ATUIPackKeyboardMapping(
				static_cast<uint32>(scanCode), charCode, kATUIKeyboardMappingModifier_Cooked));
		} else {
			const auto vkNode = mappingNode["vk"];
			sint64 virtualKey = 0;
			if(vkNode.IsInt()) {
				virtualKey = vkNode.AsInt64();
				if(virtualKey <= 0 || virtualKey > 65535)
					continue;
			} else if(vkNode.IsString()) {
				const wchar_t *text = vkNode.AsString();
				if(!text[0] || text[1] || !IsVKStringCode(static_cast<uint32>(text[0])))
					return false;
				virtualKey = static_cast<uint32>(text[0]);
			} else {
				return false;
			}

			const auto modifiersNode = mappingNode["modifiers"];
			sint64 modifiers = 0;
			if(modifiersNode.IsValid()) {
				if(!modifiersNode.IsInt())
					return false;

				modifiers = modifiersNode.AsInt64();
				if(modifiers <= 0 || modifiers > 15)
					continue;
			}

			parsedMappings.push_back(ATUIPackKeyboardMapping(
				static_cast<uint32>(scanCode), static_cast<uint32>(virtualKey), static_cast<uint32>(modifiers) << 25));
		}
	}

	std::sort(parsedMappings.begin(), parsedMappings.end());
	parsedMappings.erase(std::unique(parsedMappings.begin(), parsedMappings.end()), parsedMappings.end());
	mappings.swap(parsedMappings);
	return true;
}

void ATWriteKeyboardMap(std::span<const uint32> mappings, VDStringW& output) {
	output.clear();
	VDJSONStringWriterOutputSysLE jsonOutput(output);
	VDJSONWriter writer;
	writer.Begin(&jsonOutput);
	writer.OpenObject();
	writer.WriteMemberName(L".comment");
	writer.WriteString(L"Altirra keyboard map");
	writer.WriteMemberName(L".type");
	writer.WriteString(L"keymap");
	writer.WriteMemberName(L"mappings");
	writer.OpenArray();

	vdfastvector<uint32> sortedMappings(mappings.begin(), mappings.end());
	std::sort(sortedMappings.begin(), sortedMappings.end());
	for(uint32 mapping : sortedMappings) {
		writer.OpenObject();
		writer.WriteMemberName(L"scancode");
		writer.WriteInt(mapping & 0x1FF);

		if(mapping & kATUIKeyboardMappingModifier_Cooked) {
			writer.WriteMemberName(L"char");
			const uint32 character = (mapping >> 9) & 0xFFFF;
			if(IsPrintableASCII(character)) {
				const wchar_t text[] = { static_cast<wchar_t>(character), 0 };
				writer.WriteString(text);
			} else {
				writer.WriteInt(character);
			}
		} else {
			writer.WriteMemberName(L"vk");
			const uint32 virtualKey = (mapping >> 9) & 0xFFFF;
			if(IsVKStringCode(virtualKey)) {
				const wchar_t text[] = { static_cast<wchar_t>(virtualKey), 0 };
				writer.WriteString(text);
			} else {
				writer.WriteInt(virtualKey);
			}

			if(mapping >> 25) {
				writer.WriteMemberName(L"modifiers");
				writer.WriteInt(mapping >> 25);
			}
		}

		writer.Close();
	}

	writer.Close();
	writer.Close();
	writer.End();
}
