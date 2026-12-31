#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <devicemanager.h>
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <cwchar>

namespace {
struct ConfigFixture {
	vdrefptr<ATMacApplication> app = ATCreateMacApplication();
	ConfigFixture() {
		[NSApplication sharedApplication];
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible = false;
		options.runTimer = false;
		options.persistPreferences = false;
		options.muted = true;
		options.allowFilePanels = false;
		app->Create(options);
	}
	~ConfigFixture() { if (app) app->Destroy(); }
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

void AddModalTimer(NSTimer *timer) {
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSModalPanelRunLoopMode];
}

bool RunConfigurer(ATDeviceManager& manager, const char *tag, ATPropertySet& props, id target, SEL selector) {
	ATDeviceConfigureFn configure = manager.GetDeviceConfigureFn(tag);
	if (!configure)
		return false;
	NSTimer *timer = [NSTimer timerWithTimeInterval:0.01 target:target selector:selector userInfo:nil repeats:YES];
	AddModalTimer(timer);
	const bool result = configure(nullptr, props);
	[timer invalidate];
	return result;
}
}

@interface ATCovoxKMKConfigAutomation : NSObject {
@public
	NSString *mPopupTagA;
	NSInteger mPopupIndexA;
	NSString *mPopupTagB;
	NSInteger mPopupIndexB;
	BOOL mCancel;
	BOOL mOpened;
	BOOL mTimedOut;
	NSInteger mInitialIndexA;
	NSInteger mInitialIndexB;
	NSInteger mTicks;
}
-(void)run:(NSTimer *)timer;
-(void)dealloc;
@end

@implementation ATCovoxKMKConfigAutomation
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
	mOpened = YES;
	NSView *root = window.contentView;
	if (mPopupTagA) {
		NSPopUpButton *popup = (NSPopUpButton *)FindTaggedView(root, mPopupTagA);
		if (![popup isKindOfClass:NSPopUpButton.class])
			goto timeout_or_wait;
		mInitialIndexA = popup.indexOfSelectedItem;
		[popup selectItemAtIndex:mPopupIndexA];
		[NSApp sendAction:popup.action to:popup.target from:popup];
	}
	if (mPopupTagB) {
		NSPopUpButton *popup = (NSPopUpButton *)FindTaggedView(root, mPopupTagB);
		if (![popup isKindOfClass:NSPopUpButton.class])
			goto timeout_or_wait;
		mInitialIndexB = popup.indexOfSelectedItem;
		[popup selectItemAtIndex:mPopupIndexB];
		[NSApp sendAction:popup.action to:popup.target from:popup];
	}
	{
		NSButton *button = FindButtonWithTitle(root, mCancel ? @"Cancel" : @"OK");
		if (!button)
			goto timeout_or_wait;
		[timer invalidate];
		[button performClick:nil];
		return;
	}
timeout_or_wait:
	if (mTicks > 400) {
		mTimedOut = YES;
		[timer invalidate];
		if (NSButton *cancel = FindButtonWithTitle(root, @"Cancel"))
			[cancel performClick:nil];
	}
}
-(void)dealloc {
	[mPopupTagA release];
	[mPopupTagB release];
	[super dealloc];
}
@end

bool ATTestAltirraKMKJZIDEMacOptionsAndSettings(ATPortableTestContext& context) {
	@autoreleasepool {
		ConfigFixture f;
		ATPropertySet props;
		props.SetUint32("id", 9);
		props.SetBool("enablesdx", false);
		props.SetString("unrelated", L"unrelated v1 property");
		ATCovoxKMKConfigAutomation *automation = [[ATCovoxKMKConfigAutomation alloc] init];
		automation->mPopupTagA = [@"id" copy];
		automation->mPopupIndexA = 7;
		automation->mInitialIndexA = -1;
		const bool accepted = RunConfigurer(f.Manager(), "kmkjzide", props, automation, @selector(run:));
		AT_PORTABLE_TEST_ASSERT(context, accepted && automation->mOpened && !automation->mTimedOut);
		AT_PORTABLE_TEST_ASSERT(context, automation->mInitialIndexA == 0);
		AT_PORTABLE_TEST_ASSERT(context, props.GetUint32("id") == 7);
		AT_PORTABLE_TEST_ASSERT(context, !props.GetBool("enablesdx", true) && !std::wcscmp(props.GetString("unrelated"), L"unrelated v1 property"));
		auto device = f.app->GetDevicesUI().AddDevice("kmkjzide", props);
		AT_PORTABLE_TEST_ASSERT(context, device);
		ATPropertySet actual;
		device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context, actual.GetUint32("id") == 7);

		ATPropertySet cancelledProps;
		cancelledProps.SetUint32("id", 3);
		cancelledProps.SetBool("enablesdx", false);
		cancelledProps.SetString("unrelated", L"keep");
		automation->mPopupIndexA = 6;
		automation->mCancel = YES;
		automation->mTimedOut = NO;
		automation->mOpened = NO;
		automation->mTicks = 0;
		automation->mInitialIndexA = -1;
		const bool cancelled = RunConfigurer(f.Manager(), "kmkjzide", cancelledProps, automation, @selector(run:));
		AT_PORTABLE_TEST_ASSERT(context, !cancelled && automation->mOpened && !automation->mTimedOut && automation->mInitialIndexA == 3);
		AT_PORTABLE_TEST_ASSERT(context, cancelledProps.GetUint32("id") == 3 && !cancelledProps.GetBool("enablesdx", true));
		AT_PORTABLE_TEST_ASSERT(context, !std::wcscmp(cancelledProps.GetString("unrelated"), L"keep"));
		[automation release];
	}
	return true;
}

bool ATTestAltirraCovoxMacRangesChannelsAndFallback(ATPortableTestContext& context) {
	@autoreleasepool {
		ConfigFixture f;
		ATPropertySet props;
		props.SetUint32("base", 0xD600);
		props.SetUint32("size", 0x40);
		props.SetUint32("channels", 4);
		props.SetString("unrelated", L"preserved Covox property");
		ATCovoxKMKConfigAutomation *automation = [[ATCovoxKMKConfigAutomation alloc] init];
		automation->mPopupTagA = [@"base" copy];
		automation->mPopupIndexA = 1;
		automation->mPopupTagB = [@"channels" copy];
		automation->mPopupIndexB = 0;
		automation->mInitialIndexA = -1;
		automation->mInitialIndexB = -1;
		const bool accepted = RunConfigurer(f.Manager(), "covox", props, automation, @selector(run:));
		AT_PORTABLE_TEST_ASSERT(context, accepted && automation->mOpened && !automation->mTimedOut);
		AT_PORTABLE_TEST_ASSERT(context, automation->mInitialIndexA == 3 && automation->mInitialIndexB == 1);
		AT_PORTABLE_TEST_ASSERT(context, props.GetUint32("base") == 0xD280 && props.GetUint32("size") == 0x80 && props.GetUint32("channels") == 1);
		AT_PORTABLE_TEST_ASSERT(context, !std::wcscmp(props.GetString("unrelated"), L"preserved Covox property"));
		auto device = f.app->GetDevicesUI().AddDevice("covox", props);
		AT_PORTABLE_TEST_ASSERT(context, device);
		ATPropertySet actual;
		device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context, actual.GetUint32("base") == 0xD280 && actual.GetUint32("size") == 0x80 && actual.GetUint32("channels") == 1);

		ATPropertySet fallback;
		fallback.SetUint32("base", 0xD500);
		fallback.SetUint32("size", 0x40);
		fallback.SetUint32("channels", 0);
		fallback.SetString("unrelated", L"keep on cancel");
		automation->mPopupIndexA = 5;
		automation->mPopupIndexB = 1;
		automation->mCancel = YES;
		automation->mTimedOut = NO;
		automation->mOpened = NO;
		automation->mTicks = 0;
		automation->mInitialIndexA = -1;
		automation->mInitialIndexB = -1;
		const bool cancelled = RunConfigurer(f.Manager(), "covox", fallback, automation, @selector(run:));
		AT_PORTABLE_TEST_ASSERT(context, !cancelled && automation->mOpened && !automation->mTimedOut);
		AT_PORTABLE_TEST_ASSERT(context, automation->mInitialIndexA == 4 && automation->mInitialIndexB == 0);
		AT_PORTABLE_TEST_ASSERT(context, fallback.GetUint32("base") == 0xD500 && fallback.GetUint32("size") == 0x40 && fallback.GetUint32("channels") == 0);
		AT_PORTABLE_TEST_ASSERT(context, !std::wcscmp(fallback.GetString("unrelated"), L"keep on cancel"));
		[automation release];
	}
	return true;
}
