// Portable regression tests for the MCS-48 core.

#include <array>
#include <algorithm>
#include <initializer_list>
#include <memory>
#include <utility>
#include <vector>

#include <at/attest/portabletest.h>
#include <at/atcpu/co8048.h>
#include <at/atcpu/execstate.h>
#include <at/atcpu/history.h>

namespace {
	struct TestCPU {
		TestCPU() {
			mROM0.fill(0x00); // NOP
			mROM1.fill(0x00);
			mCPU.SetProgramBanks(mROM0.data(), mROM1.data());
			mCPU.SetT0ReadHandler([] { return true; });
			mCPU.SetT1ReadHandler([] { return true; });
			mCPU.SetT1CountEnableHandler([this](bool enabled) { mCounterEnableEvents.push_back(enabled); });
			mCPU.ColdReset();
		}

		void Put(uint16 addr, std::initializer_list<uint8> code) {
			std::copy(code.begin(), code.end(), mROM0.begin() + addr);
		}

		void Run(uint32 cycles = 64) {
			mCPU.AddCycles((sint32)cycles);
			mCPU.Run();
		}

		ATCPUExecState State() const {
			ATCPUExecState state {};
			mCPU.GetExecState(state);
			return state;
		}

		void FallingEdges(uint32 count) {
			while (count--)
				mCPU.AssertHighToLowT1();
		}

		std::array<uint8, 2048> mROM0 {};
		std::array<uint8, 2048> mROM1 {};
		ATCoProc8048 mCPU;
		std::vector<bool> mCounterEnableEvents;
	};
}

bool ATTestCoProc8048State(ATPortableTestContext& context) {
	TestCPU f;
	ATCPUExecState input {};
	input.m8048.mPC = 0x0B65; // banked program address
	input.m8048.mA = 0xA7;
	input.m8048.mPSW = 0xDB; // bit 3 is the fixed-one PSW bit
	input.m8048.mbF1 = true;
	input.m8048.mbTF = true;
	input.m8048.mbIF = true;
	input.m8048.mbDBF = true;
	input.m8048.mP1 = 0x56;
	input.m8048.mP2 = 0xA9;
	for (uint32 bank = 0; bank < 2; ++bank)
		for (uint32 reg = 0; reg < 8; ++reg)
			input.m8048.mReg[bank][reg] = (uint8)(bank * 0x40 + reg * 3);

	std::vector<std::pair<uint8,uint8>> writes;
	f.mCPU.SetPortWriteHandler([&](uint8 port,uint8 v) { writes.emplace_back(port,v); });
	f.mCPU.SetExecState(input);
	const ATCPUExecState output = f.State();
	AT_PORTABLE_TEST_ASSERT(context, output.m8048.mPC == input.m8048.mPC);
	AT_PORTABLE_TEST_ASSERT(context, output.m8048.mA == input.m8048.mA && output.m8048.mPSW == input.m8048.mPSW);
	AT_PORTABLE_TEST_ASSERT(context, output.m8048.mbF1 == input.m8048.mbF1 && output.m8048.mbTF == input.m8048.mbTF && output.m8048.mbIF == input.m8048.mbIF);
	AT_PORTABLE_TEST_ASSERT(context, output.m8048.mbDBF==input.m8048.mbDBF);
	AT_PORTABLE_TEST_ASSERT(context, output.m8048.mP1 == input.m8048.mP1 && output.m8048.mP2 == input.m8048.mP2);
	for (uint32 bank = 0; bank < 2; ++bank)
		for (uint32 reg = 0; reg < 8; ++reg)
			AT_PORTABLE_TEST_ASSERT(context, output.m8048.mReg[bank][reg] == input.m8048.mReg[bank][reg]);
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetSP() == (input.m8048.mPSW & 7));
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetStepStackLevel() == (~(uint32)input.m8048.mPSW << 29));
	AT_PORTABLE_TEST_ASSERT(context, writes==(std::vector<std::pair<uint8,uint8>>{{0,0x56},{1,0xA9}}));
	f.mROM1[0x365]=0xF8; // MOV A,R0 must use the imported register bank.
	f.Run(1);
	AT_PORTABLE_TEST_ASSERT(context, f.State().m8048.mA==input.m8048.mReg[1][0]);
	return true;
}

bool ATTestCoProc8048RegisterBanks(ATPortableTestContext& context) {
	TestCPU f;
	f.Put(0x0000, {
		0xD5,             // SEL RB1
		0xB8, 0x5A,       // MOV R0,#5A
		0xC5,             // SEL RB0
		0xF8,             // MOV A,R0
		0xA8,             // MOV R0,A
		0xD5,             // SEL RB1
		0xF8,             // MOV A,R0
		0xA9,             // MOV R1,A
		0x04, 0x09        // JMP $ (8048 page-zero jump)
	});
	f.Run(20);
	const uint8 *ram = f.mCPU.GetInternalRAM();
	AT_PORTABLE_TEST_ASSERT(context, ram[0] == 0 && ram[1] == 0);
	AT_PORTABLE_TEST_ASSERT(context, ram[0x18] == 0x5A && ram[0x19] == 0x5A);
	AT_PORTABLE_TEST_ASSERT(context, f.State().m8048.mPSW & 0x10);
	return true;
}

bool ATTestCoProc8048CounterEdges(ATPortableTestContext& context) {
	TestCPU f;
	f.Put(0, { 0x45, 0x42, 0xA8, 0x04, 0x01 }); // STRT CNT; MOV A,T; MOV R0,A; loop
	f.Run(1);
	AT_PORTABLE_TEST_ASSERT(context, f.mCounterEnableEvents.size()==1 && f.mCounterEnableEvents.back());
	f.FallingEdges(7);
	f.Run(3);
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetInternalRAM()[0] == 7);
	AT_PORTABLE_TEST_ASSERT(context, f.State().m8048.mPC >= 2);
	return true;
}

bool ATTestCoProc8048CounterStop(ATPortableTestContext& context) {
	TestCPU f;
	f.Put(0, { 0x45, 0x65, 0x42, 0xA8, 0x04, 0x04 }); // start, stop, read T, save R0; loop
	f.Run(1);
	f.FallingEdges(5);
	f.Run(1);
	AT_PORTABLE_TEST_ASSERT(context, f.mCounterEnableEvents.size()==2);
	AT_PORTABLE_TEST_ASSERT(context, f.mCounterEnableEvents[f.mCounterEnableEvents.size() - 2]);
	AT_PORTABLE_TEST_ASSERT(context, !f.mCounterEnableEvents.back());
	f.FallingEdges(9);
	f.Run(3);
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetInternalRAM()[0] == 5);
	return true;
}

bool ATTestCoProc8048CounterResume(ATPortableTestContext& context) {
	TestCPU f;
	f.Put(0, { 0x45, 0x65, 0x45, 0x42, 0xA8, 0x04, 0x05 }); // start, stop, restart, read T; loop
	f.Run(1);
	f.FallingEdges(2);
	f.Run(1);
	f.FallingEdges(3); // stopped counter ignores these
	f.Run(1);
	f.FallingEdges(3);
	f.Run(3);
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetInternalRAM()[0] == 5);
	AT_PORTABLE_TEST_ASSERT(context, f.mCounterEnableEvents.size()==3);
	AT_PORTABLE_TEST_ASSERT(context, f.mCounterEnableEvents[f.mCounterEnableEvents.size() - 3]);
	AT_PORTABLE_TEST_ASSERT(context, !f.mCounterEnableEvents[f.mCounterEnableEvents.size() - 2]);
	AT_PORTABLE_TEST_ASSERT(context, f.mCounterEnableEvents.back());
	return true;
}

bool ATTestCoProc8048CounterIRQ(ATPortableTestContext& context) {
	TestCPU f;
	f.Put(0, {
		0x25,             // EN TCNTI
		0x05,             // EN I
		0x45,             // STRT CNT
		0x04, 0x20        // JMP 20h (main idle loop)
	});
	f.Put(7, { 0x23, 0x77, 0xA8, 0x93 }); // timer ISR: MOV A,#77; MOV R0,A; RETR
	f.Put(0x20, { 0x04, 0x20 }); // JMP $
	f.Run(5);
	f.FallingEdges(256);
	f.Run(8);
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetInternalRAM()[0] == 0x77);
	AT_PORTABLE_TEST_ASSERT(context, f.State().m8048.mPSW & 0x08);
	return true;
}

bool ATTestCoProc8048TimerSwitch(ATPortableTestContext& context) {
	TestCPU f;
	f.Put(0, { 0x45, 0x55 }); // STRT CNT; STRT T
	for (uint32 i = 0; i < 40; ++i)
		f.mROM0[2 + i] = 0x00;
	f.Put(42, { 0x42, 0xA8, 0x04, 0x2C }); // sample timer; loop
	f.Run(1);
	f.FallingEdges(4);
	f.Run(1);
	AT_PORTABLE_TEST_ASSERT(context, f.mCounterEnableEvents.size()==2);
	AT_PORTABLE_TEST_ASSERT(context, f.mCounterEnableEvents[0] && !f.mCounterEnableEvents[1]);
	f.FallingEdges(8); // timer mode must ignore external T1 edges
	f.Run(44);
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetInternalRAM()[0] == 5);
	return true;
}

bool ATTestCoProc8048Reset(ATPortableTestContext& context) {
	TestCPU f;
	f.Put(0, { 0x45, 0xB8, 0x5A, 0xA8, 0x04, 0x04 });
	f.Run(3);
	f.FallingEdges(3);
	f.mCPU.ColdReset();
	const ATCPUExecState state = f.State();
	AT_PORTABLE_TEST_ASSERT(context, state.m8048.mPC == 0 && state.m8048.mA == 0);
	AT_PORTABLE_TEST_ASSERT(context, state.m8048.mPSW == 0x08 && state.m8048.mP1 == 0xFF && state.m8048.mP2 == 0xFF);
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetInternalRAM()[0] == 0);
	AT_PORTABLE_TEST_ASSERT(context, f.mCounterEnableEvents.size()==2 && f.mCounterEnableEvents.back()==false);
	f.mCPU.WarmReset();
	AT_PORTABLE_TEST_ASSERT(context, f.mCounterEnableEvents.size()==2);
	TestCPU partial; partial.Put(0,{0x23,0x5A,0x04,2}); partial.Run(1);
	const uint32 before=partial.mCPU.GetTime(); partial.mCPU.ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, partial.mCPU.GetTime()==before);
	partial.Run(1);
	AT_PORTABLE_TEST_ASSERT(context, partial.State().m8048.mPC==0 && !partial.State().m8048.mA);
	partial.Run(1);
	AT_PORTABLE_TEST_ASSERT(context, partial.State().m8048.mPC==2 && partial.State().m8048.mA==0x5A);
	return true;
}

bool ATTestCoProc8048ROMWrap(ATPortableTestContext& context) {
	TestCPU f;
	f.mROM0[0x7FF] = 0x23; // MOV A,#imm, opcode at final byte of 2K ROM
	f.mROM0[0x000] = 0x5A; // operand wraps to byte zero
	f.mROM0[0x001] = 0xA8; // MOV R0,A
	auto history = std::make_unique<ATCPUHistoryEntry[]>(131072);
	f.mCPU.SetHistoryBuffer(history.get());
	ATCPUExecState state = f.State();
	state.m8048.mPC = 0x07FF;
	f.mCPU.SetExecState(state);
	f.Run(3);
	const ATCPUExecState after = f.State();
	AT_PORTABLE_TEST_ASSERT(context, after.m8048.mPC == 2 && after.m8048.mA == 0x5A);
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetInternalRAM()[0] == 0x5A);
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetHistoryCounter() >= 2);
	AT_PORTABLE_TEST_ASSERT(context, history[0].mPC == 0x07FF && history[0].mOpcode[0] == 0x23 && history[0].mOpcode[1] == 0x5A);
	f.mCPU.SetHistoryBuffer(nullptr);
	return true;
}

bool ATTestCoProc8048TimerPrescaler(ATPortableTestContext& context) {
	// The divider starts at STRT T, independently of the global cycle phase.
	for(uint32 phase=0;phase<32;++phase) {
		TestCPU f; f.Put(0,{0x23,7,0x62});
		f.mROM0[3+phase]=0x55;
		f.Put(34+phase,{0x42,0xA8,0x42,0xA9,0x04,uint8(38+phase)});
		f.Run(phase+4); f.Run(32);
		AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetInternalRAM()[0]==7);
		f.Run(2);
		AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetInternalRAM()[1]==8);
	}
	// Repeating STRT T clears the prescaler even if the timer is already running.
	TestCPU restart; restart.Put(0,{0x23,7,0x62,0x55}); restart.mROM0[24]=0x55;
	restart.Put(55,{0x42,0xA8,0x42,0xA9,0x04,59});
	restart.Run(25); restart.Run(32);
	AT_PORTABLE_TEST_ASSERT(context, restart.mCPU.GetInternalRAM()[0]==7);
	restart.Run(2);
	AT_PORTABLE_TEST_ASSERT(context, restart.mCPU.GetInternalRAM()[1]==8);

	// MOV T,A changes the byte without restarting the divider.
	TestCPU load; load.Put(0,{0x23,7,0x62,0x55}); load.Put(14,{0x23,42,0x62});
	load.Put(34,{0x42,0xA8,0x42,0xA9,0x04,38}); load.Run(36);
	AT_PORTABLE_TEST_ASSERT(context, load.mCPU.GetInternalRAM()[0]==42);
	load.Run(2);
	AT_PORTABLE_TEST_ASSERT(context, load.mCPU.GetInternalRAM()[1]==43);
	return true;
}

bool ATTestCoProc8048TimerIRQEnable(ATPortableTestContext& context) {
	TestCPU f; f.Put(0,{0x24,0});
	f.Put(0x100,{0x23,0xFF,0x62,0x55});
	f.Put(0x12C,{0x25,0x24,0x80}); // enable after a disabled overflow
	f.Put(0x180,{0x24,0x80});
	f.Put(7,{0xB9,0x77,0x35,0x93}); // record one interrupt, then disable it
	f.Run(100);
	AT_PORTABLE_TEST_ASSERT(context, !f.mCPU.GetInternalRAM()[1] && f.State().m8048.mbTF);
	f.Run(8192);
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetInternalRAM()[1]==0x77 && f.mCPU.GetSP()==0);
	return true;
}

bool ATTestCoProc8048ProgramBanks(ATPortableTestContext& context) {
	// SEL MB is independent of the current PC bank and must survive a debug
	// state restore even if another instruction has changed it in the meantime.
	for(unsigned bank=0;bank<2;++bank) for(bool selected:{false,true}) for(bool call:{false,true}) {
		TestCPU f; auto& rom=bank ? f.mROM1 : f.mROM0;
		rom[0x100]=selected ? 0xF5 : 0xE5; rom[0x101]=call ? 0x14 : 0x04; rom[0x102]=0x20;
		rom[0x300]=selected ? 0xE5 : 0xF5;
		f.mROM0[0x20]=f.mROM1[0x20]=0x83;
		auto state=f.State(); state.m8048.mPC=uint16(bank*0x800+0x100); f.mCPU.SetExecState(state); f.Run(1);
		const auto saved=f.State(); state=saved; state.m8048.mPC=uint16(bank*0x800+0x300); f.mCPU.SetExecState(state); f.Run(1);
		f.mCPU.SetExecState(saved); f.Run(2);
		AT_PORTABLE_TEST_ASSERT(context, f.State().m8048.mPC==(selected ? 0x820 : 0x20));
		if(call) { f.Run(2); AT_PORTABLE_TEST_ASSERT(context, f.State().m8048.mPC==bank*0x800+0x103 && f.mCPU.GetSP()==0); }
	}
	return true;
}

bool ATTestCoProc8048IRQBanks(ATPortableTestContext& context) {
	for(bool timer:{false,true}) {
		TestCPU f; const uint8 main[]={0xF5,0x05,0x25,0x45,0x24,0x04};
		std::copy(std::begin(main),std::end(main),f.mROM1.begin()+0x100);
		f.Put(timer ? 7 : 3,{0x44,0}); // JMP 0200 must stay in bank zero during IRQ.
		f.Put(0x200,{0xB8,0x5A,0x93});
		f.mROM1[0x200]=0xB8; f.mROM1[0x201]=0xA5; f.mROM1[0x202]=0x93;
		auto state=f.State(); state.m8048.mPC=0x900; f.mCPU.SetExecState(state); f.Run(4);
		if(timer) f.FallingEdges(256); else f.mCPU.AssertIrq();
		f.Run(2);
		AT_PORTABLE_TEST_ASSERT(context, f.State().m8048.mPC==0x200 && f.mCPU.GetSP()==1);
		f.mCPU.NegateIrq(); f.Run(4);
		AT_PORTABLE_TEST_ASSERT(context, f.State().m8048.mPC==0x904 && f.mCPU.GetSP()==0 && f.mCPU.GetInternalRAM()[0]==0x5A);
	}
	return true;
}

bool ATTestCoProc8048IRQStatus(ATPortableTestContext& context) {
	for(unsigned flags=0;flags<256;flags+=16) {
		TestCPU f; f.Put(0x100,{0xF8});
		f.Put(3,{0x23,uint8((flags^0xF0)|9),0xD7,0x93}); // invert upper PSW in ISR
		auto state=f.State(); state.m8048.mPC=0x100; state.m8048.mPSW=uint8(flags|8); state.m8048.mbIF=true;
		state.m8048.mReg[0][0]=0x26; state.m8048.mReg[1][0]=0x73; f.mCPU.SetExecState(state);
		f.mCPU.AssertIrq(); f.Run(2); f.mCPU.NegateIrq(); f.Run(3);
		AT_PORTABLE_TEST_ASSERT(context, f.State().m8048.mPC==0x100 && f.State().m8048.mPSW==(flags|8));
		f.Run(1);
		AT_PORTABLE_TEST_ASSERT(context, f.State().m8048.mA==(flags&0x10 ? 0x73 : 0x26));
	}
	return true;
}
