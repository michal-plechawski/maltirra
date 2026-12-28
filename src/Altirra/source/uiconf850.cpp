//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2011 Avery Lee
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
//	You should have received a copy of the GNU General Public License along
//	with this program. If not, see <http://www.gnu.org/licenses/>.

#include <at/atcore/propertyset.h>
#include <rs232.h>
#include <uiconfgeneric.h>

void ATUIBuildConfigDev850(IATUIConfigView& view) {
	view.AddCheckbox()
		.SetText(L"Enable e&xtended baud rate support (57600, 115K, 230Kbaud)")
		.SetHelp(L"Baud rate")
		.SetTag("baudex");

	view.AddCheckbox()
		.SetText(L"Disable serial port rate t&hrottling")
		.SetTag("unthrottled");

	auto& emulation = view.AddIntDropDown();
	emulation
		.AddChoice(kAT850SIOEmulationLevel_None, L"None - Emulated R: handler only")
		.AddChoice(kAT850SIOEmulationLevel_StubLoader, L"Minimal - Emulated R: handler + stub loader only")
		.AddChoice(kAT850SIOEmulationLevel_Full, L"Full - SIO protocol and 6502 R: handler")
		.SetDefault(kAT850SIOEmulationLevel_None)
		.SetLabel(L"SIO emulation")
		.SetTag("emulevel");
}

bool ATUIConfDev850(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"850 Options", ATUIBuildConfigDev850);
}

void ATUIBuildConfigDev850Full(IATUIConfigView& view) {
	const auto addBaudRates = [](IATUIConfigIntDropDownView& dropdown) -> IATUIConfigIntDropDownView& {
		return dropdown
			.AddChoice(0, L"Auto")
			.AddChoice(2, L"45.5 baud")
			.AddChoice(3, L"50 baud")
			.AddChoice(4, L"56.875 baud")
			.AddChoice(5, L"75 baud")
			.AddChoice(6, L"110 baud")
			.AddChoice(7, L"134.5 baud")
			.AddChoice(8, L"150 baud")
			.AddChoice(1, L"300 baud")
			.AddChoice(10, L"600 baud")
			.AddChoice(11, L"1200 baud")
			.AddChoice(12, L"1800 baud")
			.AddChoice(13, L"2400 baud")
			.AddChoice(14, L"4800 baud")
			.AddChoice(15, L"9600 baud");
	};

	addBaudRates(view.AddIntDropDown())
		.SetDefault(0)
		.SetTag("serbaud1")
		.SetLabel(L"Port 1 baud rate");
	addBaudRates(view.AddIntDropDown())
		.SetDefault(0)
		.SetTag("serbaud2")
		.SetLabel(L"Port 2 baud rate");
	addBaudRates(view.AddIntDropDown())
		.SetDefault(0)
		.SetTag("serbaud3")
		.SetLabel(L"Port 3 baud rate");
	addBaudRates(view.AddIntDropDown())
		.SetDefault(0)
		.SetTag("serbaud4")
		.SetLabel(L"Port 4 baud rate");
}

bool ATUIConfDev850Full(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"850 Interface Module (full emulation) Options", ATUIBuildConfigDev850Full);
}
