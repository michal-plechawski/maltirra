// Altirra - Atari 800/800XL/5200 emulator
// Copyright (C) 2009-2015 Avery Lee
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

#include <settingsdebugging.h>
#include <debugger.h>
#include <simulator.h>
#include <vd2/system/registry.h>
#include <at/atcore/enumparse.h>

void ATSettingsExchangeDebugging(ATSimulator& simulator,IATDebugger *debugger,bool write,VDRegistryKey& key,const vdfunction<void()>& syncCPUHistoryState) {
	ATCPUEmulator& cpu=simulator.GetCPU();

	if(write) {
		key.setBool("Memory: Randomize on EXE load",simulator.IsRandomFillEXEEnabled());
		key.setBool("CPU: History enabled",cpu.IsHistoryEnabled());
		key.setBool("CPU: Pathfinding enabled",cpu.IsPathfindingEnabled());
		key.setBool("CPU: Stop on BRK",cpu.GetStopOnBRK());
		key.setBool("Debugger: Auto-reload firmware",simulator.IsROMAutoReloadEnabled());
		key.setBool("Debugger: Auto-load OS ROM symbols",simulator.IsAutoLoadKernelSymbolsEnabled());

		if(debugger) {
			key.setBool("Debugger: Break on EXE run address",debugger->IsBreakOnEXERunAddrEnabled());
			key.setString("Debugger: Pre-start symbol load mode",ATEnumToString(debugger->GetSymbolLoadMode(false)));
			key.setString("Debugger: Post-start symbol load mode",ATEnumToString(debugger->GetSymbolLoadMode(true)));
			key.setString("Debugger: Script auto-load mode",ATEnumToString(debugger->GetScriptAutoLoadMode()));
			key.setBool("Debugger: Auto-load system symbols",debugger->IsAutoLoadSystemSymbolsEnabled());
			key.setBool("Debugger: Debug link enabled",debugger->GetDebugLinkEnabled());
		}
	} else {
		simulator.SetRandomFillEXEEnabled(key.getBool("Memory: Randomize on EXE load",simulator.IsRandomFillEXEEnabled()));
		cpu.SetHistoryEnabled(key.getBool("CPU: History enabled",cpu.IsHistoryEnabled()));
		cpu.SetPathfindingEnabled(key.getBool("CPU: Pathfinding enabled",cpu.IsPathfindingEnabled()));
		cpu.SetStopOnBRK(key.getBool("CPU: Stop on BRK",cpu.GetStopOnBRK()));
		simulator.SetROMAutoReloadEnabled(key.getBool("Debugger: Auto-reload firmware",simulator.IsROMAutoReloadEnabled()));
		simulator.SetAutoLoadKernelSymbolsEnabled(key.getBool("Debugger: Auto-load OS ROM symbols",simulator.IsAutoLoadKernelSymbolsEnabled()));

		if(syncCPUHistoryState)
			syncCPUHistoryState();

		if(debugger) {
			debugger->SetBreakOnEXERunAddrEnabled(key.getBool("Debugger: Break on EXE run address",debugger->IsBreakOnEXERunAddrEnabled()));

			VDStringA value;
			key.getString("Debugger: Pre-start symbol load mode",value);
			debugger->SetSymbolLoadMode(false,ATParseEnum<ATDebuggerSymbolLoadMode>(value).mValue);

			value.clear();
			key.getString("Debugger: Post-start symbol load mode",value);
			debugger->SetSymbolLoadMode(true,ATParseEnum<ATDebuggerSymbolLoadMode>(value).mValue);

			value.clear();
			key.getString("Debugger: Script auto-load mode",value);
			debugger->SetScriptAutoLoadMode(ATParseEnum<ATDebuggerScriptAutoLoadMode>(value).mValue);

			debugger->SetAutoLoadSystemSymbols(key.getBool("Debugger: Auto-load system symbols",debugger->IsAutoLoadSystemSymbolsEnabled()));
			debugger->SetDebugLinkEnabled(key.getBool("Debugger: Debug link enabled",false));
		}
	}
}
