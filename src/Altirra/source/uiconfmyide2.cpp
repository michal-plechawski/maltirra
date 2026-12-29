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

void ATUIBuildConfigDevMyIDE2(IATUIConfigView& view) {
	view.AddIntDropDown()
		.AddChoice(1, L"Original")
		.AddChoice(2, L"Updated CPLD with video playback window")
		.SetDefault(1)
		.SetLabel(L"&CPLD Version")
		.SetTag("cpldver")
		.SetReadMapping([](const ATPropertySet& props) {
			return props.GetUint32("cpldver", 0) >= 2 ? 2 : 1;
		})
		.SetWriteMapping([](ATPropertySet& props, sint32 value) {
			if (value == 2) props.SetUint32("cpldver", 2);
			else props.Unset("cpldver");
		});
}

bool ATUIConfDevMyIDE2(VDGUIHandle parent, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(parent, props, L"MyIDE-II options", ATUIBuildConfigDevMyIDE2);
}
