#include <vd2/system/error.h>
#include <vd2/system/registry.h>
#include <vd2/system/strutil.h>
#include <vd2/Dita/accel.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

struct VDAccelTableDefinition::TaggedAccelPred {
	bool operator()(const TaggedAccel& a, const TaggedAccel& b) const {
		return a.mKey < b.mKey;
	}
};

VDAccelTableDefinition::VDAccelTableDefinition() {
}

VDAccelTableDefinition::VDAccelTableDefinition(const VDAccelTableDefinition& src) {
	try {
		AddRange(src.mAccelerators.begin(), src.mAccelerators.size());
	} catch(...) {
		Clear();
		throw;
	}
}

VDAccelTableDefinition::~VDAccelTableDefinition() {
	Clear();
}

VDAccelTableDefinition& VDAccelTableDefinition::operator=(const VDAccelTableDefinition& src) {
	if (&src != this) {
		VDAccelTableDefinition tmp(src);
		Swap(tmp);
	}

	return *this;
}

uint32 VDAccelTableDefinition::GetSize() const {
	return mAccelerators.size();
}

const VDAccelTableEntry& VDAccelTableDefinition::operator[](uint32 index) const {
	return mAccelerators[index];
}

const VDAccelTableEntry* VDAccelTableDefinition::operator()(const VDUIAccelerator& accel) const {
	for(Accelerators::const_iterator it(mAccelerators.begin()), itEnd(mAccelerators.end()); it != itEnd; ++it) {
		const VDAccelTableEntry& entry = *it;
		if (entry.mAccel.mVirtKey == accel.mVirtKey && entry.mAccel.mModifiers == accel.mModifiers)
			return &entry;
	}

	return nullptr;
}

void VDAccelTableDefinition::Clear() {
	while(!mAccelerators.empty()) {
		VDAccelTableEntry& ent = mAccelerators.back();
		free((void *)ent.mpCommand);
		mAccelerators.pop_back();
	}
}

void VDAccelTableDefinition::Add(const VDAccelTableEntry& src) {
	const size_t len = strlen(src.mpCommand);
	char *s = (char *)malloc(len + 1);
	if (!s)
		throw MyMemoryError();

	memcpy(s, src.mpCommand, len + 1);
	try {
		VDAccelTableEntry& acc = mAccelerators.push_back();
		acc.mpCommand = s;
		acc.mCommandId = src.mCommandId;
		acc.mAccel = src.mAccel;
	} catch(...) {
		free(s);
		throw;
	}
}

void VDAccelTableDefinition::AddRange(const VDAccelTableEntry *ent, size_t n) {
	mAccelerators.reserve(mAccelerators.size() + n);
	while(n--)
		Add(*ent++);
}

void VDAccelTableDefinition::RemoveAt(uint32 index) {
	if (index < mAccelerators.size()) {
		VDAccelTableEntry& acc = mAccelerators[index];
		free((void *)acc.mpCommand);
		mAccelerators.erase(mAccelerators.begin() + index);
	}
}

void VDAccelTableDefinition::Swap(VDAccelTableDefinition& dst) {
	mAccelerators.swap(dst.mAccelerators);
}

void VDAccelTableDefinition::Save(VDRegistryKey& key, const VDAccelTableDefinition& base) const {
	TaggedAccelerators baseLookup;
	TaggedAccelerators curLookup;
	BuildTaggedList(baseLookup, base);
	BuildTaggedList(curLookup, *this);

	TaggedAccelerators updateSet(baseLookup.size() + curLookup.size());
	auto itBase = baseLookup.begin(), itBaseEnd = baseLookup.end();
	auto itCur = curLookup.begin(), itCurEnd = curLookup.end();
	auto itUpdate = updateSet.begin();

	TaggedAccelPred pred;
	for(;;) {
		if (itBase == itBaseEnd) {
			// Current entries not in the base are additions.
			itUpdate = std::copy(itCur, itCurEnd, itUpdate);
			break;
		}

		if (itCur == itCurEnd) {
			// Base entries not in the current table are deletions.
			itUpdate = std::transform(itBase, itBaseEnd, itUpdate, [](const TaggedAccel& e) {
				return TaggedAccel { e.mKey, nullptr };
			});
			break;
		}

		if (pred(*itBase, *itCur)) {
			*itUpdate++ = TaggedAccel { itBase++->mKey, nullptr };
		} else if (pred(*itCur, *itBase)) {
			*itUpdate++ = *itCur++;
		} else {
			if (vdstricmp(itBase->mpEntry->mpCommand, itCur->mpEntry->mpCommand))
				*itUpdate++ = *itCur;

			++itBase;
			++itCur;
		}
	}

	updateSet.erase(itUpdate, updateSet.end());

	std::vector<std::string> entriesToDelete;
	VDRegistryValueIterator it(key);
	while(const char *name = it.Next()) {
		unsigned value;
		char term;
		if (sscanf(name, "%08x%c", &value, &term) != 1)
			continue;

		const TaggedAccel testEntry { value, nullptr };
		if (!std::binary_search(updateSet.begin(), updateSet.end(), testEntry, pred))
			entriesToDelete.emplace_back(name);
	}

	for(const std::string& name : entriesToDelete)
		key.removeValue(name.c_str());

	char buffer[16];
	for(const TaggedAccel& entry : updateSet) {
		snprintf(buffer, sizeof buffer, "%08x", entry.mKey);
		key.setString(buffer, entry.mpEntry ? entry.mpEntry->mpCommand : "");
	}
}

void VDAccelTableDefinition::Load(VDRegistryKey& key, const VDAccelTableDefinition& base, const VDAccelToCommandEntry *pCommands, uint32 nCommands) {
	VDAccelTableDefinition loaded;
	vdfastvector<uint32> suppressedEntries;
	VDRegistryValueIterator it(key);
	VDStringA command;

	while(const char *name = it.Next()) {
		unsigned value;
		char term;
		if (sscanf(name, "%08x%c", &value, &term) != 1 || !value)
			continue;

		if (!key.getString(name, command))
			continue;

		// Any explicit value, including an empty tombstone, overrides the base key.
		suppressedEntries.push_back(value);
		if (command.empty())
			continue;

		VDAccelTableEntry entry;
		entry.mAccel.mVirtKey = value & 0xFFFF;
		entry.mAccel.mModifiers = value >> 16;
		entry.mCommandId = 0;
		entry.mpCommand = command.c_str();

		for(uint32 i = 0; i < nCommands; ++i) {
			const VDAccelToCommandEntry& commandEntry = pCommands[i];
			if (!command.comparei(commandEntry.mpName)) {
				entry.mCommandId = commandEntry.mId;
				break;
			}
		}

		loaded.Add(entry);
	}

	std::sort(suppressedEntries.begin(), suppressedEntries.end());
	suppressedEntries.erase(std::unique(suppressedEntries.begin(), suppressedEntries.end()), suppressedEntries.end());

	for(const VDAccelTableEntry& entry : base.mAccelerators) {
		if (!std::binary_search(suppressedEntries.begin(), suppressedEntries.end(), GetKey(entry)))
			loaded.Add(entry);
	}

	Swap(loaded);
}

void VDAccelTableDefinition::BuildTaggedList(TaggedAccelerators& dst, const VDAccelTableDefinition& src) {
	for(const VDAccelTableEntry& ent : src.mAccelerators)
		dst.push_back(TaggedAccel { GetKey(ent), &ent });

	std::sort(dst.begin(), dst.end(), TaggedAccelPred());
}

inline uint32 VDAccelTableDefinition::GetKey(const VDAccelTableEntry& e) {
	return (e.mAccel.mModifiers << 16) + e.mAccel.mVirtKey;
}
