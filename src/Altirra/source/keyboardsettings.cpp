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

#include <keyboardsettings.h>
#include <settingsvalueexchange.h>
#include <vd2/system/Error.h>
#include <vd2/system/registry.h>

void ATSettingsExchangeKeyboard(ATUIKeyboardOptions& keyboardOptions,const ATSettingsKeyboardHostServices& host,bool write,VDRegistryKey& key) {
	if(write ? !host.mpGetCustomKeyMap : (!host.mpSetCustomKeyMap || !host.mpRebuildKeyboardMap))
		throw MyError("The keyboard settings exchange is missing host callbacks.");

	if (write) {
		vdfastvector<uint32> keyMap;
		host.mpGetCustomKeyMap(keyMap);
		key.setBinary("Keyboard: Custom Layout", reinterpret_cast<const char *>(keyMap.data()), static_cast<int>(keyMap.size() * sizeof(keyMap[0])));
	} else {
		const int keyMapLength = key.getBinaryLength("Keyboard: Custom Layout");
		if (keyMapLength >= 0 && !(keyMapLength & 3) && keyMapLength < 0x10000) {
			vdfastvector<uint32> keyMap(static_cast<uint32>(keyMapLength) >> 2);
			if (key.getBinary("Keyboard: Custom Layout", reinterpret_cast<char *>(keyMap.data()), keyMapLength))
				host.mpSetCustomKeyMap(keyMap.data(), keyMap.size());
		}
	}

	ATSettingsValueExchange::Bool(write, key, "Keyboard: Raw mode",
		[&] { return keyboardOptions.mbRawKeys; }, [&](bool value) { keyboardOptions.mbRawKeys = value; });
	ATSettingsValueExchange::Bool(write, key, "Keyboard: Full raw mode",
		[&] { return keyboardOptions.mbFullRawKeys; }, [&](bool value) { keyboardOptions.mbFullRawKeys = value; });
	ATSettingsValueExchange::Enum<ATUIKeyboardOptions::ArrowKeyMode>(write, key, "Keyboard: Arrow key mode",
		ATUIKeyboardOptions::kAKMCount,
		[&] { return keyboardOptions.mArrowKeyMode; }, [&](ATUIKeyboardOptions::ArrowKeyMode value) { keyboardOptions.mArrowKeyMode = value; });
	ATSettingsValueExchange::Enum<ATUIKeyboardOptions::LayoutMode>(write, key, "Keyboard: Layout mode",
		ATUIKeyboardOptions::kLMCount,
		[&] { return keyboardOptions.mLayoutMode; }, [&](ATUIKeyboardOptions::LayoutMode value) { keyboardOptions.mLayoutMode = value; });
	ATSettingsValueExchange::Bool(write, key, "Keyboard: Allow shift on cold reset",
		[&] { return keyboardOptions.mbAllowShiftOnColdReset; }, [&](bool value) { keyboardOptions.mbAllowShiftOnColdReset = value; });
	ATSettingsValueExchange::Bool(write, key, "Keyboard: Enable function keys",
		[&] { return keyboardOptions.mbEnableFunctionKeys; }, [&](bool value) { keyboardOptions.mbEnableFunctionKeys = value; });
	ATSettingsValueExchange::Bool(write, key, "Keyboard: Allow input map overlap",
		[&] { return keyboardOptions.mbAllowInputMapOverlap; }, [&](bool value) { keyboardOptions.mbAllowInputMapOverlap = value; });
	ATSettingsValueExchange::Bool(write, key, "Keyboard: Allow input map modifier overlap",
		[&] { return keyboardOptions.mbAllowInputMapModifierOverlap; }, [&](bool value) { keyboardOptions.mbAllowInputMapModifierOverlap = value; });
	if (!write)
		host.mpRebuildKeyboardMap(keyboardOptions);
}
