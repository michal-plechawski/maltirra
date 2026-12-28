#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <uiconfgeneric.h>
#include <array>
#include <cstring>
#include <cwchar>
#include "genericconfigportablefixture.h"

using namespace ATGenericConfigTest;

static bool ATTestKMK2PropertyHasType(const ATPropertySet& props, const char *target, ATPropertyType type) {
	bool found = false;
	props.EnumProperties([&](const char *name, const ATPropertyValue& value) {
		if (!strcmp(name, target))
			found = value.mType == type;
	});
	return found;
}

bool ATTestAltirraKMKJZIDE2ConfigDefaultsAndBindings(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevKMKJZIDE2);
	AT_PORTABLE_TEST_ASSERT(context, view.fields.size() == 5);

	auto& revision = view.Find<IntDropField>("revision");
	auto& id = view.Find<IntDropField>("id");
	auto& enablesdx = view.Find<BoolField>("enablesdx");
	auto& writeprotect = view.Find<BoolField>("writeprotect");
	auto& nvramguard = view.Find<BoolField>("nvramguard");
	const std::array<const wchar_t *, 4> revisionLabels = {
		L"Rev. C", L"Rev. D", L"Rev. Ds/S (rev.D with Covox)", L"Rev. E"
	};
	AT_PORTABLE_TEST_ASSERT(context, revision.defaultValue == 1 && revision.choices.size() == revisionLabels.size());
	for (size_t i = 0; i < revisionLabels.size(); ++i)
		AT_PORTABLE_TEST_ASSERT(context, revision.choices[i].first == (sint32)i && revision.choices[i].second == revisionLabels[i]);
	AT_PORTABLE_TEST_ASSERT(context, id.defaultValue == 0 && id.choices.size() == 8);
	AT_PORTABLE_TEST_ASSERT(context, enablesdx.defaultValue && !writeprotect.defaultValue && nvramguard.defaultValue);
	// Shared captions retain Windows mnemonics; native renderers remove them.
	AT_PORTABLE_TEST_ASSERT(context, enablesdx.text == L"&Enable SpartaDOS X module on boot");
	AT_PORTABLE_TEST_ASSERT(context, writeprotect.text == L"&Write protect hard disks");
	AT_PORTABLE_TEST_ASSERT(context, nvramguard.text == L"Protect &NVRAM contents against reset during clock read");

	ATPropertySet properties;
	properties.SetString("unrelated", L"preserved");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, revision.GetValue() == 1 && id.GetValue() == 0);
	AT_PORTABLE_TEST_ASSERT(context, enablesdx.GetValue() && !writeprotect.GetValue() && nvramguard.GetValue());
	ATPropertySet defaultsOut = properties;
	view.Write(defaultsOut);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(defaultsOut.GetString("revision"), L"d") && defaultsOut.GetUint32("id") == 0);
	AT_PORTABLE_TEST_ASSERT(context, !ATTestKMK2PropertyHasType(defaultsOut, "enablesdx", kATPropertyType_Bool));
	AT_PORTABLE_TEST_ASSERT(context, !ATTestKMK2PropertyHasType(defaultsOut, "writeprotect", kATPropertyType_Bool));
	AT_PORTABLE_TEST_ASSERT(context, !ATTestKMK2PropertyHasType(defaultsOut, "nvramguard", kATPropertyType_Bool));

	const std::array<const wchar_t *, 4> revisionValues = { L"c", L"d", L"s", L"e" };
	for (sint32 i = 0; i < 4; ++i) {
		revision.SetValue(i);
		ATPropertySet changed = properties;
		view.Write(changed);
		AT_PORTABLE_TEST_ASSERT(context, !wcscmp(changed.GetString("revision"), revisionValues[(size_t)i]));
		AT_PORTABLE_TEST_ASSERT(context, ATTestKMK2PropertyHasType(changed, "revision", kATPropertyType_String16));
		view.Read(changed);
		AT_PORTABLE_TEST_ASSERT(context, revision.GetValue() == i);
	}

	revision.SetValue(2);
	id.SetValue(6);
	enablesdx.SetValueImpl(false);
	writeprotect.SetValueImpl(true);
	nvramguard.SetValueImpl(false);
	ATPropertySet changed = properties;
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(changed.GetString("revision"), L"s"));
	AT_PORTABLE_TEST_ASSERT(context, changed.GetUint32("id") == 6);
	AT_PORTABLE_TEST_ASSERT(context, ATTestKMK2PropertyHasType(changed, "id", kATPropertyType_Uint32));
	AT_PORTABLE_TEST_ASSERT(context, !changed.GetBool("enablesdx") && changed.GetBool("writeprotect"));
	AT_PORTABLE_TEST_ASSERT(context, !changed.GetBool("nvramguard"));
	AT_PORTABLE_TEST_ASSERT(context, ATTestKMK2PropertyHasType(changed, "enablesdx", kATPropertyType_Bool));
	AT_PORTABLE_TEST_ASSERT(context, ATTestKMK2PropertyHasType(changed, "writeprotect", kATPropertyType_Bool));
	AT_PORTABLE_TEST_ASSERT(context, ATTestKMK2PropertyHasType(changed, "nvramguard", kATPropertyType_Bool));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(changed.GetString("unrelated"), L"preserved"));
	return true;
}

bool ATTestAltirraKMKJZIDE2ConfigNormalization(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevKMKJZIDE2);
	auto& revision = view.Find<IntDropField>("revision");
	auto& id = view.Find<IntDropField>("id");
	auto& enablesdx = view.Find<BoolField>("enablesdx");
	auto& writeprotect = view.Find<BoolField>("writeprotect");
	auto& nvramguard = view.Find<BoolField>("nvramguard");

	ATPropertySet properties;
	properties.SetString("revision", L"unknown revision");
	properties.SetUint32("id", 0xFFFFFFFFU);
	properties.SetBool("enablesdx", false);
	properties.SetBool("writeprotect", true);
	properties.SetBool("nvramguard", false);
	properties.SetString("unrelated", L"keep");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, revision.GetValue() == 1 && id.GetValue() == 0);
	AT_PORTABLE_TEST_ASSERT(context, !enablesdx.GetValue() && writeprotect.GetValue() && !nvramguard.GetValue());

	ATPropertySet normalized = properties;
	view.Write(normalized);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(normalized.GetString("revision"), L"d"));
	AT_PORTABLE_TEST_ASSERT(context, normalized.GetUint32("id") == 0);
	AT_PORTABLE_TEST_ASSERT(context, !normalized.GetBool("enablesdx") && normalized.GetBool("writeprotect"));
	AT_PORTABLE_TEST_ASSERT(context, !normalized.GetBool("nvramguard"));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(normalized.GetString("unrelated"), L"keep"));

	properties.SetString("revision", L"s");
	properties.SetUint32("id", 7);
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, revision.GetValue() == 2 && id.GetValue() == 7);
	properties.SetString("revision", L"e");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, revision.GetValue() == 3);
	return true;
}
