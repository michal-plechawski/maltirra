// Production AppKit input and application lifecycle tests for host shortcuts.
#import <AppKit/AppKit.h>
#include <Carbon/Carbon.h>
#include <application_macos.h>
#include <at/attest/portabletest.h>
#include <at/ataudio/pokey.h>
#include <vd2/system/registrymemory.h>
#include <cstring>
#include <string>
#include <vector>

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
	Fixture() { VDSetRegistryProvider(&registry); VDRegistryAppKey::setDefaultKey("NativeShortcutApplicationTests"); }
	~Fixture() { app->Destroy(); VDRegistryAppKey::setDefaultKey(previousKey.c_str()); VDSetRegistryProvider(previous); }
	bool Create(bool visible=true,bool persist=false,vdfunction<bool(const char *)> execute={}) {
		ATMacApplicationOptions o; o.visible=visible; o.runTimer=false; o.observeApplicationActivity=false; o.persistPreferences=persist; o.muted=true; o.allowFilePanels=false; o.executeUICommand=std::move(execute); app->Create(o);
		window=reinterpret_cast<NSWindow *>(app->GetWindow().GetWindowHandle());
		if(!visible) return window && !window.isVisible;
		return Activate();
	}
	bool Activate() {
		[window makeKeyAndOrderFront:nil]; [NSApp activateIgnoringOtherApps:YES];
		return PumpUntil([&] {
			if(!NSApp.isActive) [NSApp activateIgnoringOtherApps:YES];
			if(NSApp.isActive && !window.isKeyWindow) [window makeKeyAndOrderFront:nil];
			return NSApp.isActive && window.isKeyWindow;
		}) && [window makeFirstResponder:reinterpret_cast<NSView *>(app->GetWindow().GetClientViewHandle())];
	}
	void Send(NSEventType type,uint16 key,NSString *text=@"",NSEventModifierFlags flags=0) {
		NSEvent *event=[NSEvent keyEventWithType:type location:NSMakePoint(40,40) modifierFlags:flags timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:window.windowNumber context:nil characters:text charactersIgnoringModifiers:text isARepeat:NO keyCode:key];
		[window sendEvent:event];
	}
};
ATKeyboardAccelerators EmptyAccelerators() {
	ATKeyboardAccelerators result;
	for(int i=0;i<kATUIAccelContextCount;++i) result.GetTables()[i].Clear();
	return result;
}
void Add(ATKeyboardAccelerators& model,const char *command,uint32 key,uint32 modifiers=0) {
	model.GetTables()[kATUIAccelContext_Display].Add({command,0,{key,modifiers}});
}
struct WindowGuard {
	vdrefptr<ATUINativeWindow> window=vdmakerefptr(new ATUINativeWindow);
	~WindowGuard() { window->Destroy(); }
};
}

bool ATTestAltirraKeyboardShortcutsApplicationMacDefaultDispatchAndModifierRelease(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create()); f.app->Pause(true);
		auto& sim=f.app->GetSimulator();
		const uint64 tick=sim.GetScheduler()->GetTick64(); const uint16 pc=sim.GetCPU().GetPC();
		f.Send(NSEventTypeKeyDown,kVK_F1);
		AT_PORTABLE_TEST_ASSERT(context,sim.IsTurboModeEnabled() && !f.app->IsTurboEnabled());
		f.Send(NSEventTypeKeyUp,kVK_F1,@"",NSEventModifierFlagCommand|NSEventModifierFlagShift);
		AT_PORTABLE_TEST_ASSERT(context,!sim.IsTurboModeEnabled() && !sim.GetPokey().GetRawKeyMask());
		f.Send(NSEventTypeKeyDown,kVK_F9); f.Send(NSEventTypeKeyUp,kVK_F9);
		AT_PORTABLE_TEST_ASSERT(context,!sim.IsPaused());
		f.Send(NSEventTypeKeyDown,kVK_F9); f.Send(NSEventTypeKeyUp,kVK_F9);
		AT_PORTABLE_TEST_ASSERT(context,sim.IsPaused() && sim.GetScheduler()->GetTick64()==tick && sim.GetCPU().GetPC()==pc);
		const uint32 cold=sim.GetColdStartId();
		f.Send(NSEventTypeKeyDown,kVK_F5); f.Send(NSEventTypeKeyUp,kVK_F5);
		AT_PORTABLE_TEST_ASSERT(context,sim.GetColdStartId()==cold);
		f.Send(NSEventTypeKeyDown,kVK_F5,@"",NSEventModifierFlagShift); f.Send(NSEventTypeKeyUp,kVK_F5);
		AT_PORTABLE_TEST_ASSERT(context,sim.GetColdStartId()!=cold);
		const uint32 afterColdReset=sim.GetColdStartId();
		const uint16 afterReset=sim.GetCPU().GetPC();
		f.Send(NSEventTypeKeyDown,kVK_F5,@"",NSEventModifierFlagControl); f.Send(NSEventTypeKeyUp,kVK_F5);
		AT_PORTABLE_TEST_ASSERT(context,sim.GetColdStartId()==afterColdReset && sim.GetCPU().GetPC()==afterReset);
	}
	return true;
}

bool ATTestAltirraKeyboardShortcutsApplicationMacRemappingNoGuestLeakOrReset(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create()); f.app->Pause(true);
		auto& sim=f.app->GetSimulator(); const uint64 tick=sim.GetScheduler()->GetTick64(); const uint32 cold=sim.GetColdStartId(); const uint16 pc=sim.GetCPU().GetPC();
		auto model=EmptyAccelerators(); Add(model,"System.ToggleSlowMotion",'A');
		AT_PORTABLE_TEST_ASSERT(context,f.app->SetKeyboardAccelerators(model));
		model.GetTables()[kATUIAccelContext_Display].Clear(); // getter/setter own their tables.
		f.Send(NSEventTypeKeyDown,kVK_ANSI_A,@"a");
		AT_PORTABLE_TEST_ASSERT(context,f.app->IsSlowMotionEnabled() && !sim.GetPokey().GetRawKeyMask());
		f.Send(NSEventTypeKeyUp,kVK_ANSI_A,@"a",NSEventModifierFlagCommand);
		AT_PORTABLE_TEST_ASSERT(context,f.app->IsSlowMotionEnabled() && !sim.GetPokey().GetRawKeyMask());
		model.ResetDefaults(); AT_PORTABLE_TEST_ASSERT(context,f.app->SetKeyboardAccelerators(model));
		f.Send(NSEventTypeKeyDown,kVK_ANSI_A,@"a");
		AT_PORTABLE_TEST_ASSERT(context,sim.GetPokey().GetRawKeyMask()==(UINT64_C(1)<<0x3F));
		f.Send(NSEventTypeKeyUp,kVK_ANSI_A,@"a");
		f.Send(NSEventTypeKeyDown,kVK_F1); AT_PORTABLE_TEST_ASSERT(context,sim.IsTurboModeEnabled());
		AT_PORTABLE_TEST_ASSERT(context,f.app->SetKeyboardAccelerators(model));
		AT_PORTABLE_TEST_ASSERT(context,!sim.IsTurboModeEnabled());
		f.Send(NSEventTypeKeyUp,kVK_F1);
		AT_PORTABLE_TEST_ASSERT(context,!sim.GetPokey().GetRawKeyMask() && sim.GetScheduler()->GetTick64()==tick && sim.GetCPU().GetPC()==pc && sim.GetColdStartId()==cold && sim.IsPaused());
	}
	return true;
}

bool ATTestAltirraKeyboardShortcutsApplicationMacFocusModeAndDestroyCleanup(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create()); f.app->Pause(true);
		auto& sim=f.app->GetSimulator();
		f.Send(NSEventTypeKeyDown,kVK_F1); AT_PORTABLE_TEST_ASSERT(context,sim.IsTurboModeEnabled());
		WindowGuard other; AT_PORTABLE_TEST_ASSERT(context,other.window->CreateWindow({120,120,400,300},L"Shortcut focus test",true)); other.window->Activate();
		AT_PORTABLE_TEST_ASSERT(context,PumpUntil([&] { return !f.window.isKeyWindow && !sim.IsTurboModeEnabled(); }));
		AT_PORTABLE_TEST_ASSERT(context,f.Activate());
		f.Send(NSEventTypeKeyDown,kVK_F1); AT_PORTABLE_TEST_ASSERT(context,sim.IsTurboModeEnabled());
		f.app->SetEnhancedTextMode(kATUIEnhancedTextMode_Software);
		AT_PORTABLE_TEST_ASSERT(context,!sim.IsTurboModeEnabled());
		f.app->SetEnhancedTextMode(kATUIEnhancedTextMode_None);
		AT_PORTABLE_TEST_ASSERT(context,f.Activate());
		f.Send(NSEventTypeKeyDown,kVK_F1); AT_PORTABLE_TEST_ASSERT(context,sim.IsTurboModeEnabled());
		AT_PORTABLE_TEST_ASSERT(context,f.app->SetKeyboardOptions(f.app->GetKeyboardOptions()) && !sim.IsTurboModeEnabled());
		f.Send(NSEventTypeKeyDown,kVK_F1); AT_PORTABLE_TEST_ASSERT(context,sim.IsTurboModeEnabled());
		f.app->Destroy();
		AT_PORTABLE_TEST_ASSERT(context,!f.app->GetWindow().IsValid() && !f.app->SetKeyboardAccelerators(ATKeyboardAccelerators()));
	}
	return true;
}

bool ATTestAltirraKeyboardShortcutsApplicationMacLegacySettingsAndPersistenceGate(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f;
		{
			VDRegistryAppKey key("AccelTables3\\1");
			key.setString("00000078","System.ToggleSlowMotion");
			key.setString("00000074","");
		}
		AT_PORTABLE_TEST_ASSERT(context,f.Create(false,true));
		auto model=f.app->GetKeyboardAccelerators();
		const VDUIAccelerator f9{0x78,0},f5{0x74,0};
		const auto match=model.Resolve(kATUIAccelContext_Display,f9);
		AT_PORTABLE_TEST_ASSERT(context,match.mpEntry && !std::strcmp(match.mpEntry->mpCommand,"System.ToggleSlowMotion") && !model.Resolve(kATUIAccelContext_Display,f5).mbConsumed);
		model.GetTables()[kATUIAccelContext_Display].Clear(); Add(model,"System.TogglePause",0x78);
		AT_PORTABLE_TEST_ASSERT(context,f.app->SetKeyboardAccelerators(model));
		{
			VDRegistryAppKey key("AccelTables3\\1",false,false);
			AT_PORTABLE_TEST_ASSERT(context,key.getValueType("00000078")==VDRegistryKey::kTypeUnknown); // F9 returned to default, so no delta remains.
		}
		f.app->Destroy(); AT_PORTABLE_TEST_ASSERT(context,f.Create(false,true));
		model=f.app->GetKeyboardAccelerators();
		AT_PORTABLE_TEST_ASSERT(context,model.GetTables()[kATUIAccelContext_Display].GetSize()==1 && model.Resolve(kATUIAccelContext_Display,f9).mbConsumed);
		f.app->Destroy(); AT_PORTABLE_TEST_ASSERT(context,f.Create(false,false));
		model=f.app->GetKeyboardAccelerators();
		AT_PORTABLE_TEST_ASSERT(context,model.GetTables()[kATUIAccelContext_Display].GetSize()==23 && model.Resolve(kATUIAccelContext_Display,f5).mbConsumed);
		model.GetTables()[kATUIAccelContext_Display].Clear(); AT_PORTABLE_TEST_ASSERT(context,f.app->SetKeyboardAccelerators(model));
		VDRegistryAppKey key("AccelTables3\\1",false,false);
		AT_PORTABLE_TEST_ASSERT(context,key.getValueType("00000078")==VDRegistryKey::kTypeUnknown && key.getValueType("00000074")==VDRegistryKey::kTypeString);
	}
	return true;
}

bool ATTestAltirraKeyboardShortcutsApplicationMacHostDispatchCanCloseApplication(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; std::vector<std::string> calls;
		AT_PORTABLE_TEST_ASSERT(context,f.Create(false,false,[&](const char *command) { calls.emplace_back(command); f.app->Destroy(); return true; }));
		auto model=EmptyAccelerators(); Add(model,"Host.Close",0x7C);
		AT_PORTABLE_TEST_ASSERT(context,f.app->SetKeyboardAccelerators(model));
		ATNativeInputEvent event; event.mType=ATNativeInputType::KeyDown; event.mNativeKeyCode=kVK_F13;
		AT_PORTABLE_TEST_ASSERT(context,f.app->HandleInput(event));
		AT_PORTABLE_TEST_ASSERT(context,calls.size()==1 && calls[0]=="Host.Close" && !f.app->GetWindow().IsValid());
	}
	return true;
}
