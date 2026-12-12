// Portable audio-monitor contracts using the production POKEY and renderer.

#include <algorithm>
#include <cmath>
#include <iterator>
#include <memory>
#include <vector>
#include <at/ataudio/pokeytables.h>
#include <at/atcore/scheduler.h>
#include <at/attest/portabletest.h>
#include "audiomonitor.h"

namespace {
	struct Connections final : IATPokeyEmulatorConnections {
		void PokeyAssertIRQ(bool) override {}
		void PokeyNegateIRQ(bool) override {}
		void PokeyBreak() override {}
		bool PokeyIsInInterrupt() const override { return false; }
		bool PokeyIsKeyPushOK(uint8, bool) const override { return true; }
	};

	struct Publication {
		bool secondary;
		ATAudioMonitor *monitor;
		bool ready;
	};

	struct Fixture {
		ATScheduler scheduler;
		Connections connections;
		ATPokeyTables tables;
		ATPokeyEmulator pokey { false };
		ATPokeyEmulator secondPokey { true };
		std::vector<Publication> publications;
		ATAudioMonitor monitor;
		ATAudioMonitor secondMonitor;

		Fixture() {
			pokey.Init(&connections, &scheduler, nullptr, &tables);
			secondPokey.Init(&connections, &scheduler, nullptr, &tables);
			pokey.ColdReset();
			secondPokey.ColdReset();
		}

		~Fixture() {
			monitor.Shutdown();
			secondMonitor.Shutdown();
			pokey.SetSlave(nullptr);
			pokey.ColdReset();
			secondPokey.ColdReset();
		}

		ATAudioMonitor::PublishFn Publisher() {
			return [this](bool secondary, ATAudioMonitor *mon) {
				bool ready = false;
				if (mon) {
					ATPokeyAudioLog *log;
					ATPokeyRegisterState *state;
					mon->Update(&log, &state);
					ready = log && state && log->mpStates && log->mTicksPerSample == 228
						&& log->mFullScaleValue == 3420;
				}
				publications.push_back({ secondary, mon, ready });
			};
		}

		void Attach() { monitor.Init(&pokey, Publisher(), false); }

		ATPokeyAudioLog& Log() {
			ATPokeyAudioLog *log;
			ATPokeyRegisterState *state;
			monitor.Update(&log, &state);
			return *log;
		}

		void Tick(uint32 cycles) {
			while (cycles--)
				ATSCHEDULER_ADVANCE(&scheduler);
		}

		void Frame(uint32 lines = 262, bool secondary = false) {
			Tick(lines * 114);
			(secondary ? secondPokey : pokey).AdvanceFrame(false, scheduler.GetTick64());
		}

		void Sound(ATPokeyEmulator& chip, uint8 control = 0x1F) {
			chip.WriteByte(0x0F, 3);
			chip.WriteByte(0x08, 0x40);
			chip.WriteByte(0x00, 5);
			chip.WriteByte(0x01, control);
			chip.WriteByte(0x09, 0);
		}
	};

	bool CheckFrame(ATPortableTestContext& context, uint32 lines) {
		auto f = std::make_unique<Fixture>();
		f->Attach();
		f->Sound(f->pokey);
		f->Frame(lines);
		const auto& log = f->Log();
		AT_PORTABLE_TEST_ASSERT(context, log.mLastFrameSampleCount == std::min(lines, uint32(312)));
		AT_PORTABLE_TEST_ASSERT(context, log.mSampleIndex == 0);
		bool nonzero = false;
		for (uint32 i = 1; i < log.mLastFrameSampleCount; ++i) {
			for (unsigned ch = 0; ch < 4; ++ch) {
				const int value = log.mpStates[i].mChannelOutputs[ch];
				AT_PORTABLE_TEST_ASSERT(context, value >= 0 && value <= int(log.mFullScaleValue));
				if (ch)
					AT_PORTABLE_TEST_ASSERT(context, value == 0);
				else
					nonzero |= value > 0;
			}
		}
		AT_PORTABLE_TEST_ASSERT(context, nonzero);
		f->Frame(100);
		AT_PORTABLE_TEST_ASSERT(context, f->Log().mLastFrameSampleCount == 100);
		return true;
	}
}

bool ATTestAltirraAudioMonitorAttach(ATPortableTestContext& context) {
	auto f = std::make_unique<Fixture>();
	f->Attach();
	AT_PORTABLE_TEST_ASSERT(context, f->publications.size() == 1);
	AT_PORTABLE_TEST_ASSERT(context, !f->publications[0].secondary);
	AT_PORTABLE_TEST_ASSERT(context, f->publications[0].monitor == &f->monitor && f->publications[0].ready);
	const auto& log = f->Log();
	AT_PORTABLE_TEST_ASSERT(context, log.mMaxSamples == 312 && log.mCyclesPerSample == 114);
	AT_PORTABLE_TEST_ASSERT(context, !log.mNumMixedSamples && !log.mMaxMixedSamples);
	for (uint32 i = 0; i < log.mMaxSamples; ++i)
		for (int value : log.mpStates[i].mChannelOutputs)
			AT_PORTABLE_TEST_ASSERT(context, value == 0);
	return true;
}

bool ATTestAltirraAudioMonitorRegisters(ATPortableTestContext& context) {
	auto f = std::make_unique<Fixture>();
	f->Attach();
	const uint8 values[] = { 0x35, 0xAF, 0x72, 0x5C, 0x19, 0xE3, 0xA4, 0x81, 0xFF };
	for (uint8 i = 0; i < sizeof values; ++i)
		f->pokey.WriteByte(i, values[i]);
	ATPokeyAudioLog *log;
	ATPokeyRegisterState *state;
	f->monitor.Update(&log, &state);
	AT_PORTABLE_TEST_ASSERT(context, std::equal(std::begin(values), std::end(values), state->mReg));
	f->pokey.WriteByte(0, 0xCD);
	f->pokey.WriteByte(0x0E, 0x21);
	f->pokey.WriteByte(0x0F, 3);
	f->monitor.Update(&log, &state);
	AT_PORTABLE_TEST_ASSERT(context, state->mReg[0] == 0xCD && state->mReg[0x0E] == 0x21 && state->mReg[0x0F] == 3);
	return true;
}

bool ATTestAltirraAudioMonitorChannels(ATPortableTestContext& context) {
	auto f = std::make_unique<Fixture>();
	f->Attach();
	ATPokeyAudioLog *log;
	ATPokeyRegisterState *state;
	for (uint8 mask = 0; mask < 16; ++mask) {
		for (unsigned ch = 0; ch < 4; ++ch)
			f->pokey.SetChannelEnabled(ch, (mask & (1 << ch)) != 0);
		AT_PORTABLE_TEST_ASSERT(context, f->monitor.Update(&log, &state) == mask);
	}
	return true;
}

bool ATTestAltirraAudioMonitorNTSC(ATPortableTestContext& context) { return CheckFrame(context, 262); }
bool ATTestAltirraAudioMonitorPAL(ATPortableTestContext& context) { return CheckFrame(context, 312); }
bool ATTestAltirraAudioMonitorOverflow(ATPortableTestContext& context) { return CheckFrame(context, 340); }

bool ATTestAltirraAudioMonitorTone(ATPortableTestContext& context) {
	auto f = std::make_unique<Fixture>();
	f->Attach();
	f->monitor.SetMixedSampleCount(256);
	f->Sound(f->pokey, 0xAF);
	f->Frame();
	const auto& log = f->Log();
	AT_PORTABLE_TEST_ASSERT(context, log.mNumMixedSamples == 256);
	bool nonzero = false;
	bool changing = false;
	for (uint32 i = 0; i < log.mNumMixedSamples; ++i) {
		AT_PORTABLE_TEST_ASSERT(context, std::isfinite(log.mpMixedSamples[i]));
		nonzero |= log.mpMixedSamples[i] != 0;
		changing |= log.mpMixedSamples[i] != log.mpMixedSamples[0];
	}
	AT_PORTABLE_TEST_ASSERT(context, nonzero && changing);
	return true;
}

bool ATTestAltirraAudioMonitorMixedBuffer(ATPortableTestContext& context) {
	auto f = std::make_unique<Fixture>();
	f->Attach();
	f->monitor.SetMixedSampleCount(32);
	f->Sound(f->pokey);
	f->Frame();
	auto& log = f->Log();
	AT_PORTABLE_TEST_ASSERT(context, log.mNumMixedSamples == 32);
	const std::vector<float> original(log.mpMixedSamples, log.mpMixedSamples + 32);
	f->Frame();
	AT_PORTABLE_TEST_ASSERT(context, log.mNumMixedSamples == 32);
	AT_PORTABLE_TEST_ASSERT(context, std::equal(original.begin(), original.end(), log.mpMixedSamples));
	f->monitor.SetMixedSampleCount(7);
	AT_PORTABLE_TEST_ASSERT(context, log.mNumMixedSamples == 7 && log.mMaxMixedSamples == 7);
	f->monitor.SetMixedSampleCount(64);
	AT_PORTABLE_TEST_ASSERT(context, log.mNumMixedSamples == 7 && log.mMaxMixedSamples == 64);
	AT_PORTABLE_TEST_ASSERT(context, std::equal(original.begin(), original.begin() + 7, log.mpMixedSamples));
	f->Frame();
	AT_PORTABLE_TEST_ASSERT(context, log.mNumMixedSamples == 64);
	return true;
}

bool ATTestAltirraAudioMonitorMixedRetrigger(ATPortableTestContext& context) {
	auto f = std::make_unique<Fixture>();
	f->Attach();
	f->monitor.SetMixedSampleCount(32);
	f->Sound(f->pokey);
	f->Frame();
	auto& log = f->Log();
	AT_PORTABLE_TEST_ASSERT(context, log.mNumMixedSamples == 32);
	f->monitor.SetMixedSampleCount(0);
	AT_PORTABLE_TEST_ASSERT(context, log.mNumMixedSamples == 0 && log.mMaxMixedSamples == 0);
	f->monitor.SetMixedSampleCount(32);
	AT_PORTABLE_TEST_ASSERT(context, log.mNumMixedSamples == 0);
	f->Frame();
	AT_PORTABLE_TEST_ASSERT(context, log.mNumMixedSamples == 32);
	return true;
}

bool ATTestAltirraAudioMonitorPreconfigured(ATPortableTestContext& context) {
	auto f = std::make_unique<Fixture>();
	f->monitor.SetMixedSampleCount(73);
	f->Attach();
	AT_PORTABLE_TEST_ASSERT(context, f->Log().mMaxMixedSamples == 73);
	f->Sound(f->pokey);
	f->Frame();
	AT_PORTABLE_TEST_ASSERT(context, f->Log().mNumMixedSamples == 73);
	return true;
}

bool ATTestAltirraAudioMonitorRebind(ATPortableTestContext& context) {
	auto f = std::make_unique<Fixture>();
	f->Attach();
	f->monitor.Init(&f->secondPokey, f->Publisher(), true);
	AT_PORTABLE_TEST_ASSERT(context, f->publications.size() == 3);
	AT_PORTABLE_TEST_ASSERT(context, !f->publications[1].secondary && !f->publications[1].monitor);
	AT_PORTABLE_TEST_ASSERT(context, f->publications[2].secondary && f->publications[2].monitor == &f->monitor);
	AT_PORTABLE_TEST_ASSERT(context, f->publications[2].ready);
	f->secondPokey.WriteByte(0, 0x67);
	ATPokeyAudioLog *log;
	ATPokeyRegisterState *state;
	f->monitor.Update(&log, &state);
	AT_PORTABLE_TEST_ASSERT(context, state->mReg[0] == 0x67);
	f->monitor.Shutdown();
	AT_PORTABLE_TEST_ASSERT(context, f->publications.size() == 4 && f->publications.back().secondary);
	AT_PORTABLE_TEST_ASSERT(context, !f->publications.back().monitor);
	return true;
}

bool ATTestAltirraAudioMonitorRebindBackend(ATPortableTestContext& context) {
	auto f = std::make_unique<Fixture>();
	f->Attach();
	f->Sound(f->pokey);
	f->Frame();
	f->monitor.Init(&f->secondPokey, f->Publisher(), true);
	auto& log = f->Log();
	AT_PORTABLE_TEST_ASSERT(context, log.mLastFrameSampleCount == 0);
	f->Frame(100);
	AT_PORTABLE_TEST_ASSERT(context, log.mLastFrameSampleCount == 0 && log.mSampleIndex == 0);
	f->Sound(f->secondPokey);
	f->Frame(120, true);
	AT_PORTABLE_TEST_ASSERT(context, log.mLastFrameSampleCount == 220);
	return true;
}

bool ATTestAltirraAudioMonitorStereo(ATPortableTestContext& context) {
	auto f = std::make_unique<Fixture>();
	f->pokey.SetSlave(&f->secondPokey);
	f->Attach();
	f->secondMonitor.Init(&f->secondPokey, f->Publisher(), true);
	f->monitor.SetMixedSampleCount(64);
	f->secondMonitor.SetMixedSampleCount(64);
	f->Sound(f->pokey, 0x1F);
	f->Sound(f->secondPokey, 0x17);
	f->Frame();
	ATPokeyAudioLog *secondLog;
	ATPokeyRegisterState *state;
	f->secondMonitor.Update(&secondLog, &state);
	auto& log = f->Log();
	AT_PORTABLE_TEST_ASSERT(context, &log != secondLog && log.mpStates != secondLog->mpStates);
	AT_PORTABLE_TEST_ASSERT(context, log.mLastFrameSampleCount == 262 && secondLog->mLastFrameSampleCount == 262);
	AT_PORTABLE_TEST_ASSERT(context, log.mNumMixedSamples == 64 && secondLog->mNumMixedSamples == 64);
	AT_PORTABLE_TEST_ASSERT(context, log.mpMixedSamples != secondLog->mpMixedSamples);
	AT_PORTABLE_TEST_ASSERT(context, state->mReg[1] == 0x17);
	AT_PORTABLE_TEST_ASSERT(context, log.mpStates[20].mChannelOutputs[0] > secondLog->mpStates[20].mChannelOutputs[0]);
	f->secondMonitor.Shutdown();
	f->Frame(100);
	AT_PORTABLE_TEST_ASSERT(context, log.mLastFrameSampleCount == 100 && secondLog->mLastFrameSampleCount == 262);
	return true;
}

bool ATTestAltirraAudioMonitorShutdown(ATPortableTestContext& context) {
	auto f = std::make_unique<Fixture>();
	unsigned detached = 0;
	f->monitor.Init(&f->pokey, [&](bool, ATAudioMonitor *mon) {
		if (!mon) {
			++detached;
			// The Windows scope releases its buffer from this notification.
			f->monitor.SetMixedSampleCount(0);
		}
	}, false);
	f->monitor.SetMixedSampleCount(64);
	f->Sound(f->pokey);
	f->Frame();
	auto& log = f->Log();
	f->monitor.Shutdown();
	f->monitor.Shutdown();
	AT_PORTABLE_TEST_ASSERT(context, detached == 1 && log.mMaxMixedSamples == 0);
	f->Frame(100);
	AT_PORTABLE_TEST_ASSERT(context, log.mLastFrameSampleCount == 262 && log.mNumMixedSamples == 0);
	return true;
}

bool ATTestAltirraAudioMonitorDestruction(ATPortableTestContext& context) {
	auto f = std::make_unique<Fixture>();
	unsigned detached = 0;
	{
		auto monitor = std::make_unique<ATAudioMonitor>();
		monitor->Init(&f->pokey, [&](bool secondary, ATAudioMonitor *mon) {
			if (!secondary && !mon)
				++detached;
		}, false);
		monitor->SetMixedSampleCount(64);
		f->Sound(f->pokey);
		f->Frame();
	}
	AT_PORTABLE_TEST_ASSERT(context, detached == 1);
	// This renders after all monitor buffers have been freed (also under ASan).
	f->Frame();
	return true;
}

bool ATTestAltirraAudioMonitorHeadless(ATPortableTestContext& context) {
	auto f = std::make_unique<Fixture>();
	f->monitor.Init(&f->pokey, {}, false);
	f->Sound(f->pokey);
	f->Frame();
	AT_PORTABLE_TEST_ASSERT(context, f->Log().mLastFrameSampleCount == 262);
	f->monitor.Shutdown();
	AT_PORTABLE_TEST_ASSERT(context, f->publications.empty());
	return true;
}

bool ATTestAltirraAudioMonitorReentrantDetach(ATPortableTestContext& context) {
	auto f = std::make_unique<Fixture>();
	unsigned detached = 0;
	f->monitor.Init(&f->pokey, [&](bool, ATAudioMonitor *mon) {
		if (!mon && ++detached < 2)
			f->monitor.Shutdown();
	}, false);
	f->monitor.Shutdown();
	AT_PORTABLE_TEST_ASSERT(context, detached == 1);
	return true;
}

bool ATTestAltirraAudioMonitorInactive(ATPortableTestContext& context) {
	ATAudioMonitor monitor;
	ATPokeyAudioLog *log;
	ATPokeyRegisterState *state;
	AT_PORTABLE_TEST_ASSERT(context, monitor.Update(&log, &state) == 0);
	AT_PORTABLE_TEST_ASSERT(context, log && state && !log->mNumMixedSamples);
	for (uint8 value : state->mReg)
		AT_PORTABLE_TEST_ASSERT(context, value == 0);
	return true;
}
