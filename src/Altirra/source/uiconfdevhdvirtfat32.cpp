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

void ATUIBuildConfigDevHDVirtFAT32(IATUIConfigView& view) {
	view.AddPath()
		.SetLabel(L"&Path")
		.SetRequired(true)
		.SetDirectory()
		.SetBrowseKey(0x76666174) // 'vfat', shared with the original directory dialog.
		.SetBrowseCaption(L"Select path to map")
		.SetTag("path");
}

bool ATUIConfDevHDVirtFAT32(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"Virtual FAT16/FAT32 disk image setup", ATUIBuildConfigDevHDVirtFAT32);
}
