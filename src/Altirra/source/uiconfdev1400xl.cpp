// Altirra - Atari 800/800XL/5200 emulator
// Copyright (C) 2009-2023 Avery Lee
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.

#include <at/atcore/propertyset.h>
#include <uiconfgeneric.h>
#include "uiconfmodem.h"

void ATUIBuildConfigDev1400XL(IATUIConfigView& view) {
	ATUIAddModemCommonSettings(view, true, true);
}

bool ATUIConfDev1400XL(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"1400/1450XL Modem Options", ATUIBuildConfigDev1400XL);
}
