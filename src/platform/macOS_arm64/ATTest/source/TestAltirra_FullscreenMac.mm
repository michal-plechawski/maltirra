// Native fullscreen command, persistence, deferred requests, and AppKit Spaces integration.
#import <AppKit/AppKit.h>
#include <CoreFoundation/CoreFoundation.h>
#include <application_macos.h>
#include <commands_macos.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>
#include <vd2/system/Error.h>
#include <cmath>

namespace {
constexpr const char *kProfile="Profiles\\00000000";
struct RegistryScope {
	IVDRegistryProvider *mPrevious=VDGetRegistryProvider(); VDStringA mPreviousKey{VDRegistryAppKey::getDefaultKey()}; VDRegistryProviderMemory mRegistry;
	RegistryScope() { VDSetRegistryProvider(&mRegistry); VDRegistryAppKey::setDefaultKey("NativeFullscreenTests"); }
	~RegistryScope() { VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mPrevious); }
};
struct AppActivationScope {
	NSApplication *mApp=[NSApplication sharedApplication]; NSApplicationActivationPolicy mPrevious=[mApp activationPolicy];
	bool Enable() { return [mApp setActivationPolicy:NSApplicationActivationPolicyRegular] && ([mApp finishLaunching], [mApp activateIgnoringOtherApps:YES], true); }
	~AppActivationScope() { [mApp deactivate]; [mApp setActivationPolicy:mPrevious]; }
};
struct AppFixture {
	vdrefptr<ATMacApplication> mApp=ATCreateMacApplication();
	void Create(bool visible,bool persist=false) { ATMacApplicationOptions o; o.observeApplicationActivity=false; o.visible=visible; o.runTimer=false; o.persistPreferences=persist; o.muted=true; o.allowFilePanels=false; mApp->Create(o); }
	~AppFixture() { if(mApp) mApp->Destroy(); }
};
struct MachineState {
	ATSimulator& mSim; uint64 mTick; uint32 mCold; uint16 mPC; bool mRunning,mPaused;
	explicit MachineState(ATSimulator& sim):mSim(sim),mTick(sim.GetScheduler()->GetTick64()),mCold(sim.GetColdStartId()),mPC(sim.GetCPU().GetPC()),mRunning(sim.IsRunning()),mPaused(sim.IsPaused()) {}
	bool Unchanged() const { return mSim.GetScheduler()->GetTick64()==mTick && mSim.GetColdStartId()==mCold && mSim.GetCPU().GetPC()==mPC && mSim.IsRunning()==mRunning && mSim.IsPaused()==mPaused; }
};
template<class T>
bool PumpUntil(const T& complete,double timeout=15.0) {
	const CFAbsoluteTime deadline=CFAbsoluteTimeGetCurrent()+timeout;
	while(!complete() && CFAbsoluteTimeGetCurrent()<deadline) {
		@autoreleasepool {
			NSEvent *event=[NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate dateWithTimeIntervalSinceNow:0.01] inMode:NSDefaultRunLoopMode dequeue:YES];
			if(event) [NSApp sendEvent:event];
			[NSApp updateWindows];
		}
	}
	return complete();
}
struct FullscreenNotices {
	unsigned mWillEnter=0,mDidEnter=0,mWillExit=0,mDidExit=0;
	bool mbSawTransition=false;
	std::vector<id> mTokens;
	FullscreenNotices(NSWindow *window,ATMacApplication& app) {
		auto *self=this; ATMacApplication *application=&app;
		const NSNotificationName names[]={NSWindowWillEnterFullScreenNotification,NSWindowDidEnterFullScreenNotification,NSWindowWillExitFullScreenNotification,NSWindowDidExitFullScreenNotification};
		for(unsigned i=0;i<4;++i) {
			id token=[NSNotificationCenter.defaultCenter addObserverForName:names[i] object:window queue:nil usingBlock:^(NSNotification *) {
				if(i==0) ++self->mWillEnter; else if(i==1) ++self->mDidEnter; else if(i==2) ++self->mWillExit; else ++self->mDidExit;
				self->mbSawTransition=self->mbSawTransition || application->IsFullscreenTransitioning();
			}];
			mTokens.push_back([token retain]);
		}
	}
	~FullscreenNotices() { for(id token:mTokens) { [NSNotificationCenter.defaultCenter removeObserver:token]; [token release]; } }
};
struct FullscreenCleanup {
	ATMacApplication *mpApp;
	~FullscreenCleanup() {
		if(mpApp && mpApp->SetFullscreen(false)) PumpUntil([&] { return !mpApp->IsFullscreenActive() && !mpApp->IsFullscreenTransitioning(); },15.0);
	}
};
bool Near(CGFloat a,CGFloat b) { return std::abs(a-b)<2.0; }
}

bool ATTestAltirraFullscreenMacHiddenDeferredLifetimeToolsAndNoReset(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; AppFixture f; f.Create(false); auto& sim=f.mApp->GetSimulator(); f.mApp->Pause(true); MachineState machine(sim);
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->IsFullscreen() && !f.mApp->IsFullscreenActive() && !f.mApp->IsFullscreenTransitioning());
		f.mApp->SetDisplayPanZoomToolActive(true); f.mApp->SetLightPenCalibrationActive(true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsLightPenCalibrationActive() && !f.mApp->IsDisplayPanZoomToolActive());
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetFullscreen(true) && f.mApp->IsFullscreen() && !f.mApp->IsFullscreenActive() && !f.mApp->IsFullscreenTransitioning() && machine.Unchanged());
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetFullscreen(false) && !f.mApp->IsFullscreen() && !f.mApp->IsFullscreenActive() && machine.Unchanged());
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsLightPenCalibrationActive());
		f.mApp->Destroy();
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->IsFullscreen() && !f.mApp->IsFullscreenActive() && !f.mApp->IsFullscreenTransitioning() && !f.mApp->SetFullscreen(true));
	}
	return true;
}

bool ATTestAltirraFullscreenMacProfilePersistenceMalformedAndEmbedding(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; AppFixture f; VDRegistryAppKey key(kProfile,true);
		f.Create(false,true); AT_PORTABLE_TEST_ASSERT(context,!f.mApp->IsFullscreen() && !f.mApp->IsFullscreenActive());
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetFullscreen(true) && f.mApp->IsFullscreen() && !f.mApp->IsFullscreenActive());
		f.mApp->Destroy(); AT_PORTABLE_TEST_ASSERT(context,key.getBool("Display: Full screen",false));
		f.Create(false,true); AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsFullscreen() && !f.mApp->IsFullscreenActive() && !f.mApp->IsFullscreenTransitioning());
		f.mApp->SetFullscreen(false); f.mApp->Destroy();
		key.setString("Display: Full screen",L"malformed");
		f.Create(false,true); AT_PORTABLE_TEST_ASSERT(context,!f.mApp->IsFullscreen() && !f.mApp->IsFullscreenActive()); f.mApp->Destroy();
		key.setBool("Display: Full screen",true);
		f.Create(false,false); AT_PORTABLE_TEST_ASSERT(context,!f.mApp->IsFullscreen() && !f.mApp->IsFullscreenActive());
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetFullscreen(true) && f.mApp->IsFullscreen() && !f.mApp->IsFullscreenActive());
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetFullscreen(false) && !f.mApp->IsFullscreen()); f.mApp->Destroy();
		AT_PORTABLE_TEST_ASSERT(context,key.getBool("Display: Full screen",false));
	}
	return true;
}

bool ATTestAltirraFullscreenMacCommandArgumentsAndNoReset(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; AppFixture f; f.Create(false); auto& sim=f.mApp->GetSimulator(); f.mApp->Pause(true); MachineState machine(sim);
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->IsFullscreen() && !f.mApp->IsFullscreenActive());
		ATExecuteMacUICommand(*f.mApp,"View.ToggleFullScreen",true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsFullscreen() && !f.mApp->IsFullscreenActive() && !f.mApp->IsFullscreenTransitioning() && machine.Unchanged());
		bool rejected=false; try { ATExecuteMacUICommand(*f.mApp,"View.ToggleFullScreen on",true); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && f.mApp->IsFullscreen() && !f.mApp->IsFullscreenActive() && machine.Unchanged());
		ATExecuteMacUICommand(*f.mApp,"View.ToggleFullScreen",true);
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->IsFullscreen() && !f.mApp->IsFullscreenActive() && machine.Unchanged());
	}
	return true;
}

bool ATTestAltirraFullscreenMacAppKitSpacesTransitionsAndRapidRequests(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; AppActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		AppFixture f; f.Create(true,false); FullscreenCleanup cleanup{f.mApp};
		NSWindow *window=reinterpret_cast<NSWindow *>(f.mApp->GetWindow().GetWindowHandle());
		AT_PORTABLE_TEST_ASSERT(context,window && PumpUntil([&] { return window.isKeyWindow; }));
		auto& sim=f.mApp->GetSimulator(); MachineState running(sim);
		AT_PORTABLE_TEST_ASSERT(context,sim.IsRunning() && !sim.IsPaused());
		const NSRect originalFrame=window.frame; NSView *client=reinterpret_cast<NSView *>(f.mApp->GetWindow().GetClientViewHandle());
		const NSSize originalClientSize=client.bounds.size;
		FullscreenNotices notices(window,*f.mApp);
		// Reverse an actual in-flight entry: the follow-up exit must occur only
		// after AppKit has finished entering, with the last request preserved.
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetFullscreen(true) && f.mApp->IsFullscreen());
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetFullscreen(false));
		AT_PORTABLE_TEST_ASSERT(context,PumpUntil([&] { return !f.mApp->IsFullscreenActive() && !f.mApp->IsFullscreenTransitioning(); }));
		AT_PORTABLE_TEST_ASSERT(context,notices.mDidEnter>=1 && notices.mDidExit>=1 && !f.mApp->IsFullscreen() && running.Unchanged());
		f.mApp->Pause(true); MachineState machine(sim);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetFullscreen(true) && f.mApp->IsFullscreen());
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetFullscreen(false) && f.mApp->SetFullscreen(true) && f.mApp->IsFullscreen());
		AT_PORTABLE_TEST_ASSERT(context,PumpUntil([&] { return f.mApp->IsFullscreenActive() && !f.mApp->IsFullscreenTransitioning(); }));
		AT_PORTABLE_TEST_ASSERT(context,notices.mbSawTransition && notices.mDidEnter>=2 && (window.styleMask&NSWindowStyleMaskFullScreen) && f.mApp->IsFullscreen() && machine.Unchanged());
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetFullscreen(false) && PumpUntil([&] { return !f.mApp->IsFullscreenActive() && !f.mApp->IsFullscreenTransitioning(); }));
		AT_PORTABLE_TEST_ASSERT(context,notices.mDidExit>=2 && !(window.styleMask&NSWindowStyleMaskFullScreen) && !f.mApp->IsFullscreen() && machine.Unchanged());
		const NSRect restoredFrame=window.frame; const NSSize restoredClientSize=client.bounds.size;
		AT_PORTABLE_TEST_ASSERT(context,Near(NSWidth(restoredFrame),NSWidth(originalFrame)) && Near(NSHeight(restoredFrame),NSHeight(originalFrame)) && Near(restoredClientSize.width,originalClientSize.width) && Near(restoredClientSize.height,originalClientSize.height));
	}
	return true;
}
