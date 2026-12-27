// Portable contracts for editing and compiling the emulator compatibility database.
#include <cstring>
#include <at/attest/portabletest.h>
#include <compatedb.h>
#include <vd2/system/binary.h>
#include <vd2/system/filesys.h>
#include <vd2/system/time.h>

namespace {
class CompatEDBFile {
public:
	CompatEDBFile() {
		static uint32 sequence = 0;
		VDStringW name;
		name.sprintf(L"altirra-compat-edb-%u-%llu-%u.json",
			unsigned(VDGetCurrentProcessId()),
			static_cast<unsigned long long>(VDGetCurrentTick64()),
			unsigned(++sequence));
		mPath = VDGetFullPath(name.c_str());
	}
	~CompatEDBFile() { VDRemoveFile(mPath.c_str()); }
	const wchar_t *Path() const { return mPath.c_str(); }
private:
	VDStringW mPath;
};

void PopulateEDB(ATCompatEDB& edb) {
	ATCompatEDBTitle *title = edb.mTitleTable.Create();
	title->mName = L"Portable sample title";
	title->mAliases.push_back();
	ATCompatEDBAlias& alias = title->mAliases.back();
	ATCompatEDBAliasRule& rule = alias.mRules.push_back();
	rule.mRuleType = kATCompatRuleType_CartChecksum;
	rule.mValue[0] = UINT64_C(0x1122334455667788);
	const VDStringA key(ATCompatGetKeyForKnownTag(kATCompatKnownTag_NoBASIC));
	title->mTags.push_back(key);
	auto inserted = edb.mTagTable.insert(key);
	inserted.first->second.mKey = key;
	inserted.first->second.mDisplayName = L"Disable BASIC";
}
}

bool ATTestAltirraCompatEDBTable(ATPortableTestContext& context) {
	ATCompatEDBTable<ATCompatEDBTitle> table;
	auto *first = table.Create(5);
	AT_PORTABLE_TEST_ASSERT(context, first && first->mId == 5 && table.Get(5) == first);
	AT_PORTABLE_TEST_ASSERT(context, !table.Create(5));
	auto *second = table.Create(1);
	AT_PORTABLE_TEST_ASSERT(context, second && second->mId == 1 && table.GetByIndex(0) == second);
	table.Destroy(5);
	AT_PORTABLE_TEST_ASSERT(context, !table.Get(5) && table.Size() == 1);
	auto *third = table.Create();
	AT_PORTABLE_TEST_ASSERT(context, third && third->mId == 2 && table.GetByIndex(1) == third);
	table.Clear();
	AT_PORTABLE_TEST_ASSERT(context, table.Size() == 0 && !table.Get(1));
	return true;
}

bool ATTestAltirraCompatMarkerEquality(ATPortableTestContext& context) {
	ATCompatMarker first {};
	first.mRuleType = kATCompatRuleType_CartChecksum;
	first.mValue[0] = 123;
	ATCompatMarker second = first;
	AT_PORTABLE_TEST_ASSERT(context, first == second && !(first != second));
	second.mValue[3] = 1;
	AT_PORTABLE_TEST_ASSERT(context, first != second);
	second = first;
	second.mRuleType = kATCompatRuleType_DiskChecksum;
	AT_PORTABLE_TEST_ASSERT(context, first != second);
	return true;
}

bool ATTestAltirraCompatEDBSaveLoad(ATPortableTestContext& context) {
	ATCompatEDB original;
	PopulateEDB(original);
	ATCompatEDBAliasRule& large = original.mTitleTable.GetByIndex(0)->mAliases[0].mRules.push_back();
	large.mRuleType = kATCompatRuleType_CartFileSHA256;
	for (uint32 i = 0; i < 4; ++i)
		large.mValue[i] = VDToBE64(UINT64_C(0x0123456789ABCDEF) + i);
	CompatEDBFile file;
	ATSaveCompatEDB(file.Path(), original);
	ATCompatEDB loaded;
	ATLoadCompatEDB(file.Path(), loaded);
	AT_PORTABLE_TEST_ASSERT(context, loaded.mTitleTable.Size() == 1 && loaded.mTagTable.size() == 1);
	const auto *title = loaded.mTitleTable.GetByIndex(0);
	AT_PORTABLE_TEST_ASSERT(context, title->mName == L"Portable sample title" && title->mAliases.size() == 1 && title->mTags.size() == 1);
	AT_PORTABLE_TEST_ASSERT(context, title->mAliases[0].mRules.size() == 2);
	AT_PORTABLE_TEST_ASSERT(context, title->mAliases[0].mRules[0].mRuleType == kATCompatRuleType_CartChecksum);
	AT_PORTABLE_TEST_ASSERT(context, title->mAliases[0].mRules[0].mValue[0] == UINT64_C(0x1122334455667788));
	AT_PORTABLE_TEST_ASSERT(context, title->mAliases[0].mRules[1].mRuleType == kATCompatRuleType_CartFileSHA256);
	for (uint32 i = 0; i < 4; ++i)
		AT_PORTABLE_TEST_ASSERT(context, title->mAliases[0].mRules[1].mValue[i] == large.mValue[i]);
	AT_PORTABLE_TEST_ASSERT(context, title->mTags[0] == ATCompatGetKeyForKnownTag(kATCompatKnownTag_NoBASIC));
	return true;
}

bool ATTestAltirraCompatEDBCompiledLookup(ATPortableTestContext& context) {
	ATCompatEDB edb;
	PopulateEDB(edb);
	vdblock<char> bytes;
	ATCompileCompatEDB(bytes, edb);
	AT_PORTABLE_TEST_ASSERT(context, bytes.size() >= sizeof(ATCompatDBHeader));
	const auto *header = reinterpret_cast<const ATCompatDBHeader *>(bytes.data());
	AT_PORTABLE_TEST_ASSERT(context, header->Validate(bytes.size()));
	AT_PORTABLE_TEST_ASSERT(context, header->mTitleTable.size() == 1 && header->mRuleTable.size() == 1 && header->mTagTable.size() == 1);
	ATCompatDBView view(header);
	AT_PORTABLE_TEST_ASSERT(context, view.IsValid());
	const auto matches = view.FindMatchingRules(kATCompatRuleType_CartChecksum, UINT64_C(0x1122334455667788));
	AT_PORTABLE_TEST_ASSERT(context, matches.first && matches.second == matches.first + 1);
	const ATCompatDBRule *rule = matches.first;
	const auto *title = view.FindMatchingTitle(&rule, 1);
	AT_PORTABLE_TEST_ASSERT(context, title && std::strcmp(title->mName.c_str(), "Portable sample title") == 0);
	AT_PORTABLE_TEST_ASSERT(context, view.GetKnownTag(header->mTitleTable[0].mTagIds[0]) == kATCompatKnownTag_NoBASIC);
	return true;
}
