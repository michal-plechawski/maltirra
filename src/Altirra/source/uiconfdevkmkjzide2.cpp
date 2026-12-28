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

namespace {
const wchar_t *ATUIKMKJZIDE2RevisionString(sint32 value) {
	switch (value) {
		case 0: return L"c";
		case 2: return L"s";
		case 3: return L"e";
		default: return L"d";
	}
}

sint32 ATUIKMKJZIDE2RevisionIndex(const ATPropertySet& props) {
	const wchar_t *revision = props.GetString("revision", L"d");
	if (!wcscmp(revision, L"c")) return 0;
	if (!wcscmp(revision, L"s")) return 2;
	if (!wcscmp(revision, L"e")) return 3;
	return 1;
}
}

void ATUIBuildConfigDevKMKJZIDE2(IATUIConfigView& view) {
	auto& revision = view.AddIntDropDown();
	revision
		.AddChoice(0, L"Rev. C")
		.AddChoice(1, L"Rev. D")
		.AddChoice(2, L"Rev. Ds/S (rev.D with Covox)")
		.AddChoice(3, L"Rev. E")
		.SetDefault(1)
		.SetLabel(L"&Revision")
		.SetTag("revision")
		.SetReadMapping(ATUIKMKJZIDE2RevisionIndex)
		.SetWriteMapping([](ATPropertySet& props, sint32 value) {
			props.SetString("revision", ATUIKMKJZIDE2RevisionString(value));
		});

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

	view.AddCheckbox()
		.SetDefault(true)
		.SetText(L"&Enable SpartaDOS X module on boot")
		.SetTag("enablesdx");

	view.AddCheckbox()
		.SetDefault(false)
		.SetText(L"&Write protect hard disks")
		.SetTag("writeprotect");

	view.AddCheckbox()
		.SetDefault(true)
		.SetText(L"Protect &NVRAM contents against reset during clock read")
		.SetTag("nvramguard");
}

bool ATUIConfDevKMKJZIDE2(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"IDE Plus 2.0 options", ATUIBuildConfigDevKMKJZIDE2);
}
