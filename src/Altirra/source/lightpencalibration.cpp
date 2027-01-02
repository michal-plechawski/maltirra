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

#include <lightpencalibration.h>
#include <limits>

ATLightPenCalibrationStep ATStepLightPenCalibration(const ATLightPenCalibrationState& state, bool triggerState, int x, int y) {
	ATLightPenCalibrationStep result;
	result.mState = state;

	switch (state.mStage) {
		case ATLightPenCalibrationStage::Reference:
			result.mState.mStage = ATLightPenCalibrationStage::Target;
			result.mState.mbTriggerState = triggerState;
			result.mState.mReferenceX = x;
			result.mState.mReferenceY = y;
			result.mbPromptChanged = true;
			break;

		case ATLightPenCalibrationStage::Target:
			if (triggerState == state.mbTriggerState) {
				const int64 correctionX = (int64)state.mReferenceX - (int64)x;
				const int64 correctionY = (int64)state.mReferenceY - (int64)y;
				if (correctionX >= std::numeric_limits<int>::min() && correctionX <= std::numeric_limits<int>::max() &&
					correctionY >= std::numeric_limits<int>::min() && correctionY <= std::numeric_limits<int>::max()) {
					result.mState.mStage = ATLightPenCalibrationStage::Complete;
					result.mbApplyCorrection = true;
					result.mCorrectionX = (int)correctionX;
					result.mCorrectionY = (int)correctionY;
				}
			}
			break;

		case ATLightPenCalibrationStage::Complete:
		default:
			break;
	}

	return result;
}

const wchar_t *ATGetLightPenCalibrationPrompt(ATLightPenCalibrationStage stage) {
	switch (stage) {
		case ATLightPenCalibrationStage::Reference:
			return L"Recalibrate light pen/gun: Click/fire on reference point";
		case ATLightPenCalibrationStage::Target:
			return L"Recalibrate light pen/gun: Click/fire where reference point was shown by running program";
		default:
			return nullptr;
	}
}
