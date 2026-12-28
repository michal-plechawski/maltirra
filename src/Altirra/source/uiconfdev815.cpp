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
//	You should have received a copy of the GNU General Public License
//	along with this program; if not, write to the Free Software
//	Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

#include <at/atcore/propertyset.h>
#include <uiconfgeneric.h>

void ATUIBuildConfigDev815(IATUIConfigView& view) {
	auto& drive = view.AddIntDropDown();
	drive
		.AddChoice(0, L"Drives 1-2 (D1-D2:)")
		.AddChoice(2, L"Drives 3-4 (D3-D4:)")
		.AddChoice(4, L"Drives 5-6 (D5-D6:)")
		.AddChoice(6, L"Drives 7-8 (D7-D8:)")
		.SetDefault(0)
		.SetLabel(L"&Drive select")
		.SetTag("id");
	drive.SetReadMapping([](const ATPropertySet& props) {
		return (sint32)(props.GetUint32("id",0)&6);
	});

	view.AddBoolDropDown()
		.SetChoices(L"Automatically un-invert data for 815 (compatible)", L"Store data inverted from other drives (accurate)")
		.SetDefault(false)
		.SetLabel(L"Data &inversion")
		.SetTag("accurate_invert");
}

bool ATUIConfDev815(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"815 Disk Drive Options", ATUIBuildConfigDev815);
}
