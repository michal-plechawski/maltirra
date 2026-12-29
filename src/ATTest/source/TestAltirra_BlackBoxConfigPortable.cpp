#include <at/attest/portabletest.h>
#include "genericconfigportablefixture.h"
#include <cstring>

namespace {
bool IsBlackBoxUint32(const ATPropertySet& props, const char *tag, uint32 expected) {
	bool found = false;
	props.EnumProperties([&](const char *name, const ATPropertyValue& value) {
		if (!std::strcmp(name, tag))
			found = value.mType == kATPropertyType_Uint32 && value.mValU32 == expected;
	});
	return found;
}
}

using namespace ATGenericConfigTest;

bool ATTestAltirraBlackBoxConfigDefaultsAndSwitches(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevBlackBox);
	ATPropertySet properties;
	properties.SetString("unrelated", L"keep this");
	view.Read(properties);

	AT_PORTABLE_TEST_ASSERT(context, view.fields.size() == 10);
	for (uint32 i = 0; i < 8; ++i) {
		VDStringA tag;
		tag.sprintf("dip%u", i + 1);
		auto& field = view.Find<BoolField>(tag.c_str());
		AT_PORTABLE_TEST_ASSERT(context, field.GetValue() == (i < 4));
	}
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("blksize").GetValue() == 512);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("ramsize").GetValue() == 8);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("blksize").choices.size() == 2);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("ramsize").choices.size() == 3);
	const auto& blockChoices = view.Find<IntDropField>("blksize").choices;
	const auto& ramChoices = view.Find<IntDropField>("ramsize").choices;
	AT_PORTABLE_TEST_ASSERT(context, blockChoices[0].first == 256 && blockChoices[0].second == L"256 bytes");
	AT_PORTABLE_TEST_ASSERT(context, blockChoices[1].first == 512 && blockChoices[1].second == L"512 bytes");
	AT_PORTABLE_TEST_ASSERT(context, ramChoices[0].first == 8 && ramChoices[0].second == L"8K");
	AT_PORTABLE_TEST_ASSERT(context, ramChoices[1].first == 32 && ramChoices[1].second == L"32K");
	AT_PORTABLE_TEST_ASSERT(context, ramChoices[2].first == 64 && ramChoices[2].second == L"64K");

	ATPropertySet defaults = properties;
	view.Write(defaults);
	AT_PORTABLE_TEST_ASSERT(context, IsBlackBoxUint32(defaults, "dipsw", 0x0F));
	AT_PORTABLE_TEST_ASSERT(context, IsBlackBoxUint32(defaults, "blksize", 512));
	AT_PORTABLE_TEST_ASSERT(context, IsBlackBoxUint32(defaults, "ramsize", 8));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(defaults.GetString("unrelated"), L"keep this"));

	ATPropertySet malformedDip;
	malformedDip.SetString("dipsw", L"not-a-switch-mask");
	view.Read(malformedDip);
	for (uint32 i = 0; i < 8; ++i) {
		VDStringA tag;
		tag.sprintf("dip%u", i + 1);
		AT_PORTABLE_TEST_ASSERT(context, view.Find<BoolField>(tag.c_str()).GetValue() == (i < 4));
	}
	ATPropertySet normalizedDip = malformedDip;
	view.Write(normalizedDip);
	AT_PORTABLE_TEST_ASSERT(context, IsBlackBoxUint32(normalizedDip, "dipsw", 0x0F));

	for (uint32 mask = 0; mask < 256; ++mask) {
		ATPropertySet input;
		input.SetUint32("dipsw", 0xA5A50000U | mask);
		view.Read(input);
		for (uint32 i = 0; i < 8; ++i) {
			VDStringA tag;
			tag.sprintf("dip%u", i + 1);
			auto& dip = view.Find<BoolField>(tag.c_str());
			AT_PORTABLE_TEST_ASSERT(context, dip.GetValue() == ((mask & (1U << i)) != 0));
			dip.SetValueImpl((mask & (1U << i)) == 0);
		}
		ATPropertySet output = input;
		view.Write(output);
		AT_PORTABLE_TEST_ASSERT(context, IsBlackBoxUint32(output, "dipsw", (mask ^ 0xFF)));
	}
	return true;
}

bool ATTestAltirraBlackBoxConfigSizesAndNormalization(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevBlackBox);
	auto& blockSize = view.Find<IntDropField>("blksize");
	auto& ramSize = view.Find<IntDropField>("ramsize");

	const struct { uint32 input; sint32 expected; } blockCases[] = {
		{ 0, 512 }, { 255, 512 }, { 256, 256 }, { 512, 512 }, { 1024, 512 }
	};
	for (const auto& test : blockCases) {
		ATPropertySet input;
		input.SetUint32("blksize", test.input);
		view.Read(input);
		AT_PORTABLE_TEST_ASSERT(context, blockSize.GetValue() == test.expected);
		ATPropertySet output = input;
		view.Write(output);
		AT_PORTABLE_TEST_ASSERT(context, IsBlackBoxUint32(output, "blksize", (uint32)test.expected));
	}

	const struct { uint32 input; sint32 expected; } ramCases[] = {
		{ 0, 8 }, { 8, 8 }, { 16, 8 }, { 32, 32 }, { 64, 64 }, { 128, 8 }
	};
	for (const auto& test : ramCases) {
		ATPropertySet input;
		input.SetUint32("ramsize", test.input);
		view.Read(input);
		AT_PORTABLE_TEST_ASSERT(context, ramSize.GetValue() == test.expected);
		ATPropertySet output = input;
		view.Write(output);
		AT_PORTABLE_TEST_ASSERT(context, IsBlackBoxUint32(output, "ramsize", (uint32)test.expected));
	}

	// Numeric strings are valid imported values in the original property API.
	ATPropertySet numericStrings;
	numericStrings.SetString("blksize", L"256");
	numericStrings.SetString("ramsize", L"64");
	view.Read(numericStrings);
	AT_PORTABLE_TEST_ASSERT(context, blockSize.GetValue() == 256 && ramSize.GetValue() == 64);
	view.Write(numericStrings);
	AT_PORTABLE_TEST_ASSERT(context, IsBlackBoxUint32(numericStrings, "blksize", 256));
	AT_PORTABLE_TEST_ASSERT(context, IsBlackBoxUint32(numericStrings, "ramsize", 64));

	ATPropertySet malformed;
	malformed.SetString("blksize", L"not-a-block-size");
	malformed.SetString("ramsize", L"not-a-ram-size");
	view.Read(malformed);
	AT_PORTABLE_TEST_ASSERT(context, blockSize.GetValue() == 512 && ramSize.GetValue() == 8);
	ATPropertySet normalized = malformed;
	view.Write(normalized);
	AT_PORTABLE_TEST_ASSERT(context, IsBlackBoxUint32(normalized, "blksize", 512));
	AT_PORTABLE_TEST_ASSERT(context, IsBlackBoxUint32(normalized, "ramsize", 8));

	for (sint32 bs : { 256, 512 }) {
		for (sint32 ram : { 8, 32, 64 }) {
			blockSize.SetValue(bs);
			ramSize.SetValue(ram);
			ATPropertySet input;
			input.SetString("untouched", L"still here");
			ATPropertySet output = input;
			view.Write(output);
			AT_PORTABLE_TEST_ASSERT(context, IsBlackBoxUint32(output, "blksize", (uint32)bs));
			AT_PORTABLE_TEST_ASSERT(context, IsBlackBoxUint32(output, "ramsize", (uint32)ram));
			AT_PORTABLE_TEST_ASSERT(context, !wcscmp(output.GetString("untouched"), L"still here"));
		}
	}
	return true;
}
