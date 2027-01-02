#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <bootsettings_macos.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>

namespace {
struct BootSettingsRegistryScope {
	IVDRegistryProvider *mpPrevious=VDGetRegistryProvider();
	VDStringA mPreviousKey {VDRegistryAppKey::getDefaultKey()};
	VDRegistryProviderMemory mProvider;
	BootSettingsRegistryScope() { VDSetRegistryProvider(&mProvider); VDRegistryAppKey::setDefaultKey("BootSettingsNativeTests"); }
	~BootSettingsRegistryScope() { VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mpPrevious); }
};
struct BootSettingsAppFixture {
	BootSettingsRegistryScope mRegistry;
	vdrefptr<ATMacApplication> mpApp=ATCreateMacApplication();
	BootSettingsAppFixture() { [NSApplication sharedApplication]; }
	~BootSettingsAppFixture() { if(mpApp) mpApp->Destroy(); }
	bool Create(bool allowFilePanels=true) { ATMacApplicationOptions o; o.observeApplicationActivity=false; o.visible=true; o.runTimer=false; o.persistPreferences=false; o.muted=true; o.allowFilePanels=allowFilePanels; mpApp->Create(o); return mpApp->GetWindow().IsValid(); }
};
NSView *FindBootView(NSView *view,NSString *identifier) {
	if ([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(NSView *found=FindBootView(child,identifier)) return found;
	return nil;
}
NSWindow *FindBootWindow() {
	for(NSWindow *window in NSApp.windows) if(window.visible && FindBootView(window.contentView,@"altirra.boot.programLoadMode")) return window;
	return nil;
}
NSButton *FindBootButton(NSView *view,NSString *identifier) {
	if([view isKindOfClass:NSButton.class] && [view.identifier isEqualToString:identifier]) return (NSButton *)view;
	for(NSView *child in view.subviews) if(NSButton *button=FindBootButton(child,identifier)) return button;
	return nil;
}
}

@interface BootSettingsDialogDriver : NSObject {
@public
	NSUInteger phase;
	NSUInteger timerTicks;
	BOOL done;
	BOOL failed;
	BOOL destroyApplication;
	BOOL closeParentWindow;
	ATMacApplication *mpApplication;
	uint64 initialTick;
	uint32 initialColdStart;
	uint16 initialPC;
	BOOL initialRunning;
}
-(void)tick:(NSTimer *)timer;
-(void)fail:(NSTimer *)timer;
@end
@implementation BootSettingsDialogDriver
-(void)fail:(NSTimer *)timer {
	failed=YES; done=YES; [timer invalidate];
	if(NSApp.modalWindow) [NSApp stopModalWithCode:NSModalResponseCancel];
}
-(void)tick:(NSTimer *)timer {
	if(++timerTicks>600) { [self fail:timer]; return; }
	NSWindow *window=FindBootWindow();
	if(!window) return;
	ATMacApplication *app=mpApplication;
	if(destroyApplication) { done=YES; [timer invalidate]; app->Destroy(); return; }
	if(closeParentWindow) { done=YES; [timer invalidate]; [(NSWindow *)app->GetWindow().GetWindowHandle() close]; return; }
	if(phase==0) {
		initialTick=app->GetSimulator().GetScheduler()->GetTick64(); initialColdStart=app->GetSimulator().GetColdStartId(); initialPC=app->GetSimulator().GetCPU().GetPC(); initialRunning=app->GetSimulator().IsRunning();
		const char *ids[]={"altirra.boot.unloadCartridges","altirra.boot.unloadDisks","altirra.boot.unloadTapes","altirra.boot.randomizeTiming","altirra.boot.currentSeed","altirra.boot.nextSeed","altirra.boot.seedEdit","altirra.boot.useSeed","altirra.boot.validation","altirra.boot.close"};
		for(const char *id:ids) if(!FindBootView(window.contentView,[NSString stringWithUTF8String:id])) { [self fail:timer]; return; }
		NSPopUpButton *mode=(NSPopUpButton *)FindBootView(window.contentView,@"altirra.boot.programLoadMode");
		if(!mode || mode.numberOfItems!=4) { [self fail:timer]; return; }
		[mode selectItemAtIndex:2]; [mode.target performSelector:mode.action withObject:mode];
		NSButton *disk=FindBootButton(window.contentView,@"altirra.boot.unloadDisks"); disk.state=NSControlStateValueOff; [disk.target performSelector:disk.action withObject:disk];
		NSButton *random=FindBootButton(window.contentView,@"altirra.boot.randomizeTiming"); random.state=NSControlStateValueOff; [random.target performSelector:random.action withObject:random];
		NSTextField *edit=(NSTextField *)FindBootView(window.contentView,@"altirra.boot.seedEdit"); edit.stringValue=@"0";
		NSButton *use=FindBootButton(window.contentView,@"altirra.boot.useSeed"); [use performClick:nil];
		NSTextField *validation=(NSTextField *)FindBootView(window.contentView,@"altirra.boot.validation"); if(validation.stringValue.length==0) { [self fail:timer]; return; }
		phase=1; return;
	}
	if(phase==1) {
		NSTextField *edit=(NSTextField *)FindBootView(window.contentView,@"altirra.boot.seedEdit"); edit.stringValue=@"12345";
		NSButton *use=FindBootButton(window.contentView,@"altirra.boot.useSeed"); [use performClick:nil];
		NSTextField *next=(NSTextField *)FindBootView(window.contentView,@"altirra.boot.nextSeed");
		if(app->GetSimulator().GetLockedRandomSeed()!=12345 || ![next.stringValue containsString:@"12345"]) { [self fail:timer]; return; }
		phase=2; return;
	}
	if(phase==2) {
		NSButton *use=FindBootButton(window.contentView,@"altirra.boot.useSeed"); [use performClick:nil];
		NSTextField *next=(NSTextField *)FindBootView(window.contentView,@"altirra.boot.nextSeed");
		if(app->GetSimulator().GetLockedRandomSeed()!=0 || ![next.stringValue containsString:@"Auto"]) { [self fail:timer]; return; }
		phase=3; return;
	}
	if(phase==3) {
		NSTextField *edit=(NSTextField *)FindBootView(window.contentView,@"altirra.boot.seedEdit"); edit.stringValue=@"12345";
		NSButton *use=FindBootButton(window.contentView,@"altirra.boot.useSeed"); [use performClick:nil];
		edit.stringValue=@"   "; [use performClick:nil];
		if(app->GetSimulator().GetLockedRandomSeed()!=0) { [self fail:timer]; return; }
		if(app->GetProgramLoadMode()!=kATHLEProgramLoadMode_Type3Poll || (app->GetBootUnloadStorageMask()&kATStorageTypeMask_Disk) || app->IsProgramLaunchDelayRandomized() || app->GetSimulator().GetScheduler()->GetTick64()!=initialTick || app->GetSimulator().GetColdStartId()!=initialColdStart || app->GetSimulator().GetCPU().GetPC()!=initialPC || app->GetSimulator().IsRunning()!=initialRunning) { [self fail:timer]; return; }
		done=YES; [timer invalidate]; [FindBootButton(window.contentView,@"altirra.boot.close") performClick:nil];
	}
}
@end

namespace {
bool RunBootSettingsDialog(ATMacApplication& app,BootSettingsDialogDriver *driver) {
	NSTimer *timer=[NSTimer timerWithTimeInterval:0.01 target:driver selector:@selector(tick:) userInfo:nil repeats:YES];
	for(NSRunLoopMode mode in @[NSRunLoopCommonModes,NSModalPanelRunLoopMode,NSDefaultRunLoopMode]) [NSRunLoop.mainRunLoop addTimer:timer forMode:mode];
	const bool result=ATUIShowMacBootSettingsDialog(app);
	[timer invalidate];
	return result;
}
}

bool ATTestAltirraBootSettingsMacDialogControlsAndSeeds(ATPortableTestContext& context) {
	@autoreleasepool {
		BootSettingsAppFixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create());
		BootSettingsDialogDriver *driver=[[[BootSettingsDialogDriver alloc] init] autorelease]; driver->mpApplication=f.mpApp;
		const bool result=RunBootSettingsDialog(*f.mpApp,driver);
		AT_PORTABLE_TEST_ASSERT(context,result && driver->done && !driver->failed);
		AT_PORTABLE_TEST_ASSERT(context,f.mpApp->GetSimulator().GetLockedRandomSeed()==0);
	}
	return true;
}

bool ATTestAltirraBootSettingsMacDisabledAndDestroyedDialog(ATPortableTestContext& context) {
	@autoreleasepool {
		BootSettingsAppFixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create(false));
		const auto mode=f.mpApp->GetProgramLoadMode(); const uint32 mask=f.mpApp->GetBootUnloadStorageMask();
		AT_PORTABLE_TEST_ASSERT(context,!ATUIShowMacBootSettingsDialog(*f.mpApp));
		AT_PORTABLE_TEST_ASSERT(context,f.mpApp->GetProgramLoadMode()==mode && f.mpApp->GetBootUnloadStorageMask()==mask);
		BootSettingsAppFixture live; AT_PORTABLE_TEST_ASSERT(context,live.Create());
		BootSettingsDialogDriver *driver=[[[BootSettingsDialogDriver alloc] init] autorelease]; driver->mpApplication=live.mpApp; driver->destroyApplication=YES;
		AT_PORTABLE_TEST_ASSERT(context,!RunBootSettingsDialog(*live.mpApp,driver));
		AT_PORTABLE_TEST_ASSERT(context,driver->done && !live.mpApp->GetWindow().IsValid());
		BootSettingsAppFixture parentClose; AT_PORTABLE_TEST_ASSERT(context,parentClose.Create());
		BootSettingsDialogDriver *parentDriver=[[[BootSettingsDialogDriver alloc] init] autorelease]; parentDriver->mpApplication=parentClose.mpApp; parentDriver->closeParentWindow=YES;
		AT_PORTABLE_TEST_ASSERT(context,!RunBootSettingsDialog(*parentClose.mpApp,parentDriver));
		AT_PORTABLE_TEST_ASSERT(context,parentDriver->done);
	}
	return true;
}
