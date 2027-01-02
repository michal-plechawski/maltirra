#include <at/attest/portabletest.h>
#include <fullscreenstate.h>

bool ATTestAltirraFullscreenHiddenRequestsAreDeferred(ATPortableTestContext& context) {
	ATFullscreenState state;
	AT_PORTABLE_TEST_ASSERT(context, ATRequestFullscreen(state, true, false) == ATFullscreenAction::None);
	AT_PORTABLE_TEST_ASSERT(context, state.mbRequested && !state.mbActual && !state.mbTransitioning);
	AT_PORTABLE_TEST_ASSERT(context, ATReconcileFullscreen(state, false) == ATFullscreenAction::None);
	AT_PORTABLE_TEST_ASSERT(context, ATReconcileFullscreen(state, true) == ATFullscreenAction::Enter);
	AT_PORTABLE_TEST_ASSERT(context, state.mbTransitioning && state.mbTransitionTarget);
	return true;
}

bool ATTestAltirraFullscreenDuplicateRequestsAreNoOps(ATPortableTestContext& context) {
	ATFullscreenState state;
	AT_PORTABLE_TEST_ASSERT(context, ATRequestFullscreen(state, false, true) == ATFullscreenAction::None);
	AT_PORTABLE_TEST_ASSERT(context, ATRequestFullscreen(state, true, true) == ATFullscreenAction::Enter);
	AT_PORTABLE_TEST_ASSERT(context, ATRequestFullscreen(state, true, true) == ATFullscreenAction::None);
	AT_PORTABLE_TEST_ASSERT(context, ATRequestFullscreen(state, false, true) == ATFullscreenAction::None);
	AT_PORTABLE_TEST_ASSERT(context, state.mbTransitioning && !state.mbRequested && state.mbTransitionTarget);
	return true;
}

bool ATTestAltirraFullscreenCoalescesAndReversesInFlightRequest(ATPortableTestContext& context) {
	ATFullscreenState state;
	AT_PORTABLE_TEST_ASSERT(context, ATRequestFullscreen(state, true, true) == ATFullscreenAction::Enter);
	AT_PORTABLE_TEST_ASSERT(context, ATRequestFullscreen(state, false, true) == ATFullscreenAction::None);
	AT_PORTABLE_TEST_ASSERT(context, ATRequestFullscreen(state, true, true) == ATFullscreenAction::None);
	AT_PORTABLE_TEST_ASSERT(context, ATNotifyFullscreenDidChange(state, true, true) == ATFullscreenAction::None);
	AT_PORTABLE_TEST_ASSERT(context, state.mbActual && state.mbRequested && !state.mbTransitioning);

	AT_PORTABLE_TEST_ASSERT(context, ATRequestFullscreen(state, false, true) == ATFullscreenAction::Exit);
	AT_PORTABLE_TEST_ASSERT(context, ATRequestFullscreen(state, true, true) == ATFullscreenAction::None);
	AT_PORTABLE_TEST_ASSERT(context, ATNotifyFullscreenDidChange(state, false, true) == ATFullscreenAction::Enter);
	AT_PORTABLE_TEST_ASSERT(context, state.mbActual == false && state.mbRequested && state.mbTransitioning && state.mbTransitionTarget);
	return true;
}

bool ATTestAltirraFullscreenExternalWillAndDidAdoptNativeState(ATPortableTestContext& context) {
	ATFullscreenState state;
	ATNotifyFullscreenWillChange(state, true);
	AT_PORTABLE_TEST_ASSERT(context, state.mbRequested && state.mbTransitioning && state.mbTransitionTarget);
	AT_PORTABLE_TEST_ASSERT(context, ATRequestFullscreen(state, false, true) == ATFullscreenAction::None);
	ATNotifyFullscreenWillChange(state, false);
	AT_PORTABLE_TEST_ASSERT(context, !state.mbRequested && state.mbTransitionTarget);
	AT_PORTABLE_TEST_ASSERT(context, ATNotifyFullscreenDidChange(state, true, true) == ATFullscreenAction::Exit);
	AT_PORTABLE_TEST_ASSERT(context, state.mbActual && !state.mbRequested && state.mbTransitioning && !state.mbTransitionTarget);
	return true;
}

bool ATTestAltirraFullscreenFailurePinsActualUntilExplicitRetry(ATPortableTestContext& context) {
	ATFullscreenState state;
	AT_PORTABLE_TEST_ASSERT(context, ATRequestFullscreen(state, true, true) == ATFullscreenAction::Enter);
	ATNotifyFullscreenFailure(state, false);
	AT_PORTABLE_TEST_ASSERT(context, !state.mbActual && !state.mbRequested && !state.mbTransitioning);
	AT_PORTABLE_TEST_ASSERT(context, ATReconcileFullscreen(state, true) == ATFullscreenAction::None);
	AT_PORTABLE_TEST_ASSERT(context, ATRequestFullscreen(state, true, true) == ATFullscreenAction::Enter);
	return true;
}

bool ATTestAltirraFullscreenInstancesAreIndependent(ATPortableTestContext& context) {
	ATFullscreenState first;
	ATFullscreenState second;
	AT_PORTABLE_TEST_ASSERT(context, ATRequestFullscreen(first, true, true) == ATFullscreenAction::Enter);
	AT_PORTABLE_TEST_ASSERT(context, ATRequestFullscreen(second, true, false) == ATFullscreenAction::None);
	AT_PORTABLE_TEST_ASSERT(context, ATNotifyFullscreenDidChange(first, true, true) == ATFullscreenAction::None);
	AT_PORTABLE_TEST_ASSERT(context, first.mbActual && !first.mbTransitioning);
	AT_PORTABLE_TEST_ASSERT(context, second.mbRequested && !second.mbActual && !second.mbTransitioning);
	return true;
}
