#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <devicemanager.h>
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <vd2/system/strutil.h>
#include <cwchar>
#include <vector>

namespace {
struct ConfigFixture {
	vdrefptr<ATMacApplication> app = ATCreateMacApplication();
	ConfigFixture(bool allowPanels = false) {
		[NSApplication sharedApplication];
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible = false;
		options.runTimer = false;
		options.persistPreferences = false;
		options.muted = true;
		options.allowFilePanels = allowPanels;
		app->Create(options);
	}
	~ConfigFixture() { if (app) app->Destroy(); }
	ATDeviceManager& Manager() { return *app->GetSimulator().GetDeviceManager(); }
};

struct TempDirectory {
	NSString *path = nil;
	TempDirectory() {
		path = [[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString] copy];
		[[NSFileManager defaultManager] createDirectoryAtPath:path withIntermediateDirectories:YES attributes:nil error:nil];
	}
	~TempDirectory() { if (path) [[NSFileManager defaultManager] removeItemAtPath:path error:nil]; [path release]; }
	VDStringW WidePath(NSString *value) const { return VDTextU8ToW(value.UTF8String, -1); }
};

struct DefaultsRestore {
	NSString *key;
	id oldValue = nil;
	bool hadValue = false;
	DefaultsRestore(NSString *value) : key([value copy]) {
		oldValue = [[NSUserDefaults.standardUserDefaults objectForKey:key] retain];
		hadValue = oldValue != nil;
	}
	~DefaultsRestore() {
		NSUserDefaults *defaults = NSUserDefaults.standardUserDefaults;
		if (hadValue) [defaults setObject:oldValue forKey:key];
		else [defaults removeObjectForKey:key];
		[oldValue release];
		[key release];
	}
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

void CollectButtonsWithTitle(NSView *view, NSString *title, std::vector<NSButton *>& matches) {
	if ([view isKindOfClass:NSButton.class] && [((NSButton *)view).title isEqualToString:title])
		matches.push_back((NSButton *)view);
	for (NSView *child in view.subviews)
		CollectButtonsWithTitle(child, title, matches);
}

NSButton *FindButtonWithTitle(NSView *view, NSString *title, NSUInteger occurrence = 0) {
	std::vector<NSButton *> matches;
	CollectButtonsWithTitle(view, title, matches);
	return occurrence < matches.size() ? matches[occurrence] : nil;
}

bool ContainsText(NSView *view, NSString *text) {
	if ([view isKindOfClass:NSTextField.class] && [((NSTextField *)view).stringValue containsString:text])
		return true;
	for (NSView *child in view.subviews)
		if (ContainsText(child, text)) return true;
	return false;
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

bool IsEqualString(const ATPropertySet& props, const char *tag, NSString *value) {
	const wchar_t *actual = props.GetString(tag);
	if (!actual)
		return false;
	VDStringW expected = VDTextU8ToW(value.UTF8String, -1);
	return !std::wcscmp(actual, expected.c_str());
}

NSString *CanonicalDirectoryPath(NSString *path) {
	if (!path.length)
		return @"";
	NSURL *url = [NSURL fileURLWithPath:path isDirectory:YES];
	return url.URLByStandardizingPath.URLByResolvingSymlinksInPath.path ?: @"";
}

bool SameOwnedDirectory(NSString *actual, NSString *expected) {
	return [CanonicalDirectoryPath(actual) isEqualToString:CanonicalDirectoryPath(expected)];
}

bool FailWithAutomationState(ATPortableTestContext& context, bool condition, const char *expression, int line,
	NSInteger phase, NSInteger ticks, BOOL opened, BOOL timedOut, BOOL requiredError, BOOL pathUpdated, BOOL directoryOnly, BOOL browseTarget,
	NSInteger panelReadyTicks, NSString *actualPanelPath, NSString *startDirectory, NSString *expectedPath, NSString *actualFieldPath, NSString *pickedURLPath,
	BOOL appliedSelection, BOOL parentVisible, BOOL parentModal) {
	if (condition)
		return true;
	static thread_local char diagnostic[2000];
	snprintf(diagnostic, sizeof diagnostic, "%s [phase=%ld ticks=%ld opened=%d timeout=%d required=%d updated=%d dirOnly=%d browse=%d readyTicks=%ld panel=%s start=%s expected=%s field=%s picked=%s appliedSelection=%d parentVisible=%d parentModal=%d]",
		expression, (long)phase, (long)ticks, (int)opened, (int)timedOut, (int)requiredError, (int)pathUpdated, (int)directoryOnly, (int)browseTarget,
		(long)panelReadyTicks, actualPanelPath.UTF8String ?: "", startDirectory.UTF8String ?: "", expectedPath.UTF8String ?: "", actualFieldPath.UTF8String ?: "", pickedURLPath.UTF8String ?: "",
		(int)appliedSelection, (int)parentVisible, (int)parentModal);
	context.mpFile = __FILE__;
	context.mpExpression = diagnostic;
	context.mLine = line;
	return false;
}
}

#define AT_VFAT_AUTOMATION_ASSERT(ctx, object, expr) \
	do { if (!FailWithAutomationState((ctx), !!(expr), #expr, __LINE__, (object)->mPhase, (object)->mTicks, (object)->mOpened, (object)->mTimedOut, (object)->mSawRequiredError, (object)->mSawPathUpdate, (object)->mSawDirectoryOnlyPanel, (object)->mSawBrowseTarget, (object)->mPanelReadyTicks, (object)->mActualPanelPath, (object)->mStartDirectory, (object)->mPath, (object)->mActualFieldPath, (object)->mPickedURLPath, (object)->mAppliedSelection, (object)->mParentVisible, (object)->mParentIsModal)) return false; } while (false)

// This is our selection-completion boundary, not a selector on AppKit's panel.
@interface NSObject (ATGenericConfigSelectionTest)
-(void)applySelection:(NSURL *)url;
@end

@interface ATAMDCConfigAutomation : NSObject {
@public
	NSString *mPopupTags[3];
	NSInteger mPopupIndices[3];
	NSInteger mInitialIndices[3];
	NSUInteger mPopupCount;
	NSString *mCheckTitles[8];
	NSUInteger mCheckOccurrences[8];
	BOOL mCheckValues[8];
	BOOL mInitialChecks[8];
	NSUInteger mCheckCount;
	BOOL mCancel;
	BOOL mOpened;
	BOOL mTimedOut;
	NSInteger mTicks;
}
-(void)run:(NSTimer *)timer;
-(void)dealloc;
@end

@implementation ATAMDCConfigAutomation
-(void)run:(NSTimer *)timer {
	++mTicks;
	NSWindow *window = NSApp.modalWindow;
	if (!window) {
		if (mTicks > 400) { mTimedOut = YES; [timer invalidate]; }
		return;
	}
	mOpened = YES;
	NSView *root = window.contentView;
	bool ready = true;
	for (NSUInteger i = 0; i < mPopupCount; ++i) {
		NSView *view = FindTaggedView(root, mPopupTags[i]);
		if (![view isKindOfClass:NSPopUpButton.class]) { ready = false; break; }
		NSPopUpButton *popup = (NSPopUpButton *)view;
		mInitialIndices[i] = popup.indexOfSelectedItem;
		[popup selectItemAtIndex:mPopupIndices[i]];
		[NSApp sendAction:popup.action to:popup.target from:popup];
	}
	for (NSUInteger i = 0; ready && i < mCheckCount; ++i) {
		NSButton *check = FindButtonWithTitle(root, mCheckTitles[i], mCheckOccurrences[i]);
		if (!check) { ready = false; break; }
		mInitialChecks[i] = check.state == NSControlStateValueOn;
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
		} else [timer invalidate];
	}
}
-(void)dealloc {
	for (NSUInteger i = 0; i < 3; ++i) [mPopupTags[i] release];
	for (NSUInteger i = 0; i < 8; ++i) [mCheckTitles[i] release];
	[super dealloc];
}
@end

@interface ATVirtFATConfigAutomation : NSObject {
@public
	NSString *mPath;
	NSString *mStartDirectory;
	NSInteger mPhase;
	NSInteger mTicks;
	BOOL mOpened;
	BOOL mTimedOut;
	BOOL mSawRequiredError;
	BOOL mSawPathUpdate;
	BOOL mSawDirectoryOnlyPanel;
	BOOL mSawBrowseTarget;
	NSTimer *mTimer;
	NSInteger mPanelReadyTicks;
	NSString *mActualPanelPath;
	NSString *mActualFieldPath;
	NSString *mPickedURLPath;
	NSString *mOriginalRawPath;
	NSOpenPanel *mObservedPanel;
	NSWindow *mParentWindow;
	BOOL mAppliedSelection;
	BOOL mParentVisible;
	BOOL mParentIsModal;
	BOOL mSawUnchangedPath;
	BOOL mIgnoredInvalidSelection;
	BOOL mCancelAfterSelection;
}
-(void)runRequired:(NSTimer *)timer;
-(void)runPicker:(NSTimer *)timer;
-(void)runSelection:(NSTimer *)timer;
-(void)clickMainOK:(id)sender;
-(void)clickMainCancel:(id)sender;
-(void)clickErrorOK:(id)sender;
-(void)clickBrowse:(id)sender;
-(void)cancelPicker:(id)sender;
-(void)dealloc;
@end

@implementation ATVirtFATConfigAutomation
-(void)clickMainOK:(id)sender {
	NSButton *button = FindButtonWithTitle(NSApp.modalWindow.contentView, @"OK");
	if (mPhase == 3 || mPhase == 4) [mTimer invalidate];
	if (mPhase == 4) mPhase = 5;
	if (button) [button performClick:nil];
}
-(void)clickMainCancel:(id)sender {
	if (mPhase == 4) mPhase = 5;
	[mTimer invalidate];
	NSButton *button = FindButtonWithTitle(NSApp.modalWindow.contentView, @"Cancel");
	if (button) [button performClick:nil];
}
-(void)clickErrorOK:(id)sender {
	NSButton *button = FindButtonWithTitle(NSApp.modalWindow.contentView, @"OK");
	if (button) [button performClick:nil];
}
-(void)clickBrowse:(id)sender {
	[sender performClick:nil];
}
-(void)cancelPicker:(id)sender {
	NSWindow *window = NSApp.modalWindow;
	if ([window isKindOfClass:NSOpenPanel.class]) [(NSOpenPanel *)window cancel:nil];
}
-(void)runRequired:(NSTimer *)timer {
	mTimer = timer;
	++mTicks;
	NSWindow *window = NSApp.modalWindow;
	if (window && ContainsText(window.contentView, @"Check the entered values")) {
		mSawRequiredError = YES;
		if (mPhase == 1) {
			mPhase = 2;
			[self performSelector:@selector(clickErrorOK:) withObject:nil afterDelay:0.01 inModes:@[ NSRunLoopCommonModes, NSModalPanelRunLoopMode, NSDefaultRunLoopMode ]];
		}
	} else if (window && mPhase == 0) {
		mOpened = YES;
		mPhase = 1;
		[self performSelector:@selector(clickMainOK:) withObject:nil afterDelay:0.01 inModes:@[ NSRunLoopCommonModes, NSModalPanelRunLoopMode, NSDefaultRunLoopMode ]];
	} else if (window && mPhase == 2) {
		NSTextField *field = (NSTextField *)FindTaggedView(window.contentView, @"path");
		if ([field isKindOfClass:NSTextField.class]) {
			field.stringValue = mPath ?: @"";
			mPhase = 3;
			[self performSelector:@selector(clickMainOK:) withObject:nil afterDelay:0.01 inModes:@[ NSRunLoopCommonModes, NSModalPanelRunLoopMode, NSDefaultRunLoopMode ]];
		}
	}
	if (mTicks > 500) {
		mTimedOut = YES;
		if (window && ContainsText(window.contentView, @"Check the entered values")) {
			if (NSButton *ok = FindButtonWithTitle(window.contentView, @"OK")) [ok performClick:nil];
		} else if (window) {
			if (NSButton *cancel = FindButtonWithTitle(window.contentView, @"Cancel")) {
				[timer invalidate];
				[cancel performClick:nil];
			}
		}
	}
}
-(void)runPicker:(NSTimer *)timer {
	mTimer = timer;
	++mTicks;
	NSWindow *window = NSApp.modalWindow;
	if ([window isKindOfClass:NSOpenPanel.class]) {
		NSOpenPanel *panel = (NSOpenPanel *)window;
		if (mObservedPanel != panel) {
			[mObservedPanel release];
			mObservedPanel = [panel retain];
		}
		[mActualPanelPath release];
		mActualPanelPath = [panel.directoryURL.path copy];
		if (mPhase == 1) {
			mSawDirectoryOnlyPanel = panel.canChooseDirectories && !panel.canChooseFiles && !panel.allowsMultipleSelection;
			if (SameOwnedDirectory(panel.directoryURL.path, mPath) && ++mPanelReadyTicks >= 2) {
				mPhase = 2;
				[self performSelector:@selector(cancelPicker:) withObject:nil afterDelay:0.01 inModes:@[ NSRunLoopCommonModes, NSModalPanelRunLoopMode, NSDefaultRunLoopMode ]];
			}
		}
	} else if (window && mPhase == 0) {
		mParentWindow = [window retain];
		NSButton *browse = FindButtonWithTitle(window.contentView, @"Browse…");
		mSawBrowseTarget = browse && browse.action == @selector(browse:);
		if (mSawBrowseTarget) {
			mOpened = YES;
			mPhase = 1;
			[self performSelector:@selector(clickBrowse:) withObject:browse afterDelay:0.01 inModes:@[ NSRunLoopCommonModes, NSModalPanelRunLoopMode, NSDefaultRunLoopMode ]];
		}
	} else if (window && mPhase == 2) {
		mParentVisible = mParentWindow.visible;
		mParentIsModal = NSApp.modalWindow == mParentWindow;
		NSTextField *field = (NSTextField *)FindTaggedView(window.contentView, @"path");
		if ([field isKindOfClass:NSTextField.class]) {
			mActualFieldPath = [field.stringValue copy];
			mSawUnchangedPath = [field.stringValue isEqualToString:mOriginalRawPath];
			mPhase = 4;
			[self performSelector:@selector(clickMainCancel:) withObject:nil afterDelay:0.01 inModes:@[ NSRunLoopCommonModes, NSModalPanelRunLoopMode, NSDefaultRunLoopMode ]];
		}
	}
	if (mTicks > 500) {
		mTimedOut = YES;
		if ([window isKindOfClass:NSOpenPanel.class]) [(NSOpenPanel *)window cancel:nil];
		else if (NSButton *cancel = FindButtonWithTitle(window.contentView, @"Cancel")) {
			[timer invalidate];
			[cancel performClick:nil];
		}
	}
}
-(void)runSelection:(NSTimer *)timer {
	mTimer = timer;
	++mTicks;
	NSWindow *window = NSApp.modalWindow;
	if (window && mPhase == 0) {
		mOpened = YES;
		NSButton *browse = FindButtonWithTitle(window.contentView, @"Browse…");
		NSTextField *field = (NSTextField *)FindTaggedView(window.contentView, @"path");
		id target = browse.target;
		mSawBrowseTarget = browse && browse.action == @selector(browse:) && [target respondsToSelector:@selector(applySelection:)];
		if (mSawBrowseTarget && [field isKindOfClass:NSTextField.class]) {
			// AppKit does not support programmatic OK on modern file panels.
			// Test our URL callback separately from the real panel's Cancel path.
			[target applySelection:nil];
			[target applySelection:[NSURL URLWithString:@"https://example.invalid/folder"]];
			mIgnoredInvalidSelection = [field.stringValue isEqualToString:mOriginalRawPath];
			NSURL *url = [NSURL fileURLWithPath:mPath isDirectory:YES].URLByStandardizingPath.URLByResolvingSymlinksInPath;
			mPickedURLPath = [url.path copy];
			[target applySelection:url];
			mAppliedSelection = YES;
			mActualFieldPath = [field.stringValue copy];
			mSawPathUpdate = [field.stringValue isEqualToString:mPickedURLPath] &&
				![field.stringValue isEqualToString:mOriginalRawPath] && SameOwnedDirectory(field.stringValue, mPath);
			mParentVisible = window.visible;
			mParentIsModal = NSApp.modalWindow == window;
			mPhase = 4;
			[self performSelector:mCancelAfterSelection ? @selector(clickMainCancel:) : @selector(clickMainOK:) withObject:nil afterDelay:0.01 inModes:@[ NSRunLoopCommonModes, NSModalPanelRunLoopMode, NSDefaultRunLoopMode ]];
		}
	}
	if (mTicks > 500) {
		mTimedOut = YES;
		if (NSButton *cancel = FindButtonWithTitle(window.contentView, @"Cancel")) {
			[timer invalidate];
			[cancel performClick:nil];
		}
	}
}
-(void)dealloc {
	[mPath release];
	[mStartDirectory release];
	[mOriginalRawPath release];
	[mActualPanelPath release];
	[mActualFieldPath release];
	[mPickedURLPath release];
	[mObservedPanel release];
	[mParentWindow release];
	[NSObject cancelPreviousPerformRequestsWithTarget:self];
	[super dealloc];
}
@end

bool ATTestAltirraAMDCMacSwitchesAndSettings(ATPortableTestContext& context) {
	@autoreleasepool {
		ConfigFixture f;
		ATPropertySet props;
		ATAMDCConfigAutomation *automation = [[ATAMDCConfigAutomation alloc] init];
		automation->mPopupTags[0] = [@"switches" copy]; automation->mPopupIndices[0] = 3;
		automation->mPopupTags[1] = [@"extdrive0" copy]; automation->mPopupIndices[1] = 1;
		automation->mPopupTags[2] = [@"extdrive1" copy]; automation->mPopupIndices[2] = 2;
		automation->mPopupCount = 3;
		NSString *labels[] = { @"SW1: Default to SD", @"SW2: Default to SD", @"SW3: Default to SD", @"SW4: Default to SD", @"SW7: Assign drive IDs to internal drives first", @"SW8: DOS 3.0 1050 compatibility mode", @"Diagnostic test jumper enabled", @"Enable (AMDC-II)" };
		const BOOL values[] = { YES, YES, NO, YES, NO, YES, YES, YES };
		for (NSUInteger i = 0; i < 8; ++i) {
			automation->mCheckTitles[i] = [labels[i] copy];
			automation->mCheckOccurrences[i] = 0;
			automation->mCheckValues[i] = values[i];
		}
		automation->mCheckCount = 8;
		const bool accepted = RunConfigurer(f.Manager(), "diskdriveamdc", props, automation, @selector(run:));
		AT_PORTABLE_TEST_ASSERT(context, accepted && automation->mOpened && !automation->mTimedOut);
		AT_PORTABLE_TEST_ASSERT(context, automation->mInitialIndices[0] == 0 && automation->mInitialIndices[1] == 0 && automation->mInitialIndices[2] == 0);
		AT_PORTABLE_TEST_ASSERT(context, automation->mInitialChecks[0] == NO && automation->mInitialChecks[1] == NO && automation->mInitialChecks[2] == NO && automation->mInitialChecks[3] == NO && automation->mInitialChecks[4] == YES && automation->mInitialChecks[5] == NO && automation->mInitialChecks[6] == NO && automation->mInitialChecks[7] == NO);
		AT_PORTABLE_TEST_ASSERT(context, props.GetUint32("switches") == 0x1BB && props.GetBool("drive2") && props.GetUint32("extdrive0") == 1 && props.GetUint32("extdrive1") == 2);
		auto device = f.app->GetDevicesUI().AddDevice("diskdriveamdc", props);
		AT_PORTABLE_TEST_ASSERT(context, device);
		ATPropertySet actual;
		device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context, actual.GetUint32("switches") == 0x1BB && actual.GetBool("drive2") && actual.GetUint32("extdrive0") == 1 && actual.GetUint32("extdrive1") == 2);

		ATPropertySet cancelledProps;
		cancelledProps.SetUint32("switches", 0x40);
		cancelledProps.SetBool("drive2", false);
		cancelledProps.SetString("unrelated", L"keep on cancel");
		automation->mPopupIndices[0] = 2;
		automation->mPopupIndices[1] = 2;
		automation->mPopupIndices[2] = 1;
		for (NSUInteger i = 0; i < 8; ++i) automation->mCheckValues[i] = !values[i];
		automation->mCancel = YES;
		automation->mOpened = NO; automation->mTimedOut = NO; automation->mTicks = 0;
		const bool cancelled = RunConfigurer(f.Manager(), "diskdriveamdc", cancelledProps, automation, @selector(run:));
		AT_PORTABLE_TEST_ASSERT(context, !cancelled && automation->mOpened && !automation->mTimedOut);
		AT_PORTABLE_TEST_ASSERT(context, cancelledProps.GetUint32("switches") == 0x40 && !cancelledProps.GetBool("drive2") && IsEqualString(cancelledProps, "unrelated", @"keep on cancel"));
		[automation release];
	}
	return true;
}

bool ATTestAltirraVirtFATMacRequiredPathAndDevices(ATPortableTestContext& context) {
	@autoreleasepool {
		TempDirectory root;
		NSString *unicodePath = [root.path stringByAppendingPathComponent:@"vfat-zażółć"];
		[[NSFileManager defaultManager] createDirectoryAtPath:unicodePath withIntermediateDirectories:YES attributes:nil error:nil];
		ConfigFixture f;
		ATPropertySet props;
		ATVirtFATConfigAutomation *automation = [[ATVirtFATConfigAutomation alloc] init];
		automation->mPath = [unicodePath copy];
		const bool accepted = RunConfigurer(f.Manager(), "hdvirtfat16", props, automation, @selector(runRequired:));
		AT_VFAT_AUTOMATION_ASSERT(context, automation, accepted && automation->mOpened && !automation->mTimedOut && automation->mSawRequiredError && automation->mPhase == 3);
		AT_PORTABLE_TEST_ASSERT(context, IsEqualString(props, "path", unicodePath));
		const char *tags[] = { "hdvirtfat16", "hdvirtfat32", "hdvirtsdfs" };
		for (const char *tag : tags) {
			auto device = f.app->GetDevicesUI().AddDevice(tag, props);
			AT_PORTABLE_TEST_ASSERT(context, device);
			ATPropertySet actual;
			device->GetSettings(actual);
			AT_PORTABLE_TEST_ASSERT(context, IsEqualString(actual, "path", unicodePath));
		}
		[automation release];
	}
	return true;
}

bool ATTestAltirraGenericDirectoryPickerMac(ATPortableTestContext& context) {
	@autoreleasepool {
		TempDirectory root;
		NSString *selectedPath = [root.path stringByAppendingPathComponent:@"folder-zażółć"];
		[[NSFileManager defaultManager] createDirectoryAtPath:selectedPath withIntermediateDirectories:YES attributes:nil error:nil];
		NSString *key = [NSString stringWithFormat:@"Altirra.GenericConfig.Directory.%u", 0x76666174];
		DefaultsRestore restore(key);
		ConfigFixture f(true);
		NSString *originalRawPath = [selectedPath stringByAppendingString:@"/./"];
		const VDStringW originalWidePath = root.WidePath(originalRawPath);
		ATPropertySet props;
		props.SetString("path", originalWidePath.c_str());
		props.SetString("other", L"leave alone");

		// Exercise the real system panel's configuration and cancellation.
		ATVirtFATConfigAutomation *automation = [[ATVirtFATConfigAutomation alloc] init];
		automation->mPath = [selectedPath copy];
		automation->mOriginalRawPath = [originalRawPath copy];
		const bool cancelled = RunConfigurer(f.Manager(), "hdvirtfat16", props, automation, @selector(runPicker:));
		AT_VFAT_AUTOMATION_ASSERT(context, automation, !cancelled && automation->mOpened && !automation->mTimedOut && automation->mSawBrowseTarget && automation->mSawDirectoryOnlyPanel && automation->mSawUnchangedPath && automation->mParentVisible && automation->mParentIsModal && automation->mPhase == 5);
		AT_PORTABLE_TEST_ASSERT(context, IsEqualString(props, "path", originalRawPath) && IsEqualString(props, "other", @"leave alone"));
		id afterCancel = [NSUserDefaults.standardUserDefaults objectForKey:key];
		AT_PORTABLE_TEST_ASSERT(context, afterCancel == restore.oldValue || [afterCancel isEqual:restore.oldValue]);
		[automation release];

		// Exercise our selection callback, then both parent-dialog decisions.
		for (bool cancel : { true, false }) {
			automation = [[ATVirtFATConfigAutomation alloc] init];
			automation->mPath = [selectedPath copy];
			automation->mOriginalRawPath = [originalRawPath copy];
			automation->mCancelAfterSelection = cancel;
			const bool accepted = RunConfigurer(f.Manager(), "hdvirtfat16", props, automation, @selector(runSelection:));
			AT_VFAT_AUTOMATION_ASSERT(context, automation, accepted == !cancel && automation->mOpened && !automation->mTimedOut && automation->mSawBrowseTarget && automation->mAppliedSelection && automation->mIgnoredInvalidSelection && automation->mSawPathUpdate && automation->mParentVisible && automation->mParentIsModal && automation->mPhase == 5);
			AT_PORTABLE_TEST_ASSERT(context, IsEqualString(props, "path", cancel ? originalRawPath : automation->mPickedURLPath));
			AT_PORTABLE_TEST_ASSERT(context, IsEqualString(props, "other", @"leave alone"));
			AT_PORTABLE_TEST_ASSERT(context, [[NSUserDefaults.standardUserDefaults stringForKey:key] isEqualToString:automation->mPickedURLPath]);
			[automation release];
		}
	}
	return true;
}
