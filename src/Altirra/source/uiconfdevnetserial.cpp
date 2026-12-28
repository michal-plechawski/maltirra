//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2023 Avery Lee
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

void ATUIBuildConfigDevNetSerial(IATUIConfigView& view) {
	view.AddCheckbox()
		.SetText(L"Listen for incoming connections")
		.SetDefault(false)
		.SetTag("listen")
		.SetLabel(L"Connection mode")
		.SetHelp(L"When unchecked, connect to the remote address. When checked, wait for an incoming connection on the selected TCP port.");
	view.AddStringEdit()
		.SetDefault(L"")
		.SetTag("connect_addr")
		.SetLabel(L"Remote address");
	view.AddIntEdit()
		.SetRange(1, 65535)
		.SetDefault(9000, true)
		.SetTag("port")
		.SetLabel(L"TCP port");
	view.AddIntEdit()
		.SetRange(1, 1000000)
		.SetDefault(31250, true)
		.SetTag("baud_rate")
		.SetLabel(L"Baud rate");
}

bool ATUIConfDevNetSerial(VDGUIHandle parent, ATPropertySet& properties) {
	return ATUIShowDialogGenericConfig(parent, properties, L"Networked Serial Port", ATUIBuildConfigDevNetSerial);
}
