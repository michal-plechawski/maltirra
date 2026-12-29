// Portable contracts for the real simulator audio settings exchange.
#include "simulatorportablefixture.h"
#include <settingssound.h>
#include <at/attest/portabletest.h>
#include <vd2/system/bitmath.h>
#include <cassette.h>
#include <diskinterface.h>
#include <cmath>
#include <limits>

namespace {
using ATSimulatorTest::Machine;

bool Near(float a, float b, float epsilon = 0.00001f) { return std::fabs(a - b) <= epsilon; }

void SeedAudioState(ATSimulator& sim) {
	auto *audio = sim.GetAudioOutput();
	audio->SetVolume(0.375f);
	audio->SetMute(true);
	audio->SetLatency(140);
	audio->SetExtraBuffer(170);
	audio->SetApi(kATAudioApi_Auto);
	audio->SetMixLevel(kATAudioMix_Drive, 0.625f);
	audio->SetMixLevel(kATAudioMix_Covox, 0.4375f);
	sim.SetAudioStatusEnabled(true);
	sim.SetAudioMonitorEnabled(true);
	sim.SetAudioScopeEnabled(true);
	auto& pokey = sim.GetPokey();
	pokey.SetStereoAsMonoEnabled(true);
	pokey.SetNonlinearMixingEnabled(false);
	pokey.SetSpeakerFilterEnabled(true);
	pokey.SetSerialNoiseEnabled(false);
	sim.GetCassette().SetLoadDataAsAudioEnable(true);
	for (int i = 0; i < 15; ++i)
		sim.GetDiskInterface(i).SetDriveSoundsEnabled((i & 1) != 0);
	sim.GetDiskInterface(0).SetDriveSoundsEnabled(false);
}
}

bool ATTestAltirraSettingsSoundWriteUsesRegistryContract(ATPortableTestContext& context) {
	Machine machine;
	SeedAudioState(*machine.sim);
	VDRegistryKey key("SettingsSoundWriteContract", false, true);
	ATSettingsExchangeAudio(*machine.sim, true, key);

	AT_PORTABLE_TEST_ASSERT(context, uint32(key.getInt("Audio: Volume")) == VDGetFloatAsInt(0.375f));
	AT_PORTABLE_TEST_ASSERT(context, key.getBool("Audio: Mute", false));
	AT_PORTABLE_TEST_ASSERT(context, key.getInt("Audio: Latency") == 140 && key.getInt("Audio: Extra buffer") == 170);
	AT_PORTABLE_TEST_ASSERT(context, key.getInt("Audio: Api") == kATAudioApi_Auto);
	AT_PORTABLE_TEST_ASSERT(context, key.getBool("Audio: Show debug info", false) && key.getBool("Audio: Monitor enabled", false) && key.getBool("Audio: Scope enabled", false));
	AT_PORTABLE_TEST_ASSERT(context, key.getBool("Audio: Downmix stereo to mono", false) && !key.getBool("Audio: Non-linear mixing", true));
	AT_PORTABLE_TEST_ASSERT(context, key.getBool("Audio: Speaker filter enabled", false) && !key.getBool("Audio: Serial noise enabled", true));
	AT_PORTABLE_TEST_ASSERT(context, key.getBool("Cassette: Load data as audio", false) && !key.getBool("Disk: Drive sounds", true));
	AT_PORTABLE_TEST_ASSERT(context, uint32(key.getInt("Audio: Drive sounds volume")) == VDGetFloatAsInt(0.625f));
	AT_PORTABLE_TEST_ASSERT(context, uint32(key.getInt("Audio: Covox volume")) == VDGetFloatAsInt(0.4375f));
	return true;
}

bool ATTestAltirraSettingsSoundRoundTripRealState(ATPortableTestContext& context) {
	Machine machine;
	SeedAudioState(*machine.sim);
	VDRegistryKey key("SettingsSoundRoundTrip", false, true);
	ATSettingsExchangeAudio(*machine.sim, true, key);

	auto& sim=*machine.sim;
	sim.GetAudioOutput()->SetVolume(0.9f);
	sim.GetAudioOutput()->SetMute(false);
	sim.GetAudioOutput()->SetLatency(33);
	sim.GetAudioOutput()->SetExtraBuffer(44);
	sim.GetAudioOutput()->SetApi(kATAudioApi_WaveOut);
	sim.GetAudioOutput()->SetMixLevel(kATAudioMix_Drive,0.2f);
	sim.GetAudioOutput()->SetMixLevel(kATAudioMix_Covox,0.3f);
	sim.SetAudioStatusEnabled(false);
	sim.SetAudioMonitorEnabled(false);
	sim.SetAudioScopeEnabled(false);
	sim.GetPokey().SetStereoAsMonoEnabled(false);
	sim.GetPokey().SetNonlinearMixingEnabled(true);
	sim.GetPokey().SetSpeakerFilterEnabled(false);
	sim.GetPokey().SetSerialNoiseEnabled(true);
	sim.GetCassette().SetLoadDataAsAudioEnable(false);
	for(int i=0;i<15;++i) sim.GetDiskInterface(i).SetDriveSoundsEnabled(true);
	ATSettingsExchangeAudio(*machine.sim, false, key);
	auto *audio = machine.sim->GetAudioOutput();
	AT_PORTABLE_TEST_ASSERT(context, Near(audio->GetVolume(), 0.375f) && audio->GetMute());
	AT_PORTABLE_TEST_ASSERT(context, audio->GetLatency() == 140 && audio->GetExtraBuffer() == 170 && audio->GetApi() == kATAudioApi_Auto);
	AT_PORTABLE_TEST_ASSERT(context, Near(audio->GetMixLevel(kATAudioMix_Drive), 0.625f) && Near(audio->GetMixLevel(kATAudioMix_Covox), 0.4375f));
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->IsAudioStatusEnabled() && machine.sim->IsAudioMonitorEnabled() && machine.sim->IsAudioScopeEnabled());
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetPokey().IsStereoAsMonoEnabled() && !machine.sim->GetPokey().IsNonlinearMixingEnabled());
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetPokey().IsSpeakerFilterEnabled() && !machine.sim->GetPokey().IsSerialNoiseEnabled());
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetCassette().IsLoadDataAsAudioEnabled());
	for (int i = 0; i < 15; ++i)
		AT_PORTABLE_TEST_ASSERT(context, !machine.sim->GetDiskInterface(i).AreDriveSoundsEnabled());
	return true;
}

bool ATTestAltirraSettingsSoundMissingValueDefaults(ATPortableTestContext& context) {
	Machine machine;
	SeedAudioState(*machine.sim);
	const bool oldNonlinear = machine.sim->GetPokey().IsNonlinearMixingEnabled();
	const bool oldCassette = machine.sim->GetCassette().IsLoadDataAsAudioEnabled();
	const bool oldDriveSounds = machine.sim->GetDiskInterface(0).AreDriveSoundsEnabled();
	VDRegistryKey key("SettingsSoundMissingDefaults", false, true);
	ATSettingsExchangeAudio(*machine.sim, false, key);
	auto *audio = machine.sim->GetAudioOutput();
	AT_PORTABLE_TEST_ASSERT(context, Near(audio->GetVolume(), 0.5f) && !audio->GetMute());
	AT_PORTABLE_TEST_ASSERT(context, audio->GetLatency() == 80 && audio->GetExtraBuffer() == 100 && audio->GetApi() == kATAudioApi_WaveOut);
	AT_PORTABLE_TEST_ASSERT(context, !machine.sim->IsAudioStatusEnabled() && !machine.sim->IsAudioMonitorEnabled() && !machine.sim->IsAudioScopeEnabled());
	AT_PORTABLE_TEST_ASSERT(context, !machine.sim->GetPokey().IsStereoAsMonoEnabled() && machine.sim->GetPokey().IsNonlinearMixingEnabled() == oldNonlinear);
	AT_PORTABLE_TEST_ASSERT(context, !machine.sim->GetPokey().IsSpeakerFilterEnabled() && machine.sim->GetPokey().IsSerialNoiseEnabled());
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetCassette().IsLoadDataAsAudioEnabled() == oldCassette);
	for (int i = 0; i < 15; ++i)
		AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetDiskInterface(i).AreDriveSoundsEnabled() == oldDriveSounds);
	AT_PORTABLE_TEST_ASSERT(context, Near(audio->GetMixLevel(kATAudioMix_Drive), 0.8f) && Near(audio->GetMixLevel(kATAudioMix_Covox), 1.0f));
	return true;
}

bool ATTestAltirraSettingsSoundVolumeFallback(ATPortableTestContext& context) {
	Machine machine;
	VDRegistryKey key("SettingsSoundVolumeFallback", false, true);
	const float invalidValues[] = { -0.01f, 1.01f, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity() };
	for (float value : invalidValues) {
		key.setInt("Audio: Volume", VDGetFloatAsInt(value));
		machine.sim->GetAudioOutput()->SetVolume(0.2f);
		ATSettingsExchangeAudio(*machine.sim, false, key);
		AT_PORTABLE_TEST_ASSERT(context, Near(machine.sim->GetAudioOutput()->GetVolume(), 0.5f));
	}
	key.setInt("Audio: Volume", VDGetFloatAsInt(0.0f));
	ATSettingsExchangeAudio(*machine.sim, false, key);
	AT_PORTABLE_TEST_ASSERT(context, Near(machine.sim->GetAudioOutput()->GetVolume(), 0.0f));
	key.setInt("Audio: Volume", VDGetFloatAsInt(1.0f));
	ATSettingsExchangeAudio(*machine.sim, false, key);
	AT_PORTABLE_TEST_ASSERT(context, Near(machine.sim->GetAudioOutput()->GetVolume(), 1.0f));
	return true;
}

bool ATTestAltirraSettingsSoundEnumAndNumericSettings(ATPortableTestContext& context) {
	Machine machine;
	VDRegistryKey key("SettingsSoundEnums", false, true);
	key.setInt("Audio: Api", 3);
	key.setInt("Audio: Latency", 27);
	key.setInt("Audio: Extra buffer", 41);
	ATSettingsExchangeAudio(*machine.sim, false, key);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetAudioOutput()->GetApi() == kATAudioApi_WASAPI);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetAudioOutput()->GetLatency() == 27 && machine.sim->GetAudioOutput()->GetExtraBuffer() == 41);
	key.setInt("Audio: Api", 999);
	ATSettingsExchangeAudio(*machine.sim, false, key);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetAudioOutput()->GetApi() == kATAudioApi_WaveOut);
	return true;
}

bool ATTestAltirraSettingsSoundDriveBroadcast(ATPortableTestContext& context) {
	Machine machine;
	VDRegistryKey key("SettingsSoundDriveBroadcast", false, true);
	key.setBool("Disk: Drive sounds", true);
	for (int i = 0; i < 15; ++i)
		machine.sim->GetDiskInterface(i).SetDriveSoundsEnabled((i % 3) == 0);
	ATSettingsExchangeAudio(*machine.sim, false, key);
	for (int i = 0; i < 15; ++i)
		AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetDiskInterface(i).AreDriveSoundsEnabled());
	key.setBool("Disk: Drive sounds", false);
	ATSettingsExchangeAudio(*machine.sim, false, key);
	for (int i = 0; i < 15; ++i)
		AT_PORTABLE_TEST_ASSERT(context, !machine.sim->GetDiskInterface(i).AreDriveSoundsEnabled());
	return true;
}
