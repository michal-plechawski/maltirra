// Portable behavioral tests for the shared 6532 RIOT emulator.

#include <vd2/system/vdtypes.h>
#include <at/attest/portabletest.h>
#include <at/atemulation/riot.h>

#include <vector>

namespace {
	struct RIOTFixture {
		ATScheduler mScheduler;
		ATRIOT6532Emulator mRIOT;
		std::vector<bool> mIrqChanges;

		RIOTFixture() {
			mRIOT.SetOnIrqChanged([this](bool irq) { mIrqChanges.push_back(irq); });
			mRIOT.Init(&mScheduler);
			mRIOT.Reset();
			mIrqChanges.clear();
		}

		void Advance(uint32 ticks) {
			while (ticks--)
				ATSCHEDULER_ADVANCE(&mScheduler);
		}
	};

	bool TestPorts(ATPortableTestContext& context) {
		RIOTFixture f;
		f.mRIOT.SetInputA(0xA5, 0xFF);
		f.mRIOT.SetInputB(0x3C, 0xFF);
		f.mRIOT.WriteByte(1, 0xF0); // DDRA
		f.mRIOT.WriteByte(0, 0x50); // ORA
		f.mRIOT.WriteByte(3, 0x0F); // DDRB
		f.mRIOT.WriteByte(2, 0x06); // ORB
		AT_PORTABLE_TEST_ASSERT(context, f.mRIOT.ReadByte(0) == 0x05);
		AT_PORTABLE_TEST_ASSERT(context, f.mRIOT.ReadOutputA() == 0x05);
		AT_PORTABLE_TEST_ASSERT(context, f.mRIOT.DebugReadByte(1) == 0xF0);
		AT_PORTABLE_TEST_ASSERT(context, f.mRIOT.ReadByte(2) == 0x36);
		AT_PORTABLE_TEST_ASSERT(context, f.mRIOT.ReadOutputB() == 0x36);
		AT_PORTABLE_TEST_ASSERT(context, f.mRIOT.DebugReadByte(3) == 0x0F);
		f.mRIOT.SetInputA(0xFF, 0x0F);
		f.mRIOT.SetInputB(0xC0, 0xF0);
		AT_PORTABLE_TEST_ASSERT(context, f.mRIOT.ReadByte(0) == 0x0F);
		AT_PORTABLE_TEST_ASSERT(context, f.mRIOT.ReadByte(2) == 0xC6);
		return true;
	}

	bool TestRegisterAliases(ATPortableTestContext& context) {
		RIOTFixture f;
		f.mRIOT.SetInputA(0xFF, 0xFF);
		f.mRIOT.SetInputB(0xFF, 0xFF);
		f.mRIOT.WriteByte(0, 0x12);
		f.mRIOT.WriteByte(2, 0x34);
		f.mRIOT.WriteByte(1,0xFF); f.mRIOT.WriteByte(3,0xFF);
		AT_PORTABLE_TEST_ASSERT(context, f.mRIOT.DebugReadByte(8)==0x12 && f.mRIOT.DebugReadByte(10)==0x34);
		AT_PORTABLE_TEST_ASSERT(context, f.mRIOT.DebugReadByte(8) == f.mRIOT.DebugReadByte(0));
		AT_PORTABLE_TEST_ASSERT(context, f.mRIOT.DebugReadByte(10) == f.mRIOT.DebugReadByte(2));
		AT_PORTABLE_TEST_ASSERT(context, f.mRIOT.ReadByte(8) == f.mRIOT.ReadByte(0));
		AT_PORTABLE_TEST_ASSERT(context, f.mRIOT.ReadByte(10) == f.mRIOT.ReadByte(2));
		return true;
	}

	bool TestTimerPrescalers(ATPortableTestContext& context) {
		static constexpr uint32 kPeriods[] = { 1, 8, 64, 1024 };
		for (uint32 i = 0; i < 4; ++i) {
			RIOTFixture f;
			f.mRIOT.WriteByte((uint8)(0x1C + i), 2);
			f.Advance(kPeriods[i] * 2);
			AT_PORTABLE_TEST_ASSERT(context, f.mIrqChanges.empty());
			AT_PORTABLE_TEST_ASSERT(context, (f.mRIOT.DebugReadByte(5) & 0x80) == 0);
			f.Advance(1);
			AT_PORTABLE_TEST_ASSERT(context, f.mIrqChanges.size() == 1 && f.mIrqChanges[0]);
			AT_PORTABLE_TEST_ASSERT(context, (f.mRIOT.DebugReadByte(5) & 0x80) != 0);
		}
		return true;
	}

	bool TestCounterReadContracts(ATPortableTestContext& context) {
		const uint32 periods[]={1,8,64,1024};
		for(unsigned mode=0;mode<4;++mode) for(uint8 loaded:{0,1,7,255})
		for(uint32 elapsed:{0U,1U,periods[mode],periods[mode]+1,periods[mode]*2+1}) {
			RIOTFixture f; f.mRIOT.WriteByte(uint8(0x14+mode),loaded); f.Advance(elapsed);
			const uint8 flags=f.mRIOT.DebugReadByte(5),peek=f.mRIOT.DebugReadByte(4);
			AT_PORTABLE_TEST_ASSERT(context, f.mRIOT.DebugReadByte(5)==flags && f.mIrqChanges.empty());
			const uint32 deadline=uint32(loaded)*periods[mode]+1;
			const uint8 expected=elapsed<deadline ? uint8(loaded-(elapsed ? 1+(elapsed-1)/periods[mode] : 0)) : uint8(255-(elapsed-deadline));
			AT_PORTABLE_TEST_ASSERT(context, peek==expected && f.mRIOT.ReadByte(4)==peek);
		}
		return true;
	}

	bool TestTimerIrqEnableAndAcknowledge(ATPortableTestContext& context) {
		RIOTFixture f;
		f.mRIOT.WriteByte(0x14, 0); // timer, /1, IRQ disabled
		f.Advance(1);
		AT_PORTABLE_TEST_ASSERT(context, f.mIrqChanges.empty());
		AT_PORTABLE_TEST_ASSERT(context, (f.mRIOT.DebugReadByte(5) & 0x80) != 0);
		(void)f.mRIOT.ReadByte(4); // At the exact underflow tick, the flag is retained.
		AT_PORTABLE_TEST_ASSERT(context, (f.mRIOT.DebugReadByte(5) & 0x80) != 0);
		f.Advance(1);
		(void)f.mRIOT.ReadByte(4); // One cycle later, reading acknowledges the flag.
		AT_PORTABLE_TEST_ASSERT(context, (f.mRIOT.DebugReadByte(5) & 0x80) == 0);
		f.mRIOT.WriteByte(0x1C, 0);
		f.Advance(1);
		AT_PORTABLE_TEST_ASSERT(context, f.mIrqChanges.size() == 1 && f.mIrqChanges[0]);
		(void)f.mRIOT.ReadByte(4);
		AT_PORTABLE_TEST_ASSERT(context, (f.mRIOT.DebugReadByte(5) & 0x80) != 0);
		f.Advance(1);
		(void)f.mRIOT.ReadByte(4);
		AT_PORTABLE_TEST_ASSERT(context, f.mIrqChanges.size() == 2 && !f.mIrqChanges[1]);
		return true;
	}

	bool TestEdgeIrqPolarityAndAck(ATPortableTestContext& context) {
		RIOTFixture f;
		f.mRIOT.SetInputA(0x7F, 0x80);
		f.mRIOT.Reset(); // Establish low PA7 before arming edge detection.
		f.mRIOT.WriteByte(0x06, 0); // negative edge, enabled
		f.mRIOT.SetInputA(0xFF, 0x80); // wrong polarity
		AT_PORTABLE_TEST_ASSERT(context, f.mIrqChanges.empty());
		f.mRIOT.SetInputA(0x7F, 0x80);
		AT_PORTABLE_TEST_ASSERT(context, f.mIrqChanges.size() == 1 && f.mIrqChanges[0]);
		AT_PORTABLE_TEST_ASSERT(context, (f.mRIOT.DebugReadByte(5) & 0x40) != 0);
		const uint8 flags = f.mRIOT.ReadByte(5);
		AT_PORTABLE_TEST_ASSERT(context, (flags & 0x40) != 0);
		AT_PORTABLE_TEST_ASSERT(context, f.mIrqChanges.size() == 2 && !f.mIrqChanges[1]);
		AT_PORTABLE_TEST_ASSERT(context, (f.mRIOT.DebugReadByte(5) & 0x40) == 0);
		f.mRIOT.Reset(); // Preserve low input level and clear the previous edge flag.
		f.mRIOT.WriteByte(0x07, 0); // positive edge, enabled
		f.mRIOT.SetInputA(0xFF, 0x80);
		AT_PORTABLE_TEST_ASSERT(context, f.mIrqChanges.size() == 3 && f.mIrqChanges[2]);
		return true;
	}

	bool TestEdgeIrqMaskAndOutputDrive(ATPortableTestContext& context) {
		RIOTFixture f;
		f.mRIOT.WriteByte(0x04, 0); // negative edge, disabled
		f.mRIOT.SetInputA(0x7F, 0x80);
		AT_PORTABLE_TEST_ASSERT(context, f.mIrqChanges.empty());
		f.mRIOT.WriteByte(0x06, 0); // enable negative edge while flag pending
		AT_PORTABLE_TEST_ASSERT(context, f.mIrqChanges.size() == 1 && f.mIrqChanges[0]);
		(void)f.mRIOT.ReadByte(5);
		f.mRIOT.SetInputA(0xFF, 0x80);
		f.mRIOT.WriteByte(1, 0x80);
		f.mRIOT.WriteByte(0, 0x00); // output actively drives PA7 low
		(void)f.mRIOT.ReadByte(5); // A physical falling edge from output drive is acknowledged.
		f.mRIOT.SetInputA(0x7F, 0x80);
		AT_PORTABLE_TEST_ASSERT(context, (f.mRIOT.DebugReadByte(5) & 0x40) == 0);
		return true;
	}

	bool TestOutputDrivenPa7Edges(ATPortableTestContext& context) {
		RIOTFixture f;
		f.mRIOT.WriteByte(0x06, 0); // Negative edge enabled.
		f.mRIOT.WriteByte(0,0x80);
		f.mRIOT.WriteByte(1, 0x80);
		f.mRIOT.WriteByte(0, 0x00); // Driving PA7 low from its pulled-high input is a falling edge.
		AT_PORTABLE_TEST_ASSERT(context, (f.mRIOT.DebugReadByte(5) & 0x40) != 0);
		(void)f.mRIOT.ReadByte(5);
		AT_PORTABLE_TEST_ASSERT(context, (f.mRIOT.DebugReadByte(5) & 0x40) == 0);
		f.mRIOT.WriteByte(0,0x80); f.mRIOT.WriteByte(1,0); f.mRIOT.WriteByte(0,0); f.mRIOT.WriteByte(1,0x80);
		AT_PORTABLE_TEST_ASSERT(context, (f.mRIOT.DebugReadByte(5)&0x40)!=0);
		(void)f.mRIOT.ReadByte(5);

		f.mRIOT.SetInputA(0x7F, 0x80);
		f.mRIOT.Reset(); // Keep external PA7 low, then arm positive edge detection.
		f.mRIOT.WriteByte(0x07, 0);
		f.mRIOT.WriteByte(1, 0x80);
		f.mRIOT.WriteByte(0, 0x80); // Output latch high cannot raise a pin held low externally.
		AT_PORTABLE_TEST_ASSERT(context, (f.mRIOT.DebugReadByte(5) & 0x40) == 0);
		return true;
	}

	bool TestMixedTimerAndEdgeIrq(ATPortableTestContext& context) {
		RIOTFixture f;
		f.mRIOT.SetInputA(0x7F, 0x80);
		f.mRIOT.Reset();
		f.mRIOT.WriteByte(0x07, 0); // Positive edge IRQ enabled.
		f.mRIOT.WriteByte(0x1C, 0); // Timer IRQ enabled; underflows next cycle.
		f.Advance(1);
		AT_PORTABLE_TEST_ASSERT(context, f.mIrqChanges.size() == 1 && f.mIrqChanges[0]);
		f.mRIOT.SetInputA(0xFF, 0x80); // Edge flag joins an already asserted timer IRQ.
		AT_PORTABLE_TEST_ASSERT(context, (f.mRIOT.DebugReadByte(5) & 0xC0) == 0xC0);
		AT_PORTABLE_TEST_ASSERT(context, f.mIrqChanges.size() == 1);
		(void)f.mRIOT.ReadByte(5); // Acknowledge edge only.
		AT_PORTABLE_TEST_ASSERT(context, (f.mRIOT.DebugReadByte(5) & 0xC0) == 0x80);
		AT_PORTABLE_TEST_ASSERT(context, f.mIrqChanges.size() == 1);
		f.Advance(1);
		(void)f.mRIOT.ReadByte(4); // Clear timer after the exact-underflow cycle.
		AT_PORTABLE_TEST_ASSERT(context, f.mIrqChanges.size() == 2 && !f.mIrqChanges[1]);
		return true;
	}

	bool TestResetCancelsTimer(ATPortableTestContext& context) {
		RIOTFixture f;
		f.mRIOT.WriteByte(0x1F, 1); // /1024
		f.mRIOT.Reset();
		f.mIrqChanges.clear();
		f.Advance(1026);
		AT_PORTABLE_TEST_ASSERT(context, f.mIrqChanges.empty());
		AT_PORTABLE_TEST_ASSERT(context, (f.mRIOT.DebugReadByte(5) & 0x80) == 0);
		return true;
	}

	bool TestShutdownCancelsAndIsIdempotent(ATPortableTestContext& context) {
		ATScheduler scheduler;
		std::vector<bool> changes;
		{
			ATRIOT6532Emulator riot;
			riot.SetOnIrqChanged([&](bool irq) { changes.push_back(irq); });
			riot.Init(&scheduler);
			riot.Reset();
			riot.WriteByte(0x1F, 1);
			riot.Shutdown();
			riot.Shutdown();
			for (uint32 i = 0; i < 1026; ++i)
				ATSCHEDULER_ADVANCE(&scheduler);
		}
		AT_PORTABLE_TEST_ASSERT(context, changes.empty());
		return true;
	}
}

bool ATTestEmulationRIOTPorts(ATPortableTestContext& context) { return TestPorts(context); }
bool ATTestEmulationRIOTRegisterAliases(ATPortableTestContext& context) { return TestRegisterAliases(context); }
bool ATTestEmulationRIOTTimerPrescalers(ATPortableTestContext& context) { return TestTimerPrescalers(context); }
bool ATTestEmulationRIOTCounterReads(ATPortableTestContext& context) { return TestCounterReadContracts(context); }
bool ATTestEmulationRIOTTimerIRQ(ATPortableTestContext& context) { return TestTimerIrqEnableAndAcknowledge(context); }
bool ATTestEmulationRIOTEdgeIRQ(ATPortableTestContext& context) { return TestEdgeIrqPolarityAndAck(context); }
bool ATTestEmulationRIOTEdgeDrive(ATPortableTestContext& context) { return TestEdgeIrqMaskAndOutputDrive(context) && TestOutputDrivenPa7Edges(context); }
bool ATTestEmulationRIOTReset(ATPortableTestContext& context) { return TestResetCancelsTimer(context); }
bool ATTestEmulationRIOTShutdown(ATPortableTestContext& context) { return TestShutdownCancelsAndIsIdempotent(context); }
bool ATTestEmulationRIOTMixedIRQ(ATPortableTestContext& context) { return TestMixedTimerAndEdgeIrq(context); }
