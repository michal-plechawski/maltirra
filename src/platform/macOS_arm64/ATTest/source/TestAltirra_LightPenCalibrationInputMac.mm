#import <AppKit/AppKit.h>
#import <Carbon/Carbon.h>
#include <CoreFoundation/CoreFoundation.h>
#include <application_macos.h>
#include <inputmanager.h>
#include <lightpen.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>
#include <algorithm>
#include <cmath>
#include <string>
#include <tuple>

namespace {
struct AppActivationScope {
	NSApplication *mApp=[NSApplication sharedApplication];
	NSApplicationActivationPolicy mPrevious=[mApp activationPolicy];
	bool Enable() {
		if(![mApp setActivationPolicy:NSApplicationActivationPolicyRegular]) return false;
		[mApp finishLaunching];
		[mApp activateIgnoringOtherApps:YES];
		return true;
	}
	~AppActivationScope() { [mApp deactivate]; [mApp setActivationPolicy:mPrevious]; }
};

struct RegistryScope {
	IVDRegistryProvider *mpPrevious=VDGetRegistryProvider();
	VDStringA mPreviousKey {VDRegistryAppKey::getDefaultKey()};
	VDRegistryProviderMemory mProvider;
	RegistryScope() { VDSetRegistryProvider(&mProvider); VDRegistryAppKey::setDefaultKey("LightPenCalibrationInputMacTests"); }
	~RegistryScope() { VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mpPrevious); }
};

struct Fixture {
	RegistryScope mRegistry;
	vdrefptr<ATMacApplication> mApp=ATCreateMacApplication();
	Fixture() { [NSApplication sharedApplication]; }
	void Create(bool visible) {
		ATMacApplicationOptions options; options.observeApplicationActivity=false; options.visible=visible;
		options.runTimer=false; options.persistPreferences=false; options.muted=true; options.allowFilePanels=false;
		mApp->Create(options);
	}
	std::string Screen() const {
		auto& sim=mApp->GetSimulator(); const uint16 base=sim.DebugReadWord(0x58); std::string text;
		for(unsigned i=0;i<960;++i) {
			const uint8 c=sim.DebugReadByte(uint16(base+i))&127;
			text.push_back(char(c<64?c+32:c<96?c-64:c));
		}
		return text;
	}
	bool BootReady() {
		for(unsigned i=0;i<900;++i) {
			const auto text=Screen();
			if(text.find("Altirra 8K BASIC")!=std::string::npos && text.find("Ready")!=std::string::npos) return true;
			mApp->Advance(1.0/60.0);
			CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
		}
		return false;
	}
	~Fixture() { if(mApp) mApp->Destroy(); }
};

struct MachineState {
	ATSimulator& mSim;
	uint64 mTick;
	uint32 mColdStart;
	uint16 mPC;
	bool mRunning,mPaused;
	explicit MachineState(ATSimulator& sim)
		: mSim(sim),mTick(sim.GetScheduler()->GetTick64()),mColdStart(sim.GetColdStartId()),mPC(sim.GetCPU().GetPC()),mRunning(sim.IsRunning()),mPaused(sim.IsPaused()) {}
	bool Unchanged() const {
		return mSim.GetScheduler()->GetTick64()==mTick && mSim.GetColdStartId()==mColdStart
			&& mSim.GetCPU().GetPC()==mPC && mSim.IsRunning()==mRunning && mSim.IsPaused()==mPaused;
	}
};

struct TriggerCorrectionObserver {
	ATLightPenPort& mPort;
	vdfunction<void(bool,int,int)> mCallback;
	std::vector<std::tuple<bool,int,int>> mEvents;
	explicit TriggerCorrectionObserver(ATLightPenPort& port):mPort(port) {
		mCallback=[this](bool phase,int x,int y) { mEvents.emplace_back(phase,x,y); };
		mPort.OnTriggerCorrectionEvent().Add(&mCallback);
	}
	~TriggerCorrectionObserver() { mPort.OnTriggerCorrectionEvent().Remove(&mCallback); }
};

template<class T>
bool PumpUntil(const T& complete) {
	const CFAbsoluteTime deadline=CFAbsoluteTimeGetCurrent()+1.0;
	while(!complete() && CFAbsoluteTimeGetCurrent()<deadline) {
		@autoreleasepool {
			NSEvent *event=[NSApp nextEventMatchingMask:NSEventMaskAny
				untilDate:[NSDate dateWithTimeIntervalSinceNow:0.01]
				inMode:NSDefaultRunLoopMode dequeue:YES];
			if(event) [NSApp sendEvent:event];
			[NSApp updateWindows];
		}
	}
	return complete();
}

NSView *FindVideoView(NSView *client) {
	for(NSView *child in client.subviews) {
		if([child.identifier isEqualToString:@"altirra.hud"]) continue;
		if(child.bounds.size.width>0 && child.bounds.size.height>0) return child;
		if(NSView *nested=FindVideoView(child)) return nested;
	}
	return nil;
}

void SendMouse(NSWindow *window,NSEventType type,NSPoint point,NSInteger eventNumber) {
	NSEvent *event=[NSEvent mouseEventWithType:type location:point modifierFlags:0 timestamp:0
		windowNumber:window.windowNumber context:nil eventNumber:eventNumber clickCount:1 pressure:type==NSEventTypeLeftMouseDown?1.0f:0.0f];
	[window sendEvent:event];
}
void SendMove(NSWindow *window,NSPoint point) { SendMouse(window,NSEventTypeMouseMoved,point,301); }
void SendDown(NSWindow *window,NSPoint point) { SendMouse(window,NSEventTypeLeftMouseDown,point,302); }
void SendUp(NSWindow *window,NSPoint point) { SendMouse(window,NSEventTypeLeftMouseUp,point,303); }
void SendClick(NSWindow *window,NSPoint point) { SendDown(window,point); SendUp(window,point); }

vdint2 Adjust(ATLightPenPort& port) { return port.GetAdjust(true); }
}

bool ATTestAltirraLightPenCalibrationInputMac(ATPortableTestContext& context) {
	@autoreleasepool {
		AppActivationScope activation;
		AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f;
		f.Create(true);
		NSWindow *window=reinterpret_cast<NSWindow *>(f.mApp->GetWindow().GetWindowHandle());
		[window makeKeyAndOrderFront:nil];
		[NSApp activateIgnoringOtherApps:YES];
		AT_PORTABLE_TEST_ASSERT(context,PumpUntil([&] { return window.isKeyWindow; }));
		[window setAcceptsMouseMovedEvents:YES];
		AT_PORTABLE_TEST_ASSERT(context,f.BootReady() && window.isKeyWindow);

		auto& sim=f.mApp->GetSimulator();
		f.mApp->SetMouseAutoCapture(false);
		f.mApp->SetMouseInputPreset(L"Mouse -> Light Pen (CX-70/CX-75)");
		AT_PORTABLE_TEST_ASSERT(context,sim.GetInputManager()->IsMouseMapped() && sim.GetInputManager()->IsMouseAbsoluteMode());
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->IsMouseAutoCapture() && !f.mApp->IsLightPenCalibrationActive());
		ATLightPenPort *lightPen=sim.GetLightPenPort();
		AT_PORTABLE_TEST_ASSERT(context,lightPen!=nullptr);
		TriggerCorrectionObserver observed(*lightPen);
		// With the app timer disabled, seed the port's active device selector;
		// native mouse events below still generate every calibration trigger.
		lightPen->SetPosition(true,128,80);
		const vdint2 adjustBefore=Adjust(*lightPen);
		const vdint2 gunAdjustBefore=lightPen->GetAdjust(false);
		MachineState machine(sim);

		NSView *client=reinterpret_cast<NSView *>(f.mApp->GetWindow().GetClientViewHandle());
		NSView *video=FindVideoView(client);
		AT_PORTABLE_TEST_ASSERT(context,video!=nil && video.bounds.size.width>40 && video.bounds.size.height>30);
		AT_PORTABLE_TEST_ASSERT(context,window.isKeyWindow && window.canBecomeKeyWindow);
		const NSPoint center(NSMidX(video.bounds),NSMidY(video.bounds));
		const NSPoint clientCenter=[video convertPoint:center toView:client];
		AT_PORTABLE_TEST_ASSERT(context,[client hitTest:clientCenter]==client);
		const NSPoint reference=[video convertPoint:center toView:nil];
		const NSPoint target=[video convertPoint:NSMakePoint(center.x+12,center.y+10) toView:nil];

		f.mApp->SetLightPenCalibrationActive(true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsLightPenCalibrationActive());
		SendMove(window,reference);
		SendDown(window,reference);
		AT_PORTABLE_TEST_ASSERT(context,observed.mEvents.size()==1 && std::get<0>(observed.mEvents[0]));
		AT_PORTABLE_TEST_ASSERT(context,Adjust(*lightPen)==adjustBefore && f.mApp->IsLightPenCalibrationActive());
		SendUp(window,reference);
		AT_PORTABLE_TEST_ASSERT(context,observed.mEvents.size()==2 && !std::get<0>(observed.mEvents[1]));
		AT_PORTABLE_TEST_ASSERT(context,Adjust(*lightPen)==adjustBefore && f.mApp->IsLightPenCalibrationActive());
		SendMove(window,target);
		SendClick(window,target);
		AT_PORTABLE_TEST_ASSERT(context,observed.mEvents.size()==4);
		AT_PORTABLE_TEST_ASSERT(context,std::get<0>(observed.mEvents[2]) && !std::get<0>(observed.mEvents[3]));
		const int expectedX=std::get<1>(observed.mEvents[0])-std::get<1>(observed.mEvents[2]);
		const int expectedY=std::get<2>(observed.mEvents[0])-std::get<2>(observed.mEvents[2]);
		AT_PORTABLE_TEST_ASSERT(context,expectedX!=0 && expectedY!=0 && std::abs(expectedX)<114 && std::abs(expectedY)<114);
		const vdint2 adjustAfter=Adjust(*lightPen);
		AT_PORTABLE_TEST_ASSERT(context,adjustAfter.x==adjustBefore.x+expectedX && adjustAfter.y==adjustBefore.y+expectedY);
		AT_PORTABLE_TEST_ASSERT(context,lightPen->GetAdjust(false)==gunAdjustBefore);
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->IsLightPenCalibrationActive());
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->IsDisplayPanZoomToolActive() && !f.mApp->IsMouseCaptured() && !f.mApp->GetWindow().IsMouseCaptured());
		AT_PORTABLE_TEST_ASSERT(context,machine.Unchanged());

		// Escape cancels a fresh calibration without changing its existing offset.
		f.mApp->SetLightPenCalibrationActive(true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsLightPenCalibrationActive());
		NSEvent *escape=[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0
			windowNumber:window.windowNumber context:nil characters:@"\e" charactersIgnoringModifiers:@"\e" isARepeat:NO keyCode:kVK_Escape];
		[window sendEvent:escape];
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->IsLightPenCalibrationActive() && Adjust(*lightPen)==adjustAfter);
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->IsDisplayPanZoomToolActive() && !f.mApp->IsMouseCaptured() && !f.mApp->GetWindow().IsMouseCaptured());
		AT_PORTABLE_TEST_ASSERT(context,machine.Unchanged());
	}
	return true;
}
