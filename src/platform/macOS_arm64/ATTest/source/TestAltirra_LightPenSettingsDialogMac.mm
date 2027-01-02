#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <lightpensettings.h>
#include <lightpensettings_macos.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>

namespace {
struct RegistryScope {
	IVDRegistryProvider *mpPrevious=VDGetRegistryProvider();
	VDStringA mPreviousKey {VDRegistryAppKey::getDefaultKey()};
	VDRegistryProviderMemory mProvider;
	RegistryScope() { VDSetRegistryProvider(&mProvider); VDRegistryAppKey::setDefaultKey("LightPenSettingsDialogMacTests"); }
	~RegistryScope() { VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mpPrevious); }
};
struct Fixture {
	RegistryScope mRegistry;
	vdrefptr<ATMacApplication> mpApp=ATCreateMacApplication();
	Fixture() { [NSApplication sharedApplication]; }
	bool Create(bool allowFilePanels=true) {
		ATMacApplicationOptions options; options.observeApplicationActivity=false; options.visible=true;
		options.runTimer=false; options.persistPreferences=false; options.muted=true; options.allowFilePanels=allowFilePanels;
		mpApp->Create(options);
		return mpApp->GetWindow().IsValid();
	}
	~Fixture() { if(mpApp) mpApp->Destroy(); }
};
NSView *FindLightPenView(NSView *view,NSString *identifier) {
	if([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(NSView *found=FindLightPenView(child,identifier)) return found;
	return nil;
}
NSWindow *FindLightPenDialog() {
	for(NSWindow *window in NSApp.windows)
		if(window.visible && [window.identifier isEqualToString:@"altirra.lightpen.settings"]) return window;
	return nil;
}
ATLightPenSettings Settings(int32 gunX,int32 gunY,int32 penX,int32 penY,ATLightPenNoiseMode noise) {
	ATLightPenSettings value; value.mGunAdjust=vdint2(gunX,gunY); value.mPenAdjust=vdint2(penX,penY); value.mNoiseMode=noise; return value;
}
bool SameSettings(const ATLightPenSettings& a,const ATLightPenSettings& b) {
	return a.mGunAdjust==b.mGunAdjust && a.mPenAdjust==b.mPenAdjust && a.mNoiseMode==b.mNoiseMode;
}
}

@interface LightPenSettingsDialogDriver : NSObject {
@public
	NSUInteger mScenario;
	NSUInteger mPhase;
	NSUInteger mTicks;
	BOOL mbDone;
	BOOL mbFailed;
	BOOL mbAccepted;
	ATMacApplication *mpApplication;
	ATLightPenSettings mOriginal;
	ATLightPenSettings mExpected;
}
-(void)tick:(NSTimer *)timer;
-(void)fail:(NSTimer *)timer;
@end

@implementation LightPenSettingsDialogDriver
-(void)fail:(NSTimer *)timer {
	mbFailed=YES; mbDone=YES; [timer invalidate];
	if(NSApp.modalWindow) [NSApp stopModalWithCode:NSModalResponseCancel];
}
-(void)tick:(NSTimer *)timer {
	if(++mTicks>600) { [self fail:timer]; return; }
	NSWindow *window=FindLightPenDialog();
	if(!window) return;
	if(mScenario==2) {
		mbDone=YES; [timer invalidate]; mpApplication->Destroy(); return;
	}
	if(mScenario==3) {
		mbDone=YES; [timer invalidate]; [(NSWindow *)mpApplication->GetWindow().GetWindowHandle() close]; return;
	}
	if(mPhase==0) {
		const char *ids[]={"altirra.lightpen.gunX","altirra.lightpen.gunY","altirra.lightpen.penX","altirra.lightpen.penY",
			"altirra.lightpen.gunX.Stepper","altirra.lightpen.gunY.Stepper","altirra.lightpen.penX.Stepper","altirra.lightpen.penY.Stepper",
			"altirra.lightpen.noiseMode","altirra.lightpen.validation","altirra.lightpen.ok","altirra.lightpen.cancel"};
		[window.contentView layoutSubtreeIfNeeded];
		for(const char *id:ids) {
			NSView *view=FindLightPenView(window.contentView,[NSString stringWithUTF8String:id]);
			if(!view || view.hiddenOrHasHiddenAncestor) { [self fail:timer]; return; }
			const NSRect frame=[view convertRect:view.bounds toView:window.contentView];
			const bool validation=[view.identifier isEqualToString:@"altirra.lightpen.validation"];
			if((NSIsEmptyRect(frame) && !validation) || (!NSIsEmptyRect(frame) && !NSContainsRect(NSInsetRect(window.contentView.bounds,-1,-1),frame))) { [self fail:timer]; return; }
		}
		if(mScenario==0) {
			NSStepper *gunX=(NSStepper *)FindLightPenView(window.contentView,@"altirra.lightpen.gunX.Stepper");
			NSStepper *gunY=(NSStepper *)FindLightPenView(window.contentView,@"altirra.lightpen.gunY.Stepper");
			if(gunX.minValue!=-64 || gunX.maxValue!=64 || gunY.minValue!=-64 || gunY.maxValue!=64 || gunX.increment!=1 || gunY.increment!=1) { [self fail:timer]; return; }
			NSTextField *x=(NSTextField *)FindLightPenView(window.contentView,@"altirra.lightpen.gunX");
			NSTextField *y=(NSTextField *)FindLightPenView(window.contentView,@"altirra.lightpen.gunY");
			NSStepper *penY=(NSStepper *)FindLightPenView(window.contentView,@"altirra.lightpen.penY.Stepper");
			NSTextField *penYField=(NSTextField *)FindLightPenView(window.contentView,@"altirra.lightpen.penY");
			x.stringValue=@"5"; y.stringValue=@"64"; penYField.stringValue=@"-64";
			gunX.doubleValue=-4; [NSApp sendAction:gunX.action to:gunX.target from:gunX];
			gunY.doubleValue=-63; [NSApp sendAction:gunY.action to:gunY.target from:gunY];
			penY.doubleValue=63; [NSApp sendAction:penY.action to:penY.target from:penY];
			if(![x.stringValue isEqualToString:@"6"] || ![y.stringValue isEqualToString:@"63"] || ![penYField.stringValue isEqualToString:@"-63"]) { [self fail:timer]; return; }
			// Return to each endpoint and move away again using the real stepper
			// action. Its bounded internal value must keep the vertical direction.
			gunY.doubleValue=-64; [NSApp sendAction:gunY.action to:gunY.target from:gunY];
			penY.doubleValue=64; [NSApp sendAction:penY.action to:penY.target from:penY];
			if(![y.stringValue isEqualToString:@"64"] || gunY.doubleValue!=-64 || ![penYField.stringValue isEqualToString:@"-64"] || penY.doubleValue!=64) { [self fail:timer]; return; }
			gunY.doubleValue=-63; [NSApp sendAction:gunY.action to:gunY.target from:gunY];
			penY.doubleValue=63; [NSApp sendAction:penY.action to:penY.target from:penY];
			if(![y.stringValue isEqualToString:@"63"] || ![penYField.stringValue isEqualToString:@"-63"]) { [self fail:timer]; return; }

			[(NSPopUpButton *)FindLightPenView(window.contentView,@"altirra.lightpen.noiseMode") selectItemAtIndex:2];
			mbDone=YES; [timer invalidate]; [(NSButton *)FindLightPenView(window.contentView,@"altirra.lightpen.cancel") performClick:nil];
			return;
		}
		if(mScenario==1) {
			NSTextField *gunX=(NSTextField *)FindLightPenView(window.contentView,@"altirra.lightpen.gunX");
			((NSTextField *)FindLightPenView(window.contentView,@"altirra.lightpen.gunY")).stringValue=@"-2147483648";
			((NSTextField *)FindLightPenView(window.contentView,@"altirra.lightpen.penX")).stringValue=@"1234567890";
			((NSTextField *)FindLightPenView(window.contentView,@"altirra.lightpen.penY")).stringValue=@"-1234567890";
			gunX.stringValue=@"2147483648";
			[(NSPopUpButton *)FindLightPenView(window.contentView,@"altirra.lightpen.noiseMode") selectItemAtIndex:2];
			[(NSButton *)FindLightPenView(window.contentView,@"altirra.lightpen.ok") performClick:nil];
			NSTextField *validation=(NSTextField *)FindLightPenView(window.contentView,@"altirra.lightpen.validation");
			if(validation.stringValue.length==0 || ![validation.stringValue containsString:@"Light gun horizontal"]
				|| !SameSettings(mpApplication->GetLightPenSettings(),mOriginal)) { [self fail:timer]; return; }
			mPhase=1;
			return;
		}
		return;
	}
	if(mScenario==1 && mPhase==1) {
			NSTextField *activeField=(NSTextField *)FindLightPenView(window.contentView,@"altirra.lightpen.gunX");
			[window makeFirstResponder:activeField];
			NSText *fieldEditor=(NSText *)[window fieldEditor:YES forObject:activeField];
			fieldEditor.string=@"2147483647";
		[(NSButton *)FindLightPenView(window.contentView,@"altirra.lightpen.ok") performClick:nil];
		mbAccepted=YES; mbDone=YES; [timer invalidate];
	}
}
@end

namespace {
bool RunLightPenSettingsDialog(ATMacApplication& app,LightPenSettingsDialogDriver *driver) {
	NSTimer *timer=[NSTimer timerWithTimeInterval:0.01 target:driver selector:@selector(tick:) userInfo:nil repeats:YES];
	for(NSRunLoopMode mode in @[NSRunLoopCommonModes,NSModalPanelRunLoopMode,NSDefaultRunLoopMode]) [NSRunLoop.mainRunLoop addTimer:timer forMode:mode];
	const bool result=ATUIShowMacLightPenSettingsDialog(app);
	[timer invalidate];
	return result;
}
}

bool ATTestAltirraLightPenSettingsMacStagingCancelAndSteppers(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create());
		const ATLightPenSettings original=Settings(-5,64,9,-64,ATLightPenNoiseMode::Low);
		AT_PORTABLE_TEST_ASSERT(context,f.mpApp->SetLightPenSettings(original));
		LightPenSettingsDialogDriver *driver=[[[LightPenSettingsDialogDriver alloc] init] autorelease];
		driver->mScenario=0; driver->mpApplication=f.mpApp; driver->mOriginal=original;
		AT_PORTABLE_TEST_ASSERT(context,!RunLightPenSettingsDialog(*f.mpApp,driver));
		AT_PORTABLE_TEST_ASSERT(context,driver->mbDone && !driver->mbFailed && SameSettings(f.mpApp->GetLightPenSettings(),original));
	}
	return true;
}

bool ATTestAltirraLightPenSettingsMacValidationAndApply(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create());
		const ATLightPenSettings original=Settings(-3,4,5,-6,ATLightPenNoiseMode::Low);
		AT_PORTABLE_TEST_ASSERT(context,f.mpApp->SetLightPenSettings(original));
		LightPenSettingsDialogDriver *driver=[[[LightPenSettingsDialogDriver alloc] init] autorelease];
		driver->mScenario=1; driver->mpApplication=f.mpApp; driver->mOriginal=original;
		driver->mExpected=Settings(INT32_MAX,INT32_MIN,1234567890,-1234567890,ATLightPenNoiseMode::High);
		AT_PORTABLE_TEST_ASSERT(context,RunLightPenSettingsDialog(*f.mpApp,driver));
		AT_PORTABLE_TEST_ASSERT(context,driver->mbDone && driver->mbAccepted && !driver->mbFailed);
		AT_PORTABLE_TEST_ASSERT(context,SameSettings(f.mpApp->GetLightPenSettings(),driver->mExpected));
	}
	return true;
}

bool ATTestAltirraLightPenSettingsMacDestroyAndParentClose(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture disabled; AT_PORTABLE_TEST_ASSERT(context,disabled.Create(false));
		const ATLightPenSettings disabledInitial=Settings(11,-12,13,-14,ATLightPenNoiseMode::High);
		AT_PORTABLE_TEST_ASSERT(context,disabled.mpApp->SetLightPenSettings(disabledInitial));
		AT_PORTABLE_TEST_ASSERT(context,!ATUIShowMacLightPenSettingsDialog(*disabled.mpApp));
		AT_PORTABLE_TEST_ASSERT(context,SameSettings(disabled.mpApp->GetLightPenSettings(),disabledInitial));
		Fixture destroyed; AT_PORTABLE_TEST_ASSERT(context,destroyed.Create());
		const ATLightPenSettings original=Settings(1,2,3,4,ATLightPenNoiseMode::None);
		AT_PORTABLE_TEST_ASSERT(context,destroyed.mpApp->SetLightPenSettings(original));
		LightPenSettingsDialogDriver *destroyDriver=[[[LightPenSettingsDialogDriver alloc] init] autorelease];
		destroyDriver->mScenario=2; destroyDriver->mpApplication=destroyed.mpApp;
		AT_PORTABLE_TEST_ASSERT(context,!RunLightPenSettingsDialog(*destroyed.mpApp,destroyDriver));
		AT_PORTABLE_TEST_ASSERT(context,destroyDriver->mbDone && !destroyed.mpApp->GetWindow().IsValid());
		Fixture parent; AT_PORTABLE_TEST_ASSERT(context,parent.Create());
		AT_PORTABLE_TEST_ASSERT(context,parent.mpApp->SetLightPenSettings(original));
		LightPenSettingsDialogDriver *parentDriver=[[[LightPenSettingsDialogDriver alloc] init] autorelease];
		parentDriver->mScenario=3; parentDriver->mpApplication=parent.mpApp;
		AT_PORTABLE_TEST_ASSERT(context,!RunLightPenSettingsDialog(*parent.mpApp,parentDriver));
		AT_PORTABLE_TEST_ASSERT(context,parentDriver->mbDone);
	}
	return true;
}
