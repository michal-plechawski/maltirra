//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2017 Avery Lee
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

#include <at/atcore/propertyset.h>
#include <uiconfgeneric.h>

namespace {

constexpr uint32 kATAMDCValidSwitches = 0x1FF;
constexpr uint32 kATAMDCDriveIdMask = 0x30;

void ATUIBuildAMDCDriveType(IATUIConfigView& view, const char *tag, const wchar_t *label, uint32 defaultValue) {
	auto& drive = view.AddIntDropDown();
	drive
		.AddChoice(0, L"None")
		.AddChoice(1, L"3\"/5.25\" (40 track)")
		.AddChoice(2, L"3\"/5.25\" (80 track)")
		.SetDefault((sint32)defaultValue)
		.SetLabel(label)
		.SetTag(tag)
		.SetReadMapping([key = tag, defaultValue](const ATPropertySet& props) {
			const uint32 value = props.GetUint32(key, defaultValue);
			return value <= 2 ? (sint32)value : (sint32)defaultValue;
		})
		.SetWriteMapping([key = tag](ATPropertySet& props, sint32 value) {
			props.SetUint32(key, (uint32)value <= 2 ? (uint32)value : 0);
		});
}

void ATUIBuildAMDCSwitch(IATUIConfigView& view, const wchar_t *text, uint32 bit, const wchar_t *label = nullptr) {
	auto& checkbox = view.AddCheckbox();
	checkbox
		.SetText(text)
		.SetDefault((bit & 0x40) != 0)
		.SetReadMapping([bit](const ATPropertySet& props) {
			return (props.GetUint32("switches", 0x40) & bit) != 0;
		})
		.SetWriteMapping([bit](ATPropertySet& props, bool enabled) {
			uint32 switches = props.GetUint32("switches", 0x40) & kATAMDCValidSwitches;
			if (enabled)
				switches |= bit;
			else
				switches &= ~bit;
			props.SetUint32("switches", switches & kATAMDCValidSwitches);
		});
	if (label)
		checkbox.SetLabel(label);
	if (bit == 0x01)
		checkbox.SetHelp(L"Internal drive 1 is fixed and always present.");
}

void ATUIBuildConfigDevAMDCImpl(IATUIConfigView& view) {
	auto& id = view.AddIntDropDown();
	for (sint32 i = 0; i < 4; ++i) {
		const wchar_t label[] = {
			L'D', L'r', L'i', L'v', L'e', L' ', (wchar_t)(L'1' + i),
			L' ', L'(', L'D', (wchar_t)(L'1' + i), L':', L')', 0
		};
		id.AddChoice(i, label);
	}
	id.SetDefault(0)
		.SetLabel(L"SW5/6: Starting drive ID")
		.SetTag("switches")
		.SetReadMapping([](const ATPropertySet& props) {
			return (sint32)((props.GetUint32("switches", 0x40) >> 4) & 3);
		})
		.SetWriteMapping([](ATPropertySet& props, sint32 value) {
			uint32 switches = props.GetUint32("switches", 0x40) & kATAMDCValidSwitches;
			switches = (switches & ~kATAMDCDriveIdMask) | (((uint32)value & 3) << 4);
			props.SetUint32("switches", switches & kATAMDCValidSwitches);
		});

	auto& drive2 = view.AddCheckbox();
	drive2.SetLabel(L"Internal drive 2")
		.SetText(L"Enable (AMDC-II)")
		.SetHelp(L"Internal drive 1 is always present. This switch enables the second internal drive on an AMDC-II.")
		.SetDefault(false)
		.SetTag("drive2");

	ATUIBuildAMDCDriveType(view, "extdrive0", L"External drive 1", 0);
	ATUIBuildAMDCDriveType(view, "extdrive1", L"External drive 2", 0);

	ATUIBuildAMDCSwitch(view, L"SW1: Default to SD", 0x01, L"Internal drive 1");
	ATUIBuildAMDCSwitch(view, L"SW2: Default to SD", 0x02);
	ATUIBuildAMDCSwitch(view, L"SW3: Default to SD", 0x04);
	ATUIBuildAMDCSwitch(view, L"SW4: Default to SD", 0x08);
	ATUIBuildAMDCSwitch(view, L"SW7: Assign drive IDs to internal drives first", 0x40);
	ATUIBuildAMDCSwitch(view, L"SW8: DOS 3.0 1050 compatibility mode", 0x80);
	ATUIBuildAMDCSwitch(view, L"Diagnostic test jumper enabled", 0x100);
}

}

void ATUIBuildConfigDevAMDC(IATUIConfigView& view) {
	ATUIBuildConfigDevAMDCImpl(view);
}

bool ATUIConfDevAMDC(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"Amdek AMDC-I/II options", ATUIBuildConfigDevAMDC);
}
