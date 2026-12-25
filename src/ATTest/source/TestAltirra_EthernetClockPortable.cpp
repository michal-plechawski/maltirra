// Production Ethernet clock driven by the real slow scheduler.
#include <ethernetclock.h>
#include <at/attest/portabletest.h>
#include <algorithm>
#include <functional>
#include <vector>

namespace {
struct Fixture {
	ATScheduler scheduler;
	ATEthernetSimClock clock;
	explicit Fixture(uint32 start=0) {
		// Set the initial phase of an empty hardware counter to exercise wrap.
		scheduler.mTimeBase+=start-scheduler.GetTick(); clock.Init(&scheduler);
	}
	bool Advance(uint32 ticks) {
		while(ticks) {
			const uint32 step=std::min(ticks,ATSCHEDULER_GETTIMETONEXT(&scheduler));
			if(!step) return false;
			ATSCHEDULER_ADVANCE_N(&scheduler,step); ticks-=step;
		}
		return true;
	}
};
struct Sink final : IATEthernetClockEventSink {
	std::vector<uint32> users,ids;
	std::function<void(uint32)> hook;
	void OnClockEvent(uint32 id,uint32 user) override { ids.push_back(id); users.push_back(user); if(hook) hook(user); }
};
}
bool ATTestAltirraEthernetClockUnits(ATPortableTestContext& context) {
	Fixture f;
	AT_PORTABLE_TEST_ASSERT(context,f.clock.GetTimestamp(0)==0 && f.clock.GetTimestamp(1)==16 && f.clock.GetTimestamp(1000)==15700);
	AT_PORTABLE_TEST_ASSERT(context,f.clock.SubtractTimestamps(15700,0)==1000 && f.clock.SubtractTimestamps(0,15700)==-1000 && f.clock.SubtractTimestamps(16,0xfffffff0U)==2);
	return true;
}
bool ATTestAltirraEthernetClockOrder(ATPortableTestContext& context) {
	Fixture f; Sink s; const uint32 later=f.clock.AddClockEvent(20,&s,2); f.clock.AddClockEvent(5,&s,1); f.clock.AddClockEvent(30,&s,3);
	AT_PORTABLE_TEST_ASSERT(context,f.Advance(4) && s.users.empty() && f.Advance(1) && s.users==std::vector<uint32>{1});
	AT_PORTABLE_TEST_ASSERT(context,f.Advance(15) && s.users.size()==2 && s.ids.back()==later && f.Advance(10) && (s.users==std::vector<uint32>{1,2,3}));
	return true;
}
bool ATTestAltirraEthernetClockCancelRoot(ATPortableTestContext& context) {
	Fixture f; Sink s; auto id=f.clock.AddClockEvent(5,&s,1); f.clock.AddClockEvent(20,&s,2); f.clock.RemoveClockEvent(id);
	AT_PORTABLE_TEST_ASSERT(context,f.Advance(5) && s.users.empty() && f.Advance(15) && s.users==std::vector<uint32>{2});
	return true;
}
bool ATTestAltirraEthernetClockCancelInterior(ATPortableTestContext& context) {
	Fixture f; Sink s; uint32 remove=0;
	for(uint32 t:{10U,50U,20U,80U,60U,30U,25U}) { const auto id=f.clock.AddClockEvent(t,&s,t); if(t==80) remove=id; }
	f.clock.RemoveClockEvent(remove);
	AT_PORTABLE_TEST_ASSERT(context,f.Advance(100) && (s.users==std::vector<uint32>{10,20,25,30,50,60}));
	return true;
}
bool ATTestAltirraEthernetClockReuse(ATPortableTestContext& context) {
	Fixture f; Sink s; const auto first=f.clock.AddClockEvent(10,&s,1); f.clock.AddClockEvent(20,&s,2); f.clock.RemoveClockEvent(first);
	const auto reused=f.clock.AddClockEvent(5,&s,3); AT_PORTABLE_TEST_ASSERT(context,reused==first && f.Advance(30) && (s.users==std::vector<uint32>{3,2}));
	return true;
}
bool ATTestAltirraEthernetClockImmediate(ATPortableTestContext& context) {
	Fixture f(100); Sink s; f.clock.AddClockEvent(100,&s,1); f.clock.AddClockEvent(99,&s,2);
	AT_PORTABLE_TEST_ASSERT(context,s.users.empty() && f.Advance(1) && s.users.size()==2 && f.Advance(10) && s.users.size()==2);
	return true;
}
bool ATTestAltirraEthernetClockWrap(ATPortableTestContext& context) {
	Fixture f(0xfffffff0U); Sink s; f.clock.AddClockEvent(0x54,&s,7);
	AT_PORTABLE_TEST_ASSERT(context,f.Advance(99) && s.users.empty() && f.Advance(1) && s.users==std::vector<uint32>{7} && f.scheduler.GetTick()==0x54);
	return true;
}
bool ATTestAltirraEthernetClockLongDeadline(ATPortableTestContext& context) {
	Fixture f; Sink s; constexpr uint32 deadline=0x1000000+10; f.clock.AddClockEvent(deadline,&s,9);
	AT_PORTABLE_TEST_ASSERT(context,f.Advance(1) && s.users.empty() && f.Advance(deadline-2) && s.users.empty() && f.Advance(1) && s.users==std::vector<uint32>{9});
	// A future deadline beyond one scheduler request needs intermediate wakes.
	f.clock.AddClockEvent(f.scheduler.GetTick()+100000100,&s,10);
	AT_PORTABLE_TEST_ASSERT(context,f.Advance(99999999) && s.users.size()==1 && f.Advance(100) && s.users.size()==1 && f.Advance(1) && (s.users==std::vector<uint32>{9,10}));
	return true;
}
bool ATTestAltirraEthernetClockRearm(ATPortableTestContext& context) {
	Fixture f; Sink s; s.hook=[&](uint32 u) { if(u==1) f.clock.AddClockEvent(f.scheduler.GetTick()+5,&s,2); };
	f.clock.AddClockEvent(5,&s,1); AT_PORTABLE_TEST_ASSERT(context,f.Advance(10) && (s.users==std::vector<uint32>{1,2}));
	return true;
}
bool ATTestAltirraEthernetClockShutdown(ATPortableTestContext& context) {
	Fixture f; Sink s; f.clock.AddClockEvent(10,&s,1); f.clock.Shutdown(); f.clock.Shutdown(); f.clock.Init(&f.scheduler);
	f.clock.AddClockEvent(20,&s,2); AT_PORTABLE_TEST_ASSERT(context,f.Advance(30) && s.users==std::vector<uint32>{2});
	s.hook=[&](uint32) { f.clock.Shutdown(); }; f.clock.AddClockEvent(35,&s,3); f.clock.AddClockEvent(40,&s,4);
	AT_PORTABLE_TEST_ASSERT(context,f.Advance(20) && (s.users==std::vector<uint32>{2,3}));
	return true;
}
