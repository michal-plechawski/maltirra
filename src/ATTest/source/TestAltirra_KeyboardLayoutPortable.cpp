#include <at/attest/portabletest.h>
#include <keyboardlayout.h>
#include <algorithm>

namespace {
constexpr uint32 kTestVkReturn = 0x0D;
constexpr uint32 kTestVkF2 = 0x71;
constexpr uint32 kTestVkF7 = 0x76;
constexpr uint32 kTestVkPause = 0x13;
constexpr uint32 kTestVkUp = 0x26;
constexpr uint32 kTestVkA = 'A';
}

bool ATTestAltirraKeyboardLayoutDefaultsAndValidation(ATPortableTestContext& context) {
	const ATUIKeyboardOptions options = ATGetDefaultKeyboardOptions();
	AT_PORTABLE_TEST_ASSERT(context, options.mbRawKeys && !options.mbFullRawKeys);
	AT_PORTABLE_TEST_ASSERT(context, !options.mbEnableFunctionKeys && !options.mbAllowShiftOnColdReset);
	AT_PORTABLE_TEST_ASSERT(context, !options.mbAllowInputMapOverlap && options.mbAllowInputMapModifierOverlap);
	AT_PORTABLE_TEST_ASSERT(context, options.mArrowKeyMode == ATUIKeyboardOptions::kAKM_InvertCtrl);
	AT_PORTABLE_TEST_ASSERT(context, options.mLayoutMode == ATUIKeyboardOptions::kLM_Natural && ATIsValidKeyboardOptions(options));
	ATUIKeyboardOptions invalid = options;
	invalid.mArrowKeyMode = static_cast<ATUIKeyboardOptions::ArrowKeyMode>(ATUIKeyboardOptions::kAKMCount);
	AT_PORTABLE_TEST_ASSERT(context, !ATIsValidKeyboardOptions(invalid));
	invalid = options;
	invalid.mLayoutMode = static_cast<ATUIKeyboardOptions::LayoutMode>(ATUIKeyboardOptions::kLMCount);
	AT_PORTABLE_TEST_ASSERT(context, !ATIsValidKeyboardOptions(invalid));
	return true;
}

bool ATTestAltirraKeyboardLayoutNaturalAndRawMaps(ATPortableTestContext& context) {
	ATUIKeyboardOptions options = ATGetDefaultKeyboardOptions();
	ATKeyboardLayout layout;
	layout.Rebuild(options);
	const auto& natural = layout.GetCurrentMap();
	AT_PORTABLE_TEST_ASSERT(context, !natural.empty() && std::is_sorted(natural.begin(), natural.end()));
	uint32 scanCode = 0;
	AT_PORTABLE_TEST_ASSERT(context, layout.GetScanCodeForVirtualKey(kTestVkA, false, true, false, false, scanCode) && scanCode == 0xBF);
	AT_PORTABLE_TEST_ASSERT(context, layout.GetScanCodeForCharacter32('a', scanCode) && scanCode == 0x3F);
	options.mLayoutMode = ATUIKeyboardOptions::kLM_Raw;
	layout.Rebuild(options);
	AT_PORTABLE_TEST_ASSERT(context, std::is_sorted(layout.GetCurrentMap().begin(), layout.GetCurrentMap().end()));
	AT_PORTABLE_TEST_ASSERT(context, layout.GetScanCodeForVirtualKey(kTestVkA, false, false, false, false, scanCode) && scanCode == 0x3F);
	AT_PORTABLE_TEST_ASSERT(context, layout.GetScanCodeForVirtualKey(kTestVkA, false, true, false, false, scanCode) && scanCode == 0xBF);
	return true;
}

bool ATTestAltirraKeyboardLayoutArrowModifierModes(ATPortableTestContext& context) {
	ATUIKeyboardOptions options = ATGetDefaultKeyboardOptions();
	ATKeyboardLayout layout;
	uint32 scanCode = 0;
	const uint8 masks[ATUIKeyboardOptions::kAKMCount][4] = {
		{0x80, 0xC0, 0x00, 0x40},
		{0x80, 0x40, 0x80, 0xC0},
		{0x00, 0x40, 0x80, 0xC0}
	};
	for (int i = 0; i < ATUIKeyboardOptions::kAKMCount; ++i) {
		options.mArrowKeyMode = static_cast<ATUIKeyboardOptions::ArrowKeyMode>(i);
		layout.Rebuild(options);
		for (int combo = 0; combo < 4; ++combo) {
			const bool ctrl = (combo & 2) != 0;
			const bool shift = (combo & 1) != 0;
			for (int alt = 0; alt < 2; ++alt) {
				AT_PORTABLE_TEST_ASSERT(context, layout.GetScanCodeForVirtualKey(kTestVkUp, alt != 0, ctrl, shift, true, scanCode));
				AT_PORTABLE_TEST_ASSERT(context, scanCode == (0x0E | masks[i][combo]));
			}
		}
	}
	return true;
}

bool ATTestAltirraKeyboardLayoutFunctionConsoleBreakAndKeypadMappings(ATPortableTestContext& context) {
	ATUIKeyboardOptions options = ATGetDefaultKeyboardOptions();
	ATKeyboardLayout layout;
	layout.Rebuild(options);
	uint32 scanCode = 0;
	AT_PORTABLE_TEST_ASSERT(context, layout.GetScanCodeForVirtualKey(kTestVkF2, false, false, false, false, scanCode) && scanCode == kATUIKeyScanCode_Start);
	AT_PORTABLE_TEST_ASSERT(context, layout.GetScanCodeForVirtualKey(kTestVkF7, false, false, false, false, scanCode) && scanCode == kATUIKeyScanCode_Break);
	AT_PORTABLE_TEST_ASSERT(context, layout.GetScanCodeForVirtualKey(kTestVkPause, false, false, false, false, scanCode) && scanCode == kATUIKeyScanCode_Break);
	AT_PORTABLE_TEST_ASSERT(context, layout.GetScanCodeForVirtualKey(kTestVkReturn, false, false, false, true, scanCode) && scanCode == 0x0C);
	AT_PORTABLE_TEST_ASSERT(context, layout.GetScanCodeForVirtualKey(kTestVkReturn, false, false, true, true, scanCode) && scanCode == 0x4C);
	AT_PORTABLE_TEST_ASSERT(context, layout.GetScanCodeForVirtualKey(kTestVkReturn, false, true, true, true, scanCode) && scanCode == 0xCC);
	options.mbEnableFunctionKeys = true;
	layout.Rebuild(options);
	AT_PORTABLE_TEST_ASSERT(context, layout.GetScanCodeForVirtualKey(kTestVkF2, false, false, false, false, scanCode) && scanCode == 0x04);
	AT_PORTABLE_TEST_ASSERT(context, layout.GetScanCodeForVirtualKey(kTestVkF7, false, false, false, false, scanCode) && scanCode == kATUIKeyScanCode_Break);
	return true;
}

bool ATTestAltirraKeyboardLayoutPackedFormatAndScanCodeBounds(ATPortableTestContext& context) {
	const uint32 packed = ATUIPackKeyboardMapping(0x1FF, 0xABCD, kATUIKeyboardMappingModifier_Shift | kATUIKeyboardMappingModifier_Cooked);
	AT_PORTABLE_TEST_ASSERT(context, packed == 0x23579BFF);
	AT_PORTABLE_TEST_ASSERT(context, (packed & 0x1FF) == 0x1FF && ((packed >> 9) & 0xFFFF) == 0xABCD);
	AT_PORTABLE_TEST_ASSERT(context, ATIsValidScanCode(0x00) && ATIsValidScanCode(0xFF));
	for (uint32 invalid : {0x09u, 0x19u, 0x24u, 0x29u, 0x31u, 0x3Bu})
		AT_PORTABLE_TEST_ASSERT(context, !ATIsValidScanCode(invalid));
	AT_PORTABLE_TEST_ASSERT(context, ATIsValidScanCode(kATUIKeyScanCodeLast) && !ATIsValidScanCode(kATUIKeyScanCodeLast + 1));
	return true;
}

bool ATTestAltirraKeyboardLayoutCustomMapSortingAndDuplicates(ATPortableTestContext& context) {
	ATKeyboardLayout layout;
	const uint32 entries[] = {
		ATUIPackKeyboardMapping(0x31, 'X', 0),
		ATUIPackKeyboardMapping(0x20, 'X', 0),
		ATUIPackKeyboardMapping(0x20, 'X', 0)
	};
	AT_PORTABLE_TEST_ASSERT(context, layout.SetCustomMap(entries, 3));
	ATUIKeyboardOptions options = ATGetDefaultKeyboardOptions();
	options.mLayoutMode = ATUIKeyboardOptions::kLM_Custom;
	layout.Rebuild(options);
	uint32 scanCode = 0;
	AT_PORTABLE_TEST_ASSERT(context, layout.GetScanCodeForVirtualKey('X', false, false, false, false, scanCode) && scanCode == 0x20);
	vdfastvector<uint32> saved;
	layout.GetCustomMap(saved);
	AT_PORTABLE_TEST_ASSERT(context, saved.size() == 3 && std::is_sorted(saved.begin(), saved.end()));
	AT_PORTABLE_TEST_ASSERT(context, saved[0] == saved[1]);
	const auto old = saved;
	AT_PORTABLE_TEST_ASSERT(context, !layout.SetCustomMap(nullptr, 1));
	layout.GetCustomMap(saved);
	AT_PORTABLE_TEST_ASSERT(context, saved == old);
	AT_PORTABLE_TEST_ASSERT(context, layout.SetCustomMap(nullptr, 0));
	layout.GetCustomMap(saved);
	AT_PORTABLE_TEST_ASSERT(context, saved.empty());
	return true;
}

bool ATTestAltirraKeyboardLayoutLookupBoundaries(ATPortableTestContext& context) {
	ATKeyboardLayout layout;
	ATUIKeyboardOptions options = ATGetDefaultKeyboardOptions();
	layout.Rebuild(options);
	uint32 scanCode = 0x1234;
	AT_PORTABLE_TEST_ASSERT(context, !layout.GetScanCodeForVirtualKey(0x10000, false, false, false, false, scanCode));
	AT_PORTABLE_TEST_ASSERT(context, !layout.GetScanCodeForCharacter32(0x10000, scanCode));
	AT_PORTABLE_TEST_ASSERT(context, layout.GetScanCodeForVirtualKey(kTestVkUp, false, false, false, true, scanCode));
	AT_PORTABLE_TEST_ASSERT(context, !layout.GetScanCodeForVirtualKey(kTestVkUp, false, false, false, false, scanCode));
	return true;
}

bool ATTestAltirraKeyboardLayoutInstancesAreIndependent(ATPortableTestContext& context) {
	ATKeyboardLayout first;
	ATKeyboardLayout second;
	ATUIKeyboardOptions options = ATGetDefaultKeyboardOptions();
	first.Rebuild(options);
	options.mLayoutMode = ATUIKeyboardOptions::kLM_Custom;
	second.Rebuild(options);
	const uint32 custom = ATUIPackKeyboardMapping(0x22, 'Z', 0);
	AT_PORTABLE_TEST_ASSERT(context, second.SetCustomMap(&custom, 1));
	second.Rebuild(options);
	uint32 scanCode = 0;
	AT_PORTABLE_TEST_ASSERT(context, second.GetScanCodeForVirtualKey('Z', false, false, false, false, scanCode) && scanCode == 0x22);
	AT_PORTABLE_TEST_ASSERT(context, !first.GetScanCodeForVirtualKey('Z', false, false, false, false, scanCode));
	AT_PORTABLE_TEST_ASSERT(context, !first.GetCurrentMap().empty() && second.GetCurrentMap().size() == 1);
	return true;
}
