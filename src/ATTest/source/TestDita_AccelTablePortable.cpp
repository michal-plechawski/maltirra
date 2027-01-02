#include <at/attest/portabletest.h>
#include <vd2/Dita/accel.h>
#include <vd2/system/registry.h>
#include <vd2/system/registrymemory.h>
#include <cstdio>
#include <cstring>

namespace {

struct RegistryScope {
	RegistryScope()
		: mpPrevious(VDGetRegistryProvider()) {
		VDSetRegistryProvider(&mProvider);
	}

	~RegistryScope() {
		VDSetRegistryProvider(mpPrevious);
	}

	IVDRegistryProvider *mpPrevious;
	VDRegistryProviderMemory mProvider;
};

VDAccelTableEntry Entry(const char *command, uint32 commandId, uint32 virtualKey, uint32 modifiers) {
	VDAccelTableEntry entry;
	entry.mpCommand = command;
	entry.mCommandId = commandId;
	entry.mAccel.mVirtKey = virtualKey;
	entry.mAccel.mModifiers = modifiers;
	return entry;
}

uint32 PackedKey(uint32 virtualKey, uint32 modifiers) {
	return (modifiers << 16) + virtualKey;
}

void PackedName(uint32 packed, char *name) {
	snprintf(name, 16, "%08x", packed);
}

void SetAccelValue(VDRegistryKey& key, uint32 packed, const char *command) {
	char name[16];
	PackedName(packed, name);
	key.setString(name, command);
}

VDStringA GetAccelValue(VDRegistryKey& key, uint32 packed) {
	char name[16];
	PackedName(packed, name);
	VDStringA result;
	key.getString(name, result);
	return result;
}

bool ContainsAccel(const VDAccelTableDefinition& table, uint32 virtualKey, uint32 modifiers, const char *command) {
	VDUIAccelerator accel { virtualKey, modifiers };
	const auto *entry = table(accel);
	return entry && !std::strcmp(entry->mpCommand, command);
}

}

bool ATTestDitaAccelTableOwnsAndCopiesCommands(ATPortableTestContext& context) {
	char sourceCommand[] = "Command.Original";
	VDAccelTableDefinition source;
	source.Add(Entry(sourceCommand, 7, 'A', VDUIAccelerator::kModCtrl));
	std::strcpy(sourceCommand, "Command.Changed");
	AT_PORTABLE_TEST_ASSERT(context, std::strcmp(source[0].mpCommand, "Command.Original") == 0);

	VDAccelTableDefinition copied(source);
	VDAccelTableDefinition assigned;
	assigned = source;
	assigned = assigned;
	AT_PORTABLE_TEST_ASSERT(context, copied.GetSize() == 1 && assigned.GetSize() == 1);
	AT_PORTABLE_TEST_ASSERT(context, std::strcmp(copied[0].mpCommand, "Command.Original") == 0);
	AT_PORTABLE_TEST_ASSERT(context, std::strcmp(assigned[0].mpCommand, "Command.Original") == 0);

	VDAccelTableDefinition moved;
	moved.Swap(copied);
	AT_PORTABLE_TEST_ASSERT(context, moved.GetSize() == 1 && copied.GetSize() == 0);
	return true;
}

bool ATTestDitaAccelTableAddRangeOrderingAndFirstMatch(ATPortableTestContext& context) {
	const VDAccelTableEntry entries[] = {
		Entry("Command.First", 1, 'X', 0),
		Entry("Command.Second", 2, 'X', 0),
		Entry("Command.Other", 3, 'X', VDUIAccelerator::kModShift)
	};
	VDAccelTableDefinition table;
	table.AddRange(entries, 3);
	AT_PORTABLE_TEST_ASSERT(context, table.GetSize() == 3);
	AT_PORTABLE_TEST_ASSERT(context, std::strcmp(table[0].mpCommand, "Command.First") == 0);
	AT_PORTABLE_TEST_ASSERT(context, std::strcmp(table[1].mpCommand, "Command.Second") == 0);
	VDUIAccelerator accel { 'X', 0 };
	const auto *first = table(accel);
	AT_PORTABLE_TEST_ASSERT(context, first && std::strcmp(first->mpCommand, "Command.First") == 0);
	accel.mModifiers = VDUIAccelerator::kModShift;
	AT_PORTABLE_TEST_ASSERT(context, table(accel) && std::strcmp(table(accel)->mpCommand, "Command.Other") == 0);
	return true;
}

bool ATTestDitaAccelTableDistinguishesModifierBits(ATPortableTestContext& context) {
	VDAccelTableDefinition table;
	const uint32 modifiers[] = {
		VDUIAccelerator::kModCtrl,
		VDUIAccelerator::kModCtrl | VDUIAccelerator::kModUp,
		VDUIAccelerator::kModCtrl | VDUIAccelerator::kModExtended,
		VDUIAccelerator::kModCtrl | VDUIAccelerator::kModCooked
	};
	for(uint32 i = 0; i < 4; ++i)
		table.Add(Entry("Command.Modifier", i + 1, 'M', modifiers[i]));
	AT_PORTABLE_TEST_ASSERT(context, table.GetSize() == 4);
	for(uint32 i = 0; i < 4; ++i)
		AT_PORTABLE_TEST_ASSERT(context, ContainsAccel(table, 'M', modifiers[i], "Command.Modifier"));
	AT_PORTABLE_TEST_ASSERT(context, PackedKey('M', modifiers[0]) != PackedKey('M', modifiers[1]));
	AT_PORTABLE_TEST_ASSERT(context, PackedKey('M', modifiers[1]) != PackedKey('M', modifiers[2]));
	AT_PORTABLE_TEST_ASSERT(context, PackedKey('M', modifiers[2]) != PackedKey('M', modifiers[3]));
	return true;
}

bool ATTestDitaAccelTableRemoveBoundsAndSwap(ATPortableTestContext& context) {
	VDAccelTableDefinition a;
	VDAccelTableDefinition b;
	a.Add(Entry("Command.A", 1, 'A', 0));
	a.Add(Entry("Command.B", 2, 'B', 0));
	AT_PORTABLE_TEST_ASSERT(context, a.GetSize() == 2);
	a.RemoveAt(2);
	AT_PORTABLE_TEST_ASSERT(context, a.GetSize() == 2);
	a.RemoveAt(0);
	AT_PORTABLE_TEST_ASSERT(context, a.GetSize() == 1 && std::strcmp(a[0].mpCommand, "Command.B") == 0);
	b.Add(Entry("Command.C", 3, 'C', 0));
	a.Swap(b);
	AT_PORTABLE_TEST_ASSERT(context, a.GetSize() == 1 && std::strcmp(a[0].mpCommand, "Command.C") == 0);
	AT_PORTABLE_TEST_ASSERT(context, b.GetSize() == 1 && std::strcmp(b[0].mpCommand, "Command.B") == 0);
	return true;
}

bool ATTestDitaAccelTableSaveWritesExactDeltaAndPreservesUnrelatedValues(ATPortableTestContext& context) {
	RegistryScope registryScope;
	VDAccelTableDefinition base;
	base.Add(Entry("Command.Open", 1, 'O', VDUIAccelerator::kModCtrl));
	base.Add(Entry("Command.Close", 2, 'W', VDUIAccelerator::kModAlt));
	VDAccelTableDefinition current(base);
	current.RemoveAt(0);
	current.RemoveAt(0);
	current.Add(Entry("Command.OpenUpdated", 1, 'O', VDUIAccelerator::kModCtrl));
	current.Add(Entry("Command.Save", 3, 'S', VDUIAccelerator::kModShift));

	VDRegistryKey key("DitaAccelSaveDeltaPortable", false, true);
	key.setString("ApplicationNote", "keep me");
	key.setString("00ABCDEF", "stale");
	current.Save(key, base);

	AT_PORTABLE_TEST_ASSERT(context, GetAccelValue(key, PackedKey('O', VDUIAccelerator::kModCtrl)) == "Command.OpenUpdated");
	char deletedName[16];
	PackedName(PackedKey('W', VDUIAccelerator::kModAlt), deletedName);
	VDStringA deletedValue;
	AT_PORTABLE_TEST_ASSERT(context, key.getString(deletedName, deletedValue) && deletedValue.empty());
	AT_PORTABLE_TEST_ASSERT(context, GetAccelValue(key, PackedKey('S', VDUIAccelerator::kModShift)) == "Command.Save");
	AT_PORTABLE_TEST_ASSERT(context, key.getValueType("00ABCDEF") == VDRegistryKey::kTypeUnknown);
	VDStringA note;
	AT_PORTABLE_TEST_ASSERT(context, key.getString("ApplicationNote", note) && note == "keep me");

	VDAccelTableDefinition caseBase;
	caseBase.Add(Entry("Command.CaseSensitiveSpelling", 4, 'C', VDUIAccelerator::kModCtrl));
	VDAccelTableDefinition caseOnly;
	caseOnly.Add(Entry("command.casesensitivespelling", 4, 'C', VDUIAccelerator::kModCtrl));
	VDRegistryKey caseKey("DitaAccelCaseOnlyPortable", false, true);
	caseOnly.Save(caseKey, caseBase);
	const uint32 casePacked = PackedKey('C', VDUIAccelerator::kModCtrl);
	char caseName[16];
	PackedName(casePacked, caseName);
	AT_PORTABLE_TEST_ASSERT(context, caseKey.getValueType(caseName) == VDRegistryKey::kTypeUnknown);
	VDAccelTableDefinition caseLoaded;
	caseLoaded.Load(caseKey, caseBase, nullptr, 0);
	AT_PORTABLE_TEST_ASSERT(context, caseLoaded.GetSize() == 1);
	AT_PORTABLE_TEST_ASSERT(context, std::strcmp(caseLoaded[0].mpCommand, "Command.CaseSensitiveSpelling") == 0);
	return true;
}

bool ATTestDitaAccelTableSaveDeleteUsesEnumeratedValueName(ATPortableTestContext& context) {
	RegistryScope registryScope;
	VDAccelTableDefinition base;
	VDAccelTableDefinition empty;
	VDRegistryKey key("DitaAccelSaveExactNamePortable", false, true);
	key.setString("00ABCDEF", "stale value");
	key.setString("Not.An.Accelerator", "preserve me");
	empty.Save(key, base);
	AT_PORTABLE_TEST_ASSERT(context, key.getValueType("00ABCDEF") == VDRegistryKey::kTypeUnknown);
	VDStringA unrelated;
	AT_PORTABLE_TEST_ASSERT(context, key.getString("Not.An.Accelerator", unrelated) && unrelated == "preserve me");
	return true;
}

bool ATTestDitaAccelTableLoadOverridesSuppressBaseAndPreserveUnknownCommands(ATPortableTestContext& context) {
	RegistryScope registryScope;
	const uint32 openKey = PackedKey('O', VDUIAccelerator::kModCtrl);
	const uint32 closeKey = PackedKey('W', VDUIAccelerator::kModAlt);
	const uint32 newKey = PackedKey('N', VDUIAccelerator::kModShift);
	VDAccelTableDefinition base;
	base.Add(Entry("Command.Open", 1, 'O', VDUIAccelerator::kModCtrl));
	base.Add(Entry("Command.Close", 2, 'W', VDUIAccelerator::kModAlt));

	VDRegistryKey key("DitaAccelLoadOverridePortable", false, true);
	SetAccelValue(key, openKey, "Command.OpenUser");
	SetAccelValue(key, closeKey, "");
	SetAccelValue(key, newKey, "Unregistered.Command");
	const VDAccelToCommandEntry commands[] = {
		{ 10, "command.openuser" }
	};

	VDAccelTableDefinition loaded;
	loaded.Load(key, base, commands, 1);
	AT_PORTABLE_TEST_ASSERT(context, loaded.GetSize() == 2);
	AT_PORTABLE_TEST_ASSERT(context, ContainsAccel(loaded, 'O', VDUIAccelerator::kModCtrl, "Command.OpenUser"));
	AT_PORTABLE_TEST_ASSERT(context, loaded(VDUIAccelerator { 'O', VDUIAccelerator::kModCtrl })->mCommandId == 10);
	AT_PORTABLE_TEST_ASSERT(context, loaded(VDUIAccelerator { 'N', VDUIAccelerator::kModShift })->mCommandId == 0);
	AT_PORTABLE_TEST_ASSERT(context, !loaded(VDUIAccelerator { 'W', VDUIAccelerator::kModAlt }));
	return true;
}

bool ATTestDitaAccelTableLoadSaveReloadPreservesOverridesAndNewDefaults(ATPortableTestContext& context) {
	RegistryScope registryScope;
	const uint32 openKey = PackedKey('O', VDUIAccelerator::kModCtrl);
	const uint32 closeKey = PackedKey('W', VDUIAccelerator::kModAlt);
	VDAccelTableDefinition base;
	base.Add(Entry("Command.Open", 1, 'O', VDUIAccelerator::kModCtrl));
	base.Add(Entry("Command.Close", 2, 'W', VDUIAccelerator::kModAlt));
	VDRegistryKey key("DitaAccelLoadSavePortable", false, true);
	SetAccelValue(key, openKey, "Command.OpenUser");
	SetAccelValue(key, closeKey, "");

	VDAccelTableDefinition loaded;
	loaded.Load(key, base, nullptr, 0);
	AT_PORTABLE_TEST_ASSERT(context, loaded.GetSize() == 1);
	AT_PORTABLE_TEST_ASSERT(context, ContainsAccel(loaded, 'O', VDUIAccelerator::kModCtrl, "Command.OpenUser"));
	loaded.Save(key, base);

	VDAccelTableDefinition loadedAgain;
	loadedAgain.Load(key, base, nullptr, 0);
	AT_PORTABLE_TEST_ASSERT(context, loadedAgain.GetSize() == 1);
	AT_PORTABLE_TEST_ASSERT(context, ContainsAccel(loadedAgain, 'O', VDUIAccelerator::kModCtrl, "Command.OpenUser"));
	loadedAgain.Save(key, base);
	AT_PORTABLE_TEST_ASSERT(context, GetAccelValue(key, openKey) == "Command.OpenUser");
	char closeName[16];
	PackedName(closeKey, closeName);
	VDStringA tombstone;
	AT_PORTABLE_TEST_ASSERT(context, key.getString(closeName, tombstone) && tombstone.empty());

	VDAccelTableDefinition futureBase(base);
	futureBase.Add(Entry("Command.Future", 3, 'F', 0));
	VDAccelTableDefinition withFuture;
	withFuture.Load(key, futureBase, nullptr, 0);
	AT_PORTABLE_TEST_ASSERT(context, withFuture.GetSize() == 2);
	AT_PORTABLE_TEST_ASSERT(context, ContainsAccel(withFuture, 'F', 0, "Command.Future"));
	AT_PORTABLE_TEST_ASSERT(context, ContainsAccel(withFuture, 'O', VDUIAccelerator::kModCtrl, "Command.OpenUser"));
	return true;
}

bool ATTestDitaAccelTableLoadNameParsingAndWrongValueTypes(ATPortableTestContext& context) {
	RegistryScope registryScope;
	VDAccelTableDefinition base;
	base.Add(Entry("Command.Base", 7, 2, 0));
	VDRegistryKey key("DitaAccelLoadNamesPortable", false, true);
	key.setString("1", "Unknown.One");
	key.setString("000000000", "too many digits");
	key.setString("NotHex", "not an accelerator");
	key.setInt("00000002", 99);
	key.setString("00000000", "zero key is ignored");

	VDAccelTableDefinition loaded;
	loaded.Load(key, base, nullptr, 0);
	AT_PORTABLE_TEST_ASSERT(context, loaded.GetSize() == 2);
	VDUIAccelerator one { 1, 0 };
	VDUIAccelerator two { 2, 0 };
	AT_PORTABLE_TEST_ASSERT(context, loaded(one) && std::strcmp(loaded(one)->mpCommand, "Unknown.One") == 0);
	AT_PORTABLE_TEST_ASSERT(context, loaded(two) && std::strcmp(loaded(two)->mpCommand, "Command.Base") == 0);
	return true;
}
