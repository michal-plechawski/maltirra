#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <devicemanager.h>
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <cmath>
#include <cstring>

namespace {
struct Happy810Fixture {
	vdrefptr<ATMacApplication> app = ATCreateMacApplication();
	Happy810Fixture() {
		[NSApplication sharedApplication];
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible = false;
		options.runTimer = false;
		options.persistPreferences = false;
		options.muted = true;
		options.allowFilePanels = false;
		app->Create(options);
	}
	~Happy810Fixture() { if (app) app->Destroy(); }
	ATDeviceManager& Manager() { return *app->GetSimulator().GetDeviceManager(); }
};

NSView *FindTaggedView(NSView *view, NSString *tag) {
	if ([view.identifier isEqualToString:tag])
		return view;
	for (NSView *child in view.subviews) {
		if (NSView *found = FindTaggedView(child, tag))
			return found;
	}
	return nil;
}

NSButton *FindButtonWithTitle(NSView *view, NSString *title) {
	if ([view isKindOfClass:NSButton.class] && [((NSButton *)view).title isEqualToString:title])
		return (NSButton *)view;
	for (NSView *child in view.subviews) {
		if (NSButton *found = FindButtonWithTitle(child, title))
			return found;
	}
	return nil;
}

void AddHappy810ModalTimer(NSTimer *timer) {
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSModalPanelRunLoopMode];
}

bool RunHappy810Configurer(ATDeviceManager& manager, ATPropertySet& props, id target, SEL selector) {
	const ATDeviceConfigureFn configure = manager.GetDeviceConfigureFn("diskdrivehappy810");
	if (!configure)
		return false;
	NSTimer *timer = [NSTimer timerWithTimeInterval:0.01 target:target selector:selector userInfo:nil repeats:YES];
	AddHappy810ModalTimer(timer);
	const bool result = configure(nullptr, props);
	[timer invalidate];
	return result;
}
}

@interface ATHappy810ConfigAutomation : NSObject {
@public
	NSInteger mTargetDrive;
	sint32 mTargetRate;
	BOOL mSetAutospeed;
	BOOL mCancel;
	BOOL mOpened;
	BOOL mTimedOut;
	BOOL mInitialAuto;
	BOOL mInitialSliderEnabled;
	BOOL mInitialDisplayEnabled;
	BOOL mDisplayEnabledAfterToggle;
	NSInteger mInitialDrive;
	sint32 mInitialRate;
	NSString *mInitialDisplay;
	NSInteger mTicks;
}
-(void)run:(NSTimer *)timer;
-(void)dealloc;
@end

@implementation ATHappy810ConfigAutomation
-(void)run:(NSTimer *)timer {
	++mTicks;
	NSWindow *window = NSApp.modalWindow;
	if (!window) {
		if (mTicks > 400) {
			mTimedOut = YES;
			[timer invalidate];
		}
		return;
	}

	NSView *root = window.contentView;
	NSPopUpButton *drive = (NSPopUpButton *)FindTaggedView(root, @"id");
	NSButton *autoSpeed = (NSButton *)FindTaggedView(root, @"autospeed");
	NSSlider *rate = (NSSlider *)FindTaggedView(root, @"autospeedrate");
	NSTextField *display = (NSTextField *)FindTaggedView(root, @"autospeedrate.value");
	if (![drive isKindOfClass:NSPopUpButton.class] || ![autoSpeed isKindOfClass:NSButton.class] ||
		![rate isKindOfClass:NSSlider.class] || ![display isKindOfClass:NSTextField.class]) {
		if (mTicks > 400) {
			mTimedOut = YES;
			if (NSButton *cancel = FindButtonWithTitle(root, @"Cancel"))
				[cancel performClick:nil];
			else
				[NSApp stopModalWithCode:NSModalResponseCancel];
			[timer invalidate];
		}
		return;
	}

	mOpened = YES;
	mInitialAuto = autoSpeed.state == NSControlStateValueOn;
	mInitialSliderEnabled = rate.enabled;
	mInitialDisplayEnabled = display.enabled;
	mInitialDrive = drive.indexOfSelectedItem;
	mInitialRate = (sint32)llround(rate.doubleValue);
	[mInitialDisplay release];
	mInitialDisplay = [display.stringValue copy];

	[drive selectItemAtIndex:mTargetDrive];
	[NSApp sendAction:drive.action to:drive.target from:drive];
	autoSpeed.state = mSetAutospeed ? NSControlStateValueOn : NSControlStateValueOff;
	[NSApp sendAction:autoSpeed.action to:autoSpeed.target from:autoSpeed];
	mDisplayEnabledAfterToggle = display.enabled;
	rate.doubleValue = mTargetRate;
	[NSApp sendAction:rate.action to:rate.target from:rate];

	NSButton *button = FindButtonWithTitle(root, mCancel ? @"Cancel" : @"OK");
	if (button) {
		[timer invalidate];
		[button performClick:nil];
	}
}
-(void)dealloc {
	[mInitialDisplay release];
	[super dealloc];
}
@end

bool ATTestAltirraHappy810MacRateAndSettings(ATPortableTestContext& context) {
	@autoreleasepool {
		Happy810Fixture fixture;
		ATPropertySet properties;
		properties.SetUint32("id", 1);
		properties.SetBool("autospeed", false);
		properties.SetFloat("autospeedrate", 266.9f);
		properties.SetBool("slow", true);
		ATHappy810ConfigAutomation *automation = [[ATHappy810ConfigAutomation alloc] init];
		automation->mTargetDrive = 2;
		automation->mTargetRate = 344;
		automation->mSetAutospeed = YES;
		const bool accepted = RunHappy810Configurer(fixture.Manager(), properties, automation, @selector(run:));
		AT_PORTABLE_TEST_ASSERT(context, accepted && automation->mOpened && !automation->mTimedOut);
		AT_PORTABLE_TEST_ASSERT(context, automation->mInitialDrive == 1 && automation->mInitialRate == 266);
		AT_PORTABLE_TEST_ASSERT(context, automation->mInitialDisplay && [automation->mInitialDisplay isEqualToString:@"266 RPM"]);
		AT_PORTABLE_TEST_ASSERT(context, !automation->mInitialAuto && automation->mInitialSliderEnabled && !automation->mInitialDisplayEnabled);
		AT_PORTABLE_TEST_ASSERT(context, automation->mDisplayEnabledAfterToggle);
		AT_PORTABLE_TEST_ASSERT(context, properties.GetUint32("id") == 2 && properties.GetBool("autospeed"));
		AT_PORTABLE_TEST_ASSERT(context, properties.GetFloat("autospeedrate") == 344.0f);
		AT_PORTABLE_TEST_ASSERT(context, properties.GetBool("slow"));
		auto device = fixture.app->GetDevicesUI().AddDevice("diskdrivehappy810", properties);
		AT_PORTABLE_TEST_ASSERT(context, device);
		ATPropertySet actual;
		device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context, actual.GetUint32("id") == 2 && actual.GetBool("autospeed"));
		AT_PORTABLE_TEST_ASSERT(context, actual.GetFloat("autospeedrate") == 344.0f && actual.GetBool("slow"));
		[automation release];
	}
	return true;
}

bool ATTestAltirraHappy810MacInactiveRateAndCancel(ATPortableTestContext& context) {
	@autoreleasepool {
		Happy810Fixture fixture;
		ATPropertySet inactive;
		inactive.SetUint32("id", 0);
		inactive.SetFloat("autospeedrate", 324.75f);
		inactive.SetBool("slow", true);
		inactive.SetString("unrelated", L"preserved");
		ATHappy810ConfigAutomation *automation = [[ATHappy810ConfigAutomation alloc] init];
		automation->mTargetDrive = 0;
		automation->mTargetRate = 333;
		automation->mSetAutospeed = NO;
		const bool accepted = RunHappy810Configurer(fixture.Manager(), inactive, automation, @selector(run:));
		AT_PORTABLE_TEST_ASSERT(context, accepted && automation->mOpened && !automation->mTimedOut);
		AT_PORTABLE_TEST_ASSERT(context, !automation->mInitialAuto && automation->mInitialSliderEnabled && !automation->mInitialDisplayEnabled);
		AT_PORTABLE_TEST_ASSERT(context, !automation->mDisplayEnabledAfterToggle);
		AT_PORTABLE_TEST_ASSERT(context, inactive.GetFloat("autospeedrate") == 333.0f);
		AT_PORTABLE_TEST_ASSERT(context, !inactive.GetBool("autospeed", false) && inactive.GetBool("slow"));
		AT_PORTABLE_TEST_ASSERT(context, !wcscmp(inactive.GetString("unrelated"), L"preserved"));
		auto device = fixture.app->GetDevicesUI().AddDevice("diskdrivehappy810", inactive);
		AT_PORTABLE_TEST_ASSERT(context, device);
		ATPropertySet actual;
		device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context, !actual.GetBool("autospeed") && actual.GetFloat("autospeedrate") == 333.0f);
		[automation release];

		ATPropertySet cancelled;
		cancelled.SetUint32("id", 3);
		cancelled.SetBool("autospeed", true);
		cancelled.SetFloat("autospeedrate", 275.0f);
		cancelled.SetString("unrelated", L"unchanged");
		automation = [[ATHappy810ConfigAutomation alloc] init];
		automation->mTargetDrive = 1;
		automation->mTargetRate = 211;
		automation->mSetAutospeed = NO;
		automation->mCancel = YES;
		const bool cancelledResult = RunHappy810Configurer(fixture.Manager(), cancelled, automation, @selector(run:));
		AT_PORTABLE_TEST_ASSERT(context, !cancelledResult && automation->mOpened && !automation->mTimedOut);
		AT_PORTABLE_TEST_ASSERT(context, cancelled.GetUint32("id") == 3 && cancelled.GetBool("autospeed"));
		AT_PORTABLE_TEST_ASSERT(context, cancelled.GetFloat("autospeedrate") == 275.0f);
		AT_PORTABLE_TEST_ASSERT(context, !wcscmp(cancelled.GetString("unrelated"), L"unchanged"));
		[automation release];
	}
	return true;
}
