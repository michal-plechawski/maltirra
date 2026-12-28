#import <AppKit/AppKit.h>
#include <at/attest/portabletest.h>
#include <joysticksetup_macos.h>
#include <joysticksource.h>
#include <joysticktransform.h>
#include <inputmanager.h>
#include <inputmap.h>
#include "simulatorportablefixture.h"
#include <memory>
#include <vector>

namespace {
class TestJoystickSource final : public IATJoystickSource {
public:
	std::vector<ATJoystickDeviceState> mDevices;
	bool mbInitialized = false;
	bool Init() override { mbInitialized = true; return true; }
	void Shutdown() override { mbInitialized = false; }
	void RescanForDevices() override {}
	bool Poll(std::vector<ATJoystickDeviceState>& devices) override { devices = mDevices; return true; }
};

void ConfigureApplication() {
	[NSApplication sharedApplication];
	[NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];
}

NSWindow *FindWindow() {
	for (NSWindow *window in NSApp.windows)
		if (window.visible && [window.identifier isEqualToString:@"altirra.joystick.setup"])
			return window;
	return nil;
}

NSView *FindView(NSView *root, NSString *identifier) {
	for (NSView *view in root.subviews) {
		if ([view.identifier isEqualToString:identifier]) return view;
		NSView *nested = FindView(view, identifier);
		if (nested) return nested;
	}
	return nil;
}

bool ChangeSlider(ATPortableTestContext& context, NSWindow *window, NSString *identifier, NSInteger value) {
	NSSlider *slider = (NSSlider *)FindView(window.contentView, identifier);
	AT_PORTABLE_TEST_ASSERT(context, slider != nil);
	slider.integerValue = value;
	[slider sendAction:slider.action to:slider.target];
	return true;
}

bool Click(ATPortableTestContext& context, NSWindow *window, NSString *identifier) {
	NSButton *button = (NSButton *)FindView(window.contentView, identifier);
	AT_PORTABLE_TEST_ASSERT(context, button != nil);
	[button performClick:nil];
	return true;
}

ATJoystickDeviceState MakeDevice(uint8 lastId, const wchar_t *name, sint32 x, uint32 buttons, sint32 y = -16384) {
	ATJoystickDeviceState state;
	state.mId.buf[0] = 0x4A;
	state.mId.buf[15] = (char)lastId;
	state.mName = name;
	state.mAxes[0] = x;
	state.mAxes[1] = y;
	state.mAxes[2] = 32768;
	state.mButtons = buttons;
	state.mPOVButtons = 1U << 12;
	return state;
}

void AddGuestJoystickMap(ATInputManager& inputManager, ATInputMap *&mapOut) {
	vdrefptr<ATInputMap> map(new ATInputMap);
	map->SetName(L"Controller setup test");
	const uint32 controller = map->AddController(kATInputControllerType_Joystick, 0);
	map->AddMapping(kATInputCode_JoyButton0, controller, kATInputTrigger_Up);
	inputManager.AddInputMap(map);
	inputManager.ActivateInputMap(map, true);
	mapOut = map;
}

ATMacJoystickSetupHostServices MakeHost(vdfunction<void(const ATJoystickTransforms&)> accepted = {}) {
	ATMacJoystickSetupHostServices host;
	host.mpRunMachineAction = [](const vdfunction<void()>& action) { action(); };
	host.mpTransformsAccepted = std::move(accepted);
	return host;
}
}

bool ATTestAltirraJoystickSetupPreviewCancel(ATPortableTestContext& context) {
	ConfigureApplication();
	ATSimulatorTest::Machine machine;
	ATInputManager *inputManager = machine.sim->GetInputManager();
	inputManager->RemoveAllInputMaps();
	ATInputMap *map = nullptr;
	AddGuestJoystickMap(*inputManager, map);
	machine.sim->GetPIA().WriteByte(2, 4);

	auto source = std::make_unique<TestJoystickSource>();
	TestJoystickSource *sourcePtr = source.get();
	sourcePtr->mDevices.push_back(MakeDevice(1, L"Test Pad", 32768, 1, 0));
	std::unique_ptr<IATJoystickManager> manager(ATCreateJoystickManagerWithSource(std::move(source)));
	AT_PORTABLE_TEST_ASSERT(context, manager->Init(nullptr, inputManager));
	AT_PORTABLE_TEST_ASSERT(context, manager->Poll() == IATJoystickManager::kPollResult_OK);
	AT_PORTABLE_TEST_ASSERT(context, (machine.sim->GetPIA().ReadByte(0) & 1) == 0);

	vdrefptr<ATMacJoystickSetupUI> panel = ATCreateMacJoystickSetupUI();
	panel->Attach(*manager, *inputManager, MakeHost());
	panel->Show();
	AT_PORTABLE_TEST_ASSERT(context, sourcePtr->mbInitialized);
	NSWindow *window = FindWindow();
	AT_PORTABLE_TEST_ASSERT(context, window && panel->IsVisible());
	AT_PORTABLE_TEST_ASSERT(context, manager->Poll() == IATJoystickManager::kPollResult_NoControllers);
	AT_PORTABLE_TEST_ASSERT(context, (machine.sim->GetPIA().ReadByte(0) & 1) != 0);
	NSTextField *rawX = (NSTextField *)FindView(window.contentView, @"altirra.joystick.raw.0");
	AT_PORTABLE_TEST_ASSERT(context, rawX && [rawX.stringValue isEqualToString:@" +32768"]);
	NSTextField *deadX = (NSTextField *)FindView(window.contentView, @"altirra.joystick.dead.0");
	AT_PORTABLE_TEST_ASSERT(context, deadX && [deadX.stringValue isEqualToString:@" +26986"]);
	NSTextField *buttons = (NSTextField *)FindView(window.contentView, @"altirra.joystick.buttons");
	NSTextField *pov = (NSTextField *)FindView(window.contentView, @"altirra.joystick.pov");
	AT_PORTABLE_TEST_ASSERT(context, buttons && [buttons.stringValue isEqualToString:@"Buttons: 0x00000001"]);
	AT_PORTABLE_TEST_ASSERT(context, pov && [pov.stringValue isEqualToString:@"POV: 0x1"]);
	AT_PORTABLE_TEST_ASSERT(context, ChangeSlider(context, window, @"altirra.joystick.stickAnalogDeadZone", 50));
	AT_PORTABLE_TEST_ASSERT(context, manager->GetTransforms().mStickAnalogDeadZone == 16384);
	AT_PORTABLE_TEST_ASSERT(context, ChangeSlider(context, window, @"altirra.joystick.triggerDigitalDeadZone", 20));
	AT_PORTABLE_TEST_ASSERT(context, manager->GetTransforms().mTriggerDigitalDeadZone == 2621);
	AT_PORTABLE_TEST_ASSERT(context, Click(context, window, @"altirra.joystick.cancel"));
	AT_PORTABLE_TEST_ASSERT(context, !panel->IsVisible());
	AT_PORTABLE_TEST_ASSERT(context, manager->GetTransforms().mStickAnalogDeadZone == ATJoystickGetDefaultTransforms().mStickAnalogDeadZone);
	AT_PORTABLE_TEST_ASSERT(context, manager->Poll() == IATJoystickManager::kPollResult_OK);
	AT_PORTABLE_TEST_ASSERT(context, (machine.sim->GetPIA().ReadByte(0) & 1) == 0);
	panel->Detach();
	{
		vdrefptr<ATMacJoystickSetupUI> abandonedPanel = ATCreateMacJoystickSetupUI();
		abandonedPanel->Attach(*manager, *inputManager, MakeHost());
		abandonedPanel->Show();
		NSWindow *abandonedWindow = FindWindow();
		AT_PORTABLE_TEST_ASSERT(context, abandonedWindow && abandonedPanel->IsVisible());
		AT_PORTABLE_TEST_ASSERT(context, ChangeSlider(context, abandonedWindow, @"altirra.joystick.triggerDigitalDeadZone", 40));
	} // Last-reference destruction while the session is open must restore and close safely.
	AT_PORTABLE_TEST_ASSERT(context, manager->GetTransforms().mTriggerDigitalDeadZone == ATJoystickGetDefaultTransforms().mTriggerDigitalDeadZone);
	AT_PORTABLE_TEST_ASSERT(context, manager->Poll() != IATJoystickManager::kPollResult_NoControllers);
	manager->Shutdown();
	AT_PORTABLE_TEST_ASSERT(context, !sourcePtr->mbInitialized);
	inputManager->RemoveInputMap(map);
	return true;
}

bool ATTestAltirraJoystickSetupAcceptDefaultsAndRange(ATPortableTestContext& context) {
	ConfigureApplication();
	ATSimulatorTest::Machine machine;
	ATInputManager *inputManager = machine.sim->GetInputManager();
	auto source = std::make_unique<TestJoystickSource>();
	TestJoystickSource *sourcePtr = source.get();
	sourcePtr->mDevices.push_back(MakeDevice(2, L"Range Pad", 12000, 0));
	std::unique_ptr<IATJoystickManager> manager(ATCreateJoystickManagerWithSource(std::move(source)));
	AT_PORTABLE_TEST_ASSERT(context, manager->Init(nullptr, inputManager));
	ATJoystickTransforms accepted {};
	bool acceptedCalled = false;
	vdrefptr<ATMacJoystickSetupUI> panel = ATCreateMacJoystickSetupUI();
	panel->Attach(*manager, *inputManager, MakeHost([&](const ATJoystickTransforms& value) { accepted = value; acceptedCalled = true; }));
	panel->Show();
	NSWindow *window = FindWindow();
	AT_PORTABLE_TEST_ASSERT(context, window != nil);
	AT_PORTABLE_TEST_ASSERT(context, ChangeSlider(context, window, @"altirra.joystick.stickAnalogDeadZone", 25));
	AT_PORTABLE_TEST_ASSERT(context, manager->GetTransforms().mStickAnalogDeadZone == 4096);
	AT_PORTABLE_TEST_ASSERT(context, ChangeSlider(context, window, @"altirra.joystick.stickDigitalDeadZone", 35));
	AT_PORTABLE_TEST_ASSERT(context, manager->GetTransforms().mStickDigitalDeadZone == 8028);
	AT_PORTABLE_TEST_ASSERT(context, ChangeSlider(context, window, @"altirra.joystick.triggerAnalogDeadZone", 45));
	AT_PORTABLE_TEST_ASSERT(context, manager->GetTransforms().mTriggerAnalogDeadZone == 13271);
	AT_PORTABLE_TEST_ASSERT(context, ChangeSlider(context, window, @"altirra.joystick.triggerDigitalDeadZone", 55));
	AT_PORTABLE_TEST_ASSERT(context, manager->GetTransforms().mTriggerDigitalDeadZone == 19825);
	AT_PORTABLE_TEST_ASSERT(context, ChangeSlider(context, window, @"altirra.joystick.stickAnalogPower", -5));
	AT_PORTABLE_TEST_ASSERT(context, std::abs(manager->GetTransforms().mStickAnalogPower - 0.5f) < 0.001f);
	AT_PORTABLE_TEST_ASSERT(context, ChangeSlider(context, window, @"altirra.joystick.triggerAnalogPower", 5));
	AT_PORTABLE_TEST_ASSERT(context, std::abs(manager->GetTransforms().mTriggerAnalogPower - 2.0f) < 0.001f);
	AT_PORTABLE_TEST_ASSERT(context, Click(context, window, @"altirra.joystick.defaults"));
	const ATJoystickTransforms defaults = ATJoystickGetDefaultTransforms();
	const ATJoystickTransforms reset = manager->GetTransforms();
	AT_PORTABLE_TEST_ASSERT(context, reset.mStickAnalogDeadZone == defaults.mStickAnalogDeadZone);
	AT_PORTABLE_TEST_ASSERT(context, reset.mStickDigitalDeadZone == defaults.mStickDigitalDeadZone);
	AT_PORTABLE_TEST_ASSERT(context, reset.mTriggerAnalogDeadZone == defaults.mTriggerAnalogDeadZone);
	AT_PORTABLE_TEST_ASSERT(context, reset.mTriggerDigitalDeadZone == defaults.mTriggerDigitalDeadZone);
	AT_PORTABLE_TEST_ASSERT(context, reset.mStickAnalogPower == defaults.mStickAnalogPower && reset.mTriggerAnalogPower == defaults.mTriggerAnalogPower);
	AT_PORTABLE_TEST_ASSERT(context, ChangeSlider(context, window, @"altirra.joystick.stickDigitalDeadZone", 30));
	const sint32 expectedDigital = VDRoundToInt32(0.3f * 0.3f * 65536.0f);
	AT_PORTABLE_TEST_ASSERT(context, manager->GetTransforms().mStickDigitalDeadZone == expectedDigital);
	AT_PORTABLE_TEST_ASSERT(context, Click(context, window, @"altirra.joystick.accept"));
	AT_PORTABLE_TEST_ASSERT(context, acceptedCalled && !panel->IsVisible());
	AT_PORTABLE_TEST_ASSERT(context, accepted.mStickDigitalDeadZone == expectedDigital);
	panel->Detach();
	manager->Shutdown();
	AT_PORTABLE_TEST_ASSERT(context, !sourcePtr->mbInitialized);
	return true;
}

bool ATTestAltirraJoystickSetupChooserAndLifecycle(ATPortableTestContext& context) {
	ConfigureApplication();
	ATSimulatorTest::Machine machine;
	ATInputManager *inputManager = machine.sim->GetInputManager();
	auto source = std::make_unique<TestJoystickSource>();
	TestJoystickSource *sourcePtr = source.get();
	sourcePtr->mDevices.push_back(MakeDevice(3, L"First Pad", 24000, 0));
	sourcePtr->mDevices.push_back(MakeDevice(4, L"Second Pad", 12000, 0));
	std::unique_ptr<IATJoystickManager> manager(ATCreateJoystickManagerWithSource(std::move(source)));
	AT_PORTABLE_TEST_ASSERT(context, manager->Init(nullptr, inputManager));
	vdrefptr<ATMacJoystickSetupUI> panel = ATCreateMacJoystickSetupUI();
	bool releasedInCallback = false;
	panel->Attach(*manager, *inputManager, MakeHost([&](const ATJoystickTransforms&) { panel = nullptr; releasedInCallback = true; }));
	panel->Show();
	NSWindow *window = FindWindow();
	AT_PORTABLE_TEST_ASSERT(context, window != nil);
	AT_PORTABLE_TEST_ASSERT(context, ChangeSlider(context, window, @"altirra.joystick.stickAnalogDeadZone", 20));
	[window performClose:nil];
	AT_PORTABLE_TEST_ASSERT(context, !panel->IsVisible());
	AT_PORTABLE_TEST_ASSERT(context, manager->GetTransforms().mStickAnalogDeadZone == ATJoystickGetDefaultTransforms().mStickAnalogDeadZone);
	panel->Show();
	AT_PORTABLE_TEST_ASSERT(context, panel->IsVisible() && FindWindow() == window);
	NSPopUpButton *popup = (NSPopUpButton *)FindView(window.contentView, @"altirra.joystick.controller");
	AT_PORTABLE_TEST_ASSERT(context, popup && popup.numberOfItems == 2);
	AT_PORTABLE_TEST_ASSERT(context, [[popup itemAtIndex:0].title isEqualToString:@"First Pad"]);
	AT_PORTABLE_TEST_ASSERT(context, [[popup itemAtIndex:1].title isEqualToString:@"Second Pad"]);
	NSWindow *originalWindow = window;
	[popup selectItemAtIndex:0]; [popup sendAction:popup.action to:popup.target];
	NSTextField *rawX = (NSTextField *)FindView(window.contentView, @"altirra.joystick.raw.0");
	AT_PORTABLE_TEST_ASSERT(context, rawX && [rawX.stringValue isEqualToString:@" +24000"]);
	[popup selectItemAtIndex:1]; [popup sendAction:popup.action to:popup.target];
	AT_PORTABLE_TEST_ASSERT(context, rawX && [rawX.stringValue isEqualToString:@" +12000"]);
	[[NSRunLoop mainRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:0.03]];
	AT_PORTABLE_TEST_ASSERT(context, rawX && [rawX.stringValue isEqualToString:@" +12000"]);
	AT_PORTABLE_TEST_ASSERT(context, panel->IsVisible() && FindWindow() == originalWindow);
	AT_PORTABLE_TEST_ASSERT(context, Click(context, window, @"altirra.joystick.accept"));
	AT_PORTABLE_TEST_ASSERT(context, releasedInCallback && !panel);
	AT_PORTABLE_TEST_ASSERT(context, manager->Poll() != IATJoystickManager::kPollResult_NoControllers);
	manager->Shutdown();
	AT_PORTABLE_TEST_ASSERT(context, !sourcePtr->mbInitialized);
	return true;
}
