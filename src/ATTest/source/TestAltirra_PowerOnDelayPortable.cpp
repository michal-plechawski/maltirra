#include <at/attest/portabletest.h>
#include <devicemanager.h>
#include "simulatorportablefixture.h"
#include "debuggerportablefixture.h"

namespace {
using ATSimulatorTest::Machine;

struct Snapshot {
	uint64 mTick;
	uint64 mTicksSinceColdReset;
	uint32 mColdStartId;
	uint16 mPC;
	uint8 mMemory;
	bool mbRunning;
	bool mbPaused;
};

Snapshot Capture(ATSimulator& sim) {
	return {
		sim.GetScheduler()->GetTick64(), sim.TicksSinceColdReset(), sim.GetColdStartId(),
		sim.GetCPU().GetInsnPC(), sim.DebugReadByte(0x7000), sim.IsRunning(), sim.IsPaused()
	};
}

bool SameSnapshot(const Snapshot& a, const Snapshot& b) {
	return a.mTick == b.mTick && a.mTicksSinceColdReset == b.mTicksSinceColdReset &&
		a.mColdStartId == b.mColdStartId && a.mPC == b.mPC && a.mMemory == b.mMemory &&
		a.mbRunning == b.mbRunning && a.mbPaused == b.mbPaused;
}

bool DelayThreshold(Machine& machine, uint32 frames) {
	machine.sim->SetPowerOnDelay(10);
	machine.sim->ColdReset();
	machine.sim->Resume();
	if (machine.sim->IsPowered())
		return false;

	if (!machine.Frames(frames) || machine.sim->IsPowered())
		return false;

	if (!machine.Frames(1))
		return false;

	return machine.sim->IsPowered();
}
}

bool ATTestAltirraPowerOnDelayAssignmentIsNonDestructive(ATPortableTestContext& context) {
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.BootReady());
	machine.sim->GetMemoryManager()->WriteByte(0x7000, 0xA5);
	const Snapshot initial = Capture(*machine.sim);
	for (int preset : {-1, 0, 10, 20, 30}) {
		machine.sim->SetPowerOnDelay(preset);
		AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetPowerOnDelay() == preset && SameSnapshot(initial, Capture(*machine.sim)));
	}
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->IsRunning() && !machine.sim->IsPaused());

	machine.sim->Pause();
	const Snapshot paused = Capture(*machine.sim);
	for (int preset : {0, 30, -1}) {
		machine.sim->SetPowerOnDelay(preset);
		AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetPowerOnDelay() == preset && SameSnapshot(paused, Capture(*machine.sim)));
	}
	return true;
}

bool ATTestAltirraPowerOnDelayPreservesDebuggerStop(ATPortableTestContext& context) {
	ATDebuggerTest::Fixture fixture;
	ATSimulator& sim = fixture.Sim();
	AT_PORTABLE_TEST_ASSERT(context, !sim.IsRunning() && !fixture.Debugger().IsRunning());
	const Snapshot stopped = Capture(sim);
	for (int preset : {0, 10, 20, 30, -1}) {
		sim.SetPowerOnDelay(preset);
		AT_PORTABLE_TEST_ASSERT(context, sim.GetPowerOnDelay() == preset && SameSnapshot(stopped, Capture(sim)));
	}
	AT_PORTABLE_TEST_ASSERT(context, !sim.IsRunning() && !fixture.Debugger().IsRunning());
	return true;
}

bool ATTestAltirraPowerOnDelayExactNTSCThreshold(ATPortableTestContext& context) {
	Machine machine;
	machine.Boot();
	AT_PORTABLE_TEST_ASSERT(context, !machine.sim->IsVideo50Hz());
	// One second at NTSC is 60 frame ends. Power is asserted on the following frame.
	AT_PORTABLE_TEST_ASSERT(context, DelayThreshold(machine, 60));
	return true;
}

bool ATTestAltirraPowerOnDelayExactPALThreshold(ATPortableTestContext& context) {
	Machine machine;
	machine.Boot(true);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->IsVideo50Hz());
	// One second at PAL is 50 frame ends. Power is asserted on the following frame.
	AT_PORTABLE_TEST_ASSERT(context, DelayThreshold(machine, 50));
	return true;
}

bool ATTestAltirraPowerOnDelayAutoNoneAndComputerOnlyReset(ATPortableTestContext& context) {
	Machine machine;
	machine.Boot();
	// Auto resolves to the maximum delay among attached devices; this fixture starts with an empty device manager.
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetDeviceManager()->GetDeviceCount() == 0);
	machine.sim->SetPowerOnDelay(-1);
	machine.sim->ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->IsPowered());
	AT_PORTABLE_TEST_ASSERT(context, machine.Frames(1) && machine.sim->IsPowered());

	machine.sim->SetPowerOnDelay(0);
	machine.sim->ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->IsPowered());

	machine.sim->SetPowerOnDelay(10);
	machine.sim->ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, !machine.sim->IsPowered());
	machine.sim->ColdResetComputerOnly();
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->IsPowered());
	return true;
}

bool ATTestAltirraPowerOnDelayChangeAppliesOnNextColdReset(ATPortableTestContext& context) {
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.BootReady());
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->IsPowered());
	const uint64 tick = machine.sim->GetScheduler()->GetTick64();
	const uint16 pc = machine.sim->GetCPU().GetInsnPC();
	const uint32 coldStart = machine.sim->GetColdStartId();
	machine.sim->SetPowerOnDelay(10);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->IsPowered() && machine.sim->GetScheduler()->GetTick64() == tick);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetCPU().GetInsnPC() == pc && machine.sim->GetColdStartId() == coldStart);

	machine.sim->ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, !machine.sim->IsPowered() && machine.sim->GetPowerOnDelay() == 10);
	machine.sim->Resume();
	AT_PORTABLE_TEST_ASSERT(context, machine.Frames(60) && !machine.sim->IsPowered());
	AT_PORTABLE_TEST_ASSERT(context, machine.Frames(1) && machine.sim->IsPowered());
	return true;
}
