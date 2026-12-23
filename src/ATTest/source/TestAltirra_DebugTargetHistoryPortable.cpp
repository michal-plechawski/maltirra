#include <at/attest/portabletest.h>
#include "debugtargetportablefixture.h"
using namespace DebugTargetPortable;
bool ATTestAltirraDebugTargetClock(ATPortableTestContext& context) {
	Fixture f;
	for (const auto& rate : {VDFraction(17897725,10),VDFraction(3546895,2)}) {
		f.core->mFastScheduler.SetRate(rate);
		AT_PORTABLE_TEST_ASSERT(context,f.target->GetTimestampFrequency()==rate.asDouble() && f.target->GetDisplayCPUClock()==float(rate.asDouble()));
	}
	f.core->Prepare(kATCPUMode_65C816,0x2000,12,true,4);
	AT_PORTABLE_TEST_ASSERT(context,f.target->GetTimestampFrequency()==1773447.5);
	for (uint32 t : {0U,1U,0x7FFFFFFFU,0x80000000U,0xFFFFFFFFU}) AT_PORTABLE_TEST_ASSERT(context,f.target->ConvertRawTimestamp(t)==t);
	return true;
}
bool ATTestAltirraDebugTargetHistoryEnable(ATPortableTestContext& context) {
	Fixture f; f.core->Load(0x2000,{0xEA,0x4C,0,0x20});
	AT_PORTABLE_TEST_ASSERT(context,!f.target->GetHistoryEnabled());
	f.target->SetHistoryEnabled(true); AT_PORTABLE_TEST_ASSERT(context,f.target->GetHistoryEnabled() && f.core->RunCycles(20));
	const auto end=f.target->GetHistoryRange().second;
	AT_PORTABLE_TEST_ASSERT(context,end>0);
	f.target->SetHistoryEnabled(false); AT_PORTABLE_TEST_ASSERT(context,!f.target->GetHistoryEnabled() && f.core->RunCycles(20) && f.target->GetHistoryRange().second==end);
	f.target->SetHistoryEnabled(true); AT_PORTABLE_TEST_ASSERT(context,f.core->RunCycles(20) && f.target->GetHistoryRange().second>end);
	return true;
}
bool ATTestAltirraDebugTargetHistoryGolden(ATPortableTestContext& context) {
	Fixture f; f.core->Load(0x2000,{0xA9,0x37,0xE8,0xA0,0x59,0x8D,0,0x40,0xEA});
	f.target->SetHistoryEnabled(true);
	for (unsigned i=0;i<4;++i) AT_PORTABLE_TEST_ASSERT(context,f.core->Step()>0);
	const ATCPUHistoryEntry *entries[4] {}; const auto end=f.target->GetHistoryRange().second;
	AT_PORTABLE_TEST_ASSERT(context,end>=4 && f.target->ExtractHistory(entries,end-4,4)==4);
	const std::array<uint16,4> pcs {0x2000,0x2002,0x2003,0x2005}; const std::array<uint8,4> ops {0xA9,0xE8,0xA0,0x8D};
	for (unsigned i=0;i<4;++i) { AT_PORTABLE_TEST_ASSERT(context,entries[i]->mPC==pcs[i] && entries[i]->mOpcode[0]==ops[i]); if(i) AT_PORTABLE_TEST_ASSERT(context,entries[i]->mCycle>entries[i-1]->mCycle); }
	AT_PORTABLE_TEST_ASSERT(context,entries[0]->mA==0 && entries[1]->mA==0x37 && entries[2]->mX==1 && entries[3]->mY==0x59);
	return true;
}
bool ATTestAltirraDebugTargetHistoryRanges(ATPortableTestContext& context) {
	Fixture f; f.target->SetHistoryEnabled(true); f.core->Load(0x2000,{0xEA,0x4C,0,0x20}); AT_PORTABLE_TEST_ASSERT(context,f.core->RunCycles(20));
	const auto [begin,end]=f.target->GetHistoryRange();
	AT_PORTABLE_TEST_ASSERT(context,end-begin==uint32(f.core->mCPU.GetHistoryLength()));
	const ATCPUHistoryEntry *entries[4] {};
	AT_PORTABLE_TEST_ASSERT(context,f.target->ExtractHistory(entries,end-2,4)==2 && entries[0] && entries[1] && !entries[2] && !entries[3]);
	AT_PORTABLE_TEST_ASSERT(context,f.target->ExtractHistory(entries,end,1)==0 && f.target->ExtractHistory(entries,end+1,1)==0 && f.target->ExtractHistory(entries,begin-1,1)==0 && f.target->ExtractHistory(nullptr,begin,0)==0);
	return true;
}
bool ATTestAltirraDebugTargetHistoryRing(ATPortableTestContext& context) {
	Fixture f; f.core->Load(0x2000,{0xE8,0x4C,0,0x20}); f.target->SetHistoryEnabled(true);
	AT_PORTABLE_TEST_ASSERT(context,f.core->RunCycles(400000));
	const auto [begin,end]=f.target->GetHistoryRange(); const uint32 capacity=f.core->mCPU.GetHistoryLength();
	AT_PORTABLE_TEST_ASSERT(context,end>capacity && end-begin==capacity);
	const ATCPUHistoryEntry *entries[8] {};
	AT_PORTABLE_TEST_ASSERT(context,f.target->ExtractHistory(entries,begin,8)==8);
	for (unsigned i=0;i<8;++i) { AT_PORTABLE_TEST_ASSERT(context,entries[i]==&f.core->mCPU.GetHistory(end-begin-1-i)); if(i) AT_PORTABLE_TEST_ASSERT(context,entries[i]->mCycle>entries[i-1]->mCycle); }
	AT_PORTABLE_TEST_ASSERT(context,f.target->ExtractHistory(entries,begin-1,8)==0);
	return true;
}
bool ATTestAltirraDebugTargetHistoryOtherOwner(ATPortableTestContext& context) {
	Fixture f; f.core->Load(0x2000,{0xEA,0x4C,0,0x20}); f.core->mCPU.SetTracingEnabled(true);
	f.target->SetHistoryEnabled(true); AT_PORTABLE_TEST_ASSERT(context,f.core->RunCycles(20));
	f.target->SetHistoryEnabled(false); const auto end=f.target->GetHistoryRange().second;
	AT_PORTABLE_TEST_ASSERT(context,!f.target->GetHistoryEnabled() && f.core->RunCycles(20) && f.target->GetHistoryRange().second>end);
	f.core->mCPU.SetTracingEnabled(false);
	return true;
}
