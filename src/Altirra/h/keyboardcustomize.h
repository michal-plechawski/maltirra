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

#ifndef f_AT_KEYBOARDCUSTOMIZE_H
#define f_AT_KEYBOARDCUSTOMIZE_H

#include <keyboardlayout.h>
#include <vd2/system/VDString.h>
#include <span>
#include <cstddef>

std::span<const uint32> ATGetKeyboardEditorScanCodes();
size_t ATGetKeyboardEditorScanCodeIndex(uint32 scanCode);
bool ATCompareKeyboardEditorMappings(uint32 a, uint32 b);
void ATSortKeyboardEditorMappings(vdfastvector<uint32>& mappings);
bool ATIsKeyboardEditorScanCodeMapped(std::span<const uint32> mappings, uint32 scanCode);
void ATFilterKeyboardEditorScanCodes(const wchar_t *filter, vdfastvector<uint32>& indices);
size_t ATBindKeyboardEditorMapping(vdfastvector<uint32>& mappings, uint32 inputBase, uint32 scanCode);
bool ATRemoveKeyboardEditorMapping(vdfastvector<uint32>& mappings, size_t index);
bool ATReadKeyboardMap(const char *data, size_t size, vdfastvector<uint32>& mappings);
void ATWriteKeyboardMap(std::span<const uint32> mappings, VDStringW& output);

#endif
