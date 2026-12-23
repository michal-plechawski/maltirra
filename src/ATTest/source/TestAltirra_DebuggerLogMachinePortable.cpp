#include <at/attest/portabletest.h>
#include "debuggerlogportablefixture.h"
#include "cassetteportablefixture.h"
using namespace DebuggerLogPortable;
bool ATTestAltirraDebuggerLogDeferredMachineAttachment(ATPortableTestContext& context) {
	Fixture f; const vdfunction<void(const char *)> secondary=[&](const char *s) { f.secondary.emplace_back(s); };
	ATInitDebuggerLogging(secondary); Channel().SetTagFlags(kATLogFlags_TimestampRaw);
	Channel()<<="before machine"; AT_PORTABLE_TEST_ASSERT(context,f.console.back()=="LOG: before machine");
	auto machine=std::make_unique<CassettePortableFixture>(); auto& video=machine->mChips.mVideo;
	ATInitDebuggerLogging(secondary,ATCreateDebuggerLogContextProvider(video.mAntic,*machine->mTape,video.mScheduler,{}));
	Channel()<<="ready"; const auto expected=VDStringA().sprintf("%08X | LOG: ready",video.mScheduler.GetTick());
	AT_PORTABLE_TEST_ASSERT(context,f.console.back()==expected.c_str());
	ATInitDebuggerLogging(secondary); machine.reset(); Channel()<<="after machine";
	AT_PORTABLE_TEST_ASSERT(context,f.console.back()=="LOG: after machine" && f.secondary==f.console); return true;
}
bool ATTestAltirraDebuggerLogLiveBeam(ATPortableTestContext& context) {
	auto machine=std::make_unique<CassettePortableFixture>(); auto& video=machine->mChips.mVideo; unsigned secondsCalls=0;
	auto provider=ATCreateDebuggerLogContextProvider(video.mAntic,*machine->mTape,video.mScheduler,[&] { ++secondsCalls; return 123.25; });
	AT_PORTABLE_TEST_ASSERT(context,video.RunToBeam(34,56));
	ATDebuggerLogContext out {}; AT_PORTABLE_TEST_ASSERT(context,provider(15,out)==15 && out.mFrame==video.mAntic.GetRawFrameCounter() && out.mVPos==34 && out.mHPos==56 && out.mRawTick==video.mScheduler.GetTick() && !out.mbCassetteLoaded && out.mSimulatedSeconds==123.25 && secondsCalls==1);
	AT_PORTABLE_TEST_ASSERT(context,video.RunToBeam(35,10));
	AT_PORTABLE_TEST_ASSERT(context,provider(kATLogFlags_Timestamp,out)==kATLogFlags_Timestamp && out.mVPos==35 && out.mHPos==10 && secondsCalls==1);
	return true;
}
bool ATTestAltirraDebuggerLogLiveTape(ATPortableTestContext& context) {
	auto machine=std::make_unique<CassettePortableFixture>(); auto& video=machine->mChips.mVideo;
	Fixture f; Channel().SetTagFlags(kATLogFlags_CassettePos);
	ATInitDebuggerLogging({},ATCreateDebuggerLogContextProvider(video.mAntic,*machine->mTape,video.mScheduler,{}));
	Channel()<<="empty"; AT_PORTABLE_TEST_ASSERT(context,f.console.back()=="(---:--.---) LOG: empty");
	vdrefptr<IATCassetteImage> image; ATCreateNewCassetteImage(~image); ATCassetteWriteCursor cursor {}; image->WriteBlankData(cursor,4000000,false);
	machine->mTape->Load(image,L"memory.cas",false); machine->mTape->SeekToTime(62.125f);
	Channel()<<="loaded"; AT_PORTABLE_TEST_ASSERT(context,f.console.back()=="(  1:02.125) LOG: loaded");
	machine->mTape->Unload(); Channel()<<="unloaded"; AT_PORTABLE_TEST_ASSERT(context,f.console.back()=="(---:--.---) LOG: unloaded");
	return true;
}
bool ATTestAltirraDebuggerLogLiveClock(ATPortableTestContext& context) {
	auto machine=std::make_unique<CassettePortableFixture>(); auto& video=machine->mChips.mVideo; const auto epoch=video.mScheduler.GetTick64();
	Fixture f; Channel().SetTagFlags(kATLogFlags_TimestampUs);
	ATInitDebuggerLogging({},ATCreateDebuggerLogContextProvider(video.mAntic,*machine->mTape,video.mScheduler,[&] { return double(video.mScheduler.GetTick64()-epoch)/video.mScheduler.GetRate().asDouble(); }));
	video.Tick(28); Channel()<<="clock";
	AT_PORTABLE_TEST_ASSERT(context,f.console.back()=="( 0.000016) LOG: clock");
	return true;
}
bool ATTestAltirraDebuggerLogRequestedMetadata(ATPortableTestContext& context) {
	auto machine=std::make_unique<CassettePortableFixture>(); auto& video=machine->mChips.mVideo; unsigned calls=0;
	auto provider=ATCreateDebuggerLogContextProvider(video.mAntic,*machine->mTape,video.mScheduler,[&] { ++calls; return 0.125; });
	ATDebuggerLogContext out {}; out.mFrame=777; out.mSimulatedSeconds=123.25;
	AT_PORTABLE_TEST_ASSERT(context,provider(kATLogFlags_TimestampRaw,out)==kATLogFlags_TimestampRaw && out.mFrame==777 && out.mSimulatedSeconds==123.25 && !calls && out.mRawTick==video.mScheduler.GetTick());
	AT_PORTABLE_TEST_ASSERT(context,provider(kATLogFlags_TimestampUs,out)==kATLogFlags_TimestampUs && out.mSimulatedSeconds==0.125 && calls==1);
	auto partial=ATCreateDebuggerLogContextProvider(video.mAntic,*machine->mTape,video.mScheduler,{});
	AT_PORTABLE_TEST_ASSERT(context,partial(kATLogFlags_TimestampUs,out)==0 && out.mSimulatedSeconds==0.125);
	return true;
}
