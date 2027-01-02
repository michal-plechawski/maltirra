#import <AppKit/AppKit.h>
#include <bootsettings_macos.h>
#include <application_macos.h>
#include <bootsettings.h>
#include <vd2/system/strutil.h>

namespace {
NSString *SeedCaption(const VDStringW& text) {
	const VDStringA utf8=VDTextWToU8(text);
	return [NSString stringWithUTF8String:utf8.c_str()];
}

}

@interface ATBootSettingsDialogController : NSObject <NSWindowDelegate> {
@public
	vdrefptr<ATMacApplication> mpApplication;
	NSWindow *mpWindow;
	NSPopUpButton *mpLoadMode;
	NSButton *mpUnloadCartridges;
	NSButton *mpUnloadDisks;
	NSButton *mpUnloadTapes;
	NSButton *mpRandomize;
	NSTextField *mpCurrentSeed;
	NSTextField *mpNextSeed;
	NSTextField *mpSeedEdit;
	NSTextField *mpValidation;
	NSTimer *mpLifetimeTimer;
}
-(void)loadModeChanged:(id)sender;
-(void)unloadChanged:(id)sender;
-(void)randomizeChanged:(id)sender;
-(void)applySeed:(id)sender;
-(void)close:(id)sender;
-(void)checkLifetime:(NSTimer *)timer;
-(void)parentWindowWillClose:(NSNotification *)notification;
@end

@implementation ATBootSettingsDialogController
-(BOOL)applicationIsLive {
	return mpApplication && mpApplication->GetWindow().IsValid();
}
-(void)refreshSeedLabels {
	if (![self applicationIsLive]) return;
	ATSimulator& sim=mpApplication->GetSimulator();
	mpCurrentSeed.stringValue=SeedCaption(ATBuildBootCurrentSeedCaption(sim.GetRandomSeed()));
	mpNextSeed.stringValue=SeedCaption(ATBuildBootNextSeedCaption(sim.GetLockedRandomSeed()));
}
-(void)loadModeChanged:(id)sender {
	if (![self applicationIsLive]) return;
	const NSInteger index=mpLoadMode.indexOfSelectedItem;
	static const ATHLEProgramLoadMode modes[]={kATHLEProgramLoadMode_Default,kATHLEProgramLoadMode_DiskBoot,kATHLEProgramLoadMode_Type3Poll,kATHLEProgramLoadMode_Deferred};
	if (index>=0 && index<4) mpApplication->SetProgramLoadMode(modes[index]);
}
-(void)unloadChanged:(id)sender {
	if (![self applicationIsLive]) return;
	uint32 mask=0;
	if (mpUnloadCartridges.state==NSControlStateValueOn) mask|=kATStorageTypeMask_Cartridge;
	if (mpUnloadDisks.state==NSControlStateValueOn) mask|=kATStorageTypeMask_Disk;
	if (mpUnloadTapes.state==NSControlStateValueOn) mask|=kATStorageTypeMask_Tape;
	mpApplication->SetBootUnloadStorageMask(mask);
}
-(void)randomizeChanged:(id)sender {
	if ([self applicationIsLive]) mpApplication->SetProgramLaunchDelayRandomized(mpRandomize.state==NSControlStateValueOn);
}
-(void)applySeed:(id)sender {
	if (![self applicationIsLive]) return;
	const char *bytes=mpSeedEdit.stringValue.UTF8String;
	const VDStringW seedText=VDTextU8ToW(bytes ? bytes : "",-1);
	if (!mpApplication->ApplyBootSeedText(seedText.c_str())) {
		mpValidation.stringValue=@"Enter a positive 32-bit seed, or leave the field blank to use Auto.";
		return;
	}
	mpValidation.stringValue=@"";
	[self refreshSeedLabels];
}
-(void)close:(id)sender { if(NSApp.modalWindow==mpWindow) [NSApp stopModalWithCode:NSModalResponseOK]; [mpWindow orderOut:nil]; }
-(BOOL)windowShouldClose:(id)sender { if(NSApp.modalWindow==mpWindow) [NSApp stopModalWithCode:NSModalResponseCancel]; return YES; }
-(void)checkLifetime:(NSTimer *)timer {
	if (![self applicationIsLive]) { if(NSApp.modalWindow==mpWindow) [NSApp stopModalWithCode:NSModalResponseCancel]; [mpWindow orderOut:nil]; [timer invalidate]; mpLifetimeTimer=nil; }
}
-(void)parentWindowWillClose:(NSNotification *)notification {
	if(NSApp.modalWindow==mpWindow) [NSApp stopModalWithCode:NSModalResponseCancel]; [mpWindow orderOut:nil];
}
-(void)windowWillClose:(NSNotification *)notification {
	if (notification.object==mpWindow && NSApp.modalWindow==mpWindow) [NSApp stopModalWithCode:NSModalResponseCancel];
}
@end

bool ATUIShowMacBootSettingsDialog(ATMacApplication& application) {
	vdrefptr<ATMacApplication> pin(&application);
	if (!pin->GetWindow().IsValid() || !pin->AreFilePanelsAllowed()) return false;
	@autoreleasepool {
		ATBootSettingsDialogController *controller=[[[ATBootSettingsDialogController alloc] init] autorelease];
		controller->mpApplication=pin;
		NSWindow *parent=(NSWindow *)pin->GetWindow().GetWindowHandle();
		if (!parent || !parent.visible) return false;
		NSWindow *window=[[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,430,380) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO] autorelease];
		controller->mpWindow=window; window.delegate=controller; window.title=@"Configure System — Boot"; window.identifier=@"altirra.boot.settings"; window.releasedWhenClosed=NO;
		id closeObserver=[[NSNotificationCenter defaultCenter] addObserverForName:NSWindowWillCloseNotification object:parent queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification *) { [controller parentWindowWillClose:nil]; }];
		NSView *content=window.contentView;
		NSStackView *stack=[NSStackView stackViewWithViews:@[]]; stack.orientation=NSUserInterfaceLayoutOrientationVertical; stack.alignment= NSLayoutAttributeLeading; stack.spacing=8; stack.translatesAutoresizingMaskIntoConstraints=NO; [content addSubview:stack];
		[NSLayoutConstraint activateConstraints:@[[stack.leadingAnchor constraintEqualToAnchor:content.leadingAnchor constant:20],[stack.trailingAnchor constraintEqualToAnchor:content.trailingAnchor constant:-20],[stack.topAnchor constraintEqualToAnchor:content.topAnchor constant:18]]];
		NSPopUpButton *mode=[[[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO] autorelease]; mode.identifier=@"altirra.boot.programLoadMode"; [mode addItemsWithTitles:@[@"Default",@"Disk boot",@"Type 3 poll",@"Deferred"]]; mode.target=controller; mode.action=@selector(loadModeChanged:); controller->mpLoadMode=mode;
		[stack addArrangedSubview:[NSTextField labelWithString:@"Program load mode"]]; [stack addArrangedSubview:mode];
		const ATHLEProgramLoadMode current=pin->GetProgramLoadMode(); NSInteger selected=0; if(current==kATHLEProgramLoadMode_DiskBoot) selected=1; else if(current==kATHLEProgramLoadMode_Type3Poll) selected=2; else if(current==kATHLEProgramLoadMode_Deferred) selected=3; [mode selectItemAtIndex:selected];
		auto checkbox=[&](NSString *title,NSString *identifier,SEL action) { NSButton *button=[NSButton checkboxWithTitle:title target:controller action:action]; button.identifier=identifier; [stack addArrangedSubview:button]; return button; };
		controller->mpUnloadCartridges=checkbox(@"Unload cartridges when booting",@"altirra.boot.unloadCartridges",@selector(unloadChanged:));
		controller->mpUnloadDisks=checkbox(@"Unload disks when booting",@"altirra.boot.unloadDisks",@selector(unloadChanged:));
		controller->mpUnloadTapes=checkbox(@"Unload tapes when booting",@"altirra.boot.unloadTapes",@selector(unloadChanged:));
		uint32 mask=pin->GetBootUnloadStorageMask(); controller->mpUnloadCartridges.state=(mask&kATStorageTypeMask_Cartridge)?NSControlStateValueOn:NSControlStateValueOff; controller->mpUnloadDisks.state=(mask&kATStorageTypeMask_Disk)?NSControlStateValueOn:NSControlStateValueOff; controller->mpUnloadTapes.state=(mask&kATStorageTypeMask_Tape)?NSControlStateValueOn:NSControlStateValueOff;
		controller->mpRandomize=checkbox(@"Randomize program load timing",@"altirra.boot.randomizeTiming",@selector(randomizeChanged:)); controller->mpRandomize.state=pin->IsProgramLaunchDelayRandomized()?NSControlStateValueOn:NSControlStateValueOff;
		NSTextField *currentLabel=[NSTextField labelWithString:@""]; currentLabel.identifier=@"altirra.boot.currentSeed"; controller->mpCurrentSeed=currentLabel; [stack addArrangedSubview:currentLabel];
		NSTextField *nextLabel=[NSTextField labelWithString:@""]; nextLabel.identifier=@"altirra.boot.nextSeed"; controller->mpNextSeed=nextLabel; [stack addArrangedSubview:nextLabel]; [controller refreshSeedLabels];
		NSStackView *seedRow=[NSStackView stackViewWithViews:@[]]; seedRow.orientation=NSUserInterfaceLayoutOrientationHorizontal; seedRow.spacing=8;
		NSTextField *seedEdit=[NSTextField textFieldWithString:@""]; seedEdit.identifier=@"altirra.boot.seedEdit"; seedEdit.placeholderString=@"Seed (blank for Auto)"; seedEdit.accessibilityLabel=@"Specific seed"; controller->mpSeedEdit=seedEdit;
		NSButton *useSeed=[NSButton buttonWithTitle:@"Use specific seed" target:controller action:@selector(applySeed:)]; useSeed.identifier=@"altirra.boot.useSeed";
		[seedRow addArrangedSubview:seedEdit]; [seedRow addArrangedSubview:useSeed]; [stack addArrangedSubview:seedRow]; [seedRow.widthAnchor constraintEqualToAnchor:stack.widthAnchor].active=YES; [seedEdit setContentHuggingPriority:NSLayoutPriorityDefaultLow forOrientation:NSLayoutConstraintOrientationHorizontal];
		NSTextField *validation=[NSTextField labelWithString:@""]; validation.identifier=@"altirra.boot.validation"; validation.textColor=NSColor.systemRedColor; validation.lineBreakMode=NSLineBreakByWordWrapping; validation.maximumNumberOfLines=0; validation.preferredMaxLayoutWidth=390; controller->mpValidation=validation; [stack addArrangedSubview:validation];
		NSButton *close=[NSButton buttonWithTitle:@"Close" target:controller action:@selector(close:)]; close.identifier=@"altirra.boot.close"; close.keyEquivalent=@"\r"; [stack addArrangedSubview:close];
		[window center]; [window makeKeyAndOrderFront:nil];
		NSTimer *lifetimeTimer=[NSTimer timerWithTimeInterval:0.05 target:controller selector:@selector(checkLifetime:) userInfo:nil repeats:YES]; controller->mpLifetimeTimer=lifetimeTimer; for(NSRunLoopMode runMode in @[NSRunLoopCommonModes,NSModalPanelRunLoopMode,NSDefaultRunLoopMode]) [NSRunLoop.mainRunLoop addTimer:lifetimeTimer forMode:runMode];
		const NSInteger response=[NSApp runModalForWindow:window];
		[lifetimeTimer invalidate]; controller->mpLifetimeTimer=nil; [[NSNotificationCenter defaultCenter] removeObserver:closeObserver];
		if (window.isVisible) [window close];
		return response==NSModalResponseOK && pin && pin->GetWindow().IsValid();
	}
}
