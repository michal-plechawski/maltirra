#include <array>
#include <memory>
#include <vector>
#include <at/attest/portabletest.h>
#include <at/atcore/propertyset.h>
#include <at/atcore/devicecart.h>
#include <at/atcpu/execstate.h>
#include <at/atcore/scheduler.h>
#include "veronica.h"
#include "cartridgeport.h"
#include "memorymanager.h"
#include "devicemanager.h"
#include "simulatorportablefixture.h"
#include "debuggerportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefVeronica;

namespace {
struct VeronicaPortableFixture {
	VeronicaPortableFixture() {
		mScheduler.SetRate(VDFraction(17897725, 10));
		mSlowScheduler.SetRate(VDFraction(17897725, 10));
		mMemory.Init();
		mRAM.fill(0xEA);
		mpRAM = mMemory.CreateLayer(kATMemoryPri_BaseRAM, mRAM.data(), 0, 0x100, false);
		mMemory.EnableLayer(mpRAM, true);
		mDevice.InitMemMap(&mMemory);
		mDevice.InitScheduling(&mScheduler, &mSlowScheduler);
		mDevice.InitCartridge(&mPort);
		mDevice.Init();
		mDevice.ColdReset();
	}
	~VeronicaPortableFixture() {
		mDevice.Shutdown();
		mMemory.DeleteLayer(mpRAM);
	}
	uint8 MainRead(uint16 address) { return mMemory.ReadByte(address); }
	void MainWrite(uint16 address, uint8 value) { mMemory.WriteByte(address, value); }
	uint8 CPURead(uint16 address) { return mDevice.ReadByte(address); }
	void CPUWrite(uint16 address, uint8 value) { mDevice.WriteByte(address, value); }
	void Tick(uint32 count) {
		while (count--)
			ATSCHEDULER_ADVANCE(&mScheduler);
	}
	ATCPUExecState State() { ATCPUExecState state {}; mDevice.GetExecState(state); return state; }
	void Start(std::initializer_list<uint8> code) {
		CPUWrite(0xFFFC,0); CPUWrite(0xFFFD,0x80);
		mDevice.WriteMemory(0x8000,code.begin(),uint32(code.size()));
		MainWrite(0xD5C0,0xCD);
	}
	void Run(uint32 ticks) { Tick(ticks); mDevice.StepUpdate(); }

	std::array<uint8, 65536> mRAM {};
	ATScheduler mScheduler;
	ATScheduler mSlowScheduler;
	ATMemoryManager mMemory;
	ATCartridgePort mPort;
	ATVeronicaEmulator mDevice;
	ATMemoryLayer *mpRAM = nullptr;
};
}

bool ATTestVeronicaPortableInterfaces(ATPortableTestContext& context) {
	auto storage=std::make_unique<VeronicaPortableFixture>(); auto& f=*storage;
	ATDeviceInfo info {};
	f.mDevice.GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef == &g_ATDeviceDefVeronica);
	for (uint32 iid : { uint32(IATDeviceMemMap::kTypeID), uint32(IATDeviceScheduling::kTypeID),
		uint32(IATDeviceDebugTarget::kTypeID), uint32(IATDeviceCartridge::kTypeID),
		uint32(IATDebugTargetBreakpoints::kTypeID), uint32(IATDebugTargetHistory::kTypeID),
		uint32(IATDebugTargetExecutionControl::kTypeID) })
		AT_PORTABLE_TEST_ASSERT(context, f.mDevice.AsInterface(iid));
	AT_PORTABLE_TEST_ASSERT(context, !f.mDevice.AsInterface(0x12345678));
	return true;
}

bool ATTestVeronicaPortableMappedRange(ATPortableTestContext& context) {
	auto storage=std::make_unique<VeronicaPortableFixture>(); auto& f=*storage;
	uint32 lo = 0, hi = 0;
	AT_PORTABLE_TEST_ASSERT(context, f.mDevice.GetMappedRange(0, lo, hi) && lo == 0xD5C0 && hi == 0xD5C1);
	AT_PORTABLE_TEST_ASSERT(context, !f.mDevice.GetMappedRange(1, lo, hi));
	return true;
}

bool ATTestVeronicaPortableColdReset(ATPortableTestContext& context) {
	auto storage=std::make_unique<VeronicaPortableFixture>(); auto& f=*storage;
	ATCPUExecState state {};
	f.mDevice.GetExecState(state);
	AT_PORTABLE_TEST_ASSERT(context, state.m6502.mPC == 0);
	AT_PORTABLE_TEST_ASSERT(context, f.CPURead(0x0200) == 0x3F);
	f.CPUWrite(0x0200, 0xA6);
	AT_PORTABLE_TEST_ASSERT(context, f.CPURead(0x0200) == 0xBF);
	f.mDevice.ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, f.CPURead(0x0200) == 0x3F);
	return true;
}

bool ATTestVeronicaPortableWindowBanking(ATPortableTestContext& context) {
	auto storage=std::make_unique<VeronicaPortableFixture>(); auto& f=*storage;
	f.mDevice.SetCartEnables(true, true, true);
	AT_PORTABLE_TEST_ASSERT(context, f.MainRead(0x8000) == 0xEA);
	f.MainWrite(0xD5C0, 0xF1);
	f.MainWrite(0x8000, 0xA6);
	AT_PORTABLE_TEST_ASSERT(context, f.MainRead(0x8000) == 0xA6);
	f.MainWrite(0xD5C0, 0xF9);
	AT_PORTABLE_TEST_ASSERT(context, f.MainRead(0x8000) == 0x00);
	f.MainWrite(0x8000, 0x37);
	f.MainWrite(0xD5C0, 0xF1);
	AT_PORTABLE_TEST_ASSERT(context, f.MainRead(0x8000) == 0xA6);
	f.MainWrite(0xD5C0, 0xC1);
	AT_PORTABLE_TEST_ASSERT(context, f.MainRead(0x8000) == 0xEA);
	return true;
}

bool ATTestVeronicaPortableCoProcessorExecution(ATPortableTestContext& context) {
	auto storage=std::make_unique<VeronicaPortableFixture>(); auto& f=*storage;
	// 65C816 reset vector -> LDA #$5A; STA $0010; loop at $8005.
	f.mDevice.SetCartEnables(true, true, true);
	f.mDevice.ColdReset();
	f.CPUWrite(0xFFFC, 0x00);
	f.CPUWrite(0xFFFD, 0x80);
	const uint8 program[] = { 0xA9, 0x5A, 0x8D, 0x10, 0x00, 0x4C, 0x05, 0x80 };
	f.mDevice.WriteMemory(0x8000, program, sizeof program);
	f.MainWrite(0xD5C0, 0xCD);
	f.Tick(200);
	f.mDevice.RunUntilSynced();
	AT_PORTABLE_TEST_ASSERT(context, f.CPURead(0x0010) == 0x5A);
	ATCPUExecState state {};
	f.mDevice.GetExecState(state);
	AT_PORTABLE_TEST_ASSERT(context, state.m6502.mPC >= 0x8005 && state.m6502.mPC <= 0x8007);
	return true;
}

bool ATTestVeronicaPortableHistory(ATPortableTestContext& context) {
	auto storage=std::make_unique<VeronicaPortableFixture>(); auto& f=*storage;
	AT_PORTABLE_TEST_ASSERT(context, !f.mDevice.GetHistoryEnabled());
	f.mDevice.SetHistoryEnabled(true);
	AT_PORTABLE_TEST_ASSERT(context, f.mDevice.GetHistoryEnabled());
	const auto range = f.mDevice.GetHistoryRange();
	AT_PORTABLE_TEST_ASSERT(context, range.second - range.first == 131072);
	const ATCPUHistoryEntry *entries[2] {};
	AT_PORTABLE_TEST_ASSERT(context, f.mDevice.ExtractHistory(entries, range.first, 2) == 2 && entries[0] && entries[1]);
	f.mDevice.SetHistoryEnabled(false);
	AT_PORTABLE_TEST_ASSERT(context, !f.mDevice.GetHistoryEnabled());
	return true;
}

bool ATTestVeronicaPortableRegisterMirrors(ATPortableTestContext& context) {
	auto storage=std::make_unique<VeronicaPortableFixture>(); auto& f=*storage;
	for(unsigned reg=0;reg<16;++reg) AT_PORTABLE_TEST_ASSERT(context,f.CPURead(uint16(0x200+reg))==0x3F);
	f.MainWrite(0xD5C0,0x4C);
	AT_PORTABLE_TEST_ASSERT(context,f.MainRead(0xD5C0)==0x4C);
	for(unsigned reg=0;reg<16;++reg) AT_PORTABLE_TEST_ASSERT(context,f.CPURead(uint16(0x200+reg))==0xBF);
	f.CPUWrite(0x208,0x3F);
	AT_PORTABLE_TEST_ASSERT(context,f.MainRead(0xD5C0)==0xCC);
	f.CPUWrite(0x20F,0x60);
	for(unsigned reg=0;reg<16;++reg) AT_PORTABLE_TEST_ASSERT(context,f.CPURead(uint16(0x200+reg))==0x7F);
	f.MainWrite(0xD5C1,0xA6);
	AT_PORTABLE_TEST_ASSERT(context,f.MainRead(0xD5C1)==0xA6 && f.mRAM[0xD5C1]==0xA6);
	f.mDevice.SetCartEnables(true,true,false);
	f.MainWrite(0xD5C0,0x5A);
	AT_PORTABLE_TEST_ASSERT(context,f.MainRead(0xD5C0)==0x5A && f.mRAM[0xD5C0]==0x5A);
	f.mDevice.SetCartEnables(true,true,true);
	AT_PORTABLE_TEST_ASSERT(context,f.MainRead(0xD5C0)==0xCC);
	return true;
}

bool ATTestVeronicaPortableAllMainBanksAndGating(ATPortableTestContext& context) {
	auto storage=std::make_unique<VeronicaPortableFixture>(); auto& f=*storage;
	const uint8 controls[] {0xF0,0xF8,0xF2,0xFA};
	for(unsigned i=0;i<4;++i) {
		f.MainWrite(0xD5C0,controls[i]); f.MainWrite(0x8000,uint8(0x20+i)); f.MainWrite(0xA000,uint8(0x30+i));
	}
	for(unsigned i=0;i<4;++i) {
		f.MainWrite(0xD5C0,controls[i]);
		AT_PORTABLE_TEST_ASSERT(context,f.MainRead(0x8000)==0x20+i && f.MainRead(0xA000)==0x30+i);
	}
	f.mDevice.SetCartEnables(false,false,true); f.MainWrite(0x8000,0x5A); f.MainWrite(0xA000,0x6B);
	AT_PORTABLE_TEST_ASSERT(context,f.MainRead(0x8000)==0x5A && f.MainRead(0xA000)==0x6B && f.mRAM[0x8000]==0x5A && f.mRAM[0xA000]==0x6B);
	f.mDevice.SetCartEnables(true,true,true);
	AT_PORTABLE_TEST_ASSERT(context,f.MainRead(0x8000)==0x23 && f.MainRead(0xA000)==0x33);
	return true;
}

bool ATTestVeronicaPortableCoProcessorWindows(ATPortableTestContext& context) {
	auto storage=std::make_unique<VeronicaPortableFixture>(); auto& f=*storage;
	f.MainWrite(0xD5C0,0xF0); f.CPUWrite(0xC000,0xA6);
	f.CPUWrite(0x200,0x1F); f.CPUWrite(0xC000,0x37);
	f.MainWrite(0xD5C0,0xF2);
	AT_PORTABLE_TEST_ASSERT(context,f.MainRead(0x8000)==0x37 && f.CPURead(0xC000)==0);
	f.CPUWrite(0xC000,0x5B); f.MainWrite(0xD5C0,0xF0);
	AT_PORTABLE_TEST_ASSERT(context,f.MainRead(0x8000)==0x5B && f.CPURead(0xC000)==0x37);
	f.CPUWrite(0x200,0x5F);
	AT_PORTABLE_TEST_ASSERT(context,f.CPURead(0x4000)==0x37 && f.CPURead(0xC000)==0);
	f.CPUWrite(0xC000,0xE5); f.CPUWrite(0x200,0x1F);
	AT_PORTABLE_TEST_ASSERT(context,f.CPURead(0xC000)==0x37 && f.CPURead(0x4000)==0);
	f.CPUWrite(0x200,0x5F);
	AT_PORTABLE_TEST_ASSERT(context,f.CPURead(0xC000)==0xE5);
	return true;
}

bool ATTestVeronicaPortableMemoryBoundsAndHandlers(ATPortableTestContext& context) {
	auto storage=std::make_unique<VeronicaPortableFixture>(); auto& f=*storage;
	const uint8 bytes[] {0xA6,0x37,0x5A,0x6B};
	f.mDevice.WriteMemory(0xFFFE,bytes,4); std::array<uint8,4> read {};
	f.mDevice.DebugReadMemory(0xFFFE,read.data(),4);
	AT_PORTABLE_TEST_ASSERT(context,(read==std::array<uint8,4>{0xA6,0x37,0,0}));
	f.mDevice.WriteMemory(0x1FF,bytes,4);
	AT_PORTABLE_TEST_ASSERT(context,f.CPURead(0x1FF)==0xA6 && f.CPURead(0x200)==0x7F && f.CPURead(0x20F)==0x7F);
	read.fill(0xCC); f.mDevice.ReadMemory(0x10000,read.data(),4);
	AT_PORTABLE_TEST_ASSERT(context,(read==std::array<uint8,4>{} && f.mDevice.DebugReadByte(0x10000)==0));
	return true;
}

bool ATTestVeronicaPortableHistoryExecution(ATPortableTestContext& context) {
	auto storage=std::make_unique<VeronicaPortableFixture>(); auto& f=*storage; f.mDevice.SetHistoryEnabled(true);
	const uint32 start=f.mScheduler.GetTick();
	f.Start({0xEA,0xA9,0xA6,0x8D,0x10,0x00,0x4C,0x06,0x80});
	f.Tick(10); AT_PORTABLE_TEST_ASSERT(context,f.mDevice.GetTimeSkew()==-10); f.mDevice.StepUpdate();
	const auto range=f.mDevice.GetHistoryRange();
	AT_PORTABLE_TEST_ASSERT(context,range.second>3 && f.CPURead(0x10)==0xA6 && f.mDevice.GetTimeSkew()==0);
	const ATCPUHistoryEntry *entries[2] {};
	AT_PORTABLE_TEST_ASSERT(context,f.mDevice.ExtractHistory(entries,0,2)==2 && entries[0]->mPC==0x8001 && entries[0]->mOpcode[0]==0xA9 && entries[0]->mOpcode[1]==0xA6 && entries[1]->mPC==0x8003);
	AT_PORTABLE_TEST_ASSERT(context,f.mDevice.ConvertRawTimestamp(entries[0]->mCycle)-start<=10 && f.mDevice.GetTimestampFrequency()==f.mScheduler.GetRate().asDouble()*8);
	f.mDevice.SetHistoryEnabled(false);
	AT_PORTABLE_TEST_ASSERT(context,f.mDevice.ExtractHistory(entries,0,2)==0);
	return true;
}

bool ATTestVeronicaPortableBreakpoints(ATPortableTestContext& context) {
	auto storage=std::make_unique<VeronicaPortableFixture>(); auto& f=*storage;
	struct Observer final : IATCPUBreakpointHandler {
		unsigned hits=0; uint32 address=0;
		bool CheckBreakpoint(uint32 pc) override { ++hits; address=pc; return true; }
	} observer;
	auto& bp=*static_cast<IATDebugTargetBreakpoints *>(f.mDevice.AsInterface(IATDebugTargetBreakpoints::kTypeID));
	bp.SetBreakpointHandler(&observer); bp.SetBreakpoint(0x8002);
	f.Start({0xA9,0x5A,0x8D,0x10,0,0x4C,0x05,0x80}); f.Run(10);
	AT_PORTABLE_TEST_ASSERT(context,observer.hits==1 && observer.address==0x8002 && f.State().m6502.mPC==0x8002 && f.CPURead(0x10)==0);
	bp.ClearAllBreakpoints(); f.Run(1);
	AT_PORTABLE_TEST_ASSERT(context,observer.hits==1 && f.CPURead(0x10)==0x5A);
	bp.SetBreakpointHandler(nullptr);
	return true;
}

bool ATTestVeronicaPortableStepIntoOverOut(ATPortableTestContext& context) {
	auto storage=std::make_unique<VeronicaPortableFixture>(); auto& f=*storage; std::vector<bool> done;
	AT_PORTABLE_TEST_ASSERT(context,!f.mDevice.StepInto([&](bool ok) { done.push_back(ok); }));
	f.Start({0xA9,0x5A,0x8D,0x10,0,0x20,0x00,0x81,0x4C,0x08,0x80});
	const uint8 subroutine[] {0xEE,0x10,0,0x60}; f.mDevice.WriteMemory(0x8100,subroutine,4);
	auto callback=[&](bool ok) { done.push_back(ok); };
	auto finish=[&] { for(unsigned i=0;i<20 && done.empty();++i) f.Run(1); };
	AT_PORTABLE_TEST_ASSERT(context,f.mDevice.StepInto(callback)); finish();
	AT_PORTABLE_TEST_ASSERT(context,done==std::vector<bool>{true} && f.State().m6502.mPC==0x8002 && f.CPURead(0x10)==0);
	done.clear(); AT_PORTABLE_TEST_ASSERT(context,f.mDevice.StepOver(callback)); finish();
	AT_PORTABLE_TEST_ASSERT(context,done==std::vector<bool>{true} && f.State().m6502.mPC==0x8005 && f.CPURead(0x10)==0x5A);
	done.clear(); AT_PORTABLE_TEST_ASSERT(context,f.mDevice.StepInto(callback)); finish();
	AT_PORTABLE_TEST_ASSERT(context,done==std::vector<bool>{true} && f.State().m6502.mPC==0x8100);
	done.clear(); AT_PORTABLE_TEST_ASSERT(context,f.mDevice.StepOut(callback)); finish();
	AT_PORTABLE_TEST_ASSERT(context,done==std::vector<bool>{true} && f.State().m6502.mPC==0x8008 && f.CPURead(0x10)==0x5B);
	return true;
}

bool ATTestVeronicaPortableStepOverCall(ATPortableTestContext& context) {
	auto storage=std::make_unique<VeronicaPortableFixture>(); auto& f=*storage; std::vector<bool> done;
	f.Start({0x20,0x00,0x81,0x4C,0x03,0x80});
	const uint8 subroutine[] {0xEE,0x10,0,0x60}; f.mDevice.WriteMemory(0x8100,subroutine,4);
	AT_PORTABLE_TEST_ASSERT(context,f.mDevice.StepOver([&](bool ok) { done.push_back(ok); }));
	for(unsigned i=0;i<20 && done.empty();++i) f.Run(1);
	AT_PORTABLE_TEST_ASSERT(context,done==std::vector<bool>{true} && f.State().m6502.mPC==0x8003 && f.CPURead(0x10)==1);
	return true;
}

bool ATTestVeronicaPortableStepCancellation(ATPortableTestContext& context) {
	auto storage=std::make_unique<VeronicaPortableFixture>(); auto& f=*storage; std::vector<bool> done;
	f.Start({0xEA,0x4C,0,0x80});
	AT_PORTABLE_TEST_ASSERT(context,f.mDevice.StepInto([&](bool ok) { done.push_back(ok); }));
	f.mDevice.Break();
	AT_PORTABLE_TEST_ASSERT(context,done==std::vector<bool>{false});
	f.Run(10);
	AT_PORTABLE_TEST_ASSERT(context,done.size()==1);
	return true;
}

bool ATTestVeronicaPortableFullMachine(ATPortableTestContext& context) {
	auto machine=std::make_unique<ATSimulatorTest::Machine>();
	AT_PORTABLE_TEST_ASSERT(context,machine->BootReady());
	auto& sim=*machine->sim; sim.Suspend();
	const uint8 original=sim.DebugReadByte(0x8010);
	auto *device=static_cast<ATVeronicaEmulator *>(sim.GetDeviceManager()->AddDevice(&g_ATDeviceDefVeronica,{}));
	const uint8 coprocessor[] {0xA9,0x1F,0x8D,0x00,0x02,0xA9,0x5A,0x8D,0x10,0xC0,0xA9,0x9F,0x8D,0x00,0x02,0x4C,0x0F,0x80};
	device->WriteByte(0xFFFC,0); device->WriteByte(0xFFFD,0x80); device->WriteMemory(0x8000,coprocessor,sizeof coprocessor);
	// Start the coprocessor, wait for its shared semaphore, then take its bank.
	const uint8 main[] {0x78,0xA9,0xF1,0x8D,0xC0,0xD5,0xAD,0xC0,0xD5,0x30,0xFB,0xA9,0xF3,0x8D,0xC0,0xD5,0xAD,0x10,0x80,0x8D,0x00,0x70,0x4C,0x16,0x20};
	for(size_t i=0;i<sizeof main;++i) sim.DebugGlobalWriteByte(0x2000+uint32(i),main[i]);
	sim.DebugGlobalWriteByte(0xD40E,0); sim.GetCPU().WarmReset(); sim.GetCPU().SetP(0x24); sim.GetCPU().SetS(0xFD); sim.GetCPU().SetPC(0x2000);
	sim.DebugGlobalWriteByte(0x7000,0); sim.Resume();
	for(unsigned i=0;i<30 && sim.DebugReadByte(0x7000)!=0x5A;++i) AT_PORTABLE_TEST_ASSERT(context,machine->Frames(1));
	sim.Suspend();
	AT_PORTABLE_TEST_ASSERT(context,sim.DebugReadByte(0x7000)==0x5A && sim.DebugReadByte(0x8010)==0x5A);
	sim.GetDeviceManager()->RemoveDevice(device);
	AT_PORTABLE_TEST_ASSERT(context,sim.DebugReadByte(0x8010)==original);
	return true;
}

bool ATTestVeronicaPortableDebuggerSession(ATPortableTestContext& context) {
	auto f=std::make_unique<ATDebuggerTest::Fixture>(); f->Program({0x4C,0,0x20}); f->Write(0x7000,0xEE); f->Write(0x7001,0xEE);
	auto& manager=*f->Sim().GetDeviceManager();
	auto *device=static_cast<ATVeronicaEmulator *>(manager.AddDevice(&g_ATDeviceDefVeronica,{}));
	const uint8 code[] {0xA9,0x5A,0x8D,0x00,0x70,0x4C,0x05,0x80};
	device->WriteByte(0xFFFC,0); device->WriteByte(0xFFFD,0x80); device->WriteMemory(0x8000,code,sizeof code);
	f->Write(0xD5C0,0xCD);
	vdfastvector<IATDebugTarget *> targets; f->Debugger().GetTargetList(targets);
	AT_PORTABLE_TEST_ASSERT(context,targets.size()==2 && targets[1]==device->GetDebugTarget(0) && f->Debugger().SetTarget(1));
	AT_PORTABLE_TEST_ASSERT(context,f->Exec("bp $8002") && f->Exec("g") && f->UntilStopped());
	ATCPUExecState state {}; device->GetExecState(state);
	AT_PORTABLE_TEST_ASSERT(context,f->Debugger().GetPC()==0x8002 && state.m6502.mA==0x5A && device->ReadByte(0x7000)==0 && f->Read(0x7000)==0xEE);
	AT_PORTABLE_TEST_ASSERT(context,f->Exec("r a $A6") && f->Exec("t") && f->UntilStopped());
	AT_PORTABLE_TEST_ASSERT(context,f->Debugger().GetPC()==0x8005 && device->ReadByte(0x7000)==0xA6 && f->Read(0x7000)==0xEE);
	AT_PORTABLE_TEST_ASSERT(context,f->Exec("e $7001 $37") && device->ReadByte(0x7001)==0x37 && f->Read(0x7001)==0xEE);
	device->GetExecState(state); state.m6502.mbEmulationFlag=false; state.m6502.mP=0x30; state.m6502.mSH=0x12; device->SetExecState(state);
	AT_PORTABLE_TEST_ASSERT(context,f->Exec("r")); device->GetExecState(state);
	AT_PORTABLE_TEST_ASSERT(context,state.m6502.mSH==0x12 && !state.m6502.mbEmulationFlag && f->Debugger().AddWatch(0x7000,1)==0);
	manager.RemoveDevice(device); targets.clear(); f->Debugger().GetTargetList(targets); ATDebuggerWatchInfo watch {};
	AT_PORTABLE_TEST_ASSERT(context,targets.size()==1 && f->Debugger().GetTargetIndex()==0 && f->Debugger().GetFrameExtPC()==f->Debugger().GetExtPC() && !f->Debugger().GetWatchInfo(0,watch));
	return true;
}

bool ATTestVeronicaPortableShutdownReinitialize(ATPortableTestContext& context) {
	auto storage=std::make_unique<VeronicaPortableFixture>(); auto& f=*storage;
	f.mDevice.Shutdown();
	f.mDevice.Shutdown();
	f.mDevice.InitMemMap(&f.mMemory);
	f.mDevice.InitScheduling(&f.mScheduler, &f.mSlowScheduler);
	f.mDevice.InitCartridge(&f.mPort);
	f.mDevice.Init();
	f.mDevice.ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, f.mDevice.GetDebugTarget(0) == &f.mDevice);
	f.mDevice.SetCartEnables(true, true, true);
	f.MainWrite(0xD5C0, 0xF1);
	f.MainWrite(0x8000, 0xA6);
	AT_PORTABLE_TEST_ASSERT(context, f.MainRead(0x8000) == 0xA6);
	return true;
}
