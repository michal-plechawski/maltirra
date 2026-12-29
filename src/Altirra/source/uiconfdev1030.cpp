// Altirra - Atari 800/800XL/5200 emulator
// Copyright (C) 2009-2011 Avery Lee
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.

#include <at/atcore/propertyset.h>
#include <uiconfgeneric.h>
#include "uiconfmodem.h"

namespace {
constexpr const wchar_t *kSioLabels[] = {
	L"None - Emulated T: handler only",
	L"Minimal - Emulated T: handler + stub loader only",
	L"Full - SIO protocol and 6502 T: handler"
};

void Build1030(IATUIConfigView& view, bool fullEmu, bool is835) {
	ATUIAddModemCommonSettings(view, !fullEmu, true, [=](IATUIConfigView& extraView) {
	if (!fullEmu && !is835) {
		auto& emulation = extraView.AddIntDropDown();
		emulation.SetLabel(L"SIO emulation").SetTag("emulevel").SetDefault(0);
		for (sint32 i = 0; i < 3; ++i)
			emulation.AddChoice(i, kSioLabels[i]);
		emulation.SetReadMapping([](const ATPropertySet& props) { return (sint32)props.GetUint32("emulevel", 0); });
		emulation.SetWriteMapping([](ATPropertySet& props, sint32 value) { props.SetUint32("emulevel", (uint32)value); });
	}
	}, false);
}
}

void ATUIBuildConfigDev1030(IATUIConfigView& view) { Build1030(view, false, false); }
void ATUIBuildConfigDev1030Full(IATUIConfigView& view) { Build1030(view, true, false); }
void ATUIBuildConfigDev835(IATUIConfigView& view) { Build1030(view, false, true); }
void ATUIBuildConfigDev835Full(IATUIConfigView& view) { Build1030(view, true, true); }

bool ATUIConfDev1030(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"835/1030/XM301 Modem Options", ATUIBuildConfigDev1030);
}
bool ATUIConfDev1030Full(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"835/1030/XM301 Modem Options", ATUIBuildConfigDev1030Full);
}
bool ATUIConfDev835(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"835/1030/XM301 Modem Options", ATUIBuildConfigDev835);
}
bool ATUIConfDev835Full(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"835/1030/XM301 Modem Options", ATUIBuildConfigDev835Full);
}
