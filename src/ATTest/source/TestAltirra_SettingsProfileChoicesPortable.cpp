// Altirra - Atari 800/800XL/5200 emulator
// Copyright (C) 2009-2015 Avery Lee
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.

#include "settingsportablefixture.h"
#include <settingsprofilechoices.h>
using namespace SettingsPortable;

namespace {
std::vector<uint32> Ids(const vdvector<ATSettingsProfileChoice>& choices) {
	std::vector<uint32> ids;
	for(const auto& choice : choices)
		ids.push_back(choice.mId);
	return ids;
}
}

bool ATTestAltirraSettingsProfileChoicesVisibleDefault(ATPortableTestContext& context) {
	Fixture f;
	vdvector<ATSettingsProfileChoice> choices;
	ATBuildSettingsProfileChoices(choices);
	AT_PORTABLE_TEST_ASSERT(context, choices.empty());

	ATSettingsProfileSetVisible(0, true);
	ATBuildSettingsProfileChoices(choices);
	AT_PORTABLE_TEST_ASSERT(context, choices.size() == 1 && choices[0].mId == 0 && choices[0].mName == L"Default");

	f.Profile(19, kATSettingsCategory_Hardware);
	ATSettingsProfileSetVisible(19, true);
	ATBuildSettingsProfileChoices(choices);
	AT_PORTABLE_TEST_ASSERT(context, (Ids(choices) == std::vector<uint32>{0, 19}));

	ATSettingsProfileSetVisible(0, false);
	ATBuildSettingsProfileChoices(choices);
	AT_PORTABLE_TEST_ASSERT(context, choices.size() == 1 && choices[0].mId == 19);
	return true;
}

bool ATTestAltirraSettingsProfileChoicesFilteringAndOrder(ATPortableTestContext& context) {
	Fixture f;
	for(uint32 id : {0xA6593775U, 7U, 0x100U, 0x80000001U}) {
		f.Profile(id, kATSettingsCategory_Hardware);
		ATSettingsProfileSetVisible(id, true);
	}
	ATSettingsProfileSetVisible(0, true);
	ATSettingsProfileSetName(7, L"alpha");
	ATSettingsProfileSetName(0x100, L"ALPHA");
	ATSettingsProfileSetName(0xA6593775U, L"Beta");
	ATSettingsProfileSetName(0x80000001U, L"Hidden");
	ATSettingsProfileSetVisible(0x80000001U, false);

	vdvector<ATSettingsProfileChoice> choices;
	ATBuildSettingsProfileChoices(choices);
	AT_PORTABLE_TEST_ASSERT(context, (Ids(choices) == std::vector<uint32>{7, 0x100, 0xA6593775U, 0}));
	AT_PORTABLE_TEST_ASSERT(context, choices[0].mName == L"alpha" && choices[1].mName == L"ALPHA" && choices[2].mName == L"Beta" && choices[3].mName == L"Default");
	return true;
}

bool ATTestAltirraSettingsProfileChoicesOwnedSnapshotAndRefresh(ATPortableTestContext& context) {
	Fixture f;
	f.Profile(0x10000001U, kATSettingsCategory_Hardware);
	ATSettingsProfileSetName(0x10000001U, L"Original name");
	ATSettingsProfileSetVisible(0x10000001U, true);
	ATSettingsProfileSetVisible(0, true);
	vdvector<ATSettingsProfileChoice> choices;
	ATBuildSettingsProfileChoices(choices);
	const auto snapshotName = choices[1].mName;

	ATSettingsProfileSetName(0x10000001U, L"Renamed");
	AT_PORTABLE_TEST_ASSERT(context, snapshotName == L"Original name" && choices[1].mName == L"Original name");
	ATSettingsProfileSetVisible(0x10000001U, false);
	vdvector<ATSettingsProfileChoice> refreshed;
	ATBuildSettingsProfileChoices(refreshed);
	AT_PORTABLE_TEST_ASSERT(context, refreshed.size() == 1 && refreshed[0].mId == 0 && refreshed[0].mName == L"Default");

	ATSettingsProfileSetVisible(0x10000001U, true);
	ATSettingsProfileDelete(0x10000001U);
	ATBuildSettingsProfileChoices(refreshed);
	AT_PORTABLE_TEST_ASSERT(context, refreshed.size() == 1 && refreshed[0].mId == 0);
	return true;
}

bool ATTestAltirraSettingsProfileChoicesReuseAndNoMutation(ATPortableTestContext& context) {
	Fixture f;
	f.Profile(31, kATSettingsCategory_Hardware);
	ATSettingsProfileSetVisible(31, true);
	ATSettingsProfileSetVisible(0, true);
	vdvector<ATSettingsProfileChoice> choices;
	ATSettingsProfileChoice stale;
	stale.mId = 99;
	stale.mName = L"Stale";
	choices.push_back(stale);
	ATBuildSettingsProfileChoices(choices);
	AT_PORTABLE_TEST_ASSERT(context, choices.size() == 2 && ATSettingsGetCurrentProfileId() == 0 && f.exchanges.empty() && f.resets == 0 && f.afterLoads == 0);

	ATSettingsProfileSetVisible(0, false);
	ATSettingsProfileSetVisible(31, false);
	ATBuildSettingsProfileChoices(choices);
	AT_PORTABLE_TEST_ASSERT(context, choices.empty() && ATSettingsGetCurrentProfileId() == 0 && f.exchanges.empty() && f.resets == 0 && f.afterLoads == 0);
	return true;
}
