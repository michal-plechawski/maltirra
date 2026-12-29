// Altirra - Atari 800/800XL/5200 emulator
// Copyright (C) 2009-2011 Avery Lee
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.

#include <at/atcore/propertyset.h>
#include <uiconfgeneric.h>
#include <rs232.h>
#include "uiconfmodem.h"

void ATUIBuildConfigDevSX212(IATUIConfigView& view) {
	ATUIAddModemCommonSettings(view, true, true, [](IATUIConfigView& extraView) {
	auto& rate = extraView.AddCheckbox();
	rate.SetText(L"Connect at &1200 baud").SetTag("connect_rate")
		.SetDefault(true).SetReadMapping([](const ATPropertySet& props) { return props.GetUint32("connect_rate", 1200) > 300; })
		.SetWriteMapping([](ATPropertySet& props, bool at1200) { props.SetUint32("connect_rate", at1200 ? 1200 : 300); });

	auto& emulation = extraView.AddIntDropDown();
	emulation.SetLabel(L"SIO emulation").SetTag("emulevel").SetDefault(kAT850SIOEmulationLevel_None)
		.AddChoice(kAT850SIOEmulationLevel_None, L"None - Emulated R: handler only")
		.AddChoice(kAT850SIOEmulationLevel_Full, L"Full - SIO protocol");
	emulation.SetReadMapping([](const ATPropertySet& props) {
		return props.GetUint32("emulevel", kAT850SIOEmulationLevel_None) > 0 ? kAT850SIOEmulationLevel_Full : kAT850SIOEmulationLevel_None;
	});
	emulation.SetWriteMapping([](ATPropertySet& props, sint32 value) {
		props.SetUint32("emulevel", value > 0 ? kAT850SIOEmulationLevel_Full : kAT850SIOEmulationLevel_None);
	});
	});
}

bool ATUIConfDevSX212(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"SX-212 Modem Options", ATUIBuildConfigDevSX212);
}
