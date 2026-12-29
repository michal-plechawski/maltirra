// Exercise the shared acceleration profile exchange against a real simulator.
#include "simulatorportablefixture.h"
#include <settingsacceleration.h>
#include <at/atio/cassetteimage.h>
#include <at/attest/portabletest.h>
#include <cassette.h>
#include <vd2/system/Error.h>

namespace {
using ATSimulatorTest::Machine;

ATSettingsAccelerationHost MakeHost(ATUIEnhancedTextMode& mode) {
	ATSettingsAccelerationHost host;
	host.mpGetEnhancedTextMode = [&mode] { return mode; };
	host.mpSetEnhancedTextMode = [&mode](ATUIEnhancedTextMode value) { mode = value; };
	return host;
}

VDStringA ReadString(VDRegistryKey& key, const char *name) {
	VDStringA value;
	key.getString(name, value);
	return value;
}
}

bool ATTestAltirraSettingsAccelerationWriteFormat(ATPortableTestContext& context) {
	Machine f;
	auto& sim = *f.sim;
	auto& cassette = sim.GetCassette();
	sim.SetCassetteSIOPatchEnabled(true);
	sim.SetCassetteAutoBootEnabled(false);
	sim.SetCassetteAutoBasicBootEnabled(true);
	sim.SetCassetteAutoRewindEnabled(true);
	sim.SetCassetteRandomizedStartEnabled(true);
	cassette.SetTurboMode(kATCassetteTurboMode_DataControl);
	cassette.SetPolarityMode(kATCassettePolarityMode_Inverted);
	cassette.SetDirectSenseMode(ATCassetteDirectSenseMode::HighSpeed);
	cassette.SetTurboDecodeAlgorithm(ATCassetteTurboDecodeAlgorithm::PeakFilterBalanceLoHi);
	cassette.SetFSKSpeedCompensationEnabled(true);
	cassette.SetCrosstalkReductionEnabled(true);
	cassette.SetVBIAvoidanceEnabled(true);
	sim.SetFPPatchEnabled(true);
	sim.SetFastBootEnabled(false);
	sim.SetDiskSIOPatchEnabled(false);
	sim.SetDiskSIOOverrideDetectEnabled(true);
	sim.SetDiskBurstTransfersEnabled(true);
	sim.SetVirtualScreenSize(vdsize32(72, 30));
	sim.SetDeviceCIOBurstTransfersEnabled(true);
	sim.SetDeviceSIOBurstTransfersEnabled(false);
	for(char c : { 'H', 'P', 'R', 'T' }) sim.SetCIOPatchEnabled(c, c == 'H' || c == 'R');
	sim.SetDeviceSIOPatchEnabled(true);
	sim.SetSIOPatchEnabled(false);
	sim.SetSIOPBIPatchEnabled(true);
	sim.SetCIOPBIPatchEnabled(true);
	ATUIEnhancedTextMode enhancedMode = kATUIEnhancedTextMode_Software;
	auto host = MakeHost(enhancedMode);
	VDRegistryKey key("SettingsAccelerationWrite", false, true);
	ATSettingsExchangeAcceleration(sim, true, key, host);

	AT_PORTABLE_TEST_ASSERT(context, key.getBool("Cassette: SIO patch enabled", false) && !key.getBool("Cassette: Auto-boot enabled", true)
		&& key.getBool("Cassette: Auto BASIC boot enabled", false) && key.getBool("Cassette: Auto-rewind enabled", false)
		&& key.getBool("Cassette: Randomize start position", false));
	AT_PORTABLE_TEST_ASSERT(context, ReadString(key, "Cassette: Turbo mode") == "datacontrol"
		&& ReadString(key, "Cassette: Polarity mode") == "inverted" && ReadString(key, "Cassette: Direct sense mode") == "highspeed"
		&& ReadString(key, "Cassette: Turbo decode mode") == "peakLoHi");
	AT_PORTABLE_TEST_ASSERT(context, key.getBool("Cassette: FSK speed compensation", false) && key.getBool("Cassette: Crosstalk reduction", false)
		&& key.getBool("Cassette: VBI avoidance enabled", false));
	AT_PORTABLE_TEST_ASSERT(context, key.getBool("Kernel: Floating-point patch enabled", false) && !key.getBool("Kernel: Fast boot enabled", true)
		&& !key.getBool("Disk: SIO patch enabled", true) && key.getBool("Disk: SIO override detection enabled", false)
		&& key.getBool("Disk: Burst transfers enabled", false));
	AT_PORTABLE_TEST_ASSERT(context, key.getInt("Video: Enhanced text mode", -1) == kATUIEnhancedTextMode_Software
		&& key.getInt("Video: Virtual screen width", 0) == 72 && key.getInt("Video: Virtual screen height", 0) == 30);
	AT_PORTABLE_TEST_ASSERT(context, key.getBool("Devices: CIO burst transfers enabled", false)
		&& !key.getBool("Devices: SIO burst transfers enabled", true)
		&& key.getBool("Devices: CIO H: patch enabled", false) && !key.getBool("Devices: CIO P: patch enabled", true)
		&& key.getBool("Devices: CIO R: patch enabled", false) && !key.getBool("Devices: CIO T: patch enabled", true));
	AT_PORTABLE_TEST_ASSERT(context, key.getBool("Devices: SIO patch enabled", false)
		&& !key.getBool("Devices: Accelerate with SIO patch", true)
		&& key.getBool("Devices: Accelerate with PBI patch", false)
		&& key.getBool("Devices: Use CIO PBI patch", false));
	return true;
}

bool ATTestAltirraSettingsAccelerationCassetteRoundTrip(ATPortableTestContext& context) {
	Machine f;
	auto& sim = *f.sim;
	auto& cassette = sim.GetCassette();
	sim.SetCassetteSIOPatchEnabled(true);
	sim.SetCassetteAutoBootEnabled(false);
	sim.SetCassetteAutoBasicBootEnabled(true);
	sim.SetCassetteAutoRewindEnabled(true);
	sim.SetCassetteRandomizedStartEnabled(false);
	cassette.SetTurboMode(kATCassetteTurboMode_Always);
	cassette.SetPolarityMode(kATCassettePolarityMode_Inverted);
	cassette.SetDirectSenseMode(ATCassetteDirectSenseMode::MaxSpeed);
	cassette.SetTurboDecodeAlgorithm(ATCassetteTurboDecodeAlgorithm::SlopeFilter);
	cassette.SetFSKSpeedCompensationEnabled(true);
	cassette.SetCrosstalkReductionEnabled(true);
	cassette.SetVBIAvoidanceEnabled(true);
	ATUIEnhancedTextMode enhancedMode = kATUIEnhancedTextMode_Hardware;
	auto host = MakeHost(enhancedMode);
	VDRegistryKey key("SettingsAccelerationCassetteRoundTrip", false, true);
	ATSettingsExchangeAcceleration(sim, true, key, host);

	sim.SetCassetteSIOPatchEnabled(false);
	sim.SetCassetteAutoBootEnabled(true);
	sim.SetCassetteAutoBasicBootEnabled(false);
	sim.SetCassetteAutoRewindEnabled(false);
	sim.SetCassetteRandomizedStartEnabled(true);
	cassette.SetTurboMode(kATCassetteTurboMode_None);
	cassette.SetPolarityMode(kATCassettePolarityMode_Normal);
	cassette.SetDirectSenseMode(ATCassetteDirectSenseMode::Normal);
	cassette.SetTurboDecodeAlgorithm(ATCassetteTurboDecodeAlgorithm::PeakFilter);
	cassette.SetFSKSpeedCompensationEnabled(false);
	cassette.SetCrosstalkReductionEnabled(false);
	cassette.SetVBIAvoidanceEnabled(false);
	ATSettingsExchangeAcceleration(sim, false, key, host);

	AT_PORTABLE_TEST_ASSERT(context, sim.IsCassetteSIOPatchEnabled() && !sim.IsCassetteAutoBootEnabled()
		&& sim.IsCassetteAutoBasicBootEnabled() && sim.IsCassetteAutoRewindEnabled() && !sim.IsCassetteRandomizedStartEnabled());
	AT_PORTABLE_TEST_ASSERT(context, cassette.GetTurboMode() == kATCassetteTurboMode_Always
		&& cassette.GetPolarityMode() == kATCassettePolarityMode_Inverted
		&& cassette.GetDirectSenseMode() == ATCassetteDirectSenseMode::MaxSpeed
		&& cassette.GetTurboDecodeAlgorithm() == ATCassetteTurboDecodeAlgorithm::SlopeFilter);
	AT_PORTABLE_TEST_ASSERT(context, cassette.GetFSKSpeedCompensationEnabled() && cassette.GetCrosstalkReductionEnabled()
		&& cassette.IsVBIAvoidanceEnabled() && enhancedMode == kATUIEnhancedTextMode_Hardware);
	return true;
}

bool ATTestAltirraSettingsAccelerationMissingKeyDefaults(ATPortableTestContext& context) {
	Machine f;
	auto& sim = *f.sim;
	auto& cassette = sim.GetCassette();
	sim.SetCassetteSIOPatchEnabled(true);
	sim.SetCassetteAutoBootEnabled(true);
	sim.SetCassetteAutoBasicBootEnabled(true);
	sim.SetCassetteAutoRewindEnabled(true);
	sim.SetCassetteRandomizedStartEnabled(true);
	cassette.SetTurboMode(kATCassetteTurboMode_Always);
	cassette.SetPolarityMode(kATCassettePolarityMode_Inverted);
	cassette.SetDirectSenseMode(ATCassetteDirectSenseMode::HighSpeed);
	cassette.SetTurboDecodeAlgorithm(ATCassetteTurboDecodeAlgorithm::SlopeFilter);
	cassette.SetFSKSpeedCompensationEnabled(true);
	cassette.SetCrosstalkReductionEnabled(true);
	cassette.SetVBIAvoidanceEnabled(true);
	sim.SetSIOPatchEnabled(false);
	sim.SetSIOPBIPatchEnabled(true);
	sim.SetCIOPBIPatchEnabled(true);
	sim.SetVirtualScreenSize(vdsize32(61, 25));
	ATUIEnhancedTextMode enhancedMode = kATUIEnhancedTextMode_Software;
	auto host = MakeHost(enhancedMode);
	VDRegistryKey key("SettingsAccelerationMissingDefaults", false, true);
	ATSettingsExchangeAcceleration(sim, false, key, host);

	const vdsize32& size = sim.GetVirtualScreenSize();
	AT_PORTABLE_TEST_ASSERT(context, size.w == 40 && size.h == 24 && enhancedMode == kATUIEnhancedTextMode_Software);
	AT_PORTABLE_TEST_ASSERT(context, sim.IsCassetteSIOPatchEnabled() && sim.IsCassetteAutoBootEnabled()
		&& sim.IsCassetteAutoBasicBootEnabled() && sim.IsCassetteAutoRewindEnabled() && sim.IsCassetteRandomizedStartEnabled());
	AT_PORTABLE_TEST_ASSERT(context, cassette.GetTurboMode() == kATCassetteTurboMode_None
		&& cassette.GetPolarityMode() == kATCassettePolarityMode_Normal
		&& cassette.GetDirectSenseMode() == ATCassetteDirectSenseMode::Normal
		&& cassette.GetTurboDecodeAlgorithm() == ATCassetteTurboDecodeAlgorithm::PeakFilter);
	AT_PORTABLE_TEST_ASSERT(context, !cassette.GetFSKSpeedCompensationEnabled() && !cassette.GetCrosstalkReductionEnabled()
		&& !cassette.IsVBIAvoidanceEnabled());
	AT_PORTABLE_TEST_ASSERT(context, sim.IsSIOPatchEnabled() && !sim.IsSIOPBIPatchEnabled() && !sim.IsCIOPBIPatchEnabled());
	return true;
}

bool ATTestAltirraSettingsAccelerationInvalidEnumFallback(ATPortableTestContext& context) {
	Machine f;
	auto& cassette = f.sim->GetCassette();
	cassette.SetTurboMode(kATCassetteTurboMode_Always);
	cassette.SetPolarityMode(kATCassettePolarityMode_Inverted);
	cassette.SetDirectSenseMode(ATCassetteDirectSenseMode::HighSpeed);
	cassette.SetTurboDecodeAlgorithm(ATCassetteTurboDecodeAlgorithm::SlopeFilter);
	ATUIEnhancedTextMode enhancedMode = kATUIEnhancedTextMode_Software;
	auto host = MakeHost(enhancedMode);
	VDRegistryKey key("SettingsAccelerationInvalidEnums", false, true);
	key.setString("Cassette: Turbo mode", "not-a-mode");
	key.setString("Cassette: Polarity mode", "not-a-mode");
	key.setString("Cassette: Direct sense mode", "not-a-mode");
	key.setString("Cassette: Turbo decode mode", "not-a-mode");
	ATSettingsExchangeAcceleration(*f.sim, false, key, host);
	AT_PORTABLE_TEST_ASSERT(context, cassette.GetTurboMode() == kATCassetteTurboMode_None
		&& cassette.GetPolarityMode() == kATCassettePolarityMode_Normal
		&& cassette.GetDirectSenseMode() == ATCassetteDirectSenseMode::Normal
		&& cassette.GetTurboDecodeAlgorithm() == ATCassetteTurboDecodeAlgorithm::PeakFilter);
	return true;
}

bool ATTestAltirraSettingsAccelerationVirtualScreenAndUIOrder(ATPortableTestContext& context) {
	Machine f;
	auto& sim = *f.sim;
	sim.SetVirtualScreenSize(vdsize32(80, 40));
	sim.SetDeviceCIOBurstTransfersEnabled(false);
	VDRegistryKey key("SettingsAccelerationVirtualScreenOrder", false, true);
	key.setInt("Video: Virtual screen width", 64);
	key.setInt("Video: Virtual screen height", 32);
	key.setInt("Video: Enhanced text mode", kATUIEnhancedTextMode_Hardware);
	key.setBool("Devices: CIO burst transfers enabled", true);
	uint32 uiCalls = 0;
	ATUIEnhancedTextMode enhancedMode = kATUIEnhancedTextMode_None;
	ATSettingsAccelerationHost host;
	host.mpGetEnhancedTextMode = [&] { return enhancedMode; };
	host.mpSetEnhancedTextMode = [&](ATUIEnhancedTextMode value) {
		++uiCalls;
		const auto& size = sim.GetVirtualScreenSize();
		if (size.w != 64 || size.h != 32 || sim.GetDeviceCIOBurstTransfersEnabled())
			uiCalls = 100;
		enhancedMode = value;
	};
	ATSettingsExchangeAcceleration(sim, false, key, host);
	AT_PORTABLE_TEST_ASSERT(context, uiCalls == 1 && enhancedMode == kATUIEnhancedTextMode_Hardware
		&& sim.GetDeviceCIOBurstTransfersEnabled());
	return true;
}

bool ATTestAltirraSettingsAccelerationDevicePatchRoundTrip(ATPortableTestContext& context) {
	Machine f;
	auto& sim = *f.sim;
	ATUIEnhancedTextMode enhancedMode = kATUIEnhancedTextMode_None;
	auto host = MakeHost(enhancedMode);
	sim.SetDeviceCIOBurstTransfersEnabled(true);
	sim.SetDeviceSIOBurstTransfersEnabled(false);
	for(char c : { 'H', 'P', 'R', 'T' }) sim.SetCIOPatchEnabled(c, c == 'P' || c == 'T');
	sim.SetDeviceSIOPatchEnabled(false);
	VDRegistryKey key("SettingsAccelerationDevicePatchRoundTrip", false, true);
	ATSettingsExchangeAcceleration(sim, true, key, host);
	sim.SetDeviceCIOBurstTransfersEnabled(false);
	sim.SetDeviceSIOBurstTransfersEnabled(true);
	for(char c : { 'H', 'P', 'R', 'T' }) sim.SetCIOPatchEnabled(c, false);
	sim.SetDeviceSIOPatchEnabled(true);
	ATSettingsExchangeAcceleration(sim, false, key, host);
	AT_PORTABLE_TEST_ASSERT(context, sim.GetDeviceCIOBurstTransfersEnabled() && !sim.GetDeviceSIOBurstTransfersEnabled()
		&& !sim.GetCIOPatchEnabled('H') && sim.GetCIOPatchEnabled('P') && !sim.GetCIOPatchEnabled('R') && sim.GetCIOPatchEnabled('T')
		&& !sim.GetDeviceSIOPatchEnabled());
	return true;
}

bool ATTestAltirraSettingsAccelerationRequiresUIHostAndDoesNotReset(ATPortableTestContext& context) {
	Machine f;
	auto& sim = *f.sim;
	const uint64 initialTick = sim.GetScheduler()->GetTick64();
	const uint32 initialFrames = f.ui->frames;
	VDRegistryKey key("SettingsAccelerationMissingUIHost", false, true);
	ATSettingsAccelerationHost missing;
	bool missingReadRejected = false;
	try { ATSettingsExchangeAcceleration(sim, false, key, missing); } catch(const MyError&) { missingReadRejected = true; }
	AT_PORTABLE_TEST_ASSERT(context, missingReadRejected && !sim.IsPowered() && !sim.IsRunning() && f.ui->frames == initialFrames
		&& sim.GetScheduler()->GetTick64() == initialTick && !sim.IsFPPatchEnabled());

	ATUIEnhancedTextMode enhancedMode = kATUIEnhancedTextMode_None;
	auto host = MakeHost(enhancedMode);
	ATSettingsExchangeAcceleration(sim, false, key, host);
	AT_PORTABLE_TEST_ASSERT(context, !sim.IsPowered() && !sim.IsRunning() && f.ui->frames == initialFrames
		&& sim.GetScheduler()->GetTick64() == initialTick);
	return true;
}
