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

#include <stdafx.h>
#include <utility>
#include <vd2/system/bitmath.h>
#include <vd2/system/date.h>
#include <vd2/system/error.h>
#include <vd2/system/filesys.h>
#include <vd2/system/hash.h>
#include <vd2/system/math.h>
#include <vd2/system/registry.h>
#include <vd2/system/time.h>
#include <vd2/VDDisplay/displaytypes.h>
#include <at/ataudio/audiooutput.h>
#include <at/atcore/media.h>
#include <at/atcore/enumparseimpl.h>
#include <at/atio/cassetteimage.h>
#include <at/atio/image.h>
#include <at/atui/uimanager.h>
#include "audiosampleplayer.h"
#include "autosavemanager.h"
#include "cartridge.h"
#include "cassette.h"
#include "debugger.h"
#include "devicemanager.h"
#include "disk.h"
#include "firmwaremanager.h"
#include "ide.h"
#include "idephysdisk.h"
#include "inputcontroller.h"
#include "inputdefs.h"
#include "inputmanager.h"
#include "joystick.h"
#include "settings.h"
#include "settingsmachine.h"
#include "settingsinputmaps.h"
#include "settingsdevices.h"
#include "settingsmedia.h"
#include "settingsacceleration.h"
#include "settingsdebugging.h"
#include "settingssound.h"
#include "settingsinput.h"
#include "settingsview.h"
#include "settingssession.h"
#include "settingscolor.h"
#include "simulator.h"
#include "uiaccessors.h"
#include "uiconfirm.h"
#include "uikeyboard.h"
#include "uimenu.h"
#include "uiportmenus.h"
#include "uitypes.h"

extern ATSimulator g_sim;
extern ATUIKeyboardOptions g_kbdOpts;
extern ATUIManager g_ATUIManager;

void ATSyncCPUHistoryState();
void ATUIUpdateSpeedTiming();
void ATUIResizeDisplay();

///////////////////////////////////////////////////////////////////////////

void ATSettingsExchangeView(bool write, VDRegistryKey& key) {
	ATSettingsViewHost host;
	host.mpGetFilterMode = ATUIGetDisplayFilterMode;
	host.mpSetFilterMode = ATUISetDisplayFilterMode;
	host.mpGetFilterSharpness = ATUIGetViewFilterSharpness;
	host.mpSetFilterSharpness = ATUISetViewFilterSharpness;
	host.mpGetStretchMode = ATUIGetDisplayStretchMode;
	host.mpSetStretchMode = ATUISetDisplayStretchMode;
	host.mpGetDisplayIndicators = ATUIGetDisplayIndicators;
	host.mpSetDisplayIndicators = ATUISetDisplayIndicators;
	host.mpGetIndicatorMargin = ATUIGetDisplayPadIndicators;
	host.mpSetIndicatorMargin = ATUISetDisplayPadIndicators;
	host.mpGetPointerAutoHide = ATUIGetPointerAutoHide;
	host.mpSetPointerAutoHide = ATUISetPointerAutoHide;
	host.mpGetConstrainPointerFullscreen = ATUIGetConstrainMouseFullScreen;
	host.mpSetConstrainPointerFullscreen = ATUISetConstrainMouseFullScreen;
	host.mpGetTargetPointerVisible = ATUIGetTargetPointerVisible;
	host.mpSetTargetPointerVisible = ATUISetTargetPointerVisible;
	host.mpGetPadBoundsVisible = ATUIGetDrawPadBoundsEnabled;
	host.mpSetPadBoundsVisible = ATUISetDrawPadBoundsEnabled;
	host.mpGetPadPointersVisible = ATUIGetDrawPadPointersEnabled;
	host.mpSetPadPointersVisible = ATUISetDrawPadPointersEnabled;
	host.mpGetZoom = ATUIGetDisplayZoom;
	host.mpSetZoom = ATUISetDisplayZoom;
	host.mpGetMenuAutoHide = ATUIIsMenuAutoHideEnabled;
	host.mpSetMenuAutoHide = ATUISetMenuAutoHideEnabled;
	host.mpGetShowFPS = ATUIGetShowFPS;
	host.mpSetShowFPS = ATUISetShowFPS;
	host.mpGetAltViewEnabled = ATUIGetAltViewEnabled;
	host.mpSetAltViewEnabled = ATUISetAltViewEnabled;
	host.mpGetAltViewAutoswitchingEnabled = ATUIGetAltViewAutoswitchingEnabled;
	host.mpSetAltViewAutoswitchingEnabled = ATUISetAltViewAutoswitchingEnabled;
	host.mpGetCustomEffectPath = [] { return VDStringW(g_ATUIManager.GetCustomEffectPath()); };
	host.mpSetCustomEffectPath = [](const wchar_t *path, bool apply) { g_ATUIManager.SetCustomEffectPath(path, apply); };
	host.mpGetPanOffset = ATUIGetDisplayPanOffset;
	host.mpSetPanOffset = [](vdfloat2 value) { ATUISetDisplayPanOffset(value); };
	host.mpGetAltOutputName = [] { return VDStringA(ATUIGetCurrentAltOutputName()); };
	host.mpSetAltOutputName = ATUISetCurrentAltOutputName;
	host.mpResizeDisplay = ATUIResizeDisplay;
	ATSettingsExchangeView(g_sim, write, key, host);
}

void ATSettingsExchangeSpeed(bool write, VDRegistryKey& key) {
	ATSettingsSpeedSessionHost host;
	host.mpGetSpeedModifier = ATUIGetSpeedModifier;
	host.mpSetSpeedModifier = ATUISetSpeedModifier;
	host.mpGetFrameRateMode = ATUIGetFrameRateMode;
	host.mpSetFrameRateMode = ATUISetFrameRateMode;
	host.mpGetAdaptiveVSync = ATUIGetFrameRateVSyncAdaptive;
	host.mpSetAdaptiveVSync = ATUISetFrameRateVSyncAdaptive;
	host.mpGetTurbo = ATUIGetTurbo;
	host.mpSetTurbo = ATUISetTurbo;
	ATSettingsExchangeSpeedSession(g_sim, write, key, host);
}

void ATSettingsExchangeInput(bool write, VDRegistryKey& key) {
	ATSettingsInputHostServices host;
	host.mpGetMouseAutoCapture = ATUIGetMouseAutoCapture;
	host.mpSetMouseAutoCapture = ATUISetMouseAutoCapture;
	host.mpGetRawInputEnabled = ATUIGetRawInputEnabled;
	host.mpSetRawInputEnabled = ATUISetRawInputEnabled;
	host.mpGetCustomKeyMap = ATUIGetCustomKeyMap;
	host.mpSetCustomKeyMap = ATUISetCustomKeyMap;
	host.mpRebuildKeyboardMap = ATUIInitVirtualKeyMap;
	ATSettingsExchangeInput(g_sim, g_kbdOpts, host, write, key);
}

void ATSettingsExchangeInputMaps(bool write, VDRegistryKey& key) {
	ATSettingsExchangeInputMapDefinitions(*g_sim.GetInputManager(), write, key);
}

void ATSettingsExchangeHardware(bool write, VDRegistryKey& key) {
	ATSettingsExchangeMachineHardware(g_sim, write, key);
}

void ATSettingsExchangeFirmware(bool write, VDRegistryKey& key) {
	ATSettingsExchangeMachineFirmware(g_sim, write, key);
}

void ATSettingsExchangeAcceleration(bool write, VDRegistryKey& key) {
	ATSettingsAccelerationHost host;
	host.mpGetEnhancedTextMode = ATUIGetEnhancedTextMode;
	host.mpSetEnhancedTextMode = ATUISetEnhancedTextMode;
	ATSettingsExchangeAcceleration(g_sim, write, key, host);
}

void ATSettingsExchangeColor(bool write, VDRegistryKey& key) {
	ATSettingsExchangeGTIAColors(g_sim.GetGTIA(), write, key);
}

void ATSettingsExchangeSound(bool write, VDRegistryKey& key) {
	ATSettingsExchangeAudio(g_sim, write, key);
}

void ATSettingsExchangeEnvironment(bool write, VDRegistryKey& key) {
	ATSettingsEnvironmentSessionHost host;
	host.mpGetPauseWhenInactive = ATUIGetPauseWhenInactive;
	host.mpSetPauseWhenInactive = ATUISetPauseWhenInactive;
	host.mpGetResetFlags = ATUIGetResetFlags;
	host.mpSetResetFlags = ATUISetResetFlags;
	host.mpGetWindowCaptionTemplate = [] { const char *value = ATUIGetWindowCaptionTemplate(); return std::string(value ? value : ""); };
	host.mpSetWindowCaptionTemplate = [](const std::string& value) { ATUISetWindowCaptionTemplate(value.c_str()); };
	ATSettingsExchangeEnvironmentSession(write, key, host);
}

void ATSettingsExchangeBoot(bool write, VDRegistryKey& key) {
	ATSettingsBootSessionHost host;
	host.mpGetBootUnloadStorageMask = ATUIGetBootUnloadStorageMask;
	host.mpSetBootUnloadStorageMask = ATUISetBootUnloadStorageMask;
	ATSettingsExchangeBootSession(g_sim, write, key, host);
}

void ATSettingsExchangeDebugging(bool write, VDRegistryKey& key) {
	ATSettingsExchangeDebugging(g_sim, ATGetDebugger(), write, key, [] { ATSyncCPUHistoryState(); });
}

void ATSettingsExchangeDevices(bool write, VDRegistryKey& key) {
	ATSettingsExchangeDeviceTree(g_sim, write, key);
}

void ATSettingsExchangeStartupConfig(bool write, VDRegistryKey& key) {
	ATSettingsExchangeMachineStartupConfig(g_sim, write, key);
}

///////////////////////////////////////////////////////////////////////////

void ATSettingsExchangeMountedImages(bool write, VDRegistryKey& key) {
	ATSettingsExchangeMountedMedia(g_sim, write, key);
}

///////////////////////////////////////////////////////////////////////////

namespace {
	static const char *kSettingNamesROMImages[]={
		"OS-A",
		"OS-B",
		"XL",
		"XEGS",
		"Other",
		"5200",
		"Basic",
		"Game",
		"KMKJZIDE",
		"KMKJZIDEV2",
		"KMKJZIDEV2_SDX",
		"SIDE_SDX",
		"1200XL",
		"MyIDEII",
		"Ultimate1MB"
	};
}

void LoadBaselineSettings() {
	g_sim.GetDeviceManager()->RemoveAllDevices(false);

	g_sim.SetKernel(0);

	const uint32 profileId = ATSettingsGetCurrentProfileId();

	if (profileId == ATGetDefaultProfileId(kATDefaultProfile_XL)) {
		g_sim.SetHardwareMode(kATHardwareMode_800XL);
		g_sim.SetMemoryMode(kATMemoryMode_320K);
	} else if (profileId == ATGetDefaultProfileId(kATDefaultProfile_XEGS)) {
		g_sim.SetHardwareMode(kATHardwareMode_XEGS);
		g_sim.SetMemoryMode(kATMemoryMode_64K);
	} else if (profileId == ATGetDefaultProfileId(kATDefaultProfile_800)) {
		g_sim.SetHardwareMode(kATHardwareMode_800);
		g_sim.SetMemoryMode(kATMemoryMode_320K);
	} else if (profileId == ATGetDefaultProfileId(kATDefaultProfile_1200XL)) {
		g_sim.SetHardwareMode(kATHardwareMode_1200XL);
		g_sim.SetMemoryMode(kATMemoryMode_64K);
	} else if (profileId == ATGetDefaultProfileId(kATDefaultProfile_5200)) {
		g_sim.SetHardwareMode(kATHardwareMode_5200);
		g_sim.SetMemoryMode(kATMemoryMode_16K);

		g_sim.LoadCartridge5200Default();
	} else {
		g_sim.SetHardwareMode(kATHardwareMode_800XL);
		g_sim.SetMemoryMode(kATMemoryMode_320K);
	}

	g_sim.SetBASICEnabled(false);
	g_sim.SetVideoStandard(kATVideoStandard_NTSC);
	g_sim.SetCassetteSIOPatchEnabled(true);
	g_sim.SetCassetteAutoBootEnabled(true);
	g_sim.SetFPPatchEnabled(false);
	g_sim.SetFastBootEnabled(true);
	g_sim.SetDiskSIOPatchEnabled(true);
	g_sim.SetDiskSIOOverrideDetectEnabled(false);
	g_sim.SetSIOPatchEnabled(true);
	g_sim.SetSIOPBIPatchEnabled(false);
	g_sim.SetCIOPBIPatchEnabled(false);

	for(int i=0; i<15; ++i) {
		ATDiskInterface& diskIf = g_sim.GetDiskInterface(i);
		diskIf.SetAccurateSectorTimingEnabled(false);
		diskIf.SetDriveSoundsEnabled(false);

		ATDiskEmulator& disk = g_sim.GetDiskDrive(i);
		disk.SetEmulationMode(kATDiskEmulationMode_Generic);
	}

	g_sim.SetDualPokeysEnabled(false);

	ATUISetEnhancedTextMode(kATUIEnhancedTextMode_None);

	g_sim.SetMemoryClearMode(kATMemoryClearMode_DRAM1);
	g_kbdOpts.mbRawKeys = true;
	g_sim.SetKeyboardPresent(true);
	g_sim.SetForcedSelfTest(false);
}

void ATSettingsExchangeFullScreen(bool write, VDRegistryKey& key) {
	ATSettingsFullscreenSessionHost host;
	host.mpGetFullscreen = ATUIGetFullscreen;
	host.mpSetFullscreen = ATSetFullscreen;
	ATSettingsExchangeFullscreenSession(write, key, host);
}

namespace {
	struct ProfileCategoryHandler {
		ATSettingsCategory mCategory;
		void (*mpHandler)(bool, VDRegistryKey&);
	} kHandlers[] = {
		{ kATSettingsCategory_Hardware,			ATSettingsExchangeHardware },
		{ kATSettingsCategory_Firmware,			ATSettingsExchangeFirmware },
		{ kATSettingsCategory_Acceleration,		ATSettingsExchangeAcceleration },
		{ kATSettingsCategory_Debugging,		ATSettingsExchangeDebugging },
		{ kATSettingsCategory_Devices,			ATSettingsExchangeDevices },
		{ kATSettingsCategory_StartupConfig,	ATSettingsExchangeStartupConfig },
		{ kATSettingsCategory_Environment,		ATSettingsExchangeEnvironment },
		{ kATSettingsCategory_Color,			ATSettingsExchangeColor },
		{ kATSettingsCategory_View,				ATSettingsExchangeView },
		{ kATSettingsCategory_InputMaps,		ATSettingsExchangeInputMaps },	// must be before input to load selections
		{ kATSettingsCategory_Input,			ATSettingsExchangeInput },
		{ kATSettingsCategory_Speed,			ATSettingsExchangeSpeed },
		{ kATSettingsCategory_MountedImages,	ATSettingsExchangeMountedImages },
		{ kATSettingsCategory_FullScreen,		ATSettingsExchangeFullScreen },
		{ kATSettingsCategory_Sound,			ATSettingsExchangeSound },
		{ kATSettingsCategory_Boot,				ATSettingsExchangeBoot },
	};
}

void ATInitSettingsHostServices() {
	ATSettingsHostServices services;
	services.mpExchangeCategory = [](bool write, ATSettingsCategory category, VDRegistryKey& key) {
		for (const auto& entry : kHandlers) {
			if (entry.mCategory == category) {
				entry.mpHandler(write, key);
				return;
			}
		}
	};
	services.mpAfterLoad = [] { ATReloadPortMenus(); ATUIUpdateSpeedTiming(); };
	services.mpColdReset = [] { g_sim.ColdReset(); };
	ATSettingsSetHostServices(std::move(services));
}
