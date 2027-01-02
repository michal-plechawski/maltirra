// Native AppKit keyboard input through the Altirra POKEY and input-map core.
#import <AppKit/AppKit.h>
#include <Carbon/Carbon.h>
#include <CoreFoundation/CoreFoundation.h>
#include <application_macos.h>
#include <keyboardinput_macos.h>
#include <keyboardlayout.h>
#include <inputmap.h>
#include <inputmanager.h>
#include <simulator.h>
#include <at/atnativeui/uinativewindow.h>
#include <at/ataudio/pokey.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>
#include <algorithm>
#include <vector>
#include <string>
#include <cstdio>

namespace {
struct AppActivationScope {
	NSApplication *mApp=NSApplication.sharedApplication;
	NSApplicationActivationPolicy mPrevious=mApp.activationPolicy;
	bool Enable() { return [mApp setActivationPolicy:NSApplicationActivationPolicyRegular] && ([mApp finishLaunching], [mApp activateIgnoringOtherApps:YES], true); }
	~AppActivationScope() { [mApp deactivate]; [mApp setActivationPolicy:mPrevious]; }
};
struct Fixture {
	IVDRegistryProvider *mPrevious=VDGetRegistryProvider();
	VDStringA mPreviousKey {VDRegistryAppKey::getDefaultKey()};
	VDRegistryProviderMemory mRegistry;
	vdrefptr<ATMacApplication> mApp=ATCreateMacApplication();
	Fixture() { VDSetRegistryProvider(&mRegistry); VDRegistryAppKey::setDefaultKey("NativeKeyboardInputTests"); ATMacApplicationOptions o; o.observeApplicationActivity=false; o.visible=false; o.runTimer=false; o.persistPreferences=false; o.muted=true; o.allowFilePanels=false; mApp->Create(o); }
	bool BootReady() {
		auto& sim=mApp->GetSimulator();
		for(unsigned i=0;i<900;++i) {
			const uint16 base=sim.DebugReadWord(0x58); std::string text;
			for(unsigned j=0;j<960;++j) { const uint8 c=sim.DebugReadByte(uint16(base+j))&127; text.push_back(char(c<64?c+32:c<96?c-64:c)); }
			if(text.find("Altirra 8K BASIC")!=std::string::npos && text.find("Ready")!=std::string::npos) return true;
			mApp->Advance(1.0/60.0); CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
		}
		return false;
	}
	~Fixture() { if(mApp) mApp->Destroy(); VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mPrevious); }
};
class KeyboardHost final : public ATUINativeWindow {
public:
	vdrefptr<ATMacKeyboardInput> mKeyboard;
	uint32 mOriginTexts=0,mOtherTexts=0,mStatusMessages=0;
	bool mLastTextWasCustomCommit=false;
	bool OnInput(const ATNativeInputEvent& event) override {
		if(event.mType==ATNativeInputType::Text) { if(event.mbHasKeyOrigin) ++mOriginTexts; else ++mOtherTexts; mLastTextWasCustomCommit=event.mbIsTextInputCommit; }
		return mKeyboard && mKeyboard->HandleInput(event);
	}
	void OnKillFocus() override { if(mKeyboard) mKeyboard->ReleaseAll(); }
};
struct HostFixture {
	vdrefptr<KeyboardHost> mHost=vdrefptr<KeyboardHost>(new KeyboardHost);
	vdrefptr<ATMacKeyboardInput> mKeyboard=ATCreateMacKeyboardInput();
	ATSimulator *mpSimulator=nullptr;
	NSWindow *mWindow=nil;
	bool mReady=false;
	HostFixture(ATSimulator& simulator) : mpSimulator(&simulator) {
		mHost->mKeyboard=mKeyboard;
		ATMacKeyboardHostServices services;
		services.mpSetConsoleButtons=[&](uint8 buttons) { mConsoleButtons=buttons; };
		services.mpStatusMessage=[&](const wchar_t *) { ++mHost->mStatusMessages; };
		mKeyboard->Attach(simulator,services);
		mReady=mHost->CreateWindow(vdrect32(180,140,740,560),L"Keyboard Input Test",true);
		if(mReady) {
			mWindow=reinterpret_cast<NSWindow *>(mHost->GetWindowHandle());
			[mWindow makeKeyAndOrderFront:nil]; [NSApp activateIgnoringOtherApps:YES];
			NSView *client=reinterpret_cast<NSView *>(mHost->GetClientViewHandle()); [mWindow makeFirstResponder:client];
		}
	}
	uint8 mConsoleButtons=0;
	~HostFixture() { if(mKeyboard) mKeyboard->Detach(); if(mHost) mHost->Destroy(); }
	bool WaitForKey() {
		const CFAbsoluteTime end=CFAbsoluteTimeGetCurrent()+3.0;
		CFAbsoluteTime nextRetry=0;
		while(mReady && !mWindow.isKeyWindow && CFAbsoluteTimeGetCurrent()<end) {
			const CFAbsoluteTime now=CFAbsoluteTimeGetCurrent();
			if(now>=nextRetry) {
				if(!NSApp.isActive) [NSApp activateIgnoringOtherApps:YES];
				else { [mWindow makeKeyAndOrderFront:nil]; [mWindow makeFirstResponder:reinterpret_cast<NSView *>(mHost->GetClientViewHandle())]; }
				nextRetry=now+0.1;
			}
			NSEvent *e=[NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate dateWithTimeIntervalSinceNow:0.01] inMode:NSDefaultRunLoopMode dequeue:YES]; if(e) [NSApp sendEvent:e]; [NSApp updateWindows];
		}
		return mReady && mWindow.isKeyWindow;
	}
	void Key(NSEventType type,uint16 keyCode,NSEventModifierFlags flags,NSString *chars,BOOL repeat=NO) {
		NSEvent *e=[NSEvent keyEventWithType:type location:NSMakePoint(40,40) modifierFlags:flags timestamp:0 windowNumber:mWindow.windowNumber context:nil characters:chars charactersIgnoringModifiers:chars isARepeat:repeat keyCode:keyCode];
		[mWindow sendEvent:e];
	}
	ATSimulator& Sim() { return *mpSimulator; }
};
}

bool ATTestAltirraKeyboardInputMacPhysicalTranslationBoundaries(ATPortableTestContext& context) {
	const auto a=ATTranslateMacKeyboardKey(0x00);
	const auto leftShift=ATTranslateMacKeyboardKey(0x38),rightShift=ATTranslateMacKeyboardKey(0x3C);
	const auto leftControl=ATTranslateMacKeyboardKey(0x3B),rightControl=ATTranslateMacKeyboardKey(0x3E);
	const auto leftAlt=ATTranslateMacKeyboardKey(0x3A),rightAlt=ATTranslateMacKeyboardKey(0x3D);
	const auto rightCommand=ATTranslateMacKeyboardKey(0x36);
	const auto keypadEnter=ATTranslateMacKeyboardKey(0x4C),leftArrow=ATTranslateMacKeyboardKey(0x7B);
	const auto caps=ATTranslateMacKeyboardKey(0x39),iso=ATTranslateMacKeyboardKey(0x0A),jisYen=ATTranslateMacKeyboardKey(0x5D);
	const auto f13=ATTranslateMacKeyboardKey(0x69),f20=ATTranslateMacKeyboardKey(0x5A),unknown=ATTranslateMacKeyboardKey(0xFE);
	AT_PORTABLE_TEST_ASSERT(context,a.mInputCode=='A'&&a.mVirtualKey=='A'&&!a.mbExtended);
	AT_PORTABLE_TEST_ASSERT(context,leftShift.mInputCode==kATInputCode_KeyLShift&&leftShift.mVirtualKey==0x10&&!leftShift.mbExtended);
	AT_PORTABLE_TEST_ASSERT(context,rightShift.mInputCode==kATInputCode_KeyRShift&&rightShift.mVirtualKey==0x10&&!rightShift.mbExtended);
	AT_PORTABLE_TEST_ASSERT(context,leftControl.mInputCode==kATInputCode_KeyLControl&&leftControl.mVirtualKey==0x11&&!leftControl.mbExtended);
	AT_PORTABLE_TEST_ASSERT(context,rightControl.mInputCode==kATInputCode_KeyRControl&&rightControl.mVirtualKey==0x11&&rightControl.mbExtended);
	AT_PORTABLE_TEST_ASSERT(context,leftAlt.mInputCode==0x12&&leftAlt.mVirtualKey==0x12&&!leftAlt.mbExtended);
	AT_PORTABLE_TEST_ASSERT(context,rightAlt.mInputCode==0xA5&&rightAlt.mVirtualKey==0x12&&rightAlt.mbExtended);
	AT_PORTABLE_TEST_ASSERT(context,rightCommand.mInputCode==0x5C&&rightCommand.mVirtualKey==0x5C&&rightCommand.mbExtended);
	AT_PORTABLE_TEST_ASSERT(context,keypadEnter.mInputCode==kATInputCode_KeyNumpadEnter&&keypadEnter.mVirtualKey==kATInputCode_KeyReturn&&keypadEnter.mbExtended);
	AT_PORTABLE_TEST_ASSERT(context,leftArrow.mInputCode==kATInputCode_KeyLeft&&leftArrow.mVirtualKey==kATInputCode_KeyLeft&&leftArrow.mbExtended);
	AT_PORTABLE_TEST_ASSERT(context,caps.mInputCode==0x14&&caps.mVirtualKey==0x14&&!caps.mbExtended);
	AT_PORTABLE_TEST_ASSERT(context,iso.mInputCode==0xE2&&iso.mVirtualKey==0xE2&&!iso.mbExtended);
	AT_PORTABLE_TEST_ASSERT(context,jisYen.mInputCode==kATInputCode_KeyOem5&&jisYen.mVirtualKey==kATInputCode_KeyOem5);
	AT_PORTABLE_TEST_ASSERT(context,f13.mInputCode==0x7C&&f13.mVirtualKey==0x7C);
	AT_PORTABLE_TEST_ASSERT(context,f20.mInputCode==0x83&&f20.mVirtualKey==0x83);
	AT_PORTABLE_TEST_ASSERT(context,!unknown.mInputCode&&!unknown.mVirtualKey&&!unknown.mbExtended);
	return true;
}

bool ATTestAltirraKeyboardInputMacCapsLockPulsesAcrossScanModes(ATPortableTestContext& context) {
	@autoreleasepool {
		AppActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; HostFixture host(f.mApp->GetSimulator()); AT_PORTABLE_TEST_ASSERT(context,host.mReady&&host.WaitForKey()&&f.BootReady());
		ATKeyboardLayout layout; auto options=ATGetDefaultKeyboardOptions(); layout.Rebuild(options);
		uint32 scan=0; AT_PORTABLE_TEST_ASSERT(context,layout.GetScanCodeForVirtualKey(0x14,false,false,false,false,scan));
		for(unsigned mode=0;mode<3;++mode) {
			options=ATGetDefaultKeyboardOptions();
			if(mode==1) options.mbFullRawKeys=true;
			if(mode==2) options.mbRawKeys=false;
			AT_PORTABLE_TEST_ASSERT(context,host.mKeyboard->SetOptions(options));
			host.Key(NSEventTypeFlagsChanged,0x39,NSEventModifierFlagCapsLock,@"");
			AT_PORTABLE_TEST_ASSERT(context,(f.mApp->GetSimulator().DebugReadByte(0xD209)&0x3F)==(scan&0x3F));
			AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetSimulator().GetPokey().GetRawKeyMask()==0);
			host.Key(NSEventTypeFlagsChanged,0x39,0,@"");
			AT_PORTABLE_TEST_ASSERT(context,(f.mApp->GetSimulator().DebugReadByte(0xD209)&0x3F)==(scan&0x3F));
			AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetSimulator().GetPokey().GetRawKeyMask()==0);
		}
	}
	return true;
}

bool ATTestAltirraKeyboardInputMacCapsLockCustomMapPriorityAndLifetime(ATPortableTestContext& context) {
	@autoreleasepool {
		AppActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; HostFixture host(f.mApp->GetSimulator()); AT_PORTABLE_TEST_ASSERT(context,host.mReady&&host.WaitForKey()&&f.BootReady());
		const uint32 custom[]={ATUIPackKeyboardMapping(kATUIKeyScanCode_Start,0x14,0),ATUIPackKeyboardMapping(kATUIKeyScanCode_Start,kATInputCode_KeyF2,0)};
		AT_PORTABLE_TEST_ASSERT(context,host.mKeyboard->SetCustomMap(custom,2));
		auto *input=f.mApp->GetSimulator().GetInputManager();
		vdrefptr<ATInputMap> map(new ATInputMap);
		const uint32 controller=map->AddController(kATInputControllerType_InputState,0);
		map->AddMapping(0x14,controller,kATInputTrigger_Flag0);
		input->AddInputMap(map); input->ActivateInputMap(map,true);
		AT_PORTABLE_TEST_ASSERT(context,input->IsInputMapped(0,0x14));
		auto options=ATGetDefaultKeyboardOptions(); options.mLayoutMode=ATUIKeyboardOptions::kLM_Custom; options.mbAllowInputMapOverlap=false;
		AT_PORTABLE_TEST_ASSERT(context,host.mKeyboard->SetOptions(options));
		ATNativeInputEvent disabled; disabled.mType=ATNativeInputType::KeyDown; disabled.mNativeKeyCode=0x39; disabled.mModifiers=kATNativeInputCapsLock;
		const uint8 beforeDisabled=f.mApp->GetSimulator().DebugReadByte(0xD209);
		AT_PORTABLE_TEST_ASSERT(context,!host.mKeyboard->HandleInput(disabled,false)&&host.mConsoleButtons==0&&f.mApp->GetSimulator().DebugReadByte(0xD209)==beforeDisabled);
		host.Key(NSEventTypeFlagsChanged,0x39,NSEventModifierFlagCapsLock|NSEventModifierFlagCommand,@"");
		AT_PORTABLE_TEST_ASSERT(context,host.mConsoleButtons==0&&f.mApp->GetSimulator().DebugReadByte(0xD209)==beforeDisabled);
		host.Key(NSEventTypeFlagsChanged,0x39,NSEventModifierFlagCapsLock,@"");
		AT_PORTABLE_TEST_ASSERT(context,host.mConsoleButtons==0&&f.mApp->GetSimulator().DebugReadByte(0xD209)==beforeDisabled);
		std::vector<uint8> consoleChanges;
		ATMacKeyboardHostServices services;
		services.mpSetConsoleButtons=[&](uint8 buttons) { consoleChanges.push_back(buttons); f.mApp->GetSimulator().GetGTIA().SetConsoleSwitch(1,(buttons&1)!=0); };
		host.mKeyboard->Attach(f.mApp->GetSimulator(),services);
		AT_PORTABLE_TEST_ASSERT(context,host.mKeyboard->SetCustomMap(custom,2));
		options=ATGetDefaultKeyboardOptions(); options.mLayoutMode=ATUIKeyboardOptions::kLM_Custom; options.mbAllowInputMapOverlap=true;
		AT_PORTABLE_TEST_ASSERT(context,host.mKeyboard->SetOptions(options));
		host.Key(NSEventTypeKeyDown,0x78,0,@"F2");
		host.Key(NSEventTypeFlagsChanged,0x39,NSEventModifierFlagCapsLock,@"");
		AT_PORTABLE_TEST_ASSERT(context,consoleChanges==std::vector<uint8>({1})&&!(f.mApp->GetSimulator().GetGTIA().ReadConsoleSwitchInputs()&1));
		f.mApp->Advance(0.025);
		host.Key(NSEventTypeFlagsChanged,0x39,0,@"");
		host.Key(NSEventTypeKeyUp,0x78,0,@"F2");
		AT_PORTABLE_TEST_ASSERT(context,consoleChanges==std::vector<uint8>({1})&&!(f.mApp->GetSimulator().GetGTIA().ReadConsoleSwitchInputs()&1));
		f.mApp->Advance(0.020);
		AT_PORTABLE_TEST_ASSERT(context,consoleChanges==std::vector<uint8>({1})&&!(f.mApp->GetSimulator().GetGTIA().ReadConsoleSwitchInputs()&1));
		f.mApp->Advance(0.020);
		AT_PORTABLE_TEST_ASSERT(context,consoleChanges==std::vector<uint8>({1,0})&&(f.mApp->GetSimulator().GetGTIA().ReadConsoleSwitchInputs()&1));
		host.Key(NSEventTypeKeyDown,0x78,0,@"F2");
		host.Key(NSEventTypeFlagsChanged,0x39,NSEventModifierFlagCapsLock,@"");
		f.mApp->Advance(0.040);
		AT_PORTABLE_TEST_ASSERT(context,consoleChanges==std::vector<uint8>({1,0,1}) && !(f.mApp->GetSimulator().GetGTIA().ReadConsoleSwitchInputs()&1));
		host.Key(NSEventTypeKeyUp,0x78,0,@"F2");
		AT_PORTABLE_TEST_ASSERT(context,consoleChanges==std::vector<uint8>({1,0,1,0}) && (f.mApp->GetSimulator().GetGTIA().ReadConsoleSwitchInputs()&1));
		const uint32 breakMap[]={ATUIPackKeyboardMapping(kATUIKeyScanCode_Break,0x14,0)};
		AT_PORTABLE_TEST_ASSERT(context,host.mKeyboard->SetCustomMap(breakMap,1));
		options=ATGetDefaultKeyboardOptions(); options.mLayoutMode=ATUIKeyboardOptions::kLM_Custom; options.mbFullRawKeys=true; options.mbAllowInputMapOverlap=true;
		AT_PORTABLE_TEST_ASSERT(context,host.mKeyboard->SetOptions(options));
		// Hold IRQ acknowledgement in guest code while the real keyboard scan
		// runs, so a short IRQ cannot be consumed between observations.
		auto& cpu=f.mApp->GetSimulator().GetCPU();
		const uint16 previousPC=cpu.GetPC(); const uint8 previousP=cpu.GetP();
		const uint8 irqWait[]={0x78,0x4C,0x00,0x70}; // SEI; JMP $7000
		for(unsigned i=0;i<sizeof(irqWait);++i) f.mApp->GetSimulator().DebugGlobalWriteByte(0x7000+i,irqWait[i]);
		cpu.SetP(previousP|4); cpu.SetPC(0x7000);
		f.mApp->GetSimulator().DebugGlobalWriteByte(0xD20E,0x80);
		AT_PORTABLE_TEST_ASSERT(context,(f.mApp->GetSimulator().DebugReadByte(0xD20E)&0x80)!=0);
		host.Key(NSEventTypeFlagsChanged,0x39,NSEventModifierFlagCapsLock,@"");
		bool breakIRQObserved=false;
		for(unsigned i=0;i<8;++i) {
			f.mApp->Advance(0.004);
			if(!(f.mApp->GetSimulator().DebugReadByte(0xD20E)&0x80)) { breakIRQObserved=true; break; }
		}
		AT_PORTABLE_TEST_ASSERT(context,breakIRQObserved);
		cpu.SetPC(previousPC); cpu.SetP(previousP);
		f.mApp->Advance(0.040);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetSimulator().GetPokey().GetRawKeyMask()==0);
		// A detach from the console notification cancels the pending scheduler event and releases the output.
		host.mKeyboard->Detach();
		consoleChanges.clear();
		services.mpSetConsoleButtons=[&](uint8 buttons) { consoleChanges.push_back(buttons); if(buttons) host.mKeyboard->Detach(); };
		host.mKeyboard->Attach(f.mApp->GetSimulator(),services);
		AT_PORTABLE_TEST_ASSERT(context,host.mKeyboard->SetCustomMap(custom,2));
		options=ATGetDefaultKeyboardOptions(); options.mLayoutMode=ATUIKeyboardOptions::kLM_Custom; options.mbAllowInputMapOverlap=true;
		AT_PORTABLE_TEST_ASSERT(context,host.mKeyboard->SetOptions(options));
		host.Key(NSEventTypeFlagsChanged,0x39,NSEventModifierFlagCapsLock,@"");
		AT_PORTABLE_TEST_ASSERT(context,consoleChanges==std::vector<uint8>({1,0})&&f.mApp->GetSimulator().GetPokey().GetRawKeyMask()==0);
		input->RemoveInputMap(map);
	}
	return true;
}

bool ATTestAltirraKeyboardInputMacNativeNaturalRawRelease(ATPortableTestContext& context) {
	@autoreleasepool {
		AppActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; HostFixture host(f.mApp->GetSimulator()); AT_PORTABLE_TEST_ASSERT(context,host.mReady&&host.WaitForKey()&&f.BootReady());
		ATKeyboardLayout layout; auto options=ATGetDefaultKeyboardOptions(); layout.Rebuild(options);
		uint32 scan=0; AT_PORTABLE_TEST_ASSERT(context,layout.GetScanCodeForCharacter32('a',scan));
		host.Key(NSEventTypeKeyDown,0,0,@"a");
		const uint64 mask=f.mApp->GetSimulator().GetPokey().GetRawKeyMask();
		AT_PORTABLE_TEST_ASSERT(context,host.mHost->mOriginTexts==1 && (mask&(uint64(1)<<(scan&63)))!=0);
		host.Key(NSEventTypeKeyDown,0,NSEventModifierFlagShift,@"A");
		AT_PORTABLE_TEST_ASSERT(context,host.mHost->mOriginTexts==2 && f.mApp->GetSimulator().GetPokey().GetRawKeyMask()==mask && !f.mApp->GetSimulator().GetPokey().GetShiftKeyState());
		host.Key(NSEventTypeKeyUp,0,0,@"a");
		AT_PORTABLE_TEST_ASSERT(context,(f.mApp->GetSimulator().GetPokey().GetRawKeyMask()&(uint64(1)<<(scan&63)))==0);
		AT_PORTABLE_TEST_ASSERT(context,!host.mKeyboard->IsShiftDepressed() && !f.mApp->GetSimulator().GetPokey().GetShiftKeyState());
	}
	return true;
}

bool ATTestAltirraKeyboardInputMacDirectCookedAndCustomMappings(ATPortableTestContext& context) {
	@autoreleasepool {
		AppActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; HostFixture host(f.mApp->GetSimulator()); AT_PORTABLE_TEST_ASSERT(context,host.mReady&&host.WaitForKey());
		auto options=ATGetDefaultKeyboardOptions(); options.mLayoutMode=ATUIKeyboardOptions::kLM_Raw;
		AT_PORTABLE_TEST_ASSERT(context,host.mKeyboard->SetOptions(options));
		ATKeyboardLayout layout; layout.Rebuild(options); uint32 scan=0;
		AT_PORTABLE_TEST_ASSERT(context,layout.GetScanCodeForVirtualKey('L',false,false,false,false,scan));
		host.Key(NSEventTypeKeyDown,0x25,0,@"l");
		AT_PORTABLE_TEST_ASSERT(context,(f.mApp->GetSimulator().GetPokey().GetRawKeyMask()&(uint64(1)<<(scan&63)))!=0);
		host.Key(NSEventTypeKeyUp,0x25,0,@"l");
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetSimulator().GetPokey().GetRawKeyMask()==0);
		options.mbRawKeys=false; AT_PORTABLE_TEST_ASSERT(context,host.mKeyboard->SetOptions(options));
		host.Key(NSEventTypeKeyDown,0x25,0,@"l");
		AT_PORTABLE_TEST_ASSERT(context,(f.mApp->GetSimulator().DebugReadByte(0xD209)&0x3F)==(scan&0x3F));
		host.Key(NSEventTypeKeyUp,0x25,0,@"l");
		const uint32 custom[]={ATUIPackKeyboardMapping(0x12,'A',0),ATUIPackKeyboardMapping(0x25,'z',kATUIKeyboardMappingModifier_Cooked)};
		options=ATGetDefaultKeyboardOptions(); options.mbFullRawKeys=true;
		AT_PORTABLE_TEST_ASSERT(context,host.mKeyboard->SetCustomMap(custom,2));
		options.mLayoutMode=ATUIKeyboardOptions::kLM_Custom; AT_PORTABLE_TEST_ASSERT(context,host.mKeyboard->SetOptions(options));
		host.Key(NSEventTypeKeyDown,0x00,0,@"a");
		AT_PORTABLE_TEST_ASSERT(context,(f.mApp->GetSimulator().GetPokey().GetRawKeyMask()&(uint64(1)<<0x12))!=0);
		host.Key(NSEventTypeKeyUp,0x00,0,@"a");
		host.Key(NSEventTypeKeyDown,0x06,0,@"z");
		AT_PORTABLE_TEST_ASSERT(context,host.mHost->mOriginTexts==1 && (f.mApp->GetSimulator().GetPokey().GetRawKeyMask()&(uint64(1)<<0x25))!=0);
		host.Key(NSEventTypeKeyUp,0x06,0,@"z");
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetSimulator().GetPokey().GetRawKeyMask()==0);
	}
	return true;
}

bool ATTestAltirraKeyboardInputMacFunctionConsoleAndBreakRelease(ATPortableTestContext& context) {
	@autoreleasepool {
		AppActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; HostFixture host(f.mApp->GetSimulator()); AT_PORTABLE_TEST_ASSERT(context,host.mReady&&host.WaitForKey());
		host.Key(NSEventTypeKeyDown,0x78,0,@"F2");
		AT_PORTABLE_TEST_ASSERT(context,host.mConsoleButtons==1);
		host.Key(NSEventTypeKeyDown,0x63,0,@"F3");
		AT_PORTABLE_TEST_ASSERT(context,host.mConsoleButtons==3);
		host.Key(NSEventTypeKeyUp,0x78,0,@"F2");
		AT_PORTABLE_TEST_ASSERT(context,host.mConsoleButtons==2);
		host.Key(NSEventTypeKeyUp,0x63,0,@"F3");
		AT_PORTABLE_TEST_ASSERT(context,host.mConsoleButtons==0);
		host.Key(NSEventTypeKeyDown,0x62,0,@"F7"); host.mKeyboard->ReleaseAll();
		AT_PORTABLE_TEST_ASSERT(context,host.mConsoleButtons==0 && f.mApp->GetSimulator().GetPokey().GetRawKeyMask()==0);
	}
	return true;
}

bool ATTestAltirraKeyboardInputMac1200XLFunctionArrowAndKeypadTranslation(ATPortableTestContext& context) {
	@autoreleasepool {
		AppActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; HostFixture host(f.mApp->GetSimulator()); AT_PORTABLE_TEST_ASSERT(context,host.mReady&&host.WaitForKey());
		auto options=ATGetDefaultKeyboardOptions(); options.mbEnableFunctionKeys=true;
		AT_PORTABLE_TEST_ASSERT(context,host.mKeyboard->SetOptions(options));
		ATKeyboardLayout layout; layout.Rebuild(options); uint32 f2=0,left=0,keypadEnter=0;
		AT_PORTABLE_TEST_ASSERT(context,layout.GetScanCodeForVirtualKey(kATInputCode_KeyF2,false,false,false,false,f2));
		AT_PORTABLE_TEST_ASSERT(context,layout.GetScanCodeForVirtualKey(kATInputCode_KeyLeft,false,false,false,true,left));
		AT_PORTABLE_TEST_ASSERT(context,layout.GetScanCodeForVirtualKey(kATInputCode_KeyReturn,false,false,false,true,keypadEnter));
		host.Key(NSEventTypeKeyDown,0x78,0,@"F2");
		AT_PORTABLE_TEST_ASSERT(context,host.mConsoleButtons==0 && (f.mApp->GetSimulator().GetPokey().GetRawKeyMask()&(uint64(1)<<(f2&63)))!=0);
		host.Key(NSEventTypeKeyUp,0x78,0,@"F2");
		host.Key(NSEventTypeKeyDown,0x7B,0,@"");
		AT_PORTABLE_TEST_ASSERT(context,(f.mApp->GetSimulator().GetPokey().GetRawKeyMask()&(uint64(1)<<(left&63)))!=0);
		host.Key(NSEventTypeKeyUp,0x7B,0,@"");
		host.Key(NSEventTypeKeyDown,0x4C,0,@"");
		AT_PORTABLE_TEST_ASSERT(context,(f.mApp->GetSimulator().GetPokey().GetRawKeyMask()&(uint64(1)<<(keypadEnter&63)))!=0);
		host.Key(NSEventTypeKeyUp,0x4C,0,@"");
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetSimulator().GetPokey().GetRawKeyMask()==0);
	}
	return true;
}

bool ATTestAltirraKeyboardInputMacMappedModifierOverlap(ATPortableTestContext& context) {
	@autoreleasepool {
		AppActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; HostFixture host(f.mApp->GetSimulator()); AT_PORTABLE_TEST_ASSERT(context,host.mReady&&host.WaitForKey());
		auto *input=f.mApp->GetSimulator().GetInputManager();
		vdrefptr<ATInputMap> map(new ATInputMap);
		const uint32 controller=map->AddController(kATInputControllerType_InputState,0);
		map->AddMapping(kATInputCode_KeyLShift,controller,kATInputTrigger_Flag0);
		map->AddMapping(kATInputCode_KeyA,controller,kATInputTrigger_Flag0+1);
		input->AddInputMap(map);
		input->ActivateInputMap(map,true);
		AT_PORTABLE_TEST_ASSERT(context,input->IsInputMapped(0,kATInputCode_KeyLShift)&&input->IsInputMapped(0,kATInputCode_KeyA));
		const uint32 custom[]={ATUIPackKeyboardMapping(0x02,'A',0),ATUIPackKeyboardMapping(0x42,'A',kATUIKeyboardMappingModifier_Shift)};
		AT_PORTABLE_TEST_ASSERT(context,host.mKeyboard->SetCustomMap(custom,2));
		auto options=ATGetDefaultKeyboardOptions(); options.mLayoutMode=ATUIKeyboardOptions::kLM_Custom; options.mbAllowInputMapOverlap=false; options.mbAllowInputMapModifierOverlap=false;
		AT_PORTABLE_TEST_ASSERT(context,host.mKeyboard->SetOptions(options));
		host.Key(NSEventTypeKeyDown,0x00,0,@"A");
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetSimulator().GetPokey().GetRawKeyMask()==0);
		host.Key(NSEventTypeKeyUp,0x00,0,@"A");
		options.mbAllowInputMapOverlap=true; AT_PORTABLE_TEST_ASSERT(context,host.mKeyboard->SetOptions(options));
		host.Key(NSEventTypeKeyDown,0x00,0,@"A");
		AT_PORTABLE_TEST_ASSERT(context,(f.mApp->GetSimulator().GetPokey().GetRawKeyMask()&(uint64(1)<<0x02))!=0);
		host.Key(NSEventTypeKeyUp,0x00,NSEventModifierFlagCommand,@"A");
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetSimulator().GetPokey().GetRawKeyMask()==0);
		host.Key(NSEventTypeFlagsChanged,0x38,NSEventModifierFlagShift,@"");
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->GetSimulator().GetPokey().GetShiftKeyState());
		host.Key(NSEventTypeKeyDown,0x00,NSEventModifierFlagShift,@"A");
		AT_PORTABLE_TEST_ASSERT(context,(f.mApp->GetSimulator().GetPokey().GetRawKeyMask()&(uint64(1)<<0x02))!=0 && !f.mApp->GetSimulator().GetPokey().GetShiftKeyState());
		host.Key(NSEventTypeKeyUp,0x00,NSEventModifierFlagShift,@"A");
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->GetSimulator().GetPokey().GetShiftKeyState());
		host.Key(NSEventTypeFlagsChanged,0x38,0,@"");
		options.mbAllowInputMapModifierOverlap=true; AT_PORTABLE_TEST_ASSERT(context,host.mKeyboard->SetOptions(options));
		host.Key(NSEventTypeFlagsChanged,0x38,NSEventModifierFlagShift,@"");
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetSimulator().GetPokey().GetShiftKeyState());
		host.Key(NSEventTypeKeyDown,0x00,NSEventModifierFlagShift,@"A");
		AT_PORTABLE_TEST_ASSERT(context,(f.mApp->GetSimulator().GetPokey().GetRawKeyMask()&(uint64(1)<<0x02))!=0 && f.mApp->GetSimulator().GetPokey().GetShiftKeyState());
		f.mApp->GetSimulator().GetPokey().ReleaseAllRawKeys(true); host.mKeyboard->ReleaseAll();
		input->RemoveInputMap(map);
		AT_PORTABLE_TEST_ASSERT(context,!host.mKeyboard->IsShiftDepressed() && f.mApp->GetSimulator().GetPokey().GetRawKeyMask()==0);
	}
	return true;
}

bool ATTestAltirraKeyboardInputMacProgrammaticIMEAndLifecycle(ATPortableTestContext& context) {
	@autoreleasepool {
		AppActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; HostFixture host(f.mApp->GetSimulator()); AT_PORTABLE_TEST_ASSERT(context,host.mReady&&host.WaitForKey()&&f.BootReady());
		id view=reinterpret_cast<id>(host.mHost->GetClientViewHandle());
		[view insertText:@"az"];
		AT_PORTABLE_TEST_ASSERT(context,host.mHost->mOtherTexts==2 && f.mApp->GetSimulator().GetPokey().GetRawKeyMask()==0);
		[view setMarkedText:@"あ" selectedRange:NSMakeRange(1,0) replacementRange:NSMakeRange(NSNotFound,0)];
		[view insertText:@"a" replacementRange:NSMakeRange(NSNotFound,0)];
		AT_PORTABLE_TEST_ASSERT(context,host.mHost->mOtherTexts==3 && f.mApp->GetSimulator().GetPokey().GetRawKeyMask()==0);
		uint8 enterScan=0,textScan=0;
		AT_PORTABLE_TEST_ASSERT(context,ATUIGetTextScanCode('\r',false,enterScan)&&ATUIGetTextScanCode('a',false,textScan));
		[view insertText:@"\r\na"];
		for(unsigned i=0;i<60;++i) f.mApp->Advance(1.0/60.0);
		AT_PORTABLE_TEST_ASSERT(context,(f.mApp->GetSimulator().DebugReadByte(0xD209)&0x3F)==(textScan&0x3F) && host.mHost->mStatusMessages==0);
		ATKeyboardLayout layout; auto options=ATGetDefaultKeyboardOptions(); layout.Rebuild(options);
		uint32 scanC=0; AT_PORTABLE_TEST_ASSERT(context,layout.GetScanCodeForCharacter32('c',scanC));
		const uint32 custom[]={ATUIPackKeyboardMapping(0x12,'A',0),ATUIPackKeyboardMapping(scanC,0x3042,kATUIKeyboardMappingModifier_Cooked)};
		AT_PORTABLE_TEST_ASSERT(context,host.mKeyboard->SetCustomMap(custom,2));
		options.mLayoutMode=ATUIKeyboardOptions::kLM_Custom; options.mbFullRawKeys=true;
		AT_PORTABLE_TEST_ASSERT(context,host.mKeyboard->SetOptions(options));
		[view setMarkedText:@"あ" selectedRange:NSMakeRange(1,0) replacementRange:NSMakeRange(NSNotFound,0)];
		[view insertText:@"あ" replacementRange:NSMakeRange(NSNotFound,0)];
		bool customScanVisible=false;
		for(unsigned i=0;i<60;++i) {
			if((f.mApp->GetSimulator().DebugReadByte(0xD209)&0x3F)==(scanC&0x3F)) { customScanVisible=true; break; }
			f.mApp->Advance(1.0/60.0);
		}
		if(!customScanVisible) {
			auto& sim=f.mApp->GetSimulator();
			const auto keyboardOptions=host.mKeyboard->GetOptions();
			std::fprintf(stderr,"Keyboard custom IME diagnostic: expectedScan=%02X d209=%02X rawMask=%016llX textCommit=%d running=%d paused=%d pc=%04X tick=%llu layoutMode=%u\n",
				(unsigned)(scanC&0x3F),(unsigned)sim.DebugReadByte(0xD209),(unsigned long long)sim.GetPokey().GetRawKeyMask(),host.mHost->mLastTextWasCustomCommit,
				sim.IsRunning(),sim.IsPaused(),(unsigned)sim.GetCPU().GetPC(),(unsigned long long)sim.GetScheduler()->GetTick64(),(unsigned)keyboardOptions.mLayoutMode);
		}
		AT_PORTABLE_TEST_ASSERT(context,customScanVisible && f.mApp->GetSimulator().GetPokey().GetRawKeyMask()==0);
		host.Key(NSEventTypeKeyDown,0,0,@"a");
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetSimulator().GetPokey().GetRawKeyMask()!=0);
		host.mKeyboard->ReleaseAll();
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetSimulator().GetPokey().GetRawKeyMask()==0 && !host.mKeyboard->IsShiftDepressed());
		const uint32 before=host.mHost->mOriginTexts;
		host.Key(NSEventTypeKeyUp,0,0,@"a");
		AT_PORTABLE_TEST_ASSERT(context,host.mHost->mOriginTexts==before);
		// The consumer may detach from inside its own console notification.
		// Keep the callable and in-flight driver alive through the release.
		std::vector<uint8> consoleChanges;
		ATMacKeyboardHostServices services;
		services.mpSetConsoleButtons=[&](uint8 buttons) { consoleChanges.push_back(buttons); if(buttons) host.mKeyboard->Detach(); };
		host.mKeyboard->Attach(f.mApp->GetSimulator(),services);
		host.Key(NSEventTypeKeyDown,kVK_F2,0,@"");
		AT_PORTABLE_TEST_ASSERT(context,consoleChanges==std::vector<uint8>({1,0}) && !f.mApp->GetSimulator().GetPokey().GetRawKeyMask());
		host.Key(NSEventTypeKeyUp,kVK_F2,0,@"");
		AT_PORTABLE_TEST_ASSERT(context,consoleChanges.size()==2);
	}
	return true;
}
