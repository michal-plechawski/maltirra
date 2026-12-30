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
//	along with this program. If not, write to the Free Software
//	Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

#ifndef f_AT_SETTINGSINPUT_H
#define f_AT_SETTINGSINPUT_H

#include <keyboardoptions.h>
#include <vd2/system/function.h>
#include <vd2/system/vdstl.h>
#include <cstddef>

class ATSimulator;
class VDRegistryKey;

struct ATSettingsInputHostServices {
	vdfunction<bool()> mpGetMouseAutoCapture;
	vdfunction<void(bool)> mpSetMouseAutoCapture;
	vdfunction<bool()> mpGetRawInputEnabled;
	vdfunction<void(bool)> mpSetRawInputEnabled;
	vdfunction<void(vdfastvector<uint32>&)> mpGetCustomKeyMap;
	vdfunction<void(const uint32 *, size_t)> mpSetCustomKeyMap;
	vdfunction<void(const ATUIKeyboardOptions&)> mpRebuildKeyboardMap;
};

void ATSettingsExchangeInput(ATSimulator& simulator, ATUIKeyboardOptions& keyboardOptions,
	const ATSettingsInputHostServices& host, bool write, VDRegistryKey& key);

#endif
