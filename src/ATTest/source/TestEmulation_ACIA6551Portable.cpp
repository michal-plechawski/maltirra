// Classic Rockwell R6551 register/format contract (1984 databook, 2-118..128).
// Bytes enter at frame start and leave at frame completion; tests use PHI2 cycles.
#include <at/attest/portabletest.h>
#include "acia6551portablefixture.h"
using namespace ACIA6551Portable;

bool ATTestEmulationACIA6551Reset(ATPortableTestContext& context) {
	Machine f; f.Enable(); f.chip.WriteByte(0, 0xA6); f.chip.ReceiveByte(0x69, 19200); f.Fast(100);
	f.chip.Reset(); f.Fast(3000); f.Slow(1000);
	AT_PORTABLE_TEST_ASSERT(context, f.Status() == 0x10 && !f.irq && !f.chip.IsReceiveReady());
	AT_PORTABLE_TEST_ASSERT(context, !f.chip.ReadByte(2) && !f.chip.ReadByte(3) && f.tx.empty());
	AT_PORTABLE_TEST_ASSERT(context, !f.controls.empty() && f.controls.back() == std::make_pair(false, false));
	return true;
}

bool ATTestEmulationACIA6551RegisterAliases(ATPortableTestContext& context) {
	Machine f;
	for (unsigned value = 0; value < 256; ++value) {
		f.chip.WriteByte(6, uint8(value)); f.chip.WriteByte(7, uint8(value));
		AT_PORTABLE_TEST_ASSERT(context, f.chip.DebugReadByte(2) == value && f.chip.ReadByte(10) == value && f.chip.ReadByte(3) == value && f.chip.DebugReadByte(15) == value);
	}
	return true;
}

bool ATTestEmulationACIA6551Transmit(ATPortableTestContext& context) {
	Machine f; f.Enable(); const auto start = f.clock.GetTick64();
	f.chip.WriteByte(0, 0xA6);
	AT_PORTABLE_TEST_ASSERT(context, f.Status() & 0x10);
	f.chip.WriteByte(0, 0x37);
	AT_PORTABLE_TEST_ASSERT(context, !(f.Status() & 0x10));
	f.Fast(999); AT_PORTABLE_TEST_ASSERT(context, f.tx.empty()); f.Fast(1);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.size() == 1 && f.tx[0].data == 0xA6 && f.tx[0].baud == 19200 && f.tx[0].tick == start + 1000 && (f.Status() & 0x10));
	f.Fast(1000);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.size() == 2 && f.tx[1].data == 0x37 && f.tx[1].tick == start + 2000);
	return true;
}

bool ATTestEmulationACIA6551TransmitBuffer(ATPortableTestContext& context) {
	Machine f; f.Enable(); f.chip.WriteByte(0, 0xA6); f.chip.WriteByte(0, 0x37); f.chip.WriteByte(0, 0x69); f.Fast(3000);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.size() == 2 && f.tx[0].data == 0xA6 && f.tx[1].data == 0x69);
	return true;
}

bool ATTestEmulationACIA6551TransmitIRQ(ATPortableTestContext& context) {
	Machine f; f.Enable(5); f.Fast(1000);
	AT_PORTABLE_TEST_ASSERT(context, f.irq && (f.Status() & 0x90) == 0x90);
	f.Fast(3000); f.chip.ReadByte(1);
	AT_PORTABLE_TEST_ASSERT(context, !f.irq);
	f.Fast(1000);
	AT_PORTABLE_TEST_ASSERT(context, f.irq && f.tx.empty());
	f.chip.ReadByte(1); f.chip.WriteByte(0, 0xA6);
	AT_PORTABLE_TEST_ASSERT(context, f.irq); // TDR emptied into the idle shifter
	f.chip.ReadByte(1); f.chip.WriteByte(2, 9); f.Fast(1000);
	AT_PORTABLE_TEST_ASSERT(context, !f.irq && f.tx.size() == 1);
	return true;
}

bool ATTestEmulationACIA6551Receive(ATPortableTestContext& context) {
	Machine f; f.Enable();
	for (unsigned value = 0; value < 256; ++value) {
		f.chip.ReceiveByte(uint8(value), 19200);
		AT_PORTABLE_TEST_ASSERT(context, !f.chip.IsReceiveReady());
		f.Fast(999); AT_PORTABLE_TEST_ASSERT(context, !f.irq && !(f.Status() & 8)); f.Fast(1);
		AT_PORTABLE_TEST_ASSERT(context, f.irq && f.chip.DebugReadByte(0) == value && (f.Status() & 8));
		f.chip.ReadByte(1);
		AT_PORTABLE_TEST_ASSERT(context, !f.irq && (f.Status() & 8));
		AT_PORTABLE_TEST_ASSERT(context, f.chip.ReadByte(0) == value && !(f.Status() & 15));
	}
	return true;
}

bool ATTestEmulationACIA6551ReceiveIRQMask(ATPortableTestContext& context) {
	for (uint8 command : {0, 1, 3, 8, 9, 11}) {
		Machine f; f.Enable(command); f.chip.ReceiveByte(0xA6, 19200); f.Fast(1000);
		AT_PORTABLE_TEST_ASSERT(context, bool(f.Status() & 8) == bool(command & 1));
		AT_PORTABLE_TEST_ASSERT(context, f.irq == ((command & 3) == 1));
	}
	return true;
}

bool ATTestEmulationACIA6551Acknowledge(ATPortableTestContext& context) {
	Machine f; f.Enable(); f.chip.ReceiveByte(0xA6, 19200); f.Fast(1000);
	f.chip.DebugReadByte(0); f.chip.DebugReadByte(1);
	AT_PORTABLE_TEST_ASSERT(context, f.irq && (f.Status() & 8));
	f.chip.ReadByte(0);
	AT_PORTABLE_TEST_ASSERT(context, f.irq && !(f.Status() & 8));
	AT_PORTABLE_TEST_ASSERT(context, (f.chip.ReadByte(1) & 0x80) && !f.irq);
	return true;
}

bool ATTestEmulationACIA6551Overrun(ATPortableTestContext& context) {
	for (bool acknowledge : {false, true}) {
		Machine f; f.Enable(); f.chip.ReceiveByte(0xA6, 19200); f.Fast(1000);
		if (acknowledge) f.chip.ReadByte(1);
		f.chip.ReceiveByte(0x69, 19200); f.Fast(1000);
		AT_PORTABLE_TEST_ASSERT(context, f.irq && (f.Status() & 0x8C) == 0x8C && f.chip.DebugReadByte(0) == 0xA6);
		f.chip.ReadByte(1);
		AT_PORTABLE_TEST_ASSERT(context, !f.irq && (f.Status() & 4));
		AT_PORTABLE_TEST_ASSERT(context, f.chip.ReadByte(0) == 0xA6 && !(f.Status() & 15));
	}
	return true;
}

bool ATTestEmulationACIA6551Framing(ATPortableTestContext& context) {
	for (uint32 baud : {0U, 18240U, 20160U, 18239U, 20161U, 0xFFFFFFFFU}) {
		Machine f; f.Enable(); f.chip.ReceiveByte(0xA6, baud); f.Fast(1000);
		const bool error = baud == 18239 || baud == 20161 || baud == 0xFFFFFFFFU;
		AT_PORTABLE_TEST_ASSERT(context, bool(f.Status() & 2) == error);
		f.chip.ReadByte(1);
		AT_PORTABLE_TEST_ASSERT(context, bool(f.Status() & 2) == error);
		f.chip.ReadByte(0);
		AT_PORTABLE_TEST_ASSERT(context, !(f.Status() & 15));
	}
	return true;
}

bool ATTestEmulationACIA6551BaudRates(ATPortableTestContext& context) {
	const uint32 baud[] = {0,50,75,110,135,150,300,600,1200,1800,2400,3600,4800,7200,9600,19200};
	// 8N1 frames, 1.92MHz PHI2, documented 109.92/134.58 fractional rates.
	const uint32 cycles[] = {0,384000,256000,174672,142666,128000,64000,32000,16000,10667,8000,5333,4000,2667,2000,1000};
	for (unsigned code = 1; code < 16; ++code) {
		Machine f; f.Enable(9, uint8(0x10 | code)); f.chip.WriteByte(0, 0xA6);
		f.Fast(cycles[code] - 1); AT_PORTABLE_TEST_ASSERT(context, f.tx.empty()); f.Fast(1);
		AT_PORTABLE_TEST_ASSERT(context, f.tx.size() == 1 && f.tx[0].baud == baud[code]);
	}
	return true;
}

bool ATTestEmulationACIA6551Formats(ATPortableTestContext& context) {
	const unsigned halfBits[2][2][4] = {{{20,18,16,14},{22,20,18,15}},{{22,20,18,16},{22,22,20,18}}};
	for (unsigned parity = 0; parity < 2; ++parity) for (unsigned stop = 0; stop < 2; ++stop) for (unsigned word = 0; word < 4; ++word) for (unsigned value : {0,0x7F,0x80,0xFF}) {
		Machine f; f.Enable(uint8(9 | parity << 5), uint8(0x1F | word << 5 | stop << 7));
		const unsigned cycles = halfBits[parity][stop][word] * 50;
		f.chip.WriteByte(0, uint8(value)); f.chip.ReceiveByte(uint8(value), 19200);
		f.Fast(cycles - 1); AT_PORTABLE_TEST_ASSERT(context, f.tx.empty() && !(f.Status() & 8)); f.Fast(1);
		AT_PORTABLE_TEST_ASSERT(context, f.tx.size() == 1 && f.tx[0].data == (value & (255 >> word)) && f.chip.ReadByte(0) == (value & (255 >> word)));
	}
	return true;
}

bool ATTestEmulationACIA6551FormatDuringFrame(ATPortableTestContext& context) {
	Machine f; f.Enable(); f.chip.WriteByte(0, 0xFF); f.chip.ReceiveByte(0xFF, 19200); f.Fast(100);
	f.chip.WriteByte(3, 0x7F); f.chip.WriteByte(0, 0xE3); f.Fast(900);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.size() == 1 && f.tx[0].data == 0xFF && f.chip.ReadByte(0) == 0xFF);
	f.chip.ReceiveByte(0xE3, 19200); f.Fast(700);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.size() == 2 && f.tx[1].data == 3 && f.chip.ReadByte(0) == 3);
	return true;
}

bool ATTestEmulationACIA6551ControlLines(ATPortableTestContext& context) {
	Machine f;
	for (uint8 command : {1, 0, 5, 9, 13, 17}) {
		f.chip.WriteByte(2, command);
		AT_PORTABLE_TEST_ASSERT(context, !f.controls.empty() && f.controls.back() == std::make_pair(bool(command & 0x1C), bool(command & 1)));
	}
	f.chip.WriteByte(1, 0xFF);
	AT_PORTABLE_TEST_ASSERT(context, f.controls.back() == std::make_pair(false, false));
	return true;
}

bool ATTestEmulationACIA6551DTR(ATPortableTestContext& context) {
	Machine f; f.Enable(); f.chip.WriteByte(0, 0xA6); f.chip.ReceiveByte(0x69, 19200); f.Fast(100);
	f.chip.WriteByte(2, 8); f.Fast(1000);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.empty() && !f.irq && !f.chip.IsReceiveReady());
	AT_PORTABLE_TEST_ASSERT(context, (f.Status() & 8) && f.chip.ReadByte(0) == 0x69); // already-started RX finishes
	f.chip.ReceiveByte(0x37, 19200); f.Fast(1000);
	AT_PORTABLE_TEST_ASSERT(context, !(f.Status() & 8));
	f.chip.WriteByte(2, 9); f.chip.WriteByte(0, 0x37); f.Fast(1000);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.size() == 1 && f.tx[0].data == 0x37);
	return true;
}

bool ATTestEmulationACIA6551ModemLatch(ATPortableTestContext& context) {
	for (unsigned channel = 0; channel < 2; ++channel) {
		Machine f; f.Enable(); const uint8 mask = channel ? 0x40 : 0x20;
		if (channel) f.chip.SetDSR(false, true); else f.chip.SetDCD(false, true);
		AT_PORTABLE_TEST_ASSERT(context, f.irq && (f.Status() & mask));
		if (channel) f.chip.SetDSR(true, true); else f.chip.SetDCD(true, true);
		AT_PORTABLE_TEST_ASSERT(context, f.Status() & mask);
		AT_PORTABLE_TEST_ASSERT(context, f.chip.ReadByte(1) & mask);
		AT_PORTABLE_TEST_ASSERT(context, f.irq && !(f.Status() & mask));
		AT_PORTABLE_TEST_ASSERT(context, (f.chip.ReadByte(1) & 0x80) && !f.irq);
	}
	return true;
}

bool ATTestEmulationACIA6551ModemMask(ATPortableTestContext& context) {
	for (uint8 command : {0,1,3,8,9,11}) {
		Machine f; f.Enable(command); f.chip.SetDSR(false, true);
		AT_PORTABLE_TEST_ASSERT(context, bool(f.Status() & 0x40) && f.irq == ((command & 3) == 1));
	}
	Machine f; f.Enable(); f.chip.SetDCD(false, false); f.chip.SetDSR(false, false);
	AT_PORTABLE_TEST_ASSERT(context, !f.irq && (f.Status() & 0x60) == 0x60);
	return true;
}

bool ATTestEmulationACIA6551ProgramReset(ATPortableTestContext& context) {
	Machine f; f.Enable(0xE9); f.chip.ReceiveByte(0xA6, 19200); f.Fast(1100);
	f.chip.WriteByte(1, 0);
	AT_PORTABLE_TEST_ASSERT(context, f.chip.ReadByte(2) == 0xE0 && f.chip.ReadByte(3) == 0x1F && f.irq && (f.Status() & 8));
	AT_PORTABLE_TEST_ASSERT(context, f.controls.back() == std::make_pair(false, false));
	f.chip.ReadByte(1); AT_PORTABLE_TEST_ASSERT(context, !f.irq);
	Machine g; g.Enable(); g.chip.SetDSR(false, true); g.chip.WriteByte(1, 0);
	AT_PORTABLE_TEST_ASSERT(context, !g.irq && (g.Status() & 0x40));
	return true;
}

bool ATTestEmulationACIA6551CTS(ATPortableTestContext& context) {
	Machine f; f.Enable(5); f.chip.SetCTS(false); f.chip.ReadByte(1); f.chip.WriteByte(0,0xA6); f.Fast(2000);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.empty() && !(f.Status() & 0x10));
	f.chip.SetCTS(true); f.chip.WriteByte(0,0x69); f.Fast(1000);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.size() == 1 && f.tx[0].data == 0xA6);
	f.chip.WriteByte(0,0x37); f.Fast(500); f.chip.SetCTS(false); f.Fast(500);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.size() == 2 && f.tx[1].data == 0x69);
	f.Fast(2000);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.size() == 2);
	f.chip.SetCTS(true); f.Fast(1000);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.size() == 3 && f.tx[2].data == 0x37);
	return true;
}

bool ATTestEmulationACIA6551ExternalClock(ATPortableTestContext& context) {
	Machine f; f.Enable(9,0x10); f.chip.WriteByte(0,0xA6); f.chip.ReceiveByte(0x69,9600); f.Fast(2000);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.empty() && !f.chip.IsReceiveReady() && !(f.Status() & 8));
	f.chip.SetExternalClockRate(153600); f.chip.ReceiveByte(0x69,9600); f.Fast(1999);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.empty() && !(f.Status() & 8));
	f.Fast(1);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.size() == 1 && f.tx[0].data == 0xA6 && f.tx[0].baud == 9600 && f.chip.ReadByte(0) == 0x69);
	Machine g; g.chip.SetExternalClockRate(153600); g.Enable(9,0x0F);
	g.chip.WriteByte(0,0xA6); g.chip.ReceiveByte(0x69,9600); g.Fast(1000);
	AT_PORTABLE_TEST_ASSERT(context, g.tx.size() == 1 && g.tx[0].baud == 19200 && !(g.Status() & 8));
	g.Fast(1000);
	AT_PORTABLE_TEST_ASSERT(context, g.chip.ReadByte(0) == 0x69 && !(g.Status() & 3));
	Machine h; h.clock.SetRate(VDFraction(1000000,1)); h.Enable(); h.chip.WriteByte(0,0xA6); h.Fast(520);
	AT_PORTABLE_TEST_ASSERT(context, h.tx.empty()); h.Fast(1);
	AT_PORTABLE_TEST_ASSERT(context, h.tx.size() == 1);
	return true;
}

bool ATTestEmulationACIA6551Parity(ATPortableTestContext& context) {
	for (uint8 command : {9,0x29,0x69,0xA9,0xE9}) for (bool error : {false,true}) {
		Machine f; f.Enable(command); f.chip.ReceiveByte(0xA6,19200,error); f.Fast(1200);
		const bool checked = command == 0x29 || command == 0x69;
		AT_PORTABLE_TEST_ASSERT(context, bool(f.Status() & 1) == (error && checked));
		f.chip.ReadByte(1);
		AT_PORTABLE_TEST_ASSERT(context, bool(f.Status() & 1) == (error && checked));
		AT_PORTABLE_TEST_ASSERT(context, f.chip.ReadByte(0) == 0xA6 && !(f.Status() & 15));
	}
	return true;
}

bool ATTestEmulationACIA6551Echo(ATPortableTestContext& context) {
	Machine f; f.Enable(0x11); f.chip.WriteByte(0,0xE3); f.chip.ReceiveByte(0x69,19200); f.Fast(1049);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.empty() && f.irq && f.controls.back() == std::make_pair(true,true));
	f.Fast(1);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.size() == 1 && f.tx[0].data == 0x69 && f.tx[0].baud == 19200);
	f.chip.ReadByte(0); f.chip.ReadByte(1); f.chip.ReceiveByte(0x37,19200); f.Fast(1050);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.size() == 2 && f.tx[1].data == 0x37);
	f.chip.ReceiveByte(0xA6,19200); f.Fast(1050);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.size() == 2 && (f.Status() & 4)); // overrun stops echo
	return true;
}

bool ATTestEmulationACIA6551Break(ATPortableTestContext& context) {
	Machine f; f.Enable(0x0D); f.chip.WriteByte(0,0xA6); f.chip.ReceiveByte(0x69,19200); f.Fast(2000);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.empty() && f.chip.ReadByte(0) == 0x69);
	f.chip.WriteByte(2,9); f.Fast(1000);
	AT_PORTABLE_TEST_ASSERT(context, f.tx.size() == 1 && f.tx[0].data == 0xA6);
	return true;
}
