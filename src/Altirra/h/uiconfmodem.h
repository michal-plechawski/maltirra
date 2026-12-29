// Altirra - Atari 800/800XL/5200 emulator
// Copyright (C) 2009-2014 Avery Lee
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.

#ifndef f_AT_UICONFMODEM_H
#define f_AT_UICONFMODEM_H

#include <uiconfgeneric.h>
#include <vd2/system/function.h>

IATUIConfigStringDropDownView& ATUIAddModemTermType(IATUIConfigView& view);
void ATUIAddModemNetworkMode(IATUIConfigView& view);
void ATUIAddModemCommonSettings(IATUIConfigView& view, bool includeUnthrottled, bool includeNetworkMode, vdfunction<void(IATUIConfigView&)> addExtra = {}, bool enableUnthrottled = true);

#endif
