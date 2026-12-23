#include "autosaveportablefixture.h"
using namespace AutoSavePortable;

bool ATTestAltirraAutoSaveRetention(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true);
	const std::vector<std::pair<unsigned,std::vector<uint32>>> expected {
		{5,{1,2,3,4,5}}, {8,{1,3,4,5,6,7,8}},
		{25,{3,4,12,16,18,19,20,21,22,23,24,25}},
		{40,{3,4,22,25,30,31,34,35,36,37,38,39,40}},
		{80,{3,4,45,52,63,66,70,72,73,75,76,77,78,79,80}}
	};
	for(unsigned serial=1;serial<=80;++serial) {
		f.coldId=serial; f.CaptureNext();
		for(const auto& [at,values]:expected) if(at==serial) AT_PORTABLE_TEST_ASSERT(context,f.Sequences()==values);
	}
	return true;
}
bool ATTestAltirraAutoSaveRewindFarHistory(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true);
	for(unsigned i=1;i<=25;++i) { f.coldId=i; f.CaptureNext(); }
	auto v=f.Views(); v[2]->ApplyState(); AT_PORTABLE_TEST_ASSERT(context,f.Sequences()==std::vector<uint32>({3,4,12}));
	for(unsigned i=26;i<=30;++i) { f.coldId=i; f.CaptureNext(); }
	AT_PORTABLE_TEST_ASSERT(context,f.Sequences()==std::vector<uint32>({3,4,12,26,27,28,29,30})); return true;
}
bool ATTestAltirraAutoSaveViewLifetime(ATPortableTestContext& context) {
	vdrefptr<IATAutoSaveView> view;
	{ Fixture f; f.manager->SetRewindEnabled(true); f.CaptureNext(); view=f.Views().front(); }
	AT_PORTABLE_TEST_ASSERT(context,view->GetImage() && view->GetImagePAR()==1.5f && view->GetColdStartId()==0x12345678);
	view->ApplyState(); AT_PORTABLE_TEST_ASSERT(context,view->GetImage()->w==2); return true;
}
bool ATTestAltirraAutoSaveShutdownPending(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); f.video->WriteANTIC(0x0E,0x40); f.CaptureNext(); f.manager=nullptr;
	f.video->mEventManager.NotifyEvent(kATSimEvent_ColdReset); f.VBlank();
	AT_PORTABLE_TEST_ASSERT(context,f.NMI() && !f.captures && f.core->RunCycles(12)); return true;
}
bool ATTestAltirraAutoSaveEarlierSubscriberShutdown(ATPortableTestContext& context) {
	for(auto event:{kATSimEvent_VBLANK,kATSimEvent_WarmReset,kATSimEvent_ColdReset}) {
		Fixture f; f.manager->SetRewindEnabled(true); f.video->WriteANTIC(0x0E,0x40); f.CaptureNext();
		const uint32 closer=f.video->mEventManager.AddEventCallback(event,[&] { f.manager=nullptr; });
		f.video->mEventManager.NotifyEvent(event); f.video->mEventManager.RemoveEventCallback(closer);
		AT_PORTABLE_TEST_ASSERT(context,!f.manager && f.NMI() && !f.captures);
	}
	return true;
}
bool ATTestAltirraAutoSaveCaptureFailure(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true);
	for(unsigned i=1;i<=8;++i) { f.coldId=i; f.CaptureNext(); } const auto before=f.Sequences();
	f.failCapture=true; bool caught=false; try { f.CaptureNext(); } catch(const MyError&) { caught=true; }
	AT_PORTABLE_TEST_ASSERT(context,caught && f.Sequences()==before);
	f.failCapture=false; f.coldId=9; f.VBlank(); AT_PORTABLE_TEST_ASSERT(context,f.captures==10 && f.Sequences()==std::vector<uint32>({3,4,5,6,7,8,9})); return true;
}
bool ATTestAltirraAutoSaveApplyFailure(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true);
	for(unsigned i=1;i<=4;++i) { f.coldId=i; f.CaptureNext(); } auto v=f.Views();
	f.failApply=true; bool caught=false; try { v[0]->ApplyState(); } catch(const MyError&) { caught=true; }
	AT_PORTABLE_TEST_ASSERT(context,caught && f.Views().size()==4 && f.applied.empty());
	f.failApply=false; v[0]->ApplyState(); AT_PORTABLE_TEST_ASSERT(context,f.Views().size()==1 && f.applied==std::vector<uint32>{1}); return true;
}
bool ATTestAltirraAutoSaveInvalidSnapshot(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); f.CaptureNext();
	for(unsigned kind=0;kind<3;++kind) {
		f.missingState=kind==0; f.invalidInfo=kind==0 ? 0 : kind; bool caught=false;
		try { f.CaptureNext(); } catch(const MyError&) { caught=true; }
		AT_PORTABLE_TEST_ASSERT(context,caught && f.Views().size()==1);
	}
	f.missingState=false; f.invalidInfo=0; f.VBlank(); AT_PORTABLE_TEST_ASSERT(context,f.captures==5 && f.Views().size()==2); return true;
}
bool ATTestAltirraAutoSaveNMIException(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); f.video->WriteANTIC(0x0E,0x40); f.CaptureNext();
	f.failCapture=true; bool caught=false; try { f.NMI(); } catch(const MyError&) { caught=true; }
	AT_PORTABLE_TEST_ASSERT(context,caught && f.Views().empty());
	f.failCapture=false; AT_PORTABLE_TEST_ASSERT(context,f.core->RunCycles(32) && f.captures==1);
	f.VBlank(); AT_PORTABLE_TEST_ASSERT(context,f.NMI() && f.captures==2 && f.Views().size()==1); return true;
}
bool ATTestAltirraAutoSaveCaptureReentry(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); bool nested=false;
	f.onCapture=[&] { if(!nested) { nested=true; f.VBlank(); } };
	f.CaptureNext(); AT_PORTABLE_TEST_ASSERT(context,nested && f.captures==1 && f.Views().size()==1); return true;
}
bool ATTestAltirraAutoSaveCancelCapture(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); f.CaptureNext();
	f.onCapture=[&] { f.manager->SetRewindEnabled(false); f.manager->SetRewindEnabled(true); };
	f.CaptureNext(); AT_PORTABLE_TEST_ASSERT(context,f.Views().empty() && f.captures==2);
	f.onCapture={}; f.VBlank(); AT_PORTABLE_TEST_ASSERT(context,f.Views().size()==1 && f.captures==3); return true;
}
bool ATTestAltirraAutoSaveResetDuringCapture(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true);
	f.onCapture=[&] { f.video->mEventManager.NotifyEvent(kATSimEvent_ColdReset); };
	f.CaptureNext(); AT_PORTABLE_TEST_ASSERT(context,f.Views().empty());
	f.onCapture={}; f.VBlank(); AT_PORTABLE_TEST_ASSERT(context,f.captures==1);
	f.CaptureNext(); AT_PORTABLE_TEST_ASSERT(context,f.captures==2 && f.Views().size()==1); return true;
}
bool ATTestAltirraAutoSaveCancelApply(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); f.CaptureNext(); auto view=f.Views().front();
	f.onApply=[&] { f.manager->SetRewindEnabled(false); }; view->ApplyState();
	AT_PORTABLE_TEST_ASSERT(context,f.applied==std::vector<uint32>{1} && f.Views().empty() && !f.manager->GetRewindEnabled()); return true;
}
bool ATTestAltirraAutoSaveApplyReentry(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); f.CaptureNext(); auto view=f.Views().front(); bool nested=false;
	f.onApply=[&] { if(!nested) { nested=true; view->ApplyState(); f.VBlank(); } }; view->ApplyState();
	AT_PORTABLE_TEST_ASSERT(context,nested && f.applied==std::vector<uint32>{1} && f.Views().size()==1 && f.captures==1); return true;
}
bool ATTestAltirraAutoSaveReleaseDuringCapture(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); f.onCapture=[&] { f.manager=nullptr; }; f.CaptureNext();
	AT_PORTABLE_TEST_ASSERT(context,!f.manager && f.captures==1); f.VBlank();
	AT_PORTABLE_TEST_ASSERT(context,f.captures==1 && f.core->RunCycles(12)); return true;
}
bool ATTestAltirraAutoSaveReleaseDuringApply(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); f.CaptureNext(); auto view=f.Views().front();
	f.onApply=[&] { f.manager=nullptr; }; view->ApplyState();
	AT_PORTABLE_TEST_ASSERT(context,!f.manager && f.applied==std::vector<uint32>{1}); view->ApplyState();
	AT_PORTABLE_TEST_ASSERT(context,f.applied.size()==1 && view->GetImage()); return true;
}
bool ATTestAltirraAutoSaveRewindQueryCancellation(ATPortableTestContext& context) {
	Fixture f; f.manager=nullptr; auto c=f.Connections(); bool cancel=false;
	c.mpRealSecondsSinceColdReset=[&] { if(cancel) f.manager->SetRewindEnabled(false); return f.real; };
	f.manager=ATCreateAutoSaveManager(std::move(c)); f.manager->SetRewindEnabled(true); f.CaptureNext(); f.CaptureNext();
	cancel=true; f.manager->Rewind(); AT_PORTABLE_TEST_ASSERT(context,f.Views().empty() && f.applied.empty()); return true;
}
bool ATTestAltirraAutoSaveCadenceQueryCancellation(ATPortableTestContext& context) {
	Fixture f; f.manager=nullptr; auto c=f.Connections(); bool cancel=true;
	c.mpIsVideo50Hz=[&] { if(cancel) { f.manager->SetRewindEnabled(false); f.manager->SetRewindEnabled(true); } return false; };
	f.manager=ATCreateAutoSaveManager(std::move(c)); f.manager->SetRewindEnabled(true); f.CaptureNext();
	AT_PORTABLE_TEST_ASSERT(context,!f.captures); cancel=false; f.VBlank(); AT_PORTABLE_TEST_ASSERT(context,f.captures==1); return true;
}
bool ATTestAltirraAutoSaveQueryOwnerLifetime(ATPortableTestContext& context) {
	Fixture f; f.manager=nullptr; auto c=f.Connections();
	c.mpSimulatedSecondsSinceColdReset=[&] { f.manager=nullptr; return 12.25; };
	f.manager=ATCreateAutoSaveManager(std::move(c));
	AT_PORTABLE_TEST_ASSERT(context,f.manager->GetCurrentRunTimeSeconds()==12.25 && !f.manager);
	auto c2=f.Connections(); c2.mpGetColdStartId=[&] { f.manager=nullptr; return uint32(0xA6593775); };
	f.manager=ATCreateAutoSaveManager(std::move(c2)); AT_PORTABLE_TEST_ASSERT(context,f.manager->GetCurrentColdStartId()==0xA6593775 && !f.manager); return true;
}
bool ATTestAltirraAutoSaveDefaultClock(ATPortableTestContext& context) {
	Fixture f; f.manager=nullptr; auto c=f.Connections(); c.mpGetCurrentDate={}; f.manager=ATCreateAutoSaveManager(std::move(c));
	f.manager->SetRewindEnabled(true); const auto before=VDGetCurrentDate(); f.Frames(59); f.VBlank(); const auto after=VDGetCurrentDate();
	AT_PORTABLE_TEST_ASSERT(context,f.captures==1 && f.Views().front()->GetTimestamp()>=before && f.Views().front()->GetTimestamp()<=after); return true;
}
bool ATTestAltirraAutoSaveEventException(ATPortableTestContext& context) {
	ATSimulatorEventManager events; unsigned hits=0; bool nested=false;
	const uint32 survivor=events.AddEventCallback(kATSimEvent_VBLANK,[&] { ++hits; });
	const uint32 throwing=events.AddEventCallback(kATSimEvent_VBLANK,[&] { if(!nested) { nested=true; events.NotifyEvent(kATSimEvent_VBLANK); } throw MyError("nested event failure"); });
	bool caught=false; try { events.NotifyEvent(kATSimEvent_VBLANK); } catch(const MyError&) { caught=true; }
	events.RemoveEventCallback(throwing); events.NotifyEvent(kATSimEvent_VBLANK); events.RemoveEventCallback(survivor);
	AT_PORTABLE_TEST_ASSERT(context,caught && hits==1); return true;
}
