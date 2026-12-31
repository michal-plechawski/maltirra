// Real simulator reset-policy decisions with the shared environment settings.
#include <settingssession.h>
#include <uiresetpolicy.h>
#include <at/attest/portabletest.h>
#include "simulatorportablefixture.h"

namespace {
using ATSimulatorTest::Machine;

struct EnvironmentState {
	bool mPauseWhenInactive = false;
	uint32 mResetFlags = 0;
	std::string mWindowCaptionTemplate;
};

ATSettingsEnvironmentSessionHost BindEnvironment(EnvironmentState& state) {
	ATSettingsEnvironmentSessionHost host;
	host.mpGetPauseWhenInactive=[&] { return state.mPauseWhenInactive; };
	host.mpSetPauseWhenInactive=[&](bool v) { state.mPauseWhenInactive=v; };
	host.mpGetResetFlags=[&] { return state.mResetFlags; };
	host.mpSetResetFlags=[&](uint32 v) { state.mResetFlags=v; };
	host.mpGetWindowCaptionTemplate=[&] { return state.mWindowCaptionTemplate; };
	host.mpSetWindowCaptionTemplate=[&](const std::string& v) { state.mWindowCaptionTemplate=v; };
	return host;
}
}

bool ATTestAltirraUIResetPolicyConfiguredDefault(ATPortableTestContext& context) {
	Machine machine;
	VDRegistryKey key("UIResetPolicyDefault",false,true);
	EnvironmentState state;
	auto host=BindEnvironment(state);
	ATSettingsExchangeEnvironmentSession(false,key,host);
	AT_PORTABLE_TEST_ASSERT(context,state.mResetFlags==kATUIResetFlag_Default);
	AT_PORTABLE_TEST_ASSERT(context,ATUIResetFlagEnabled(state.mResetFlags,kATUIResetFlag_CartridgeChange));
	AT_PORTABLE_TEST_ASSERT(context,!ATUIResetFlagEnabled(state.mResetFlags,kATUIResetFlag_BasicChange));
	AT_PORTABLE_TEST_ASSERT(context,!ATUIResetFlagEnabled(state.mResetFlags,kATUIResetFlag_VideoStandardChange));
	return true;
}

bool ATTestAltirraUIResetPolicyFlagUpdatesPreserveUnrelatedBits(ATPortableTestContext& context) {
	const uint32 unknown=0x80000000U;
	uint32 flags=unknown|kATUIResetFlag_CartridgeChange|kATUIResetFlag_VideoStandardChange;
	flags=ATUISetResetFlagState(flags,kATUIResetFlag_VideoStandardChange,false);
	AT_PORTABLE_TEST_ASSERT(context,flags==(unknown|kATUIResetFlag_CartridgeChange));
	flags=ATUISetResetFlagState(flags,kATUIResetFlag_BasicChange,true);
	AT_PORTABLE_TEST_ASSERT(context,flags==(unknown|kATUIResetFlag_CartridgeChange|kATUIResetFlag_BasicChange));
	return true;
}

bool ATTestAltirraUIResetPolicyEnabledAtColdResetTickZero(ATPortableTestContext& context) {
	Machine machine;
	machine.Boot();
	ATSimulator& simulator=*machine.sim;
	AT_PORTABLE_TEST_ASSERT(context,simulator.TicksSinceColdReset()==0);
	const auto enabled=ATUIGetResetChangePolicy(kATUIResetFlag_BasicChange,kATUIResetFlag_BasicChange,simulator.TicksSinceColdReset());
	const auto disabled=ATUIGetResetChangePolicy(0,kATUIResetFlag_BasicChange,simulator.TicksSinceColdReset());
	AT_PORTABLE_TEST_ASSERT(context,enabled.mbShouldColdReset && !enabled.mbShouldConfirm);
	AT_PORTABLE_TEST_ASSERT(context,!disabled.mbShouldColdReset && !disabled.mbShouldConfirm);
	return true;
}

bool ATTestAltirraUIResetPolicyEnabledAfterRealMachineTicks(ATPortableTestContext& context) {
	Machine machine;
	machine.Boot();
	AT_PORTABLE_TEST_ASSERT(context,machine.Frames(1));
	ATSimulator& simulator=*machine.sim;
	const uint64 tick=simulator.GetScheduler()->GetTick64();
	const uint16 pc=simulator.GetCPU().GetInsnPC();
	const uint32 coldStart=simulator.GetColdStartId();
	const auto enabled=ATUIGetResetChangePolicy(kATUIResetFlag_VideoStandardChange,kATUIResetFlag_VideoStandardChange,simulator.TicksSinceColdReset());
	const auto disabled=ATUIGetResetChangePolicy(0,kATUIResetFlag_VideoStandardChange,simulator.TicksSinceColdReset());
	AT_PORTABLE_TEST_ASSERT(context,enabled.mbShouldColdReset && enabled.mbShouldConfirm);
	AT_PORTABLE_TEST_ASSERT(context,!disabled.mbShouldColdReset && !disabled.mbShouldConfirm);
	AT_PORTABLE_TEST_ASSERT(context,simulator.GetScheduler()->GetTick64()==tick && simulator.GetCPU().GetInsnPC()==pc && simulator.GetColdStartId()==coldStart);
	return true;
}

bool ATTestAltirraUIResetPolicyForcedResetIgnoresAutoFlags(ATPortableTestContext& context) {
	Machine machine;
	machine.Boot();
	const auto initial=ATUIGetResetChangePolicy(0,kATUIResetFlag_None,machine.sim->TicksSinceColdReset(),true);
	AT_PORTABLE_TEST_ASSERT(context,initial.mbShouldColdReset && !initial.mbShouldConfirm);
	AT_PORTABLE_TEST_ASSERT(context,machine.Frames(1));
	const auto later=ATUIGetResetChangePolicy(0,kATUIResetFlag_None,machine.sim->TicksSinceColdReset(),true);
	AT_PORTABLE_TEST_ASSERT(context,later.mbShouldColdReset && later.mbShouldConfirm);
	return true;
}

bool ATTestAltirraUIResetPolicyCoreSettersDoNotImplicitlyReset(ATPortableTestContext& context) {
	Machine machine;
	machine.Boot();
	ATSimulator& simulator=*machine.sim;
	const uint64 tick=simulator.GetScheduler()->GetTick64();
	const uint64 resetTick=simulator.TicksSinceColdReset();
	const uint16 pc=simulator.GetCPU().GetInsnPC();
	const uint32 coldStart=simulator.GetColdStartId();
	simulator.SetVideoStandard(kATVideoStandard_PAL);
	simulator.SetBASICEnabled(false);
	AT_PORTABLE_TEST_ASSERT(context,simulator.GetVideoStandard()==kATVideoStandard_PAL && !simulator.IsBASICEnabled());
	AT_PORTABLE_TEST_ASSERT(context,simulator.GetScheduler()->GetTick64()==tick && simulator.TicksSinceColdReset()==resetTick);
	AT_PORTABLE_TEST_ASSERT(context,simulator.GetCPU().GetInsnPC()==pc && simulator.GetColdStartId()==coldStart);
	return true;
}
