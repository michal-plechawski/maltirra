#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <uiconfgeneric.h>
#include <cstring>
#include <cwchar>
#include <stdexcept>
#include <string>
#include "genericconfigportablefixture.h"

using namespace ATGenericConfigTest;

static bool ATTestGenericPropertyHasType(const ATPropertySet& props, const char *target, ATPropertyType type) {
	bool found = false;
	props.EnumProperties([&](const char *name, const ATPropertyValue& value) {
		if (!strcmp(name, target))
			found = value.mType == type;
	});
	return found;
}

bool ATTestAltirraGenericBoolPropertyMapping(ATPortableTestContext& context) {
	HeadlessView view;
	auto& lowBit = view.AddCheckbox();
	lowBit.SetDefault(false)
		.SetLabel(L"Mapped checkbox")
		.SetTag("flags")
		.SetReadMapping([](const ATPropertySet& props) {
			return (props.GetUint32("flags", 0) & 0x04) != 0;
		})
		.SetWriteMapping([](ATPropertySet& props, bool value) {
			uint32 flags = props.GetUint32("flags", 0);
			flags = (flags & ~0x04U) | (value ? 0x04U : 0U);
			props.SetUint32("flags", flags);
		});
	auto& highBitView = view.AddBoolDropDown();
	highBitView.SetDefault(false)
		.SetChoices(L"Disabled", L"Enabled")
		.SetLabel(L"Mapped switch")
		.SetTag("flags")
		.SetReadMapping([](const ATPropertySet& props) {
			return (props.GetUint32("flags", 0) & 0x80) != 0;
		})
		.SetWriteMapping([](ATPropertySet& props, bool value) {
			uint32 flags = props.GetUint32("flags", 0);
			flags = (flags & ~0x80U) | (value ? 0x80U : 0U);
			props.SetUint32("flags", flags);
		});
	auto& highBit = static_cast<BoolDropField&>(highBitView);

	auto& fallback = view.AddCheckbox();
	fallback.SetDefault(true).SetTag("fallback");
	auto& boolDrop = view.AddBoolDropDown();
	boolDrop.SetChoices(L"Off", L"On").SetDefault(false).SetTag("booldrop");

	ATPropertySet properties;
	properties.SetUint32("flags", 0xA1);
	properties.SetBool("fallback", false);
	properties.SetBool("booldrop", true);
	properties.SetString("unrelated", L"preserved");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, !lowBit.GetValue() && highBit.GetValue());
	AT_PORTABLE_TEST_ASSERT(context, !fallback.GetValue() && boolDrop.GetValue());
	AT_PORTABLE_TEST_ASSERT(context, highBit.falseText == L"Disabled" && highBit.trueText == L"Enabled");

	lowBit.SetValue(true);
	highBit.SetValue(false);
	fallback.SetValue(false);
	boolDrop.SetValue(false);
	ATPropertySet changed = properties;
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context, changed.GetUint32("flags") == 0x25);
	AT_PORTABLE_TEST_ASSERT(context, ATTestGenericPropertyHasType(changed, "flags", kATPropertyType_Uint32));
	AT_PORTABLE_TEST_ASSERT(context, !changed.GetBool("fallback", true));
	AT_PORTABLE_TEST_ASSERT(context, ATTestGenericPropertyHasType(changed, "fallback", kATPropertyType_Bool));
	AT_PORTABLE_TEST_ASSERT(context, !ATTestGenericPropertyHasType(changed, "booldrop", kATPropertyType_Bool));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(changed.GetString("unrelated"), L"preserved"));

	fallback.SetValue(true);
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context, changed.GetBool("fallback", true));
	AT_PORTABLE_TEST_ASSERT(context, !ATTestGenericPropertyHasType(changed, "fallback", kATPropertyType_Bool));

	lowBit.SetValue(false);
	highBit.SetValue(true);
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context, changed.GetUint32("flags") == 0xA1);
	return true;
}

bool ATTestAltirraGenericDirectoryPathBinding(ATPortableTestContext& context) {
	HeadlessView view;
	view.AddPath().SetDirectory()
		.SetRequired(true)
		.SetBrowseKey(0x76666174)
		.SetBrowseCaption(L"Select path to map")
		.SetTag("path");
	auto& path = view.Find<PathField>("path");

	AT_PORTABLE_TEST_ASSERT(context, path.directory && !path.save && !path.image);
	AT_PORTABLE_TEST_ASSERT(context, path.browseKey == 0x76666174);
	AT_PORTABLE_TEST_ASSERT(context, path.browseCaption == L"Select path to map");
	AT_PORTABLE_TEST_ASSERT(context, path.required);

	ATPropertySet properties;
	properties.SetString("path", L"/temporary/original");
	properties.SetString("unrelated", L"keep");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(path.GetValue(), L"/temporary/original"));
	path.SetValue(L"/temporary/selected");
	ATPropertySet changed = properties;
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(changed.GetString("path"), L"/temporary/selected"));
	AT_PORTABLE_TEST_ASSERT(context, ATTestGenericPropertyHasType(changed, "path", kATPropertyType_String16));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(changed.GetString("unrelated"), L"keep"));

	path.SetValue(L"");
	bool rejected = false;
	try {
		view.Write(changed);
	} catch (const std::invalid_argument&) {
		rejected = true;
	}
	AT_PORTABLE_TEST_ASSERT(context, rejected);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(changed.GetString("path"), L"/temporary/selected"));
	return true;
}
