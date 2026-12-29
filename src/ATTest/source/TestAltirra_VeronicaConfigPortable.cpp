#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <uiconfgeneric.h>
#include <cstring>
#include <cwchar>
#include "genericconfigportablefixture.h"

namespace {
using namespace ATGenericConfigTest;

bool HasProperty(const ATPropertySet& props, const char *tag) {
	bool found = false;
	props.EnumProperties([&](const char *name, const ATPropertyValue&) {
		if (!std::strcmp(name, tag)) found = true;
	});
	return found;
}

bool HasBoolFlag(const ATPropertySet& props) {
	bool found = false;
	props.EnumProperties([&](const char *name, const ATPropertyValue& value) {
		if (!std::strcmp(name, "version1"))
			found = value.mType == kATPropertyType_Bool && value.mValBool;
	});
	return found;
}
}

bool ATTestAltirraVeronicaConfigDefaultsAndVersion(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevVeronica);
	auto& version = view.Find<IntDropField>("version1");
	AT_PORTABLE_TEST_ASSERT(context, view.fields.size() == 1 && version.hasDefault && version.defaultValue == 1);
	AT_PORTABLE_TEST_ASSERT(context, version.label == L"&Version" && version.choices.size() == 2);
	AT_PORTABLE_TEST_ASSERT(context, version.choices[0].first == 0 && version.choices[0].second == L"V1 - three RAM chips");
	AT_PORTABLE_TEST_ASSERT(context, version.choices[1].first == 1 && version.choices[1].second == L"V2 - single RAM chip");

	ATPropertySet props;
	props.SetString("unrelated", L"zachowaj ustawienia");
	view.Read(props);
	AT_PORTABLE_TEST_ASSERT(context, version.GetValue() == 1);
	view.Write(props);
	AT_PORTABLE_TEST_ASSERT(context, !HasProperty(props, "version1"));
	version.SetValue(0);
	view.Write(props);
	AT_PORTABLE_TEST_ASSERT(context, HasBoolFlag(props));
	AT_PORTABLE_TEST_ASSERT(context, !std::wcscmp(props.GetString("unrelated"), L"zachowaj ustawienia"));
	version.SetValue(1);
	view.Write(props);
	AT_PORTABLE_TEST_ASSERT(context, !HasProperty(props, "version1") && !props.GetBool("version1", false));
	AT_PORTABLE_TEST_ASSERT(context, !std::wcscmp(props.GetString("unrelated"), L"zachowaj ustawienia"));
	return true;
}

bool ATTestAltirraVeronicaConfigLegacyValues(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevVeronica);
	auto& version = view.Find<IntDropField>("version1");
	for (int test = 0; test < 11; ++test) {
		ATPropertySet props;
		bool expectV1 = false;
		switch (test) {
			case 0: break;
			case 1: props.SetBool("version1", false); break;
			case 2: props.SetBool("version1", true); expectV1 = true; break;
			case 3: props.SetUint32("version1", 0); break;
			case 4: props.SetUint32("version1", 42); expectV1 = true; break;
			case 5: props.SetInt32("version1", -1); expectV1 = true; break;
			case 6: props.SetFloat("version1", 0.25f); expectV1 = true; break;
			case 7: props.SetDouble("version1", 0.0); break;
			case 8: props.SetString("version1", L"true"); expectV1 = true; break;
			case 9: props.SetString("version1", L"false"); break;
			case 10: props.SetString("version1", L"invalid"); break;
		}
		props.SetUint32("other", 317);
		view.Read(props);
		AT_PORTABLE_TEST_ASSERT(context, version.GetValue() == (expectV1 ? 0 : 1));
		view.Write(props);
		AT_PORTABLE_TEST_ASSERT(context, expectV1 ? HasBoolFlag(props) : !HasProperty(props, "version1"));
		AT_PORTABLE_TEST_ASSERT(context, props.GetUint32("other") == 317);
	}
	ATPropertySet props;
	view.Read(props);
	version.SetValue(-1);
	AT_PORTABLE_TEST_ASSERT(context, version.GetValue() == 1);
	version.SetValue(2);
	AT_PORTABLE_TEST_ASSERT(context, version.GetValue() == 1);
	view.Write(props);
	AT_PORTABLE_TEST_ASSERT(context, !HasProperty(props, "version1"));
	return true;
}
