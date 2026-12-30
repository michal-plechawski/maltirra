//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2015 Avery Lee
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
#include <settingssession.h>
#include <settingsvalueexchange.h>
#include <autosavemanager.h>
#include <simulator.h>
#include <uiresetflags.h>
#include <vd2/system/Error.h>
#include <vd2/system/registry.h>
#include <vd2/system/math.h>
#include <at/atcore/enumparse.h>

namespace {
void Require(bool condition,const char *message) {
	if(!condition) throw MyError("%s",message);
}
}

void ATSettingsExchangeSpeedSession(ATSimulator& simulator,bool write,VDRegistryKey& key,const ATSettingsSpeedSessionHost& host) {
	Require(write ? (host.mpGetSpeedModifier && host.mpGetFrameRateMode && host.mpGetAdaptiveVSync && host.mpGetTurbo)
		: (host.mpGetSpeedModifier && host.mpSetSpeedModifier && host.mpGetFrameRateMode && host.mpSetFrameRateMode
			&& host.mpSetAdaptiveVSync && host.mpGetTurbo && host.mpSetTurbo),
		"The speed settings exchange is missing UI callbacks.");

	if(write) {
		key.setInt("Speed: Frame rate modifier",VDRoundToInt((host.mpGetSpeedModifier()+1.0f)*100.0f));
		key.setInt("Speed: Frame rate mode",host.mpGetFrameRateMode());
		key.setInt("Speed: VSync adaptive",host.mpGetAdaptiveVSync());
		key.setBool("Turbo mode",host.mpGetTurbo());
	} else {
		const float currentModifier=host.mpGetSpeedModifier();
		host.mpSetSpeedModifier(key.getInt("Speed: Frame rate modifier",VDRoundToInt((currentModifier+1.0f)*100.0f))/100.0f-1.0f);
		const ATFrameRateMode currentFrameRate=host.mpGetFrameRateMode();
		host.mpSetFrameRateMode((ATFrameRateMode)key.getEnumInt("Speed: Frame rate mode",kATFrameRateModeCount,currentFrameRate));
		host.mpSetAdaptiveVSync(key.getBool("Speed: VSync adaptive",false));
		host.mpSetTurbo(key.getBool("Turbo mode",host.mpGetTurbo()));
	}

	IATAutoSaveManager& autosave=simulator.GetAutoSaveManager();
	ATSettingsValueExchange::Bool(write,key,"Speed: Enable rewind recording",
		[&autosave] { return autosave.GetRewindEnabled(); },
		[&autosave](bool enabled) { autosave.SetRewindEnabled(enabled); });
}

void ATSettingsExchangeEnvironmentSession(bool write,VDRegistryKey& key,const ATSettingsEnvironmentSessionHost& host) {
	Require(write ? (host.mpGetPauseWhenInactive && host.mpGetResetFlags && host.mpGetWindowCaptionTemplate)
		: (host.mpGetPauseWhenInactive && host.mpSetPauseWhenInactive && host.mpSetResetFlags && host.mpSetWindowCaptionTemplate),
		"The environment settings exchange is missing UI callbacks.");

	if(write) {
		key.setBool("Pause when inactive",host.mpGetPauseWhenInactive());
		key.setInt("Auto-reset flags",host.mpGetResetFlags());
		key.setInt("Auto-reset flag mask",kATUIResetFlag_All);
		const std::string caption=host.mpGetWindowCaptionTemplate();
		if(!caption.empty()) key.setString("Window caption template",VDTextU8ToW(VDStringSpanA(caption.c_str())).c_str());
		else key.removeValue("Window caption template");
	} else {
		host.mpSetPauseWhenInactive(key.getBool("Pause when inactive",host.mpGetPauseWhenInactive()));
		const uint32 resetFlags=(uint32)key.getInt("Auto-reset flags");
		const uint32 resetFlagMask=(uint32)key.getInt("Auto-reset flag mask");
		host.mpSetResetFlags(kATUIResetFlag_Default ^ ((kATUIResetFlag_Default ^ resetFlags) & resetFlagMask));
		VDStringW caption;
		key.getString("Window caption template",caption);
		host.mpSetWindowCaptionTemplate(VDTextWToU8(caption).c_str());
	}
}

void ATSettingsExchangeBootSession(ATSimulator& simulator,bool write,VDRegistryKey& key,const ATSettingsBootSessionHost& host) {
	Require(write ? bool(host.mpGetBootUnloadStorageMask) : bool(host.mpSetBootUnloadStorageMask),
		"The boot settings exchange is missing UI callbacks.");

	if(write) {
		key.setInt("Unload on boot types",host.mpGetBootUnloadStorageMask());
		key.setInt("Unload on boot mask",kATStorageTypeMask_All);
		key.setString("ExeLoader: Mode",ATEnumToString(simulator.GetHLEProgramLoadMode()));
		key.setBool("ExeLoader: Randomize launch delay",simulator.IsRandomProgramLaunchDelayEnabled());
	} else {
		const uint32 bootUnloadFlags=(uint32)key.getInt("Unload on boot types");
		const uint32 bootUnloadFlagMask=(uint32)key.getInt("Unload on boot mask");
		host.mpSetBootUnloadStorageMask(kATStorageTypeMask_All ^ ((kATStorageTypeMask_All ^ bootUnloadFlags) & bootUnloadFlagMask));
		VDStringA loadMode;
		key.getString("ExeLoader: Mode",loadMode);
		simulator.SetHLEProgramLoadMode(ATParseEnum<ATHLEProgramLoadMode>(loadMode).mValue);
		simulator.SetRandomProgramLaunchDelayEnabled(key.getBool("ExeLoader: Randomize launch delay",true));
	}
}

void ATSettingsExchangeFullscreenSession(bool write,VDRegistryKey& key,const ATSettingsFullscreenSessionHost& host) {
	Require(write ? bool(host.mpGetFullscreen) : bool(host.mpSetFullscreen),
		"The fullscreen settings exchange is missing UI callbacks.");
	if(write) key.setBool("Display: Full screen",host.mpGetFullscreen());
	else host.mpSetFullscreen(key.getBool("Display: Full screen"));
}
