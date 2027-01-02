// Dispatch keyboard input through the production AppKit application window.
#import <AppKit/AppKit.h>
#include <Carbon/Carbon.h>
#include <application_macos.h>
#include <commands_macos.h>
#include <keyboardlayout.h>
#include <keyboardcustomize_macos.h>
#include <vd2/system/Error.h>
#include <at/ataudio/pokey.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>
#include <cstdio>
#include <string>

namespace {
struct ActivationScope {
	NSApplication *app=[NSApplication sharedApplication];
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
	Fixture() { VDSetRegistryProvider(&registry); VDRegistryAppKey::setDefaultKey("NativeKeyboardApplicationTests"); }
	~Fixture() { app->Destroy(); VDRegistryAppKey::setDefaultKey(previousKey.c_str()); VDSetRegistryProvider(previous); }
	bool Create(bool allowFilePanels=false,bool visible=true) {
		ATMacApplicationOptions o; o.visible=visible; o.runTimer=false; o.observeApplicationActivity=false; o.persistPreferences=false; o.muted=true; o.allowFilePanels=allowFilePanels; app->Create(o);
		window=reinterpret_cast<NSWindow *>(app->GetWindow().GetWindowHandle());
		if(!visible) return window && !window.isVisible;
		[window makeKeyAndOrderFront:nil]; [NSApp activateIgnoringOtherApps:YES];
		if(!PumpUntil([&] {
			if(!NSApp.isActive) [NSApp activateIgnoringOtherApps:YES];
			if(NSApp.isActive && !window.isKeyWindow) [window makeKeyAndOrderFront:nil];
			return NSApp.isActive && window.isKeyWindow;
		})) return false;
		return [window makeFirstResponder:reinterpret_cast<NSView *>(app->GetWindow().GetClientViewHandle())];
	}
	void Send(NSEventType type,uint16 key,NSString *text,NSEventModifierFlags flags=0) {
		NSEvent *event=[NSEvent keyEventWithType:type location:NSMakePoint(40,40) modifierFlags:flags timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:window.windowNumber context:nil characters:text charactersIgnoringModifiers:text isARepeat:NO keyCode:key];
		[window sendEvent:event];
	}
	std::string Screen() const {
		auto& sim=app->GetSimulator(); const uint16 base=sim.DebugReadWord(0x58); std::string text;
		for(unsigned i=0;i<960;++i) { const uint8 c=sim.DebugReadByte(uint16(base+i))&127; text.push_back(char(c<64?c+32:c<96?c-64:c)); } return text;
	}
	void Frames(unsigned count) { for(unsigned i=0;i<count;++i) app->Advance(1.0/60); }
	bool Boot() {
		for(unsigned i=0;i<900;++i) { const auto text=Screen(); if(text.find("Altirra 8K BASIC")!=std::string::npos && text.find("Ready")!=std::string::npos) return true; Frames(1); } return false;
	}
};
NSView *FindControl(NSView *view,NSString *identifier) {
	if([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(NSView *found=FindControl(child,identifier)) return found;
	return nil;
}
struct WindowGuard {
	vdrefptr<ATUINativeWindow> window=vdmakerefptr(new ATUINativeWindow);
	~WindowGuard() { window->Destroy(); }
};
}

bool ATTestAltirraKeyboardApplicationMacNativeDispatchAndRelease(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create()); f.app->Pause(true);
		auto& sim=f.app->GetSimulator(); auto& pokey=sim.GetPokey();
		const uint64 tick=sim.GetScheduler()->GetTick64(); const uint32 cold=sim.GetColdStartId(); const uint16 pc=sim.GetCPU().GetPC();
		// Natural text goes through interpretKeyEvents/insertText, then remains
		// physically held until the matching key-up even if Command changed.
		f.Send(NSEventTypeKeyDown,kVK_ANSI_A,@"a");
		AT_PORTABLE_TEST_ASSERT(context,pokey.GetRawKeyMask()==(UINT64_C(1)<<0x3F));
		f.Send(NSEventTypeKeyUp,kVK_ANSI_A,@"a",NSEventModifierFlagCommand);
		AT_PORTABLE_TEST_ASSERT(context,!pokey.GetRawKeyMask());
		auto options=f.app->GetKeyboardOptions(); options.mLayoutMode=ATUIKeyboardOptions::kLM_Raw;
		AT_PORTABLE_TEST_ASSERT(context,f.app->SetKeyboardOptions(options));
		f.Send(NSEventTypeKeyDown,kVK_ANSI_B,@"b");
		AT_PORTABLE_TEST_ASSERT(context,pokey.GetRawKeyMask()==(UINT64_C(1)<<0x15));
		f.app->SetEnhancedTextMode(kATUIEnhancedTextMode_Software);
		AT_PORTABLE_TEST_ASSERT(context,!pokey.GetRawKeyMask());
		f.Send(NSEventTypeKeyUp,kVK_ANSI_B,@"b");
		f.app->SetEnhancedTextMode(kATUIEnhancedTextMode_None);
		f.Send(NSEventTypeKeyDown,kVK_ANSI_B,@"b",NSEventModifierFlagCommand);
		AT_PORTABLE_TEST_ASSERT(context,!pokey.GetRawKeyMask());
		f.Send(NSEventTypeKeyUp,kVK_ANSI_B,@"b",NSEventModifierFlagCommand);
		f.Send(NSEventTypeKeyDown,kVK_F2,@"");
		AT_PORTABLE_TEST_ASSERT(context,!(sim.GetGTIA().ReadConsoleSwitchInputs()&1));
		f.Send(NSEventTypeKeyUp,kVK_F2,@"");
		AT_PORTABLE_TEST_ASSERT(context,(sim.GetGTIA().ReadConsoleSwitchInputs()&1)!=0);
		f.Send(NSEventTypeKeyDown,kVK_ANSI_B,@"b");
		AT_PORTABLE_TEST_ASSERT(context,pokey.GetRawKeyMask()!=0);
		WindowGuard other;
		AT_PORTABLE_TEST_ASSERT(context,other.window->CreateWindow({120,120,400,300},L"Keyboard focus test",true)); other.window->Activate();
		AT_PORTABLE_TEST_ASSERT(context,PumpUntil([&] { return !f.window.isKeyWindow && !pokey.GetRawKeyMask(); }));
		AT_PORTABLE_TEST_ASSERT(context,sim.GetScheduler()->GetTick64()==tick && sim.GetColdStartId()==cold && sim.GetCPU().GetPC()==pc && sim.IsPaused());
	}
	return true;
}

bool ATTestAltirraKeyboardApplicationMacPhysicalBASIC(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create() && f.Boot());
		struct Key { uint16 code; NSString *text; NSEventModifierFlags modifiers; };
		const Key keys[]={
			{kVK_ANSI_P,@"P",NSEventModifierFlagShift},{kVK_ANSI_R,@"R",NSEventModifierFlagShift},
			{kVK_ANSI_I,@"I",NSEventModifierFlagShift},{kVK_ANSI_N,@"N",NSEventModifierFlagShift},
			{kVK_ANSI_T,@"T",NSEventModifierFlagShift},{kVK_Space,@" ",0},
			{kVK_ANSI_2,@"2",0},{kVK_ANSI_Equal,@"+",NSEventModifierFlagShift},
			{kVK_ANSI_2,@"2",0},{kVK_Return,@"\r",0}
		};
		for(const auto& key:keys) { f.Send(NSEventTypeKeyDown,key.code,key.text,key.modifiers); f.Frames(8); f.Send(NSEventTypeKeyUp,key.code,key.text); f.Frames(4); }
		bool calculated=false;
		for(unsigned i=0;i<120 && !calculated;++i) {
			const auto text=f.Screen(); const auto cmd=text.find("PRINT 2+2");
			const auto result=cmd==std::string::npos?std::string::npos:text.find('4',cmd+9);
			calculated=result!=std::string::npos && text.find("Ready",result)!=std::string::npos;
			if(!calculated) f.Frames(1);
		}
		if(!calculated) std::fprintf(stderr,"Physical keyboard BASIC screen: %s\n",f.Screen().c_str());
		AT_PORTABLE_TEST_ASSERT(context,calculated && !f.app->GetSimulator().GetPokey().GetRawKeyMask());
	}
	return true;
}


bool ATTestAltirraKeyboardApplicationMacCapsLockPulsesAndCommandGate(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create() && f.Boot());
		const uint32 custom[]={ATUIPackKeyboardMapping(0x15,0x14,0)}; // Caps Lock -> Atari B
		AT_PORTABLE_TEST_ASSERT(context,f.app->SetCustomKeyboardMap(custom,1));
		auto options=f.app->GetKeyboardOptions(); options.mLayoutMode=ATUIKeyboardOptions::kLM_Custom; options.mbRawKeys=true; options.mbFullRawKeys=true;
		AT_PORTABLE_TEST_ASSERT(context,f.app->SetKeyboardOptions(options));
		f.Send(NSEventTypeFlagsChanged,kVK_CapsLock,@"",NSEventModifierFlagCapsLock); f.Frames(12);
		AT_PORTABLE_TEST_ASSERT(context,!f.app->GetSimulator().GetPokey().GetRawKeyMask());
		f.Send(NSEventTypeFlagsChanged,kVK_CapsLock,@"",0); f.Frames(12);
		const auto text=f.Screen(); const auto ready=text.rfind("Ready");
		if(ready==std::string::npos || text.find("BB",ready)==std::string::npos) std::fprintf(stderr,"Caps Lock pulse screen: %s\n",text.c_str());
		AT_PORTABLE_TEST_ASSERT(context,ready!=std::string::npos && text.find("BB",ready)!=std::string::npos && !f.app->GetSimulator().GetPokey().GetRawKeyMask());
		f.Send(NSEventTypeFlagsChanged,kVK_CapsLock,@"",NSEventModifierFlagCapsLock|NSEventModifierFlagCommand);
		f.Send(NSEventTypeFlagsChanged,kVK_CapsLock,@"",NSEventModifierFlagCommand); f.Frames(12);
		AT_PORTABLE_TEST_ASSERT(context,f.Screen()==text && !f.app->GetSimulator().GetPokey().GetRawKeyMask());
		const uint32 withIME[]={custom[0],ATUIPackKeyboardMapping(0x12,0x3042,kATUIKeyboardMappingModifier_Cooked)};
		AT_PORTABLE_TEST_ASSERT(context,f.app->SetCustomKeyboardMap(withIME,2));
		id<NSTextInputClient> client=(id<NSTextInputClient>)reinterpret_cast<NSView *>(f.app->GetWindow().GetClientViewHandle());
		[client setMarkedText:@"あ" selectedRange:NSMakeRange(1,0) replacementRange:NSMakeRange(NSNotFound,0)];
		[client insertText:@"あ" replacementRange:NSMakeRange(NSNotFound,0)]; f.Frames(12);
		const auto committed=f.Screen();
		if(committed.find("BBC",ready)==std::string::npos) std::fprintf(stderr,"Custom IME commit screen: %s\n",committed.c_str());
		AT_PORTABLE_TEST_ASSERT(context,committed.find("BBC",ready)!=std::string::npos && !f.app->GetSimulator().GetPokey().GetRawKeyMask());
	}
	return true;
}

bool ATTestAltirraKeyboardApplicationMacEditorCommandPolicyAndNoReset(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create(true)); f.app->Pause(true);
		auto& sim=f.app->GetSimulator(); const uint64 tick=sim.GetScheduler()->GetTick64(); const uint32 cold=sim.GetColdStartId(); const uint16 pc=sim.GetCPU().GetPC();
		auto unchanged=[&] { return sim.GetScheduler()->GetTick64()==tick && sim.GetColdStartId()==cold && sim.GetCPU().GetPC()==pc && sim.IsPaused(); };
		AT_PORTABLE_TEST_ASSERT(context,!ATCanShowMacKeyboardCustomizeDialog(*f.app));
		ATExecuteMacUICommand(*f.app,"Input.KeyboardCustomizeLayoutDialog",true);
		AT_PORTABLE_TEST_ASSERT(context,unchanged() && NSApp.modalWindow==nil);
		auto options=f.app->GetKeyboardOptions(); options.mLayoutMode=ATUIKeyboardOptions::kLM_Custom;
		AT_PORTABLE_TEST_ASSERT(context,f.app->SetKeyboardOptions(options) && ATCanShowMacKeyboardCustomizeDialog(*f.app));
		bool rejected=false; try { ATExecuteMacUICommand(*f.app,"Input.KeyboardCustomizeLayoutDialog unexpected",true); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && unchanged() && NSApp.modalWindow==nil);
		__block BOOL sawEditor=NO,timedOut=NO;
		const CFAbsoluteTime deadline=CFAbsoluteTimeGetCurrent()+5;
		NSTimer *timer=[NSTimer timerWithTimeInterval:0.02 repeats:YES block:^(NSTimer *source) {
			NSWindow *modal=NSApp.modalWindow;
			if([modal.identifier isEqualToString:@"altirra.keyboard.customize.window"]) {
				NSButton *cancel=(NSButton *)FindControl(modal.contentView,@"altirra.keyboard.customize.cancel");
				if(cancel) { sawEditor=YES; [source invalidate]; [cancel performClick:nil]; return; }
			}
			if(CFAbsoluteTimeGetCurrent()>deadline) {
				timedOut=YES; [source invalidate];
				if([modal.identifier isEqualToString:@"altirra.keyboard.customize.window"]) [NSApp abortModal];
			}
		}];
		for(NSRunLoopMode mode in @[NSRunLoopCommonModes,NSModalPanelRunLoopMode,NSDefaultRunLoopMode]) [NSRunLoop.mainRunLoop addTimer:timer forMode:mode];
		ATExecuteMacUICommand(*f.app,"Input.KeyboardCustomizeLayoutDialog",true); [timer invalidate];
		AT_PORTABLE_TEST_ASSERT(context,sawEditor && !timedOut && unchanged() && NSApp.modalWindow==nil);
		[f.window orderOut:nil]; AT_PORTABLE_TEST_ASSERT(context,!ATCanShowMacKeyboardCustomizeDialog(*f.app));
		ATExecuteMacUICommand(*f.app,"Input.KeyboardCustomizeLayoutDialog",true);
		AT_PORTABLE_TEST_ASSERT(context,unchanged() && NSApp.modalWindow==nil);
		Fixture embedded; AT_PORTABLE_TEST_ASSERT(context,embedded.Create(false,false));
		options=embedded.app->GetKeyboardOptions(); options.mLayoutMode=ATUIKeyboardOptions::kLM_Custom;
		AT_PORTABLE_TEST_ASSERT(context,embedded.app->SetKeyboardOptions(options) && !ATCanShowMacKeyboardCustomizeDialog(*embedded.app));
		ATExecuteMacUICommand(*embedded.app,"Input.KeyboardCustomizeLayoutDialog",true);
		embedded.app->Destroy(); AT_PORTABLE_TEST_ASSERT(context,!ATCanShowMacKeyboardCustomizeDialog(*embedded.app));
		ATExecuteMacUICommand(*embedded.app,"Input.KeyboardCustomizeLayoutDialog",true);
		AT_PORTABLE_TEST_ASSERT(context,unchanged() && NSApp.modalWindow==nil);
	}
	return true;
}
