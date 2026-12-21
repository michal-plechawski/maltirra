// Production telephone detectors driven by real scheduler time and PCM input.
#ifndef f_ATTEST_PHONEPORTABLEFIXTURE_H
#define f_ATTEST_PHONEPORTABLEFIXTURE_H

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>
#include <at/atemulation/phone.h>

namespace PhonePortable {

inline void Advance(ATScheduler& scheduler, uint32 ticks) {
	while (ticks) {
		const uint32 step = std::min(ticks, scheduler.GetTicksToNextEvent());
		if (!step) std::abort();
		ATSCHEDULER_ADVANCE_N(&scheduler, step);
		scheduler.UpdateTick64();
		ticks -= step;
	}
}

template<class T> struct Event {
	T type;
	std::string text;
};

struct PulseMachine {
	using Type = ATPhonePulseDialDetector::EventType;
	static constexpr uint32 kTimeout = 2684659; // 1.5s at the NTSC machine clock.
	PulseMachine() {
		clock.SetRate(VDFraction(17897725, 10));
		detector.Init(&clock);
		detector.SetOnEvent([this](Type type, const char *text) { events.push_back({type, text ? text : ""}); });
		Advance(clock, 400000); // Pick up after a long initial on-hook interval.
		detector.OffHook();
	}
	void Digit(unsigned pulses, uint32 breakTicks = 107386, uint32 makeTicks = 71591) {
		for (unsigned i = 0; i < pulses; ++i) {
			detector.OnHook();
			Advance(clock, breakTicks);
			detector.OffHook();
			if (i + 1 < pulses) Advance(clock, makeTicks);
		}
	}
	void Gap() { Advance(clock, 715909); }
	void Finish() { Advance(clock, kTimeout); }
	unsigned Count(Type type) const {
		return (unsigned)std::count_if(events.begin(), events.end(), [type](const auto& event) { return event.type == type; });
	}
	std::string Text(Type type) const {
		std::string text;
		for (const auto& event : events) if (event.type == type) text += event.text;
		return text;
	}
	ATScheduler clock;
	std::vector<Event<Type>> events;
	ATPhonePulseDialDetector detector;
};

struct AudioHost final : IATAudioMixer {
	void AddSyncAudioSource(IATSyncAudioSource *) override { std::abort(); }
	void RemoveSyncAudioSource(IATSyncAudioSource *) override { std::abort(); }
	void AddAsyncAudioSource(IATAudioAsyncSource&) override { std::abort(); }
	void RemoveAsyncAudioSource(IATAudioAsyncSource&) override { std::abort(); }
	IATSyncAudioSamplePlayer& GetSamplePlayer() override { std::abort(); }
	IATSyncAudioSamplePlayer& GetEdgeSamplePlayer() override { std::abort(); }
	IATSyncAudioSamplePlayer& GetAsyncSamplePlayer() override { std::abort(); }
	IATSyncAudioEdgePlayer& GetEdgePlayer() override { std::abort(); }
	void AddInternalAudioTap(IATInternalAudioTap *p) override {
		if (tap) std::abort();
		tap = p; ++adds;
	}
	void RemoveInternalAudioTap(IATInternalAudioTap *p) override {
		if (tap != p) std::abort();
		tap = nullptr; ++removes;
	}
	void BlockInternalAudio() override { std::abort(); }
	void UnblockInternalAudio() override { std::abort(); }
	IATInternalAudioTap *tap = nullptr;
	unsigned adds = 0, removes = 0;
};

struct ToneMachine {
	using Type = ATPhoneToneDialDetector::EventType;
	static constexpr double kRate = 1789772.5 / 28.0;
	static constexpr double kTwoPi = 6.2831853071795864769;
	ToneMachine() {
		clock.SetRate(VDFraction(17897725, 1140));
		detector.Init(&clock, &audio);
		detector.SetOnEvent([this](Type type, const char *text) { events.push_back({type, text ? text : ""}); });
		detector.SetEnabled(true);
	}
	void Feed(const std::vector<float>& input, size_t chunk = 257) {
		for (size_t offset = 0; offset < input.size();) {
			const size_t count = std::min(chunk, input.size() - offset);
			if (audio.tap) audio.tap->WriteInternalAudio(input.data() + offset, (uint32)count, (uint32)(clock.GetTick64() * 114));
			offset += count;
			const uint64 previous = samples * 14 / 57;
			samples += count;
			Advance(clock, (uint32)(samples * 14 / 57 - previous));
		}
	}
	void Signal(double low, double high, double milliseconds, float amplitude = 0.35f, size_t chunk = 257) {
		const size_t count = (size_t)std::llround(milliseconds * kRate / 1000);
		std::vector<float> input(count);
		for (size_t i = 0; i < count; ++i) {
			const double time = double(samples + i) / kRate;
			input[i] = amplitude * float((low ? std::sin(kTwoPi * low * time) : 0)
				+ (high ? std::sin(kTwoPi * high * time) : 0));
		}
		Feed(input, chunk);
	}
	void Silence(double milliseconds = 90, size_t chunk = 257) { Signal(0, 0, milliseconds, 0, chunk); }
	void Key(char key, double duration = 90, double gap = 90, size_t chunk = 257) {
		const std::string keys = "123A456B789C*0#D";
		const auto index = keys.find(key);
		if (index == std::string::npos) std::abort();
		static constexpr double rows[] = {697, 770, 852, 941};
		static constexpr double columns[] = {1209, 1336, 1477, 1633};
		Signal(rows[index / 4], columns[index % 4], duration, 0.35f, chunk);
		Silence(gap, chunk);
	}
	unsigned Count(Type type) const {
		return (unsigned)std::count_if(events.begin(), events.end(), [type](const auto& event) { return event.type == type; });
	}
	std::string Text(Type type) const {
		std::string text;
		for (const auto& event : events) if (event.type == type) text += event.text;
		return text;
	}
	ATScheduler clock;
	AudioHost audio;
	std::vector<Event<Type>> events;
	ATPhoneToneDialDetector detector;
	uint64 samples = 0;
};

}
#endif
