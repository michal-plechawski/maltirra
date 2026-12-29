// Altirra - Atari 800/800XL/5200 emulator
// Copyright (C) 2009-2015 Avery Lee
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.

#include <settingsprofilechoices.h>
#include <settings.h>
#include <algorithm>
#include <utility>

void ATBuildSettingsProfileChoices(vdvector<ATSettingsProfileChoice>& choices) {
	choices.clear();

	vdfastvector<uint32> profileIds;
	ATSettingsProfileEnum(profileIds);
	profileIds.insert(profileIds.begin(), 0);

	for(uint32 id : profileIds) {
		if (!ATSettingsProfileGetVisible(id))
			continue;

		ATSettingsProfileChoice choice;
		choice.mId = id;
		choice.mName = ATSettingsProfileGetName(id);
		choices.push_back(std::move(choice));
	}

	std::sort(choices.begin(), choices.end(), [](const ATSettingsProfileChoice& a, const ATSettingsProfileChoice& b) {
		const int cmp = a.mName.comparei(b.mName);
		return cmp ? cmp < 0 : a.mId < b.mId;
	});
}
