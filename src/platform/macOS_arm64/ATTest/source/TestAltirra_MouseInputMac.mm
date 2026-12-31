#import <AppKit/AppKit.h>
#include <CoreFoundation/CoreFoundation.h>
#include <application_macos.h>
#include <inputmanager.h>
#include <inputpointer.h>
#include <at/attest/portabletest.h>
#include <vd2/system/error.h>
#include <algorithm>
#include <cmath>

namespace {
struct AppActivationScope {
	NSApplication *application=[NSApplication sharedApplication];
	NSApplicationActivationPolicy previousPolicy=[application activationPolicy];
	bool Enable() {
		if (![application setActivationPolicy:NSApplicationActivationPolicyRegular]) return false;
		[application finishLaunching];
		[application activateIgnoringOtherApps:YES];
		return true;
	}
	~AppActivationScope() {
		[application deactivate];
		[application setActivationPolicy:previousPolicy];
	}
};

struct Fixture {
	vdrefptr<ATMacApplication> app=ATCreateMacApplication();
	explicit Fixture(bool visible=false) {
		[NSApplication sharedApplication];
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible=visible;
		options.runTimer=false;
		options.persistPreferences=false;
		options.muted=true;
		options.allowFilePanels=false;
		app->Create(options);
	}
	~Fixture() { if(app) app->Destroy(); }
};

bool HasName(const std::vector<std::wstring>& names,const wchar_t *name) {
	return std::find(names.begin(),names.end(),std::wstring(name))!=names.end();
}
void GetPointers(ATMacApplication& app,vdfastvector<ATInputPointerInfo>& pointers) {
	pointers.clear();
	app.GetSimulator().GetInputManager()->GetPointers(pointers);
}
NSView *FindVideoView(NSView *client) {
	for(NSView *child in client.subviews) {
		if([child.identifier isEqualToString:@"altirra.hud"]) continue;
		if(child.bounds.size.width > 0 && child.bounds.size.height > 0) return child;
		if(NSView *nested=FindVideoView(child)) return nested;
	}
	return nil;
}
template<class T>
bool PumpUntil(const T& predicate) {
	const CFAbsoluteTime deadline=CFAbsoluteTimeGetCurrent()+1.0;
	while(!predicate()&&CFAbsoluteTimeGetCurrent()<deadline) {
		NSEvent *event=[NSApp nextEventMatchingMask:NSEventMaskAny
			untilDate:[NSDate dateWithTimeIntervalSinceNow:0.01]
			inMode:NSDefaultRunLoopMode dequeue:YES];
		if(event) [NSApp sendEvent:event];
		[NSApp updateWindows];
		CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
	}
	return predicate();
}
void SendMouseMove(NSWindow *window,NSPoint windowPoint) {
	NSEvent *event=[NSEvent mouseEventWithType:NSEventTypeMouseMoved location:windowPoint
		modifierFlags:0 timestamp:0 windowNumber:window.windowNumber context:nil eventNumber:71 clickCount:0 pressure:0];
	[window sendEvent:event];
}
void SendLeftDown(NSWindow *window,NSPoint windowPoint) {
	NSEvent *event=[NSEvent mouseEventWithType:NSEventTypeLeftMouseDown location:windowPoint
		modifierFlags:0 timestamp:0 windowNumber:window.windowNumber context:nil eventNumber:72 clickCount:1 pressure:1];
	[window sendEvent:event];
}
}

bool ATTestAltirraMouseInputMacPresetsAndLifecycle(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture first;
		Fixture second;
		const auto names=first.app->GetMouseInputPresets();
		AT_PORTABLE_TEST_ASSERT(context,HasName(names,L"Mouse -> Light Gun (XG-1)"));
		AT_PORTABLE_TEST_ASSERT(context,HasName(names,L"Mouse -> Light Pen (CX-70/CX-75)"));
		AT_PORTABLE_TEST_ASSERT(context,HasName(names,L"Mouse -> Paddle A (port 1)"));
		AT_PORTABLE_TEST_ASSERT(context,HasName(names,L"Mouse -> ST Mouse (port 1)"));
		AT_PORTABLE_TEST_ASSERT(context,HasName(names,L"Mouse -> ST Mouse (port 2)"));
		AT_PORTABLE_TEST_ASSERT(context,first.app->GetMouseInputPreset().empty()&&second.app->GetMouseInputPreset().empty());
		AT_PORTABLE_TEST_ASSERT(context,first.app->IsMouseAutoCapture()&&second.app->IsMouseAutoCapture());
		first.app->SetMouseInputPreset(L"Mouse -> Paddle A (port 1)");
		AT_PORTABLE_TEST_ASSERT(context,first.app->GetMouseInputPreset()==L"Mouse -> Paddle A (port 1)"&&second.app->GetMouseInputPreset().empty());
		AT_PORTABLE_TEST_ASSERT(context,!first.app->CaptureMouse()&&!first.app->IsMouseCaptured());
		first.app->SetMouseInputPreset(L"Mouse -> ST Mouse (port 1)");
		AT_PORTABLE_TEST_ASSERT(context,first.app->GetMouseInputPreset()==L"Mouse -> ST Mouse (port 1)");
		first.app->SetMouseInputPreset(L"Mouse -> Light Pen (CX-70/CX-75)");
		bool rejected=false;
		try { first.app->SetMouseInputPreset(L"Mouse -> Not A Core Preset"); }
		catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected&&first.app->GetMouseInputPreset()==L"Mouse -> Light Pen (CX-70/CX-75)");
		first.app->SetMouseAutoCapture(false);
		AT_PORTABLE_TEST_ASSERT(context,!first.app->IsMouseAutoCapture());
		first.app->SetMouseAutoCapture(true);
		AT_PORTABLE_TEST_ASSERT(context,first.app->IsMouseAutoCapture());
		first.app->SetMouseInputPreset(nullptr);
		AT_PORTABLE_TEST_ASSERT(context,first.app->GetMouseInputPreset().empty()&&!first.app->GetSimulator().GetInputManager()->IsMouseMapped());
		first.app->SetMouseInputPreset(L"Mouse -> ST Mouse (port 2)");
		first.app->Destroy();
		AT_PORTABLE_TEST_ASSERT(context,first.app->GetMouseInputPreset().empty());
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible=false; options.runTimer=false; options.persistPreferences=false; options.muted=true; options.allowFilePanels=false;
		first.app->Create(options);
		AT_PORTABLE_TEST_ASSERT(context,first.app->GetMouseInputPreset().empty()&&second.app->GetMouseInputPreset().empty());
	}
	return true;
}

bool ATTestAltirraMouseInputMacWindowBeamAndMapChange(ATPortableTestContext& context) {
	@autoreleasepool {
		AppActivationScope activation;
		AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f(true);
		auto& sim=f.app->GetSimulator();
		f.app->Advance(0.02);
		f.app->SetMouseAutoCapture(false);
		f.app->SetMouseInputPreset(L"Mouse -> Light Pen (CX-70/CX-75)");
		AT_PORTABLE_TEST_ASSERT(context,sim.GetInputManager()->IsMouseMapped()&&sim.GetInputManager()->IsMouseAbsoluteMode());
		AT_PORTABLE_TEST_ASSERT(context,f.app->GetWindow().IsValid());
		NSWindow *window=reinterpret_cast<NSWindow *>(f.app->GetWindow().GetWindowHandle());
		[window makeKeyAndOrderFront:nil];
		[NSApp activateIgnoringOtherApps:YES];
		AT_PORTABLE_TEST_ASSERT(context,PumpUntil([&] { return window.isKeyWindow; }));
		[window setAcceptsMouseMovedEvents:YES];
		NSView *client=reinterpret_cast<NSView *>(f.app->GetWindow().GetClientViewHandle());
		NSView *video=FindVideoView(client);
		AT_PORTABLE_TEST_ASSERT(context,video!=nil);
		AT_PORTABLE_TEST_ASSERT(context,window.isKeyWindow);
		const NSPoint videoCenter=NSMakePoint(NSMidX(video.bounds),NSMidY(video.bounds));
		const NSPoint clientPoint=[video convertPoint:videoCenter toView:client];
		NSView *hit=[client hitTest:clientPoint];
		AT_PORTABLE_TEST_ASSERT(context,hit==client);
		const NSPoint windowPoint=[client convertPoint:clientPoint toView:nil];
		SendMouseMove(window,windowPoint);
		vdfastvector<ATInputPointerInfo> pointers;
		GetPointers(*f.app,pointers);
		ATInputPointerInfo *beam=nullptr;
		for(auto& pointer:pointers) if(pointer.mCoordSpace==ATInputPointerCoordinateSpace::Beam) { beam=&pointer; break; }
		const vdrect32 scan=sim.GetGTIA().GetFrameScanArea();
		AT_PORTABLE_TEST_ASSERT(context,beam!=nullptr&&!scan.empty());
		const float expectedX=scan.left+scan.width()*0.5f-0.5f;
		const float expectedY=scan.top+scan.height()*0.5f-0.5f;
		AT_PORTABLE_TEST_ASSERT(context,std::abs(beam->mPos.x-expectedX)<1.5f&&std::abs(beam->mPos.y-expectedY)<1.5f);
		// The Light Pen controller reports its button through PIA PORTA bit 0.
		// Select PORTA data rather than the data-direction register before reading.
		sim.DebugGlobalWriteByte(0xD302,4);
		SendLeftDown(window,windowPoint);
		AT_PORTABLE_TEST_ASSERT(context,f.app->GetMouseInputPreset()==L"Mouse -> Light Pen (CX-70/CX-75)"&&(sim.DebugReadByte(0xD300)&1)==0);
		NSWindow *focusWindow=[[NSWindow alloc] initWithContentRect:NSMakeRect(120,120,240,120)
			styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
		[focusWindow makeKeyAndOrderFront:nil];
		AT_PORTABLE_TEST_ASSERT(context,PumpUntil([&] { return focusWindow.isKeyWindow; }));
		AT_PORTABLE_TEST_ASSERT(context,(sim.DebugReadByte(0xD300)&1)!=0&&!f.app->IsMouseCaptured());
		[focusWindow orderOut:nil];
		[focusWindow release];
		f.app->SetMouseInputPreset(nullptr);
		GetPointers(*f.app,pointers);
		AT_PORTABLE_TEST_ASSERT(context,pointers.empty()&&!sim.GetInputManager()->IsMouseMapped()&&!f.app->IsMouseCaptured());
	}
	return true;
}
