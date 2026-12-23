#include "autosaveportablefixture.h"
using namespace AutoSavePortable;

bool ATTestAltirraAutoSaveDefaults(ATPortableTestContext& context) {
	Fixture f; f.real=12.25; f.simulated=98.75; f.coldId=0xA6593775;
	AT_PORTABLE_TEST_ASSERT(context,!f.manager->GetRewindEnabled() && f.Views().empty() && f.manager->GetCurrentRunTimeSeconds()==98.75 && f.manager->GetCurrentColdStartId()==0xA6593775);
	f.manager->Rewind(); f.CaptureNext(); AT_PORTABLE_TEST_ASSERT(context,!f.captures && f.applied.empty()); return true;
}
bool ATTestAltirraAutoSaveConnections(ATPortableTestContext& context) {
	Fixture f;
	for (unsigned i=0;i<7;++i) {
		auto c=f.Connections();
		switch(i) {
			case 0:c.mpIsVideo50Hz={};break; case 1:c.mpIsInDiskTransfer={};break;
			case 2:c.mpCreateSnapshot={};break; case 3:c.mpApplySnapshot={};break;
			case 4:c.mpRealSecondsSinceColdReset={};break; case 5:c.mpSimulatedSecondsSinceColdReset={};break; case 6:c.mpGetColdStartId={};break;
		}
		bool caught=false; try { auto m=ATCreateAutoSaveManager(std::move(c)); } catch(const MyError&) { caught=true; }
		AT_PORTABLE_TEST_ASSERT(context,caught);
	}
	f.manager->SetRewindEnabled(true); f.CaptureNext(); AT_PORTABLE_TEST_ASSERT(context,f.captures==1); return true;
}
bool ATTestAltirraAutoSaveNTSC(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); f.Frames(58); f.VBlank(); AT_PORTABLE_TEST_ASSERT(context,!f.captures);
	f.Frames(1); f.VBlank(); AT_PORTABLE_TEST_ASSERT(context,f.captures==1 && f.Views().size()==1);
	f.VBlank(); AT_PORTABLE_TEST_ASSERT(context,f.captures==1); return true;
}
bool ATTestAltirraAutoSavePAL(ATPortableTestContext& context) {
	Fixture f(true); f.manager->SetRewindEnabled(true); f.Frames(48); f.VBlank(); AT_PORTABLE_TEST_ASSERT(context,!f.captures);
	f.Frames(1); f.VBlank(); AT_PORTABLE_TEST_ASSERT(context,f.captures==1 && f.Views().size()==1); return true;
}
bool ATTestAltirraAutoSaveWallClock(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); f.CaptureNext(); f.Frames(59);
	f.date.mTicks+=9999999; f.VBlank(); AT_PORTABLE_TEST_ASSERT(context,f.captures==1);
	++f.date.mTicks; f.VBlank(); AT_PORTABLE_TEST_ASSERT(context,f.captures==2);
	f.Frames(59); f.date.mTicks-=10000000; f.VBlank(); AT_PORTABLE_TEST_ASSERT(context,f.captures==3); return true;
}
bool ATTestAltirraAutoSaveMetadata(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); f.real=12.25; f.simulated=98.75; f.CaptureNext(); const auto view=f.Views().back();
	AT_PORTABLE_TEST_ASSERT(context,view->GetTimestamp().mTicks==f.date.mTicks && view->GetRealTimeSeconds()==13.25 && view->GetSimulatedTimeSeconds()==99.75 && view->GetColdStartId()==0x12345678);
	const auto *image=view->GetImage(); const auto rect=view->GetImageBeamRect();
	AT_PORTABLE_TEST_ASSERT(context,image && image->w==2 && image->h==1 && static_cast<const uint32 *>(image->data)[0]==0x00123456 && static_cast<const uint32 *>(image->data)[1]==0x00ABCDEF && view->GetImagePAR()==1.5f && rect.left==8.5f && rect.top==9.25f && rect.right==376 && rect.bottom==248);
	return true;
}
bool ATTestAltirraAutoSaveImagePAR(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true);
	for (float par:{-2.0f,0.0f,0.1f,2.0f,10.0f,20.0f}) {
		f.par=par; f.CaptureNext(); AT_PORTABLE_TEST_ASSERT(context,f.Views().back()->GetImagePAR()==std::clamp(par,0.1f,10.0f));
	}
	return true;
}
bool ATTestAltirraAutoSaveDiskTransfer(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); f.inDiskTransfer=true; f.CaptureNext(); AT_PORTABLE_TEST_ASSERT(context,!f.captures);
	f.inDiskTransfer=false; f.VBlank(); AT_PORTABLE_TEST_ASSERT(context,f.captures==1); return true;
}
bool ATTestAltirraAutoSaveNMI(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); f.video->WriteANTIC(0x0E,0x40); f.CaptureNext();
	AT_PORTABLE_TEST_ASSERT(context,!f.captures && f.core->RunCycles(12) && !f.captures);
	AT_PORTABLE_TEST_ASSERT(context,f.NMI() && f.captures==1 && f.Views().size()==1);
	f.manager->Rewind(); AT_PORTABLE_TEST_ASSERT(context,f.core->mCPU.GetPC()==0x2400 && f.core->mCPU.GetS()==0xFA && f.core->Step()>0 && f.core->mCPU.GetS()==0xFD); return true;
}
bool ATTestAltirraAutoSaveWrongNMI(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); f.video->WriteANTIC(0x0E,0x40); f.CaptureNext();
	AT_PORTABLE_TEST_ASSERT(context,f.NMI(100) && !f.captures);
	f.VBlank(); AT_PORTABLE_TEST_ASSERT(context,f.NMI() && f.captures==1); return true;
}
bool ATTestAltirraAutoSaveDisablePending(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); f.video->WriteANTIC(0x0E,0x40); f.CaptureNext(); f.manager->SetRewindEnabled(false);
	AT_PORTABLE_TEST_ASSERT(context,f.NMI() && !f.captures && f.Views().empty());
	f.manager->SetRewindEnabled(true); f.video->WriteANTIC(0x0E,0); f.VBlank(); AT_PORTABLE_TEST_ASSERT(context,f.captures==1); return true;
}
bool ATTestAltirraAutoSaveResetPending(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); f.video->WriteANTIC(0x0E,0x40); f.CaptureNext();
	f.video->mEventManager.NotifyEvent(kATSimEvent_WarmReset);
	AT_PORTABLE_TEST_ASSERT(context,f.NMI() && !f.captures);
	f.video->WriteANTIC(0x0E,0); f.CaptureNext(); AT_PORTABLE_TEST_ASSERT(context,f.captures==1); return true;
}
bool ATTestAltirraAutoSaveRestoreCPUAndRAM(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); f.core->mCPU.SetA(0xA6); f.core->mCPU.SetX(0x59); f.core->mRAM[0x4000]=0x37; f.CaptureNext();
	f.core->mCPU.SetA(0); f.core->mCPU.SetX(0); f.core->mRAM[0x4000]=0; f.Views().front()->ApplyState();
	AT_PORTABLE_TEST_ASSERT(context,f.applied==std::vector<uint32>{1} && f.core->mCPU.GetA()==0xA6 && f.core->mCPU.GetX()==0x59 && f.core->mRAM[0x4000]==0x37 && f.core->RunCycles(12)); return true;
}
bool ATTestAltirraAutoSaveRewindThreshold(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); for(unsigned i=0;i<3;++i) f.CaptureNext();
	f.real+=0.5; f.manager->Rewind(); AT_PORTABLE_TEST_ASSERT(context,f.applied==std::vector<uint32>{3} && f.Views().size()==3);
	f.real+=0.499999; f.manager->Rewind(); AT_PORTABLE_TEST_ASSERT(context,(f.applied==std::vector<uint32>{3,2}) && f.Views().size()==2);
	f.manager->Rewind(); f.manager->Rewind(); AT_PORTABLE_TEST_ASSERT(context,(f.applied==std::vector<uint32>{3,2,1,1}) && f.Views().size()==1); return true;
}
bool ATTestAltirraAutoSaveBranchAndStaleView(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); for(unsigned i=0;i<4;++i) f.CaptureNext(); const auto old=f.Views();
	old[1]->ApplyState(); AT_PORTABLE_TEST_ASSERT(context,f.Views().size()==2 && f.applied.back()==2);
	old[3]->ApplyState(); AT_PORTABLE_TEST_ASSERT(context,f.applied.size()==1 && old[3]->GetImage());
	f.CaptureNext(); AT_PORTABLE_TEST_ASSERT(context,f.Views().size()==3 && f.captures==5); return true;
}
bool ATTestAltirraAutoSaveDisableClears(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); f.CaptureNext(); auto old=f.Views().front();
	f.manager->SetRewindEnabled(false); AT_PORTABLE_TEST_ASSERT(context,f.Views().empty() && old->GetImage()); old->ApplyState();
	AT_PORTABLE_TEST_ASSERT(context,f.applied.empty()); f.manager->SetRewindEnabled(true); f.CaptureNext(); AT_PORTABLE_TEST_ASSERT(context,f.Views().size()==1); return true;
}
bool ATTestAltirraAutoSaveResetHistory(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); f.CaptureNext(); f.coldId=0xA6593775;
	f.video->mEventManager.NotifyEvent(kATSimEvent_ColdReset); f.VBlank(); AT_PORTABLE_TEST_ASSERT(context,f.captures==1);
	f.CaptureNext(); const auto v=f.Views(); AT_PORTABLE_TEST_ASSERT(context,v.size()==2 && v[0]->GetColdStartId()==0x12345678 && v[1]->GetColdStartId()==0xA6593775); return true;
}
bool ATTestAltirraAutoSaveAppendViews(ATPortableTestContext& context) {
	Fixture f; f.manager->SetRewindEnabled(true); f.CaptureNext(); auto v=f.Views(); f.manager->GetRewindStates(v);
	AT_PORTABLE_TEST_ASSERT(context,v.size()==2 && v[0]==v[1]); return true;
}
bool ATTestAltirraAutoSaveSeparateMachines(ATPortableTestContext& context) {
	Fixture a,b; a.manager->SetRewindEnabled(true); a.CaptureNext(); b.coldId=17;
	AT_PORTABLE_TEST_ASSERT(context,a.Views().size()==1 && b.Views().empty() && b.manager->GetCurrentColdStartId()==17 && a.manager->GetCurrentColdStartId()==0x12345678);
	b.manager->SetRewindEnabled(true); b.CaptureNext(); a.Views().front()->ApplyState(); AT_PORTABLE_TEST_ASSERT(context,b.applied.empty() && b.Views().size()==1); return true;
}
