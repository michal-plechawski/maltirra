#include <at/attest/portabletest.h>
#include <disasm.h>
#include "debugtargetportablefixture.h"
using namespace DebugTargetPortable;
bool ATTestAltirraDebugTargetInterfaces(ATPortableTestContext& context) {
	Fixture f;
	AT_PORTABLE_TEST_ASSERT(context,!strcmp(f.target->GetName(),"Main CPU") && f.target->AsInterface(IATDebugTargetHistory::kTypeID)==static_cast<IATDebugTargetHistory *>(f.target.get()) && !f.target->AsInterface(0) && !f.target->AsInterface(IATDebugTargetBreakpoints::kTypeID) && f.target->GetTimeSkew()==0);
	return true;
}
bool ATTestAltirraDebugTargetModes(ATPortableTestContext& context) {
	Fixture f;
	for (auto mode : {kATCPUMode_6502,kATCPUMode_65C02,kATCPUMode_65C816}) {
		f.core->Prepare(mode,0x2000,1,mode==kATCPUMode_65C816);
		AT_PORTABLE_TEST_ASSERT(context,f.target->GetDisasmMode()==static_cast<ATDebugDisasmMode>(mode));
	}
	return true;
}
bool ATTestAltirraDebugTargetLiveRegisters(ATPortableTestContext& context) {
	Fixture f; f.core->Load(0x2000,{0xA9,0x37,0xA2,0x59,0xA0,0xA6,0x38,0xF8});
	for (unsigned i=0;i<5;++i) AT_PORTABLE_TEST_ASSERT(context,f.core->Step()==2);
	const auto s=f.State().m6502;
	AT_PORTABLE_TEST_ASSERT(context,s.mPC==0x2008 && s.mA==0x37 && s.mX==0x59 && s.mY==0xA6 && s.mS==0xFD && s.mP==0xBD && s.mbAtInsnStep);
	return true;
}
bool ATTestAltirraDebugTargetNativeRegisters(ATPortableTestContext& context) {
	Fixture f; f.core->Prepare(kATCPUMode_65C816,0x2000,1,true,4);
	const auto desired=NativeState(); f.target->SetExecState(desired);
	AT_PORTABLE_TEST_ASSERT(context,Same(desired.m6502,f.State().m6502));
	return true;
}
bool ATTestAltirraDebugTargetEnterNative(ATPortableTestContext& context) {
	Fixture f; f.core->Prepare(kATCPUMode_65C816,0x2000,1,false,0x34);
	const auto desired=NativeState(); f.target->SetExecState(desired);
	AT_PORTABLE_TEST_ASSERT(context,Same(desired.m6502,f.State().m6502));
	return true;
}
bool ATTestAltirraDebugTargetRegisterWidths(ATPortableTestContext& context) {
	Fixture f; f.core->Prepare(kATCPUMode_65C816,0x2000,1,true,4);
	f.target->SetExecState(NativeState()); auto narrow=f.State();
	narrow.m6502.mP=0xF4; narrow.m6502.mAH=0x11; narrow.m6502.mXH=0x22; narrow.m6502.mYH=0x33;
	f.target->SetExecState(narrow); const auto s=f.State().m6502;
	AT_PORTABLE_TEST_ASSERT(context,s.mP==0xF4 && s.mAH==0x75 && !s.mXH && !s.mYH);
	return true;
}
bool ATTestAltirraDebugTargetEnterEmulation(ATPortableTestContext& context) {
	Fixture f; f.core->Prepare(kATCPUMode_65C816,0x2000,1,true,4); f.target->SetExecState(NativeState());
	auto emu=f.State(); emu.m6502.mbEmulationFlag=true; emu.m6502.mP=0x35; emu.m6502.mSH=1; emu.m6502.mXH=emu.m6502.mYH=0;
	f.target->SetExecState(emu);
	AT_PORTABLE_TEST_ASSERT(context,Same(emu.m6502,f.State().m6502));
	return true;
}
bool ATTestAltirraDebugTargetMidInstruction(ATPortableTestContext& context) {
	Fixture edited,control;
	for (auto *f:{&edited,&control}) { f->core->Load(0x2000,{0xAD,0,0x40,0x8D,1,0x40,0x4C,6,0x20}); f->core->mRAM[0x4000]=0xA6; f->core->EnableBusTrace(); AT_PORTABLE_TEST_ASSERT(context,f->core->RunCycles(2)); }
	auto s=edited.State(); AT_PORTABLE_TEST_ASSERT(context,s.m6502.mPC==0x2000 && !s.m6502.mbAtInsnStep);
	edited.target->SetExecState(s);
	AT_PORTABLE_TEST_ASSERT(context,edited.core->RunCycles(20) && control.core->RunCycles(20) && edited.core->mRAM[0x4001]==0xA6 && edited.core->mBus.size()==control.core->mBus.size());
	for (size_t i=0;i<edited.core->mBus.size();++i) { const auto a=edited.core->mBus[i],b=control.core->mBus[i]; AT_PORTABLE_TEST_ASSERT(context,a.mCycle==b.mCycle && a.mAddress==b.mAddress && a.mValue==b.mValue && a.mbWrite==b.mbWrite); }
	return true;
}
bool ATTestAltirraDebugTargetSetPC(ATPortableTestContext& context) {
	Fixture f; f.core->Load(0x2000,{0xAD,0,0x40}); f.core->Load(0x3000,{0xA2,0x59,0x4C,2,0x30});
	AT_PORTABLE_TEST_ASSERT(context,f.core->RunCycles(2));
	auto s=f.State(); s.m6502.mPC=0x3000; f.target->SetExecState(s);
	AT_PORTABLE_TEST_ASSERT(context,f.State().m6502.mPC==0x3000 && f.core->RunCycles(10) && f.core->mCPU.GetX()==0x59);
	return true;
}
bool ATTestAltirraDebugTargetBankedReadWrite(ATPortableTestContext& context) {
	Fixture f;
	for (uint32 a : {0U,0xFFFFU,0x10000U,0x123456U,0xFFFFFFU}) {
		f.core->mRAM[a]=uint8(a^0xA6);
		AT_PORTABLE_TEST_ASSERT(context,f.target->ReadByte(a)==uint8(a^0xA6) && f.reads.empty());
		AT_PORTABLE_TEST_ASSERT(context,f.target->DebugReadByte(a)==uint8(a^0xA6) && f.reads.back()==a);
		f.target->WriteByte(a,0x59); AT_PORTABLE_TEST_ASSERT(context,f.core->mRAM[a]==0x59 && f.writes.back().address==a && f.writes.back().value==0x59); f.reads.clear();
	}
	return true;
}
bool ATTestAltirraDebugTargetReadSideEffects(ATPortableTestContext& context) {
	Fixture f; f.InstallIO();
	AT_PORTABLE_TEST_ASSERT(context,f.target->DebugReadByte(0xD240)==0x37 && !f.ioReads && f.target->ReadByte(0xD240)==0x37 && f.ioReads==1 && f.target->DebugReadByte(0xD240)==0x38 && f.ioReads==1);
	f.target->WriteByte(0xD240,0xA6);
	AT_PORTABLE_TEST_ASSERT(context,f.ioWrites==1 && f.target->DebugReadByte(0xD240)==0xA6);
	return true;
}
bool ATTestAltirraDebugTargetBulkRead(ATPortableTestContext& context) {
	Fixture f; f.InstallIO(); std::array<uint8,6> data {}; data.fill(0xCC);
	f.target->ReadMemory(0xD240,data.data()+1,4);
	AT_PORTABLE_TEST_ASSERT(context,(data==std::array<uint8,6>{0xCC,0x37,0x38,0x39,0x3A,0xCC}) && f.ioReads==4);
	f.target->DebugReadMemory(0xD240,data.data()+1,4);
	AT_PORTABLE_TEST_ASSERT(context,(data==std::array<uint8,6>{0xCC,0x3B,0x3B,0x3B,0x3B,0xCC}) && f.ioReads==4);
	return true;
}
bool ATTestAltirraDebugTargetAddressSpaces(ATPortableTestContext& context) {
	Fixture f; std::vector<uint32> reads,writes;
	ATDebuggerDefaultTarget target(f.core->mCPU,f.core->mMemory,f.core->mFastScheduler,
		[&](uint32 a)->uint8 { reads.push_back(a); return uint8(a>>28); },[&](uint32 a,uint8){ writes.push_back(a); });
	for (uint32 space=1;space<16;++space) {
		const uint32 a=(space<<28)|0x123456;
		AT_PORTABLE_TEST_ASSERT(context,target.ReadByte(a)==space && reads.back()==a && target.DebugReadByte(a)==space);
		target.WriteByte(a,0xA6); AT_PORTABLE_TEST_ASSERT(context,writes.back()==a);
	}
	target.ReadByte(0x01000000); AT_PORTABLE_TEST_ASSERT(context,reads.back()==0x01000000);
	return true;
}
bool ATTestAltirraDebugTargetBulkWrap(ATPortableTestContext& context) {
	Fixture f; const std::array<uint8,4> expected {0xA6,0x59,0x37,0x75};
	f.core->mRAM[0xFFFFFE]=0xA6; f.core->mRAM[0xFFFFFF]=0x59; f.core->mRAM[0]=0x37; f.core->mRAM[1]=0x75;
	std::array<uint8,4> data {}; f.target->ReadMemory(0xFFFFFE,data.data(),4);
	AT_PORTABLE_TEST_ASSERT(context,data==expected && f.reads.empty());
	f.target->DebugReadMemory(0xFFFFFE,data.data(),4);
	AT_PORTABLE_TEST_ASSERT(context,data==expected && (f.reads==std::vector<uint32>{0xFFFFFE,0xFFFFFF,0,1}));
	f.target->WriteMemory(0xFFFFFE,expected.data(),4);
	AT_PORTABLE_TEST_ASSERT(context,f.writes.size()==4 && f.writes[0].address==0xFFFFFE && f.writes[1].address==0xFFFFFF && !f.writes[2].address && f.writes[3].address==1);
	return true;
}
bool ATTestAltirraDebugTargetTaggedBulkWrap(ATPortableTestContext& context) {
	Fixture f; std::vector<uint32> seen;
	ATDebuggerDefaultTarget target(f.core->mCPU,f.core->mMemory,f.core->mFastScheduler,
		[&](uint32 a)->uint8 { seen.push_back(a); return 0xA6; },[&](uint32 a,uint8) { seen.push_back(a); });
	const std::vector<uint32> expected {0x80FFFFFE,0x80FFFFFF,0x80000000,0x80000001}; std::array<uint8,4> data {};
	target.ReadMemory(0x80FFFFFE,data.data(),4); AT_PORTABLE_TEST_ASSERT(context,seen==expected); seen.clear();
	target.DebugReadMemory(0x80FFFFFE,data.data(),4); AT_PORTABLE_TEST_ASSERT(context,seen==expected); seen.clear();
	target.WriteMemory(0x80FFFFFE,data.data(),4); AT_PORTABLE_TEST_ASSERT(context,seen==expected);
	target.ReadMemory(0,nullptr,0); target.DebugReadMemory(0,nullptr,0); target.WriteMemory(0,nullptr,0);
	AT_PORTABLE_TEST_ASSERT(context,seen==expected);
	return true;
}
bool ATTestAltirraDebugTargetSeparateMachines(ATPortableTestContext& context) {
	Fixture a,b; a.core->mCPU.SetA(0x37); b.core->mCPU.SetA(0x59); a.core->mRAM[0x4000]=0xA6; b.core->mRAM[0x4000]=0x75;
	AT_PORTABLE_TEST_ASSERT(context,a.State().m6502.mA==0x37 && b.State().m6502.mA==0x59 && a.target->ReadByte(0x4000)==0xA6 && b.target->ReadByte(0x4000)==0x75);
	a.target->WriteByte(0x4000,0x18);
	AT_PORTABLE_TEST_ASSERT(context,a.target->ReadByte(0x4000)==0x18 && b.target->ReadByte(0x4000)==0x75);
	return true;
}
bool ATTestAltirraDebugTargetRequiredServices(ATPortableTestContext& context) {
	Fixture f;
	for (bool missingRead : {false,true}) {
		bool rejected=false;
		try { ATDebuggerDefaultTarget target(f.core->mCPU,f.core->mMemory,f.core->mFastScheduler,
			missingRead ? vdfunction<uint8(uint32)>{} : vdfunction<uint8(uint32)>{[](uint32)->uint8 { return 0; }},
			missingRead ? vdfunction<void(uint32,uint8)>{[](uint32,uint8){}} : vdfunction<void(uint32,uint8)>{}); }
		catch (const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected);
	}
	return true;
}
bool ATTestAltirraDebugTargetDisassembly(ATPortableTestContext& context) {
	Fixture f; f.InstallIO(); f.core->Load(0x2000,{0xAD,0x40,0xD2});
	ATCPUHistoryEntry h {}; ATDisassembleCaptureRegisterContext(f.target.get(),h); ATDisassembleCaptureInsnContext(f.target.get(),uint32(0x2000),h);
	VDStringA line; ATDisasmServices services;
	ATDisassembleInsn(line,services,f.target.get(),f.target->GetDisasmMode(),h,true,false,true,true,false);
	AT_PORTABLE_TEST_ASSERT(context,line.find("LDA")!=VDStringA::npos && line.find("D240")!=VDStringA::npos && line.find("37")!=VDStringA::npos && !f.ioReads);
	return true;
}
