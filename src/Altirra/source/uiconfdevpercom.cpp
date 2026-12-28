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
//
//	You should have received a copy of the GNU General Public License
//	along with this program; if not, write to the Free Software
//	Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

#include <at/atcore/propertyset.h>
#include <uiconfgeneric.h>

namespace {
constexpr const char *kATUIPercomDriveTypeTags[] = {
	"drivetype0", "drivetype1", "drivetype2", "drivetype3"
};

void ATUIBuildPercomDriveTypes(IATUIConfigView& view) {
	for (uint32 i = 0; i < 4; ++i) {
		const wchar_t label[] = { L'D', L'r', L'i', L'v', L'e', L' ', (wchar_t)(L'1' + i), 0 };
		auto& drive = view.AddIntDropDown();
		drive
			.AddChoice(0, L"None")
			.AddChoice(1, L"5.25\" (40 track)")
			.AddChoice(2, L"5.25\" (80 track)")
			.SetDefault(i ? 0 : 1)
			.SetLabel(label)
			.SetTag(kATUIPercomDriveTypeTags[i])
			.SetReadMapping([key = kATUIPercomDriveTypeTags[i], defaultValue = i ? 0 : 1](const ATPropertySet& props) {
				const uint32 value = props.GetUint32(key, (uint32)defaultValue);
				return value <= 2 ? (sint32)value : defaultValue;
			})
			.SetWriteMapping([key = kATUIPercomDriveTypeTags[i]](ATPropertySet& props, sint32 value) {
				props.SetUint32(key, (uint32)value);
			});
	}
}

void ATUIBuildPercomRFDDriveId(IATUIConfigView& view) {
	auto& id = view.AddIntDropDown();
	for (sint32 i = 0; i < 8; ++i) {
		const wchar_t label[] = {
			L'D', L'r', L'i', L'v', L'e', L' ', (wchar_t)(L'1' + i),
			L' ', L'(', L'D', (wchar_t)(L'1' + i), L':', L')', 0
		};
		id.AddChoice(i, label);
	}
	id.SetDefault(0)
		.SetLabel(L"&Starting drive ID")
		.SetTag("id")
		.SetReadMapping([](const ATPropertySet& props) {
			return (sint32)(props.GetUint32("id", 0) & 7);
		})
		.SetWriteMapping([](ATPropertySet& props, sint32 value) {
			props.SetUint32("id", (uint32)value);
		});
}

void ATUIBuildPercomFDCType(IATUIConfigView& view, bool atspd) {
	auto& fdc = view.AddIntDropDown();
	if (atspd) {
		fdc
			.AddChoice(0, L"1791 (side compare optional)")
			.AddChoice(1, L"1795 (side compare always on)")
			.SetDefault(0)
			.SetLabel(L"&FDC type")
			.SetTag("fdc")
			.SetReadMapping([](const ATPropertySet& props) {
				return props.GetBool("use1795", false) ? 1 : 0;
			})
			.SetWriteMapping([](ATPropertySet& props, sint32 value) {
				props.SetBool("use1795", value != 0);
			});
	} else {
		fdc
			.AddChoice(0, L"1771+1791 (double density, side compare optional)")
			.AddChoice(1, L"1771+1795 (double density, side compare always on)")
			.AddChoice(2, L"1771 (single density only)")
			.SetDefault(0)
			.SetLabel(L"&FDC type")
			.SetTag("fdc")
			.SetReadMapping([](const ATPropertySet& props) {
				const bool use1795 = props.GetBool("use1795", false);
				const bool doubleDensity = props.GetBool("ddcapable", true);
				return !doubleDensity ? 2 : use1795 ? 1 : 0;
			})
			.SetWriteMapping([](ATPropertySet& props, sint32 value) {
				props.SetBool("use1795", value == 1);
				props.SetBool("ddcapable", value != 2);
			});
	}
}
}

void ATUIBuildConfigDevPercomRFD(IATUIConfigView& view) {
	ATUIBuildPercomRFDDriveId(view);
	ATUIBuildPercomDriveTypes(view);
}

void ATUIBuildConfigDevPercomAT(IATUIConfigView& view) {
	ATUIBuildPercomFDCType(view, false);
	ATUIBuildPercomDriveTypes(view);
}

void ATUIBuildConfigDevPercomATSPD(IATUIConfigView& view) {
	ATUIBuildPercomFDCType(view, true);
	ATUIBuildPercomDriveTypes(view);
}

bool ATUIConfDevPercomRFD(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"Percom RFD-40S1 options", ATUIBuildConfigDevPercomRFD);
}

bool ATUIConfDevPercomAT(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"Percom AT-88S1 options", ATUIBuildConfigDevPercomAT);
}

bool ATUIConfDevPercomATSPD(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"Percom AT-88S1 options", ATUIBuildConfigDevPercomATSPD);
}
