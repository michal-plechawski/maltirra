#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <captionsettings_macos.h>
#include <uicaptionupdater.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>
#include <functional>

namespace {
struct CaptionRegistryScope {
	IVDRegistryProvider *mpPrevious=VDGetRegistryProvider();
	VDStringA mPreviousKey {VDRegistryAppKey::getDefaultKey()};
	VDRegistryProviderMemory mProvider;
	CaptionRegistryScope() { VDSetRegistryProvider(&mProvider); VDRegistryAppKey::setDefaultKey("CaptionSettingsNativeTests"); }
	~CaptionRegistryScope() { VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mpPrevious); }
};
struct CaptionAppFixture {
	CaptionRegistryScope mRegistry;
	vdrefptr<ATMacApplication> mpApp=ATCreateMacApplication();
	CaptionAppFixture() { [NSApplication sharedApplication]; }
	~CaptionAppFixture() { if(mpApp) mpApp->Destroy(); }
	bool Create() { ATMacApplicationOptions o; o.observeApplicationActivity=false; o.visible=false; o.runTimer=false; o.persistPreferences=false; o.muted=true; o.allowFilePanels=false; mpApp->Create(o); return mpApp->GetWindow().IsValid(); }
	ATMacApplication& App() { return *mpApp; }
};
NSView *FindCaptionView(NSView *view,NSString *identifier) {
	if([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(NSView *found=FindCaptionView(child,identifier)) return found;
	return nil;
}
NSWindow *FindEditorWindow() {
	for(NSWindow *window in NSApp.windows) if(window.visible && FindCaptionView(window.contentView,@"altirra.caption.template")) return window;
	return nil;
}
NSButton *FindButton(NSView *view,NSString *title) {
	if([view isKindOfClass:NSButton.class] && [((NSButton *)view).title isEqualToString:title]) return (NSButton *)view;
	for(NSView *child in view.subviews) if(NSButton *button=FindButton(child,title)) return button;
	return nil;
}
}
@interface CaptionDialogDriver : NSObject {
@public
	NSUInteger phase;
	BOOL done;
	BOOL failed;
	std::function<void(NSTextView *,NSUInteger)> edit;
	std::function<NSUInteger(NSUInteger)> button;
}
-(void)tick:(NSTimer *)timer;
@end
@implementation CaptionDialogDriver
-(void)tick:(NSTimer *)sender {
	if(done) { [sender invalidate]; return; }
	if(phase==1) {
		for(NSWindow *window in NSApp.windows) {
			if(!window.visible) continue;
			NSButton *continueButton=FindButton(window.contentView,@"Continue Editing");
			if(continueButton) { phase=2; [continueButton performClick:nil]; return; }
		}
		return;
	}
	NSWindow *window=FindEditorWindow();
	if(!window) return;
	NSTextView *view=(NSTextView *)FindCaptionView(window.contentView,@"altirra.caption.template");
	if(!view) { failed=YES; done=YES; [sender invalidate]; return; }
	edit(view,phase);
	const NSUInteger action=button(phase);
	NSString *title=action==0?@"Apply":action==1?@"Cancel":@"Restore Default";
	NSButton *control=FindButton(window.contentView,title);
	if(!control) { failed=YES; done=YES; [sender invalidate]; return; }
	if(phase==0 && action==0) phase=1;
	else if(phase==0 && action==2) phase=2;
	else { done=YES; [sender invalidate]; }
	[control performClick:nil];
}
@end
namespace {
struct CaptionDialogResult { bool completed; bool accepted; };
CaptionDialogResult DriveDialog(ATMacApplication& app,const std::function<void(NSTextView *,NSUInteger)>& edit,const std::function<NSUInteger(NSUInteger)>& button) {
	CaptionDialogDriver *driver=[[[CaptionDialogDriver alloc] init] autorelease]; driver->edit=edit; driver->button=button;
	NSTimer *timer=[NSTimer timerWithTimeInterval:0.01 target:driver selector:@selector(tick:) userInfo:nil repeats:YES];
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
	const bool result=ATUIShowMacCaptionTemplateDialog(app);
	[timer invalidate]; return { !driver->failed && bool(driver->done), result };
}
}

bool ATTestAltirraCaptionSettingsMacTemplateValidation(ATPortableTestContext& context) {
	@autoreleasepool {
		CaptionAppFixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create()); auto& app=f.App();
		AT_PORTABLE_TEST_ASSERT(context,app.GetWindowCaptionTemplate().empty());
		AT_PORTABLE_TEST_ASSERT(context,app.SetWindowCaptionTemplate("\"preserved\""));
		uint32 error=0;
		AT_PORTABLE_TEST_ASSERT(context,!app.SetWindowCaptionTemplate("unknown",&error) && error==0 && app.GetWindowCaptionTemplate()=="\"preserved\"");
		AT_PORTABLE_TEST_ASSERT(context,app.SetWindowCaptionTemplate("\"\u03bb \" hardwareType"));
		AT_PORTABLE_TEST_ASSERT(context,app.GetWindowCaptionTemplate()=="\"\u03bb \" hardwareType");
		AT_PORTABLE_TEST_ASSERT(context,app.SetWindowCaptionTemplate(""));
		AT_PORTABLE_TEST_ASSERT(context,app.GetWindowCaptionTemplate().empty());
	}
	return true;
}

bool ATTestAltirraCaptionSettingsMacDialogValidationAndUnicode(ATPortableTestContext& context) {
	@autoreleasepool {
		CaptionAppFixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create()); auto& app=f.App();
		AT_PORTABLE_TEST_ASSERT(context,app.SetWindowCaptionTemplate("\"kept \" hardwareType"));
		auto result=DriveDialog(app,[](NSTextView *view,NSUInteger phase) { view.string=phase==0?@"unknown":@"\"\u03bb \" hardwareType"; },[](NSUInteger) { return 0; });
		NSWindow *window=(NSWindow *)app.GetWindow().GetWindowHandle();
		AT_PORTABLE_TEST_ASSERT(context,result.completed && result.accepted && app.GetWindowCaptionTemplate()=="\"\u03bb \" hardwareType" && [window.title containsString:@"\u03bb"]);
	}
	return true;
}

bool ATTestAltirraCaptionSettingsMacDialogRestoreAndCancel(ATPortableTestContext& context) {
	@autoreleasepool {
		CaptionAppFixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create()); auto& app=f.App();
		AT_PORTABLE_TEST_ASSERT(context,app.SetWindowCaptionTemplate("\"retained \" hardwareType"));
		auto result=DriveDialog(app,[](NSTextView *,NSUInteger) {},[](NSUInteger phase) { return phase==0?2:1; });
		AT_PORTABLE_TEST_ASSERT(context,result.completed && !result.accepted && app.GetWindowCaptionTemplate()=="\"retained \" hardwareType");
		// Restore Default followed by Apply stores the canonical default as the empty representation.
		result=DriveDialog(app,[](NSTextView *,NSUInteger) {},[](NSUInteger phase) { return phase==0?2:0; });
		AT_PORTABLE_TEST_ASSERT(context,result.completed && result.accepted && app.GetWindowCaptionTemplate().empty());
	}
	return true;
}
