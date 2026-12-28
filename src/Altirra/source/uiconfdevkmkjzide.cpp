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

void ATUIBuildConfigDevKMKJZIDE(IATUIConfigView& view) {
	auto& id = view.AddIntDropDown();
	for (sint32 i = 0; i < 8; ++i) {
		const wchar_t text[] = { (wchar_t)(L'0' + i), 0 };
		id.AddChoice(i, text);
	}
	id.SetDefault(0)
		.SetLabel(L"&PBI device ID")
		.SetTag("id")
		.SetReadMapping([](const ATPropertySet& props) {
			const uint32 id = props.GetUint32("id", 0);
			return id < 8 ? (sint32)id : 0;
		})
		.SetWriteMapping([](ATPropertySet& props, sint32 value) {
			props.SetUint32("id", (uint32)value);
		});
}

bool ATUIConfDevKMKJZIDE(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"KMK JZ IDE Options", ATUIBuildConfigDevKMKJZIDE);
}
