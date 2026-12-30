// Portable contracts for frame pacing and audio timing calculations.
#include <speedtiming.h>
#include <at/attest/portabletest.h>
#include <at/atcore/constants.h>
#include <algorithm>
#include <cmath>
#include <limits>

namespace {
struct StandardTiming {
	ATVideoStandard mStandard;
	uint32 mTableIndex;
};

constexpr StandardTiming kStandards[] = {
	{ kATVideoStandard_NTSC, 0 },
	{ kATVideoStandard_PAL, 1 },
	{ kATVideoStandard_SECAM, 2 },
	{ kATVideoStandard_PAL60, 0 },
	{ kATVideoStandard_NTSC50, 1 },
};

constexpr double kReferenceMasterClocks[] = {
	kATMasterClock_NTSC,
	kATMasterClock_PAL,
	kATMasterClock_SECAM,
};

// Keep the Windows expression's float-division quirk in the PAL and SECAM
// hardware periods. The casts only promote their already-rounded float values.
const double kReferenceHardwarePeriods[] = {
	1.0 / kATFrameRate_NTSC,
	static_cast<double>(1.0f / kATFrameRate_PAL),
	static_cast<double>(1.0f / kATFrameRate_SECAM),
};

const double kReferencePeriods[][3] = {
	{ kReferenceHardwarePeriods[0], kReferenceHardwarePeriods[1], kReferenceHardwarePeriods[2] },
	{ 1.0 / 59.9400, 1.0 / 50.0000, 1.0 / 50.0 },
	{ 1.0 / 60.0000, 1.0 / 50.0000, 1.0 / 50.0 },
};

bool Close(double a, double b, double epsilon = 1e-12) {
	return std::fabs(a - b) <= epsilon * std::max({ 1.0, std::fabs(a), std::fabs(b) });
}
}

bool ATTestAltirraSpeedTimingAllStandardModeCombinations(ATPortableTestContext& context) {
	for (const auto& entry : kStandards) {
		for (uint32 mode = 0; mode < kATFrameRateModeCount; ++mode) {
			const double raw = kReferencePeriods[mode][entry.mTableIndex];
			const double cycles = kReferenceMasterClocks[entry.mTableIndex] * kReferenceHardwarePeriods[entry.mTableIndex] / raw;
			const ATSpeedTiming timing = ATComputeSpeedTiming(entry.mStandard, static_cast<ATFrameRateMode>(mode), 0.0f, false, false, 0.25f);
			AT_PORTABLE_TEST_ASSERT(context, Close(timing.mRawSecondsPerFrame, raw));
			AT_PORTABLE_TEST_ASSERT(context, Close(timing.mCyclesPerSecond, cycles));
			AT_PORTABLE_TEST_ASSERT(context, timing.mRate == 1.0 && Close(timing.mSecondsPerFrame, raw));
		}
	}
	return true;
}

bool ATTestAltirraSpeedTimingModifierSlowAndTurboOrder(ATPortableTestContext& context) {
	const ATSpeedTiming normal = ATComputeSpeedTiming(kATVideoStandard_PAL, kATFrameRateMode_Broadcast, 0.5f, false, false, 0.25f);
	const ATSpeedTiming slow = ATComputeSpeedTiming(kATVideoStandard_PAL, kATFrameRateMode_Broadcast, 0.5f, false, true, 0.25f);
	const ATSpeedTiming turbo = ATComputeSpeedTiming(kATVideoStandard_PAL, kATFrameRateMode_Broadcast, -0.75f, true, true, 0.25f);
	AT_PORTABLE_TEST_ASSERT(context, normal.mRate == 1.5 && Close(normal.mSecondsPerFrame, normal.mRawSecondsPerFrame / 1.5));
	AT_PORTABLE_TEST_ASSERT(context, slow.mRate == 0.375 && Close(slow.mSecondsPerFrame, slow.mRawSecondsPerFrame / 0.375));
	AT_PORTABLE_TEST_ASSERT(context, turbo.mRate == 1.0 && turbo.mSecondsPerFrame == turbo.mRawSecondsPerFrame);
	AT_PORTABLE_TEST_ASSERT(context, normal.mCyclesPerSecond == slow.mCyclesPerSecond && slow.mCyclesPerSecond == turbo.mCyclesPerSecond);
	AT_PORTABLE_TEST_ASSERT(context, Close(1.0 / normal.mRate, 2.0 / 3.0) && Close(1.0 / slow.mRate, 8.0 / 3.0));
	return true;
}

bool ATTestAltirraSpeedTimingModifierRateClamps(ATPortableTestContext& context) {
	const ATSpeedTiming high = ATComputeSpeedTiming(kATVideoStandard_NTSC, kATFrameRateMode_Hardware, 200.0f, false, false, 1.0f);
	const ATSpeedTiming low = ATComputeSpeedTiming(kATVideoStandard_NTSC, kATFrameRateMode_Hardware, -7.0f, false, true, 0.001f);
	AT_PORTABLE_TEST_ASSERT(context, high.mRate == 100.0 && high.mSecondsPerFrame == high.mRawSecondsPerFrame / 100.0);
	AT_PORTABLE_TEST_ASSERT(context, low.mRate == 0.01 && low.mSecondsPerFrame == low.mRawSecondsPerFrame / 0.01);
	return true;
}

bool ATTestAltirraSpeedTimingFloatTablePrecision(ATPortableTestContext& context) {
	const ATSpeedTiming pal = ATComputeSpeedTiming(kATVideoStandard_PAL, kATFrameRateMode_Hardware, 0.0f, false, false, 1.0f);
	const ATSpeedTiming secam = ATComputeSpeedTiming(kATVideoStandard_SECAM, kATFrameRateMode_Hardware, 0.0f, false, false, 1.0f);
	const double exactDoublePAL = 1.0 / static_cast<double>(kATFrameRate_PAL);
	const double exactDoubleSECAM = 1.0 / static_cast<double>(kATFrameRate_SECAM);
	AT_PORTABLE_TEST_ASSERT(context, pal.mRawSecondsPerFrame == static_cast<double>(1.0f / kATFrameRate_PAL));
	AT_PORTABLE_TEST_ASSERT(context, secam.mRawSecondsPerFrame == static_cast<double>(1.0f / kATFrameRate_SECAM));
	AT_PORTABLE_TEST_ASSERT(context, pal.mRawSecondsPerFrame != exactDoublePAL && secam.mRawSecondsPerFrame != exactDoubleSECAM);
	return true;
}

bool ATTestAltirraSpeedTimingNonfiniteModifierBehavior(ATPortableTestContext& context) {
	const ATSpeedTiming nanModifier = ATComputeSpeedTiming(kATVideoStandard_NTSC, kATFrameRateMode_Integral,
		std::numeric_limits<float>::quiet_NaN(), false, false, 1.0f);
	const ATSpeedTiming positiveInfinity = ATComputeSpeedTiming(kATVideoStandard_NTSC, kATFrameRateMode_Integral,
		std::numeric_limits<float>::infinity(), false, false, 1.0f);
	const ATSpeedTiming negativeInfinity = ATComputeSpeedTiming(kATVideoStandard_NTSC, kATFrameRateMode_Integral,
		-std::numeric_limits<float>::infinity(), false, false, 1.0f);
	AT_PORTABLE_TEST_ASSERT(context, nanModifier.mRate == 0.01);
	AT_PORTABLE_TEST_ASSERT(context, positiveInfinity.mRate == 100.0);
	AT_PORTABLE_TEST_ASSERT(context, negativeInfinity.mRate == 0.01);
	return true;
}

bool ATTestAltirraSpeedTimingNonfiniteSlowScaleAndDeterminism(ATPortableTestContext& context) {
	const float nan = std::numeric_limits<float>::quiet_NaN();
	const ATSpeedTiming slowNaN = ATComputeSpeedTiming(kATVideoStandard_NTSC50, kATFrameRateMode_Integral, 0.0f, false, true, nan);
	const ATSpeedTiming turboNaN = ATComputeSpeedTiming(kATVideoStandard_NTSC50, kATFrameRateMode_Integral, 0.0f, true, true, nan);
	const ATSpeedTiming repeat = ATComputeSpeedTiming(kATVideoStandard_NTSC50, kATFrameRateMode_Integral, 0.0f, true, true, nan);
	AT_PORTABLE_TEST_ASSERT(context, std::isnan(slowNaN.mRate) && std::isnan(slowNaN.mSecondsPerFrame));
	AT_PORTABLE_TEST_ASSERT(context, turboNaN.mRate == 1.0 && turboNaN.mSecondsPerFrame == turboNaN.mRawSecondsPerFrame);
	AT_PORTABLE_TEST_ASSERT(context, repeat.mRawSecondsPerFrame == turboNaN.mRawSecondsPerFrame && repeat.mCyclesPerSecond == turboNaN.mCyclesPerSecond && repeat.mRate == turboNaN.mRate && repeat.mSecondsPerFrame == turboNaN.mSecondsPerFrame);
	return true;
}

bool ATTestAltirraSpeedTimingUnknownStandardFallback(ATPortableTestContext& context) {
	const auto unknown = static_cast<ATVideoStandard>(0xFFFFFFFFu);
	for (uint32 mode = 0; mode < kATFrameRateModeCount; ++mode) {
		const ATSpeedTiming timing = ATComputeSpeedTiming(unknown, static_cast<ATFrameRateMode>(mode), 0.0f, false, false, 1.0f);
		AT_PORTABLE_TEST_ASSERT(context, timing.mRawSecondsPerFrame == kReferencePeriods[mode][1]);
		AT_PORTABLE_TEST_ASSERT(context, Close(timing.mCyclesPerSecond, kReferenceMasterClocks[1] * kReferenceHardwarePeriods[1] / kReferencePeriods[mode][1]));
	}
	return true;
}
