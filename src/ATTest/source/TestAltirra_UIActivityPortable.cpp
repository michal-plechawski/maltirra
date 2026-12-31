#include <at/attest/portabletest.h>
#include "uiactivity.h"
#include "simulatorportablefixture.h"
#include "debuggerportablefixture.h"

namespace {
using ATSimulatorTest::Machine;

bool RunActivityFrames(Machine& machine, bool appActive, bool pauseWhenInactive, uint32 iterations) {
	for (uint32 i = 0; i < iterations; ++i) {
		if (ATUIShouldAdvanceEmulation(machine.sim->IsRunning(), appActive, pauseWhenInactive)) {
			if (!machine.Frames(1))
				return false;
		}
	}

	return true;
}

struct MachineState {
	uint64 mTick;
	uint16 mPC;
	uint32 mPresentedFrames;
	uint32 mColdStartId;
};

MachineState CaptureState(ATSimulatorTest::Machine& machine) {
	return {
		machine.sim->GetScheduler()->GetTick64(),
		machine.sim->GetCPU().GetInsnPC(),
		machine.sim->GetAntic().GetPresentedFrameCounter(),
		machine.sim->GetColdStartId()
	};
}

bool SameState(const MachineState& a, const MachineState& b) {
	return a.mTick == b.mTick && a.mPC == b.mPC && a.mPresentedFrames == b.mPresentedFrames && a.mColdStartId == b.mColdStartId;
}
}

bool ATTestAltirraUIActivityInactivePausesRealMachine(ATPortableTestContext& context) {
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.BootReady());
	const MachineState before = CaptureState(machine);
	AT_PORTABLE_TEST_ASSERT(context, RunActivityFrames(machine, false, true, 5));
	AT_PORTABLE_TEST_ASSERT(context, SameState(before, CaptureState(machine)));
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->IsRunning() && !machine.sim->IsPaused());
	return true;
}

bool ATTestAltirraUIActivityDisabledAllowsInactiveProgress(ATPortableTestContext& context) {
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.BootReady());
	const MachineState before = CaptureState(machine);
	AT_PORTABLE_TEST_ASSERT(context, RunActivityFrames(machine, false, false, 3));
	const MachineState after = CaptureState(machine);
	AT_PORTABLE_TEST_ASSERT(context, after.mTick > before.mTick);
	AT_PORTABLE_TEST_ASSERT(context, after.mPresentedFrames > before.mPresentedFrames && after.mColdStartId == before.mColdStartId);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->IsRunning() && !machine.sim->IsPaused());
	return true;
}

bool ATTestAltirraUIActivityTransitionsResumeWithoutReset(ATPortableTestContext& context) {
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.BootReady());
	const MachineState initial = CaptureState(machine);
	AT_PORTABLE_TEST_ASSERT(context, RunActivityFrames(machine, false, true, 4));
	AT_PORTABLE_TEST_ASSERT(context, SameState(initial, CaptureState(machine)));
	AT_PORTABLE_TEST_ASSERT(context, RunActivityFrames(machine, true, true, 2));
	const MachineState active = CaptureState(machine);
	AT_PORTABLE_TEST_ASSERT(context, active.mTick > initial.mTick && active.mColdStartId == initial.mColdStartId);
	AT_PORTABLE_TEST_ASSERT(context, RunActivityFrames(machine, false, true, 2));
	AT_PORTABLE_TEST_ASSERT(context, SameState(active, CaptureState(machine)));
	AT_PORTABLE_TEST_ASSERT(context, RunActivityFrames(machine, false, false, 2));
	const MachineState unpausedSetting = CaptureState(machine);
	AT_PORTABLE_TEST_ASSERT(context, unpausedSetting.mTick > active.mTick && unpausedSetting.mColdStartId == initial.mColdStartId);
	AT_PORTABLE_TEST_ASSERT(context, RunActivityFrames(machine, false, true, 2));
	AT_PORTABLE_TEST_ASSERT(context, SameState(unpausedSetting, CaptureState(machine)));
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->IsRunning() && !machine.sim->IsPaused());
	return true;
}

bool ATTestAltirraUIActivityPreservesManualAndDebuggerStops(ATPortableTestContext& context) {
	Machine paused;
	AT_PORTABLE_TEST_ASSERT(context, paused.BootReady());
	paused.sim->Pause();
	const MachineState manualPause = CaptureState(paused);
	AT_PORTABLE_TEST_ASSERT(context, !paused.sim->IsRunning() && paused.sim->IsPaused());
	AT_PORTABLE_TEST_ASSERT(context, RunActivityFrames(paused, false, false, 3) && RunActivityFrames(paused, true, false, 3));
	AT_PORTABLE_TEST_ASSERT(context, SameState(manualPause, CaptureState(paused)) && !paused.sim->IsRunning() && paused.sim->IsPaused());

	ATDebuggerTest::Fixture debugger;
	AT_PORTABLE_TEST_ASSERT(context, !debugger.Sim().IsRunning() && !debugger.Debugger().IsRunning());
	const uint64 debuggerTick = debugger.Sim().GetScheduler()->GetTick64();
	const uint16 debuggerPC = debugger.Sim().GetCPU().GetInsnPC();
	for (bool active : {false, true, false}) {
		for (unsigned i = 0; i < 3; ++i)
			if (ATUIShouldAdvanceEmulation(debugger.Sim().IsRunning(), active, false))
				debugger.Sim().Advance(false);
	}
	AT_PORTABLE_TEST_ASSERT(context, !debugger.Sim().IsRunning() && !debugger.Debugger().IsRunning());
	AT_PORTABLE_TEST_ASSERT(context, debugger.Sim().GetScheduler()->GetTick64() == debuggerTick && debugger.Sim().GetCPU().GetInsnPC() == debuggerPC);
	return true;
}
