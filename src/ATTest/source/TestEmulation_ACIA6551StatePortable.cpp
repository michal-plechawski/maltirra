#include <at/attest/portabletest.h>
#include "acia6551portablefixture.h"
using namespace ACIA6551Portable;

bool ATTestEmulationACIA6551ReceiveBusy(ATPortableTestContext& context) {
	Machine f; f.Enable(); f.chip.ReceiveByte(0xA6, 19200); f.Fast(100); f.chip.ReceiveByte(0x69, 19200); f.Fast(900);
	AT_PORTABLE_TEST_ASSERT(context, f.chip.ReadByte(0) == 0xA6 && !(f.Status() & 4));
	f.Fast(1000); AT_PORTABLE_TEST_ASSERT(context, !(f.Status() & 8));
	return true;
}

bool ATTestEmulationACIA6551ReceiveQueue(ATPortableTestContext& context) {
	Machine f; std::deque<uint8> queue {0xA6,0x69,0x37,0xE3};
	f.onReady = [&] { if (!queue.empty()) { const auto b = queue.front(); queue.pop_front(); f.chip.ReceiveByte(b,19200); } };
	f.Enable();
	for (unsigned value : {0xA6,0x69,0x37,0xE3}) {
		f.Fast(1000);
		AT_PORTABLE_TEST_ASSERT(context, f.irq && f.chip.ReadByte(0) == value);
		f.chip.ReadByte(1);
	}
	AT_PORTABLE_TEST_ASSERT(context, queue.empty() && f.chip.IsReceiveReady());
	return true;
}

bool ATTestEmulationACIA6551Poll(ATPortableTestContext& context) {
	Machine f; f.Enable();
	AT_PORTABLE_TEST_ASSERT(context, f.ready.size() == 1);
	for (unsigned period = 30; period < 185; ++period) {
		const auto count = f.ready.size(); const auto n = period < 180 ? period : 180;
		f.Slow(n - 1); AT_PORTABLE_TEST_ASSERT(context, f.ready.size() == count); f.Slow(1);
		AT_PORTABLE_TEST_ASSERT(context, f.ready.size() == count + 1);
	}
	f.chip.WriteByte(2, 8); const auto count = f.ready.size(); f.Slow(1000);
	AT_PORTABLE_TEST_ASSERT(context, f.ready.size() == count);
	f.chip.WriteByte(2, 9);
	AT_PORTABLE_TEST_ASSERT(context, f.ready.size() == count + 1);
	return true;
}

bool ATTestEmulationACIA6551Shutdown(ATPortableTestContext& context) {
	Machine f; f.Enable(); f.chip.WriteByte(0, 0xA6); f.chip.ReceiveByte(0x69, 19200); f.Fast(100);
	f.chip.Shutdown(); f.chip.Shutdown(); const auto count = f.ready.size(); f.Fast(3000); f.Slow(1000);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.empty() && f.ready.size() == count && !f.irq && !f.chip.IsReceiveReady());
	return true;
}

bool ATTestEmulationACIA6551CallbackReset(ATPortableTestContext& context) {
	Machine a; a.onReady = [&] { a.chip.Reset(); }; a.Enable(); a.Slow(1000);
	AT_PORTABLE_TEST_ASSERT(context, !a.chip.IsReceiveReady() && a.ready.size() == 1);
	Machine b; b.Enable(); b.chip.WriteByte(0,0xA6); b.chip.WriteByte(0,0x69);
	b.onTransmit = [&](uint8,uint32) { b.chip.Reset(); }; b.Fast(3000);
	AT_PORTABLE_TEST_ASSERT(context, b.tx.size() == 1 && b.Status() == 0x10);
	Machine c; c.Enable(); c.chip.ReceiveByte(0xA6,19200);
	c.onReady = [&] { c.chip.Shutdown(); }; c.Fast(1000); const auto count = c.ready.size(); c.Slow(1000);
	AT_PORTABLE_TEST_ASSERT(context, c.ready.size() == count && !c.chip.IsReceiveReady());
	return true;
}

bool ATTestEmulationACIA6551Loopback(ATPortableTestContext& context) {
	Machine tx; ATACIA6551Emulator rx; rx.Init(&tx.clock,&tx.slow); rx.Reset();
	rx.SetDCD(true,false); rx.SetDSR(true,false); rx.WriteByte(2,9); rx.WriteByte(3,0x1F);
	tx.onTransmit = [&](uint8 b,uint32 rate) { rx.ReceiveByte(b,rate); }; tx.Enable();
	for (unsigned value = 0; value < 256; ++value) {
		tx.chip.WriteByte(0,uint8(value)); tx.Fast(2000);
		AT_PORTABLE_TEST_ASSERT(context, (rx.DebugReadByte(1) & 8) && rx.ReadByte(0) == value);
		rx.ReadByte(1);
	}
	return true;
}

bool ATTestEmulationACIA6551SnapshotTX(ATPortableTestContext& context) {
	for (unsigned phase : {0,1,500,999,1000,1001,1999,2000}) {
		Machine a,b; a.Enable(5); a.chip.WriteByte(0,0xA6); a.chip.WriteByte(0,0x69); a.Fast(phase);
		auto saved = RoundTrip(*a.chip.SaveState()); a.tx.clear(); b.Fast(1234); b.chip.LoadState(saved); b.chip.LoadState(saved); b.tx.clear();
		for (unsigned i = 0; i < 2100; ++i) {
			AT_PORTABLE_TEST_ASSERT(context, a.Status() == b.Status() && a.irq == b.irq && a.tx.size() == b.tx.size());
			if (!a.tx.empty()) AT_PORTABLE_TEST_ASSERT(context, a.tx.back().data == b.tx.back().data && a.tx.back().baud == b.tx.back().baud);
			if (a.irq) { a.chip.ReadByte(1); b.chip.ReadByte(1); }
			a.Fast(1); b.Fast(1);
		}
	}
	return true;
}

bool ATTestEmulationACIA6551SnapshotRX(ATPortableTestContext& context) {
	for (unsigned phase : {0,1,500,999,1000}) {
		Machine a,b; a.Enable(); a.chip.ReceiveByte(0xA6,9600); a.Fast(phase);
		auto saved = RoundTrip(*a.chip.SaveState()); b.Fast(1234); b.Enable(); b.chip.ReceiveByte(0x69,19200); b.chip.LoadState(saved); b.chip.LoadState(saved);
		for (unsigned i = 0; i < 1100; ++i) {
			AT_PORTABLE_TEST_ASSERT(context, a.Status() == b.Status() && a.irq == b.irq && a.chip.IsReceiveReady() == b.chip.IsReceiveReady());
			if (a.Status() & 8) {
				AT_PORTABLE_TEST_ASSERT(context, a.chip.ReadByte(0) == b.chip.ReadByte(0));
				a.chip.ReadByte(1); b.chip.ReadByte(1);
			}
			a.Fast(1); b.Fast(1);
		}
	}
	return true;
}

bool ATTestEmulationACIA6551SnapshotPoll(ATPortableTestContext& context) {
	Machine a,b; a.Enable(); a.Slow(13); auto saved = RoundTrip(*a.chip.SaveState());
	b.Slow(1234); b.chip.LoadState(saved);
	AT_PORTABLE_TEST_ASSERT(context, b.ready.empty()); // loading must not consume input
	a.ready.clear();
	for (unsigned i = 0; i < 1000; ++i) {
		AT_PORTABLE_TEST_ASSERT(context, a.ready.size() == b.ready.size());
		a.Slow(1); b.Slow(1);
	}
	return true;
}

bool ATTestEmulationACIA6551SnapshotPins(ATPortableTestContext& context) {
	Machine a,b; a.Enable(); auto saved = RoundTrip(*a.chip.SaveState());
	b.chip.SetDCD(false,false); b.chip.SetDSR(false,false); b.chip.LoadState(saved);
	AT_PORTABLE_TEST_ASSERT(context, (b.Status() & 0x60) == 0x60 && !b.irq);
	b.chip.LoadState(nullptr);
	AT_PORTABLE_TEST_ASSERT(context, b.Status() == 0x70 && !b.chip.ReadByte(2) && !b.chip.ReadByte(3));
	return true;
}

bool ATTestEmulationACIA6551SnapshotEcho(ATPortableTestContext& context) {
	for (unsigned phase : {1000,1025,1049}) {
		Machine a,b; a.Enable(0x11); a.chip.ReceiveByte(0x69,19200); a.Fast(phase);
		auto saved = RoundTrip(*a.chip.SaveState()); b.Fast(1234); b.chip.LoadState(saved);
		for (unsigned i = 0; i < 100; ++i) {
			AT_PORTABLE_TEST_ASSERT(context, a.Status() == b.Status() && a.tx.size() == b.tx.size());
			if (!a.tx.empty()) AT_PORTABLE_TEST_ASSERT(context, a.tx.back().data == b.tx.back().data && a.tx.back().baud == b.tx.back().baud);
			a.Fast(1); b.Fast(1);
		}
	}
	return true;
}

bool ATTestEmulationACIA6551SnapshotModem(ATPortableTestContext& context) {
	Machine a,b; a.Enable(); a.chip.SetDSR(false,true); a.chip.SetDSR(true,true);
	auto saved = RoundTrip(*a.chip.SaveState()); b.chip.LoadState(saved);
	AT_PORTABLE_TEST_ASSERT(context, a.irq && b.irq && a.Status() == b.Status());
	AT_PORTABLE_TEST_ASSERT(context, a.chip.ReadByte(1) == b.chip.ReadByte(1) && a.irq && b.irq);
	AT_PORTABLE_TEST_ASSERT(context, a.chip.ReadByte(1) == b.chip.ReadByte(1) && !a.irq && !b.irq);
	Machine c; c.Enable(); c.chip.ReceiveByte(0x69,19200); c.Fast(1000); c.chip.SetDSR(false,true); c.chip.WriteByte(1,0);
	AT_PORTABLE_TEST_ASSERT(context, c.irq && (c.Status() & 0x48) == 0x48);
	c.chip.ReadByte(1);
	AT_PORTABLE_TEST_ASSERT(context, !c.irq);
	return true;
}

bool ATTestEmulationACIA6551CallbackQueue(ATPortableTestContext& context) {
	Machine f; f.Enable(); unsigned count = 0;
	f.onTransmit = [&](uint8,uint32) { if (++count < 3) f.chip.WriteByte(0,uint8(0x69 + count)); };
	f.chip.WriteByte(0,0xA6); f.Fast(4000);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.size() == 3 && f.tx[1].data == 0x6A && f.tx[2].data == 0x6B);
	Machine g; g.Enable(); g.onIRQ = [&](bool v) { if (v) g.chip.Reset(); };
	g.chip.ReceiveByte(0x69,19200); g.Fast(1000); g.Slow(1000);
	AT_PORTABLE_TEST_ASSERT(context, g.Status() == 0x10 && !g.irq && !g.chip.IsReceiveReady());
	Machine h; h.Enable(); h.chip.SetDSR(false,true); h.chip.SetDSR(true,true);
	h.onIRQ = [&](bool v) { if (!v) h.chip.Shutdown(); }; h.chip.ReadByte(1);
	AT_PORTABLE_TEST_ASSERT(context, !h.irq && !(h.Status() & 0x80) && !h.chip.IsReceiveReady());
	return true;
}

bool ATTestEmulationACIA6551Duplex(ATPortableTestContext& context) {
	Machine a; ATACIA6551Emulator b; b.Init(&a.clock,&a.slow); b.SetDCD(true,false); b.SetDSR(true,false);
	b.WriteByte(2,5); b.WriteByte(3,0x1F); a.Enable(5);
	a.onTransmit = [&](uint8 value,uint32 rate) { b.ReceiveByte(value,rate); };
	b.SetTransmitFn([&](uint8 value,uint32 rate) { a.chip.ReceiveByte(value,rate); });
	a.chip.WriteByte(0,0xA6); b.WriteByte(0,0x69); a.Fast(2000);
	AT_PORTABLE_TEST_ASSERT(context, a.irq && (b.DebugReadByte(1) & 0x80) && a.chip.ReadByte(0) == 0x69 && b.ReadByte(0) == 0xA6);
	a.chip.ReadByte(1); b.ReadByte(1);
	AT_PORTABLE_TEST_ASSERT(context, !a.irq && !(b.DebugReadByte(1) & 0x80));
	return true;
}

bool ATTestEmulationACIA6551UnwiredModem(ATPortableTestContext& context) {
	// BlackBox and MIO supply modem status through their PIA, without calling
	// the ACIA DCD/DSR setters. They must still receive the ACIA's data IRQ.
	Machine f; bool irq = false; ATACIA6551Emulator chip;
	chip.Init(&f.clock,&f.slow); chip.SetInterruptFn([&](bool v) { irq = v; });
	chip.WriteByte(2,9); chip.WriteByte(3,0x1F); chip.ReceiveByte(0x69,19200); f.Fast(1000);
	AT_PORTABLE_TEST_ASSERT(context, irq && (chip.DebugReadByte(1) & 0xE0) == 0x80 && chip.ReadByte(0) == 0x69);
	chip.ReadByte(1); chip.SetDCD(false,true);
	AT_PORTABLE_TEST_ASSERT(context, irq && (chip.DebugReadByte(1) & 0x20));
	chip.ReadByte(1); chip.ReceiveByte(0x37,19200); f.Fast(1000);
	AT_PORTABLE_TEST_ASSERT(context, !irq); // an explicitly disconnected carrier suppresses RX IRQ
	return true;
}
