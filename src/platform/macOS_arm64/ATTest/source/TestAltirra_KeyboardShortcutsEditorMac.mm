// Application command, staging, persistence and physical input through the shortcut editor.
#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <commands_macos.h>
#include <keyboardshortcutseditor_macos.h>
#include <uicommandcatalog.h>
#include <at/ataudio/pokey.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>
#include <vd2/system/error.h>
#include <cstdio>
#include <cstring>

namespace {
struct ActivationScope {
	NSApplication *app=NSApplication.sharedApplication;
	NSApplicationActivationPolicy previous=app.activationPolicy;
	bool Enable() { if(![app setActivationPolicy:NSApplicationActivationPolicyRegular]) return false; [app finishLaunching]; [app activateIgnoringOtherApps:YES]; return true; }
	~ActivationScope() { [app deactivate]; [app setActivationPolicy:previous]; }
};
template<class T> bool PumpUntil(const T& complete) {
	const CFAbsoluteTime end=CFAbsoluteTimeGetCurrent()+3;
	while(!complete() && CFAbsoluteTimeGetCurrent()<end) {
		@autoreleasepool {
			NSEvent *event=[NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate dateWithTimeIntervalSinceNow:0.01] inMode:NSDefaultRunLoopMode dequeue:YES];
			if(event) [NSApp sendEvent:event]; [NSApp updateWindows];
		}
	}
	return complete();
}
struct Fixture {
	IVDRegistryProvider *previous=VDGetRegistryProvider();
	VDStringA previousKey{VDRegistryAppKey::getDefaultKey()};
	VDRegistryProviderMemory registry;
	vdrefptr<ATMacApplication> app=ATCreateMacApplication();
	NSWindow *window=nil;
	Fixture() { VDSetRegistryProvider(&registry); VDRegistryAppKey::setDefaultKey("NativeShortcutEditorApplicationTests"); }
	~Fixture() { app->Destroy(); VDRegistryAppKey::setDefaultKey(previousKey.c_str()); VDSetRegistryProvider(previous); }
	bool Create(bool visible=true,bool panels=true,bool persist=false) {
		ATMacApplicationOptions o; o.visible=visible; o.runTimer=false; o.observeApplicationActivity=false; o.persistPreferences=persist; o.muted=true; o.allowFilePanels=panels; app->Create(o);
		window=reinterpret_cast<NSWindow *>(app->GetWindow().GetWindowHandle());
		return !visible || Activate();
	}
	bool Activate() {
		[window makeKeyAndOrderFront:nil]; [NSApp activateIgnoringOtherApps:YES];
		return PumpUntil([&] {
			if(!NSApp.isActive) [NSApp activateIgnoringOtherApps:YES];
			if(NSApp.isActive && !window.isKeyWindow) [window makeKeyAndOrderFront:nil];
			return NSApp.isActive && window.isKeyWindow;
		}) && [window makeFirstResponder:reinterpret_cast<NSView *>(app->GetWindow().GetClientViewHandle())];
	}
	void Send(NSEventType type,NSEventModifierFlags flags=0) {
		NSEvent *event=[NSEvent keyEventWithType:type location:NSZeroPoint modifierFlags:flags timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:window.windowNumber context:nil characters:@"a" charactersIgnoringModifiers:@"a" isARepeat:NO keyCode:0];
		[window sendEvent:event];
	}
};
NSView *Find(NSView *view,NSString *identifier) {
	if([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(NSView *found=Find(child,identifier)) return found;
	return nil;
}
NSWindow *Editor() {
	NSWindow *window=NSApp.modalWindow;
	return window.visible && [window.identifier isEqualToString:@"altirra.accel.editor"] ? window : nil;
}
NSRect LayoutRect(NSView *view,NSView *ancestor) {
	// AppKit lays out alignment rectangles; frames can include overlapping focus rings/shadows.
	return view.superview ? [view.superview convertRect:[view alignmentRectForFrame:view.frame] toView:ancestor] : NSZeroRect;
}
bool EditorLayoutIsUsable(NSWindow *window) {
	NSView *content=window.contentView;
	[content layoutSubtreeIfNeeded];
	NSTableView *available=(NSTableView *)Find(content,@"altirra.accel.availableCommands");
	NSTableView *bound=(NSTableView *)Find(content,@"altirra.accel.boundCommands");
	NSScrollView *left=available.enclosingScrollView,*right=bound.enclosingScrollView;
	bool valid=left && right && left.contentSize.width>=230 && left.contentSize.height>=220
		&& right.contentSize.width>=520 && right.contentSize.height>=220
		&& available.frame.size.width>=left.contentSize.width-2 && bound.frame.size.width>=right.contentSize.width-2
		&& available.tableColumns.count==1 && bound.tableColumns.count==3;
	if(valid) valid=available.tableColumns[0].width>=200 && bound.tableColumns[1].width>=220
		&& NSMaxX([bound rectOfColumn:2])<=bound.frame.size.width+2
		&& (NSMaxX([bound rectOfColumn:2])<=right.contentSize.width+2 || right.hasHorizontalScroller);
	if(valid && NSMaxX([bound rectOfColumn:2])>right.contentSize.width+2) {
		const NSPoint origin=bound.visibleRect.origin;
		[bound scrollColumnToVisible:2];
		valid=right.horizontalScroller.enabled && NSMaxX(bound.visibleRect)>=NSMaxX([bound rectOfColumn:2])-2;
		[bound scrollPoint:origin];
	}
	NSArray<NSString *> *identifiers=@[@"altirra.accel.add",@"altirra.accel.remove",@"altirra.accel.ok",@"altirra.accel.cancel",@"altirra.accel.reset",@"altirra.accel.nextKey",@"altirra.accel.keyup",@"altirra.accel.context",@"altirra.accel.capture"];
	for(NSUInteger i=0;i<identifiers.count;++i) {
		NSView *view=Find(content,identifiers[i]);
		const NSRect frame=[view convertRect:view.bounds toView:content],rect=LayoutRect(view,content);
		valid=valid && view && !view.hidden && frame.size.width>=20 && frame.size.height>=15 && NSContainsRect(content.bounds,rect);
		for(NSUInteger j=0;j<i;++j) {
			NSView *other=Find(content,identifiers[j]);
			valid=valid && !NSIntersectsRect(NSInsetRect(rect,-1,-1),NSInsetRect(LayoutRect(other,content),-1,-1));
		}
	}
	if(!valid) {
		std::fprintf(stderr,"Shortcut editor layout: left=%.0fx%.0f document=%.0f col=%.0f right=%.0fx%.0f document=%.0f command=%.0f\n",left.contentSize.width,left.contentSize.height,available.frame.size.width,available.tableColumns.count ? available.tableColumns[0].width : 0,right.contentSize.width,right.contentSize.height,bound.frame.size.width,bound.tableColumns.count>1 ? bound.tableColumns[1].width : 0);
		for(NSString *identifier in identifiers) { NSView *view=Find(content,identifier); std::fprintf(stderr,"  %s: frame=%s layout=%s\n",identifier.UTF8String,NSStringFromRect([view convertRect:view.bounds toView:content]).UTF8String,NSStringFromRect(LayoutRect(view,content)).UTF8String); }
	}
	return valid;
}
bool HasA(ATMacApplication& app) {
	auto model=app.GetKeyboardAccelerators();
	const auto match=model.Resolve(kATUIAccelContext_Display,VDUIAccelerator{'A',0});
	return match.mpEntry && !std::strcmp(match.mpEntry->mpCommand,"System.ToggleSlowMotion");
}
struct MachineState {
	ATSimulator& sim; uint64 tick; uint16 pc; uint32 cold; bool paused,running;
	explicit MachineState(ATSimulator& s):sim(s),tick(s.GetScheduler()->GetTick64()),pc(s.GetCPU().GetPC()),cold(s.GetColdStartId()),paused(s.IsPaused()),running(s.IsRunning()) {}
	bool Unchanged() const { return sim.GetScheduler()->GetTick64()==tick && sim.GetCPU().GetPC()==pc && sim.GetColdStartId()==cold && sim.IsPaused()==paused && sim.IsRunning()==running; }
};
}

@interface ATShortcutApplicationDriver : NSObject {
@public
	ATMacApplication *application;
	NSInteger mode;
	BOOL finished,timedOut,added,unapplied,driving,layoutValid;
	NSUInteger catalogCount;
	NSTimeInterval deadline;
}
-(void)drive:(NSTimer *)timer;
@end
@implementation ATShortcutApplicationDriver
-(void)drive:(NSTimer *)timer {
	if(finished || driving) return;
	NSWindow *window=Editor(); if(!window) return;
	if(!deadline) deadline=NSProcessInfo.processInfo.systemUptime+8;
	if(NSProcessInfo.processInfo.systemUptime>deadline) {
		timedOut=YES; finished=YES; [(NSButton *)Find(window.contentView,@"altirra.accel.cancel") performClick:nil]; return;
	}
	if(!NSApp.isActive) { [NSApp activateIgnoringOtherApps:YES]; return; }
	if(!window.isKeyWindow) { [window makeKeyAndOrderFront:nil]; return; }
	driving=YES;
	@try {
		const NSSize initialSize=window.contentView.frame.size;
		NSTableView *bound=(NSTableView *)Find(window.contentView,@"altirra.accel.boundCommands");
		NSScrollView *left=((NSTableView *)Find(window.contentView,@"altirra.accel.availableCommands")).enclosingScrollView,*right=bound.enclosingScrollView;
		const NSScrollerStyle leftStyle=left.scrollerStyle,rightStyle=right.scrollerStyle;
		layoutValid=YES;
		for(NSScrollerStyle style : {NSScrollerStyleLegacy,NSScrollerStyleOverlay}) {
			left.scrollerStyle=style; right.scrollerStyle=style;
			for(NSSize size : {initialSize,window.contentMinSize,NSMakeSize(1000,640)}) {
				[window setContentSize:size]; [window.contentView layoutSubtreeIfNeeded]; [left tile]; [right tile];
				layoutValid=EditorLayoutIsUsable(window) && layoutValid;
			}
			const CGFloat commandWidth=bound.tableColumns[1].width;
			bound.tableColumns[1].width=740; [bound sizeToFit]; [right tile];
			layoutValid=EditorLayoutIsUsable(window) && layoutValid;
			bound.tableColumns[1].width=commandWidth; [bound sizeToFit];
		}
		left.scrollerStyle=leftStyle; right.scrollerStyle=rightStyle; [window setContentSize:initialSize];
		NSTableView *available=(NSTableView *)Find(window.contentView,@"altirra.accel.availableCommands");
		catalogCount=available.numberOfRows;
		NSTextField *search=(NSTextField *)Find(window.contentView,@"altirra.accel.quickSearch");
		search.stringValue=@"System.ToggleSlowMotion";
		[(id<NSTextFieldDelegate>)search.delegate controlTextDidChange:[NSNotification notificationWithName:NSControlTextDidChangeNotification object:search]];
		if(available.numberOfRows) [available selectRowIndexes:[NSIndexSet indexSetWithIndex:0] byExtendingSelection:NO];
		NSPopUpButton *context=(NSPopUpButton *)Find(window.contentView,@"altirra.accel.context");
		[context selectItemAtIndex:kATUIAccelContext_Display];
		NSView *capture=Find(window.contentView,@"altirra.accel.capture");
		if(!capture || ![window makeFirstResponder:capture]) return;
		NSEvent *event=[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:window.windowNumber context:nil characters:@"a" charactersIgnoringModifiers:@"a" isARepeat:NO keyCode:0];
		[window sendEvent:event];
		NSButton *add=(NSButton *)Find(window.contentView,@"altirra.accel.add");
		added=add.enabled; if(added) [add performClick:nil];
		unapplied=!HasA(*application);
		finished=YES;
		if(mode==2) {
			[reinterpret_cast<NSWindow *>(application->GetWindow().GetWindowHandle()) close];
		} else [(NSButton *)Find(window.contentView,mode==1 ? @"altirra.accel.ok" : @"altirra.accel.cancel") performClick:nil];
	} @finally { driving=NO; }
}
@end

namespace {
bool RunCommand(ATMacApplication& app,ATShortcutApplicationDriver *driver) {
	NSTimer *timer=[NSTimer timerWithTimeInterval:0.02 target:driver selector:@selector(drive:) userInfo:nil repeats:YES];
	for(NSRunLoopMode mode in @[NSRunLoopCommonModes,NSModalPanelRunLoopMode,NSDefaultRunLoopMode]) [NSRunLoop.mainRunLoop addTimer:timer forMode:mode];
	@try { ATExecuteMacUICommand(app,"Tools.KeyboardShortcutsDialog",true); }
	@finally { [timer invalidate]; }
	if(!driver->finished || driver->timedOut || !driver->added || !driver->unapplied || !driver->layoutValid)
		std::fprintf(stderr,"Shortcut application driver: mode=%ld done=%d timeout=%d added=%d staged=%d layout=%d catalog=%lu\n",(long)driver->mode,(int)driver->finished,(int)driver->timedOut,(int)driver->added,(int)driver->unapplied,(int)driver->layoutValid,(unsigned long)driver->catalogCount);
	return driver->finished && !driver->timedOut && driver->added && driver->unapplied && driver->layoutValid && driver->catalogCount==ATGetUICommandNames().size();
}
}

bool ATTestAltirraKeyboardShortcutsEditorMacAvailabilityArgumentsAndNoReset(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create(false,true));
		AT_PORTABLE_TEST_ASSERT(context,!ATCanShowMacKeyboardShortcutsDialog(*f.app));
		ATExecuteMacUICommand(*f.app,"Tools.KeyboardShortcutsDialog",true);
		f.app->Destroy(); AT_PORTABLE_TEST_ASSERT(context,f.Create(true,false)); f.app->Pause(true);
		MachineState state(f.app->GetSimulator());
		AT_PORTABLE_TEST_ASSERT(context,!ATCanShowMacKeyboardShortcutsDialog(*f.app));
		ATExecuteMacUICommand(*f.app,"Tools.KeyboardShortcutsDialog",true);
		bool rejected=false; try { ATExecuteMacUICommand(*f.app,"Tools.KeyboardShortcutsDialog extra",true); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && !Editor() && !HasA(*f.app) && state.Unchanged());
		f.app->Destroy(); AT_PORTABLE_TEST_ASSERT(context,!ATCanShowMacKeyboardShortcutsDialog(*f.app) && !ATUIShowMacKeyboardShortcutsDialog(*f.app));
	}
	return true;
}

bool ATTestAltirraKeyboardShortcutsEditorMacCommandCancelIsAtomic(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create()); f.app->Pause(true);
		MachineState state(f.app->GetSimulator());
		ATShortcutApplicationDriver *driver=[[[ATShortcutApplicationDriver alloc] init] autorelease]; driver->application=f.app; driver->mode=0;
		AT_PORTABLE_TEST_ASSERT(context,RunCommand(*f.app,driver));
		AT_PORTABLE_TEST_ASSERT(context,!HasA(*f.app) && state.Unchanged());
	}
	return true;
}

bool ATTestAltirraKeyboardShortcutsEditorMacApplyAndPhysicalDispatchNoReset(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create()); f.app->Pause(true);
		MachineState state(f.app->GetSimulator());
		ATShortcutApplicationDriver *driver=[[[ATShortcutApplicationDriver alloc] init] autorelease]; driver->application=f.app; driver->mode=1;
		AT_PORTABLE_TEST_ASSERT(context,RunCommand(*f.app,driver));
		AT_PORTABLE_TEST_ASSERT(context,HasA(*f.app) && state.Unchanged() && f.Activate());
		AT_PORTABLE_TEST_ASSERT(context,!f.app->IsSlowMotionEnabled());
		f.Send(NSEventTypeKeyDown); f.Send(NSEventTypeKeyUp,NSEventModifierFlagCommand);
		AT_PORTABLE_TEST_ASSERT(context,f.app->IsSlowMotionEnabled() && !f.app->GetSimulator().GetPokey().GetRawKeyMask() && state.Unchanged());
	}
	return true;
}

bool ATTestAltirraKeyboardShortcutsEditorMacPersistenceAndEmbedding(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create(true,true,true));
		ATShortcutApplicationDriver *driver=[[[ATShortcutApplicationDriver alloc] init] autorelease]; driver->application=f.app; driver->mode=1;
		AT_PORTABLE_TEST_ASSERT(context,RunCommand(*f.app,driver) && HasA(*f.app));
		{
			VDRegistryAppKey key("AccelTables3\\1",false,false); VDStringA command;
			AT_PORTABLE_TEST_ASSERT(context,key.getString("00000041",command) && command=="System.ToggleSlowMotion");
		}
		f.app->Destroy(); AT_PORTABLE_TEST_ASSERT(context,f.Create(false,true,true) && HasA(*f.app));
		f.app->Destroy(); AT_PORTABLE_TEST_ASSERT(context,f.Create(false,true,false) && !HasA(*f.app));
	}
	return true;
}

bool ATTestAltirraKeyboardShortcutsEditorMacParentCloseCancelsStagedChanges(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create());
		ATShortcutApplicationDriver *driver=[[[ATShortcutApplicationDriver alloc] init] autorelease]; driver->application=f.app; driver->mode=2;
		AT_PORTABLE_TEST_ASSERT(context,RunCommand(*f.app,driver));
		AT_PORTABLE_TEST_ASSERT(context,!f.app->GetWindow().IsValid() && !Editor() && !ATCanShowMacKeyboardShortcutsDialog(*f.app));
	}
	return true;
}
