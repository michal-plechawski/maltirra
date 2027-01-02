// Native pan/zoom tool, wheel, pinch, cancellation, and emulator input priority.
#import <AppKit/AppKit.h>
#include <Carbon/Carbon.h>
#include <CoreFoundation/CoreFoundation.h>
#include <application_macos.h>
#include <commands_macos.h>
#include <inputmanager.h>
#include <vd2/system/registrymemory.h>
#include <at/attest/portabletest.h>
#include <vd2/system/Error.h>
#include <cmath>
#include <cstdio>
#include <string>

namespace {
struct AppActivationScope {
	NSApplication *mApp=[NSApplication sharedApplication];
	NSApplicationActivationPolicy mPrevious=[mApp activationPolicy];
	bool Enable() { if(![mApp setActivationPolicy:NSApplicationActivationPolicyRegular]) return false; [mApp finishLaunching]; [mApp activateIgnoringOtherApps:YES]; return true; }
	~AppActivationScope() { [mApp deactivate]; [mApp setActivationPolicy:mPrevious]; }
};
struct Fixture {
	IVDRegistryProvider *mPrevious=VDGetRegistryProvider();
	VDStringA mPreviousKey {VDRegistryAppKey::getDefaultKey()};
	VDRegistryProviderMemory mRegistry;
	vdrefptr<ATMacApplication> mApp=ATCreateMacApplication();
	Fixture() { VDSetRegistryProvider(&mRegistry); VDRegistryAppKey::setDefaultKey("NativePanZoomTests"); }
	void Create(bool visible) { ATMacApplicationOptions o; o.observeApplicationActivity=false; o.visible=visible; o.runTimer=false; o.persistPreferences=false; o.muted=true; o.allowFilePanels=false; mApp->Create(o); }
	std::string Screen() const { auto& sim=mApp->GetSimulator(); const uint16 base=sim.DebugReadWord(0x58); std::string text; for(unsigned i=0;i<960;++i) { const uint8 c=sim.DebugReadByte(uint16(base+i))&127; text.push_back(char(c<64?c+32:c<96?c-64:c)); } return text; }
	bool BootReady() { for(unsigned i=0;i<900;++i) { const auto text=Screen(); if(text.find("Altirra 8K BASIC")!=std::string::npos && text.find("Ready")!=std::string::npos) return true; mApp->Advance(1.0/60); CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false); } return false; }
	~Fixture() { if(mApp) mApp->Destroy(); VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mPrevious); }
};
struct WindowGuard {
	vdrefptr<ATUINativeWindow>& mWindow;
	~WindowGuard() { if(mWindow) { mWindow->ReleaseMouse(); mWindow->Destroy(); } }
};
struct MachineState {
	ATSimulator& sim; uint64 mTick; uint32 mCold; uint16 mPC; bool mRunning,mPaused;
	explicit MachineState(ATSimulator& s):sim(s),mTick(s.GetScheduler()->GetTick64()),mCold(s.GetColdStartId()),mPC(s.GetCPU().GetPC()),mRunning(s.IsRunning()),mPaused(s.IsPaused()) {}
	bool Unchanged() const { return sim.GetScheduler()->GetTick64()==mTick && sim.GetColdStartId()==mCold && sim.GetCPU().GetPC()==mPC && sim.IsRunning()==mRunning && sim.IsPaused()==mPaused; }
};
vdpoint32 ClientCenter(ATMacApplication& app) {
	NSView *client=reinterpret_cast<NSView *>(app.GetWindow().GetClientViewHandle());
	return vdpoint32((int)NSMidX(client.bounds),(int)NSMidY(client.bounds));
}
ATNativeInputEvent Pointer(ATNativeInputType type,vdpoint32 point,uint32 button=0,uint32 modifiers=0) {
	ATNativeInputEvent e; e.mType=type; e.mPosition=point; e.mButton=button; e.mModifiers=modifiers; e.mClickCount=1; return e;
}
bool Drag(ATMacApplication& app,vdpoint32 from,vdpoint32 to,uint32 modifiers=0) {
	auto down=Pointer(ATNativeInputType::PointerDown,from,0,modifiers);
	if(!app.HandleInput(down)) return false;
	auto move=Pointer(ATNativeInputType::PointerMove,to,0,modifiers);
	if(!app.HandleInput(move)) return false;
	auto up=Pointer(ATNativeInputType::PointerUp,to,0,modifiers);
	return app.HandleInput(up);
}
template<class T>
bool PumpUntil(const T& complete) {
	const CFAbsoluteTime deadline=CFAbsoluteTimeGetCurrent()+3.0;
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
bool Close(float a,float b) { return std::abs(a-b)<0.0001f; }
}

bool ATTestAltirraPanZoomMacToolActivationEscapeAndNoReset(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(false); auto& sim=f.mApp->GetSimulator(); f.mApp->Pause(true); MachineState state(sim);
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->IsDisplayPanZoomToolActive());
		ATExecuteMacUICommand(*f.mApp,"View.PanZoomTool",true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsDisplayPanZoomToolActive() && state.Unchanged());
		ATExecuteMacUICommand(*f.mApp,"View.PanZoomTool",true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsDisplayPanZoomToolActive() && state.Unchanged());
		bool rejected=false; try { ATExecuteMacUICommand(*f.mApp,"View.PanZoomTool yes",true); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && f.mApp->IsDisplayPanZoomToolActive() && state.Unchanged());
		ATNativeInputEvent escape; escape.mType=ATNativeInputType::KeyDown; escape.mNativeKeyCode=kVK_Escape;
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->HandleInput(escape) && !f.mApp->IsDisplayPanZoomToolActive() && state.Unchanged());
	}
	return true;
}

bool ATTestAltirraPanZoomMacGesturesAndBackgroundFallback(ATPortableTestContext& context) {
	@autoreleasepool {
		AppActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; f.Create(true);
		// Complete AppKit activation before the synchronous emulated boot loop.
		NSWindow *window=reinterpret_cast<NSWindow *>(f.mApp->GetWindow().GetWindowHandle()); [window makeKeyAndOrderFront:nil]; [NSApp activateIgnoringOtherApps:YES];
		// Deactivation from the previous test can still be queued. Retry the
		// real activation request while pumping AppKit instead of assuming that
		// a request made before that deactivation will remain in effect.
		const bool keyed=PumpUntil([&] {
			if(!NSApp.isActive) [NSApp activateIgnoringOtherApps:YES];
			if(NSApp.isActive && !window.isKeyWindow) [window makeKeyAndOrderFront:nil];
			return NSApp.isActive && window.isKeyWindow;
		});
		if(!keyed) std::fprintf(stderr,"Pan/zoom window activation: window=%p visible=%d key=%d eligible=%d active=%d policy=%ld valid=%d\n",(void *)window,(int)window.isVisible,(int)window.isKeyWindow,(int)window.canBecomeKeyWindow,(int)NSApp.isActive,(long)NSApp.activationPolicy,(int)f.mApp->GetWindow().IsValid());
		AT_PORTABLE_TEST_ASSERT(context,keyed);
		AT_PORTABLE_TEST_ASSERT(context,f.BootReady() && window.isKeyWindow);
		auto& sim=f.mApp->GetSimulator(); f.mApp->Pause(true); MachineState state(sim);
		ATExecuteMacUICommand(*f.mApp,"View.PanZoomTool",true);
		const vdpoint32 center=ClientCenter(*f.mApp);
		vdpoint32 end(center.x+36,center.y+24); const vdfloat2 pan0=f.mApp->GetDisplayPanOffset();
		AT_PORTABLE_TEST_ASSERT(context,Drag(*f.mApp,center,end));
		const vdfloat2 pan1=f.mApp->GetDisplayPanOffset(); AT_PORTABLE_TEST_ASSERT(context,(!Close(pan0.x,pan1.x)||!Close(pan0.y,pan1.y)) && !f.mApp->IsMouseCaptured() && state.Unchanged());
		const float zoom0=f.mApp->GetDisplayZoom();
		AT_PORTABLE_TEST_ASSERT(context,Drag(*f.mApp,center,end,kATNativeInputControl));
		const float zoom1=f.mApp->GetDisplayZoom(); AT_PORTABLE_TEST_ASSERT(context,!Close(zoom0,zoom1) && state.Unchanged());
		ATNativeInputEvent wheel; wheel.mType=ATNativeInputType::Scroll; wheel.mPosition=center; wheel.mScrollY=1.0f;
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->HandleInput(wheel)); const float zoom2=f.mApp->GetDisplayZoom();
		AT_PORTABLE_TEST_ASSERT(context,!Close(zoom1,zoom2) && state.Unchanged());
		wheel.mScrollY=10.0f; wheel.mbPreciseScroll=true;
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->HandleInput(wheel) && Close(f.mApp->GetDisplayZoom(),zoom2*std::pow(2.0f,1.0f/20.0f)));
		wheel.mbScrollDirectionInverted=true;
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->HandleInput(wheel) && Close(f.mApp->GetDisplayZoom(),zoom2) && state.Unchanged());
		wheel.mScrollY=1.0f; wheel.mbPreciseScroll=false; wheel.mbScrollDirectionInverted=false;
		ATNativeInputEvent pinch; pinch.mType=ATNativeInputType::Magnify; pinch.mPosition=center; pinch.mMagnification=0.25f;
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->HandleInput(pinch)); const float zoom3=f.mApp->GetDisplayZoom();
		AT_PORTABLE_TEST_ASSERT(context,!Close(zoom2,zoom3) && state.Unchanged());
		const vdfloat2 beforeInvalid=f.mApp->GetDisplayPanOffset(); const float zoomBeforeInvalid=f.mApp->GetDisplayZoom();
		wheel.mScrollY=INFINITY; AT_PORTABLE_TEST_ASSERT(context,f.mApp->HandleInput(wheel));
		pinch.mMagnification=NAN; AT_PORTABLE_TEST_ASSERT(context,f.mApp->HandleInput(pinch));
		AT_PORTABLE_TEST_ASSERT(context,Close(f.mApp->GetDisplayZoom(),zoomBeforeInvalid) && Close(f.mApp->GetDisplayPanOffset().x,beforeInvalid.x) && Close(f.mApp->GetDisplayPanOffset().y,beforeInvalid.y) && state.Unchanged());
		f.mApp->SetDisplayPanZoomToolActive(false);
		const vdfloat2 beforeMiddle=f.mApp->GetDisplayPanOffset();
		auto middleDown=Pointer(ATNativeInputType::PointerDown,center,2); auto middleMove=Pointer(ATNativeInputType::PointerMove,end,2); auto middleUp=Pointer(ATNativeInputType::PointerUp,end,2);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->HandleInput(middleDown) && f.mApp->HandleInput(middleMove) && f.mApp->HandleInput(middleUp));
		const vdfloat2 afterMiddle=f.mApp->GetDisplayPanOffset(); AT_PORTABLE_TEST_ASSERT(context,(!Close(beforeMiddle.x,afterMiddle.x)||!Close(beforeMiddle.y,afterMiddle.y)) && state.Unchanged());
		const float beforeAltWheel=f.mApp->GetDisplayZoom(); wheel.mModifiers=kATNativeInputAlt; wheel.mScrollY=1.0f;
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->HandleInput(wheel));
		AT_PORTABLE_TEST_ASSERT(context,!Close(beforeAltWheel,f.mApp->GetDisplayZoom()) && state.Unchanged());
		f.mApp->Pause(false); MachineState guestState(sim);
		f.mApp->SetMouseInputPreset(L"Mouse -> ST Mouse (port 1)"); const vdfloat2 beforeGuestDrag=f.mApp->GetDisplayPanOffset();
		auto guestDown=Pointer(ATNativeInputType::PointerDown,center,0); auto guestMove=Pointer(ATNativeInputType::PointerMove,end,0); auto guestUp=Pointer(ATNativeInputType::PointerUp,end,0);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->HandleInput(guestDown) && f.mApp->HandleInput(guestMove) && f.mApp->HandleInput(guestUp));
		AT_PORTABLE_TEST_ASSERT(context,Close(beforeGuestDrag.x,f.mApp->GetDisplayPanOffset().x) && Close(beforeGuestDrag.y,f.mApp->GetDisplayPanOffset().y) && guestState.Unchanged());
		ATExecuteMacUICommand(*f.mApp,"View.PanZoomTool",true); const vdfloat2 beforePriorityDrag=f.mApp->GetDisplayPanOffset();
		AT_PORTABLE_TEST_ASSERT(context,(sim.GetGTIA().ReadByte(0x10)&1)!=0);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->HandleInput(Pointer(ATNativeInputType::PointerDown,center)) && (sim.GetGTIA().ReadByte(0x10)&1)!=0);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->HandleInput(Pointer(ATNativeInputType::PointerMove,end)) && (sim.GetGTIA().ReadByte(0x10)&1)!=0);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->HandleInput(Pointer(ATNativeInputType::PointerUp,end)) && (sim.GetGTIA().ReadByte(0x10)&1)!=0);
		AT_PORTABLE_TEST_ASSERT(context,(!Close(beforePriorityDrag.x,f.mApp->GetDisplayPanOffset().x)||!Close(beforePriorityDrag.y,f.mApp->GetDisplayPanOffset().y)) && guestState.Unchanged());
		const vdfloat2 beforeCancel=f.mApp->GetDisplayPanOffset();
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->HandleInput(Pointer(ATNativeInputType::PointerDown,center)));
		f.mApp->SetDisplayPanZoomToolActive(false);
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->HandleInput(Pointer(ATNativeInputType::PointerMove,end)));
		AT_PORTABLE_TEST_ASSERT(context,Close(beforeCancel.x,f.mApp->GetDisplayPanOffset().x) && Close(beforeCancel.y,f.mApp->GetDisplayPanOffset().y) && !f.mApp->IsDisplayPanZoomToolActive() && !f.mApp->GetWindow().IsMouseCaptured());
	}
	return true;
}

bool ATTestAltirraPanZoomMacCancellationAndRecreate(ATPortableTestContext& context) {
	@autoreleasepool {
		AppActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; f.Create(true);
		// Complete AppKit activation before the synchronous emulated boot loop.
		NSWindow *window=reinterpret_cast<NSWindow *>(f.mApp->GetWindow().GetWindowHandle()); [window makeKeyAndOrderFront:nil]; [NSApp activateIgnoringOtherApps:YES];
		// Deactivation from the previous test can still be queued. Retry the
		// real activation request while pumping AppKit instead of assuming that
		// a request made before that deactivation will remain in effect.
		const bool keyed=PumpUntil([&] {
			if(!NSApp.isActive) [NSApp activateIgnoringOtherApps:YES];
			if(NSApp.isActive && !window.isKeyWindow) [window makeKeyAndOrderFront:nil];
			return NSApp.isActive && window.isKeyWindow;
		});
		if(!keyed) std::fprintf(stderr,"Pan/zoom window activation: window=%p visible=%d key=%d eligible=%d active=%d policy=%ld valid=%d\n",(void *)window,(int)window.isVisible,(int)window.isKeyWindow,(int)window.canBecomeKeyWindow,(int)NSApp.isActive,(long)NSApp.activationPolicy,(int)f.mApp->GetWindow().IsValid());
		AT_PORTABLE_TEST_ASSERT(context,keyed);
		AT_PORTABLE_TEST_ASSERT(context,f.BootReady() && window.isKeyWindow);
		ATExecuteMacUICommand(*f.mApp,"View.PanZoomTool",true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsDisplayPanZoomToolActive());
		const vdpoint32 center=ClientCenter(*f.mApp),end(center.x+20,center.y+12);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->HandleInput(Pointer(ATNativeInputType::PointerDown,center)) && f.mApp->GetWindow().IsMouseCaptured() && !f.mApp->IsMouseCaptured());
		const vdfloat2 beforeFocus=f.mApp->GetDisplayPanOffset();
		vdrefptr<ATUINativeWindow> other(new ATUINativeWindow);
		WindowGuard otherGuard {other};
		AT_PORTABLE_TEST_ASSERT(context,other->CreateWindow({120,120,400,300},L"Pan/zoom focus test",true));
		other->Activate();
		AT_PORTABLE_TEST_ASSERT(context,PumpUntil([&] { return !window.isKeyWindow && !f.mApp->GetWindow().IsMouseCaptured(); }));
		f.mApp->HandleInput(Pointer(ATNativeInputType::PointerMove,end));
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetDisplayPanOffset()==beforeFocus && f.mApp->IsDisplayPanZoomToolActive());
		f.mApp->GetWindow().Activate(); f.mApp->GetWindow().Focus();
		AT_PORTABLE_TEST_ASSERT(context,PumpUntil([&] { return window.isKeyWindow; }));
		other->Destroy();
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->HandleInput(Pointer(ATNativeInputType::PointerDown,center)) && f.mApp->GetWindow().IsMouseCaptured());
		const vdfloat2 beforeDeactivate=f.mApp->GetDisplayPanOffset();
		[NSNotificationCenter.defaultCenter postNotificationName:NSApplicationDidResignActiveNotification object:NSApp];
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->GetWindow().IsMouseCaptured());
		f.mApp->HandleInput(Pointer(ATNativeInputType::PointerMove,end));
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetDisplayPanOffset()==beforeDeactivate);
		vdrefptr<ATUINativeWindow> child(new ATUINativeWindow);
		WindowGuard childGuard {child};
		AT_PORTABLE_TEST_ASSERT(context,child->CreateChild(f.mApp->GetWindow().GetClientViewHandle(),71,0,0,20,20,true));
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->HandleInput(Pointer(ATNativeInputType::PointerDown,center)) && f.mApp->GetWindow().IsMouseCaptured());
		const vdfloat2 beforeLoss=f.mApp->GetDisplayPanOffset();
		const bool childCaptured=child->CaptureMouse(false);
		if(!childCaptured) { child->Destroy(); AT_PORTABLE_TEST_ASSERT(context,childCaptured); }
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->GetWindow().IsMouseCaptured());
		f.mApp->HandleInput(Pointer(ATNativeInputType::PointerMove,end));
		const bool preserved=f.mApp->GetDisplayPanOffset()==beforeLoss;
		child->ReleaseMouse(); child->Destroy();
		AT_PORTABLE_TEST_ASSERT(context,preserved);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->HandleInput(Pointer(ATNativeInputType::PointerDown,center)));
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->HandleInput(Pointer(ATNativeInputType::PointerUp,center,0,kATNativeInputCommand)) && !f.mApp->GetWindow().IsMouseCaptured());
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->HandleInput(Pointer(ATNativeInputType::PointerDown,center)) && f.mApp->GetWindow().IsMouseCaptured());
		f.mApp->Destroy(); f.Create(false);
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->IsDisplayPanZoomToolActive() && !f.mApp->IsMouseCaptured());
	}
	return true;
}
