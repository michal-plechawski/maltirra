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

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iterator>
#include <utility>
#include <vd2/system/date.h>
#include <vd2/system/error.h>
#include <vd2/system/filesys.h>
#include <vd2/system/hash.h>
#include <vd2/system/time.h>
#include <at/atcore/notifylist.h>
#include "settings.h"
#include "constants.h"

namespace {
ATSettingsHostServices g_ATSettingsHostServices;
uint64 g_ATSettingsHostGeneration = 0;
}
ATSettingsHostServices ATSettingsSetHostServices(ATSettingsHostServices services) {
	++g_ATSettingsHostGeneration;
	return std::exchange(g_ATSettingsHostServices, std::move(services));
}

bool g_ATInPortableMode;
bool g_ATSettingsMigrationScheduled;

uint32 g_ATCurrentProfileId = 0;
bool g_ATProfileTemporary = false;
bool g_ATProfileBootstrap = false;

uint32 g_ATDefaultProfileIds[kATDefaultProfileCount];

ATNotifyList<const ATSettingsLoadSaveCallback *> g_ATSettingsLoadCallbacks;
ATNotifyList<const ATSettingsLoadSaveCallback *> g_ATSettingsSaveCallbacks;

namespace {
	const wchar_t *const kCategoryTagNames[]={
		L"hardware",
		L"firmware",
		L"acceleration",
		L"debugging",
		L"devices",
		L"startupconfig",
		L"environment",
		L"color",
		L"view",
		L"inputMaps",
		L"input",
		L"speed",
		L"mountedimages",
		L"fullscreen",
		L"sound",
		L"boot",
		L"devicenvram"
	};

	static_assert((1U << vdcountof(kCategoryTagNames)) - 1 == kATSettingsCategory_AllCategories);
}

VDStringW ATSettingsCategoryMaskToTagString(ATSettingsCategory mask) {
	if (mask == kATSettingsCategory_All)
		return VDStringW(L"all");

	VDStringW s;

	for(uint32 i=0; i<vdcountof(kCategoryTagNames); ++i) {
		if (mask & (1 << i)) {
			if (!s.empty())
				s += ',';

			s += kCategoryTagNames[i];
		}
	}

	return s;
}

ATSettingsCategory ATSettingsCategoryMaskFromTagString(const wchar_t *s) {
	VDStringRefW parser(s);
	if (parser == L"all")
		return kATSettingsCategory_All;

	VDStringRefW token;
	uint32 mask = 0;

	while(!parser.empty()) {
		if (!parser.split(L',', token)) {
			token = parser;
			parser.clear();
		}

		uint32 bit = 1;
		for(const wchar_t *tag : kCategoryTagNames) {
			if (token == tag) {
				mask |= bit;
				break;
			}

			bit <<= 1;
		}
	}

	if (mask == (1 << vdcountof(kCategoryTagNames)) - 1)
		mask = kATSettingsCategory_All;

	return ATSettingsCategory(mask);
}

namespace {
	class ProfileKey : public VDRegistryAppKey {
	public:
		ProfileKey(uint32 profileId, bool write);
	};

	ProfileKey::ProfileKey(uint32 profileId, bool write)
		: VDRegistryAppKey(VDStringA().sprintf("Profiles\\%08X", profileId).c_str(), write)
	{
	}
}

void ATSettingsProfileEnum(vdfastvector<uint32>& profileIds) {
	VDRegistryAppKey key("Profiles", false);
	VDRegistryKeyIterator it(key);

	while(const char *s = it.Next()) {
		if (strlen(s) != 8)
			continue;

		int i=0;
		for(; i<8; ++i) {
			if (!isxdigit((unsigned char)s[i]))
				break;
		}

		if (i < 8)
			continue;

		const uint32 profileId = (uint32)strtoul(s, nullptr, 16);

		if (!profileId)
			continue;

		profileIds.push_back(profileId);
	}

	std::sort(profileIds.begin(), profileIds.end());
	profileIds.erase(std::unique(profileIds.begin(), profileIds.end()), profileIds.end());
}

bool ATSettingsIsValidProfile(uint32 profileId) {
	ProfileKey key(profileId, false);

	return key.isReady();
}

uint32 ATSettingsGenerateProfileId() {
	// try to create a unique ID based on time
	uint64 v = VDGetPreciseTick() ^ VDGetCurrentDate().mTicks;
	uint32 id = (uint32)v + (uint32)(v >> 32);

	// get list of profile IDs
	vdfastvector<uint32> profileIds;
	ATSettingsProfileEnum(profileIds);

	// clear collisions by quadratic probing
	uint32 increment = 1;
	while(!id || id == kATProfileId_Invalid || std::binary_search(profileIds.begin(), profileIds.end(), id)) {
		id += increment;
		increment += 2;
	}

	return id;
}

void ATSettingsProfileSetCategoryMask(uint32 profileId, ATSettingsCategory mask) {
	if (!profileId) {
		VDASSERT(false);
		return;
	}

	ProfileKey key(profileId, true);
	auto&& s = ATSettingsCategoryMaskToTagString(mask);

	key.setString("_Category Mask", s.c_str());

	// check if we need to narrow the saved category mask
	const uint32 savedMask = ATSettingsProfileGetSavedCategoryMask(profileId);

	if (savedMask & ~mask) {
		ATSettingsProfileSetSavedCategoryMask(profileId, (ATSettingsCategory)(savedMask & mask));
	}
}

ATSettingsCategory ATSettingsProfileGetCategoryMask(uint32 profileId) {
	if (!profileId)
		return kATSettingsCategory_All;

	ProfileKey key(profileId, false);
	VDStringW categories;

	key.getString("_Category Mask", categories);

	return ATSettingsCategoryMaskFromTagString(categories.c_str());
}

void ATSettingsProfileSetSavedCategoryMask(uint32 profileId, ATSettingsCategory mask) {
	if (!profileId) {
		VDASSERT(false);
		return;
	}

	ProfileKey key(profileId, true);
	auto&& s = ATSettingsCategoryMaskToTagString(mask);

	key.setString("_Saved Category Mask", s.c_str());
}

ATSettingsCategory ATSettingsProfileGetSavedCategoryMask(uint32 profileId) {
	if (!profileId)
		return kATSettingsCategory_All;

	ProfileKey key(profileId, false);
	VDStringW categories;

	key.getString("_Saved Category Mask", categories);

	return ATSettingsCategoryMaskFromTagString(categories.c_str());
}

void ATSettingsProfileSetVisible(uint32 profileId, bool visible) {
	ProfileKey key(profileId, true);

	key.setBool("_Visible", visible);
}

bool ATSettingsProfileGetVisible(uint32 profileId) {
	ProfileKey key(profileId, false);

	return key.getBool("_Visible");
}

uint32 ATSettingsProfileGetParent(uint32 profileId) {
	if (!profileId)
		return 0;

	ProfileKey key(profileId, false);

	return (uint32)key.getInt("_Parent");
}

void ATSettingsProfileSetParent(uint32 profileId, uint32 parentId) {
	if (!profileId) {
		VDASSERT(false);
		return;
	}

	ProfileKey key(profileId, true);

	key.setInt("_Parent", (int)parentId);
}

void ATSettingsProfileDelete(uint32 profileId) {
	if (!profileId) {
		VDASSERT(false);
		return;
	}

	// scan default profiles and push up to parent if any point the one we're deleting
	uint32 parentId = kATProfileId_Invalid;
	for(size_t i=0; i<kATDefaultProfileCount; ++i) {
		if (g_ATDefaultProfileIds[i] == profileId) {
			if (parentId == kATProfileId_Invalid)
				parentId = ATSettingsProfileGetParent(profileId);

			ATSetDefaultProfileId((ATDefaultProfile)i, parentId);
		}
	}

	// delete the profile
	VDRegistryAppKey key("Profiles", true);

	key.removeKeyRecursive(VDStringA().sprintf("%08X", profileId).c_str());
}

uint32 ATSettingsFindProfileByName(const wchar_t *name) {
	if (!name || !*name)
		return 0;

	vdfastvector<uint32> profileIds;
	ATSettingsProfileEnum(profileIds);

	for(uint32 profileId : profileIds) {
		if (ATSettingsProfileGetName(profileId).comparei(name) == 0)
			return profileId;
	}

	return kATProfileId_Invalid;
}

VDStringW ATSettingsProfileGetName(uint32 profileId) {
	if (!profileId)
		return VDStringW(L"Default");

	ProfileKey key(profileId, false);
	VDStringW name;

	key.getString("_Name", name);
	return name;
}

void ATSettingsProfileSetName(uint32 profileId, const wchar_t *name) {
	if (!profileId) {
		VDASSERT(false);
		return;
	}

	ProfileKey key(profileId, true);

	key.setString("_Name", name);
}

///////////////////////////////////////////////////////////////////////////

bool ATExchangeSettings(bool write, ATSettingsCategory mask) {
	const auto services = g_ATSettingsHostServices;
	const uint64 generation = g_ATSettingsHostGeneration;
	if ((uint32(mask) & 0xFFFFU) && !services.mpExchangeCategory)
		throw MyError("Settings categories require a bound machine and presentation host.");
	uint32 remainingMask = mask;
	if (!remainingMask)
		return true;

	struct ProfileMaskPair { uint32 first; uint32 second; };
	vdfastvector<ProfileMaskPair> profileMasks;

	vdfastvector<uint32> seenProfiles;

	uint32 profileId = g_ATCurrentProfileId;
	for(;;) {
		if (std::find(seenProfiles.begin(), seenProfiles.end(), profileId) != seenProfiles.end()) {
			// Due to a bug in the profile menu, it was possible to set a profile as its own parent, which
			// farked up save/load for the profile. To work around this, we force the node to be parented
			// to the global profile.
			if (profileId)
				profileId = 0;
			else
				break;
		}

		seenProfiles.push_back(profileId);

		const uint32 prevSavedMask = ATSettingsProfileGetSavedCategoryMask(profileId);
		const uint32 enabledMask = ATSettingsProfileGetCategoryMask(profileId);
		uint32 exchangeMask = enabledMask & remainingMask;

		// Unsaved categories fall back to ancestors. Save metadata is committed
		// after all callbacks and category exchangers succeed.
		if (profileId && !write)
			exchangeMask &= prevSavedMask;

		if (exchangeMask)
			profileMasks.push_back({profileId, exchangeMask});

		remainingMask &= ~exchangeMask;

		if (!profileId || !remainingMask)
			break;

		profileId = ATSettingsProfileGetParent(profileId);
	}

	for(const auto& profileMask : profileMasks) {
		const uint32 profileId = profileMask.first;

		ProfileKey key(profileId, write);

		auto& callbacks = write ? g_ATSettingsSaveCallbacks : g_ATSettingsLoadCallbacks;
		callbacks.Notify([&](const ATSettingsLoadSaveCallback *cb) {
			auto callback = *cb;
			callback(profileId, (ATSettingsCategory)profileMask.second, key);
			return generation != g_ATSettingsHostGeneration;
		});
		if (generation != g_ATSettingsHostGeneration)
			return false;
	}

	static constexpr ATSettingsCategory kCategoryOrder[] = {
		kATSettingsCategory_Hardware, kATSettingsCategory_Firmware,
		kATSettingsCategory_Acceleration, kATSettingsCategory_Debugging,
		kATSettingsCategory_Devices, kATSettingsCategory_StartupConfig,
		kATSettingsCategory_Environment, kATSettingsCategory_Color,
		kATSettingsCategory_View, kATSettingsCategory_InputMaps,
		kATSettingsCategory_Input, kATSettingsCategory_Speed,
		kATSettingsCategory_MountedImages, kATSettingsCategory_FullScreen,
		kATSettingsCategory_Sound, kATSettingsCategory_Boot
	};
	for(const auto category : kCategoryOrder) {
		if (!(mask & category))
			continue;

		for(const auto& profileMask : profileMasks) {
			if (profileMask.second & category) {
				const uint32 profileId = profileMask.first;

				ProfileKey key(profileId, write);

				services.mpExchangeCategory(write, category, key);
				if (generation != g_ATSettingsHostGeneration)
					return false;
			}
		}
	}
	if (write) {
		for (const auto& profileMask : profileMasks) {
			if (!profileMask.first)
				continue;
			const uint32 saved = ATSettingsProfileGetSavedCategoryMask(profileMask.first);
			const uint32 merged = (saved | profileMask.second) & ATSettingsProfileGetCategoryMask(profileMask.first);
			if (merged != saved)
				ATSettingsProfileSetSavedCategoryMask(profileMask.first, (ATSettingsCategory)merged);
		}
	}
	return true;
}

void ATLoadSettings(ATSettingsCategory mask) {
	const auto afterLoad = g_ATSettingsHostServices.mpAfterLoad;
	if (ATExchangeSettings(false, mask) && afterLoad)
		afterLoad();
}

void ATSaveSettings(ATSettingsCategory mask) {
	if (g_ATProfileTemporary || g_ATProfileBootstrap)
		return;

	ATExchangeSettings(true, mask);
}

void ATSettingsRegisterLoadCallback(const ATSettingsLoadSaveCallback *fn) {
	g_ATSettingsLoadCallbacks.Add(fn);
}

void ATSettingsUnregisterLoadCallback(const ATSettingsLoadSaveCallback *fn) {
	g_ATSettingsLoadCallbacks.Remove(fn);
}

void ATSettingsRegisterSaveCallback(const ATSettingsLoadSaveCallback *fn) {
	g_ATSettingsSaveCallbacks.Add(fn);
}

void ATSettingsUnregisterSaveCallback(const ATSettingsLoadSaveCallback *fn) {
	g_ATSettingsSaveCallbacks.Remove(fn);
}

uint32 ATSettingsGetCurrentProfileId() {
	return g_ATCurrentProfileId;
}

bool ATSettingsIsCurrentProfileADefault() {
	return std::find(std::begin(g_ATDefaultProfileIds), std::end(g_ATDefaultProfileIds), g_ATCurrentProfileId) != std::end(g_ATDefaultProfileIds);
}

void ATSettingsSwitchProfile(uint32 profileId) {
	if (g_ATCurrentProfileId == profileId)
		return;

	const auto coldReset = g_ATSettingsHostServices.mpColdReset;
	const uint64 generation = g_ATSettingsHostGeneration;
	if (!coldReset)
		throw MyError("Switching profiles requires a bound machine reset service.");

	ATSaveSettings(kATSettingsCategory_All);
	if (generation != g_ATSettingsHostGeneration)
		return;
	g_ATCurrentProfileId = profileId;
	ATLoadSettings(kATSettingsCategory_All);
	if (generation != g_ATSettingsHostGeneration)
		return;

	coldReset();
	if (generation != g_ATSettingsHostGeneration)
		return;

	VDRegistryAppKey key("Profiles", true);
	key.setInt("Current profile", profileId);
}

void ATSettingsLoadProfile(uint32 profileId, ATSettingsCategory mask) {
	g_ATProfileTemporary = false;
	g_ATProfileBootstrap = false;
	g_ATCurrentProfileId = profileId;

	ATLoadSettings(mask);
}

void ATSettingsLoadLastProfile(ATSettingsCategory mask) {
	VDRegistryAppKey key("Profiles", false);
	ATSettingsLoadProfile(key.getInt("Current profile", 0), mask);
}

bool ATSettingsGetTemporaryProfileMode() {
	return g_ATProfileTemporary;
}

void ATSettingsSetTemporaryProfileMode(bool temporary) {
	g_ATProfileTemporary = temporary;
}

bool ATSettingsGetBootstrapProfileMode() {
	return g_ATProfileBootstrap;
}

void ATSettingsSetBootstrapProfileMode(bool temporary) {
	g_ATProfileBootstrap = temporary;
}

///////////////////////////////////////////////////////////////////////////

namespace {
	const char *const kDefaultProfileTags[]={
		"800",
		"1200XL",
		"XL",
		"XEGS",
		"5200",
	};

	const wchar_t *const kDefaultProfileNames[]={
		L"400/800 Computer",
		L"1200XL Computer",
		L"XL/XE Computer",
		L"XEGS Console",
		L"5200 Console",
	};

	const ATHardwareMode kDefaultProfileHwModes[]={
		kATHardwareMode_800,
		kATHardwareMode_1200XL,
		kATHardwareMode_800XL,
		kATHardwareMode_XEGS,
		kATHardwareMode_5200,
	};

	static_assert(vdcountof(kDefaultProfileNames) == kATDefaultProfileCount, "Default profile table is out of sync");
	static_assert(vdcountof(kDefaultProfileHwModes) == kATDefaultProfileCount, "Default profile table is out of sync");
}

void ATInitStockProfiles() {
	for(size_t i=0; i<kATDefaultProfileCount; ++i) {
		const uint32 profileId = VDHashString32(kDefaultProfileTags[i]);
		ATSettingsProfileSetName(profileId, kDefaultProfileNames[i]);
		ATSettingsProfileSetVisible(profileId, true);

		ATSettingsCategory categoryMask;
		if (i != kATDefaultProfile_5200)
			categoryMask = (ATSettingsCategory)(kATSettingsCategory_Hardware | kATSettingsCategory_Firmware);
		else
			categoryMask = (ATSettingsCategory)(kATSettingsCategory_Hardware
				| kATSettingsCategory_Firmware
				| kATSettingsCategory_Input
				| kATSettingsCategory_InputMaps
				| kATSettingsCategory_Acceleration
				| kATSettingsCategory_StartupConfig
				| kATSettingsCategory_Devices
				| kATSettingsCategory_MountedImages
				);

		ATSettingsProfileSetCategoryMask(profileId, categoryMask);
		ATSettingsProfileSetSavedCategoryMask(profileId, categoryMask);
		ATSetDefaultProfileId((ATDefaultProfile)i, profileId);

		ProfileKey key(profileId, true);
		key.setInt("Hardware mode", kDefaultProfileHwModes[i]);
	}
}

bool ATLoadDefaultProfiles() {
	VDRegistryAppKey key("Profiles", true);
	VDRegistryKey defaultsKey(key, "Defaults", false);

	for(size_t i=0; i<kATDefaultProfileCount; ++i)
		g_ATDefaultProfileIds[i] = defaultsKey.getInt(kDefaultProfileTags[i]);

	if (!key.getBool("Defaults inited")) {
		ATInitStockProfiles();

		key.setBool("Defaults inited", true);

		key.setInt("Current profile", g_ATDefaultProfileIds[kATDefaultProfile_XL]);
		return true;
	}

	return false;
}

uint32 ATGetDefaultProfileId(ATDefaultProfile profile) {
	return g_ATDefaultProfileIds[profile];
}

void ATSetDefaultProfileId(ATDefaultProfile profile, uint32 profileId) {
	if (g_ATDefaultProfileIds[profile] != profileId) {
		g_ATDefaultProfileIds[profile] = profileId;

		VDRegistryAppKey key("Profiles\\Defaults", true);
		key.setInt(kDefaultProfileTags[profile], profileId);
	}
}

void ATSettingsScheduleReset() {
	VDRegistryAppKey key;

	key.setBool("Reset all pending", true);

}

bool ATSettingsIsResetPending() {
	VDRegistryAppKey key("", false);

	return key.getBool("Reset all pending");
}

void ATSettingsSetInPortableMode(bool portable) {
	g_ATInPortableMode = portable;
}

bool ATSettingsIsInPortableMode() {
	return g_ATInPortableMode;
}

void ATSettingsScheduleMigration() {
	g_ATSettingsMigrationScheduled = true;
}

bool ATSettingsIsMigrationScheduled() {
	return g_ATSettingsMigrationScheduled;
}

VDStringW ATSettingsGetDefaultPortablePath() {
	return VDMakePath(VDGetProgramPath().c_str(), L"Altirra.ini");
}
