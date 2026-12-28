#include <at/attest/portabletest.h>
#include <at/atcore/devicesnapshot.h>
#include <at/atcore/snapshot.h>
#include <vd2/system/Error.h>
#include <quickstate.h>
#include "simulatorportablefixture.h"

using ATSimulatorTest::Machine;

class ThrowingQuickStateFrontend final : public IATDeviceSnapshot {
public:
	void LoadState(const IATObjectState *, ATSnapshotContext&) override {}
	vdrefptr<IATObjectState> SaveState(ATSnapshotContext&) const override {
		throw MyError("Quick-state test snapshot failure");
	}
};

static bool EnterPrintExpression(ATPortableTestContext& context,Machine& machine) {
	for(uint8 key : {0x4a,0x68,0x4d,0x63,0x6d,0x21,0x1e,0x06,0x1e,0x0c}) {
		machine.sim->GetPokey().PushKey(key,false,false,true,false);
		AT_PORTABLE_TEST_ASSERT(context,machine.Frames(3));
	}
	AT_PORTABLE_TEST_ASSERT(context,machine.Frames(5));
	const auto screen=machine.Screen();
	const auto command=screen.find("PRINT 2+2");
	AT_PORTABLE_TEST_ASSERT(context,command!=std::string::npos);
	const auto result=screen.find('4',command+9);
	AT_PORTABLE_TEST_ASSERT(context,result!=std::string::npos&&result<command+100&&screen.find("Ready",result)!=std::string::npos);
	return true;
}

bool ATTestAltirraQuickStateEmptyAndClear(ATPortableTestContext& context) {
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context,machine.BootReady());
	ATQuickState state;
	AT_PORTABLE_TEST_ASSERT(context,!state.HasSnapshot()&&!state.Load(*machine.sim));
	machine.sim->DebugGlobalWriteByte(0x7000,0x5a);
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->DebugReadByte(0x7000)==0x5a);
	state.Save(*machine.sim);
	AT_PORTABLE_TEST_ASSERT(context,state.HasSnapshot());
	state.Clear();
	machine.sim->DebugGlobalWriteByte(0x7000,0x6b);
	const auto tick=machine.sim->GetScheduler()->GetTick64();
	const auto pc=machine.sim->GetCPU().GetPC();
	AT_PORTABLE_TEST_ASSERT(context,!state.HasSnapshot()&&!state.Load(*machine.sim));
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->DebugReadByte(0x7000)==0x6b&&machine.sim->GetCPU().GetPC()==pc&&machine.sim->GetScheduler()->GetTick64()==tick);
	return true;
}

bool ATTestAltirraQuickStateRestoreAndBasic(ATPortableTestContext& context) {
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context,machine.BootReady());
	ATQuickState state;
	machine.sim->DebugGlobalWriteByte(0x7000,0x37);
	const uint8 savedA=machine.sim->GetCPU().GetA();
	const uint8 savedX=machine.sim->GetCPU().GetX();
	state.Save(*machine.sim);
	const uint16 savedPC=machine.sim->GetCPU().GetPC();
	machine.sim->DebugGlobalWriteByte(0x7000,0xc8);
	AT_PORTABLE_TEST_ASSERT(context,machine.Frames(3));
	machine.sim->GetCPU().SetA(uint8(savedA^0xff));
	machine.sim->GetCPU().SetX(uint8(savedX^0xff));
	machine.sim->GetCPU().SetPC(0x2000);
	AT_PORTABLE_TEST_ASSERT(context,state.Load(*machine.sim));
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->DebugReadByte(0x7000)==0x37&&machine.sim->GetCPU().GetA()==savedA&&machine.sim->GetCPU().GetX()==savedX&&machine.sim->GetCPU().GetPC()==savedPC);
	AT_PORTABLE_TEST_ASSERT(context,machine.Ready()&&machine.sim->IsRunning());
	AT_PORTABLE_TEST_ASSERT(context,EnterPrintExpression(context,machine));
	return true;
}

bool ATTestAltirraQuickStateReplaceRepeatAndIsolation(ATPortableTestContext& context) {
	Machine first,second;
	AT_PORTABLE_TEST_ASSERT(context,first.BootReady()&&second.BootReady());
	ATQuickState firstState,secondState;
	first.sim->DebugGlobalWriteByte(0x7000,0x31);
	second.sim->DebugGlobalWriteByte(0x7000,0x72);
	firstState.Save(*first.sim);
	secondState.Save(*second.sim);
	first.sim->DebugGlobalWriteByte(0x7000,0x41);
	second.sim->DebugGlobalWriteByte(0x7000,0x82);
	AT_PORTABLE_TEST_ASSERT(context,firstState.Load(*first.sim)&&secondState.Load(*second.sim));
	AT_PORTABLE_TEST_ASSERT(context,first.sim->DebugReadByte(0x7000)==0x31&&second.sim->DebugReadByte(0x7000)==0x72);
	first.sim->DebugGlobalWriteByte(0x7000,0x51);
	AT_PORTABLE_TEST_ASSERT(context,firstState.Load(*first.sim)&&first.sim->DebugReadByte(0x7000)==0x31);
	first.sim->DebugGlobalWriteByte(0x7000,0x63);
	firstState.Save(*first.sim);
	first.sim->DebugGlobalWriteByte(0x7000,0x74);
	AT_PORTABLE_TEST_ASSERT(context,firstState.Load(*first.sim)&&first.sim->DebugReadByte(0x7000)==0x63);
	AT_PORTABLE_TEST_ASSERT(context,secondState.Load(*second.sim)&&second.sim->DebugReadByte(0x7000)==0x72);
	return true;
}

bool ATTestAltirraQuickStateSaveFailurePreservesSlot(ATPortableTestContext& context) {
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context,machine.BootReady());
	ATQuickState state;
	machine.sim->DebugGlobalWriteByte(0x7000,0x5a);
	state.Save(*machine.sim);
	machine.sim->DebugGlobalWriteByte(0x7000,0xa5);
	ThrowingQuickStateFrontend frontend;
	machine.sim->SetFrontEnd(&frontend);
	bool threw=false;
	try {
		state.Save(*machine.sim);
	} catch(const MyError&) {
		threw=true;
	}
	machine.sim->SetFrontEnd(nullptr);
	AT_PORTABLE_TEST_ASSERT(context,threw&&state.HasSnapshot());
	AT_PORTABLE_TEST_ASSERT(context,state.Load(*machine.sim)&&machine.sim->DebugReadByte(0x7000)==0x5a);
	return true;
}

bool ATTestAltirraQuickStatePreservesPauseState(ATPortableTestContext& context) {
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context,machine.BootReady());
	ATQuickState state;
	machine.sim->DebugGlobalWriteByte(0x7000,0x29);
	state.Save(*machine.sim);
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->IsRunning()&&!machine.sim->IsPaused());
	machine.sim->Pause();
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->IsPaused()&&state.Load(*machine.sim));
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->IsPaused()&&!machine.sim->IsRunning()&&machine.sim->DebugReadByte(0x7000)==0x29);
	machine.sim->Resume();
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->IsRunning()&&state.Load(*machine.sim));
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->IsRunning()&&!machine.sim->IsPaused());
	return true;
}
