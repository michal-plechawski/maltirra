// Native keyboard shortcut dispatch and keyboard-driver ordering.
#import <AppKit/AppKit.h>
#include <keyboardshortcuts_macos.h>
#include <keyboardinput_macos.h>
#include <keyboardlayout.h>
#include <application_macos.h>
#include <inputdefs.h>
#include <inputmap.h>
#include <inputmanager.h>
#include <simulator.h>
#include <at/ataudio/pokey.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>
#include <cstring>
#include <vector>
#include <string>

namespace {
ATNativeInputEvent Key(ATNativeInputType type,uint32 nativeCode,uint32 modifiers=0,bool repeat=false) {
	ATNativeInputEvent event; event.mType=type; event.mNativeKeyCode=nativeCode; event.mModifiers=modifiers; event.mbRepeat=repeat; return event;
}
VDAccelTableEntry Entry(const char *command,uint32 virtualKey,uint8 modifiers) {
	return {command,0,{virtualKey,modifiers}};
}
struct ShortcutFixture {
	vdrefptr<ATMacKeyboardShortcuts> mShortcuts=ATCreateMacKeyboardShortcuts();
	std::vector<std::string> mCommands;
	ShortcutFixture() {
		ATMacKeyboardShortcutsHostServices host;
		host.mpExecuteCommand=[this](const char *command) { mCommands.emplace_back(command); };
		mShortcuts->Attach(host);
	}
};
struct ConsoleRecorder final : IATInputConsoleCallback {
	std::vector<std::pair<uint32,bool>> mEvents;
	void SetConsoleTrigger(uint32 id,bool state) override { mEvents.emplace_back(id,state); }
};
struct AppKitScope {
	NSApplication *mApp=NSApplication.sharedApplication;
	NSApplicationActivationPolicy mPrevious=mApp.activationPolicy;
	bool Enable() { return [mApp setActivationPolicy:NSApplicationActivationPolicyRegular] && ([mApp finishLaunching], [mApp activateIgnoringOtherApps:YES], true); }
	~AppKitScope() { [mApp deactivate]; [mApp setActivationPolicy:mPrevious]; }
};
struct DriverFixture {
	IVDRegistryProvider *mpPreviousRegistry=VDGetRegistryProvider();
	VDStringA mPreviousRegistryKey{VDRegistryAppKey::getDefaultKey()};
	VDRegistryProviderMemory mRegistry;
	vdrefptr<ATMacApplication> mApp=ATCreateMacApplication();
	vdrefptr<ATMacKeyboardInput> mKeyboard=ATCreateMacKeyboardInput();
	vdrefptr<ATMacKeyboardShortcuts> mShortcuts=ATCreateMacKeyboardShortcuts();
	vdrefptr<ATInputMap> mMap;
	std::vector<std::string> mCommands;
	IATInputConsoleCallback *mpPreviousConsoleCallback=nullptr;
	ConsoleRecorder mConsoleRecorder;
	DriverFixture() {
		VDSetRegistryProvider(&mRegistry); VDRegistryAppKey::setDefaultKey("NativeKeyboardShortcutsTests");
		ATMacApplicationOptions options; options.visible=false; options.runTimer=false; options.observeApplicationActivity=false; options.persistPreferences=false; options.muted=true; options.allowFilePanels=false; mApp->Create(options);
		auto *input=mApp->GetSimulator().GetInputManager(); mpPreviousConsoleCallback=input->GetConsoleCallback(); input->SetConsoleCallback(&mConsoleRecorder);
	}
	~DriverFixture() {
		if(mApp) mApp->GetSimulator().GetInputManager()->SetConsoleCallback(mpPreviousConsoleCallback);
		if(mKeyboard) mKeyboard->Detach();
		if(mShortcuts) mShortcuts->Detach();
		if(mMap && mApp) mApp->GetSimulator().GetInputManager()->RemoveInputMap(mMap);
		if(mApp) mApp->Destroy();
		VDRegistryAppKey::setDefaultKey(mPreviousRegistryKey.c_str()); VDSetRegistryProvider(mpPreviousRegistry);
	}
};
}

bool ATTestAltirraKeyboardShortcutsMacDefaultActionsAndPulsePair(ATPortableTestContext& context) {
	ShortcutFixture fixture;
	AT_PORTABLE_TEST_ASSERT(context,fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyDown,0x7A),kATUIAccelContext_Display));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyDown,0x7A,0,true),kATUIAccelContext_Display));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mCommands==std::vector<std::string>({"System.PulseWarpOn","System.PulseWarpOn"}));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyUp,0x7A,kATNativeInputCommand|kATNativeInputShift),kATUIAccelContext_Debugger));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mCommands==std::vector<std::string>({"System.PulseWarpOn","System.PulseWarpOn","System.PulseWarpOff"}));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyDown,0x60),kATUIAccelContext_Display));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyUp,0x60),kATUIAccelContext_Display));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mCommands.back()=="System.WarmReset" && fixture.mCommands.size()==4);
	AT_PORTABLE_TEST_ASSERT(context,fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyDown,0x60,kATNativeInputShift),kATUIAccelContext_Display));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mCommands.back()=="System.ColdReset");
	AT_PORTABLE_TEST_ASSERT(context,fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyDown,0x65),kATUIAccelContext_Display));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mCommands.back()=="System.TogglePause");
	const size_t beforeCommand=fixture.mCommands.size();
	AT_PORTABLE_TEST_ASSERT(context,!fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyDown,0x7A,kATNativeInputCommand),kATUIAccelContext_Display));
	AT_PORTABLE_TEST_ASSERT(context,!fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyUp,0x7A,kATNativeInputCommand),kATUIAccelContext_Display));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mCommands.size()==beforeCommand);
	return true;
}

bool ATTestAltirraKeyboardShortcutsMacContextAndExtendedKeys(ATPortableTestContext& context) {
	ShortcutFixture fixture;
	ATKeyboardAccelerators accelerators;
	auto *global=accelerators.GetTables()+kATUIAccelContext_Global;
	auto *display=accelerators.GetTables()+kATUIAccelContext_Display;
	global->Add(Entry("Test.GlobalK",'K',VDUIAccelerator::kModCtrl));
	global->Add(Entry("Test.GlobalKUp",'K',VDUIAccelerator::kModCtrl|VDUIAccelerator::kModUp));
	display->Add(Entry("Test.DisplayK",'K',VDUIAccelerator::kModCtrl));
	display->Add(Entry("Test.DisplayKUp",'K',VDUIAccelerator::kModCtrl|VDUIAccelerator::kModUp));
	display->Add(Entry("Test.KeypadEnter",kATInputCode_KeyReturn,VDUIAccelerator::kModCtrl|VDUIAccelerator::kModExtended));
	fixture.mShortcuts->SetAccelerators(accelerators);
	AT_PORTABLE_TEST_ASSERT(context,fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyDown,0x28,kATNativeInputControl),kATUIAccelContext_Display));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mCommands==std::vector<std::string>({"Test.DisplayK"}));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyUp,0x28,kATNativeInputControl),kATUIAccelContext_Display));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mCommands.back()=="Test.DisplayKUp");
	AT_PORTABLE_TEST_ASSERT(context,fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyDown,0x4C,kATNativeInputControl),kATUIAccelContext_Display));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mCommands.back()=="Test.KeypadEnter");
	AT_PORTABLE_TEST_ASSERT(context,!fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyDown,0x24,kATNativeInputControl),kATUIAccelContext_Display));
	return true;
}

bool ATTestAltirraKeyboardShortcutsMacReleaseAfterModifierAndContextChange(ATPortableTestContext& context) {
	ShortcutFixture fixture;
	ATKeyboardAccelerators accelerators;
	auto *display=accelerators.GetTables()+kATUIAccelContext_Display;
	display->Add(Entry("Test.Hold",'B',VDUIAccelerator::kModCtrl));
	display->Add(Entry("Test.Release",'B',VDUIAccelerator::kModCtrl|VDUIAccelerator::kModUp));
	fixture.mShortcuts->SetAccelerators(accelerators);
	AT_PORTABLE_TEST_ASSERT(context,fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyDown,0x0B,kATNativeInputControl),kATUIAccelContext_Display));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mCommands==std::vector<std::string>({"Test.Hold"}));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyUp,0x0B,kATNativeInputCommand|kATNativeInputShift),kATUIAccelContext_Debugger));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mCommands==std::vector<std::string>({"Test.Hold","Test.Release"}));
	AT_PORTABLE_TEST_ASSERT(context,!fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyUp,0x0B),kATUIAccelContext_Display));
	return true;
}

bool ATTestAltirraKeyboardShortcutsMacDownOnlyAndUpOnly(ATPortableTestContext& context) {
	ShortcutFixture fixture;
	ATKeyboardAccelerators accelerators;
	auto *display=accelerators.GetTables()+kATUIAccelContext_Display;
	display->Add(Entry("Test.DownOnly",'C',0));
	display->Add(Entry("Test.UpOnly",'D',VDUIAccelerator::kModUp));
	fixture.mShortcuts->SetAccelerators(accelerators);
	AT_PORTABLE_TEST_ASSERT(context,fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyDown,0x08),kATUIAccelContext_Display));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyUp,0x08,kATNativeInputShift),kATUIAccelContext_Display));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mCommands==std::vector<std::string>({"Test.DownOnly"}));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyUp,0x02),kATUIAccelContext_Display));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mCommands==std::vector<std::string>({"Test.DownOnly","Test.UpOnly"}));
	AT_PORTABLE_TEST_ASSERT(context,!fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyUp,0x02,kATNativeInputCommand),kATUIAccelContext_Display));
	return true;
}

bool ATTestAltirraKeyboardShortcutsMacReleaseAllAndTableReplacement(ATPortableTestContext& context) {
	ShortcutFixture fixture;
	AT_PORTABLE_TEST_ASSERT(context,fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyDown,0x7A),kATUIAccelContext_Display));
	fixture.mShortcuts->ReleaseAll();
	AT_PORTABLE_TEST_ASSERT(context,fixture.mCommands==std::vector<std::string>({"System.PulseWarpOn","System.PulseWarpOff"}));
	ATKeyboardAccelerators accelerators;
	auto *display=accelerators.GetTables()+kATUIAccelContext_Display;
	display->Add(Entry("Test.TableDown",'E',VDUIAccelerator::kModAlt));
	display->Add(Entry("Test.TableUp",'E',VDUIAccelerator::kModAlt|VDUIAccelerator::kModUp));
	fixture.mShortcuts->SetAccelerators(accelerators);
	AT_PORTABLE_TEST_ASSERT(context,fixture.mShortcuts->HandleInput(Key(ATNativeInputType::KeyDown,0x0E,kATNativeInputAlt),kATUIAccelContext_Display));
	fixture.mShortcuts->SetAccelerators(ATKeyboardAccelerators());
	AT_PORTABLE_TEST_ASSERT(context,fixture.mCommands==std::vector<std::string>({"System.PulseWarpOn","System.PulseWarpOff","Test.TableDown","Test.TableUp"}));
	return true;
}

bool ATTestAltirraKeyboardShortcutsMacDetachAndReentrantRelease(ATPortableTestContext& context) {
	auto shortcuts=ATCreateMacKeyboardShortcuts();
	std::vector<std::string> commands;
	ATMacKeyboardShortcutsHostServices host;
	host.mpExecuteCommand=[&](const char *command) { commands.emplace_back(command); if(!std::strcmp(command,"System.PulseWarpOn")) shortcuts->Detach(); };
	shortcuts->Attach(host);
	AT_PORTABLE_TEST_ASSERT(context,shortcuts->HandleInput(Key(ATNativeInputType::KeyDown,0x7A),kATUIAccelContext_Display));
	AT_PORTABLE_TEST_ASSERT(context,commands==std::vector<std::string>({"System.PulseWarpOn","System.PulseWarpOff"}));
	AT_PORTABLE_TEST_ASSERT(context,!shortcuts->HandleInput(Key(ATNativeInputType::KeyUp,0x7A),kATUIAccelContext_Display));
	return true;
}

bool ATTestAltirraKeyboardShortcutsMacDriverInputMapPriorityAndTextBypass(ATPortableTestContext& context) {
	@autoreleasepool {
	AppKitScope activation;
	AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
	DriverFixture fixture;
	auto& simulator=fixture.mApp->GetSimulator(); auto *input=simulator.GetInputManager();
	fixture.mMap=vdrefptr<ATInputMap>(new ATInputMap);
	const uint32 controller=fixture.mMap->AddController(kATInputControllerType_Console,0);
	fixture.mMap->AddMapping(kATInputCode_KeyA,controller,kATInputTrigger_Start);
	input->AddInputMap(fixture.mMap); input->ActivateInputMap(fixture.mMap,true);
	auto& commands=fixture.mCommands;
	ATMacKeyboardShortcutsHostServices shortcutHost;
	shortcutHost.mpExecuteCommand=[&fixture](const char *command) { fixture.mCommands.emplace_back(command); };
	fixture.mShortcuts->Attach(shortcutHost);
	ATKeyboardAccelerators accelerators;
	auto *display=accelerators.GetTables()+kATUIAccelContext_Display;
	display->Add(Entry("Test.KeyA",'A',0));
	display->Add(Entry("Test.KeyAUp",'A',VDUIAccelerator::kModUp));
	fixture.mShortcuts->SetAccelerators(accelerators);
	ATMacKeyboardHostServices keyboardHost;
	keyboardHost.mpHandleShortcut=[&](const ATNativeInputEvent& event) { return fixture.mShortcuts->HandleInput(event,kATUIAccelContext_Display); };
	fixture.mKeyboard->Attach(simulator,keyboardHost);
	auto options=ATGetDefaultKeyboardOptions(); options.mLayoutMode=ATUIKeyboardOptions::kLM_Raw; options.mbAllowInputMapOverlap=false;
	AT_PORTABLE_TEST_ASSERT(context,fixture.mKeyboard->SetOptions(options));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mKeyboard->HandleInput(Key(ATNativeInputType::KeyDown,0x00)));
	AT_PORTABLE_TEST_ASSERT(context,commands.empty() && simulator.GetPokey().GetRawKeyMask()==0);
	AT_PORTABLE_TEST_ASSERT(context,fixture.mConsoleRecorder.mEvents.size()==1 && fixture.mConsoleRecorder.mEvents[0].first==kATInputTrigger_Start && fixture.mConsoleRecorder.mEvents[0].second);
	AT_PORTABLE_TEST_ASSERT(context,fixture.mKeyboard->HandleInput(Key(ATNativeInputType::KeyUp,0x00)));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mConsoleRecorder.mEvents.size()==2 && !fixture.mConsoleRecorder.mEvents[1].second);
	AT_PORTABLE_TEST_ASSERT(context,commands.empty());
	options.mbAllowInputMapOverlap=true; AT_PORTABLE_TEST_ASSERT(context,fixture.mKeyboard->SetOptions(options));
	AT_PORTABLE_TEST_ASSERT(context,fixture.mKeyboard->HandleInput(Key(ATNativeInputType::KeyDown,0x00)));
	AT_PORTABLE_TEST_ASSERT(context,commands==std::vector<std::string>({"Test.KeyA"}) && simulator.GetPokey().GetRawKeyMask()==0);
	AT_PORTABLE_TEST_ASSERT(context,fixture.mConsoleRecorder.mEvents.size()==3 && fixture.mConsoleRecorder.mEvents[2].second);
	AT_PORTABLE_TEST_ASSERT(context,fixture.mKeyboard->HandleInput(Key(ATNativeInputType::KeyUp,0x00,kATNativeInputCommand)));
	AT_PORTABLE_TEST_ASSERT(context,commands==std::vector<std::string>({"Test.KeyA","Test.KeyAUp"}) && simulator.GetPokey().GetRawKeyMask()==0);
	AT_PORTABLE_TEST_ASSERT(context,fixture.mConsoleRecorder.mEvents.size()==4 && fixture.mConsoleRecorder.mEvents.back().first==kATInputTrigger_Start && !fixture.mConsoleRecorder.mEvents.back().second);
	display->Add(Entry("Test.CapsDown",0x14,0));
	display->Add(Entry("Test.CapsUp",0x14,VDUIAccelerator::kModUp));
	fixture.mShortcuts->SetAccelerators(accelerators);
	AT_PORTABLE_TEST_ASSERT(context,fixture.mKeyboard->HandleInput(Key(ATNativeInputType::KeyDown,0x39)));
	AT_PORTABLE_TEST_ASSERT(context,commands.back()=="Test.CapsDown");
	AT_PORTABLE_TEST_ASSERT(context,fixture.mKeyboard->HandleInput(Key(ATNativeInputType::KeyUp,0x39),false));
	AT_PORTABLE_TEST_ASSERT(context,commands.back()=="Test.CapsUp" && simulator.GetPokey().GetRawKeyMask()==0);
	const size_t commandCount=commands.size();
	ATNativeInputEvent text; text.mType=ATNativeInputType::Text; text.mCodePoint='a'; text.mbIsTextInputCommit=true;
	AT_PORTABLE_TEST_ASSERT(context,fixture.mKeyboard->HandleInput(text));
	AT_PORTABLE_TEST_ASSERT(context,commands.size()==commandCount && simulator.GetPokey().GetRawKeyMask()==0);
	}
	return true;
}
