//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2022 Avery Lee
//
//	This program is free software; you can redistribute it and/or modify
//	it under the terms of the GNU General Public License as published by
//	the Free Software Foundation; either version 2 of the License, or
//	(at your option) any later version.
//
//	This program is distributed in the hope that it will be useful,
//	but WITHOUT ANY WARRANTY; without even the implied warranty of
//	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//	GNU General Public License for more details.
//
//	You should have received a copy of the GNU General Public License along
//	with this program. If not, see <http://www.gnu.org/licenses/>.

#include <speedtiming.h>
#include <at/atcore/constants.h>
#include <algorithm>

ATSpeedTiming ATComputeSpeedTiming(ATVideoStandard standard, ATFrameRateMode frameRateMode,
	float speedModifier, bool turbo, bool slowMotion, float slowMotionScale) {
	static constexpr double kMasterClocks[3] = {
		kATMasterClock_NTSC,
		kATMasterClock_PAL,
		kATMasterClock_SECAM,
	};

	static constexpr double kPeriods[3][3] = {
		{ 1.0 / kATFrameRate_NTSC, 1.0f / kATFrameRate_PAL, 1.0f / kATFrameRate_SECAM },
		{ 1.0 / 59.9400, 1.0 / 50.0000, 1.0 / 50.0 },
		{ 1.0 / 60.0000, 1.0 / 50.0000, 1.0 / 50.0 },
	};

	const bool hz50 = standard != kATVideoStandard_NTSC && standard != kATVideoStandard_PAL60;
	const bool isSECAM = standard == kATVideoStandard_SECAM;
	const int tableIndex = isSECAM ? 2 : hz50 ? 1 : 0;
	const double rawSecondsPerFrame = kPeriods[frameRateMode][tableIndex];
	const double cyclesPerSecond = kMasterClocks[tableIndex] * kPeriods[0][tableIndex] / rawSecondsPerFrame;

	double rate = 1.0;
	if (!turbo) {
		rate = std::max<double>(0, speedModifier + 1.0);
		if (slowMotion)
			rate *= slowMotionScale;
	}
	rate = std::clamp<double>(rate, 0.01, 100.0);

	return ATSpeedTiming { rawSecondsPerFrame, cyclesPerSecond, rate, rawSecondsPerFrame / rate };
}
