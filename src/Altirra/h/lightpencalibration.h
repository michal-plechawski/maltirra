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
//	You should have received a copy of the GNU General Public License
//	along with this program; if not, write to the Free Software
//	Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

#ifndef f_AT_LIGHTPENCALIBRATION_H
#define f_AT_LIGHTPENCALIBRATION_H

#include <vd2/system/vdtypes.h>

enum class ATLightPenCalibrationStage : uint8 {
	Reference,
	Target,
	Complete
};

struct ATLightPenCalibrationState {
	ATLightPenCalibrationStage mStage = ATLightPenCalibrationStage::Reference;
	bool mbTriggerState = false;
	int mReferenceX = 0;
	int mReferenceY = 0;
};

struct ATLightPenCalibrationStep {
	ATLightPenCalibrationState mState;
	bool mbPromptChanged = false;
	bool mbApplyCorrection = false;
	int mCorrectionX = 0;
	int mCorrectionY = 0;
};

ATLightPenCalibrationStep ATStepLightPenCalibration(const ATLightPenCalibrationState& state, bool triggerState, int x, int y);
const wchar_t *ATGetLightPenCalibrationPrompt(ATLightPenCalibrationStage stage);

#endif
