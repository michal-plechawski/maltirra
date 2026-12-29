#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <uiconfgeneric.h>
#include <cmath>
#include <cstring>
#include <cwchar>
#include <limits>
#include "genericconfigportablefixture.h"

using namespace ATGenericConfigTest;

static bool ATTestHappy810PropertyHasType(const ATPropertySet& props, const char *target, ATPropertyType type) {
	bool found = false;
	props.EnumProperties([&](const char *name, const ATPropertyValue& value) {
		if (!strcmp(name, target))
			found = value.mType == type;
	});
	return found;
}

static bool ATTestHappy810PropertyExists(const ATPropertySet& props, const char *target) {
	bool found = false;
	props.EnumProperties([&](const char *name, const ATPropertyValue&) {
		if (!strcmp(name, target))
			found = true;
	});
	return found;
}

bool ATTestAltirraHappy810ConfigDefaultsAndRate(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevHappy810);
	auto& driveId = view.Find<IntDropField>("id");
	auto& autoSpeed = view.Find<BoolField>("autospeed");
	auto& rate = view.Find<SliderField>("autospeedrate");
	AT_PORTABLE_TEST_ASSERT(context, view.fields.size() == 3);
	AT_PORTABLE_TEST_ASSERT(context, driveId.defaultValue == 0 && driveId.choices.size() == 4);
	AT_PORTABLE_TEST_ASSERT(context, autoSpeed.defaultValue == false);
	AT_PORTABLE_TEST_ASSERT(context, rate.defaultValue == 266 && rate.writeDefault);
	AT_PORTABLE_TEST_ASSERT(context, rate.minValue == 200 && rate.maxValue == 400 && rate.page == 10);
	AT_PORTABLE_TEST_ASSERT(context, rate.displaySuffix == L" RPM");
	AT_PORTABLE_TEST_ASSERT(context, rate.displayEnable && !rate.displayEnable());

	ATPropertySet properties;
	properties.SetBool("slow", true);
	properties.SetString("unrelated", L"preserved");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, driveId.GetValue() == 0 && !autoSpeed.GetValue());
	AT_PORTABLE_TEST_ASSERT(context, rate.GetValue() == 266);
	view.Write(properties);
	AT_PORTABLE_TEST_ASSERT(context, properties.GetUint32("id") == 0);
	AT_PORTABLE_TEST_ASSERT(context, !properties.GetBool("autospeed", false));
	AT_PORTABLE_TEST_ASSERT(context, !ATTestHappy810PropertyExists(properties, "autospeed"));
	AT_PORTABLE_TEST_ASSERT(context, properties.GetFloat("autospeedrate") == 266.0f);
	AT_PORTABLE_TEST_ASSERT(context, ATTestHappy810PropertyHasType(properties, "id", kATPropertyType_Uint32));
	AT_PORTABLE_TEST_ASSERT(context, ATTestHappy810PropertyHasType(properties, "autospeedrate", kATPropertyType_Float));
	AT_PORTABLE_TEST_ASSERT(context, properties.GetBool("slow"));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(properties.GetString("unrelated"), L"preserved"));
	return true;
}

bool ATTestAltirraHappy810ConfigNormalization(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevHappy810);
	auto& driveId = view.Find<IntDropField>("id");
	auto& autoSpeed = view.Find<BoolField>("autospeed");
	auto& rate = view.Find<SliderField>("autospeedrate");

	struct RateCase { float input; sint32 expected; };
	const RateCase cases[] = {
		{ 199.9f, 200 }, { 200.0f, 200 }, { 266.9f, 266 }, { 399.9f, 399 }, { 400.9f, 400 },
		{ std::numeric_limits<float>::quiet_NaN(), 266 },
		{ std::numeric_limits<float>::infinity(), 266 },
	};
	for (const auto& test : cases) {
		ATPropertySet input;
		input.SetFloat("autospeedrate", test.input);
		view.Read(input);
		AT_PORTABLE_TEST_ASSERT(context, rate.GetValue() == test.expected);
	}

	ATPropertySet input;
	input.SetUint32("id", UINT32_MAX);
	input.SetBool("autospeed", true);
	input.SetFloat("autospeedrate", 320.75f);
	input.SetBool("slow", true);
	input.SetString("unrelated", L"kept");
	view.Read(input);
	AT_PORTABLE_TEST_ASSERT(context, driveId.GetValue() == 3 && autoSpeed.GetValue());
	AT_PORTABLE_TEST_ASSERT(context, rate.GetValue() == 320);
	AT_PORTABLE_TEST_ASSERT(context, rate.displayEnable && rate.displayEnable());

	// The rate remains writable and is retained even while autospeed is off.
	autoSpeed.SetValue(false);
	rate.SetValue(341);
	view.Write(input);
	AT_PORTABLE_TEST_ASSERT(context, input.GetUint32("id") == 3);
	AT_PORTABLE_TEST_ASSERT(context, !input.GetBool("autospeed", false));
	AT_PORTABLE_TEST_ASSERT(context, !ATTestHappy810PropertyExists(input, "autospeed"));
	AT_PORTABLE_TEST_ASSERT(context, input.GetFloat("autospeedrate") == 341.0f);
	AT_PORTABLE_TEST_ASSERT(context, ATTestHappy810PropertyHasType(input, "autospeedrate", kATPropertyType_Float));
	AT_PORTABLE_TEST_ASSERT(context, input.GetBool("slow") && !wcscmp(input.GetString("unrelated"), L"kept"));
	AT_PORTABLE_TEST_ASSERT(context, rate.displayEnable && !rate.displayEnable());
	return true;
}
