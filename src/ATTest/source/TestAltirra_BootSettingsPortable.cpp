#include <at/attest/portabletest.h>
#include <bootsettings.h>
#include <settingssession.h>
#include <vd2/system/registry.h>
#include "simulatorportablefixture.h"

namespace {
struct BootState { uint32 unloadMask = 0; };

ATSettingsBootSessionHost BindBoot(BootState& state) {
	ATSettingsBootSessionHost host;
	host.mpGetBootUnloadStorageMask = [&] { return state.unloadMask; };
	host.mpSetBootUnloadStorageMask = [&](uint32 mask) { state.unloadMask = mask; };
	return host;
}
}

bool ATTestAltirraBootSeedEditBoundaries(ATPortableTestContext& context) {
	auto result = ATApplyBootSeedEdit(L"", 17);
	AT_PORTABLE_TEST_ASSERT(context, result.mbValid && result.mLockedSeed == 0);
	result = ATApplyBootSeedEdit(L" \t\r\n", 17);
	AT_PORTABLE_TEST_ASSERT(context, result.mbValid && result.mLockedSeed == 0);
	result = ATApplyBootSeedEdit(L"+4294967295", 17);
	AT_PORTABLE_TEST_ASSERT(context, result.mbValid && result.mLockedSeed == 0xFFFFFFFFU);
	result = ATApplyBootSeedEdit(L"4294967295", 0xFFFFFFFFU);
	AT_PORTABLE_TEST_ASSERT(context, result.mbValid && result.mLockedSeed == 0);
	result = ATApplyBootSeedEdit(L"  +00042", 7);
	AT_PORTABLE_TEST_ASSERT(context, result.mbValid && result.mLockedSeed == 42);
	return true;
}

bool ATTestAltirraBootSeedEditRejectsWithoutMutation(ATPortableTestContext& context) {
	for (const wchar_t *text : { L"0", L"+", L"-1", L"1 ", L"1x", L"4294967296", L"999999999999999999999999", (const wchar_t *)nullptr }) {
		const auto result = ATApplyBootSeedEdit(text, 0x12345678U);
		AT_PORTABLE_TEST_ASSERT(context, !result.mbValid && result.mLockedSeed == 0x12345678U);
	}
	return true;
}

bool ATTestAltirraBootSeedCaptions(ATPortableTestContext& context) {
	AT_PORTABLE_TEST_ASSERT(context, ATBuildBootCurrentSeedCaption(1234567890U) == L"Current seed: 1234567890");
	AT_PORTABLE_TEST_ASSERT(context, ATBuildBootNextSeedCaption(0) == L"Next seed: Auto");
	AT_PORTABLE_TEST_ASSERT(context, ATBuildBootNextSeedCaption(4294967295U) == L"Next seed: 4294967295");
	return true;
}

bool ATTestAltirraBootLockedSeedAppliesOnColdReset(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.BootReady());
	ATSimulator& sim = *machine.sim;
	const uint32 currentSeed = sim.GetRandomSeed();
	sim.SetLockedRandomSeed(0x13579BDFU);
	AT_PORTABLE_TEST_ASSERT(context, sim.GetRandomSeed() == currentSeed && sim.GetLockedRandomSeed() == 0x13579BDFU);
	sim.ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, sim.GetRandomSeed() == 0x13579BDFU && sim.GetLockedRandomSeed() == 0x13579BDFU);
	sim.SetLockedRandomSeed(0);
	const uint32 unlockedSeed = sim.GetRandomSeed();
	sim.ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, sim.GetRandomSeed() == unlockedSeed + 1);
	return true;
}

bool ATTestAltirraBootDefaultsAndSettingsRoundTrip(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	ATSimulator& sim = *machine.sim;
	BootState boot;
	auto host = BindBoot(boot);
	VDRegistryKey defaults("BootSettingsPortableDefaults", false, true);
	sim.SetHLEProgramLoadMode(kATHLEProgramLoadMode_Deferred);
	sim.SetRandomProgramLaunchDelayEnabled(false);
	ATSettingsExchangeBootSession(sim, false, defaults, host);
	AT_PORTABLE_TEST_ASSERT(context, boot.unloadMask == kATStorageTypeMask_All);
	VDRegistryKey key("BootSettingsPortableRoundTrip", false, true);
	AT_PORTABLE_TEST_ASSERT(context, sim.GetHLEProgramLoadMode() == kATHLEProgramLoadMode_Default);
	AT_PORTABLE_TEST_ASSERT(context, sim.IsRandomProgramLaunchDelayEnabled());
	ATSettingsExchangeBootSession(sim, true, key, host);
	VDStringA mode;
	AT_PORTABLE_TEST_ASSERT(context, key.getString("ExeLoader: Mode", mode) && mode == "default");
	AT_PORTABLE_TEST_ASSERT(context, key.getBool("ExeLoader: Randomize launch delay", false));
	sim.SetHLEProgramLoadMode(kATHLEProgramLoadMode_Deferred);
	sim.SetRandomProgramLaunchDelayEnabled(false);
	ATSettingsExchangeBootSession(sim, false, key, host);
	AT_PORTABLE_TEST_ASSERT(context, sim.GetHLEProgramLoadMode() == kATHLEProgramLoadMode_Default);
	AT_PORTABLE_TEST_ASSERT(context, sim.IsRandomProgramLaunchDelayEnabled());
	return true;
}
