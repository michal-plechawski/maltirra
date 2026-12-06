// Portable tests for the MCS-51 core used by the full Atari 1025 emulation.

#include <array>
#include <algorithm>
#include <vector>

#include <at/attest/portabletest.h>
#include <at/atcpu/co8051.h>
#include <at/atcpu/execstate.h>

namespace {
	struct TestCPU {
		TestCPU() {
			mROM.fill(0x00);
			mCPU.SetProgramROM(mROM.data());
			mCPU.ColdReset();
		}

		void Put(uint16 addr, std::initializer_list<uint8> code) {
			std::copy(code.begin(), code.end(), mROM.begin() + addr);
		}

		void Run(uint32 cycles = 128) {
			mCPU.AddCycles((sint32)cycles);
			mCPU.Run();
		}

		ATCPUExecState State() const {
			ATCPUExecState state {};
			mCPU.GetExecState(state);
			return state;
		}

		std::array<uint8, 65540> mROM {};
		ATCoProc8051 mCPU;
	};
}

bool ATTestCoProc8051Reset(ATPortableTestContext& context) {
	TestCPU f;
	f.Put(0x0000, { 0x02, 0x01, 0x00 }); // LJMP main
	f.Put(0x0100, {
		0x75, 0xA8, 0x90,       // MOV IE,#EA|ES
		0x75, 0x98, 0x10,       // MOV SCON,#REN
		0x90, 0x12, 0x34,       // MOV DPTR,#1234
		0x75, 0xF0, 0x56,       // MOV B,#56
		0x75, 0x81, 0x40,       // MOV SP,#40
		0x80, 0xFE              // SJMP $
	});
	f.Run(64);
	AT_PORTABLE_TEST_ASSERT(context, f.State().m8051.mDPTR == 0x1234 && f.State().m8051.mSP == 0x40 && f.State().m8051.mB == 0x56);
	f.mCPU.ReceiveSerialByte(0xA5);

	f.mROM.fill(0x00);
	f.Put(0x0000, { 0x02, 0x01, 0x00 }); // LJMP diagnostic main
	f.Put(0x0100, {
		0xE5, 0xA8, 0xF5, 0x40, // save IE
		0xE5, 0x98, 0xF5, 0x41, // save SCON
		0xE5, 0x82, 0xF5, 0x42, // save DPL
		0xE5, 0x83, 0xF5, 0x43, // save DPH
		0xE5, 0xF0, 0xF5, 0x44, // save B
		0xE5, 0x81, 0xF5, 0x45, // save SP
		0xE5, 0xD0, 0xF5, 0x46, // save PSW
		0x75, 0xA8, 0x90,       // enable serial interrupt to catch stale pending source
		0x80, 0xFE
	});
	f.Put(0x0023, { 0x75, 0x47, 0x01, 0x32 }); // mark any stale serial IRQ
	f.mCPU.ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, f.State().m8051.mPC == 0 && f.State().m8051.mA == 0 && f.State().m8051.mPSW == 0 && f.State().m8051.mSP == 7);
	f.Run(128);
	const uint8 *ram = f.mCPU.GetInternalRAM();
	// MOV A,SP loads 07h; hardware parity is odd when PSW is sampled next.
	AT_PORTABLE_TEST_ASSERT(context, ram[0x40] == 0 && ram[0x41] == 0 && ram[0x42] == 0 && ram[0x43] == 0 && ram[0x44] == 0 && ram[0x45] == 7 && ram[0x46] == 1 && ram[0x47] == 0);
	return true;
}

bool ATTestCoProc8051ExecState(ATPortableTestContext& context) {
	TestCPU f;
	ATCPUExecState in {};
	in.m8051.mPC = 0xF123;
	in.m8051.mA = 0xA6;
	in.m8051.mB = 0x5B;
	in.m8051.mPSW = 0x1A; // A6h has even parity.
	in.m8051.mSP = 0x37;
	in.m8051.mDPTR = 0xBEEF;
	in.m8051.mP0 = 0x12;
	in.m8051.mP1 = 0x34;
	for(uint32 bank = 0; bank < 4; ++bank)
		for(uint32 reg = 0; reg < 8; ++reg)
			in.m8051.mReg[bank][reg] = (uint8)(bank * 16 + reg);

	f.mCPU.SetExecState(in);
	const ATCPUExecState out = f.State();
	AT_PORTABLE_TEST_ASSERT(context, out.m8051.mPC == in.m8051.mPC && out.m8051.mA == in.m8051.mA && out.m8051.mB == in.m8051.mB);
	AT_PORTABLE_TEST_ASSERT(context, out.m8051.mPSW == in.m8051.mPSW && out.m8051.mSP == in.m8051.mSP && out.m8051.mDPTR == in.m8051.mDPTR);
	AT_PORTABLE_TEST_ASSERT(context, out.m8051.mP0 == in.m8051.mP0 && out.m8051.mP1 == in.m8051.mP1);
	for(uint32 bank = 0; bank < 4; ++bank)
		for(uint32 reg = 0; reg < 8; ++reg)
			AT_PORTABLE_TEST_ASSERT(context, out.m8051.mReg[bank][reg] == in.m8051.mReg[bank][reg]);
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetSP() == 0x37);
	return true;
}

bool ATTestCoProc8051RegisterBanks(ATPortableTestContext& context) {
	TestCPU f;
	f.Put(0x0000, {
		0x75, 0xD0, 0x10, // select register bank 2
		0x78, 0x5A,       // MOV R0,#5A
		0x75, 0xD0, 0x00, // select bank 0
		0xE8,             // MOV A,R0
		0xF5, 0x40,
		0x75, 0xD0, 0x10,
		0xE8,
		0xF5, 0x41,
		0x80, 0xFE
	});
	f.Run(64);
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetInternalRAM()[0x40] == 0 && f.mCPU.GetInternalRAM()[0x41] == 0x5A);
	AT_PORTABLE_TEST_ASSERT(context, f.State().m8051.mReg[2][0] == 0x5A && f.State().m8051.mReg[0][0] == 0);
	return true;
}

bool ATTestCoProc8051Stack(ATPortableTestContext& context) {
	TestCPU f;
	f.Put(0x0100, { 0x12, 0x01, 0x20, 0x80, 0xFE }); // LCALL 0120; SJMP $
	f.Put(0x0120, { 0x22 });                         // RET
	ATCPUExecState state {};
	state.m8051.mPC = 0x0100;
	state.m8051.mSP = 7;
	f.mCPU.SetExecState(state);
	f.Run(2);
	AT_PORTABLE_TEST_ASSERT(context, f.State().m8051.mPC == 0x0120 && f.mCPU.GetSP() == 9);
	const uint32 inCallLevel = f.mCPU.GetStepStackLevel();
	AT_PORTABLE_TEST_ASSERT(context, inCallLevel < ((uint32)~7u << 24));
	f.Run(2);
	AT_PORTABLE_TEST_ASSERT(context, f.State().m8051.mPC == 0x0103 && f.mCPU.GetSP() == 7);
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetStepStackLevel() == ((uint32)~7u << 24));
	return true;
}

bool ATTestCoProc8051PortRMW(ATPortableTestContext& context) {
	TestCPU f;
	std::vector<uint8> writes;
	f.mCPU.SetPortReadHandler([](uint8, uint8) { return 0x00; });
	f.mCPU.SetPortWriteHandler([&](uint8 port, uint8 value) { if (port == 1) writes.push_back(value); });
	f.Put(0x0000, { 0x75, 0x90, 0xF0, 0x43, 0x90, 0x0F, 0xC2, 0x90, 0x80, 0xFE });
	f.Run(16);
	AT_PORTABLE_TEST_ASSERT(context, writes == std::vector<uint8>({ 0xF0, 0xFF, 0xFE }));
	AT_PORTABLE_TEST_ASSERT(context, f.State().m8051.mP1 == 0xFE);
	return true;
}

bool ATTestCoProc8051SerialIRQ(ATPortableTestContext& context) {
	TestCPU f;
	f.mCPU.ReceiveSerialByte(0x77); // REN is clear after reset; discard it
	f.Put(0x0000, { 0x02, 0x01, 0x00 }); // LJMP main
	f.Put(0x0100, { 0x75, 0x98, 0x10, 0x75, 0xA8, 0x90, 0x78, 0x40, 0x80, 0xFE }); // REN; EA|ES; R0 points to receive log
	f.Put(0x0023, {
		0xE5, 0x99,             // MOV A,SBUF
		0xF6,                   // MOV @R0,A
		0x08,                   // INC R0
		0x05, 0x42,             // count serviced bytes
		0x53, 0x98, 0xFE,       // clear RI
		0xE5, 0x98, 0xF5, 0x43, // save cleared SCON
		0x32                    // RETI
	});
	f.Run(32);
	f.mCPU.ReceiveSerialByte(0xA5);
	f.mCPU.ReceiveSerialByte(0xD4); // RI remains set, so keep unread SBUF value
	f.Run(32);
	f.mCPU.ReceiveSerialByte(0x3C);
	f.Run(32);
	const uint8 *ram = f.mCPU.GetInternalRAM();
	AT_PORTABLE_TEST_ASSERT(context, ram[0x40] == 0xA5 && ram[0x41] == 0x3C && ram[0x42] == 2);
	AT_PORTABLE_TEST_ASSERT(context, ram[0x43] == 0x10);
	return true;
}

bool ATTestCoProc8051InterruptPriority(ATPortableTestContext& context) {
	TestCPU f;
	f.Put(0x0000, { 0x02, 0x01, 0x00 }); // LJMP main
	f.Put(0x0100, { 0x75, 0x88, 0x01, 0x75, 0x98, 0x10, 0x75, 0xA8, 0x91, 0x75, 0xB8, 0x01, 0x80, 0xFE }); // edge INT0, REN, EA, ES, EX0; INT0 high
	f.Put(0x0003, { 0x05, 0x41, 0x32 }); // high INT0: INC 41; RETI
	f.Put(0x0023, { 0x75, 0x40, 0x11, 0x80, 0xFE }); // low serial ISR stays active
	f.Run(32);
	f.mCPU.ReceiveSerialByte(0x80);
	f.Run(16);
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetInternalRAM()[0x40] == 0x11);
	f.mCPU.AssertIrq();
	f.Run(32);
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetInternalRAM()[0x41] == 1);
	AT_PORTABLE_TEST_ASSERT(context, f.State().m8051.mPC >= 0x0023);
	return true;
}

bool ATTestCoProc8051ExternalINT0(ATPortableTestContext& context) {
	TestCPU f;
	f.Put(0x0000, { 0x02, 0x01, 0x00 }); // LJMP main
	f.Put(0x0100, { 0x75, 0xA8, 0x81, 0x75, 0x88, 0x01, 0x80, 0xFE }); // edge INT0, EA|EX0
	f.Put(0x0003, { 0x05, 0x40, 0x32 });
	f.Run(32);
	f.mCPU.AssertIrq();
	f.Run(32);
	f.mCPU.AssertIrq(); // same asserted edge must not retrigger
	f.Run(16);
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetInternalRAM()[0x40] == 1);
	f.mCPU.NegateIrq();
	f.mCPU.AssertIrq();
	f.Run(32);
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetInternalRAM()[0x40] == 2);

	f.mCPU.ColdReset();
	f.mROM.fill(0x00);
	f.Put(0x0000, { 0x02, 0x01, 0x00 }); // LJMP main
	f.Put(0x0100, { 0x75, 0xA8, 0x81, 0x80, 0xFE }); // level INT0, EA|EX0
	f.Put(0x0003, { 0x05, 0x40, 0x32 });
	f.Run(16);
	f.mCPU.AssertIrq();
	f.Run(32);
	const uint8 countWhileHeld = f.mCPU.GetInternalRAM()[0x40];
	AT_PORTABLE_TEST_ASSERT(context, countWhileHeld >= 2);
	f.mCPU.NegateIrq();
	f.Run(32);
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetInternalRAM()[0x40] == countWhileHeld);
	return true;
}

bool ATTestCoProc8051Timer0Mode0(ATPortableTestContext& context) {
	TestCPU f;
	f.Put(0x0000, { 0x02, 0x01, 0x00 }); // LJMP main
	f.Put(0x0100, {
		0x75, 0x8C, 0xFF,       // TH0 = FF
		0x75, 0x8A, 0x1F,       // TL0[4:0] = 1F
		0x75, 0xA8, 0x82,       // EA | ET0
		0x75, 0x88, 0x10,       // TR0, mode 0
		0x80, 0xFE
	});
	f.Put(0x000B, { 0x05, 0x40, 0xE5, 0x88, 0xF5, 0x41, 0x32 }); // INC 40; capture TCON; RETI
	f.Run(32);
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetInternalRAM()[0x40] == 1);
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetInternalRAM()[0x41] == 0x10); // vectoring clears TF0
	return true;
}
