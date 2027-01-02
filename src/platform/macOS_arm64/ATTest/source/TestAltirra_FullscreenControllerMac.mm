// Native fullscreen notification, failure bridge, and callback lifetime tests.
#import <AppKit/AppKit.h>
#include <CoreFoundation/CoreFoundation.h>
#include <fullscreen_macos.h>
#include <at/atnativeui/uinativewindow.h>
#include <at/attest/portabletest.h>

// A controlled native-window source for notification-order tests. The separate
// application integration test exercises actual AppKit Spaces transitions.
@interface ATTestFullscreenWindow : NSWindow {
@public
	NSUInteger mToggleCount;
	BOOL mAutoComplete;
	BOOL mFullscreen;
}
@end
@implementation ATTestFullscreenWindow
- (NSWindowStyleMask)styleMask {
	const NSWindowStyleMask mask=[super styleMask];
	return mFullscreen ? mask|NSWindowStyleMaskFullScreen : mask&~NSWindowStyleMaskFullScreen;
}
- (void)toggleFullScreen:(id)sender {
	++mToggleCount;
	const bool entering=!mFullscreen;
	NSNotificationCenter *center=NSNotificationCenter.defaultCenter;
	[center postNotificationName:entering?NSWindowWillEnterFullScreenNotification:NSWindowWillExitFullScreenNotification object:self];
	if(mAutoComplete) {
		mFullscreen=entering;
		[center postNotificationName:entering?NSWindowDidEnterFullScreenNotification:NSWindowDidExitFullScreenNotification object:self];
	}
}
@end

namespace {
struct ActivationScope {
	NSApplication *mApp=NSApplication.sharedApplication;
	NSApplicationActivationPolicy mOld=mApp.activationPolicy;
	bool Enable() { return [mApp setActivationPolicy:NSApplicationActivationPolicyRegular] && ([mApp finishLaunching], [mApp activateIgnoringOtherApps:YES], true); }
	~ActivationScope() { [mApp deactivate]; [mApp setActivationPolicy:mOld]; }
};
ATTestFullscreenWindow *CreateWindow(bool visible) {
	ATTestFullscreenWindow *window=[[ATTestFullscreenWindow alloc] initWithContentRect:NSMakeRect(0,0,320,240)
		styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable backing:NSBackingStoreBuffered defer:NO];
	window.releasedWhenClosed=NO; window->mAutoComplete=YES;
	if(visible) [window makeKeyAndOrderFront:nil];
	return window;
}
struct WindowGuard {
	ATTestFullscreenWindow *mpWindow;
	~WindowGuard() { mpWindow->mFullscreen=NO; [mpWindow close]; [mpWindow release]; }
};
struct HostWindowGuard {
	vdrefptr<ATUINativeWindow>& mWindow;
	~HostWindowGuard() { mWindow->Destroy(); }
};
struct ObserverGuard {
	id mToken;
	~ObserverGuard() { [NSNotificationCenter.defaultCenter removeObserver:mToken]; [mToken release]; }
};
template<class T>
bool PumpUntil(const T& complete) {
	const CFAbsoluteTime deadline=CFAbsoluteTimeGetCurrent()+2.0;
	while(!complete() && CFAbsoluteTimeGetCurrent()<deadline) @autoreleasepool {
		NSEvent *event=[NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate dateWithTimeIntervalSinceNow:0.01] inMode:NSDefaultRunLoopMode dequeue:YES];
		if(event) [NSApp sendEvent:event];
		[NSApp updateWindows];
	}
	return complete();
}
}

bool ATTestAltirraFullscreenControllerMacDeferredAndCoalesced(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		ATTestFullscreenWindow *window=CreateWindow(false); WindowGuard guard {window};
		window.collectionBehavior=NSWindowCollectionBehaviorFullScreenAuxiliary;
		auto controller=ATCreateMacFullscreenController(); unsigned changes=0;
		AT_PORTABLE_TEST_ASSERT(context,controller->Attach(reinterpret_cast<VDGUIHandle>(window),[&] { ++changes; }));
		AT_PORTABLE_TEST_ASSERT(context,window.collectionBehavior==NSWindowCollectionBehaviorFullScreenAuxiliary);
		controller->SetRequested(true);
		AT_PORTABLE_TEST_ASSERT(context,controller->GetRequested() && !controller->IsActualFullscreen() && !window->mToggleCount);
		[window makeKeyAndOrderFront:nil]; [NSApp activateIgnoringOtherApps:YES];
		AT_PORTABLE_TEST_ASSERT(context,PumpUntil([&] { controller->Update(); return window->mToggleCount==1 && controller->IsActualFullscreen(); }));
		AT_PORTABLE_TEST_ASSERT(context,controller->GetRequested());
		window->mAutoComplete=NO; controller->SetRequested(false);
		AT_PORTABLE_TEST_ASSERT(context,controller->IsTransitioning() && window->mToggleCount==2);
		controller->SetRequested(true);
		window->mFullscreen=NO; window->mAutoComplete=YES;
		[NSNotificationCenter.defaultCenter postNotificationName:NSWindowDidExitFullScreenNotification object:window];
		AT_PORTABLE_TEST_ASSERT(context,PumpUntil([&] { return window->mToggleCount==3 && !controller->IsTransitioning(); }));
		[NSNotificationCenter.defaultCenter postNotificationName:NSWindowDidEnterFullScreenNotification object:window];
		AT_PORTABLE_TEST_ASSERT(context,controller->IsActualFullscreen() && controller->GetRequested() && changes>1);
		controller->Detach();
		AT_PORTABLE_TEST_ASSERT(context,window.collectionBehavior==NSWindowCollectionBehaviorFullScreenAuxiliary);
	}
	return true;
}

bool ATTestAltirraFullscreenControllerMacFailureBridge(ATPortableTestContext& context) {
	@autoreleasepool {
		vdrefptr<ATUINativeWindow> host(new ATUINativeWindow); HostWindowGuard hostGuard {host};
		AT_PORTABLE_TEST_ASSERT(context,host->CreateWindow({0,0,320,240},L"Fullscreen failure bridge",false));
		NSWindow *native=reinterpret_cast<NSWindow *>(host->GetWindowHandle());
		auto controller=ATCreateMacFullscreenController();
		AT_PORTABLE_TEST_ASSERT(context,controller->Attach(host->GetWindowHandle(),[] {}));
		__block unsigned failures=0; __block BOOL entering=NO;
		ObserverGuard observer {[[NSNotificationCenter.defaultCenter addObserverForName:[NSString stringWithUTF8String:kATNativeWindowFullscreenFailedNotification]
			object:native queue:nil usingBlock:^(NSNotification *event) { ++failures; entering=[event.userInfo[@"entering"] boolValue]; }] retain]};
		id<NSWindowDelegate> delegate=native.delegate;
		AT_PORTABLE_TEST_ASSERT(context,[delegate respondsToSelector:@selector(windowDidFailToEnterFullScreen:)] && [delegate respondsToSelector:@selector(windowDidFailToExitFullScreen:)]);
		controller->SetRequested(true);
		[NSNotificationCenter.defaultCenter postNotificationName:NSWindowWillEnterFullScreenNotification object:native];
		AT_PORTABLE_TEST_ASSERT(context,controller->IsTransitioning());
		[delegate windowDidFailToEnterFullScreen:native];
		AT_PORTABLE_TEST_ASSERT(context,failures==1 && entering && !controller->IsTransitioning() && !controller->GetRequested() && !controller->IsActualFullscreen());
		[NSNotificationCenter.defaultCenter postNotificationName:NSWindowWillExitFullScreenNotification object:native];
		[delegate windowDidFailToExitFullScreen:native];
		AT_PORTABLE_TEST_ASSERT(context,failures==2 && !entering && !controller->IsTransitioning());
		controller->Detach();

		ATTestFullscreenWindow *window=CreateWindow(false); WindowGuard guard {window}; window->mFullscreen=YES;
		AT_PORTABLE_TEST_ASSERT(context,controller->Attach(reinterpret_cast<VDGUIHandle>(window),[] {}));
		controller->SetRequested(false);
		[NSNotificationCenter.defaultCenter postNotificationName:NSWindowWillExitFullScreenNotification object:window];
		[NSNotificationCenter.defaultCenter postNotificationName:[NSString stringWithUTF8String:kATNativeWindowFullscreenFailedNotification] object:window userInfo:@{@"entering":@NO}];
		AT_PORTABLE_TEST_ASSERT(context,!controller->IsTransitioning() && controller->GetRequested() && controller->IsActualFullscreen());
		controller->Update(); AT_PORTABLE_TEST_ASSERT(context,!window->mToggleCount);
		controller->Detach();
	}
	return true;
}

bool ATTestAltirraFullscreenControllerMacDetachReattachAndCallbackLifetime(ATPortableTestContext& context) {
	@autoreleasepool {
		ATTestFullscreenWindow *first=CreateWindow(false),*second=CreateWindow(false);
		WindowGuard firstGuard {first},secondGuard {second};
		first.collectionBehavior=NSWindowCollectionBehaviorFullScreenNone;
		auto controller=ATCreateMacFullscreenController(); unsigned firstChanges=0,secondChanges=0;
		AT_PORTABLE_TEST_ASSERT(context,controller->Attach(reinterpret_cast<VDGUIHandle>(first),[&] { ++firstChanges; }));
		AT_PORTABLE_TEST_ASSERT(context,first.collectionBehavior&NSWindowCollectionBehaviorFullScreenPrimary);
		controller->Detach();
		AT_PORTABLE_TEST_ASSERT(context,first.collectionBehavior==NSWindowCollectionBehaviorFullScreenNone);
		bool releaseOnChange=false;
		AT_PORTABLE_TEST_ASSERT(context,controller->Attach(reinterpret_cast<VDGUIHandle>(second),[&] { ++secondChanges; if(releaseOnChange) controller=nullptr; }));
		releaseOnChange=true;
		[NSNotificationCenter.defaultCenter postNotificationName:NSWindowDidEnterFullScreenNotification object:first];
		AT_PORTABLE_TEST_ASSERT(context,firstChanges==2 && controller && !controller->IsActualFullscreen());
		second->mFullscreen=YES;
		[NSNotificationCenter.defaultCenter postNotificationName:NSWindowDidEnterFullScreenNotification object:second];
		AT_PORTABLE_TEST_ASSERT(context,secondChanges==2 && !controller);

		second->mFullscreen=NO;
		auto replacing=ATCreateMacFullscreenController(); bool reattach=false; unsigned replacementChanges=0;
		AT_PORTABLE_TEST_ASSERT(context,replacing->Attach(reinterpret_cast<VDGUIHandle>(first),[&] {
			if(reattach) { reattach=false; replacing->Attach(reinterpret_cast<VDGUIHandle>(second),[&] { ++replacementChanges; }); }
		}));
		reattach=true; first->mFullscreen=YES;
		[NSNotificationCenter.defaultCenter postNotificationName:NSWindowDidEnterFullScreenNotification object:first];
		AT_PORTABLE_TEST_ASSERT(context,replacementChanges==1 && !replacing->GetRequested() && !replacing->IsActualFullscreen() && !replacing->IsTransitioning());
		[NSNotificationCenter.defaultCenter postNotificationName:NSWindowWillEnterFullScreenNotification object:first];
		AT_PORTABLE_TEST_ASSERT(context,replacementChanges==1 && !replacing->GetRequested());
		replacing->Detach();
	}
	return true;
}
