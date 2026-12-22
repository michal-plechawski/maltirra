// Audible modem contracts through the production sample engine, without a sound device.
#include <at/attest/portabletest.h>
#include <cstdio>
#include "modemsoundportablefixture.h"
using namespace ModemSoundPortable;

bool ATTestDevicesModemSoundDialAndRing(ATPortableTestContext& context) {
	Rig f; f.engine.PlayDialTone();
	AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(2048), {{350, .5}, {440, .5}}));
	f.engine.PlayRingingTone();
	AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(2048), {{440, .5}, {480, .5}}));
	return true;
}
bool ATTestDevicesModemSoundKeypad(ATPortableTestContext& context) {
	const double rows[] = {697, 770, 852, 941}, columns[] = {1209, 1336, 1477};
	for (unsigned key = 0; key < 12; ++key) {
		const unsigned row = key == 0 || key >= 10 ? 3 : (key - 1) / 3;
		const unsigned column = key == 0 ? 1 : key == 10 ? 0 : key == 11 ? 2 : (key - 1) % 3;
		Rig f; f.engine.PlayDTMFTone(key);
		AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(2048), {{rows[row], .5}, {columns[column], .5}}));
	}
	return true;
}
bool ATTestDevicesModemSoundSingleTones(ATPortableTestContext& context) {
	for (unsigned mode = 0; mode < 5; ++mode) {
		Rig f; double frequency = 0, gain = .25;
		switch (mode) {
			case 0: f.engine.PlayOriginatingToneBell103(); frequency = 1270; break;
			case 1: f.engine.PlayOriginatingToneV32(); frequency = 1800; break;
			case 2: f.engine.PlayAnswerTone(false); frequency = 2100; break;
			case 3: f.engine.PlayAnswerTone(true); frequency = 2225; break;
			case 4: f.engine.PlayEchoSuppressionTone(); frequency = 2100; gain = .5; break;
		}
		AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(2048), {{frequency, gain}}));
	}
	return true;
}
bool ATTestDevicesModemSoundTrainingAndStop1(ATPortableTestContext& context) {
	Rig f; f.engine.PlayTrainingToneV32();
	AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(512), {{1800, .25}, {600, .25}, {3000, .25}}));
	f.engine.Stop1();
	AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(512), {{600, .25, 512}, {3000, .25, 512}}));
	f.engine.Stop();
	AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(), {}));
	return true;
}
bool ATTestDevicesModemSoundSecondaryReplacement(ATPortableTestContext& context) {
	Rig f; f.engine.PlayAnswerTone(false); f.engine.PlayOriginatingToneBell103();
	AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(512), {{2100, .25}, {1270, .25}}));
	f.engine.PlayOriginatingToneV32();
	AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(512), {{1270, .25, 512}, {1800, .25}}));
	f.engine.PlayOriginatingToneV32();
	AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(512), {{1270, .25, 1024}, {1800, .25}}));
	return true;
}
bool ATTestDevicesModemSoundSpeakerAndPhase(ATPortableTestContext& context) {
	Rig f; f.engine.PlayDialTone(); f.mixer.Render(256);
	f.engine.SetSpeakerEnabled(false); f.engine.PlayRingingTone();
	AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(), {}));
	f.engine.SetSpeakerEnabled(true);
	AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(), {}));
	f.engine.PlayRingingTone();
	AT_PORTABLE_TEST_ASSERT(context, Audible(f.mixer.Render()));
	f.engine.SetAudioEnabledByPhase(false); f.engine.PlayDialTone();
	AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(), {}));
	f.engine.SetAudioEnabledByPhase(true); f.engine.PlayDialTone();
	AT_PORTABLE_TEST_ASSERT(context, Audible(f.mixer.Render()));
	return true;
}
bool ATTestDevicesModemSoundReset(ATPortableTestContext& context) {
	Rig f; f.engine.PlayTrainingToneV32(); f.mixer.Render(512); f.engine.Reset();
	AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(), {}));
	f.engine.PlayDialTone();
	AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(), {{350, .5}, {440, .5}}));
	return true;
}
bool ATTestDevicesModemSoundShutdown(ATPortableTestContext& context) {
	Rig f; f.engine.PlayDialTone(); f.mixer.Render(512);
	f.engine.Shutdown(); f.engine.Shutdown(); f.engine.PlayDialTone(); f.engine.PlayOnOffHookSound();
	AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(), {}));
	f.engine.InitAudioOutput(&f.mixer); f.engine.PlayRingingTone();
	AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(), {{440, .5}, {480, .5}}));
	return true;
}
bool ATTestDevicesModemSoundRebind(ATPortableTestContext& context) {
	ATScheduler clock; Mixer other(clock);
	ATModemSoundEngine sentinel; sentinel.InitAudioOutput(&other); sentinel.SetAudioEnabledByPhase(true); sentinel.PlayOriginatingToneBell103();
	Rig f; f.engine.PlayDialTone(); f.mixer.Render(512);
	f.engine.InitAudioOutput(&other); f.engine.PlayRingingTone();
	AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(), {}));
	AT_PORTABLE_TEST_ASSERT(context, Matches(other.Render(), {{1270, .25}, {440, .5}, {480, .5}}));
	f.engine.Shutdown(); sentinel.Shutdown();
	return true;
}
bool ATTestDevicesModemSoundDetach(ATPortableTestContext& context) {
	Rig f; f.engine.PlayDialTone(); f.mixer.Render(256); f.engine.InitAudioOutput(nullptr);
	AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(), {}));
	f.engine.InitAudioOutput(&f.mixer); f.engine.PlayDialTone();
	AT_PORTABLE_TEST_ASSERT(context, Audible(f.mixer.Render()));
	return true;
}
bool ATTestDevicesModemSoundDestruction(ATPortableTestContext& context) {
	ATScheduler clock; Mixer mixer(clock);
	{
		ATModemSoundEngine engine; engine.InitAudioOutput(&mixer); engine.SetAudioEnabledByPhase(true);
		engine.PlayDialTone(); mixer.Render(256);
	}
	AT_PORTABLE_TEST_ASSERT(context, Matches(mixer.Render(), {}));
	return true;
}
bool ATTestDevicesModemSoundHookAndRelay(ATPortableTestContext& context) {
	Rig f; f.engine.SetAudioEnabledByPhase(false); f.engine.SetSpeakerEnabled(false); f.engine.PlayOnOffHookSound();
	const auto hook = f.mixer.Render(512);
	for (size_t i = 0; i < hook.size(); ++i) {
		const float expected = i < 100 ? float(std::sin(double(i) * 3.14159265358979323846 / 100)) : 0;
		AT_PORTABLE_TEST_ASSERT(context, std::abs(hook[i] - expected) < .001f);
	}
	f.engine.Play1030RelaySound();
	AT_PORTABLE_TEST_ASSERT(context, Audible(f.mixer.Render(4096)));
	return true;
}
bool ATTestDevicesModemSoundMixBus(ATPortableTestContext& context) {
	Rig f; f.engine.PlayDialTone();
	AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(512, 0), {}));
	AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(512, .25f), {{350, .125, 512}, {440, .125, 512}}));
	return true;
}
bool ATTestDevicesModemSoundInvalidKey(ATPortableTestContext& context) {
	Rig f; f.engine.PlayDialTone(); f.engine.PlayDTMFTone(12); f.engine.PlayDTMFTone(0xFFFFFFFF);
	AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(), {{350, .5}, {440, .5}}));
	return true;
}
bool ATTestDevicesModemSoundDataModes(ATPortableTestContext& context) {
	for (unsigned mode = 0; mode < 5; ++mode) {
		Rig f; PlayData(f.engine, mode);
		AT_PORTABLE_TEST_ASSERT(context, Audible(f.mixer.Render(4096)));
		f.engine.Stop();
		AT_PORTABLE_TEST_ASSERT(context, Matches(f.mixer.Render(), {}));
	}
	Rig loud, quiet; PlayData(loud.engine, 0); PlayData(quiet.engine, 0, .25f);
	const auto a = loud.mixer.Render(4096); auto b = quiet.mixer.Render(4096);
	for (auto& sample : b) sample *= 4;
	AT_PORTABLE_TEST_ASSERT(context, Near(a, b));
	return true;
}
bool ATTestDevicesModemSoundDataChunking(ATPortableTestContext& context) {
	for (unsigned mode = 0; mode < 5; ++mode) {
		Rig whole, split; PlayData(whole.engine, mode); PlayData(split.engine, mode);
		const auto expected = whole.mixer.Render(4096); std::vector<float> actual;
		while (actual.size() < expected.size()) {
			const uint32 count = (uint32)std::min<size_t>(137, expected.size() - actual.size());
			const auto block = split.mixer.Render(count); actual.insert(actual.end(), block.begin(), block.end());
		}
		AT_PORTABLE_TEST_ASSERT(context, Near(actual, expected));
	}
	return true;
}
bool ATTestDevicesModemSoundDataStereo(ATPortableTestContext& context) {
	for (unsigned mode = 0; mode < 5; ++mode) {
		Rig stereo, mono; PlayData(stereo.engine, mode); PlayData(mono.engine, mode);
		for (unsigned block = 0; block < 2; ++block) {
			const auto output = stereo.mixer.Block(2048, true);
			AT_PORTABLE_TEST_ASSERT(context, Near(output.left, output.right, .00001f));
			AT_PORTABLE_TEST_ASSERT(context, Near(output.left, mono.mixer.Render(2048)));
		}
	}
	return true;
}
bool ATTestDevicesModemSoundDataSkippedWindow(ATPortableTestContext& context) {
	for (unsigned mode = 0; mode < 5; ++mode) {
		Rig continuous, skipped; PlayData(continuous.engine, mode); PlayData(skipped.engine, mode);
		continuous.mixer.Render(1024); Advance(skipped.clock, 1024 * 28);
		AT_PORTABLE_TEST_ASSERT(context, Near(continuous.mixer.Render(1024), skipped.mixer.Render(1024)));
	}
	return true;
}

bool ATTestDevicesModemSoundUnscrambledPhase(ATPortableTestContext& context) {
	for (const bool answering : {false, true}) {
		Rig f; f.engine.PlayModemDataV22(answering, false);
		const auto audio = f.mixer.Render(4096);
		const double frequency = answering ? 2400 : 1200;
		for (size_t i = 0; i < audio.size(); ++i) {
			const double time = double(i) / Mixer::kRate;
			const double symbols = std::floor(time * 600);
			// An unscrambled all-ones sequence advances by 270 degrees per symbol.
			const double phase = 6.2831853071795864769 * frequency * time
				- 1.5707963267948966192 * (symbols + 1);
			AT_PORTABLE_TEST_ASSERT(context, std::abs(audio[i] - .25 * std::cos(phase)) < .002);
		}
	}
	return true;
}

bool ATTestDevicesModemSoundDeferredToneChange(ATPortableTestContext& context) {
	Rig f; const uint64 start = f.clock.GetTick64();
	f.engine.PlayDialTone(); Advance(f.clock, 256 * 28);
	f.engine.PlayRingingTone(); Advance(f.clock, 256 * 28);
	std::vector<float> output(512); std::array<float, kATAudioMixCount> levels; levels.fill(1);
	ATSyncAudioMixInfo info {};
	info.mStartTime = start; info.mNumCycles = 512 * 28; info.mCount = 512; info.mMixingRate = Mixer::kRate;
	info.mpLeft = output.data(); info.mpMixLevels = levels.data();
	f.mixer.player.WriteAudio(info);
	for (size_t i = 0; i < output.size(); ++i) {
		const double time = double(i < 256 ? i : i - 256) / Mixer::kRate;
		const double first = i < 256 ? 350 : 440, second = i < 256 ? 440 : 480;
		const double expected = .5 * (std::cos(6.2831853071795864769 * first * time) + std::cos(6.2831853071795864769 * second * time));
		if (std::abs(output[i] - expected) >= .002)
			fprintf(stderr, "Deferred modem tone sample %zu: got %.9g, expected %.9g\n", i, double(output[i]), expected);
		AT_PORTABLE_TEST_ASSERT(context, std::abs(output[i] - expected) < .002);
	}
	return true;
}
