#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <uiconfgeneric.h>
#include <cstring>
#include <cwchar>
#include "genericconfigportablefixture.h"

using namespace ATGenericConfigTest;

static bool ATTestSliderPropertyHasType(const ATPropertySet& props, const char *target, ATPropertyType type) {
	bool found = false;
	props.EnumProperties([&](const char *name, const ATPropertyValue& value) {
		if (!strcmp(name, target))
			found = value.mType == type;
	});
	return found;
}

bool ATTestAltirraGenericSliderPropertyMapping(ATPortableTestContext& context) {
	HeadlessView view;
	auto& slider = view.AddSlider();
	slider.SetRange(200, 400)
		.SetDefault(266)
		.SetTag("rate")
		.SetReadMapping([](const ATPropertySet& props) {
			return (sint32)props.GetFloat("rate", 266.0f);
		})
		.SetWriteMapping([](ATPropertySet& props, sint32 value) {
			props.SetFloat("rate", (float)value);
		});

	ATPropertySet properties;
	properties.SetFloat("rate", 333.9f);
	properties.SetString("unrelated", L"preserved");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, slider.GetValue() == 333);

	slider.SetValue(371);
	ATPropertySet changed = properties;
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context, changed.GetFloat("rate") == 371.0f);
	AT_PORTABLE_TEST_ASSERT(context, ATTestSliderPropertyHasType(changed, "rate", kATPropertyType_Float));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(changed.GetString("unrelated"), L"preserved"));
	return true;
}

bool ATTestAltirraGenericSliderDisplayOptions(ATPortableTestContext& context) {
	HeadlessView view;
	bool displayEnabled = false;
	bool fieldEnabled = true;
	view.AddSlider().SetRange(200, 400)
		.SetPage(10)
		.SetDefault(266)
		.SetDisplaySuffix(L" RPM")
		.SetDisplayEnableExpr([&] { return displayEnabled; })
		.SetEnableExpr([&] { return fieldEnabled; })
		.SetTag("autospeedrate");
	auto& slider = view.Find<SliderField>("autospeedrate");
	AT_PORTABLE_TEST_ASSERT(context, slider.displaySuffix == L" RPM");
	AT_PORTABLE_TEST_ASSERT(context, slider.page == 10 && slider.defaultValue == 266);
	AT_PORTABLE_TEST_ASSERT(context, slider.IsEnabled() && slider.displayEnable && !slider.displayEnable());

	ATPropertySet properties;
	properties.SetUint32("autospeedrate", 350);
	properties.SetString("unrelated", L"keep");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, slider.GetValue() == 350);
	displayEnabled = true;
	AT_PORTABLE_TEST_ASSERT(context, slider.IsEnabled() && slider.displayEnable());
	displayEnabled = false;
	AT_PORTABLE_TEST_ASSERT(context, slider.IsEnabled() && !slider.displayEnable());
	AT_PORTABLE_TEST_ASSERT(context, slider.GetValue() == 350);

	ATPropertySet changed = properties;
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context, changed.GetUint32("autospeedrate") == 350);
	AT_PORTABLE_TEST_ASSERT(context, ATTestSliderPropertyHasType(changed, "autospeedrate", kATPropertyType_Uint32));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(changed.GetString("unrelated"), L"keep"));

	fieldEnabled = false;
	AT_PORTABLE_TEST_ASSERT(context, !slider.IsEnabled());
	displayEnabled = true;
	AT_PORTABLE_TEST_ASSERT(context, slider.displayEnable());
	displayEnabled = false;
	AT_PORTABLE_TEST_ASSERT(context, !slider.displayEnable());
	AT_PORTABLE_TEST_ASSERT(context, slider.GetValue() == 350);

	slider.SetValue(266);
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context, !ATTestSliderPropertyHasType(changed, "autospeedrate", kATPropertyType_Uint32));
	AT_PORTABLE_TEST_ASSERT(context, changed.GetUint32("autospeedrate", 266) == 266);
	return true;
}
