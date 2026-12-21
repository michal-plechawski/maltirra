// Real sample pool/player driven at the modem's synchronous audio clock.
#ifndef f_ATTEST_MODEMSOUNDPORTABLEFIXTURE_H
#define f_ATTEST_MODEMSOUNDPORTABLEFIXTURE_H
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <vector>
#include <at/atcore/scheduler.h>
#include <at/ataudio/audiosampleplayer.h>
#include <at/ataudio/audiosamplepool.h>
#include <at/atdevices/modemsound.h>
#include <audiostocksamples.h>
namespace ModemSoundPortable {
inline void Advance(ATScheduler& scheduler, uint32 ticks) {
	while (ticks) {
		const uint32 step = std::min(ticks, scheduler.GetTicksToNextEvent());
		if (!step) std::abort();
		ATSCHEDULER_ADVANCE_N(&scheduler, step);
		scheduler.UpdateTick64();
		ticks -= step;
	}
}
struct Mixer final : IATAudioMixer {
	static constexpr float kRate = 63920.8f;
	explicit Mixer(ATScheduler& sch) : clock(sch), player(pool, sch) {
		clock.SetRate(VDFraction(17897725, 10));
		ATAudioRegisterStockSamples(pool);
		player.Init(); player.SetRates(kRate, 1, 1.0 / 28);
	}
	~Mixer() { player.Shutdown(); }
	void AddSyncAudioSource(IATSyncAudioSource *) override { std::abort(); }
	void RemoveSyncAudioSource(IATSyncAudioSource *) override { std::abort(); }
	void AddAsyncAudioSource(IATAudioAsyncSource&) override { std::abort(); }
	void RemoveAsyncAudioSource(IATAudioAsyncSource&) override { std::abort(); }
	IATSyncAudioSamplePlayer& GetSamplePlayer() override { return player; }
	IATSyncAudioSamplePlayer& GetEdgeSamplePlayer() override { std::abort(); }
	IATSyncAudioSamplePlayer& GetAsyncSamplePlayer() override { std::abort(); }
	IATSyncAudioEdgePlayer& GetEdgePlayer() override { std::abort(); }
	void AddInternalAudioTap(IATInternalAudioTap *) override { std::abort(); }
	void RemoveInternalAudioTap(IATInternalAudioTap *) override { std::abort(); }
	void BlockInternalAudio() override { std::abort(); }
	void UnblockInternalAudio() override { std::abort(); }
	struct Output { std::vector<float> left, right; };
	Output Block(uint32 count, bool stereo = false, float modemLevel = 1) {
		Output output { std::vector<float>(count), stereo ? std::vector<float>(count) : std::vector<float>() };
		std::array<float, kATAudioMixCount> levels; levels.fill(1); levels[kATAudioMix_Modem] = modemLevel;
		ATSyncAudioMixInfo info {};
		info.mStartTime = clock.GetTick64(); info.mNumCycles = count * 28;
		info.mCount = count; info.mMixingRate = kRate;
		info.mpLeft = output.left.data(); info.mpRight = stereo ? output.right.data() : nullptr;
		info.mpMixLevels = levels.data();
		player.WriteAudio(info);
		Advance(clock, count * 28);
		return output;
	}
	std::vector<float> Render(uint32 count = 1024, float modemLevel = 1) { return Block(count, false, modemLevel).left; }
	ATScheduler& clock;
	ATAudioSamplePool pool;
	ATAudioSamplePlayer player;
};
struct Rig {
	Rig() : mixer(clock) { engine.InitAudioOutput(&mixer); engine.SetAudioEnabledByPhase(true); }
	~Rig() { engine.Shutdown(); }
	ATScheduler clock;
	Mixer mixer;
	ATModemSoundEngine engine;
};
struct Tone { double frequency, gain; uint64 offset = 0; };
inline bool Matches(const std::vector<float>& audio, std::initializer_list<Tone> tones, double tolerance = 0.002) {
	for (size_t i = 0; i < audio.size(); ++i) {
		double expected = 0;
		for (const auto& tone : tones) expected += tone.gain * std::cos(6.2831853071795864769 * tone.frequency * double(i + tone.offset) / Mixer::kRate);
		if (!std::isfinite(audio[i]) || std::abs(audio[i] - expected) > tolerance) return false;
	}
	return true;
}
inline bool Near(const std::vector<float>& a, const std::vector<float>& b, float tolerance = 0.002f) {
	if (a.size() != b.size()) return false;
	for (size_t i = 0; i < a.size(); ++i) if (!std::isfinite(a[i]) || !std::isfinite(b[i]) || std::abs(a[i] - b[i]) > tolerance) return false;
	return true;
}
inline bool Audible(const std::vector<float>& audio) {
	double energy = 0;
	for (const auto sample : audio) { if (!std::isfinite(sample) || std::abs(sample) > 2) return false; energy += sample * sample; }
	return energy > 0.01;
}
inline void PlayData(ATModemSoundEngine& engine, unsigned mode, float volume = 1) {
	if (!mode) engine.PlayModemData(volume);
	else engine.PlayModemDataV22(mode > 2, (mode & 1) != 0);
}
}
#endif
