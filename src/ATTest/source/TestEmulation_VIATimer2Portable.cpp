// R6522 timer contract: timed N+2 cycles, or N+1 negative PB6 transitions.
// Rockwell 1981 databook, R6522 TIMER 2; Compute Jan/Feb 1980 pulse experiment.
#include <at/attest/portabletest.h>
#include "viaportablefixture.h"
using namespace VIAPortable;

bool ATTestEmulationVIATimer2Counter(ATPortableTestContext& context) {
	for (unsigned n : {0, 1, 7, 255, 256, 65535}) {
		Machine f; f.via.WriteByte(14, 0xA0); f.Timer(uint16(n));
		AT_PORTABLE_TEST_ASSERT(context, f.Counter() == n && !f.irq);
		f.Tick(1);
		AT_PORTABLE_TEST_ASSERT(context, f.Counter() == n && !f.irq);
		f.Tick(n);
		AT_PORTABLE_TEST_ASSERT(context, f.Counter() == 0 && !f.irq);
		f.Tick(1);
		AT_PORTABLE_TEST_ASSERT(context, f.Counter() == 0xFFFF && f.irq);
		f.Tick(259);
		AT_PORTABLE_TEST_ASSERT(context, f.Counter() == 0xFEFC);
	}
	return true;
}

bool ATTestEmulationVIATimer2Interrupt(ATPortableTestContext& context) {
	Machine f; f.Timer(0); f.Tick(2);
	AT_PORTABLE_TEST_ASSERT(context, !f.irq && f.via.DebugReadByte(13) == 0x20);
	f.via.WriteByte(14, 0xA0); f.via.ReadByte(9); f.via.DebugReadByte(8);
	AT_PORTABLE_TEST_ASSERT(context, f.irq && f.via.ReadByte(13) == 0xA0);
	AT_PORTABLE_TEST_ASSERT(context, f.via.ReadByte(8) == 0xFF && !f.irq);
	f.Tick(131080);
	AT_PORTABLE_TEST_ASSERT(context, !f.irq && !(f.via.DebugReadByte(13) & 0x20));
	f.via.WriteByte(9, 0); f.Tick(2);
	AT_PORTABLE_TEST_ASSERT(context, f.irq);
	f.via.WriteByte(13, 0x20); f.Tick(65538);
	AT_PORTABLE_TEST_ASSERT(context, !f.irq);
	return true;
}

bool ATTestEmulationVIATimer2Reload(ATPortableTestContext& context) {
	Machine f; f.via.WriteByte(14, 0xA0); f.Timer(5); f.Tick(1);
	f.via.WriteByte(8, 0xAA);
	AT_PORTABLE_TEST_ASSERT(context, f.Counter() == 5);
	f.Tick(5);
	AT_PORTABLE_TEST_ASSERT(context, f.Counter() == 0 && !f.irq);
	f.via.WriteByte(9, 1);
	AT_PORTABLE_TEST_ASSERT(context, f.Counter() == 0x1AA);
	f.Tick(0x1AB);
	AT_PORTABLE_TEST_ASSERT(context, !f.irq && f.Counter() == 0);
	f.Tick(1); f.via.WriteByte(8, 7);
	AT_PORTABLE_TEST_ASSERT(context, f.irq && f.Counter() == 0xFFFF);
	f.via.WriteByte(9, 0); f.Tick(8);
	AT_PORTABLE_TEST_ASSERT(context, !f.irq);
	f.Tick(1);
	AT_PORTABLE_TEST_ASSERT(context, f.irq);
	return true;
}

bool ATTestEmulationVIATimer2Pulse(ATPortableTestContext& context) {
	for (unsigned n : {0, 1, 7, 255, 256, 1023}) {
		Machine f; f.via.SetPortBInput(0x40); f.via.WriteByte(11, 0x20);
		f.via.WriteByte(14, 0xA0); f.Timer(uint16(n)); f.Tick(10000);
		AT_PORTABLE_TEST_ASSERT(context, f.Counter() == n && !f.irq);
		for (unsigned i = 0; i < n; ++i) {
			f.Pulse(); f.via.SetPortBInput(0, 0x40);
			AT_PORTABLE_TEST_ASSERT(context, !f.irq && f.Counter() == n - i - 1);
		}
		f.Pulse();
		AT_PORTABLE_TEST_ASSERT(context, f.irq && f.Counter() == 0xFFFF);
		f.via.ReadByte(8);
		for (unsigned i = 0; i < 65537; ++i) f.Pulse();
		AT_PORTABLE_TEST_ASSERT(context, !f.irq);
	}
	return true;
}

bool ATTestEmulationVIATimer2PulsePins(ATPortableTestContext& context) {
	Machine f; f.via.SetPortBInput(0x40); f.via.WriteByte(11, 0x20); f.Timer(3);
	f.via.WriteByte(2, 0x40); // DDR exposes the low ORB latch: one falling pin edge.
	AT_PORTABLE_TEST_ASSERT(context, f.Counter() == 2);
	f.Pulse();
	AT_PORTABLE_TEST_ASSERT(context, f.Counter() == 2); // external input is masked
	f.via.WriteByte(0, 0x40); f.via.WriteByte(0, 0);
	AT_PORTABLE_TEST_ASSERT(context, f.Counter() == 1);
	f.via.WriteByte(0, 0x40); f.via.WriteByte(2, 0);
	AT_PORTABLE_TEST_ASSERT(context, f.Counter() == 0);
	f.via.SetPortBInput(0x20, 0x20); f.Tick(20);
	AT_PORTABLE_TEST_ASSERT(context, f.Counter() == 0);
	f.Pulse();
	AT_PORTABLE_TEST_ASSERT(context, f.via.DebugReadByte(13) & 0x20);
	return true;
}

bool ATTestEmulationVIATimer2Modes(ATPortableTestContext& context) {
	Machine f; f.via.SetPortBInput(0x40); f.via.WriteByte(14, 0xA0); f.Timer(10);
	f.Tick(5); const auto count = f.Counter(); f.via.WriteByte(11, 0x20); f.Tick(100);
	AT_PORTABLE_TEST_ASSERT(context, count == 6 && f.Counter() == count && !f.irq);
	f.Pulse(); f.via.WriteByte(11, 0); f.Tick(5);
	AT_PORTABLE_TEST_ASSERT(context, f.Counter() == 0 && !f.irq);
	f.Tick(1);
	AT_PORTABLE_TEST_ASSERT(context, f.irq);
	return true;
}

bool ATTestEmulationVIATimer2InterruptOR(ATPortableTestContext& context) {
	Machine f; f.via.WriteByte(14, 0xE0); f.Timer(0);
	f.via.WriteByte(4, 0); f.via.WriteByte(5, 0); f.Tick(2);
	AT_PORTABLE_TEST_ASSERT(context, f.irq && f.via.DebugReadByte(13) == 0xE0);
	f.via.ReadByte(8);
	AT_PORTABLE_TEST_ASSERT(context, f.irq && f.via.DebugReadByte(13) == 0xC0);
	f.via.ReadByte(4);
	AT_PORTABLE_TEST_ASSERT(context, !f.irq);
	return true;
}

bool ATTestEmulationVIATimer2Reset(ATPortableTestContext& context) {
	Machine f; f.via.WriteByte(14, 0xA0); f.Timer(5); f.via.Reset(); f.Tick(20);
	AT_PORTABLE_TEST_ASSERT(context, !f.irq && f.Counter() == 0 && !f.via.DebugReadByte(13));
	f.Timer(5); f.via.Shutdown(); f.via.Shutdown(); f.Tick(20);
	AT_PORTABLE_TEST_ASSERT(context, !f.irq && !f.via.DebugReadByte(13));
	return true;
}

bool ATTestEmulationVIATimer2Snapshot(ATPortableTestContext& context) {
	for (unsigned mode : {0, 0x20}) for (unsigned phase : {0, 1, 2, 7, 9}) {
		Machine a, b; a.via.WriteByte(11, uint8(mode)); a.via.WriteByte(14, 0xA0);
		a.Timer(7); a.Tick(phase); auto saved = RoundTrip(*a.via.SaveState());
		b.Tick(1234); b.Timer(1); b.via.LoadState(saved); b.via.LoadState(saved);
		for (unsigned i = 0; i < 30; ++i) {
			AT_PORTABLE_TEST_ASSERT(context, a.Counter() == b.Counter() && a.irq == b.irq && a.via.DebugReadByte(13) == b.via.DebugReadByte(13));
			if (i & 1) { a.Pulse(); b.Pulse(); }
			if (a.irq) { a.via.ReadByte(8); b.via.ReadByte(8); }
			a.Tick(1); b.Tick(1);
		}
	}
	return true;
}

bool ATTestEmulationVIATimer2SerialDivider(ATPortableTestContext& context) {
	// The T2 low byte reloads via $FF in modes 1/4/5. Its borrow still reaches
	// the high byte, so the ordinary T2 IRQ is independent of the SR IRQ.
	for (unsigned mode : {1, 4, 5}) for (unsigned low : {0, 1, 7, 255}) for (unsigned high : {0, 1, 2}) {
		Machine f; f.via.WriteByte(11, uint8(mode << 2)); f.via.WriteByte(14, 0xA0);
		f.Timer(uint16(low | high << 8)); f.Tick(low + high * (low + 2) + 1);
		AT_PORTABLE_TEST_ASSERT(context, !f.irq && f.Counter() == 0);
		f.Tick(1);
		AT_PORTABLE_TEST_ASSERT(context, f.irq && f.Counter() == 0xFFFF);
		f.via.ReadByte(8); f.Tick(131080);
		AT_PORTABLE_TEST_ASSERT(context, !f.irq);
	}
	return true;
}

bool ATTestEmulationVIATimer2DividerModes(ATPortableTestContext& context) {
	Machine f; f.via.WriteByte(11, 5 << 2); f.Timer(0x100); f.Tick(2);
	AT_PORTABLE_TEST_ASSERT(context, f.Counter() == 0x00FF); // low reload is pending
	f.via.SetPortBInput(0x40); f.via.WriteByte(11, (5 << 2) | 0x20);
	f.Pulse(); f.Tick(100);
	AT_PORTABLE_TEST_ASSERT(context, f.Counter() == 0x00FE);
	f.via.WriteByte(11, 5 << 2); f.Tick(1);
	AT_PORTABLE_TEST_ASSERT(context, f.Counter() == 0x00FD); // no stale low reload
	return true;
}
