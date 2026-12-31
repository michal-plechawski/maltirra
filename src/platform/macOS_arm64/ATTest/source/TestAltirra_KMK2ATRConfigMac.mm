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

@interface ATKMK2ATRConfigAutomation : NSObject {
@public
	NSString *mPopupTags[6];
	NSInteger mPopupIndices[6];
	NSInteger mInitialIndices[6];
	NSUInteger mPopupCount;
	NSString *mCheckTags[3];
	NSString *mObservedCheckTitles[3];
	BOOL mCheckValues[3];
	NSUInteger mCheckCount;
	BOOL mCancel;
	BOOL mOpened;
	BOOL mTimedOut;
	NSInteger mTicks;
}
-(void)run:(NSTimer *)timer;
-(void)dealloc;
@end

@implementation ATKMK2ATRConfigAutomation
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
	bool ready = true;
	for (NSUInteger i = 0; i < mPopupCount; ++i) {
		NSView *view = FindTaggedView(root, mPopupTags[i]);
		if (![view isKindOfClass:NSPopUpButton.class]) {
			ready = false;
			break;
		}
		NSPopUpButton *popup = (NSPopUpButton *)view;
		mInitialIndices[i] = popup.indexOfSelectedItem;
		[popup selectItemAtIndex:mPopupIndices[i]];
		[NSApp sendAction:popup.action to:popup.target from:popup];
	}
	for (NSUInteger i = 0; ready && i < mCheckCount; ++i) {
		NSView *view = FindTaggedView(root, mCheckTags[i]);
		if (![view isKindOfClass:NSButton.class]) {
			ready = false;
			break;
		}
		NSButton *check = (NSButton *)view;
		[mObservedCheckTitles[i] release];
		mObservedCheckTitles[i] = [check.title copy];
		check.state = mCheckValues[i] ? NSControlStateValueOn : NSControlStateValueOff;
		[NSApp sendAction:check.action to:check.target from:check];
	}
	NSButton *button = ready ? FindButtonWithTitle(root, mCancel ? @"Cancel" : @"OK") : nil;
	if (button) {
		[timer invalidate];
		[button performClick:nil];
		return;
	}
	if (mTicks > 400) {
		mTimedOut = YES;
		if (NSButton *cancel = FindButtonWithTitle(root, @"Cancel")) {
			[timer invalidate];
			[cancel performClick:nil];
		} else {
			[timer invalidate];
		}
	}
}
-(void)dealloc {
	for (NSUInteger i = 0; i < 6; ++i)
		[mPopupTags[i] release];
	for (NSUInteger i = 0; i < 3; ++i) {
		[mCheckTags[i] release];
		[mObservedCheckTitles[i] release];
	}
	[super dealloc];
}
@end

bool ATTestAltirraKMKJZIDE2MacOptionsAndSettings(ATPortableTestContext& context) {
	@autoreleasepool {
		ConfigFixture f;
		ATPropertySet props;
		props.SetString("revision", L"unknown");
		props.SetUint32("id", 11);
		props.SetBool("enablesdx", true);
		props.SetBool("writeprotect", false);
		props.SetBool("nvramguard", true);
		ATKMK2ATRConfigAutomation *automation = [[ATKMK2ATRConfigAutomation alloc] init];
		automation->mPopupTags[0] = [@"revision" copy]; automation->mPopupIndices[0] = 0;
		automation->mPopupTags[1] = [@"id" copy]; automation->mPopupIndices[1] = 7;
		automation->mPopupCount = 2;
		automation->mCheckTags[0] = [@"enablesdx" copy]; automation->mCheckValues[0] = NO;
		automation->mCheckTags[1] = [@"writeprotect" copy]; automation->mCheckValues[1] = YES;
		automation->mCheckTags[2] = [@"nvramguard" copy]; automation->mCheckValues[2] = NO;
		automation->mCheckCount = 3;
		const bool accepted = RunConfigurer(f.Manager(), "kmkjzide2", props, automation, @selector(run:));
		AT_PORTABLE_TEST_ASSERT(context, accepted && automation->mOpened && !automation->mTimedOut);
		AT_PORTABLE_TEST_ASSERT(context, automation->mInitialIndices[0] == 1 && automation->mInitialIndices[1] == 0);
		AT_PORTABLE_TEST_ASSERT(context, [automation->mObservedCheckTitles[0] isEqualToString:@"Enable SpartaDOS X module on boot"]);
		AT_PORTABLE_TEST_ASSERT(context, [automation->mObservedCheckTitles[1] isEqualToString:@"Write protect hard disks"]);
		AT_PORTABLE_TEST_ASSERT(context, [automation->mObservedCheckTitles[2] isEqualToString:@"Protect NVRAM contents against reset during clock read"]);
		AT_PORTABLE_TEST_ASSERT(context, props.GetString("revision") && !std::wcscmp(props.GetString("revision"), L"c"));
		AT_PORTABLE_TEST_ASSERT(context, props.GetUint32("id") == 7 && !props.GetBool("enablesdx") && props.GetBool("writeprotect") && !props.GetBool("nvramguard"));
		auto device = f.app->GetDevicesUI().AddDevice("kmkjzide2", props);
		AT_PORTABLE_TEST_ASSERT(context, device);
		ATPropertySet actual;
		device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context, actual.GetUint32("id") == 7 && !actual.GetBool("enablesdx") && actual.GetBool("writeprotect") && !actual.GetBool("nvramguard"));
		AT_PORTABLE_TEST_ASSERT(context, actual.GetString("revision") && !std::wcscmp(actual.GetString("revision"), L"c"));

		ATPropertySet cancelledProps;
		cancelledProps.SetString("revision", L"e");
		cancelledProps.SetUint32("id", 3);
		cancelledProps.SetBool("enablesdx", true);
		cancelledProps.SetBool("writeprotect", false);
		cancelledProps.SetBool("nvramguard", true);
		cancelledProps.SetString("unrelated", L"keep on cancel");
		automation->mPopupIndices[0] = 3;
		automation->mPopupIndices[1] = 4;
		automation->mCheckValues[0] = NO;
		automation->mCheckValues[1] = YES;
		automation->mCheckValues[2] = NO;
		automation->mCancel = YES;
		automation->mTimedOut = NO;
		automation->mOpened = NO;
		automation->mTicks = 0;
		automation->mInitialIndices[0] = automation->mInitialIndices[1] = -1;
		const bool cancelled = RunConfigurer(f.Manager(), "kmkjzide2", cancelledProps, automation, @selector(run:));
		AT_PORTABLE_TEST_ASSERT(context, !cancelled && automation->mOpened && !automation->mTimedOut);
		AT_PORTABLE_TEST_ASSERT(context, automation->mInitialIndices[0] == 3 && automation->mInitialIndices[1] == 3);
		AT_PORTABLE_TEST_ASSERT(context, !std::wcscmp(cancelledProps.GetString("revision"), L"e") && cancelledProps.GetUint32("id") == 3);
		AT_PORTABLE_TEST_ASSERT(context, cancelledProps.GetBool("enablesdx") && !cancelledProps.GetBool("writeprotect") && cancelledProps.GetBool("nvramguard"));
		AT_PORTABLE_TEST_ASSERT(context, !std::wcscmp(cancelledProps.GetString("unrelated"), L"keep on cancel"));
		[automation release];
	}
	return true;
}

bool ATTestAltirraATR8000MacDrivesAndSignals(ATPortableTestContext& context) {
	@autoreleasepool {
		ConfigFixture f;
		ATPropertySet props;
		ATKMK2ATRConfigAutomation *automation = [[ATKMK2ATRConfigAutomation alloc] init];
		const char *driveTags[] = { "drivetype0", "drivetype1", "drivetype2", "drivetype3" };
		for (NSUInteger i = 0; i < 4; ++i)
			automation->mPopupTags[i] = [[NSString stringWithUTF8String:driveTags[i]] copy];
		automation->mPopupIndices[0] = 2;
		automation->mPopupIndices[1] = 1;
		automation->mPopupIndices[2] = 0;
		automation->mPopupIndices[3] = 2;
		automation->mPopupTags[4] = [@"signal1" copy]; automation->mPopupIndices[4] = 1;
		automation->mPopupTags[5] = [@"signal2" copy]; automation->mPopupIndices[5] = 2;
		automation->mPopupCount = 6;
		const bool accepted = RunConfigurer(f.Manager(), "diskdriveatr8000", props, automation, @selector(run:));
		AT_PORTABLE_TEST_ASSERT(context, accepted && automation->mOpened && !automation->mTimedOut);
		AT_PORTABLE_TEST_ASSERT(context, automation->mInitialIndices[0] == 1 && automation->mInitialIndices[1] == 0 && automation->mInitialIndices[2] == 0 && automation->mInitialIndices[3] == 0);
		AT_PORTABLE_TEST_ASSERT(context, automation->mInitialIndices[4] == 0 && automation->mInitialIndices[5] == 0);
		AT_PORTABLE_TEST_ASSERT(context, props.GetUint32("drivetype0") == 2 && props.GetUint32("drivetype1") == 1 && props.GetUint32("drivetype2") == 0 && props.GetUint32("drivetype3") == 2);
		AT_PORTABLE_TEST_ASSERT(context, !std::wcscmp(props.GetString("signal1"), L"dtr") && !std::wcscmp(props.GetString("signal2"), L"cd"));
		auto device = f.app->GetDevicesUI().AddDevice("diskdriveatr8000", props);
		AT_PORTABLE_TEST_ASSERT(context, device);
		ATPropertySet actual;
		device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context, actual.GetUint32("drivetype0") == 2 && actual.GetUint32("drivetype1") == 1 && actual.GetUint32("drivetype2") == 0 && actual.GetUint32("drivetype3") == 2);
		AT_PORTABLE_TEST_ASSERT(context, !std::wcscmp(actual.GetString("signal1"), L"dtr") && !std::wcscmp(actual.GetString("signal2"), L"cd"));

		ATPropertySet fallback;
		fallback.SetUint32("drivetype0", UINT32_MAX);
		fallback.SetUint32("drivetype1", UINT32_MAX);
		fallback.SetUint32("drivetype2", 2);
		fallback.SetString("signal1", L"invalid");
		fallback.SetString("signal2", L"invalid");
		for (NSUInteger i = 0; i < 4; ++i)
			automation->mPopupIndices[i] = 0;
		automation->mPopupIndices[4] = 1;
		automation->mPopupIndices[5] = 3;
		automation->mCancel = YES;
		automation->mTimedOut = NO;
		automation->mOpened = NO;
		automation->mTicks = 0;
		for (NSUInteger i = 0; i < 6; ++i)
			automation->mInitialIndices[i] = -1;
		const bool cancelled = RunConfigurer(f.Manager(), "diskdriveatr8000", fallback, automation, @selector(run:));
		AT_PORTABLE_TEST_ASSERT(context, !cancelled && automation->mOpened && !automation->mTimedOut);
		AT_PORTABLE_TEST_ASSERT(context, automation->mInitialIndices[0] == 1 && automation->mInitialIndices[1] == 0 && automation->mInitialIndices[2] == 2 && automation->mInitialIndices[3] == 0);
		AT_PORTABLE_TEST_ASSERT(context, automation->mInitialIndices[4] == 0 && automation->mInitialIndices[5] == 0);
		AT_PORTABLE_TEST_ASSERT(context, fallback.GetUint32("drivetype0") == UINT32_MAX && fallback.GetUint32("drivetype1") == UINT32_MAX && fallback.GetUint32("drivetype2") == 2);
		AT_PORTABLE_TEST_ASSERT(context, !std::wcscmp(fallback.GetString("signal1"), L"invalid") && !std::wcscmp(fallback.GetString("signal2"), L"invalid"));
		[automation release];
	}
	return true;
}
