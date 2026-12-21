// Telephone pulse and DTMF contracts through production time/audio interfaces.
#include <at/attest/portabletest.h>
#include "phoneportablefixture.h"
using namespace PhonePortable;

bool ATTestEmulationPhonePulseDigits(ATPortableTestContext& context) {
	for (unsigned digit = 0; digit < 10; ++digit) {
		PulseMachine f;
		f.Digit(digit ? digit : 10);
		AT_PORTABLE_TEST_ASSERT(context, f.detector.IsDialing() && f.events.empty());
		f.Finish();
		const std::string expected(1, char('0' + digit));
		AT_PORTABLE_TEST_ASSERT(context, f.Text(PulseMachine::Type::ValidDigit) == expected);
		AT_PORTABLE_TEST_ASSERT(context, f.Text(PulseMachine::Type::ValidDial) == expected && !f.detector.IsDialing());
	}
	return true;
}

bool ATTestEmulationPhonePulseNumberAndDeadline(ATPortableTestContext& context) {
	PulseMachine f;
	f.Digit(1); f.Gap(); f.Digit(10);
	AT_PORTABLE_TEST_ASSERT(context, f.Text(PulseMachine::Type::ValidDigit) == "1");
	Advance(f.clock, PulseMachine::kTimeout - 1);
	AT_PORTABLE_TEST_ASSERT(context, !f.Count(PulseMachine::Type::ValidDial));
	Advance(f.clock, 1);
	AT_PORTABLE_TEST_ASSERT(context, f.Text(PulseMachine::Type::ValidDigit) == "10" && f.Text(PulseMachine::Type::ValidDial) == "10");
	f.Finish();
	AT_PORTABLE_TEST_ASSERT(context, f.Count(PulseMachine::Type::ValidDial) == 1);
	return true;
}

bool ATTestEmulationPhonePulseInvalidDigit(ATPortableTestContext& context) {
	PulseMachine f; f.Digit(11); f.Finish();
	AT_PORTABLE_TEST_ASSERT(context, f.Count(PulseMachine::Type::InvalidDigit) == 1);
	AT_PORTABLE_TEST_ASSERT(context, f.Count(PulseMachine::Type::InvalidDial) == 1 && !f.Count(PulseMachine::Type::ValidDial));
	return true;
}

bool ATTestEmulationPhonePulseCallbackIndependentValidation(ATPortableTestContext& context) {
	PulseMachine f;
	f.detector.SetOnEvent(nullptr); f.Digit(11); f.Gap(); f.detector.OnHook();
	f.detector.SetOnEvent([&](auto type, const char *text) { f.events.push_back({type, text ? text : ""}); });
	Advance(f.clock, 107386); f.detector.OffHook(); f.Finish();
	AT_PORTABLE_TEST_ASSERT(context, f.Count(PulseMachine::Type::InvalidDial) == 1 && !f.Count(PulseMachine::Type::ValidDial));
	return true;
}

bool ATTestEmulationPhonePulseGlitch(ATPortableTestContext& context) {
	PulseMachine f; f.Digit(1, 1790); f.Finish(); // 1ms is below the documented 10ms minimum break.
	AT_PORTABLE_TEST_ASSERT(context, f.events.empty() && !f.detector.IsDialing());
	f.Digit(2); f.Finish();
	AT_PORTABLE_TEST_ASSERT(context, f.Text(PulseMachine::Type::ValidDial) == "2");
	return true;
}

bool ATTestEmulationPhonePulseGlitchDuringNumber(ATPortableTestContext& context) {
	PulseMachine f; f.Digit(3); Advance(f.clock, 100000); f.Digit(1, 1790); f.Finish();
	AT_PORTABLE_TEST_ASSERT(context, f.Text(PulseMachine::Type::ValidDial) == "3");
	return true;
}

bool ATTestEmulationPhonePulseFirstPickup(ATPortableTestContext& context) {
	ATScheduler clock; unsigned callbacks = 0;
	ATPhonePulseDialDetector detector; detector.Init(&clock);
	detector.SetOnEvent([&](auto, const char *) { ++callbacks; });
	detector.OffHook(); detector.OffHook(); Advance(clock, PulseMachine::kTimeout);
	AT_PORTABLE_TEST_ASSERT(context, !callbacks && !detector.IsDialing());
	return true;
}

bool ATTestEmulationPhonePulseRate(ATPortableTestContext& context) {
	for (uint32 makeTicks : {1790U, 268466U}) { // 61ms and 210ms periods are outside 7.5-12pps.
		PulseMachine f; f.Digit(3, 107386, makeTicks); f.Finish();
		AT_PORTABLE_TEST_ASSERT(context, f.Count(PulseMachine::Type::InvalidDigit) == 1);
		AT_PORTABLE_TEST_ASSERT(context, f.Count(PulseMachine::Type::InvalidDial) == 1 && !f.Count(PulseMachine::Type::ValidDial));
	}
	return true;
}

bool ATTestEmulationPhonePulseHangup(ATPortableTestContext& context) {
	PulseMachine f; f.Digit(3); f.detector.OnHook();
	Advance(f.clock, 400000); f.detector.OffHook(); f.Finish();
	AT_PORTABLE_TEST_ASSERT(context, !f.Count(PulseMachine::Type::ValidDial) && !f.detector.IsDialing());
	f.Digit(2); f.Finish();
	AT_PORTABLE_TEST_ASSERT(context, f.Text(PulseMachine::Type::ValidDial) == "2");
	return true;
}

bool ATTestEmulationPhonePulseNumberLimit(ATPortableTestContext& context) {
	for (unsigned length : {31U, 32U}) {
		PulseMachine f;
		for (unsigned i = 0; i < length; ++i) { if (i) f.Gap(); f.Digit(1); }
		f.Finish();
		AT_PORTABLE_TEST_ASSERT(context, f.Count(PulseMachine::Type::ValidDial) == (length == 31));
		AT_PORTABLE_TEST_ASSERT(context, f.Count(PulseMachine::Type::InvalidDial) == (length == 32));
		if (length == 31) AT_PORTABLE_TEST_ASSERT(context, f.Text(PulseMachine::Type::ValidDial) == std::string(31, '1'));
	}
	return true;
}

bool ATTestEmulationPhonePulseResetAndShutdown(ATPortableTestContext& context) {
	PulseMachine f; f.Digit(4); f.detector.Reset(); f.Finish();
	AT_PORTABLE_TEST_ASSERT(context, f.events.empty() && !f.detector.IsDialing());
	f.Digit(2); f.detector.Shutdown(); f.detector.Shutdown(); f.Finish();
	AT_PORTABLE_TEST_ASSERT(context, f.events.empty());
	return true;
}

bool ATTestEmulationPhonePulseReinitialize(ATPortableTestContext& context) {
	ATScheduler other;
	PulseMachine f; f.Digit(4); f.detector.Init(&other); f.Finish();
	AT_PORTABLE_TEST_ASSERT(context, f.events.empty() && !f.detector.IsDialing());
	f.detector.Shutdown();
	return true;
}

bool ATTestEmulationPhonePulseClockWrap(ATPortableTestContext& context) {
	PulseMachine f; Advance(f.clock, 0xFFFFFF00); f.Digit(2); f.Finish();
	AT_PORTABLE_TEST_ASSERT(context, f.Text(PulseMachine::Type::ValidDial) == "2" && f.clock.GetTick64() > 0xFFFFFFFFULL);
	return true;
}

bool ATTestEmulationPhoneToneKeypad(ATPortableTestContext& context) {
	for (const char key : std::string("123A456B789C*0#D")) {
		ToneMachine f; f.Key(key);
		AT_PORTABLE_TEST_ASSERT(context, f.Text(ToneMachine::Type::ValidDigit) == std::string(1, key));
	}
	return true;
}

bool ATTestEmulationPhoneToneNumberAndDeadline(ATPortableTestContext& context) {
	ToneMachine f; f.Key('1'); f.Key('2');
	AT_PORTABLE_TEST_ASSERT(context, f.Text(ToneMachine::Type::ValidDigit) == "12" && !f.Count(ToneMachine::Type::ValidDial));
	const uint32 remaining = f.clock.GetTicksToNextEvent();
	AT_PORTABLE_TEST_ASSERT(context, remaining > 13000 && remaining < 15700);
	Advance(f.clock, remaining - 1);
	AT_PORTABLE_TEST_ASSERT(context, !f.Count(ToneMachine::Type::ValidDial));
	Advance(f.clock, 1);
	AT_PORTABLE_TEST_ASSERT(context, f.Text(ToneMachine::Type::ValidDial) == "12");
	Advance(f.clock, 32000);
	AT_PORTABLE_TEST_ASSERT(context, f.Count(ToneMachine::Type::ValidDial) == 1);
	return true;
}

bool ATTestEmulationPhoneTonePoundTerminates(ATPortableTestContext& context) {
	for (size_t chunk : {size_t(257), size_t(4096), size_t(16384)}) {
		ToneMachine f; f.Key('1', 90, 90, chunk); f.Key('2', 90, 90, chunk); f.Key('#', 90, 90, chunk);
		AT_PORTABLE_TEST_ASSERT(context, f.Text(ToneMachine::Type::ValidDigit) == "12#");
		AT_PORTABLE_TEST_ASSERT(context, f.Count(ToneMachine::Type::ValidDial) == 1 && f.Text(ToneMachine::Type::ValidDial) == "12");
	}
	return true;
}

bool ATTestEmulationPhoneToneAfterDial(ATPortableTestContext& context) {
	ToneMachine f; f.Key('4'); Advance(f.clock, 32000);
	AT_PORTABLE_TEST_ASSERT(context, f.Text(ToneMachine::Type::ValidDial) == "4");
	const auto count = f.events.size(); f.Key('9');
	AT_PORTABLE_TEST_ASSERT(context, f.events.size() == count);
	f.detector.Reset(); f.events.clear(); f.Key('5');
	AT_PORTABLE_TEST_ASSERT(context, f.Text(ToneMachine::Type::ValidDigit) == "5");
	return true;
}

bool ATTestEmulationPhoneToneNoiseRejection(ATPortableTestContext& context) {
	for (unsigned mode = 0; mode < 4; ++mode) {
		ToneMachine f;
		if (mode == 0) f.Silence(150);
		if (mode == 1) f.Signal(697, 0, 150);
		if (mode == 2) f.Signal(697, 770, 150);
		if (mode == 3) f.Signal(697, 1209, 150, 0.0001f);
		f.Silence(); Advance(f.clock, 32000);
		AT_PORTABLE_TEST_ASSERT(context, f.events.empty());
	}
	return true;
}

bool ATTestEmulationPhoneToneShortAndHeld(ATPortableTestContext& context) {
	ToneMachine f; f.Key('1', 8);
	AT_PORTABLE_TEST_ASSERT(context, f.events.empty());
	f.Signal(697, 1336, 400);
	AT_PORTABLE_TEST_ASSERT(context, f.events.empty());
	f.Silence();
	AT_PORTABLE_TEST_ASSERT(context, f.Text(ToneMachine::Type::ValidDigit) == "2");
	return true;
}

bool ATTestEmulationPhoneToneRepeatedDigit(ATPortableTestContext& context) {
	ToneMachine f; f.Key('1'); f.Key('1');
	AT_PORTABLE_TEST_ASSERT(context, f.Text(ToneMachine::Type::ValidDigit) == "11");
	return true;
}

bool ATTestEmulationPhoneToneNoGap(ATPortableTestContext& context) {
	ToneMachine f; f.Signal(697, 1209, 90); f.Signal(697, 1336, 90); f.Silence(); f.Key('3');
	AT_PORTABLE_TEST_ASSERT(context, f.Text(ToneMachine::Type::ValidDigit) == "13");
	return true;
}

bool ATTestEmulationPhoneToneChunking(ATPortableTestContext& context) {
	for (size_t chunk : {size_t(1), size_t(257), size_t(1024), size_t(4096)}) {
		ToneMachine f; f.Key('5', 90, 90, chunk); f.Key('0', 90, 90, chunk);
		AT_PORTABLE_TEST_ASSERT(context, f.Text(ToneMachine::Type::ValidDigit) == "50");
	}
	return true;
}

bool ATTestEmulationPhoneToneNumberLimit(ATPortableTestContext& context) {
	for (unsigned length : {31U, 32U}) {
		ToneMachine f;
		for (unsigned i = 0; i < length; ++i) f.Key('1');
		Advance(f.clock, 32000);
		AT_PORTABLE_TEST_ASSERT(context, f.Count(ToneMachine::Type::ValidDial) == (length == 31));
		AT_PORTABLE_TEST_ASSERT(context, f.Count(ToneMachine::Type::InvalidDial) == (length == 32));
		if (length == 31) AT_PORTABLE_TEST_ASSERT(context, f.Text(ToneMachine::Type::ValidDial) == std::string(31, '1'));
	}
	return true;
}

bool ATTestEmulationPhoneToneDisablePreservesTimeout(ATPortableTestContext& context) {
	ToneMachine f; f.Key('4'); f.detector.SetEnabled(false); f.detector.SetEnabled(false);
	AT_PORTABLE_TEST_ASSERT(context, !f.audio.tap && f.audio.adds == 1 && f.audio.removes == 1);
	Advance(f.clock, 32000);
	AT_PORTABLE_TEST_ASSERT(context, f.Text(ToneMachine::Type::ValidDial) == "4");
	return true;
}

bool ATTestEmulationPhoneToneResetAndHistory(ATPortableTestContext& context) {
	ToneMachine f; f.Signal(697, 1209, 90); f.detector.Reset(); f.events.clear();
	f.Key('2');
	AT_PORTABLE_TEST_ASSERT(context, f.Text(ToneMachine::Type::ValidDigit) == "2");
	f.detector.Reset(); f.events.clear(); Advance(f.clock, 32000);
	AT_PORTABLE_TEST_ASSERT(context, f.events.empty());
	return true;
}

bool ATTestEmulationPhoneToneReinitialize(ATPortableTestContext& context) {
	ATScheduler otherClock; AudioHost otherAudio;
	ToneMachine f; f.Key('4'); f.detector.Init(&otherClock, &otherAudio);
	AT_PORTABLE_TEST_ASSERT(context, !f.audio.tap && !otherAudio.tap);
	Advance(f.clock, 32000);
	AT_PORTABLE_TEST_ASSERT(context, !f.Count(ToneMachine::Type::ValidDial));
	f.detector.SetEnabled(true);
	AT_PORTABLE_TEST_ASSERT(context, otherAudio.tap == &f.detector);
	f.detector.Shutdown(); f.detector.Shutdown();
	AT_PORTABLE_TEST_ASSERT(context, !otherAudio.tap && otherAudio.adds == otherAudio.removes);
	return true;
}

bool ATTestEmulationPhoneToneDestruction(ATPortableTestContext& context) {
	ATScheduler clock; AudioHost audio; unsigned callbacks = 0;
	{
		ATPhoneToneDialDetector detector; detector.Init(&clock, &audio);
		detector.SetOnEvent([&](auto, const char *) { ++callbacks; });
		detector.SetEnabled(true);
		AT_PORTABLE_TEST_ASSERT(context, audio.tap == &detector);
	}
	Advance(clock, 32000);
	AT_PORTABLE_TEST_ASSERT(context, !audio.tap && audio.adds == audio.removes && !callbacks);
	return true;
}

bool ATTestEmulationPhoneToneCallbackReset(ATPortableTestContext& context) {
	for (const bool shutdown : {false, true}) {
		ToneMachine f;
		f.detector.SetOnEvent([&](auto type, const char *text) {
			f.events.push_back({type, text ? text : ""});
			if (type == ToneMachine::Type::ValidDigit) {
				if (shutdown) f.detector.Shutdown();
				else f.detector.Reset();
			}
		});
		const size_t duration = (size_t)std::llround(0.09 * ToneMachine::kRate);
		std::vector<float> input(duration * 4);
		for (size_t i = 0; i < input.size(); ++i) {
			const size_t segment = i / duration;
			if (segment == 0 || segment == 2) {
				const double time = double(i) / ToneMachine::kRate;
				input[i] = 0.35f * float(std::sin(ToneMachine::kTwoPi * 697 * time)
					+ std::sin(ToneMachine::kTwoPi * (segment == 0 ? 1209 : 1336) * time));
			}
		}
		f.Feed(input, input.size()); Advance(f.clock, 32000);
		AT_PORTABLE_TEST_ASSERT(context, f.Text(ToneMachine::Type::ValidDigit) == "1" && !f.Count(ToneMachine::Type::ValidDial));
		AT_PORTABLE_TEST_ASSERT(context, bool(f.audio.tap) == !shutdown);
	}
	return true;
}

bool ATTestEmulationPhoneToneUninitialized(ATPortableTestContext& context) {
	ATScheduler clock; AudioHost audio;
	ATPhoneToneDialDetector detector;
	detector.Reset(); detector.Shutdown(); detector.Shutdown();
	detector.Init(&clock, &audio); detector.SetEnabled(true);
	AT_PORTABLE_TEST_ASSERT(context, audio.tap == &detector);
	detector.Shutdown();
	AT_PORTABLE_TEST_ASSERT(context, !audio.tap && audio.adds == audio.removes);
	return true;
}
