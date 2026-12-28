#include <at/attest/portabletest.h>
#include <uiconfvalidation.h>
#include <limits>

bool ATTestAltirraConfigValidationDecimalAndBounds(ATPortableTestContext& context) {
	struct Case { const wchar_t *text; sint32 minimum, maximum, expected; };
	const auto minimum = std::numeric_limits<sint32>::min();
	const auto maximum = std::numeric_limits<sint32>::max();
	const Case cases[] = {
		{L"0", minimum, maximum, 0},
		{L"-2147483648", minimum, maximum, minimum},
		{L"2147483647", minimum, maximum, maximum},
		{L" \t+6502\r\n", 1, 65535, 6502},
		{L"1", 1, 65535, 1},
		{L"65535", 1, 65535, 65535},
		{L"31250", 1, 1000000, 31250},
		{L"1000000", 1, 1000000, 1000000},
		{L" -17 ", -20, -1, -17}
	};
	for (const auto& test : cases) {
		sint32 value = 42;
		AT_PORTABLE_TEST_ASSERT(context, ATUIConfigTryParseInt(test.text, test.minimum, test.maximum, value));
		AT_PORTABLE_TEST_ASSERT(context, value == test.expected);
	}
	return true;
}

bool ATTestAltirraConfigValidationRejectsInvalidFields(ATPortableTestContext& context) {
	const auto minimum = std::numeric_limits<sint32>::min();
	const auto maximum = std::numeric_limits<sint32>::max();
	const wchar_t *invalidTexts[] = {nullptr, L"", L"  \t\r\n", L"+", L"-", L"12x", L"1.5", L"0x10", L"1 2",
		L"2147483648", L"-2147483649", L"9223372036854775808", L"-9223372036854775809"};
	for (const wchar_t *text : invalidTexts) {
		sint32 value = 6502;
		AT_PORTABLE_TEST_ASSERT(context, !ATUIConfigTryParseInt(text, minimum, maximum, value));
		AT_PORTABLE_TEST_ASSERT(context, value == 6502);
	}
	struct Case { const wchar_t *text; sint32 minimum, maximum; };
	const Case cases[] = {{L"0", 1, 65535}, {L"65536", 1, 65535}, {L"-1", 1, 65535},
		{L"1000001", 1, 1000000}, {L"2", 3, 1}};
	for (const auto& test : cases) {
		sint32 value = 6502;
		AT_PORTABLE_TEST_ASSERT(context, !ATUIConfigTryParseInt(test.text, test.minimum, test.maximum, value));
		AT_PORTABLE_TEST_ASSERT(context, value == 6502);
	}
	return true;
}

bool ATTestAltirraConfigValidationRequiredText(ATPortableTestContext& context) {
	AT_PORTABLE_TEST_ASSERT(context, ATUIConfigIsTextValid(nullptr, false));
	AT_PORTABLE_TEST_ASSERT(context, ATUIConfigIsTextValid(L"", false));
	AT_PORTABLE_TEST_ASSERT(context, !ATUIConfigIsTextValid(nullptr, true));
	AT_PORTABLE_TEST_ASSERT(context, !ATUIConfigIsTextValid(L"", true));
	AT_PORTABLE_TEST_ASSERT(context, ATUIConfigIsTextValid(L"print.out", true));
	AT_PORTABLE_TEST_ASSERT(context, ATUIConfigIsTextValid(L"wydruk-\u0142.txt", true));
	AT_PORTABLE_TEST_ASSERT(context, ATUIConfigIsTextValid(L" ", true));
	return true;
}
