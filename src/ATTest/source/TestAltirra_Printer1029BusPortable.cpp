#include "printer1029portablefixture.h"

#include <string>
#include <vector>

using namespace Printer1029Portable;

namespace {
	uint8 Sample(Machine& f, uint64 time) {
		f.Until(time);
		f.Execute(SampleT0());
		f.Run(50);
		return f.RAM(0x30);
	}

	Code RoundTripROM() {
		Code c;
		c.Emit({0x27}); // CLR A
		c.Label("wait_start");
		c.Branch(0x26, "wait_start"); // JNT0: wait while idle is low
		c.Nops(46); // sample in the middle of the first data bit

		for (unsigned bit = 0; bit < 8; ++bit) {
			const std::string one = "one" + std::to_string(bit);
			const std::string next = "next" + std::to_string(bit);
			c.Emit({0x97}); // CLR C
			c.Branch(0x26, one); // low T0 denotes a one on the inverted data line
			c.Jump(next);
			c.Label(one);
			c.Emit({0xA7, 0x00}); // CPL C; NOP
			c.Label(next);
			c.Emit({0x67}); // RRC A
			c.Nops(29); // fixed interval to the next data-bit center
		}

		c.Store(0x40);
		c.Emit({0xD3,0xA6}); // XRL A,#A6
		c.Branch(0xC6,"print"); // acknowledge only the accepted byte
		c.Halt();
		c.Label("print");
		// Advance the platen, then pulse the print pin while the motor stays on.
		c.Port(0, 0x7F);
		c.Port(0, 0x3F);
		c.Port(0, 0x7F);
		Transmit(c, 0xA6);
		c.Jump("halt");
		return c;
	}
}

bool ATTestAltirraPrinter1029ReceiveIdle(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>();
	f->Program(SampleT0());
	f->Run(40);
	AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x30) == 0);
	return true;
}

bool ATTestAltirraPrinter1029ReceiveBits(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>();
	f->Program(SampleT0());
	f->Run(40);
	f->Begin(0xA6, 1000);
	const uint64 start = f->Time();
	AT_PORTABLE_TEST_ASSERT(context, Sample(*f, start + 500) == 1); // start bit
	for (unsigned bit = 0; bit < 8; ++bit) {
		const uint8 expected = ((0xA6 >> bit) & 1) ? 0 : 1;
		AT_PORTABLE_TEST_ASSERT(context, Sample(*f, start + 1500 + bit * 1000) == expected);
	}
	AT_PORTABLE_TEST_ASSERT(context, Sample(*f, start + 10500) == 0); // stop / idle
	return true;
}

bool ATTestAltirraPrinter1029ReceiveTruncate(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>();
	f->Program(SampleT0());
	f->Run(40);
	f->Begin(0xA6, 1000);
	f->Run(120);
	f->host->mManager.PokeyWriteSIO(0xA6, false, 1000, f->Time(), false, true);
	AT_PORTABLE_TEST_ASSERT(context, Sample(*f, f->Time()) == 0);
	f->Run(1500);
	AT_PORTABLE_TEST_ASSERT(context, Sample(*f, f->Time()) == 0);
	return true;
}

bool ATTestAltirraPrinter1029ReceiveReset(ATPortableTestContext& context) {
	for(bool cold:{false,true}) {
	auto f = std::make_unique<Machine>();
	f->Program(SampleT0());
	f->Run(40);
	f->Begin(0xA6, 1000);
	f->Run(120);
	if(cold) f->device->PeripheralColdReset(); else f->device->WarmReset();
	f->Execute(SampleT0());
	f->Run(50);
	AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x30) == 0);
	f->Run(1500);
	f->Execute(SampleT0());
	f->Run(50);
	AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x30) == 0);
	}
	return true;
}

bool ATTestAltirraPrinter1029ZeroRate(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>();
	f->Program(SampleT0());
	f->Run(40);
	f->Begin(0xA6, 0);
	// Invalid input must stay idle without requiring a reset to cancel events.
	f->Run(40);
	f->Execute(SampleT0());
	f->Run(50);
	AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x30) == 0);
	return true;
}

bool ATTestAltirraPrinter1029Transmit(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>();
	f->host->ReceiveClock();
	Code c;
	Transmit(c, 0xA6);
	c.Halt();
	f->Program(c);
	AT_PORTABLE_TEST_ASSERT(context, f->host->Collect(4000) == Bytes{0xA6});
	return true;
}

bool ATTestAltirraPrinter1029RoundTrip(ATPortableTestContext& context) {
	for(uint8 input:{0xA6,0x37}) {
	auto f = std::make_unique<Machine>();
	f->host->ReceiveClock();
	Code c = RoundTripROM();
	f->Program(c);
	f->Run(100);
	f->Begin(input, 93);
	f->Run(1800);
	const Bytes reply = f->host->Collect(4000);
	const auto columns = f->Columns();
	AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x40) == input);
	if(input==0xA6) {
		AT_PORTABLE_TEST_ASSERT(context, reply == Bytes{0xA6});
		AT_PORTABLE_TEST_ASSERT(context, columns.size()==1 && columns.front().pins==1);
	} else AT_PORTABLE_TEST_ASSERT(context, reply.empty() && columns.empty());
	}
	return true;
}

bool ATTestAltirraPrinter1029CommandReset(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>();
	Code sense;
	sense.ReadPort(1, 0x31);
	sense.Halt();
	f->Program(sense);
	f->Command(true); // COMMAND asserted; P2.6 is active low.
	f->Execute(sense);
	f->Run(30);
	AT_PORTABLE_TEST_ASSERT(context, !(f->RAM(0x31) & 0x40));
	f->device->PeripheralColdReset();
	f->Execute(sense);
	f->Run(30);
	AT_PORTABLE_TEST_ASSERT(context, !(f->RAM(0x31) & 0x40));
	f->Command(false);
	f->Execute(sense);
	f->Run(30);
	AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x31) & 0x40);
	return true;
}

bool ATTestAltirraPrinter1029ReadyIRQ(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>();
	f->host->mManager.SetReadyState(true);
	Code c;
	c.Emit({0x05}); // EN I
	c.Halt();
	f->Program(c);
	f->Vector(3, Bytes{0x23, 0x5A, 0xB8, 0x31, 0xA0, 0x93}); // record IRQ; RETR
	f->Run(100);
	AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x31) == 0);
	f->host->mManager.SetReadyState(false);
	f->Run(20);
	f->host->mManager.SetReadyState(true);
	f->Run(100);
	AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x31) == 0x5A);
	return true;
}

bool ATTestAltirraPrinter1029DebugHistory(ATPortableTestContext& context) {
	std::vector<bool> done;
	auto f = std::make_unique<Machine>();
	Code c;
	c.Emit({0x23, 0x67}); // MOV A,#67
	c.Halt();
	f->Program(c);
	f->device->SetHistoryEnabled(true);
	AT_PORTABLE_TEST_ASSERT(context, f->device->StepInto([&](bool ok) { done.push_back(ok); }));
	f->RunStep(done, 1);
	AT_PORTABLE_TEST_ASSERT(context, done == std::vector<bool>{true} && f->State().m8048.mPC == 0x100);
	AT_PORTABLE_TEST_ASSERT(context, f->device->StepInto([&](bool ok) { done.push_back(ok); }));
	f->RunStep(done, 2);
	const auto range = f->device->GetHistoryRange();
	const ATCPUHistoryEntry *entry[1] {};
	AT_PORTABLE_TEST_ASSERT(context, done == (std::vector<bool>{true, true}) && f->State().m8048.mA == 0x67);
	AT_PORTABLE_TEST_ASSERT(context, range.second > 0 && f->device->ExtractHistory(entry, range.second - 1, 1) == 1 && entry[0]->mOpcode[0] == 0x23);
	return true;
}

bool ATTestAltirraPrinter1029DebugCalls(ATPortableTestContext& context) {
	for(unsigned bank=0;bank<2;++bank) for(bool stepOut:{false,true}) {
	std::vector<bool> done;
	auto f = std::make_unique<Machine>();
	const uint16 base=uint16(bank*0x800);
	f->Vector(base+0x100,Bytes{uint8(bank ? 0xF5 : 0xE5),0x74,0,0x23,0x11,0x24,5});
	f->Vector(base+0x300,Bytes{0x23,0x22,0x83}); // MOV A,#22; RET
	auto state=f->State(); state.m8048.mPC=base+0x100; f->device->SetExecState(state);
	AT_PORTABLE_TEST_ASSERT(context, f->device->StepInto([&](bool ok) { done.push_back(ok); }));
	f->RunStep(done, 1);
	AT_PORTABLE_TEST_ASSERT(context, done == std::vector<bool>{true} && f->State().m8048.mPC==base+0x101);
	if(stepOut) {
		AT_PORTABLE_TEST_ASSERT(context, f->device->StepInto([&](bool ok) { done.push_back(ok); }));
		f->RunStep(done,2);
		AT_PORTABLE_TEST_ASSERT(context, done.size()==2 && done.back() && f->State().m8048.mPC==base+0x300);
		AT_PORTABLE_TEST_ASSERT(context, f->device->StepOut([&](bool ok) { done.push_back(ok); }));
	} else AT_PORTABLE_TEST_ASSERT(context, f->device->StepOver([&](bool ok) { done.push_back(ok); }));
	f->RunStep(done,stepOut ? 3 : 2);
	AT_PORTABLE_TEST_ASSERT(context, done.size()==(stepOut ? 3U : 2U) && std::all_of(done.begin(),done.end(),[](bool ok) { return ok; }));
	AT_PORTABLE_TEST_ASSERT(context, f->State().m8048.mPC==base+0x103 && f->State().m8048.mA==0x22 && !(f->State().m8048.mPSW&7));
	}
	return true;
}

bool ATTestAltirraPrinter1029ResetShutdown(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>();
	f->host->ReceiveClock();
	Code c;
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
	f->device->Shutdown(); // safe after device-manager removal
	f->device=nullptr; // destructor repeats Shutdown
	f->host->mManager.SetReadyState(false);
	f->Command(true);
	f->host->Tick(4000);
	return true;
}
