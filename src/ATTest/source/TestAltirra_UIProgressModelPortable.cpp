// Portable UI progress state characterization.
#include <uiprogressmodel.h>
#include <at/attest/portabletest.h>
#include <vd2/system/Error.h>
#include <atomic>
#include <latch>
#include <limits>
#include <thread>
#include <vector>

namespace {
void SetProgressVFormat(ATUIProgressTaskState& state,double progress,const wchar_t *format,...) {
	va_list arguments;
	va_start(arguments,format);
	state.SetProgressV(progress,format,arguments);
	va_end(arguments);
}
}

bool ATTestAltirraUIProgressStateRangeClampAndFormatting(ATPortableTestContext& context) {
	ATUIProgressState state;
	state.Begin(0x10000,L"Step %u/%u",L"copy files");
	AT_PORTABLE_TEST_ASSERT(context,state.GetTotal()==0x10000 && state.GetValueShift()==1 && state.GetBarRange()==0x8000);
	AT_PORTABLE_TEST_ASSERT(context,state.GetValue()==0 && state.GetDescription()==L"copy files");
	AT_PORTABLE_TEST_ASSERT(context,!state.Update(50,99) && state.Update(50,100));
	AT_PORTABLE_TEST_ASSERT(context,state.GetValue()==50 && state.GetBarValue()==25 && state.GetStatus()==L"Step 50/65536");
	AT_PORTABLE_TEST_ASSERT(context,!state.Update(51,199) && state.Update(0xFFFFFFFF,200));
	AT_PORTABLE_TEST_ASSERT(context,state.GetValue()==0x10000 && state.GetStatus()==L"Step 65536/65536");
	return true;
}

bool ATTestAltirraUIProgressStateTickWrapStatusAndCancellation(ATPortableTestContext& context) {
	ATUIProgressState state;
	state.Begin(100,L"%u of %u",L"work");
	AT_PORTABLE_TEST_ASSERT(context,state.CheckForCancellationOrStatus(0xFFFFFFF0u));
	AT_PORTABLE_TEST_ASSERT(context,!state.CheckForCancellationOrStatus(0x20u));
	AT_PORTABLE_TEST_ASSERT(context,state.CheckForCancellationOrStatus(0x60u));
	state.UpdateStatus(L"Waiting");
	AT_PORTABLE_TEST_ASSERT(context,state.GetStatus()==L"Waiting");
	AT_PORTABLE_TEST_ASSERT(context,state.Update(40,0xC4u) && state.GetStatus()==L"Waiting");
	state.Cancel();
	bool updateCancelled=false,checkCancelled=false;
	try { state.Update(41,0x200u); } catch(const MyUserAbortError&) { updateCancelled=true; }
	try { state.CheckForCancellationOrStatus(0x200u); } catch(const MyUserAbortError&) { checkCancelled=true; }
	AT_PORTABLE_TEST_ASSERT(context,updateCancelled && checkCancelled && state.IsCancelled());
	return true;
}

bool ATTestAltirraUIProgressTaskSnapshotAndCallbackCoalescing(ATPortableTestContext& context) {
	ATUIProgressTaskState state;
	std::atomic<uint32> callbackCount{0};
	state.SetOnUpdate([&] { callbackCount.fetch_add(1,std::memory_order_relaxed); });
	state.SetProgress(0.25);
	state.SetProgressF(0.5,L"Item %u of %u",3u,9u);
	ATUIProgressTaskSnapshot snapshot;
	AT_PORTABLE_TEST_ASSERT(context,state.TakeUpdate(snapshot));
	AT_PORTABLE_TEST_ASSERT(context,snapshot.mbProgressUpdate && snapshot.mbStatusUpdate && snapshot.mProgress==0.5 && snapshot.mStatus==L"Item 3 of 9");
	AT_PORTABLE_TEST_ASSERT(context,callbackCount.load(std::memory_order_relaxed)==1 && !state.TakeUpdate(snapshot));
	state.SetProgress(0.75);
	AT_PORTABLE_TEST_ASSERT(context,callbackCount.load(std::memory_order_relaxed)==2 && state.TakeUpdate(snapshot) && snapshot.mbProgressUpdate && !snapshot.mbStatusUpdate);
	state.Reset();
	AT_PORTABLE_TEST_ASSERT(context,!state.TakeUpdate(snapshot));
	state.SetProgress(0.125);
	AT_PORTABLE_TEST_ASSERT(context,callbackCount.load(std::memory_order_relaxed)==3 && state.TakeUpdate(snapshot) && snapshot.mProgress==0.125);
	return true;
}

bool ATTestAltirraUIProgressTaskFormattedVRequestAndCancellation(ATPortableTestContext& context) {
	ATUIProgressTaskState state;
	SetProgressVFormat(state,0.625,L"Phase %ls %u",L"copy",4u);
	ATUIProgressTaskSnapshot snapshot;
	AT_PORTABLE_TEST_ASSERT(context,state.TakeUpdate(snapshot) && snapshot.mbProgressUpdate && snapshot.mbStatusUpdate && snapshot.mStatus==L"Phase copy 4");
	state.RequestStatusUpdate();
	state.RequestStatusUpdate();
	AT_PORTABLE_TEST_ASSERT(context,state.CheckForCancellationOrStatus() && !state.CheckForCancellationOrStatus());
	state.RequestCancellation();
	bool cancelled=false;
	try { (void)state.CheckForCancellationOrStatus(); } catch(const MyUserAbortError&) { cancelled=true; }
	AT_PORTABLE_TEST_ASSERT(context,cancelled);
	state.Reset();
	AT_PORTABLE_TEST_ASSERT(context,!state.CheckForCancellationOrStatus());
	return true;
}

bool ATTestAltirraUIProgressTaskConcurrentUpdates(ATPortableTestContext& context) {
	ATUIProgressTaskState state;
	std::atomic<uint32> callbackCount{0};
	state.SetOnUpdate([&] { callbackCount.fetch_add(1,std::memory_order_relaxed); });
	constexpr uint32 kThreadCount=8;
	std::latch ready(kThreadCount),start(1);
	std::vector<std::thread> workers;
	workers.reserve(kThreadCount);
	for(uint32 i=0;i<kThreadCount;++i) {
		workers.emplace_back([&,i] {
			ready.count_down();
			start.wait();
			for(uint32 j=0;j<128;++j) state.SetProgressF((double)(i*128+j)/1024.0,L"Worker %u item %u",i,j);
		});
	}
	ready.wait();
	start.count_down();
	for(std::thread& worker:workers) worker.join();
	ATUIProgressTaskSnapshot snapshot;
	const bool taken=state.TakeUpdate(snapshot);
	AT_PORTABLE_TEST_ASSERT(context,taken && snapshot.mbProgressUpdate && snapshot.mbStatusUpdate && snapshot.mProgress>=0.0 && !snapshot.mStatus.empty());
	AT_PORTABLE_TEST_ASSERT(context,callbackCount.load(std::memory_order_relaxed)==1);
	return true;
}

bool ATTestAltirraUIProgressPositionMapping(ATPortableTestContext& context) {
	const double infinity=std::numeric_limits<double>::infinity();
	const double nan=std::numeric_limits<double>::quiet_NaN();
	AT_PORTABLE_TEST_ASSERT(context,ATUIGetProgressPosition(-1.0)==-1 && ATUIGetProgressPosition(-infinity)==-1 && ATUIGetProgressPosition(nan)==-1);
	AT_PORTABLE_TEST_ASSERT(context,ATUIGetProgressPosition(0.0)==0 && ATUIGetProgressPosition(0.5)==2048 && ATUIGetProgressPosition(1.0)==4096);
	AT_PORTABLE_TEST_ASSERT(context,ATUIGetProgressPosition(0.25)==1024 && ATUIGetProgressPosition(1.1)==4096 && ATUIGetProgressPosition(infinity)==4096);
	return true;
}
