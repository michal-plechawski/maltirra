#include <algorithm>
#include <array>
#include <memory>
#include <initializer_list>

#include <at/attest/portabletest.h>
#include <at/atcpu/breakpoints.h>
#include <at/atcpu/co65802.h>
#include <at/atcpu/execstate.h>
#include <at/atcpu/history.h>

namespace {
struct Test65802 {
	Test65802() {
		mRAM.fill(0);
		const uintptr base = reinterpret_cast<uintptr>(mRAM.data());
		for (unsigned i = 0; i < 256; ++i) {
			mCPU.GetReadMap()[i] = base;
			mCPU.GetWriteMap()[i] = base;
		}
		Set(0xFFFC, 0x00);
		Set(0xFFFD, 0x80);
		mCPU.ColdReset();
	}
	void Set(uint16 address, uint8 value) { mRAM[address] = value; }
	uint8 Get(uint16 address) const { return mRAM[address]; }
	void Put(uint16 address, std::initializer_list<uint8> code) {
		for (uint8 value : code)
			Set(address++, value);
	}
	void Run(uint32 cycles) {
		mCPU.AddCycles((sint32)cycles);
		mCPU.Run();
	}
	ATCPUExecState State() const {
		ATCPUExecState state {};
		mCPU.GetExecState(state);
		return state;
	}

	alignas(256) std::array<uint8, 65536> mRAM {};
	ATCoProc65802 mCPU;
};

struct BreakAt final : IATCPUBreakpointHandler {
	explicit BreakAt(uint32 expectedPC) : mExpectedPC(expectedPC) {}
	uint32 mExpectedPC = 0;
	uint32 mHits = 0;
	bool CheckBreakpoint(uint32 pc) override {
		++mHits;
		return pc == mExpectedPC;
	}
};
}

bool ATTestCoProc65802ResetAndGoldenCycles(ATPortableTestContext& context) {
	Test65802 f;
	f.Put(0x8000, { 0xA9, 0x5A,       // LDA #$5A (2 cycles)
		0x8D, 0x10, 0x00 });          // STA $0010 (4 cycles)
	const uint32 start = f.mCPU.GetTime();
	f.Run(6);
	const auto state = f.State();
	AT_PORTABLE_TEST_ASSERT(context, state.m6502.mA == 0x5A);
	AT_PORTABLE_TEST_ASSERT(context, f.Get(0x0010) == 0x5A && f.mCPU.GetTime() == start + 6);
	return true;
}

bool ATTestCoProc65802NativeModesDirectPageAndStack(ATPortableTestContext& context) {
	Test65802 f;
	f.Put(0x8000, {
		0x18,                   // CLC
		0xFB,                   // XCE: enter native mode
		0xC2, 0x30,             // REP #$30: 16-bit A and index registers
		0xA9, 0x02, 0x00,       // LDA #$0002
		0x5B,                   // TCD: direct page = $0002
		0xA9, 0xEF, 0xBE,       // LDA #$BEEF
		0x85, 0x10,             // STA $10 -> $0012/$0013
		0x48,                   // PHA (16-bit)
		0xA9, 0x00, 0x00,       // LDA #$0000
		0x68,                   // PLA
		0x85, 0x20              // STA $20 -> $0022/$0023
	});
	std::array<bool, 65536> breakMap {};
	breakMap[0x8014] = true;
	BreakAt handler(0x8014);
	f.mCPU.SetBreakpointMap(breakMap.data(), &handler);
	f.mCPU.ColdReset();
	f.Run(100);
	const auto state = f.State();
	AT_PORTABLE_TEST_ASSERT(context, handler.mHits == 1 && state.m6502.mPC == 0x8014);
	AT_PORTABLE_TEST_ASSERT(context, !state.m6502.mbEmulationFlag && !(state.m6502.mP & 0x30));
	AT_PORTABLE_TEST_ASSERT(context, state.m6502.mA == 0xEF && state.m6502.mAH == 0xBE && state.m6502.mDP == 2);
	AT_PORTABLE_TEST_ASSERT(context, f.Get(0x0012) == 0xEF && f.Get(0x0013) == 0xBE);
	AT_PORTABLE_TEST_ASSERT(context, f.Get(0x0022) == 0xEF && f.Get(0x0023) == 0xBE);
	AT_PORTABLE_TEST_ASSERT(context, f.Get(0x01FE) == 0xEF && f.Get(0x01FF) == 0xBE && state.m6502.mS == 0xFF);
	f.mCPU.SetBreakpointMap(nullptr, nullptr);
	return true;
}

bool ATTestCoProc65802BranchWrapAndReset(ATPortableTestContext& context) {
	Test65802 f;
	f.Set(0xFFFC, 0xFE);
	f.Set(0xFFFD, 0xFF);
	f.Put(0xFFFE, { 0x80, 0x00 }); // BRA $0000 after 16-bit PC wrap.
	std::array<bool, 65536> breakMap {};
	breakMap[0x0000] = true;
	BreakAt handler(0x0000);
	f.mCPU.SetBreakpointMap(breakMap.data(), &handler);
	f.mCPU.ColdReset();
	f.Run(16);
	AT_PORTABLE_TEST_ASSERT(context, handler.mHits == 1 && f.State().m6502.mPC == 0x0000);
	const auto before = f.State();
	f.Set(0xFFFC, 0x34);
	f.Set(0xFFFD, 0x12);
	f.mCPU.WarmReset();
	const auto after = f.State();
	AT_PORTABLE_TEST_ASSERT(context, after.m6502.mPC == 0x1234 && after.m6502.mA == before.m6502.mA);
	AT_PORTABLE_TEST_ASSERT(context, after.m6502.mbEmulationFlag && after.m6502.mK == 0 && after.m6502.mDP == 0);
	f.mCPU.SetBreakpointMap(nullptr, nullptr);
	return true;
}

bool ATTestCoProc65802BRKStackAndVector(ATPortableTestContext& context) {
	Test65802 f;
	f.Put(0x8000, { 0x00, 0x00 }); // BRK signature byte
	f.Set(0xFFFE, 0x00);
	f.Set(0xFFFF, 0x90);
	std::array<bool, 65536> breakMap {};
	breakMap[0x9000] = true;
	BreakAt handler(0x9000);
	f.mCPU.SetBreakpointMap(breakMap.data(), &handler);
	f.mCPU.ColdReset();
	f.Run(20);
	const auto state = f.State();
	AT_PORTABLE_TEST_ASSERT(context, handler.mHits == 1 && state.m6502.mPC == 0x9000 && state.m6502.mS == 0xFC);
	AT_PORTABLE_TEST_ASSERT(context, f.Get(0x01FF) == 0x80 && f.Get(0x01FE) == 0x02);
	AT_PORTABLE_TEST_ASSERT(context, (f.Get(0x01FD) & 0x30) == 0x30);
	f.mCPU.SetBreakpointMap(nullptr, nullptr);
	return true;
}

bool ATTestCoProc65802History(ATPortableTestContext& context) {
	Test65802 f;
	auto history = std::make_unique<ATCPUHistoryEntry[]>(131072);
	f.mCPU.SetHistoryBuffer(history.get());
	// Decode tables regenerate lazily at the first instruction boundary.
	f.Put(0x8000, { 0xEA, 0xA9, 0xA6, 0xEA });
	f.mCPU.ColdReset();
	f.Run(5);
	AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetHistoryCounter() == 1);
	AT_PORTABLE_TEST_ASSERT(context, history[0].mPC == 0x8001 && history[0].mOpcode[0] == 0xA9 && history[0].mOpcode[1] == 0xA6);
	AT_PORTABLE_TEST_ASSERT(context, f.State().m6502.mA == 0xA6);
	f.mCPU.SetHistoryBuffer(nullptr);
	return true;
}

bool ATTestCoProc65802BreakpointLifecycle(ATPortableTestContext& context) {
	Test65802 f;
	f.Put(0x8000, { 0xA9, 0x5A, 0xEA, 0xEA });
	std::array<bool, 65536> breakMap {};
	breakMap[0x8002] = true;
	BreakAt handler(0x8002);
	f.mCPU.SetBreakpointMap(breakMap.data(), &handler);
	f.mCPU.ColdReset();
	f.Run(32);
	AT_PORTABLE_TEST_ASSERT(context, handler.mHits == 1 && f.State().m6502.mPC == 0x8002);
	AT_PORTABLE_TEST_ASSERT(context, f.State().m6502.mA == 0x5A);
	f.mCPU.SetBreakpointMap(nullptr, nullptr);
	const uint32 before = f.mCPU.GetTime();
	const uint32 pending = f.mCPU.GetCyclesLeft();
	AT_PORTABLE_TEST_ASSERT(context, pending == 30);
	f.Run(2);
	AT_PORTABLE_TEST_ASSERT(context, handler.mHits == 1 && f.mCPU.GetTime() == before + pending + 2);
	return true;
}

bool ATTestCoProc65802SetExecStateNativeStackHigh(ATPortableTestContext& context) {
	Test65802 f;
	auto state = f.State();
	state.m6502.mPC = 0x8123;
	state.m6502.mSH = 0x12;
	state.m6502.mS = 0x34;
	state.m6502.mP = 0x00;
	state.m6502.mbEmulationFlag = false;
	f.mCPU.SetExecState(state);
	const auto actual = f.State();
	AT_PORTABLE_TEST_ASSERT(context, !actual.m6502.mbEmulationFlag && actual.m6502.mPC == 0x8123);
	AT_PORTABLE_TEST_ASSERT(context, actual.m6502.mSH == 0x12 && actual.m6502.mS == 0x34);
	return true;
}

bool ATTestCoProc65802SetExecStateNativeDecode(ATPortableTestContext& context) {
	for (uint8 flags : {uint8(0x30), uint8(0)}) {
		Test65802 f;
		f.Put(0x8123, {0x48, 0xEA}); // PHA must use a native 16-bit stack.
		auto state = f.State();
		state.m6502.mPC = 0x8123;
		state.m6502.mSH = 0x12;
		state.m6502.mS = 0;
		state.m6502.mA = 0x5A;
		state.m6502.mAH = 0x6B;
		state.m6502.mP = flags;
		state.m6502.mbEmulationFlag = false;
		f.mCPU.SetExecState(state);
		const bool wide = !(flags & 0x20);
		f.Run(wide ? 4 : 3);
		AT_PORTABLE_TEST_ASSERT(context, f.Get(0x1200) == (wide ? 0x6B : 0x5A));
		AT_PORTABLE_TEST_ASSERT(context, f.mCPU.GetS() == (wide ? 0x11FE : 0x11FF));
		if (wide) AT_PORTABLE_TEST_ASSERT(context, f.Get(0x11FF) == 0x5A);
		state = f.State();
		state.m6502.mbEmulationFlag = true;
		f.mCPU.SetExecState(state);
		const auto emulation = f.State();
		AT_PORTABLE_TEST_ASSERT(context, emulation.m6502.mSH == 1 && (emulation.m6502.mP & 0x30) == 0x30 && !emulation.m6502.mXH && !emulation.m6502.mYH);
	}
	return true;
}
