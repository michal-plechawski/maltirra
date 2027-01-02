#include <at/attest/portabletest.h>
#include <lightpencalibration.h>
#include <limits>
#include <string>

namespace {
bool SameState(const ATLightPenCalibrationState& a, const ATLightPenCalibrationState& b) {
	return a.mStage == b.mStage && a.mbTriggerState == b.mbTriggerState &&
		a.mReferenceX == b.mReferenceX && a.mReferenceY == b.mReferenceY;
}
}

bool ATTestAltirraLightPenCalibrationPromptsAndReferenceStep(ATPortableTestContext& context) {
	AT_PORTABLE_TEST_ASSERT(context, std::wstring(ATGetLightPenCalibrationPrompt(ATLightPenCalibrationStage::Reference)) == L"Recalibrate light pen/gun: Click/fire on reference point");
	AT_PORTABLE_TEST_ASSERT(context, std::wstring(ATGetLightPenCalibrationPrompt(ATLightPenCalibrationStage::Target)) == L"Recalibrate light pen/gun: Click/fire where reference point was shown by running program");
	AT_PORTABLE_TEST_ASSERT(context, ATGetLightPenCalibrationPrompt(ATLightPenCalibrationStage::Complete) == nullptr);

	const auto step = ATStepLightPenCalibration({}, true, 123, 234);
	AT_PORTABLE_TEST_ASSERT(context, step.mbPromptChanged && !step.mbApplyCorrection);
	AT_PORTABLE_TEST_ASSERT(context, step.mState.mStage == ATLightPenCalibrationStage::Target && step.mState.mbTriggerState);
	AT_PORTABLE_TEST_ASSERT(context, step.mState.mReferenceX == 123 && step.mState.mReferenceY == 234);
	return true;
}

bool ATTestAltirraLightPenCalibrationBothTriggerPhases(ATPortableTestContext& context) {
	for (bool phase : { false, true }) {
		const auto first = ATStepLightPenCalibration({}, phase, 10, 20);
		AT_PORTABLE_TEST_ASSERT(context, first.mbPromptChanged && first.mState.mbTriggerState == phase);
		const auto mismatch = ATStepLightPenCalibration(first.mState, !phase, 30, 40);
		AT_PORTABLE_TEST_ASSERT(context, !mismatch.mbPromptChanged && !mismatch.mbApplyCorrection && SameState(mismatch.mState, first.mState));
		const auto match = ATStepLightPenCalibration(mismatch.mState, phase, 30, 40);
		AT_PORTABLE_TEST_ASSERT(context, match.mbApplyCorrection && match.mState.mStage == ATLightPenCalibrationStage::Complete);
		AT_PORTABLE_TEST_ASSERT(context, match.mCorrectionX == -20 && match.mCorrectionY == -20);
	}
	return true;
}

bool ATTestAltirraLightPenCalibrationSignedCorrection(ATPortableTestContext& context) {
	ATLightPenCalibrationState state;
	state.mStage = ATLightPenCalibrationStage::Target;
	state.mbTriggerState = false;
	state.mReferenceX = 12;
	state.mReferenceY = 48;
	const auto step = ATStepLightPenCalibration(state, false, 42, 18);
	AT_PORTABLE_TEST_ASSERT(context, step.mbApplyCorrection && !step.mbPromptChanged);
	AT_PORTABLE_TEST_ASSERT(context, step.mCorrectionX == -30 && step.mCorrectionY == 30);
	AT_PORTABLE_TEST_ASSERT(context, step.mState.mStage == ATLightPenCalibrationStage::Complete);
	return true;
}

bool ATTestAltirraLightPenCalibrationRejectsOverflowingCorrection(ATPortableTestContext& context) {
	ATLightPenCalibrationState state;
	state.mStage = ATLightPenCalibrationStage::Target;
	state.mbTriggerState = true;
	state.mReferenceX = std::numeric_limits<int>::max();
	state.mReferenceY = std::numeric_limits<int>::min();
	auto step = ATStepLightPenCalibration(state, true, std::numeric_limits<int>::min(), std::numeric_limits<int>::max());
	AT_PORTABLE_TEST_ASSERT(context, !step.mbApplyCorrection && !step.mbPromptChanged && SameState(step.mState, state));
	state.mReferenceX = std::numeric_limits<int>::min();
	state.mReferenceY = std::numeric_limits<int>::max();
	step = ATStepLightPenCalibration(state, true, std::numeric_limits<int>::max(), std::numeric_limits<int>::min());
	AT_PORTABLE_TEST_ASSERT(context, !step.mbApplyCorrection && !step.mbPromptChanged && SameState(step.mState, state));
	return true;
}

bool ATTestAltirraLightPenCalibrationCompleteIsTerminal(ATPortableTestContext& context) {
	ATLightPenCalibrationState state;
	state.mStage = ATLightPenCalibrationStage::Complete;
	state.mbTriggerState = true;
	state.mReferenceX = 77;
	state.mReferenceY = 88;
	for (bool phase : { false, true }) {
		const auto step = ATStepLightPenCalibration(state, phase, -100, 200);
		AT_PORTABLE_TEST_ASSERT(context, !step.mbPromptChanged && !step.mbApplyCorrection && SameState(step.mState, state));
	}
	return true;
}
