#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <devicemanager.h>
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <cwchar>

namespace {
struct VeronicaFixture {
	vdrefptr<ATMacApplication> app = ATCreateMacApplication();
	VeronicaFixture() {
		[NSApplication sharedApplication];
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible = false;
		options.runTimer = false;
		options.persistPreferences = false;
		options.muted = true;
		options.allowFilePanels = false;
		app->Create(options);
	}
	~VeronicaFixture() { if (app) app->Destroy(); }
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

NSButton *FindButton(NSView *view, NSString *title) {
	if ([view isKindOfClass:NSButton.class] && [((NSButton *)view).title isEqualToString:title])
		return (NSButton *)view;
	for (NSView *child in view.subviews) {
		if (NSButton *found = FindButton(child, title))
			return found;
	}
	return nil;
}

void AddModalTimer(NSTimer *timer) {
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSModalPanelRunLoopMode];
}

bool RunConfigurer(ATDeviceManager& manager, ATPropertySet& properties, id target, SEL selector) {
	ATDeviceConfigureFn configure = manager.GetDeviceConfigureFn("veronica");
	if (!configure) return false;
	NSTimer *timer = [NSTimer timerWithTimeInterval:0.01 target:target selector:selector userInfo:nil repeats:YES];
	AddModalTimer(timer);
	const bool result = configure(nullptr, properties);
	[timer invalidate];
	return result;
}

bool HasVersion1(const ATPropertySet& properties, bool expected) {
	bool value = false;
	const bool found = properties.TryGetBool("version1", value);
	return expected ? found && value : !found;
}
}

@interface ATVeronicaConfigAutomation : NSObject {
@public
	NSInteger mSelectIndex;
	NSInteger mInitialIndex;
	NSInteger mPhase;
	NSInteger mTicks;
	BOOL mCancel;
	BOOL mOpened;
	BOOL mTimedOut;
	NSTimer *mTimer;
}
-(void)run:(NSTimer *)timer;
-(void)clickFinal:(id)sender;
@end

@implementation ATVeronicaConfigAutomation
-(void)clickFinal:(id)sender {
	[mTimer invalidate];
	NSButton *button = FindButton(NSApp.modalWindow.contentView, mCancel ? @"Cancel" : @"OK");
	if (button) [button performClick:nil];
}
-(void)run:(NSTimer *)timer {
	mTimer = timer;
	++mTicks;
	NSWindow *window = NSApp.modalWindow;
	NSPopUpButton *version = (NSPopUpButton *)FindTaggedView(window.contentView, @"version1");
	if ([version isKindOfClass:NSPopUpButton.class] && !mPhase) {
		mOpened = YES;
		mInitialIndex = version.indexOfSelectedItem;
		[version selectItemAtIndex:mSelectIndex];
		[NSApp sendAction:version.action to:version.target from:version];
		mPhase = 1;
		[self performSelector:@selector(clickFinal:) withObject:nil afterDelay:0.01 inModes:@[ NSRunLoopCommonModes, NSModalPanelRunLoopMode, NSDefaultRunLoopMode ]];
	}
	if (mTicks > 400) {
		mTimedOut = YES;
		if (window) {
			if (NSButton *cancel = FindButton(window.contentView, @"Cancel")) {
				[timer invalidate];
				[cancel performClick:nil];
			}
		} else [timer invalidate];
	}
}
@end

bool ATTestAltirraVeronicaMacVersionAndSettings(ATPortableTestContext& context) {
	@autoreleasepool {
		VeronicaFixture fixture;
		ATPropertySet properties;
		properties.SetString("unrelated", L"keep across version changes");
		ATVeronicaConfigAutomation *automation = [[ATVeronicaConfigAutomation alloc] init];
		automation->mSelectIndex = 0;
		automation->mInitialIndex = -1;
		const bool acceptedV1 = RunConfigurer(fixture.Manager(), properties, automation, @selector(run:));
		AT_PORTABLE_TEST_ASSERT(context, acceptedV1 && automation->mOpened && !automation->mTimedOut && automation->mInitialIndex == 1);
		AT_PORTABLE_TEST_ASSERT(context, HasVersion1(properties, true));
		const wchar_t *unrelated = properties.GetString("unrelated");
		AT_PORTABLE_TEST_ASSERT(context, unrelated && !std::wcscmp(unrelated, L"keep across version changes"));
		auto device = fixture.app->GetDevicesUI().AddDevice("veronica", properties);
		AT_PORTABLE_TEST_ASSERT(context, device);
		ATPropertySet actual;
		device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context, HasVersion1(actual, true));

		ATPropertySet v2Properties = properties;
		automation->mSelectIndex = 1;
		automation->mCancel = NO;
		automation->mOpened = NO;
		automation->mTimedOut = NO;
		automation->mPhase = 0;
		automation->mTicks = 0;
		automation->mInitialIndex = -1;
		const bool acceptedV2 = RunConfigurer(fixture.Manager(), v2Properties, automation, @selector(run:));
		AT_PORTABLE_TEST_ASSERT(context, acceptedV2 && automation->mOpened && !automation->mTimedOut && automation->mInitialIndex == 0);
		AT_PORTABLE_TEST_ASSERT(context, HasVersion1(v2Properties, false));
		AT_PORTABLE_TEST_ASSERT(context, device->SetSettings(v2Properties));
		device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context, HasVersion1(actual, false));

		ATPropertySet cancelProperties;
		cancelProperties.SetBool("version1", false);
		cancelProperties.SetString("unrelated", L"unchanged after cancel");
		automation->mSelectIndex = 0;
		automation->mCancel = YES;
		automation->mOpened = NO;
		automation->mTimedOut = NO;
		automation->mPhase = 0;
		automation->mTicks = 0;
		automation->mInitialIndex = -1;
		const bool cancelled = RunConfigurer(fixture.Manager(), cancelProperties, automation, @selector(run:));
		AT_PORTABLE_TEST_ASSERT(context, !cancelled && automation->mOpened && !automation->mTimedOut && automation->mInitialIndex == 1);
		bool explicitFalse = true;
		AT_PORTABLE_TEST_ASSERT(context, cancelProperties.TryGetBool("version1", explicitFalse) && !explicitFalse);
		unrelated = cancelProperties.GetString("unrelated");
		AT_PORTABLE_TEST_ASSERT(context, unrelated && !std::wcscmp(unrelated, L"unchanged after cancel"));
		[automation release];
	}
	return true;
}
