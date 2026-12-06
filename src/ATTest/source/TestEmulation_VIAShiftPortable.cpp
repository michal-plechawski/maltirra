// R6522 serial contract, Rockwell 1981 databook modes 0..7. The scheduler
// models complete PHI2 cycles, not the silicon's asynchronous setup-time bug.
#include <at/attest/portabletest.h>
#include "viaportablefixture.h"
using namespace VIAPortable;

bool ATTestEmulationVIAShiftDisabled(ATPortableTestContext& context) {
	Machine f; f.via.WriteByte(14, 0x84); f.via.WriteByte(10, 0xA6);
	for (unsigned i = 0; i < 32; ++i) f.ExternalBit(bool(i & 1));
	AT_PORTABLE_TEST_ASSERT(context, f.via.DebugReadByte(10) == 0xA6 && !f.irq);
	AT_PORTABLE_TEST_ASSERT(context, f.via.ReadByte(10) == 0xA6 && !(f.via.GetOutput() & kCB1));
	return true;
}

bool ATTestEmulationVIAShiftExternalOutput(ATPortableTestContext& context) {
	for (unsigned value = 0; value < 256; ++value) {
		Machine f; f.via.WriteByte(11, 7 << 2); f.via.WriteByte(14, 0x84); f.via.WriteByte(10, uint8(value));
		for (unsigned bit = 0; bit < 8; ++bit) {
			f.via.SetCB1Input(false);
			AT_PORTABLE_TEST_ASSERT(context, bool(f.via.GetOutput() & kATVIAOutputBit_CB2) == bool(value & (0x80 >> bit)));
			AT_PORTABLE_TEST_ASSERT(context, f.irq == (bit == 7));
			f.Tick(1); f.via.SetCB1Input(true); f.Tick(1);
		}
		AT_PORTABLE_TEST_ASSERT(context, f.via.DebugReadByte(10) == value);
	}
	return true;
}

bool ATTestEmulationVIAShiftExternalInput(ATPortableTestContext& context) {
	for (unsigned value = 0; value < 256; ++value) {
		Machine f; f.via.WriteByte(11, 3 << 2); f.via.WriteByte(14, 0x84); f.via.WriteByte(10, 0);
		for (unsigned bit = 0; bit < 8; ++bit) {
			f.ExternalBit(bool(value & (0x80 >> bit)));
			AT_PORTABLE_TEST_ASSERT(context, f.irq == (bit == 7));
		}
		AT_PORTABLE_TEST_ASSERT(context, f.via.DebugReadByte(10) == value);
	}
	return true;
}

bool ATTestEmulationVIAShiftExternalContinuous(ATPortableTestContext& context) {
	for (unsigned mode : {3, 7}) {
		Machine f; f.via.WriteByte(11, uint8(mode << 2)); f.via.WriteByte(14, 0x84); f.via.WriteByte(10, 0xA6);
		for (unsigned byte = 0; byte < 4; ++byte) {
			for (unsigned bit = 0; bit < 8; ++bit) {
				f.ExternalBit(bool((0x69U + byte) & (0x80 >> bit)));
				AT_PORTABLE_TEST_ASSERT(context, f.irq == (bit == 7));
			}
			AT_PORTABLE_TEST_ASSERT(context, f.via.DebugReadByte(10) == (mode == 3 ? 0x69U + byte : 0xA6));
			f.via.WriteByte(13, 4); // no SR access: external clock keeps shifting
		}
	}
	return true;
}

bool ATTestEmulationVIAShiftInternalOutput(ATPortableTestContext& context) {
	for (unsigned mode : {4, 5, 6}) for (unsigned low : {0, 1, 7, 255}) for (unsigned value : {0, 1, 0x69, 0xA6, 0x80, 0xFF}) {
		Machine f; f.via.WriteByte(8, uint8(low)); f.via.WriteByte(11, uint8(mode << 2));
		f.via.WriteByte(14, 0x84); f.via.WriteByte(10, uint8(value));
		const unsigned half = mode == 6 ? 1 : low + 2;
		for (unsigned bit = 0; bit < 8; ++bit) {
			f.Tick(bit ? half : mode == 6 ? 2 : half);
			AT_PORTABLE_TEST_ASSERT(context, !(f.via.GetOutput() & kCB1) && !f.irq);
			AT_PORTABLE_TEST_ASSERT(context, bool(f.via.GetOutput() & kATVIAOutputBit_CB2) == bool(value & (0x80 >> bit)));
			f.Tick(half);
			AT_PORTABLE_TEST_ASSERT(context, (f.via.GetOutput() & kCB1) && f.irq == (mode != 4 && bit == 7));
		}
		AT_PORTABLE_TEST_ASSERT(context, f.via.DebugReadByte(10) == value);
		if (mode != 4) {
			const uint32 pins = f.via.GetOutput(); f.Tick(32 * half);
			AT_PORTABLE_TEST_ASSERT(context, f.via.GetOutput() == pins && f.via.DebugReadByte(10) == value);
		}
	}
	return true;
}

bool ATTestEmulationVIAShiftInternalInput(ATPortableTestContext& context) {
	for (unsigned mode : {1, 2}) for (unsigned low : {0, 7, 255}) for (unsigned value = 0; value < 256; ++value) {
		Machine f; unsigned bits = 0; uint32 previous = 0;
		f.onOutput = [&](uint32 pins) {
			if ((previous & kCB1) && !(pins & kCB1) && bits < 8) f.via.SetCB2Input(bool(value & (0x80 >> bits++)));
			previous = pins;
		};
		f.via.WriteByte(8, uint8(low)); f.via.WriteByte(11, uint8(mode << 2));
		f.via.WriteByte(14, 0x84); f.via.WriteByte(10, 0);
		const unsigned half = mode == 2 ? 1 : low + 2;
		f.Tick((mode == 2 ? 2 : half) + 15 * half);
		AT_PORTABLE_TEST_ASSERT(context, bits == 8 && !f.irq);
		f.Tick(1);
		AT_PORTABLE_TEST_ASSERT(context, f.irq && f.via.DebugReadByte(10) == value && (f.via.GetOutput() & kCB1));
		f.Tick(4 * half);
		AT_PORTABLE_TEST_ASSERT(context, f.via.DebugReadByte(10) == value && (f.via.GetOutput() & kCB1));
	}
	return true;
}

bool ATTestEmulationVIAShiftSampleTiming(ATPortableTestContext& context) {
	Machine f; f.via.WriteByte(11, 3 << 2); f.via.WriteByte(10, 0);
	f.via.SetCB1Input(false); f.via.SetCB2Input(false); f.via.SetCB1Input(true);
	AT_PORTABLE_TEST_ASSERT(context, f.via.DebugReadByte(10) == 0);
	f.via.SetCB2Input(true); f.Tick(1);
	AT_PORTABLE_TEST_ASSERT(context, f.via.DebugReadByte(10) == 1);
	return true;
}

bool ATTestEmulationVIAShiftReadRestart(ATPortableTestContext& context) {
	Machine f; f.via.WriteByte(11, 3 << 2); f.via.WriteByte(14, 0x84); f.via.WriteByte(10, 0);
	for (unsigned i = 0; i < 4; ++i) f.ExternalBit(true);
	AT_PORTABLE_TEST_ASSERT(context, f.via.ReadByte(10) == 15 && !f.irq);
	for (unsigned i = 0; i < 7; ++i) { f.ExternalBit(false); f.via.DebugReadByte(10); }
	AT_PORTABLE_TEST_ASSERT(context, !f.irq);
	f.ExternalBit(true);
	AT_PORTABLE_TEST_ASSERT(context, f.irq && f.via.DebugReadByte(10) == 1);
	AT_PORTABLE_TEST_ASSERT(context, f.via.ReadByte(10) == 1 && !f.irq);
	return true;
}

bool ATTestEmulationVIAShiftWriteRestart(ATPortableTestContext& context) {
	Machine f; f.via.WriteByte(11, 6 << 2); f.via.WriteByte(14, 0x84); f.via.WriteByte(10, 0xFF);
	f.Tick(4); f.via.WriteByte(10, 0x69); f.Tick(1);
	AT_PORTABLE_TEST_ASSERT(context, (f.via.GetOutput() & kCB1) && !f.irq);
	for (unsigned bit = 0; bit < 8; ++bit) {
		f.Tick(1);
		AT_PORTABLE_TEST_ASSERT(context, bool(f.via.GetOutput() & kATVIAOutputBit_CB2) == bool(0x69 & (0x80 >> bit)));
		AT_PORTABLE_TEST_ASSERT(context, !f.irq);
		f.Tick(1);
	}
	AT_PORTABLE_TEST_ASSERT(context, f.irq && f.via.ReadByte(10) == 0x69 && !f.irq);
	f.Tick(17);
	AT_PORTABLE_TEST_ASSERT(context, f.irq);
	return true;
}

bool ATTestEmulationVIAShiftFreeRun(ATPortableTestContext& context) {
	Machine f; f.via.WriteByte(8, 1); f.via.WriteByte(11, 4 << 2);
	f.via.WriteByte(14, 0x84); f.via.WriteByte(10, 0xA6);
	for (unsigned bit = 0; bit < 80; ++bit) {
		f.Tick(3);
		AT_PORTABLE_TEST_ASSERT(context, !(f.via.GetOutput() & kCB1) && bool(f.via.GetOutput() & kATVIAOutputBit_CB2) == bool(0xA6 & (0x80 >> (bit & 7))));
		f.Tick(3);
		AT_PORTABLE_TEST_ASSERT(context, (f.via.GetOutput() & kCB1) && !f.irq && !(f.via.DebugReadByte(13) & 4));
	}
	return true;
}

bool ATTestEmulationVIAShiftPinOwnership(ATPortableTestContext& context) {
	Machine f; f.via.WriteByte(12, 0xC0);
	AT_PORTABLE_TEST_ASSERT(context, !(f.via.GetOutput() & kATVIAOutputBit_CB2));
	f.via.WriteByte(11, 3 << 2); f.via.WriteByte(10, 0); f.via.WriteByte(14, 0x88);
	AT_PORTABLE_TEST_ASSERT(context, !f.via.IsCB1OutputEnabled());
	f.via.SetCB2Input(false); f.via.SetCB2Input(true);
	AT_PORTABLE_TEST_ASSERT(context, (f.via.GetOutput() & kATVIAOutputBit_CB2) && !f.irq);
	f.via.WriteByte(11, 7 << 2); f.via.WriteByte(10, 0x80); f.via.SetCB1Input(false);
	f.via.WriteByte(12, 0xA0); f.via.WriteByte(0, 0); f.Tick(2);
	AT_PORTABLE_TEST_ASSERT(context, f.via.GetOutput() & kATVIAOutputBit_CB2);
	f.via.WriteByte(12, 0xC0);
	AT_PORTABLE_TEST_ASSERT(context, f.via.GetOutput() & kATVIAOutputBit_CB2);
	f.via.WriteByte(11, 0);
	AT_PORTABLE_TEST_ASSERT(context, !(f.via.GetOutput() & kATVIAOutputBit_CB2));
	return true;
}

bool ATTestEmulationVIAShiftCB1Interrupt(ATPortableTestContext& context) {
	for (unsigned positive : {0, 1}) {
		Machine f; f.via.WriteByte(12, uint8(positive << 4)); f.via.WriteByte(11, 6 << 2);
		f.via.WriteByte(14, 0x90); f.via.WriteByte(10, 0);
		f.via.SetCB1Input(false); f.via.SetCB1Input(true);
		AT_PORTABLE_TEST_ASSERT(context, !f.irq); // CB1 belongs to the internal clock
		f.Tick(2);
		AT_PORTABLE_TEST_ASSERT(context, f.irq == !positive);
		if (positive) f.Tick(1);
		AT_PORTABLE_TEST_ASSERT(context, f.irq);
		f.via.ReadByte(0);
		AT_PORTABLE_TEST_ASSERT(context, !f.irq);
	}
	return true;
}

bool ATTestEmulationVIAShiftLoopback(ATPortableTestContext& context) {
	for (unsigned mode : {5, 6}) for (unsigned value = 0; value < 256; ++value) {
		Machine tx; ATVIA6522Emulator rx; rx.Init(&tx.scheduler);
		rx.WriteByte(11, 3 << 2); rx.WriteByte(10, 0);
		tx.onOutput = [&](uint32 pins) { rx.SetCB2Input(bool(pins & kATVIAOutputBit_CB2)); rx.SetCB1Input(bool(pins & kCB1)); };
		tx.via.WriteByte(8, 1); tx.via.WriteByte(11, uint8(mode << 2)); tx.via.WriteByte(10, uint8(value));
		tx.Tick(mode == 5 ? 49 : 18);
		AT_PORTABLE_TEST_ASSERT(context, rx.DebugReadByte(10) == value && (rx.DebugReadByte(13) & 4));
	}
	return true;
}

bool ATTestEmulationVIAShiftTimerIRQ(ATPortableTestContext& context) {
	Machine f; f.via.WriteByte(11, 5 << 2); f.via.WriteByte(14, 0xA4); f.Timer(0x200); f.via.WriteByte(10, 0xA6);
	f.Tick(6);
	AT_PORTABLE_TEST_ASSERT(context, f.irq && (f.via.DebugReadByte(13) & 0x24) == 0x20);
	f.Tick(26);
	AT_PORTABLE_TEST_ASSERT(context, (f.via.DebugReadByte(13) & 0x24) == 0x24);
	f.via.ReadByte(8);
	AT_PORTABLE_TEST_ASSERT(context, f.irq && (f.via.DebugReadByte(13) & 0x24) == 4);
	f.via.WriteByte(13, 4); f.Tick(40);
	AT_PORTABLE_TEST_ASSERT(context, !f.irq);
	f.via.ReadByte(10); f.Tick(32);
	AT_PORTABLE_TEST_ASSERT(context, f.irq && !(f.via.DebugReadByte(13) & 0x20));
	return true;
}

bool ATTestEmulationVIAShiftReset(ATPortableTestContext& context) {
	for (unsigned mode = 1; mode < 8; ++mode) {
		Machine f; f.via.WriteByte(11, uint8(mode << 2)); f.via.WriteByte(14, 0x84); f.via.WriteByte(10, 0xA6);
		f.via.SetCB1Input(false); f.via.SetCB1Input(true); f.Tick(5);
		f.via.WriteByte(11, 0); const auto data = f.via.DebugReadByte(10); f.Tick(50);
		AT_PORTABLE_TEST_ASSERT(context, !f.irq && f.via.DebugReadByte(10) == data && !(f.via.GetOutput() & kCB1));
		f.via.WriteByte(11, uint8(mode << 2)); f.via.WriteByte(10, 0xA6); f.via.Reset(); f.Tick(50);
		AT_PORTABLE_TEST_ASSERT(context, !f.irq && !f.via.DebugReadByte(10) && f.via.GetOutput() == 0x3FFFF);
		f.via.WriteByte(11, uint8(mode << 2)); f.via.WriteByte(10, 0xA6); const auto count = f.edges.size();
		f.via.Shutdown(); f.via.Shutdown(); f.Tick(50);
		AT_PORTABLE_TEST_ASSERT(context, f.edges.size() == count);
	}
	return true;
}

bool ATTestEmulationVIAShiftSnapshot(ATPortableTestContext& context) {
	for (unsigned mode = 1; mode < 8; ++mode) for (unsigned phase : {0, 1, 2, 3, 4, 7, 15, 17, 18, 19, 32, 33, 63, 64, 65, 73, 74}) {
		Machine a, b; a.via.WriteByte(11, uint8(mode << 2)); a.via.WriteByte(14, 0xA4);
		a.Timer(0x102); a.via.WriteByte(10, 0xA6); a.via.SetCB2Input(false);
		a.via.SetCB1Input(false); a.via.SetCB1Input(true); a.Tick(phase);
		auto saved = RoundTrip(*a.via.SaveState());
		b.Tick(1234); b.via.WriteByte(11, 6 << 2); b.via.WriteByte(10, 0xFF);
		b.via.LoadState(saved); b.via.LoadState(saved);
		for (unsigned step = 0; step < 100; ++step) {
			AT_PORTABLE_TEST_ASSERT(context, a.via.GetOutput() == b.via.GetOutput() && a.irq == b.irq && a.Counter() == b.Counter() && a.via.DebugReadByte(10) == b.via.DebugReadByte(10) && a.via.DebugReadByte(13) == b.via.DebugReadByte(13));
			if (a.irq) { a.via.ReadByte(8); b.via.ReadByte(8); a.via.ReadByte(10); b.via.ReadByte(10); }
			a.via.SetCB2Input(bool(step & 8)); b.via.SetCB2Input(bool(step & 8));
			a.via.SetCB1Input(bool(step & 2)); b.via.SetCB1Input(bool(step & 2));
			a.Tick(1); b.Tick(1);
		}
	}
	return true;
}

bool ATTestEmulationVIAShiftPendingSample(ATPortableTestContext& context) {
	for (unsigned action = 0; action < 5; ++action) {
		Machine f; f.via.WriteByte(11, 3 << 2); f.via.WriteByte(14, 0x84); f.via.WriteByte(10, 0);
		for (unsigned i = 0; i < 7; ++i) f.ExternalBit(false);
		f.via.SetCB1Input(false); f.via.SetCB2Input(true); f.via.SetCB1Input(true);
		if (action == 0) f.via.ReadByte(10);
		if (action == 1) f.via.WriteByte(10, 0xA6);
		if (action == 2) f.via.WriteByte(11, 0);
		if (action == 3) f.via.Reset();
		if (action == 4) f.via.Shutdown();
		f.Tick(20);
		AT_PORTABLE_TEST_ASSERT(context, !f.irq && f.via.DebugReadByte(10) == (action == 1 ? 0xA6 : 0));
	}
	return true;
}

bool ATTestEmulationVIAShiftClockChanges(ATPortableTestContext& context) {
	Machine f; f.via.WriteByte(8, 1); f.via.WriteByte(11, 4 << 2); f.via.WriteByte(10, 0xA6);
	AT_PORTABLE_TEST_ASSERT(context, f.via.IsCB1OutputEnabled());
	f.Tick(3);
	AT_PORTABLE_TEST_ASSERT(context, !(f.via.GetOutput() & kCB1));
	f.via.WriteByte(8, 7); // current half cycle finishes; the next uses the latch
	f.Tick(3);
	AT_PORTABLE_TEST_ASSERT(context, f.via.GetOutput() & kCB1);
	f.via.WriteByte(9, 0x12); // timer counter reload does not move the serial phase
	f.Tick(8);
	AT_PORTABLE_TEST_ASSERT(context, f.via.GetOutput() & kCB1);
	f.Tick(1);
	AT_PORTABLE_TEST_ASSERT(context, !(f.via.GetOutput() & kCB1));
	f.via.WriteByte(11, (4 << 2) | 0x20); // PB6 clocks T2; serial still uses PHI2.
	f.Timer(5); f.via.WriteByte(10, 0xA6); f.Tick(8);
	AT_PORTABLE_TEST_ASSERT(context, f.Counter() == 5 && !(f.via.GetOutput() & kCB1));
	f.Tick(1);
	AT_PORTABLE_TEST_ASSERT(context, f.via.GetOutput() & kCB1); // existing phase survives
	f.Pulse();
	AT_PORTABLE_TEST_ASSERT(context, f.Counter() == 4);
	return true;
}

bool ATTestEmulationVIAShiftDividerResume(ATPortableTestContext& context) {
	for (unsigned mode : {1, 5}) {
		Machine f; const uint64 start = f.scheduler.GetTick64();
		f.via.WriteByte(8, 7); f.via.WriteByte(11, uint8(mode << 2));
		f.via.WriteByte(10, 0xA6); f.Tick(mode == 1 ? 145 : 144);
		AT_PORTABLE_TEST_ASSERT(context, f.via.DebugReadByte(13) & 4);
		f.Tick(5); f.via.ReadByte(10);
		const unsigned delay = 9 - unsigned((f.scheduler.GetTick64() - start) % 9);
		f.Tick(delay - 1);
		AT_PORTABLE_TEST_ASSERT(context, f.via.GetOutput() & kCB1);
		f.Tick(1);
		AT_PORTABLE_TEST_ASSERT(context, !(f.via.GetOutput() & kCB1));
	}
	return true;
}
