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

#include <settingsinput.h>

#include <at/ataudio/pokey.h>
#include <inputmanager.h>
#include <joystick.h>
#include <lightpen.h>
#include <simulator.h>
#include <vd2/system/Error.h>
#include <vd2/system/bitmath.h>
#include <settingsvalueexchange.h>

namespace {
void Require(bool condition, const char *message) {
	if (!condition)
		throw MyError(message);
}
}

void ATSettingsExchangeInput(ATSimulator& simulator, ATUIKeyboardOptions& keyboardOptions,
	const ATSettingsInputHostServices& host, bool write, VDRegistryKey& key) {
	Require(simulator.GetInputManager() != nullptr, "Input manager is unavailable.");
	Require(simulator.GetJoystickManager() != nullptr, "Joystick manager is unavailable.");
	Require(simulator.GetLightPenPort() != nullptr, "Light pen port is unavailable.");
	Require(host.mpGetMouseAutoCapture && (write || host.mpSetMouseAutoCapture), "Mouse auto-capture setting callback is unavailable.");
	Require(host.mpGetRawInputEnabled && (write || host.mpSetRawInputEnabled), "Raw input setting callback is unavailable.");
	Require(write ? bool(host.mpGetCustomKeyMap) : bool(host.mpSetCustomKeyMap), "Custom keyboard map callback is unavailable.");
	if (!write)
		Require(bool(host.mpRebuildKeyboardMap), "Keyboard map rebuild callback is unavailable.");

	ATSettingsValueExchange::Bool(write, key, "Mouse: Auto-capture",
		host.mpGetMouseAutoCapture, host.mpSetMouseAutoCapture);
	ATSettingsValueExchange::Bool(write, key, "Mouse: Use raw input API",
		host.mpGetRawInputEnabled, host.mpSetRawInputEnabled);

	ATLightPenPort *const lightPen = simulator.GetLightPenPort();
	vdint2 gunAdjust = lightPen->GetAdjust(false);
	vdint2 penAdjust = lightPen->GetAdjust(true);
	ATSettingsValueExchange::Int32(write, key, "Light Gun: Adjust X 2",
		[&] { return gunAdjust.x; }, [&](sint32 value) { gunAdjust.x = value; });
	ATSettingsValueExchange::Int32(write, key, "Light Gun: Adjust Y 2",
		[&] { return gunAdjust.y; }, [&](sint32 value) { gunAdjust.y = value; });
	ATSettingsValueExchange::Int32(write, key, "Light Pen: Adjust X 2",
		[&] { return penAdjust.x; }, [&](sint32 value) { penAdjust.x = value; });
	ATSettingsValueExchange::Int32(write, key, "Light Pen: Adjust Y 2",
		[&] { return penAdjust.y; }, [&](sint32 value) { penAdjust.y = value; });
	if (!write) {
		lightPen->SetAdjust(false, gunAdjust);
		lightPen->SetAdjust(true, penAdjust);
	}
	ATSettingsValueExchange::Enum<ATLightPenNoiseMode>(write, key, "Light Pen: Noise Mode",
		[&] { return lightPen->GetNoiseMode(); }, [&](ATLightPenNoiseMode value) { lightPen->SetNoiseMode(value); });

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

	IATJoystickManager *const joysticks = simulator.GetJoystickManager();
	ATJoystickTransforms transforms = joysticks->GetTransforms();
	ATSettingsValueExchange::Int32(write, key, "Input: Stick analog dead zone",
		[&] { return transforms.mStickAnalogDeadZone; }, [&](sint32 value) { transforms.mStickAnalogDeadZone = value; });
	ATSettingsValueExchange::Int32(write, key, "Input: Stick digital dead zone",
		[&] { return transforms.mStickDigitalDeadZone; }, [&](sint32 value) { transforms.mStickDigitalDeadZone = value; });
	if (write)
		key.setInt("Input: Stick analog power", VDGetFloatAsInt(transforms.mStickAnalogPower));
	else
		transforms.mStickAnalogPower = VDGetIntAsFloat(key.getInt("Input: Stick analog power", VDGetFloatAsInt(transforms.mStickAnalogPower)));
	ATSettingsValueExchange::Int32(write, key, "Input: Trigger analog dead zone",
		[&] { return transforms.mTriggerAnalogDeadZone; }, [&](sint32 value) { transforms.mTriggerAnalogDeadZone = value; });
	ATSettingsValueExchange::Int32(write, key, "Input: Trigger digital dead zone",
		[&] { return transforms.mTriggerDigitalDeadZone; }, [&](sint32 value) { transforms.mTriggerDigitalDeadZone = value; });
	if (write)
		key.setInt("Input: Trigger analog power", VDGetFloatAsInt(transforms.mTriggerAnalogPower));
	else
		transforms.mTriggerAnalogPower = VDGetIntAsFloat(key.getInt("Input: Trigger analog power", VDGetFloatAsInt(transforms.mTriggerAnalogPower)));
	if (!write)
		joysticks->SetTransforms(transforms);

	ATInputManager *const input = simulator.GetInputManager();
	if (write) {
		input->SaveSelections(key);
	} else {
		const ATInputControllerType defaultController = simulator.GetHardwareMode() == kATHardwareMode_5200
			? kATInputControllerType_5200Controller
			: kATInputControllerType_None;
		input->LoadSelections(key, defaultController);
	}

	ATSettingsValueExchange::Bool(write, key, "Input: Allow immediate pot updates",
		[&] { return simulator.GetPokey().IsImmediatePotUpdateEnabled(); }, [&](bool value) { simulator.GetPokey().SetImmediatePotUpdateEnabled(value); });
	ATSettingsValueExchange::Bool(write, key, "Input: Allow immediate light pen updates",
		[&] { return lightPen->GetImmediateUpdateEnabled(); }, [&](bool value) { lightPen->SetImmediateUpdateEnabled(value); });
	ATSettingsValueExchange::Bool(write, key, "Input: Pot noise enabled",
		[&] { return simulator.GetPotNoiseEnabled(); }, [&](bool value) { simulator.SetPotNoiseEnabled(value); });
}
