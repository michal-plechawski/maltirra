//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2010 Avery Lee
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

#include <stdafx.h>
#include "keyboardmap.h"
#include <vd2/system/error.h>
#include <vd2/system/registry.h>
#include <vd2/system/VDString.h>
#include <vd2/Dita/accel.h>
#include "uiaccessors.h"
#include "uicommondialogs.h"
#include "uikeyboard.h"
#include <at/atui/uicommandmanager.h>
#include <windows.h>

extern ATUICommandManager g_ATUICommandMgr;

static ATKeyboardLayout g_ATKeyboardLayout;
static ATKeyboardAccelerators g_ATKeyboardAccelerators;

bool ATUIGetScanCodeForCharacter32(uint32 character, uint32& scanCode) {
	return g_ATKeyboardLayout.GetScanCodeForCharacter32(character, scanCode);
}

void ATUIInitVirtualKeyMap(const ATUIKeyboardOptions& options) {
 g_ATKeyboardLayout.Rebuild(options);
}

bool ATUIGetScanCodeForVirtualKey(uint32 virtualKey, bool alt, bool ctrl, bool shift, bool extended, uint32& scanCode) {
	return g_ATKeyboardLayout.GetScanCodeForVirtualKey(virtualKey, alt, ctrl, shift, extended, scanCode);
}

void ATUIGetCustomKeyMap(vdfastvector<uint32>& mappings) {
 g_ATKeyboardLayout.GetCustomMap(mappings);
}

void ATUISetCustomKeyMap(const uint32 *mappings, size_t count) {
	g_ATKeyboardLayout.SetCustomMap(mappings, count);
}


void ATUIInitDefaultAccelTables() {
	g_ATKeyboardAccelerators.ResetDefaults();
}

void ATUILoadAccelTables() {
	vdfastvector<VDAccelToCommandEntry> commands;

	g_ATUICommandMgr.ListCommands(commands);

	VDStringA keyName;

	for(int i=0; i<kATUIAccelContextCount; ++i) {
		keyName.sprintf("AccelTables3\\%d", i);

		VDRegistryAppKey key(keyName.c_str(), false, false);

		if (key.isReady()) {
			try {
				g_ATKeyboardAccelerators.GetTables()[i].Load(key, g_ATKeyboardAccelerators.GetDefaultTables()[i], commands.data(), (uint32)commands.size());
			} catch(const MyError&) {
				// eat load error
			}
		}
	}
}

void ATUISaveAccelTables() {
	VDStringA keyName;

	for(int i=0; i<kATUIAccelContextCount; ++i) {
		keyName.sprintf("AccelTables3\\%d", i);

		VDRegistryAppKey key(keyName.c_str());
		g_ATKeyboardAccelerators.GetTables()[i].Save(key, g_ATKeyboardAccelerators.GetDefaultTables()[i]);
	}
}

const VDAccelTableDefinition *ATUIGetDefaultAccelTables() {
	return g_ATKeyboardAccelerators.GetDefaultTables();
}

VDAccelTableDefinition *ATUIGetAccelTables() {
	return g_ATKeyboardAccelerators.GetTables();
}

const VDAccelTableEntry *ATUIGetAccelByCommand(ATUIAccelContext context, const char *command) {
	return g_ATKeyboardAccelerators.GetByCommand(context,command);
}

uint8 ATUIGetVirtKeyMappingFlags( bool alt, bool ctrl, bool shift, bool ext, bool up) {
	return ATGetKeyboardAcceleratorModifiers(alt,ctrl,shift,ext,up);
}

const VDAccelTableEntry *ATUIFindConflictingVirtKeyMapping(uint32 vk, bool alt, bool ctrl, bool shift, bool ext, ATUIAccelContext context) {
	return g_ATKeyboardAccelerators.FindConflict(vk,alt,ctrl,shift,ext,context);
}

bool ATUIActivateVirtKeyMapping(uint32 vk, bool alt, bool ctrl, bool shift, bool ext, bool up, ATUIAccelContext context) {
	const VDUIAccelerator accelerator { vk,ATGetKeyboardAcceleratorModifiers(alt,ctrl,shift,ext,up) };
	const ATKeyboardAcceleratorMatch match=g_ATKeyboardAccelerators.Resolve(context,accelerator);
	if(match.mpEntry) {
		try {
			g_ATUICommandMgr.ExecuteCommand(match.mpEntry->mpCommand);
		} catch(const MyError& e) {
			ATUIShowError(ATUIGetNewPopupOwner(),e);
		}
	}
	return match.mbConsumed;
}
