#include "printer1025portablefixture.h"
using namespace Printer1025Portable;

bool ATTestAltirraPrinter1025UARTReceive(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Program(Receiver()); f->Run(100); f->Receive(0xA6); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x30)==0xA6 && f->RAM(0x31)==1); f->Receive(0x37); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x30)==0x37 && f->RAM(0x31)==2); return true;
}
bool ATTestAltirraPrinter1025UARTRates(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Program(Receiver()); f->Run(100); for(uint32 rate:{0U,86U,98U,1000U}) { f->device->OnReceiveByte(0x67,false,rate); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, !f->RAM(0x31)); } for(uint32 rate:{87U,97U}) { f->Receive(uint8(rate),rate); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x30)==rate); } AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x31)==2); return true;
}
bool ATTestAltirraPrinter1025UARTTruncate(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Program(Receiver()); f->Run(100); f->Receive(0x67,93,true); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, !f->RAM(0x31)); f->Receive(0x68); f->device->WarmReset(); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, !f->RAM(0x31)); f->Receive(0x79); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x30)==0x79 && f->RAM(0x31)==1); return true;
}
bool ATTestAltirraPrinter1025UARTTransmit(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->host->ReceiveClock(); Code c; c.Direct(0x98,0x50); c.Direct(0x99,0xA6); c.Halt(); f->Program(c); AT_PORTABLE_TEST_ASSERT(context, f->host->Collect(4000)==Bytes{0xA6}); return true;
}
bool ATTestAltirraPrinter1025UARTPrint(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.Direct(0x98,0x50); c.Label("wait"); c.BranchBit(0x30,0x98,"wait"); c.ReadDirect(0x99,0x90); c.Emit({0xC2,0x98}); c.Direct(0x99,0xA6); c.Halt(); f->Program(c); f->host->ReceiveClock(); f->Receive(0xFE); const auto reply=f->host->Collect(4000); const auto dots=f->Columns(); AT_PORTABLE_TEST_ASSERT(context, reply==Bytes{0xA6} && dots.size()==1 && dots[0].pins==1 && Near(dots[0].x,2.5f)); return true;
}
bool ATTestAltirraPrinter1025UARTComplete(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.Direct(0x98,0x50); c.Direct(0x99,0xA6); c.Label("wait"); c.BranchBit(0x30,0x99,"wait"); c.Direct(0x30,0x67); c.Halt(); f->Program(c); f->Run(800); AT_PORTABLE_TEST_ASSERT(context, !f->RAM(0x30)); f->Run(400); AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x30)==0x67); return true;
}
bool ATTestAltirraPrinter1025Command(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.Direct(0x88,1); c.Direct(0xA8,0x81); c.Halt(); f->Program(c); f->Vector(3,Bytes{0x05,0x32,0x32}); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, !f->RAM(0x32)); f->Command(true); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x32)==1); f->Command(false); f->Run(100); f->Command(true); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x32)==2); Code sense; sense.ReadDirect(0xB0,0x30); sense.Halt(); f->Execute(sense); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, !(f->RAM(0x30)&0x10));
	// A complete COMMAND pulse between drive synchronizations must still clock T0 once.
	auto counter=std::make_unique<Machine>(); Code init; init.Direct(0x89,5); init.Direct(0x88,0x10); init.Halt(); counter->Program(init); counter->Run(114); counter->host->Tick(20); counter->Command(true); counter->host->Tick(20); counter->Command(false); counter->Run(50); Code read; read.ReadDirect(0x8A,0x30); read.Halt(); counter->Execute(read); counter->Run(100); AT_PORTABLE_TEST_ASSERT(context, counter->RAM(0x30)==1); return true;
}
bool ATTestAltirraPrinter1025CommandReset(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(true); Code c; c.Direct(0xA8,0x81); c.Halt(); f->Program(c); f->Vector(3,Bytes{0xC2,0xAF,0x05,0x32,0x32}); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x32)==1); f->device->PeripheralColdReset(); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x32)==1); return true;
}
bool ATTestAltirraPrinter1025DebugHistory(ATPortableTestContext& context) {
	std::vector<bool> done; auto f=std::make_unique<Machine>(); Code c; c.Emit({0x74,0x67}); c.Halt(); f->Program(c); f->device->SetHistoryEnabled(true); AT_PORTABLE_TEST_ASSERT(context, f->device->StepInto([&](bool ok) { done.push_back(ok); })); f->RunStep(done,1); AT_PORTABLE_TEST_ASSERT(context, done==std::vector<bool>{true} && f->State().m8051.mPC==0x100); AT_PORTABLE_TEST_ASSERT(context, f->device->StepInto([&](bool ok) { done.push_back(ok); })); f->RunStep(done,2); auto range=f->device->GetHistoryRange(); const ATCPUHistoryEntry *entry[1] {}; AT_PORTABLE_TEST_ASSERT(context, done==(std::vector<bool>{true,true}) && f->State().m8051.mA==0x67 && f->device->ExtractHistory(entry,range.second-1,1)==1 && entry[0]->mOpcode[0]==0x74); return true;
}
bool ATTestAltirraPrinter1025DebugCalls(ATPortableTestContext& context) {
	for(uint16 base:{0x100,0xF100}) { std::vector<bool> done; auto f=std::make_unique<Machine>(); Code c; c.Emit({0x12,uint8((base+0x100)>>8),0,0x75,0x30,0x79}); c.Halt(); f->Program(c); f->Vector(0x200,Bytes{0x74,0x67,0x22}); auto s=f->State(); s.m8051.mPC=base; f->device->SetExecState(s); AT_PORTABLE_TEST_ASSERT(context, f->device->StepOver([&](bool ok) { done.push_back(ok); })); f->RunStep(done,1); AT_PORTABLE_TEST_ASSERT(context, done==std::vector<bool>{true} && f->State().m8051.mPC==base+3 && f->State().m8051.mA==0x67 && !f->RAM(0x30)); } return true;
}
bool ATTestAltirraPrinter1025ResetShutdown(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Program(Receiver()); f->Run(100); f->Receive(0x67); f->device->PeripheralColdReset(); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, !f->RAM(0x31)); f->Receive(0x68); f->device->SetHistoryEnabled(true); f->Stop(); AT_PORTABLE_TEST_ASSERT(context, !f->output.GetGraphicalOutputCount() && !f->mixer.source && f->mixer.removes==1 && !f->device->GetHistoryEnabled()); f->device->Shutdown(); f->device=nullptr; f->host->Tick(4000); return true;
}
