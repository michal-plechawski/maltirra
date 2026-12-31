#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <devicemanager.h>
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <cwchar>

namespace {
struct DongleFixture {
	vdrefptr<ATMacApplication> app = ATCreateMacApplication();
	DongleFixture() {
		[NSApplication sharedApplication];
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible = false;
		options.runTimer = false;
		options.persistPreferences = false;
		options.muted = true;
		options.allowFilePanels = false;
		app->Create(options);
	}
	~DongleFixture() { if (app) app->Destroy(); }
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

bool ContainsText(NSView *view, NSString *text) {
	if ([view isKindOfClass:NSTextField.class] && [((NSTextField *)view).stringValue containsString:text])
		return true;
	for (NSView *child in view.subviews) {
		if (ContainsText(child, text)) return true;
	}
	return false;
}

void AddModalTimer(NSTimer *timer) {
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSModalPanelRunLoopMode];
}

bool RunConfigurer(ATDeviceManager& manager, ATPropertySet& properties, id target, SEL selector) {
	ATDeviceConfigureFn configure = manager.GetDeviceConfigureFn("dongle");
	if (!configure) return false;
	NSTimer *timer = [NSTimer timerWithTimeInterval:0.01 target:target selector:selector userInfo:nil repeats:YES];
	AddModalTimer(timer);
	const bool result = configure(nullptr, properties);
	[timer invalidate];
	return result;
}

bool IsMapping(const ATPropertySet& properties, const wchar_t *mapping) {
	const wchar_t *actual = properties.GetString("mapping");
	return actual && !std::wcscmp(actual, mapping);
}
}

@interface ATDongleConfigAutomation : NSObject {
@public
	NSString *mFirstText;
	NSString *mFinalText;
	NSString *mInitialText;
	NSInteger mFirstPort;
	NSInteger mFinalPort;
	NSInteger mInitialPort;
	NSInteger mPhase;
	NSInteger mTicks;
	BOOL mCancelAfterError;
	BOOL mSawValidationError;
	BOOL mOpened;
	BOOL mTimedOut;
	NSTimer *mTimer;
}
-(void)runValid:(NSTimer *)timer;
-(void)runValidation:(NSTimer *)timer;
-(void)clickAttempt:(id)sender;
-(void)clickError:(id)sender;
-(void)clickFinal:(id)sender;
-(void)dealloc;
@end

@implementation ATDongleConfigAutomation
-(void)clickAttempt:(id)sender {
	NSButton *button = FindButton(NSApp.modalWindow.contentView, @"OK");
	if (button) [button performClick:nil];
}
-(void)clickError:(id)sender {
	NSButton *button = FindButton(NSApp.modalWindow.contentView, @"OK");
	if (button) [button performClick:nil];
}
-(void)clickFinal:(id)sender {
	if (mTimer) [mTimer invalidate];
	NSButton *button = FindButton(NSApp.modalWindow.contentView, mCancelAfterError ? @"Cancel" : @"OK");
	if (button) [button performClick:nil];
}
-(void)runValid:(NSTimer *)timer {
	mTimer = timer;
	++mTicks;
	NSWindow *window = NSApp.modalWindow;
	NSTextField *mapping = (NSTextField *)FindTaggedView(window.contentView, @"mapping");
	NSPopUpButton *port = (NSPopUpButton *)FindTaggedView(window.contentView, @"port");
	if ([mapping isKindOfClass:NSTextField.class] && [port isKindOfClass:NSPopUpButton.class] && !mPhase) {
		mOpened = YES;
		mInitialText = [mapping.stringValue copy];
		mInitialPort = port.indexOfSelectedItem;
		mapping.stringValue = mFinalText;
		[port selectItemAtIndex:mFinalPort];
		[NSApp sendAction:port.action to:port.target from:port];
		mPhase = 1;
		[self performSelector:@selector(clickFinal:) withObject:nil afterDelay:0.01 inModes:@[ NSRunLoopCommonModes, NSModalPanelRunLoopMode, NSDefaultRunLoopMode ]];
	}
	if (mTicks > 400) {
		mTimedOut = YES;
		if (NSButton *cancel = FindButton(window.contentView, @"Cancel")) {
			[timer invalidate];
			[cancel performClick:nil];
		} else [timer invalidate];
	}
}
-(void)runValidation:(NSTimer *)timer {
	mTimer = timer;
	++mTicks;
	NSWindow *window = NSApp.modalWindow;
	if (window && ContainsText(window.contentView, @"The mapping string must be a set of 16 hexadecimal digits.")) {
		mSawValidationError = YES;
		if (mPhase == 1) {
			mPhase = 2;
			[self performSelector:@selector(clickError:) withObject:nil afterDelay:0.01 inModes:@[ NSRunLoopCommonModes, NSModalPanelRunLoopMode, NSDefaultRunLoopMode ]];
		}
	} else if (window && mPhase == 0) {
		NSTextField *mapping = (NSTextField *)FindTaggedView(window.contentView, @"mapping");
		NSPopUpButton *port = (NSPopUpButton *)FindTaggedView(window.contentView, @"port");
		if ([mapping isKindOfClass:NSTextField.class] && [port isKindOfClass:NSPopUpButton.class]) {
			mOpened = YES;
			mInitialText = [mapping.stringValue copy];
			mInitialPort = port.indexOfSelectedItem;
			mapping.stringValue = mFirstText;
			[port selectItemAtIndex:mFirstPort];
			[NSApp sendAction:port.action to:port.target from:port];
			mPhase = 1;
			[self performSelector:@selector(clickAttempt:) withObject:nil afterDelay:0.01 inModes:@[ NSRunLoopCommonModes, NSModalPanelRunLoopMode, NSDefaultRunLoopMode ]];
		}
	} else if (window && mPhase == 2) {
		NSTextField *mapping = (NSTextField *)FindTaggedView(window.contentView, @"mapping");
		NSPopUpButton *port = (NSPopUpButton *)FindTaggedView(window.contentView, @"port");
		if ([mapping isKindOfClass:NSTextField.class] && [port isKindOfClass:NSPopUpButton.class]) {
			mapping.stringValue = mFinalText;
			[port selectItemAtIndex:mFinalPort];
			[NSApp sendAction:port.action to:port.target from:port];
			mPhase = 3;
			[self performSelector:@selector(clickFinal:) withObject:nil afterDelay:0.01 inModes:@[ NSRunLoopCommonModes, NSModalPanelRunLoopMode, NSDefaultRunLoopMode ]];
		}
	}
	if (mTicks > 500) {
		mTimedOut = YES;
		if (window && ContainsText(window.contentView, @"The mapping string must be a set of 16 hexadecimal digits.")) {
			if (NSButton *ok = FindButton(window.contentView, @"OK")) [ok performClick:nil];
		} else if (window) {
			if (NSButton *cancel = FindButton(window.contentView, @"Cancel")) {
				[timer invalidate];
				[cancel performClick:nil];
			}
		} else [timer invalidate];
	}
}
-(void)dealloc {
	[mFirstText release];
	[mFinalText release];
	[mInitialText release];
	[super dealloc];
}
@end

bool ATTestAltirraDongleMacMappingAndSettings(ATPortableTestContext& context) {
	@autoreleasepool {
		DongleFixture fixture;
		ATPropertySet properties;
		ATDongleConfigAutomation *automation = [[ATDongleConfigAutomation alloc] init];
		automation->mFinalText = [@" 0123456789abcdef " copy];
		automation->mFinalPort = 3;
		const bool accepted = RunConfigurer(fixture.Manager(), properties, automation, @selector(runValid:));
		AT_PORTABLE_TEST_ASSERT(context, accepted && automation->mOpened && !automation->mTimedOut);
		AT_PORTABLE_TEST_ASSERT(context, [automation->mInitialText isEqualToString:@"FFFFFFFFFFFFFFFF"] && automation->mInitialPort == 0);
		AT_PORTABLE_TEST_ASSERT(context, IsMapping(properties, L"0123456789ABCDEF") && properties.GetUint32("port") == 3);
		auto device = fixture.app->GetDevicesUI().AddDevice("dongle", properties);
		AT_PORTABLE_TEST_ASSERT(context, device);
		ATPropertySet actual;
		device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context, IsMapping(actual, L"0123456789ABCDEF") && actual.GetUint32("port") == 3);
		[automation release];
	}
	return true;
}

bool ATTestAltirraDongleMacValidationAndCancel(ATPortableTestContext& context) {
	@autoreleasepool {
		DongleFixture fixture;
		ATPropertySet corrected;
		ATDongleConfigAutomation *automation = [[ATDongleConfigAutomation alloc] init];
		automation->mFirstText = [@"0x123" copy];
		automation->mFirstPort = 2;
		automation->mFinalText = [@" 0123456789abcdef " copy];
		automation->mFinalPort = 1;
		const bool accepted = RunConfigurer(fixture.Manager(), corrected, automation, @selector(runValidation:));
		AT_PORTABLE_TEST_ASSERT(context, accepted && automation->mOpened && !automation->mTimedOut && automation->mSawValidationError);
		AT_PORTABLE_TEST_ASSERT(context, IsMapping(corrected, L"0123456789ABCDEF") && corrected.GetUint32("port") == 1);
		[automation release];

		ATPropertySet original;
		original.SetString("mapping", L"FEDCBA9876543210");
		original.SetUint32("port", 2);
		original.SetString("unrelated", L"preserve on cancel");
		automation = [[ATDongleConfigAutomation alloc] init];
		automation->mFirstText = [@"123456789012345G" copy];
		automation->mFirstPort = 0;
		automation->mFinalText = [@"0000000000000000" copy];
		automation->mFinalPort = 3;
		automation->mCancelAfterError = YES;
		const bool cancelled = RunConfigurer(fixture.Manager(), original, automation, @selector(runValidation:));
		AT_PORTABLE_TEST_ASSERT(context, !cancelled && automation->mOpened && !automation->mTimedOut && automation->mSawValidationError);
		AT_PORTABLE_TEST_ASSERT(context, IsMapping(original, L"FEDCBA9876543210") && original.GetUint32("port") == 2);
		const wchar_t *other = original.GetString("unrelated");
		AT_PORTABLE_TEST_ASSERT(context, other && !std::wcscmp(other, L"preserve on cancel"));
		[automation release];
	}
	return true;
}
