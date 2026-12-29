#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <uiconfgeneric.h>
#include <cstring>
#include <cwchar>
#include <stdexcept>
#include "genericconfigportablefixture.h"

using namespace ATGenericConfigTest;

static bool ATTestDongleConfigPropertyHasType(const ATPropertySet& props, const char *target, ATPropertyType type) {
	bool found = false;
	props.EnumProperties([&](const char *name, const ATPropertyValue& value) {
		if (!strcmp(name, target))
			found = value.mType == type;
	});
	return found;
}

bool ATTestAltirraDongleConfigDefaultsAndNormalization(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevDongle);
	auto& port = view.Find<IntDropField>("port");
	auto& mapping = view.Find<StringEditField>("mapping");
	AT_PORTABLE_TEST_ASSERT(context, view.fields.size() == 2);
	AT_PORTABLE_TEST_ASSERT(context, port.defaultValue == 0 && port.choices.size() == 4);
	const wchar_t *const portChoices[] = {
		L"Port 1", L"Port 2", L"Port 3 (400/800 only)", L"Port 4 (400/800 only)"
	};
	for (sint32 i = 0; i < 4; ++i) {
		AT_PORTABLE_TEST_ASSERT(context, port.choices[(size_t)i].first == i);
		AT_PORTABLE_TEST_ASSERT(context, port.choices[(size_t)i].second == portChoices[i]);
	}
	AT_PORTABLE_TEST_ASSERT(context, mapping.defaultValue == L"FFFFFFFFFFFFFFFF" && mapping.writeDefault);

	ATPropertySet properties;
	properties.SetString("unrelated", L"preserved");
	properties.SetBool("other_flag", true);
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, port.GetValue() == 0);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(mapping.GetValue(), L"FFFFFFFFFFFFFFFF"));
	view.Write(properties);
	AT_PORTABLE_TEST_ASSERT(context, properties.GetUint32("port") == 0);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(properties.GetString("mapping"), L"FFFFFFFFFFFFFFFF"));
	AT_PORTABLE_TEST_ASSERT(context, properties.GetBool("other_flag"));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(properties.GetString("unrelated"), L"preserved"));
	AT_PORTABLE_TEST_ASSERT(context, ATTestDongleConfigPropertyHasType(properties, "port", kATPropertyType_Uint32));
	AT_PORTABLE_TEST_ASSERT(context, ATTestDongleConfigPropertyHasType(properties, "mapping", kATPropertyType_String16));

	const auto checkPort = [&](ATPropertySet& input, sint32 expected) {
		view.Read(input);
		return port.GetValue() == expected;
	};
	ATPropertySet portBool; portBool.SetBool("port", true);
	AT_PORTABLE_TEST_ASSERT(context, checkPort(portBool, 1));
	ATPropertySet portInt; portInt.SetInt32("port", 2);
	AT_PORTABLE_TEST_ASSERT(context, checkPort(portInt, 2));
	ATPropertySet portFloat; portFloat.SetFloat("port", 3.9f);
	AT_PORTABLE_TEST_ASSERT(context, checkPort(portFloat, 3));
	ATPropertySet portStringHex; portStringHex.SetString("port", L"$3");
	AT_PORTABLE_TEST_ASSERT(context, checkPort(portStringHex, 3));
	ATPropertySet portStringInvalid; portStringInvalid.SetString("port", L"3x");
	AT_PORTABLE_TEST_ASSERT(context, checkPort(portStringInvalid, 0));
	ATPropertySet portNegative; portNegative.SetInt32("port", -1);
	AT_PORTABLE_TEST_ASSERT(context, checkPort(portNegative, 0));
	ATPropertySet portTooLarge; portTooLarge.SetUint32("port", UINT32_MAX);
	AT_PORTABLE_TEST_ASSERT(context, checkPort(portTooLarge, 0));
	return true;
}

bool ATTestAltirraDongleConfigInvalidMappings(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevDongle);
	auto& port = view.Find<IntDropField>("port");
	auto& mapping = view.Find<StringEditField>("mapping");
	const wchar_t *const invalidMappings[] = {
		L"",
		L" \t\r\n ",
		L"0123456789ABCDE",          // 15 characters
		L"0123456789ABCDEF0",        // 17 characters
		L"01234567 9ABCDEF",         // internal whitespace
		L"0123456789ABCDEG",         // non-hex ASCII
		L"0123456789ABCDE\uFF26"     // non-ASCII full-width F
	};

	for (const wchar_t *invalid : invalidMappings) {
		ATPropertySet original;
		original.SetUint32("port", 2);
		original.SetString("mapping", L"1234567890ABCDEF");
		original.SetString("unrelated", L"untouched");
		view.Read(original);
		port.SetValue(3);
		mapping.SetValue(invalid);

		ATPropertySet draft = original;
		bool rejected = false;
		try {
			view.Write(draft);
		} catch (const std::invalid_argument& error) {
			rejected = true;
			AT_PORTABLE_TEST_ASSERT(context, !strcmp(error.what(), "The mapping string must be a set of 16 hexadecimal digits."));
		}
		AT_PORTABLE_TEST_ASSERT(context, rejected);
		AT_PORTABLE_TEST_ASSERT(context, draft.GetUint32("port") == 2);
		AT_PORTABLE_TEST_ASSERT(context, !wcscmp(draft.GetString("mapping"), L"1234567890ABCDEF"));
		AT_PORTABLE_TEST_ASSERT(context, !wcscmp(draft.GetString("unrelated"), L"untouched"));
		AT_PORTABLE_TEST_ASSERT(context, original.GetUint32("port") == 2);
		AT_PORTABLE_TEST_ASSERT(context, !wcscmp(original.GetString("mapping"), L"1234567890ABCDEF"));
		AT_PORTABLE_TEST_ASSERT(context, !wcscmp(original.GetString("unrelated"), L"untouched"));
		AT_PORTABLE_TEST_ASSERT(context, !wcscmp(mapping.GetValue(), invalid));
	}
	return true;
}

bool ATTestAltirraDongleConfigPropertyTypes(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevDongle);
	auto& port = view.Find<IntDropField>("port");
	auto& mapping = view.Find<StringEditField>("mapping");

	ATPropertySet input;
	input.SetUint32("port", 3);
	input.SetString("mapping", L" \tabcdef0123456789 \n");
	input.SetString("unrelated", L"keep");
	view.Read(input);
	AT_PORTABLE_TEST_ASSERT(context, port.GetValue() == 3);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(mapping.GetValue(), L" \tabcdef0123456789 \n"));

	ATPropertySet output = input;
	view.Write(output);
	AT_PORTABLE_TEST_ASSERT(context, output.GetUint32("port") == 3);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(output.GetString("mapping"), L"ABCDEF0123456789"));
	AT_PORTABLE_TEST_ASSERT(context, ATTestDongleConfigPropertyHasType(output, "port", kATPropertyType_Uint32));
	AT_PORTABLE_TEST_ASSERT(context, ATTestDongleConfigPropertyHasType(output, "mapping", kATPropertyType_String16));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(output.GetString("unrelated"), L"keep"));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(mapping.GetValue(), L" \tabcdef0123456789 \n"));

	ATPropertySet wrongType;
	wrongType.SetUint32("port", 4);
	wrongType.SetUint32("mapping", 123);
	wrongType.SetString("unrelated", L"keep me");
	view.Read(wrongType);
	AT_PORTABLE_TEST_ASSERT(context, port.GetValue() == 0);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(mapping.GetValue(), L"FFFFFFFFFFFFFFFF"));
	view.Write(wrongType);
	AT_PORTABLE_TEST_ASSERT(context, wrongType.GetUint32("port") == 0);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(wrongType.GetString("mapping"), L"FFFFFFFFFFFFFFFF"));
	AT_PORTABLE_TEST_ASSERT(context, ATTestDongleConfigPropertyHasType(wrongType, "port", kATPropertyType_Uint32));
	AT_PORTABLE_TEST_ASSERT(context, ATTestDongleConfigPropertyHasType(wrongType, "mapping", kATPropertyType_String16));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(wrongType.GetString("unrelated"), L"keep me"));
	return true;
}
