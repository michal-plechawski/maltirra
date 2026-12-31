#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <devicemanager.h>
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <cwchar>

namespace {
struct PercomFixture {
	vdrefptr<ATMacApplication> app = ATCreateMacApplication();
	PercomFixture() {
		[NSApplication sharedApplication];
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible = false;
		options.runTimer = false;
		options.persistPreferences = false;
		options.muted = true;
		options.allowFilePanels = false;
		app->Create(options);
	}
	~PercomFixture() { if (app) app->Destroy(); }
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

@interface ATPercomConfigAutomation : NSObject {
@public
	NSString *mPopupTags[5];
	NSInteger mPopupIndices[5];
	NSInteger mInitialIndices[5];
	NSUInteger mPopupCount;
	BOOL mCancel;
	BOOL mOpened;
	BOOL mTimedOut;
	NSInteger mTicks;
}
-(void)run:(NSTimer *)timer;
-(void)dealloc;
@end

@implementation ATPercomConfigAutomation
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
	for (NSUInteger i = 0; i < 5; ++i)
		[mPopupTags[i] release];
	[super dealloc];
}
@end

namespace {
void SetDrivePopupPlan(ATPercomConfigAutomation *automation, NSUInteger count, NSInteger d0, NSInteger d1, NSInteger d2, NSInteger d3) {
	const char *tags[] = { "drivetype0", "drivetype1", "drivetype2", "drivetype3" };
	const NSInteger indices[] = { d0, d1, d2, d3 };
	for (NSUInteger i = 0; i < 4; ++i) {
		automation->mPopupTags[i] = [[NSString stringWithUTF8String:tags[i]] copy];
		automation->mPopupIndices[i] = indices[i];
	}
	automation->mPopupCount = count;
}

bool IsEqualString(const ATPropertySet& props, const char *tag, const wchar_t *value) {
	const wchar_t *actual = props.GetString(tag);
	return actual && !std::wcscmp(actual, value);
}
}

bool ATTestAltirraPercomRFDMacOptionsAndSettings(ATPortableTestContext& context) {
	@autoreleasepool {
		PercomFixture f;
		ATPropertySet props;
		props.SetUint32("id", 9);
		props.SetUint32("drivetype0", 1);
		props.SetUint32("drivetype1", 0);
		props.SetUint32("drivetype2", 0);
		props.SetUint32("drivetype3", 0);
		ATPercomConfigAutomation *automation = [[ATPercomConfigAutomation alloc] init];
		SetDrivePopupPlan(automation, 5, 2, 1, 0, 2);
		automation->mPopupTags[4] = [@"id" copy];
		automation->mPopupIndices[4] = 7;
		const bool accepted = RunConfigurer(f.Manager(), "diskdrivepercom", props, automation, @selector(run:));
		AT_PORTABLE_TEST_ASSERT(context, accepted && automation->mOpened && !automation->mTimedOut);
		AT_PORTABLE_TEST_ASSERT(context, automation->mInitialIndices[0] == 1 && automation->mInitialIndices[1] == 0 && automation->mInitialIndices[2] == 0 && automation->mInitialIndices[3] == 0 && automation->mInitialIndices[4] == 1);
		AT_PORTABLE_TEST_ASSERT(context, props.GetUint32("id") == 7 && props.GetUint32("drivetype0") == 2 && props.GetUint32("drivetype1") == 1 && props.GetUint32("drivetype2") == 0 && props.GetUint32("drivetype3") == 2);
		auto device = f.app->GetDevicesUI().AddDevice("diskdrivepercom", props);
		AT_PORTABLE_TEST_ASSERT(context, device);
		ATPropertySet actual;
		device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context, actual.GetUint32("id") == 7 && actual.GetUint32("drivetype0") == 2 && actual.GetUint32("drivetype1") == 1 && actual.GetUint32("drivetype2") == 0 && actual.GetUint32("drivetype3") == 2);

		ATPropertySet cancelledProps;
		cancelledProps.SetUint32("id", 4);
		cancelledProps.SetUint32("drivetype0", 1);
		cancelledProps.SetString("unrelated", L"preserve");
		automation->mPopupIndices[0] = 0;
		automation->mPopupIndices[1] = 2;
		automation->mPopupIndices[2] = 1;
		automation->mPopupIndices[3] = 1;
		automation->mPopupIndices[4] = 2;
		automation->mCancel = YES;
		automation->mOpened = NO; automation->mTimedOut = NO; automation->mTicks = 0;
		const bool cancelled = RunConfigurer(f.Manager(), "diskdrivepercom", cancelledProps, automation, @selector(run:));
		AT_PORTABLE_TEST_ASSERT(context, !cancelled && automation->mOpened && !automation->mTimedOut);
		AT_PORTABLE_TEST_ASSERT(context, cancelledProps.GetUint32("id") == 4 && cancelledProps.GetUint32("drivetype0") == 1);
		AT_PORTABLE_TEST_ASSERT(context, IsEqualString(cancelledProps, "unrelated", L"preserve"));
		[automation release];
	}
	return true;
}

bool ATTestAltirraPercomATMacOptionsAndSettings(ATPortableTestContext& context) {
	@autoreleasepool {
		PercomFixture f;
		ATPropertySet props;
		props.SetBool("use1795", false);
		props.SetBool("ddcapable", false);
		ATPercomConfigAutomation *automation = [[ATPercomConfigAutomation alloc] init];
		SetDrivePopupPlan(automation, 4, 2, 1, 0, 2);
		automation->mPopupTags[4] = [@"fdc" copy];
		automation->mPopupIndices[4] = 1;
		automation->mPopupCount = 5;
		const bool accepted = RunConfigurer(f.Manager(), "diskdrivepercomat", props, automation, @selector(run:));
		AT_PORTABLE_TEST_ASSERT(context, accepted && automation->mOpened && !automation->mTimedOut);
		AT_PORTABLE_TEST_ASSERT(context, automation->mInitialIndices[0] == 1 && automation->mInitialIndices[1] == 0 && automation->mInitialIndices[2] == 0 && automation->mInitialIndices[3] == 0 && automation->mInitialIndices[4] == 2);
		AT_PORTABLE_TEST_ASSERT(context, props.GetBool("use1795") && props.GetBool("ddcapable"));
		AT_PORTABLE_TEST_ASSERT(context, props.GetUint32("drivetype0") == 2 && props.GetUint32("drivetype1") == 1 && props.GetUint32("drivetype3") == 2);
		auto device = f.app->GetDevicesUI().AddDevice("diskdrivepercomat", props);
		AT_PORTABLE_TEST_ASSERT(context, device);
		ATPropertySet actual;
		device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context, actual.GetBool("use1795") && actual.GetBool("ddcapable"));
		AT_PORTABLE_TEST_ASSERT(context, actual.GetUint32("drivetype0") == 2 && actual.GetUint32("drivetype1") == 1 && actual.GetUint32("drivetype3") == 2);
		[automation release];
	}
	return true;
}

bool ATTestAltirraPercomATSPDMacOptionsAndSettings(ATPortableTestContext& context) {
	@autoreleasepool {
		PercomFixture f;
		ATPropertySet props;
		props.SetBool("use1795", false);
		props.SetBool("ddcapable", true);
		props.SetUint32("drivetype0", 1);
		ATPercomConfigAutomation *automation = [[ATPercomConfigAutomation alloc] init];
		SetDrivePopupPlan(automation, 4, 2, 0, 1, 0);
		automation->mPopupTags[4] = [@"fdc" copy];
		automation->mPopupIndices[4] = 1;
		automation->mPopupCount = 5;
		const bool accepted = RunConfigurer(f.Manager(), "diskdrivepercomatspd", props, automation, @selector(run:));
		AT_PORTABLE_TEST_ASSERT(context, accepted && automation->mOpened && !automation->mTimedOut);
		AT_PORTABLE_TEST_ASSERT(context, automation->mInitialIndices[0] == 1 && automation->mInitialIndices[1] == 0 && automation->mInitialIndices[2] == 0 && automation->mInitialIndices[3] == 0 && automation->mInitialIndices[4] == 0);
		AT_PORTABLE_TEST_ASSERT(context, props.GetBool("use1795") && props.GetBool("ddcapable"));
		AT_PORTABLE_TEST_ASSERT(context, props.GetUint32("drivetype0") == 2 && props.GetUint32("drivetype1") == 0 && props.GetUint32("drivetype2") == 1);
		auto device = f.app->GetDevicesUI().AddDevice("diskdrivepercomatspd", props);
		AT_PORTABLE_TEST_ASSERT(context, device);
		ATPropertySet actual;
		device->GetSettings(actual);
		bool hasDDCapable = false;
		AT_PORTABLE_TEST_ASSERT(context, actual.GetBool("use1795") && !actual.TryGetBool("ddcapable", hasDDCapable));
		AT_PORTABLE_TEST_ASSERT(context, actual.GetUint32("drivetype0") == 2 && actual.GetUint32("drivetype1") == 0 && actual.GetUint32("drivetype2") == 1);
		[automation release];
	}
	return true;
}
