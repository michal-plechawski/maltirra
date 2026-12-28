//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2021 Avery Lee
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

void ATUIBuildConfigDevParFileWriter(IATUIConfigView& view) {
	view.AddPath()
		.SetRequired()
		.SetSave()
		.SetBrowseKey('prnt')
		.SetBrowseCaption(L"Select file for parallel port output")
		.SetType(L"All files\0*.*\0", nullptr)
		.SetLabel(L"Output &path")
		.SetTag("path");

	view.AddCheckbox()
		.SetText(L"Enable &text translation")
		.SetDefault(false)
		.SetTag("text_mode");
}

bool ATUIConfDevParFileWriter(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"Parallel file writer", ATUIBuildConfigDevParFileWriter);
}
