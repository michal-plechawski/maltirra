//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2019 Avery Lee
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

#include <algorithm>
#include <at/atcore/propertyset.h>
#include <uiconfgeneric.h>

void ATUIBuildConfigDevXEP80(IATUIConfigView& view) {
	auto& port = view.AddIntDropDown();
	port
		.AddChoice(1, L"Port 1")
		.AddChoice(2, L"Port 2 (default)")
		.AddChoice(3, L"Port 3 (400/800 only)")
		.AddChoice(4, L"Port 4 (400/800 only)")
		.SetDefault(2)
		.SetLabel(L"&Controller port")
		.SetTag("port");
	port.SetReadMapping([](const ATPropertySet& props) {
		const uint32 storedPort=props.GetUint32("port",2);
		return (sint32)(std::min<uint32>(storedPort-1,3)+1);
	});
}

bool ATUIConfDevXEP80(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"XEP80 Options", ATUIBuildConfigDevXEP80);
}
