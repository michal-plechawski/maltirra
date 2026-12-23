//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2008-2011 Avery Lee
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

#include <algorithm>
#include <vd2/system/debug.h>
#include <vd2/system/vdstl.h>
#include <vd2/system/registry.h>
#include <at/atcore/media.h>
#include "options.h"
#include "oshelper.h"

uint32 g_ATOptionsSaveSuspended;

ATOptionsData::ATOptionsData()
	: mbDisplayD3D9(true)
	, mbDisplay3D(true)
	, mbDisplay16Bit(false)
	, mbDisplayAccelScreenFX(true)
	, mbDisplayCustomRefresh(false)
	, mbSingleInstance(false)
	, mbPauseDuringMenu(false)
	, mbLaunchAutoProfile(true)
	, mThemeScale(100)
	, mbDarkTheme(false)
	, mErrorMode(kATErrorMode_Dialog)
	, mbFullScreenBorderless(true)
	, mFullScreenWidth(0)
	, mFullScreenHeight(0)
	, mFullScreenRefreshRate(0)
	, mDefaultWriteMode(kATMediaWriteMode_VRWSafe)
	, mEfficiencyMode(ATProcessEfficiencyMode::Default)
	, mbCompatEnable(true)
	, mbCompatEnableInternalDB(true)
	, mbCompatEnableExternalDB(false)
	, mCompatExternalDBPath()
	, mbPollDirectories(false)
{
}

void ATOptionsExchange(VDRegistryKey& key, bool write, const char *name, bool& val) {
	if (write)
		key.setBool(name, val);
	else
		val = key.getBool(name, val);
}

void ATOptionsExchange(VDRegistryKey& key, bool write, const char *name, uint32& val) {
	if (write)
		key.setInt(name, val);
	else
		val = key.getInt(name, val);
}

void ATOptionsExchange(VDRegistryKey& key, bool write, const char *name, sint32& val) {
	if (write)
		key.setInt(name, val);
	else
		val = key.getInt(name, val);
}

void ATOptionsExchange(VDRegistryKey& key, bool write, const char *name, VDStringA& val) {
	if (write)
		key.setString(name, val.c_str());
	else
		key.getString(name, val);
}

void ATOptionsExchange(VDRegistryKey& key, bool write, const char *name, VDStringW& val) {
	if (write)
		key.setString(name, val.c_str());
	else
		key.getString(name, val);
}

template<class T>
void ATOptionsExchangeEnum(VDRegistryKey& key, bool write, const char *name, T& val) {
	if (write)
		key.setString(name, ATEnumToString(val));
	else {
		VDStringW str;
		key.getString(name, str);
		val = ATParseEnum<T>(str).mValue;
	}
}

template<class T>
void ATOptionsExchangeEnum(VDRegistryKey& key, bool write, const char *name, T& val, T limit) {
	if (write)
		key.setInt(name, val);
	else
		val = (T)key.getEnumInt(name, limit, val);
}

void ATOptionsExchange(VDRegistryKey& key, bool write, ATOptions& opts) {
	ATOptionsExchange(key, write, "Startup: Reuse program instance", opts.mbSingleInstance);
	ATOptionsExchange(key, write, "Display: Direct3D9", opts.mbDisplayD3D9);
	ATOptionsExchange(key, write, "Display: 3D", opts.mbDisplay3D);
	ATOptionsExchange(key, write, "Display: Use 16-bit surfaces", opts.mbDisplay16Bit);
	ATOptionsExchange(key, write, "Display: Accelerate screen FX", opts.mbDisplayAccelScreenFX);
	ATOptionsExchange(key, write, "Display: Use seamless custom refresh rate", opts.mbDisplayCustomRefresh);
	ATOptionsExchangeEnum(key, write, "Simulator: Error mode", opts.mErrorMode, kATErrorModeCount);
	ATOptionsExchange(key, write, "Display: Full screen mode width", opts.mFullScreenWidth);
	ATOptionsExchange(key, write, "Display: Full screen mode height", opts.mFullScreenHeight);
	ATOptionsExchange(key, write, "Display: Full screen mode refresh rate", opts.mFullScreenRefreshRate);
	ATOptionsExchange(key, write, "Display: Borderless mode", opts.mbFullScreenBorderless);
	ATOptionsExchange(key, write, "Flash: SIC! cartridge flash mode", opts.mSICFlashChip);
	ATOptionsExchange(key, write, "Flash: Ultimate1MB flash mode", opts.mU1MBFlashChip);
	ATOptionsExchange(key, write, "Flash: Maxflash 1Mb flash mode", opts.mMaxflash1MbFlashChip);
	ATOptionsExchange(key, write, "Flash: Maxflash 8Mb flash mode", opts.mMaxflash8MbFlashChip);
	ATOptionsExchange(key, write, "UI: Theme scale factor", opts.mThemeScale);
	ATOptionsExchange(key, write, "UI: Use dark theme", opts.mbDarkTheme);
	ATOptionsExchange(key, write, "UI: Pause during menus", opts.mbPauseDuringMenu);
	ATOptionsExchange(key, write, "UI: Launch with automatic profile", opts.mbLaunchAutoProfile);
	ATOptionsExchangeEnum(key, write, "Media: Default write mode", opts.mDefaultWriteMode, (ATMediaWriteMode)(kATMediaWriteMode_All + 1));

	ATOptionsExchange(key, write, "CompatDB: Enable", opts.mbCompatEnable);
	ATOptionsExchange(key, write, "CompatDB: Enable internal DB", opts.mbCompatEnableInternalDB);
	ATOptionsExchange(key, write, "CompatDB: Enable external DB", opts.mbCompatEnableExternalDB);
	ATOptionsExchange(key, write, "CompatDB: External DB path", opts.mCompatExternalDBPath);

	ATOptionsExchange(key, write, "System: Force directory change polling", opts.mbPollDirectories);
	ATOptionsExchangeEnum(key, write, "System: Efficiency mode", opts.mEfficiencyMode);

	ATOptionsExchange(key, write, "Accessibility: Enable", opts.mbAccEnabled);
}

void ATOptionsLoad() {
	VDRegistryAppKey key("Settings", false);

	g_ATOptions = ATOptions();
	ATOptionsExchange(key, false, g_ATOptions);
}

void ATOptionsSave() {
	if (!g_ATOptions.mbDirty || g_ATOptionsSaveSuspended)
		return;

	VDRegistryAppKey key("Settings");

	ATOptionsExchange(key, true, g_ATOptions);
	g_ATOptions.mbDirty = false;
}

void ATOptionsSuspendSave() {
	++g_ATOptionsSaveSuspended;

	VDASSERT(g_ATOptionsSaveSuspended > 0 && g_ATOptionsSaveSuspended < 100);
}

void ATOptionsResumeSave() {
	if (!g_ATOptionsSaveSuspended)
		return;

	VDASSERT(g_ATOptionsSaveSuspended > 0 && g_ATOptionsSaveSuspended < 100);

	if (!--g_ATOptionsSaveSuspended)
		ATOptionsSave();
}

///////////////////////////////////////////////////////////////////////////

namespace {
	struct UpdateEntry {
		ATOptionsUpdateCallback mpCallback;
		void *mpData;
		uint64 mId;
	};
}

vdfastvector<UpdateEntry> g_ATOptionsUpdateEntries;
uint64 g_ATNextOptionsUpdateId = 0;

void ATOptionsAddUpdateCallback(bool runNow, ATOptionsUpdateCallback cb, void *data) {
	if (!cb)
		return;

	UpdateEntry& e = g_ATOptionsUpdateEntries.push_back();
	e.mpCallback = cb;
	e.mpData = data;
	e.mId = ++g_ATNextOptionsUpdateId;

	if (runNow)
		cb(g_ATOptions, NULL, data);
}

void ATOptionsRemoveUpdateCallback(ATOptionsUpdateCallback cb, void *data) {
	g_ATOptionsUpdateEntries.erase(
		std::remove_if(g_ATOptionsUpdateEntries.begin(), g_ATOptionsUpdateEntries.end(),
			[=](const UpdateEntry& e) { return e.mpCallback == cb && e.mpData == data; }),
		g_ATOptionsUpdateEntries.end());
}

void ATOptionsRunUpdateCallbacks(const ATOptions *prevOpts) {
	const auto pending = g_ATOptionsUpdateEntries;
	for (const auto& entry : pending) {
		// A callback may close another view, register a view, or recurse.
		// IDs distinguish a removed registration from a newly added replacement.
		if (std::any_of(g_ATOptionsUpdateEntries.begin(), g_ATOptionsUpdateEntries.end(),
			[&](const UpdateEntry& current) { return current.mId == entry.mId; }))
			entry.mpCallback(g_ATOptions, prevOpts, entry.mpData);
	}
}

///////////////////////////////////////////////////////////////////////////

ATOptions g_ATOptions;
