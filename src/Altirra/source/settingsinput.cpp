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
#include <keyboardsettings.h>

#include <at/ataudio/pokey.h>
#include <inputmanager.h>
#include <joystick.h>
#include <lightpen.h>
#include <lightpensettings.h>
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
	ATSettingsExchangeLightPenOptions(*lightPen, write, key);

	ATSettingsKeyboardHostServices keyboardHost;
	keyboardHost.mpGetCustomKeyMap=host.mpGetCustomKeyMap;
	keyboardHost.mpSetCustomKeyMap=host.mpSetCustomKeyMap;
	keyboardHost.mpRebuildKeyboardMap=host.mpRebuildKeyboardMap;
	ATSettingsExchangeKeyboard(keyboardOptions,keyboardHost,write,key);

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
