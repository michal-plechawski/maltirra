#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <uiconfgeneric.h>
#include <array>
#include <cstring>
#include <cwchar>
#include <string>
#include "genericconfigportablefixture.h"

using namespace ATGenericConfigTest;

static bool ATTestPercomPropertyHasType(const ATPropertySet& props, const char *target, ATPropertyType type) {
	bool found = false;
	props.EnumProperties([&](const char *name, const ATPropertyValue& value) {
		if (!strcmp(name, target))
			found = value.mType == type;
	});
	return found;
}

static void ATTestPercomSetDriveTypes(HeadlessView& view, sint32 value) {
	for (uint32 i = 0; i < 4; ++i) {
		const char *tag = i == 0 ? "drivetype0" : i == 1 ? "drivetype1" : i == 2 ? "drivetype2" : "drivetype3";
		view.Find<IntDropField>(tag).SetValue(value);
	}
}

bool ATTestAltirraPercomRFDConfig(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevPercomRFD);
	AT_PORTABLE_TEST_ASSERT(context, view.fields.size() == 5);
	auto& id = view.Find<IntDropField>("id");
	AT_PORTABLE_TEST_ASSERT(context, id.defaultValue == 0 && id.choices.size() == 8);
	AT_PORTABLE_TEST_ASSERT(context, id.choices[0].second == L"Drive 1 (D1:)" && id.choices[7].second == L"Drive 8 (D8:)");

	ATPropertySet properties;
	properties.SetString("unrelated", L"preserved");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, id.GetValue() == 0);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("drivetype0").GetValue() == 1);
	for (uint32 i = 1; i < 4; ++i) {
		const char *tag = i == 1 ? "drivetype1" : i == 2 ? "drivetype2" : "drivetype3";
		AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>(tag).GetValue() == 0);
	}

	properties.SetUint32("id", 9);
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, id.GetValue() == 1);
	id.SetValue(7);
	ATTestPercomSetDriveTypes(view, 2);
	ATPropertySet changed = properties;
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context, changed.GetUint32("id") == 7);
	AT_PORTABLE_TEST_ASSERT(context, ATTestPercomPropertyHasType(changed, "id", kATPropertyType_Uint32));
	for (uint32 i = 0; i < 4; ++i) {
		const char *tag = i == 0 ? "drivetype0" : i == 1 ? "drivetype1" : i == 2 ? "drivetype2" : "drivetype3";
		AT_PORTABLE_TEST_ASSERT(context, changed.GetUint32(tag) == 2);
		AT_PORTABLE_TEST_ASSERT(context, ATTestPercomPropertyHasType(changed, tag, kATPropertyType_Uint32));
	}
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(changed.GetString("unrelated"), L"preserved"));
	return true;
}

bool ATTestAltirraPercomATConfig(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevPercomAT);
	AT_PORTABLE_TEST_ASSERT(context, view.fields.size() == 5);
	auto& fdc = view.Find<IntDropField>("fdc");
	AT_PORTABLE_TEST_ASSERT(context, fdc.defaultValue == 0 && fdc.choices.size() == 3);
	AT_PORTABLE_TEST_ASSERT(context, fdc.choices[0].second == L"1771+1791 (double density, side compare optional)");
	AT_PORTABLE_TEST_ASSERT(context, fdc.choices[1].second == L"1771+1795 (double density, side compare always on)");
	AT_PORTABLE_TEST_ASSERT(context, fdc.choices[2].second == L"1771 (single density only)");

	ATPropertySet properties;
	properties.SetString("unrelated", L"preserved");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, fdc.GetValue() == 0);
	for (sint32 choice = 0; choice < 3; ++choice) {
		fdc.SetValue(choice);
		ATPropertySet changed = properties;
		view.Write(changed);
		AT_PORTABLE_TEST_ASSERT(context, changed.GetBool("use1795") == (choice == 1));
		AT_PORTABLE_TEST_ASSERT(context, changed.GetBool("ddcapable") == (choice != 2));
		AT_PORTABLE_TEST_ASSERT(context, ATTestPercomPropertyHasType(changed, "use1795", kATPropertyType_Bool));
		AT_PORTABLE_TEST_ASSERT(context, ATTestPercomPropertyHasType(changed, "ddcapable", kATPropertyType_Bool));
		view.Read(changed);
		AT_PORTABLE_TEST_ASSERT(context, fdc.GetValue() == choice);
		AT_PORTABLE_TEST_ASSERT(context, !wcscmp(changed.GetString("unrelated"), L"preserved"));
	}
	return true;
}

bool ATTestAltirraPercomATSPDConfig(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevPercomATSPD);
	AT_PORTABLE_TEST_ASSERT(context, view.fields.size() == 5);
	auto& fdc = view.Find<IntDropField>("fdc");
	AT_PORTABLE_TEST_ASSERT(context, fdc.defaultValue == 0 && fdc.choices.size() == 2);
	AT_PORTABLE_TEST_ASSERT(context, fdc.choices[0].second == L"1791 (side compare optional)");
	AT_PORTABLE_TEST_ASSERT(context, fdc.choices[1].second == L"1795 (side compare always on)");

	ATPropertySet properties;
	properties.SetString("unrelated", L"preserved");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, fdc.GetValue() == 0);
	fdc.SetValue(1);
	ATPropertySet changed = properties;
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context, changed.GetBool("use1795"));
	AT_PORTABLE_TEST_ASSERT(context, ATTestPercomPropertyHasType(changed, "use1795", kATPropertyType_Bool));
	AT_PORTABLE_TEST_ASSERT(context, !ATTestPercomPropertyHasType(changed, "ddcapable", kATPropertyType_Bool));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(changed.GetString("unrelated"), L"preserved"));

	properties.SetBool("use1795", true);
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, fdc.GetValue() == 1);
	return true;
}
