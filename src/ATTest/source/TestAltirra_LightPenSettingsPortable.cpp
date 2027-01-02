#include <at/attest/portabletest.h>
#include <lightpensettings.h>
#include <vd2/system/registry.h>
#include <vd2/system/VDString.h>
#include "simulatorportablefixture.h"
#include <limits>
#include <string>

namespace {
bool SameSettings(const ATLightPenSettings& a, const ATLightPenSettings& b) {
	return a.mGunAdjust == b.mGunAdjust && a.mPenAdjust == b.mPenAdjust && a.mNoiseMode == b.mNoiseMode;
}
}

bool ATTestAltirraLightPenSettingsParserSigned32Boundaries(ATPortableTestContext& context) {
	ATLightPenSettings settings;
	unsigned invalidField = 99;
	AT_PORTABLE_TEST_ASSERT(context, ATParseLightPenSettings(L" \t+2147483647 \r", L"-2147483648", L"+0", L" -17 ", 2, settings, &invalidField));
	AT_PORTABLE_TEST_ASSERT(context, settings.mGunAdjust == vdint2(std::numeric_limits<sint32>::max(), std::numeric_limits<sint32>::min()));
	AT_PORTABLE_TEST_ASSERT(context, settings.mPenAdjust == vdint2(0, -17) && settings.mNoiseMode == ATLightPenNoiseMode::High);
	AT_PORTABLE_TEST_ASSERT(context, invalidField == 0xFFFFFFFFU);
	return true;
}

bool ATTestAltirraLightPenSettingsParserRejectsAtomically(ATPortableTestContext& context) {
	ATLightPenSettings settings { vdint2(11, 12), vdint2(13, 14), ATLightPenNoiseMode::Low };
	const ATLightPenSettings original = settings;
	struct BadCase { const wchar_t *text; unsigned field; };
	const BadCase cases[] = {
		{ L"", 0 }, { L"   ", 0 }, { L"+", 0 }, { L"1x", 0 }, { L"1 2", 0 },
		{ L"2147483648", 1 }, { L"-2147483649", 2 }, { L"999999999999999999999", 3 },
		{ nullptr, 0 }, { L"1", 4 }
	};
	for (const auto& test : cases) {
		const wchar_t *gunX = test.field == 0 ? test.text : L"1";
		const wchar_t *gunY = test.field == 1 ? test.text : L"2";
		const wchar_t *penX = test.field == 2 ? test.text : L"3";
		const wchar_t *penY = test.field == 3 ? test.text : L"4";
		const int noiseIndex = test.field == 4 ? 3 : 1;
		unsigned field = 99;
		AT_PORTABLE_TEST_ASSERT(context, !ATParseLightPenSettings(gunX, gunY, penX, penY, noiseIndex, settings, &field));
		AT_PORTABLE_TEST_ASSERT(context, field == test.field && SameSettings(settings, original));
	}
	AT_PORTABLE_TEST_ASSERT(context, !ATParseLightPenSettings(L"1", L"2", L"3", L"4", -1, settings));
	AT_PORTABLE_TEST_ASSERT(context, SameSettings(settings, original));
	return true;
}

bool ATTestAltirraLightPenSettingsSnapshotAndAtomicApply(ATPortableTestContext& context) {
	ATLightPenPort port;
	port.SetAdjust(false, vdint2(-8, 9));
	port.SetAdjust(true, vdint2(10, -11));
	port.SetNoiseMode(ATLightPenNoiseMode::Low);
	const auto snapshot = ATGetLightPenSettings(port);
	AT_PORTABLE_TEST_ASSERT(context, snapshot.mGunAdjust == vdint2(-8, 9) && snapshot.mPenAdjust == vdint2(10, -11));
	AT_PORTABLE_TEST_ASSERT(context, snapshot.mNoiseMode == ATLightPenNoiseMode::Low);
	const ATLightPenSettings update { vdint2(100, 200), vdint2(-300, -400), ATLightPenNoiseMode::High };
	AT_PORTABLE_TEST_ASSERT(context, ATApplyLightPenSettings(port, update));
	AT_PORTABLE_TEST_ASSERT(context, SameSettings(ATGetLightPenSettings(port), update));
	const auto beforeInvalid = ATGetLightPenSettings(port);
	ATLightPenSettings invalid = update;
	invalid.mGunAdjust = vdint2(1, 2);
	invalid.mPenAdjust = vdint2(3, 4);
	invalid.mNoiseMode = (ATLightPenNoiseMode)99;
	AT_PORTABLE_TEST_ASSERT(context, !ATApplyLightPenSettings(port, invalid));
	AT_PORTABLE_TEST_ASSERT(context, SameSettings(ATGetLightPenSettings(port), beforeInvalid));
	return true;
}

bool ATTestAltirraLightPenNoiseModeLabels(ATPortableTestContext& context) {
	AT_PORTABLE_TEST_ASSERT(context, std::wstring(ATGetLightPenNoiseModeLabel(0)) == L"None");
	AT_PORTABLE_TEST_ASSERT(context, std::wstring(ATGetLightPenNoiseModeLabel(1)) == L"Low (CX-75 + 800)");
	AT_PORTABLE_TEST_ASSERT(context, std::wstring(ATGetLightPenNoiseModeLabel(2)) == L"High (CX-75 + XL/XE)");
	AT_PORTABLE_TEST_ASSERT(context, ATGetLightPenNoiseModeLabel(-1) == nullptr && ATGetLightPenNoiseModeLabel(3) == nullptr);
	return true;
}

bool ATTestAltirraLightPenSettingsExchangeRoundTrip(ATPortableTestContext& context) {
	ATSimulatorTest::RegistryScope registry;
	VDRegistryKey key("LightPenSettingsPortableRoundTrip", false, true);
	ATLightPenPort port;
	const ATLightPenSettings initial { vdint2(25, -30), vdint2(-45, 50), ATLightPenNoiseMode::High };
	AT_PORTABLE_TEST_ASSERT(context, ATApplyLightPenSettings(port, initial));
	ATSettingsExchangeLightPenOptions(port, true, key);
	AT_PORTABLE_TEST_ASSERT(context, key.getInt("Light Gun: Adjust X 2") == 25 && key.getInt("Light Gun: Adjust Y 2") == -30);
	AT_PORTABLE_TEST_ASSERT(context, key.getInt("Light Pen: Adjust X 2") == -45 && key.getInt("Light Pen: Adjust Y 2") == 50);
	VDStringW noise;
	AT_PORTABLE_TEST_ASSERT(context, key.getString("Light Pen: Noise Mode", noise) && noise == L"high");
	const ATLightPenSettings changed { vdint2(1, 2), vdint2(3, 4), ATLightPenNoiseMode::None };
	AT_PORTABLE_TEST_ASSERT(context, ATApplyLightPenSettings(port, changed));
	ATSettingsExchangeLightPenOptions(port, false, key);
	AT_PORTABLE_TEST_ASSERT(context, SameSettings(ATGetLightPenSettings(port), initial));
	return true;
}

bool ATTestAltirraLightPenSettingsExchangeMalformedNoiseFallback(ATPortableTestContext& context) {
	ATSimulatorTest::RegistryScope registry;
	VDRegistryKey key("LightPenSettingsPortableMalformed", false, true);
	ATLightPenPort port;
	const ATLightPenSettings original { vdint2(7, 8), vdint2(9, 10), ATLightPenNoiseMode::High };
	AT_PORTABLE_TEST_ASSERT(context, ATApplyLightPenSettings(port, original));
	key.setString("Light Pen: Noise Mode", "unsupported");
	ATSettingsExchangeLightPenOptions(port, false, key);
	ATLightPenSettings expected = original;
	expected.mNoiseMode = ATLightPenNoiseMode::None;
	AT_PORTABLE_TEST_ASSERT(context, SameSettings(ATGetLightPenSettings(port), expected));
	return true;
}
