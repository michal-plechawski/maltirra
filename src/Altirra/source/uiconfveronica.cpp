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
//	You should have received a copy of the GNU General Public License
//	along with this program; if not, write to the Free Software
//	Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

#include <at/atcore/propertyset.h>
#include <uiconfgeneric.h>

void ATUIBuildConfigDevVeronica(IATUIConfigView& view) {
	view.AddIntDropDown()
		.AddChoice(0, L"V1 - three RAM chips")
		.AddChoice(1, L"V2 - single RAM chip")
		.SetDefault(1)
		.SetLabel(L"&Version")
		.SetTag("version1")
		.SetReadMapping([](const ATPropertySet& props) {
			return props.GetBool("version1", false) ? 0 : 1;
		})
		.SetWriteMapping([](ATPropertySet& props, sint32 choice) {
			if (choice == 0)
				props.SetBool("version1", true);
			else
				props.Unset("version1");
		});
}

bool ATUIConfDevVeronica(VDGUIHandle parent, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(parent, props, L"Veronica options", ATUIBuildConfigDevVeronica);
}
