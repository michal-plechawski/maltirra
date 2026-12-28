// Native AppKit controller setup panel with live, production joystick samples.
#import <AppKit/AppKit.h>
#include <joysticksetup_macos.h>
#include <joysticktransform.h>
#include <inputmanager.h>
#include <vd2/system/Error.h>
#include <vd2/system/strutil.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

class ATMacJoystickSetupImpl;
@interface ATMacJoystickSetupActions : NSObject<NSWindowDelegate> { @public ATMacJoystickSetupImpl *owner; }
-(void)controlChanged:(id)sender;
-(void)selectDevice:(id)sender;
-(void)defaults:(id)sender;
-(void)accept:(id)sender;
-(void)cancel:(id)sender;
-(void)tick:(id)sender;
@end

namespace {
struct NSObjectPin {
	explicit NSObjectPin(id object) : mpObject([object retain]) {}
	~NSObjectPin() { [mpObject release]; }
	id mpObject;
};

NSString *WideString(const wchar_t *text) {
	if (!text) return @"";
	const VDStringA utf8 = VDTextWToU8(text, -1);
	return [NSString stringWithUTF8String:utf8.c_str()] ?: @"";
}

NSTextField *MakeLabel(NSView *parent, NSRect frame, NSString *text, NSString *identifier = nil) {
	NSTextField *label = [NSTextField labelWithString:text ?: @""];
	label.frame = frame;
	label.identifier = identifier;
	label.font = [NSFont systemFontOfSize:12];
	[parent addSubview:label];
	return label;
}

NSSlider *MakeSlider(NSView *parent, NSRect frame, NSString *identifier, NSInteger minimum, NSInteger maximum) {
	NSSlider *slider = [[[NSSlider alloc] initWithFrame:frame] autorelease];
	slider.minValue = minimum;
	slider.maxValue = maximum;
	slider.numberOfTickMarks = maximum - minimum + 1;
	slider.allowsTickMarkValuesOnly = YES;
	slider.identifier = identifier;
	[parent addSubview:slider];
	return slider;
}

NSButton *MakeButton(NSView *parent, NSRect frame, NSString *title, NSString *identifier, id target, SEL action) {
	NSButton *button = [NSButton buttonWithTitle:title target:target action:action];
	button.frame = frame;
	button.identifier = identifier;
	[parent addSubview:button];
	return button;
}

struct SetupDeviceItem {
	int mUnit = -1;
	VDStringW mName;
};

enum class TransformControl : unsigned {
	StickAnalogDeadZone,
	StickDigitalDeadZone,
	TriggerAnalogDeadZone,
	TriggerDigitalDeadZone,
	StickAnalogPower,
	TriggerAnalogPower,
	Count
};

const wchar_t *const kAxisNames[6] = {
	L"Left stick X", L"Left stick Y", L"Left trigger",
	L"Right stick X", L"Right stick Y", L"Right trigger"
};

const char *const kControlNames[] = {
	"stickAnalogDeadZone", "stickDigitalDeadZone", "triggerAnalogDeadZone",
	"triggerDigitalDeadZone", "stickAnalogPower", "triggerAnalogPower"
};

constexpr float kPowerExponentScale = 0.13862943611198906188344642429164f;
}

class ATMacJoystickSetupImpl final : public vdrefcounted<ATMacJoystickSetupUI> {
public:
	~ATMacJoystickSetupImpl() override { Detach(); }

	void Attach(IATJoystickManager& joystickManager, ATInputManager& inputManager,
		const ATMacJoystickSetupHostServices& host) override {
		if (mpJoystickManager) throw MyError("The controller setup panel is already attached.");
		if (!host.mpRunMachineAction) throw MyError("The controller setup panel requires machine action services.");
		mpJoystickManager = &joystickManager;
		mpInputManager = &inputManager;
		mHost = host;
	}

	void Show() override {
		if (!mpJoystickManager || !mpInputManager) return;
		EnsureWindow();
		if (mbSessionActive) {
			[mWindow makeKeyAndOrderFront:nil];
			[NSApp activateIgnoringOtherApps:YES];
			return;
		}

		Dispatch([this] {
			mSavedTransforms = mpJoystickManager->GetTransforms();
			mCurrentTransforms = mSavedTransforms;
			mpJoystickManager->SetCaptureMode(true);
		});
		mbSessionActive = true;
		mLastUnit = -1;
		UpdateControlsFromTransforms();
		RefreshState();
		[mWindow makeKeyAndOrderFront:nil];
		[NSApp activateIgnoringOtherApps:YES];
	}

	void Detach() override {
		if (mbSessionActive) CloseSession(false);
		if (mTimer) { [mTimer invalidate]; [mTimer release]; mTimer = nil; }
		if (mActions) mActions->owner = nullptr;
		mWindow.delegate = nil;
		[mWindow orderOut:nil];
		[mWindow close];
		[mWindow release]; mWindow = nil;
		[mActions release]; mActions = nil;
		mControllerPopup = nil;
		for (auto& slider : mSliders) slider = nil;
		for (auto& value : mSliderValues) value = nil;
		for (auto& field : mRawAxes) field = nil;
		for (auto& field : mDeadAxes) field = nil;
		mButtonState = nil; mDirectionState = nil; mPOVState = nil;
		mpJoystickManager = nullptr;
		mpInputManager = nullptr;
		mHost = {};
	}

	bool IsVisible() const override { return mWindow && mWindow.visible; }

	void ControlChanged(id sender) {
		if (!mbSessionActive) return;
		const TransformControl control = (TransformControl)[sender tag];
		const NSInteger value = [(NSSlider *)sender integerValue];
		switch (control) {
			case TransformControl::StickAnalogDeadZone: mCurrentTransforms.mStickAnalogDeadZone = DeadZoneFromSlider(value); break;
			case TransformControl::StickDigitalDeadZone: mCurrentTransforms.mStickDigitalDeadZone = DeadZoneFromSlider(value); break;
			case TransformControl::TriggerAnalogDeadZone: mCurrentTransforms.mTriggerAnalogDeadZone = DeadZoneFromSlider(value); break;
			case TransformControl::TriggerDigitalDeadZone: mCurrentTransforms.mTriggerDigitalDeadZone = DeadZoneFromSlider(value); break;
			case TransformControl::StickAnalogPower: mCurrentTransforms.mStickAnalogPower = PowerFromSlider(value); break;
			case TransformControl::TriggerAnalogPower: mCurrentTransforms.mTriggerAnalogPower = PowerFromSlider(value); break;
			default: return;
		}
		Dispatch([this] { mpJoystickManager->SetTransforms(mCurrentTransforms); });
		UpdateValueLabel(control, value);
		RefreshState();
	}

	void SelectDevice(id sender) {
		NSMenuItem *item = ((NSPopUpButton *)sender).selectedItem;
		mLastUnit = item ? ((NSNumber *)item.representedObject).intValue : -1;
		RefreshState();
	}

	void Defaults() {
		if (!mbSessionActive) return;
		mCurrentTransforms = ATJoystickGetDefaultTransforms();
		UpdateControlsFromTransforms();
		Dispatch([this] { mpJoystickManager->SetTransforms(mCurrentTransforms); });
		RefreshState();
	}

	void CloseSession(bool accept) {
		if (!mbSessionActive) return;
		mbSessionActive = false;
		const ATJoystickTransforms accepted = mCurrentTransforms;
		const auto acceptedFn = accept ? mHost.mpTransformsAccepted : vdfunction<void(const ATJoystickTransforms&)>();
		IATJoystickManager *const manager = mpJoystickManager;
		const ATJoystickTransforms saved = mSavedTransforms;
		const auto run = mHost.mpRunMachineAction;
		if (manager && run) {
			run([manager, accept, saved] {
				if (!accept) manager->SetTransforms(saved);
				manager->SetCaptureMode(false);
			});
		}
		if (acceptedFn) acceptedFn(accepted);
		if (mWindow) [mWindow orderOut:nil];
	}

	void RefreshState() {
		if (!mbSessionActive || !mpJoystickManager || !mpInputManager) return;
		std::vector<SetupDeviceItem> devices;
		ATJoystickState selected {};
		bool hasSelected = false;
		int selectedUnit = mLastUnit;
		Dispatch([this, &devices, &selected, &hasSelected, &selectedUnit] {
			uint32 count = 0;
			const ATJoystickState *states = mpJoystickManager->PollForCapture(count);
			devices.reserve(count);
			for (uint32 i = 0; i < count; ++i) {
				SetupDeviceItem item;
				item.mUnit = (int)states[i].mUnit;
				const wchar_t *name = mpInputManager->GetInputUnitName(item.mUnit);
				item.mName = name ? name : L"Controller";
				devices.push_back(item);
			}
			bool selectionFound = false;
			for (uint32 i = 0; i < count; ++i) {
				if ((int)states[i].mUnit == selectedUnit) {
					selected = states[i];
					hasSelected = selectionFound = true;
					break;
				}
			}
			if (!selectionFound) selectedUnit = -1;
			if (!selectionFound && count) {
				selectedUnit = -1;
				for (uint32 i = 0; i < count; ++i) {
					const ATJoystickState& state = states[i];
					if (std::max(std::abs(state.mAxisVals[0]), std::abs(state.mAxisVals[1])) > 0x4000) {
						selected = state;
						selectedUnit = (int)state.mUnit;
						hasSelected = true;
						break;
					}
				}
				if (!hasSelected) {
					selected = states[0];
					selectedUnit = (int)states[0].mUnit;
					hasSelected = true;
				}
			}
		});
		mLastUnit = selectedUnit;
		UpdateDevicePopup(devices, selectedUnit);
		if (!hasSelected) selected = {};
		for (unsigned i = 0; i < 6; ++i) {
			mRawAxes[i].stringValue = [NSString stringWithFormat:@"%+7d", selected.mAxisVals[i]];
			mDeadAxes[i].stringValue = [NSString stringWithFormat:@"%+7d", selected.mDeadifiedAxisVals[i]];
		}
		mButtonState.stringValue = [NSString stringWithFormat:@"Buttons: 0x%08X", selected.mButtons];
		mDirectionState.stringValue = [NSString stringWithFormat:@"Direction buttons: 0x%04X", selected.mAxisButtons & 0x0FFF];
		mPOVState.stringValue = [NSString stringWithFormat:@"POV: 0x%X", (selected.mAxisButtons >> 12) & 15];
	}

	void Tick() { RefreshState(); }

private:
	static sint32 DeadZoneFromSlider(NSInteger value) {
		const float v = (float)value / 100.0f;
		return VDRoundToInt32(v * v * 65536.0f);
	}
	static NSInteger DeadZoneToSlider(sint32 value) {
		return std::clamp(VDRoundToInt32(sqrtf((float)value / 65536.0f) * 100.0f), 0, 100);
	}
	static float PowerFromSlider(NSInteger value) { return expf((float)value * kPowerExponentScale); }
	static NSInteger PowerToSlider(float value) {
		if (!(value > 0.0f) || !std::isfinite(value)) value = 1.0f;
		return std::clamp(VDRoundToInt32(logf(value) / kPowerExponentScale), -10, 10);
	}

	void Dispatch(const vdfunction<void()>& action) {
		if (!mpJoystickManager || !mHost.mpRunMachineAction) return;
		vdrefptr<ATMacJoystickSetupImpl> pin(this);
		const auto run = mHost.mpRunMachineAction;
		vdfunction<void()> guarded = [pin, action] { if (pin->mpJoystickManager) action(); };
		run(guarded);
	}

	void EnsureWindow() {
		if (mWindow) return;
		mActions = [[ATMacJoystickSetupActions alloc] init];
		mActions->owner = this;
		mWindow = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 760, 650)
			styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable
			backing:NSBackingStoreBuffered defer:NO];
		mWindow.releasedWhenClosed = NO;
		mWindow.title = @"Controller Setup";
		mWindow.identifier = @"altirra.joystick.setup";
		mWindow.delegate = mActions;
		mWindow.minSize = NSMakeSize(700, 600);
		NSView *root = mWindow.contentView;
		mControllerPopup = [[[NSPopUpButton alloc] initWithFrame:NSMakeRect(170, 590, 420, 26) pullsDown:NO] autorelease];
		mControllerPopup.identifier = @"altirra.joystick.controller";
		mControllerPopup.target = mActions; mControllerPopup.action = @selector(selectDevice:);
		[root addSubview:mControllerPopup];
		MakeLabel(root, NSMakeRect(24, 592, 138, 22), @"Controller:");

		MakeLabel(root, NSMakeRect(28, 554, 190, 20), @"Axis");
		MakeLabel(root, NSMakeRect(225, 554, 160, 20), @"Raw value");
		MakeLabel(root, NSMakeRect(415, 554, 190, 20), @"Dead-zoned value");
		for (unsigned i = 0; i < 6; ++i) {
			const CGFloat y = 520.0 - 31.0 * i;
			MakeLabel(root, NSMakeRect(28, y, 184, 22), WideString(kAxisNames[i]));
			mRawAxes[i] = MakeLabel(root, NSMakeRect(225, y, 150, 22), @"+0", [NSString stringWithFormat:@"altirra.joystick.raw.%u", i]);
			mDeadAxes[i] = MakeLabel(root, NSMakeRect(415, y, 150, 22), @"+0", [NSString stringWithFormat:@"altirra.joystick.dead.%u", i]);
			mRawAxes[i].font = [NSFont monospacedDigitSystemFontOfSize:12 weight:NSFontWeightRegular];
			mDeadAxes[i].font = mRawAxes[i].font;
		}
		mButtonState = MakeLabel(root, NSMakeRect(28, 322, 310, 24), @"Buttons: 0x00000000", @"altirra.joystick.buttons");
		mDirectionState = MakeLabel(root, NSMakeRect(28, 296, 310, 24), @"Direction buttons: 0x0000", @"altirra.joystick.directionButtons");
		mPOVState = MakeLabel(root, NSMakeRect(28, 270, 310, 24), @"POV: 0x0", @"altirra.joystick.pov");

		MakeLabel(root, NSMakeRect(28, 236, 250, 22), @"Analog / digital dead zones");
		MakeLabel(root, NSMakeRect(405, 236, 250, 22), @"Analog response power");
		const wchar_t *const labels[] = {L"Stick analog", L"Stick digital", L"Trigger analog", L"Trigger digital", L"Stick", L"Trigger"};
		for (unsigned i = 0; i < (unsigned)TransformControl::Count; ++i) {
			const bool power = i >= (unsigned)TransformControl::StickAnalogPower;
			const CGFloat y = power ? 186.0 - 42.0 * (i - 4) : 204.0 - 40.0 * i;
			const CGFloat labelX = power ? 405 : 28;
			const CGFloat sliderX = power ? 465 : 142;
			const CGFloat sliderWidth = power ? 174 : 220;
			MakeLabel(root, NSMakeRect(labelX, y + 3, power ? 56 : 110, 22), WideString(labels[i]));
			NSString *identifier = [NSString stringWithFormat:@"altirra.joystick.%s", kControlNames[i]];
			NSSlider *slider = MakeSlider(root, NSMakeRect(sliderX, y, sliderWidth, 24), identifier, power ? -10 : 0, power ? 10 : 100);
			slider.tag = i; slider.target = mActions; slider.action = @selector(controlChanged:);
			mSliders[i] = slider;
			NSString *valueId = [identifier stringByAppendingString:@".value"];
			mSliderValues[i] = MakeLabel(root, NSMakeRect(power ? 646 : 370, y + 2, 48, 22), @"0", valueId);
			mSliderValues[i].alignment = NSTextAlignmentRight;
		}
		MakeButton(root, NSMakeRect(28, 28, 110, 32), @"Defaults", @"altirra.joystick.defaults", mActions, @selector(defaults:));
		MakeButton(root, NSMakeRect(490, 28, 100, 32), @"Cancel", @"altirra.joystick.cancel", mActions, @selector(cancel:));
		NSButton *ok = MakeButton(root, NSMakeRect(602, 28, 100, 32), @"OK", @"altirra.joystick.accept", mActions, @selector(accept:));
		ok.keyEquivalent = @"\r";
		mTimer = [[NSTimer timerWithTimeInterval:0.02 target:mActions selector:@selector(tick:) userInfo:nil repeats:YES] retain];
		[[NSRunLoop mainRunLoop] addTimer:mTimer forMode:NSRunLoopCommonModes];
		[[NSRunLoop mainRunLoop] addTimer:mTimer forMode:NSModalPanelRunLoopMode];
	}

	void UpdateControlsFromTransforms() {
		const sint32 values[] = {
			mCurrentTransforms.mStickAnalogDeadZone, mCurrentTransforms.mStickDigitalDeadZone,
			mCurrentTransforms.mTriggerAnalogDeadZone, mCurrentTransforms.mTriggerDigitalDeadZone,
			0, 0
		};
		const NSInteger sliderValues[] = {
			DeadZoneToSlider(values[0]), DeadZoneToSlider(values[1]), DeadZoneToSlider(values[2]), DeadZoneToSlider(values[3]),
			PowerToSlider(mCurrentTransforms.mStickAnalogPower), PowerToSlider(mCurrentTransforms.mTriggerAnalogPower)
		};
		for (unsigned i = 0; i < (unsigned)TransformControl::Count; ++i) {
			mSliders[i].integerValue = sliderValues[i];
			UpdateValueLabel((TransformControl)i, sliderValues[i]);
		}
	}

	void UpdateValueLabel(TransformControl control, NSInteger value) {
		NSString *text = @"";
		if ((unsigned)control < 4) {
			const sint32 dz = DeadZoneFromSlider(value);
			text = [NSString stringWithFormat:@"%u%%", VDRoundToInt32((float)dz * (100.0f / 65536.0f))];
		} else {
			text = [NSString stringWithFormat:@"%+ld", (long)value];
		}
		mSliderValues[(unsigned)control].stringValue = text;
	}

	void UpdateDevicePopup(const std::vector<SetupDeviceItem>& devices, int selectedUnit) {
		if (!mControllerPopup) return;
		bool same = (NSUInteger)devices.size() == mControllerPopup.numberOfItems;
		if (same) for (NSUInteger i = 0; i < devices.size(); ++i) {
			const SetupDeviceItem& item = devices[i];
			NSMenuItem *menuItem = [mControllerPopup itemAtIndex:i];
			if (((NSNumber *)menuItem.representedObject).intValue != item.mUnit ||
				![menuItem.title isEqualToString:WideString(item.mName.c_str())]) { same = false; break; }
		}
		if (!same) {
			[mControllerPopup removeAllItems];
			for (const auto& device : devices) {
				[mControllerPopup addItemWithTitle:WideString(device.mName.c_str())];
				NSMenuItem *item = mControllerPopup.lastItem;
				item.representedObject = @(device.mUnit);
			}
		}
		NSInteger index = -1;
		for (NSUInteger i = 0; i < devices.size(); ++i) if (devices[i].mUnit == selectedUnit) { index = (NSInteger)i; break; }
		if (index >= 0) [mControllerPopup selectItemAtIndex:index];
	}

	IATJoystickManager *mpJoystickManager = nullptr;
	ATInputManager *mpInputManager = nullptr;
	ATMacJoystickSetupHostServices mHost;
	ATJoystickTransforms mSavedTransforms {};
	ATJoystickTransforms mCurrentTransforms {};
	int mLastUnit = -1;
	bool mbSessionActive = false;
	NSWindow *mWindow = nil;
	ATMacJoystickSetupActions *mActions = nil;
	NSTimer *mTimer = nil;
	NSPopUpButton *mControllerPopup = nil;
	NSSlider *mSliders[(unsigned)TransformControl::Count] {};
	NSTextField *mSliderValues[(unsigned)TransformControl::Count] {};
	NSTextField *mRawAxes[6] {};
	NSTextField *mDeadAxes[6] {};
	NSTextField *mButtonState = nil;
	NSTextField *mDirectionState = nil;
	NSTextField *mPOVState = nil;
};

@implementation ATMacJoystickSetupActions
-(void)controlChanged:(id)sender { NSObjectPin actionPin(self); if (owner) { vdrefptr<ATMacJoystickSetupImpl> pin(owner); pin->ControlChanged(sender); } }
-(void)selectDevice:(id)sender { NSObjectPin actionPin(self); if (owner) { vdrefptr<ATMacJoystickSetupImpl> pin(owner); pin->SelectDevice(sender); } }
-(void)defaults:(id)sender { NSObjectPin actionPin(self); if (owner) { vdrefptr<ATMacJoystickSetupImpl> pin(owner); pin->Defaults(); } }
-(void)accept:(id)sender { NSObjectPin actionPin(self); if (owner) { vdrefptr<ATMacJoystickSetupImpl> pin(owner); pin->CloseSession(true); } }
-(void)cancel:(id)sender { NSObjectPin actionPin(self); if (owner) { vdrefptr<ATMacJoystickSetupImpl> pin(owner); pin->CloseSession(false); } }
-(void)tick:(id)sender { NSObjectPin actionPin(self); if (owner) { vdrefptr<ATMacJoystickSetupImpl> pin(owner); pin->Tick(); } }
-(BOOL)windowShouldClose:(NSWindow *)sender { NSObjectPin actionPin(self); if (owner) { vdrefptr<ATMacJoystickSetupImpl> pin(owner); pin->CloseSession(false); } return NO; }
@end

vdrefptr<ATMacJoystickSetupUI> ATCreateMacJoystickSetupUI() {
	return vdmakerefptr(new ATMacJoystickSetupImpl);
}
