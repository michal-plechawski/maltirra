//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2020 Avery Lee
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
#include <uiconfgeneric.h>

void ATUIBuildConfigDevSIDE3(IATUIConfigView& view) {
	auto& version = view.AddIntDropDown();
	version
		.AddChoice(10, L"SIDE 3 (JED 1.1: 2MB RAM)")
		.AddChoice(14, L"SIDE 3.1 (JED 1.4: 8MB RAM, enhanced DMA)")
		.SetDefault(10)
		.SetLabel(L"Hardware version")
		.SetTag("version");
	version.SetReadMapping([](const ATPropertySet& props) {
		return props.GetUint32("version",10)>10?14:10;
	});

	view.AddCheckbox()
		.SetText(L"Show activity &LED")
		.SetDefault(true)
		.SetLabel(L"Additional options")
		.SetTag("led_enable");
	view.AddCheckbox()
		.SetText(L"&Recovery mode (hold button on power-up)")
		.SetDefault(false)
		.SetTag("recovery");
}

bool ATUIConfDevSIDE3(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"SIDE 3 Options", ATUIBuildConfigDevSIDE3);
}
