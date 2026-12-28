//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2016 Avery Lee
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

#include <at/atcore/propertyset.h>
#include <uiconfgeneric.h>

void ATUIBuildConfigDevVBXE(IATUIConfigView& view) {
	view.AddBoolDropDown()
		.SetChoices(L"$D600-D6FF", L"$D700-D7FF")
		.SetDefault(false)
		.SetLabel(L"&Base address")
		.SetTag("alt_page");

	view.AddCheckbox()
		.SetText(L"Use VBXE for PORTB extended memory")
		.SetDefault(false)
		.SetLabel(L"&Shared memory mode")
		.SetTag("shared_mem");

	auto& version=view.AddIntDropDown();
	version
		.AddChoice(120, L"FX 1.20")
		.AddChoice(124, L"FX 1.24")
		.AddChoice(126, L"FX 1.26")
		.SetDefault(126)
		.SetLabel(L"&Core Version")
		.SetTag("version");
	version.SetReadMapping([](const ATPropertySet& props) {
		const uint32 storedVersion=props.GetUint32("version",126);
		return storedVersion>=126?126:storedVersion>=124?124:120;
	});
}

bool ATUIConfDevVBXE(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"VideoBoard XE Options", ATUIBuildConfigDevVBXE);
}
