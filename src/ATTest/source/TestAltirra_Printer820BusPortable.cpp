// Portable bus-level tests for the full 6502/RIOT Atari 820 printer.

#include <vd2/system/vdtypes.h>
#include <at/attest/portabletest.h>
#include "printer820portablefixture.h"

#include <algorithm>
#include <string>
#include <vector>

using namespace Printer820Portable;

namespace {
	uint8 SamplePortB(Machine& f, uint64 time) {
		f.Until(time);
		f.Execute(SampleB());
		f.Run(100);
		return f.RAM(0x80);
	}

	Code ReadPins(uint8 mask, uint8 dest = 0x80) {
		Code c;
		c.Emit({0xAD, 0x02, 0x02, 0x29, mask, 0x85, dest}); // LDA $0202; AND #mask; STA zp
		c.Halt();
		return c;
	}

	Code ReceiveRoundTripROM() {
		Code c;
		SetupPins(c, true);
		c.Label("wait_start");
		c.Emit({0xAD, 0x02, 0x02, 0x29, 0x04}); // PB2 is inverted SIO output; start is high.
		c.Branch(0xF0, "wait_start");
		c.DelayCycles(70);
		c.Emit({0xA9, 0x00, 0x85, 0x90}); // Clear receive shift register.
		for (unsigned bit = 0; bit < 8; ++bit) {
			c.Emit({0xAD, 0x02, 0x02, 0x29, 0x04, 0x49, 0x04, 0xC9, 0x04, 0x66, 0x90});
			c.DelayCycles(37); // 15 instruction cycles + 37 delay cycles = 52 per sample.
		}
		c.Emit({0xA5, 0x90, 0xC9, 0xA6});
		c.Branch(0xF0, "accept");
		c.Halt();
		c.Label("accept");
		Pins(c, 1, true); // Print only the accepted byte.
		Transmit(c, 0xA6);
		c.Jump("halt");
		return c;
	}

	bool TestReceiveIdle(ATPortableTestContext& context) {
		auto f = std::make_unique<Machine>();
		f->Program(ReadPins(0x04));
		f->Run(100);
		AT_PORTABLE_TEST_ASSERT(context, (f->RAM(0x80) & 0x04) == 0);
		return true;
	}

	bool TestReceiveBits(ATPortableTestContext& context) {
		auto f = std::make_unique<Machine>();
		f->Program(ReadPins(0x04));
		f->Run(100);
		f->Begin(0xA6, 1000);
		const uint64 start = f->Time();
		AT_PORTABLE_TEST_ASSERT(context, SamplePortB(*f, start + 500) & 0x04); // Start bit.
		for (unsigned bit = 0; bit < 8; ++bit) {
			const bool high = ((0xA6 >> bit) & 1) == 0;
			AT_PORTABLE_TEST_ASSERT(context, ((SamplePortB(*f, start + 1500 + bit * 1000) & 0x04) != 0) == high);
		}
		AT_PORTABLE_TEST_ASSERT(context, (SamplePortB(*f, start + 10500) & 0x04) == 0); // Stop/idle.
		return true;
	}

	bool TestReceiveTruncate(ATPortableTestContext& context) {
		auto f = std::make_unique<Machine>();
		f->Program(ReadPins(0x04));
		f->Run(100);
		f->Begin(0xA6, 1000);
		f->Run(120);
		f->host->mManager.PokeyWriteSIO(0xA6, false, 1000, f->Time(), false, true);
		AT_PORTABLE_TEST_ASSERT(context, (SamplePortB(*f, f->Time()) & 0x04) == 0);
		f->Run(1500);
		AT_PORTABLE_TEST_ASSERT(context, (SamplePortB(*f, f->Time()) & 0x04) == 0);
		return true;
	}

	bool TestReceiveReset(ATPortableTestContext& context) {
		for (bool cold : { false, true }) {
			auto f = std::make_unique<Machine>();
			f->Program(ReadPins(0x04));
			f->Run(100);
			f->Begin(0xA6, 1000);
			f->Run(120);
			if (cold)
				f->device->PeripheralColdReset();
			else
				f->device->WarmReset();
			f->Execute(ReadPins(0x04));
			f->Run(100);
			AT_PORTABLE_TEST_ASSERT(context, (f->RAM(0x80) & 0x04) == 0);
			f->Run(1500);
			f->Execute(ReadPins(0x04));
			f->Run(100);
			AT_PORTABLE_TEST_ASSERT(context, (f->RAM(0x80) & 0x04) == 0);
		}
		return true;
	}

	bool TestReceiveZeroRate(ATPortableTestContext& context) {
		auto f = std::make_unique<Machine>();
		f->Program(ReadPins(0x04));
		f->Run(100);
		f->Begin(0xA6, 0);
		f->Run(100);
		AT_PORTABLE_TEST_ASSERT(context, (f->RAM(0x80) & 0x04) == 0);
		f->Run(1500);
		f->Execute(ReadPins(0x04));
		f->Run(100);
		AT_PORTABLE_TEST_ASSERT(context, (f->RAM(0x80) & 0x04) == 0);
		return true;
	}

	bool TestTransmit(ATPortableTestContext& context) {
		auto f = std::make_unique<Machine>();
		f->host->ReceiveClock();
		Code c;
		Transmit(c, 0xA6);
		c.Halt();
		f->Program(c);
		AT_PORTABLE_TEST_ASSERT(context, f->host->Collect(4000) == Bytes{0xA6});
		return true;
	}

	bool TestRoundTrip(ATPortableTestContext& context) {
		for (uint8 input : { uint8(0xA6), uint8(0x37) }) {
			auto f = std::make_unique<Machine>();
			f->host->ReceiveClock();
			Code c = ReceiveRoundTripROM();
			f->Program(c);
			f->Run(100);
			f->Begin(input, 93);
			const Bytes reply = f->host->Collect(4000);
			const auto columns = f->Columns();
			AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x90) == input);
			if (input == 0xA6) {
				AT_PORTABLE_TEST_ASSERT(context, reply == Bytes{0xA6});
				AT_PORTABLE_TEST_ASSERT(context, columns.size() == 1 && columns.front().pins == 1);
			} else {
				AT_PORTABLE_TEST_ASSERT(context, reply.empty() && columns.empty());
			}
		}
		return true;
	}

	bool TestCommandReset(ATPortableTestContext& context) {
		auto f = std::make_unique<Machine>(true);
		f->Program(ReadPins(0x08)); // COMMAND is sampled on PB3 with DDRB left as input.
		f->Run(100);
		AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x80) & 0x08);
		f->device->PeripheralColdReset();
		f->Execute(ReadPins(0x08));
		f->Run(100);
		AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x80) & 0x08);
		f->Command(false);
		f->Execute(ReadPins(0x08));
		f->Run(100);
		AT_PORTABLE_TEST_ASSERT(context, (f->RAM(0x80) & 0x08) == 0);
		return true;
	}

	bool TestReadyInput(ATPortableTestContext& context) {
		auto f = std::make_unique<Machine>();
		f->host->mManager.SetReadyState(false);
		f->Program(ReadPins(0x20));
		f->Run(100);
		AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x80) & 0x20); // Ready is negative-true.
		f->host->mManager.SetReadyState(true);
		f->Execute(ReadPins(0x20));
		f->Run(100);
		AT_PORTABLE_TEST_ASSERT(context, (f->RAM(0x80) & 0x20) == 0);
		f->host->mManager.SetReadyState(false);
		f->Execute(ReadPins(0x20));
		f->Run(100);
		AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x80) & 0x20);
		return true;
	}

	bool TestDebugHistory(ATPortableTestContext& context) {
		std::vector<bool> done;
		auto f = std::make_unique<Machine>();
		Code c;
		c.Emit({0xA9, 0x67, 0xA9, 0x68}); // Two independently stepped LDA instructions.
		c.Halt();
		f->Program(c);
		f->device->SetHistoryEnabled(true);
		AT_PORTABLE_TEST_ASSERT(context, f->device->StepInto([&](bool ok) { done.push_back(ok); }));
		f->RunStep(done, 1);
		AT_PORTABLE_TEST_ASSERT(context, done == std::vector<bool>{true} && f->State().m6502.mPC == 0x802);
		AT_PORTABLE_TEST_ASSERT(context, f->device->StepInto([&](bool ok) { done.push_back(ok); }));
		f->RunStep(done, 2);
		const auto range = f->device->GetHistoryRange();
		const ATCPUHistoryEntry *entry[1] {};
		AT_PORTABLE_TEST_ASSERT(context, done == (std::vector<bool>{true, true}) && f->State().m6502.mA == 0x68 && f->State().m6502.mPC==0x804);
		AT_PORTABLE_TEST_ASSERT(context, range.second > 0 && f->device->ExtractHistory(entry, range.second - 1, 1) == 1 && entry[0]->mOpcode[0] == 0xA9);
		return true;
	}

	bool TestDebugCalls(ATPortableTestContext& context) {
		for (uint16 base : { uint16(0x0800), uint16(0xF800) }) {
			for (bool stepOut : { false, true }) {
				std::vector<bool> done;
				auto f = std::make_unique<Machine>();
				Code c;
				c.Emit({0xA9, 0x11}); // LDA #$11
				c.Ref(0x20, "subroutine");
				c.Emit({0xEA}); // NOP after return
				c.Halt();
				c.Label("subroutine");
				c.Emit({0xA9, 0x22, 0x60}); // LDA #$22; RTS
				f->Program(c, base);
				f->device->SetHistoryEnabled(true);
				AT_PORTABLE_TEST_ASSERT(context, f->device->StepInto([&](bool ok) { done.push_back(ok); }));
				f->RunStep(done, 1);
				AT_PORTABLE_TEST_ASSERT(context, !done.empty() && done.back() && f->State().m6502.mA == 0x11 && f->State().m6502.mPC == base + 2);
				if (stepOut) {
					AT_PORTABLE_TEST_ASSERT(context, f->device->StepInto([&](bool ok) { done.push_back(ok); }));
					f->RunStep(done, 2);
					AT_PORTABLE_TEST_ASSERT(context, done.size() == 2 && done.back() && f->State().m6502.mPC == base + 9);
					AT_PORTABLE_TEST_ASSERT(context, f->device->StepOut([&](bool ok) { done.push_back(ok); }));
				} else {
					AT_PORTABLE_TEST_ASSERT(context, f->device->StepOver([&](bool ok) { done.push_back(ok); }));
				}
				const size_t expectedCalls = stepOut ? 3 : 2;
				f->RunStep(done, expectedCalls);
				AT_PORTABLE_TEST_ASSERT(context, done.size() == expectedCalls && done.back() && f->State().m6502.mA == 0x22 && f->State().m6502.mPC == base + 5);
			}
		}
		return true;
	}

	bool TestResetShutdown(ATPortableTestContext& context) {
		auto f = std::make_unique<Machine>();
		f->host->ReceiveClock();
		Code c;
		SetupPins(c, true);
		Transmit(c, 0xA6);
		c.Halt();
		f->Program(c);
		f->device->SetHistoryEnabled(true);
		f->Begin(0x67, 93);
		f->Run(100);
		f->Stop();
		AT_PORTABLE_TEST_ASSERT(context, f->output.GetGraphicalOutputCount() == 0);
		AT_PORTABLE_TEST_ASSERT(context, f->mixer.actual.source == nullptr && f->mixer.actual.removes == 1);
		AT_PORTABLE_TEST_ASSERT(context, !f->device->GetHistoryEnabled());
		f->device->Shutdown();
		f->device = nullptr;
		f->host->mManager.SetReadyState(true);
		f->Command(true);
		f->host->Tick(4000);
		return true;
	}
}

bool ATTestAltirraPrinter820ReceiveIdle(ATPortableTestContext& context) { return TestReceiveIdle(context); }
bool ATTestAltirraPrinter820ReceiveBits(ATPortableTestContext& context) { return TestReceiveBits(context); }
bool ATTestAltirraPrinter820ReceiveTruncate(ATPortableTestContext& context) { return TestReceiveTruncate(context); }
bool ATTestAltirraPrinter820ReceiveReset(ATPortableTestContext& context) { return TestReceiveReset(context); }
bool ATTestAltirraPrinter820ZeroRate(ATPortableTestContext& context) { return TestReceiveZeroRate(context); }
bool ATTestAltirraPrinter820Transmit(ATPortableTestContext& context) { return TestTransmit(context); }
bool ATTestAltirraPrinter820RoundTrip(ATPortableTestContext& context) { return TestRoundTrip(context); }
bool ATTestAltirraPrinter820CommandReset(ATPortableTestContext& context) { return TestCommandReset(context); }
bool ATTestAltirraPrinter820Ready(ATPortableTestContext& context) { return TestReadyInput(context); }
bool ATTestAltirraPrinter820DebugHistory(ATPortableTestContext& context) { return TestDebugHistory(context); }
bool ATTestAltirraPrinter820DebugCalls(ATPortableTestContext& context) { return TestDebugCalls(context); }
bool ATTestAltirraPrinter820ResetShutdown(ATPortableTestContext& context) { return TestResetShutdown(context); }
