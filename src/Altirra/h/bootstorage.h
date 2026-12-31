// Altirra - Atari 800/800XL/5200 emulator
// Copyright (C) 2009-2022 Avery Lee
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program; if not, write to the Free Software
// Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

#ifndef f_AT_BOOTSTORAGE_H
#define f_AT_BOOTSTORAGE_H

#include <vd2/system/VDString.h>
#include <constants.h>

class ATSimulator;
class IATDebugger;

constexpr uint32 kATBootUnloadDefaultMask = kATStorageTypeMask_All;

VDStringW ATBuildStorageDiscardMessage(const ATSimulator& simulator, IATDebugger *debugger, const wchar_t *prompt, bool includeUnmountables, uint32 storageTypeMask = ~uint32(0), bool includeMemory = false, ATStorageId replacementId = kATStorageId_None);
void ATUnloadStorageForBoot(ATSimulator& simulator, uint32 mask);

#endif	// f_AT_BOOTSTORAGE_H
