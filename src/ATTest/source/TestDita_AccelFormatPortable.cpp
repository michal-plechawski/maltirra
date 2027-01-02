#include <at/attest/portabletest.h>
#include <vd2/Dita/accelformat.h>
#include <cwchar>

namespace {

VDUIAcceleratorNameCallback MakeNameCallback() {
	return [](const VDUIAccelerator& accel, VDStringW& output) {
		switch(accel.mVirtKey) {
			case 0x08: output += L"Backspace"; break;
			case 0x09: output += L"Tab"; break;
			case 0x0D: output += L"Enter"; break;
			case 0x10: output += L"Shift"; break;
			case 0x11: output += L"Ctrl"; break;
			case 0x12: output += L"Alt"; break;
			case 0x1B: output += L"Esc"; break;
			case 0x20: output += L"Space"; break;
			case 0x41: output += L"A"; break;
			case 0x42: output += L"B"; break;
		}
	};
}

}

bool ATTestDitaAccelFormatResetsOutputAndFormatsPlainKeys(ATPortableTestContext& context) {
	VDStringW output(L"stale value");
	VDUIFormatAccelerator({ 0x41, 0 }, output, MakeNameCallback());
	AT_PORTABLE_TEST_ASSERT(context, output == L"A");
	VDUIFormatAccelerator({ 0x42, 0 }, output, MakeNameCallback());
	AT_PORTABLE_TEST_ASSERT(context, output == L"B");
	return true;
}

bool ATTestDitaAccelFormatOrdersModifiersAndKeepsUnknownPrefixes(ATPortableTestContext& context) {
	VDStringW output;
	VDUIFormatAccelerator({ 0x41, VDUIAccelerator::kModCtrl | VDUIAccelerator::kModAlt | VDUIAccelerator::kModShift }, output, MakeNameCallback());
	AT_PORTABLE_TEST_ASSERT(context, output == L"Ctrl+Alt+Shift+A");
	VDUIFormatAccelerator({ 0x99, VDUIAccelerator::kModCtrl }, output, MakeNameCallback());
	AT_PORTABLE_TEST_ASSERT(context, output == L"Ctrl+");
	return true;
}

bool ATTestDitaAccelFormatFormatsEveryModifierCombination(ATPortableTestContext& context) {
	VDStringW output;
	const uint32 modifiers[] = {
		VDUIAccelerator::kModCtrl,
		VDUIAccelerator::kModAlt,
		VDUIAccelerator::kModShift,
		VDUIAccelerator::kModCtrl | VDUIAccelerator::kModAlt,
		VDUIAccelerator::kModCtrl | VDUIAccelerator::kModShift,
		VDUIAccelerator::kModAlt | VDUIAccelerator::kModShift
	};
	const wchar_t *const expected[] = { L"Ctrl+A", L"Alt+A", L"Shift+A", L"Ctrl+Alt+A", L"Ctrl+Shift+A", L"Alt+Shift+A" };
	for(size_t i = 0; i < vdcountof(modifiers); ++i) {
		VDUIFormatAccelerator({ 0x41, modifiers[i] }, output, MakeNameCallback());
		AT_PORTABLE_TEST_ASSERT(context, output == expected[i]);
	}
	return true;
}

bool ATTestDitaAccelFormatPrefixesKeyUp(ATPortableTestContext& context) {
	VDStringW output;
	VDUIFormatAccelerator({ 0x41, VDUIAccelerator::kModUp }, output, MakeNameCallback());
	AT_PORTABLE_TEST_ASSERT(context, output == L"^A");
	VDUIFormatAccelerator({ 0x41, VDUIAccelerator::kModUp | VDUIAccelerator::kModCtrl }, output, MakeNameCallback());
	AT_PORTABLE_TEST_ASSERT(context, output == L"^Ctrl+A");
	return true;
}

bool ATTestDitaAccelFormatCookedIgnoresModifiersAndQuotesText(ATPortableTestContext& context) {
	VDStringW output;
	VDUIFormatAccelerator({ L'?', VDUIAccelerator::kModCooked | VDUIAccelerator::kModCtrl | VDUIAccelerator::kModAlt | VDUIAccelerator::kModShift }, output, MakeNameCallback());
	AT_PORTABLE_TEST_ASSERT(context, output == L"\"?\"");
	VDUIFormatAccelerator({ L'A', VDUIAccelerator::kModCooked | VDUIAccelerator::kModCtrl }, output, MakeNameCallback());
	AT_PORTABLE_TEST_ASSERT(context, output == L"\"A\"");
	return true;
}

bool ATTestDitaAccelFormatCookedControlCharacterNames(ATPortableTestContext& context) {
	VDStringW output;
	const uint32 chars[] = { L' ', L'\t', L'\b', L'\r', L'\x1b' };
	const wchar_t *const expected[] = { L"\"Space\"", L"\"Tab\"", L"\"Backspace\"", L"\"Enter\"", L"\"Esc\"" };
	for(size_t i = 0; i < vdcountof(chars); ++i) {
		VDUIFormatAccelerator({ chars[i], VDUIAccelerator::kModCooked }, output, MakeNameCallback());
		AT_PORTABLE_TEST_ASSERT(context, output == expected[i]);
	}
	return true;
}

bool ATTestDitaAccelFormatUsesBmpCodeUnitAndResetsBetweenCalls(ATPortableTestContext& context) {
	VDStringW output;
	VDUIFormatAccelerator({ 0x1F642, VDUIAccelerator::kModCooked }, output, MakeNameCallback());
	AT_PORTABLE_TEST_ASSERT(context, output.size() == 3);
	AT_PORTABLE_TEST_ASSERT(context, output[0] == L'"' && output[1] == static_cast<wchar_t>(0xF642) && output[2] == L'"');
	VDUIFormatAccelerator({ 0x41, 0 }, output, MakeNameCallback());
	AT_PORTABLE_TEST_ASSERT(context, output == L"A");
	return true;
}

bool ATTestDitaAccelFormatEmptyResolverPreservesStructuralOutput(ATPortableTestContext& context) {
	VDUIAcceleratorNameCallback emptyResolver = [](const VDUIAccelerator&, VDStringW&) {};
	VDStringW output;
	VDUIFormatAccelerator({ 0x1234, VDUIAccelerator::kModCtrl | VDUIAccelerator::kModUp }, output, emptyResolver);
	AT_PORTABLE_TEST_ASSERT(context, output == L"^+");
	VDUIFormatAccelerator({ L' ', VDUIAccelerator::kModCooked }, output, emptyResolver);
	AT_PORTABLE_TEST_ASSERT(context, output == L"\"\"");
	return true;
}

bool ATTestDitaAccelFormatPassesVirtualKeysAndFlagsToResolver(ATPortableTestContext& context) {
	uint32 key = 0;
	uint32 flags = 0;
	VDUIAcceleratorNameCallback resolver = [&](const VDUIAccelerator& accel, VDStringW& output) {
		key = accel.mVirtKey;
		flags = accel.mModifiers;
		output += L"resolved";
	};

	VDStringW output;
	VDUIFormatAccelerator({ L' ', VDUIAccelerator::kModCooked | VDUIAccelerator::kModAlt }, output, resolver);
	AT_PORTABLE_TEST_ASSERT(context, key == 0x20 && flags == 0 && output == L"\"resolved\"");

	VDUIFormatAccelerator({ 0x41, VDUIAccelerator::kModExtended }, output, resolver);
	AT_PORTABLE_TEST_ASSERT(context, key == 0x41 && flags == VDUIAccelerator::kModExtended && output == L"resolved");
	return true;
}
