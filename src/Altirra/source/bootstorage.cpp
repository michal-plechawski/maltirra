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

#include <algorithm>
#include <bootstorage.h>
#include <simulator.h>
#include <debugger.h>

VDStringW ATBuildStorageDiscardMessage(const ATSimulator& simulator, IATDebugger *debugger, const wchar_t *prompt, bool includeUnmountables, uint32 storageTypeMask, bool includeMemory, ATStorageId replacementId) {
	typedef vdfastvector<ATStorageId> DirtyIds;
	DirtyIds dirtyIds;

	typedef vdfastvector<ATDebuggerStorageId> DbgDirtyIds;
	DbgDirtyIds dbgDirtyIds;

	simulator.GetDirtyStorage(dirtyIds, storageTypeMask);
	if (replacementId != kATStorageId_None && simulator.IsStorageDirty(replacementId))
		dirtyIds.push_back(replacementId);

	if (includeUnmountables && debugger)
		debugger->GetDirtyStorage(dbgDirtyIds);

	if (dirtyIds.empty() && dbgDirtyIds.empty())
		return VDStringW();

	std::sort(dirtyIds.begin(), dirtyIds.end());
	dirtyIds.erase(std::unique(dirtyIds.begin(), dirtyIds.end()), dirtyIds.end());
	std::sort(dbgDirtyIds.begin(), dbgDirtyIds.end());

	VDStringW msg;
	msg = L"The following modified items have not been saved:\n\n";

	if (includeMemory)
		msg += L"\tContents of emulation memory\n";

	for(DirtyIds::const_iterator it(dirtyIds.begin()), itEnd(dirtyIds.end()); it != itEnd; ++it) {
		const ATStorageId id = *it;
		const uint32 type = id & kATStorageId_TypeMask;
		const uint32 unit = id & kATStorageId_UnitMask;

		switch(type) {
			case kATStorageId_Cartridge:
				msg += L"\tCartridge";
				if (unit)
					msg.append_sprintf(L" %u", unit + 1);
				break;

			case kATStorageId_Disk:
				msg.append_sprintf(L"\tDisk (D%u:)", unit + 1);
				break;

			case kATStorageId_Tape:
				msg += L"\tTape";
				break;

			case kATStorageId_Firmware:
				switch(unit) {
					case 0: msg += L"\tIDE main firmware"; break;
					case 1: msg += L"\tIDE SDX firmware"; break;
					case 2: msg += L"\tUltimate1MB firmware"; break;
					case 3: msg += L"\tRapidus flash firmware"; break;
					case 4: msg += L"\tRapidus PBI firmware"; break;
				}
				break;
		}

		msg += '\n';
	}

	for(DbgDirtyIds::const_iterator it(dbgDirtyIds.begin()), itEnd(dbgDirtyIds.end()); it != itEnd; ++it) {
		switch(*it) {
			case kATDebuggerStorageId_CustomSymbols:
				msg += L"\tDebugger: Custom Symbols\n";
				break;

			default:
				break;
		}
	}

	msg += L'\n';
	msg += prompt;
	return msg;
}

void ATUnloadStorageForBoot(ATSimulator& simulator, uint32 mask) {
	simulator.UnloadAll(mask);
}
