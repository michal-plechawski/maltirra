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

#ifndef f_AT_SPEEDTIMING_H
#define f_AT_SPEEDTIMING_H

#include <constants.h>
#include <uitypes.h>

struct ATSpeedTiming {
	double mRawSecondsPerFrame = 0;
	double mCyclesPerSecond = 0;
	double mRate = 1;
	double mSecondsPerFrame = 0;
};

// frameRateMode must be a value in [kATFrameRateMode_Hardware, kATFrameRateModeCount).
// Video-standard values outside the declared enum intentionally follow the legacy
// table-selection rule and therefore use the 50 Hz PAL timing table.
ATSpeedTiming ATComputeSpeedTiming(ATVideoStandard standard, ATFrameRateMode frameRateMode,
	float speedModifier, bool turbo, bool slowMotion, float slowMotionScale);

#endif
