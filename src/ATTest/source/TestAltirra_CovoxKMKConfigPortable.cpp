#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <uiconfgeneric.h>
#include <array>
#include <cstring>
#include <cwchar>
#include <string>
#include "genericconfigportablefixture.h"

using namespace ATGenericConfigTest;

static bool ATTestPropertyHasType(const ATPropertySet& props, const char *target, ATPropertyType type) {
	bool found = false;
	props.EnumProperties([&](const char *name, const ATPropertyValue& value) {
		if (!strcmp(name, target))
			found = value.mType == type;
	});
	return found;
}

bool ATTestAltirraGenericIntDropWriteMapping(ATPortableTestContext& context) {
	HeadlessView view;
	auto& field = view.AddIntDropDown();
	field.AddChoice(0, L"Small").AddChoice(1, L"Large")
		.SetDefault(0)
		.SetTag("base")
		.SetReadMapping([](const ATPropertySet& props) {
			return props.GetUint32("base", 0) == 0xD600 && props.GetUint32("size", 0) == 0x100 ? 1 : 0;
		})
		.SetWriteMapping([](ATPropertySet& props, sint32 value) {
			props.SetUint32("base", value ? 0xD600 : 0xD100);
			props.SetUint32("size", value ? 0x100 : 0x40);
		});

	ATPropertySet properties;
	properties.SetUint32("base", 0xD100);
	properties.SetUint32("size", 0x40);
	properties.SetString("unrelated", L"keep me");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, field.GetValue() == 0);
	field.SetValue(1);
	view.Write(properties);
	AT_PORTABLE_TEST_ASSERT(context, properties.GetUint32("base") == 0xD600 && properties.GetUint32("size") == 0x100);
	AT_PORTABLE_TEST_ASSERT(context, ATTestPropertyHasType(properties, "base", kATPropertyType_Uint32));
	AT_PORTABLE_TEST_ASSERT(context, ATTestPropertyHasType(properties, "size", kATPropertyType_Uint32));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(properties.GetString("unrelated"), L"keep me"));
	return true;
}

bool ATTestAltirraKMKJZIDEConfig(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevKMKJZIDE);
	auto& id = view.Find<IntDropField>("id");
	AT_PORTABLE_TEST_ASSERT(context, view.fields.size() == 1);
	AT_PORTABLE_TEST_ASSERT(context, id.defaultValue == 0 && id.choices.size() == 8);
	for (sint32 i = 0; i < 8; ++i)
		AT_PORTABLE_TEST_ASSERT(context, id.choices[(size_t)i].first == i);

	ATPropertySet properties;
	properties.SetBool("enablesdx", true);
	properties.SetString("unrelated", L"preserved");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, id.GetValue() == 0);
	id.SetValue(7);
	ATPropertySet changed = properties;
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context, changed.GetUint32("id") == 7);
	AT_PORTABLE_TEST_ASSERT(context, ATTestPropertyHasType(changed, "id", kATPropertyType_Uint32));
	AT_PORTABLE_TEST_ASSERT(context, changed.GetBool("enablesdx", false));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(changed.GetString("unrelated"), L"preserved"));

	changed.SetUint32("id", 8);
	view.Read(changed);
	AT_PORTABLE_TEST_ASSERT(context, id.GetValue() == 0);
	return true;
}

bool ATTestAltirraCovoxConfig(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevCovox);
	auto& address = view.Find<IntDropField>("base");
	auto& channels = view.Find<IntDropField>("channels");
	const std::array<uint32, 6> bases = { 0xD100, 0xD280, 0xD500, 0xD600, 0xD600, 0xD700 };
	const std::array<uint32, 6> sizes = { 0x100, 0x080, 0x100, 0x040, 0x100, 0x100 };
	AT_PORTABLE_TEST_ASSERT(context, address.defaultValue == 4 && address.choices.size() == bases.size());
	AT_PORTABLE_TEST_ASSERT(context, channels.defaultValue == 4 && channels.choices.size() == 2);

	ATPropertySet properties;
	properties.SetString("unrelated", L"preserved");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, address.GetValue() == 4 && channels.GetValue() == 4);
	view.Write(properties);
	AT_PORTABLE_TEST_ASSERT(context, properties.GetUint32("base") == bases[4] && properties.GetUint32("size") == sizes[4]);
	AT_PORTABLE_TEST_ASSERT(context, properties.GetUint32("channels") == 4);

	for (sint32 i = 0; i < (sint32)bases.size(); ++i) {
		address.SetValue(i);
		channels.SetValue(i & 1 ? 1 : 4);
		ATPropertySet changed = properties;
		view.Write(changed);
		AT_PORTABLE_TEST_ASSERT(context, changed.GetUint32("base") == bases[(size_t)i]);
		AT_PORTABLE_TEST_ASSERT(context, changed.GetUint32("size") == sizes[(size_t)i]);
		AT_PORTABLE_TEST_ASSERT(context, ATTestPropertyHasType(changed, "base", kATPropertyType_Uint32));
		AT_PORTABLE_TEST_ASSERT(context, ATTestPropertyHasType(changed, "size", kATPropertyType_Uint32));
		AT_PORTABLE_TEST_ASSERT(context, changed.GetUint32("channels") == (i & 1 ? 1U : 4U));
		view.Read(changed);
		AT_PORTABLE_TEST_ASSERT(context, address.GetValue() == i);
		AT_PORTABLE_TEST_ASSERT(context, channels.GetValue() == (i & 1 ? 1 : 4));
		AT_PORTABLE_TEST_ASSERT(context, !wcscmp(changed.GetString("unrelated"), L"preserved"));
	}

	properties.SetUint32("base", 0xD600);
	properties.SetUint32("size", 0x40);
	properties.SetUint32("channels", 0);
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, address.GetValue() == 3 && channels.GetValue() == 1);
	properties.SetUint32("base", 0xD600);
	properties.SetUint32("size", 0x20);
	properties.SetUint32("channels", 9);
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, address.GetValue() == 4 && channels.GetValue() == 4);
	properties.SetUint32("base", 0x1234);
	properties.SetUint32("size", 0x100);
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, address.GetValue() == 4);
	return true;
}
