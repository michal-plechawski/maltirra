// Native Configure System keyboard controls and command state.
#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <commands_macos.h>
#include <applicationmenu_macos.h>
#include <systemsettings_macos.h>
#include <keyboardlayout.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>
#include <cstring>

@interface ATKeyboardSettingsTestActions : NSObject<NSMenuItemValidation> {
@public
	ATMacApplication *mpApplication;
}
-(void)executeKeyboardCommand:(id)sender;
@end
@implementation ATKeyboardSettingsTestActions
-(void)executeKeyboardCommand:(id)sender {
	NSString *identifier=[sender respondsToSelector:@selector(identifier)] ? [sender identifier] : nil;
	if(identifier && mpApplication) ATExecuteMacUICommand(*mpApplication,identifier.UTF8String,true);
}
-(BOOL)validateMenuItem:(NSMenuItem *)item {
	if(!mpApplication) return NO;
	const char *command=item.identifier.UTF8String; if(!command) return YES;
	const ATUIKeyboardOptions options=mpApplication->GetKeyboardOptions();
	if(!std::strcmp(command,"Input.KeyboardLayoutNatural")) item.state=options.mLayoutMode==ATUIKeyboardOptions::kLM_Natural;
	else if(!std::strcmp(command,"Input.KeyboardLayoutDirect")) item.state=options.mLayoutMode==ATUIKeyboardOptions::kLM_Raw;
	else if(!std::strcmp(command,"Input.KeyboardLayoutCustom")) item.state=options.mLayoutMode==ATUIKeyboardOptions::kLM_Custom;
	else if(!std::strcmp(command,"Input.KeyboardModeCooked")) item.state=!options.mbRawKeys;
	else if(!std::strcmp(command,"Input.KeyboardModeRaw")) item.state=options.mbRawKeys && !options.mbFullRawKeys;
	else if(!std::strcmp(command,"Input.KeyboardModeFullScan")) item.state=options.mbFullRawKeys;
	else if(!std::strcmp(command,"Input.KeyboardArrowModeDefault")) item.state=options.mArrowKeyMode==ATUIKeyboardOptions::kAKM_InvertCtrl;
	else if(!std::strcmp(command,"Input.KeyboardArrowModeAutoCtrl")) item.state=options.mArrowKeyMode==ATUIKeyboardOptions::kAKM_AutoCtrl;
	else if(!std::strcmp(command,"Input.KeyboardArrowModeRaw")) item.state=options.mArrowKeyMode==ATUIKeyboardOptions::kAKM_DefaultCtrl;
	else if(!std::strcmp(command,"Input.ToggleAllowShiftOnReset")) item.state=options.mbAllowShiftOnColdReset;
	else if(!std::strcmp(command,"Input.Toggle1200XLFunctionKeys")) { item.state=options.mbEnableFunctionKeys; return options.mLayoutMode!=ATUIKeyboardOptions::kLM_Custom; }
	else if(!std::strcmp(command,"Input.ToggleAllowInputMapKeyboardOverlap")) item.state=options.mbAllowInputMapOverlap;
	else if(!std::strcmp(command,"Input.ToggleAllowInputMapKeyboardModifierOverlap")) item.state=options.mbAllowInputMapModifierOverlap;
	else if(!std::strcmp(command,"Input.KeyboardCopyToCustomLayout")) return options.mLayoutMode!=ATUIKeyboardOptions::kLM_Custom;
	else if(!std::strcmp(command,"Input.KeyboardCustomizeLayoutDialog")) return NO;
	return YES;
}
@end

namespace {
struct RegistryScope {
	IVDRegistryProvider *mPrevious=VDGetRegistryProvider(); VDStringA mPreviousKey{VDRegistryAppKey::getDefaultKey()}; VDRegistryProviderMemory mRegistry;
	RegistryScope() { VDSetRegistryProvider(&mRegistry); VDRegistryAppKey::setDefaultKey("NativeKeyboardSettingsTests"); }
	~RegistryScope() { VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mPrevious); }
};
struct ActivationScope {
	NSApplication *mApp=[NSApplication sharedApplication]; NSApplicationActivationPolicy mPrevious=[mApp activationPolicy];
	bool Enable() { if(![mApp setActivationPolicy:NSApplicationActivationPolicyRegular]) return false; [mApp finishLaunching]; [mApp activateIgnoringOtherApps:YES]; return true; }
	~ActivationScope() { [mApp deactivate]; [mApp setActivationPolicy:mPrevious]; }
};
struct Fixture {
	vdrefptr<ATMacApplication> mApp=ATCreateMacApplication();
	void Create() { ATMacApplicationOptions o; o.observeApplicationActivity=false; o.visible=true; o.runTimer=false; o.persistPreferences=false; o.muted=true; o.allowFilePanels=false; mApp->Create(o); }
	~Fixture() { if(mApp) mApp->Destroy(); }
};
NSMenu *AddMenu(NSMenu *parent,NSString *title) {
	NSMenuItem *item=[[[NSMenuItem alloc] initWithTitle:title action:nil keyEquivalent:@""] autorelease]; NSMenu *submenu=[[[NSMenu alloc] initWithTitle:title] autorelease]; item.submenu=submenu; [parent addItem:item]; return submenu;
}
NSMenuItem *AddCommand(NSMenu *menu,NSString *title,const char *command,ATKeyboardSettingsTestActions *actions) {
	NSMenuItem *item=[[[NSMenuItem alloc] initWithTitle:title action:@selector(executeKeyboardCommand:) keyEquivalent:@""] autorelease]; item.target=actions; item.identifier=[NSString stringWithUTF8String:command]; [menu addItem:item]; return item;
}
NSButton *FindButton(NSView *view,NSString *title) {
	for(NSView *child in view.subviews) { if([child isKindOfClass:NSButton.class] && [((NSButton *)child).title isEqualToString:title]) return (NSButton *)child; if(NSButton *found=FindButton(child,title)) return found; }
	return nil;
}
NSMenu *CreateKeyboardSettingsMenu(ATKeyboardSettingsTestActions *actions) {
	NSMenu *menu=[[[NSMenu alloc] initWithTitle:@"Configure System"] autorelease]; NSMenu *keyboard=AddMenu(menu,@"Keyboard");
	NSMenu *layout=AddMenu(keyboard,@"Layout"); AddCommand(layout,@"Natural: Map host keys by typed character","Input.KeyboardLayoutNatural",actions); AddCommand(layout,@"Direct: Map host keys by location","Input.KeyboardLayoutDirect",actions); AddCommand(layout,@"Custom layout","Input.KeyboardLayoutCustom",actions);
	NSMenu *mode=AddMenu(keyboard,@"Key press mode"); AddCommand(mode,@"Cooked keys","Input.KeyboardModeCooked",actions); AddCommand(mode,@"Raw keys","Input.KeyboardModeRaw",actions); AddCommand(mode,@"Full raw keyboard scan","Input.KeyboardModeFullScan",actions);
	NSMenu *arrows=AddMenu(keyboard,@"Arrow key mode"); AddCommand(arrows,@"Arrows by default; Ctrl inverted","Input.KeyboardArrowModeDefault",actions); AddCommand(arrows,@"Arrows by default; Ctrl/Shift states mapped directly","Input.KeyboardArrowModeAutoCtrl",actions); AddCommand(arrows,@"Map host keys directly to -/=/+/*","Input.KeyboardArrowModeRaw",actions);
	AddCommand(keyboard,@"Allow SHIFT key to be detected on cold reset","Input.ToggleAllowShiftOnReset",actions);
	AddCommand(keyboard,@"Enable F1-F4 as 1200XL function keys","Input.Toggle1200XLFunctionKeys",actions);
	AddCommand(keyboard,@"Share non-modifier host keys between keyboard and input maps","Input.ToggleAllowInputMapKeyboardOverlap",actions);
	AddCommand(keyboard,@"Share modifier host keys between keyboard and input maps","Input.ToggleAllowInputMapKeyboardModifierOverlap",actions);
	NSMenuItem *copy=AddCommand(keyboard,@"Copy default layout to custom layout","Input.KeyboardCopyToCustomLayout",actions); (void)copy;
	NSMenuItem *customize=AddCommand(keyboard,@"Customize layout…","Input.KeyboardCustomizeLayoutDialog",actions); customize.enabled=NO;
	return menu;
}
}

bool ATTestAltirraKeyboardSettingsMacGeneratedConfigureControls(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; f.Create(); auto& sim=f.mApp->GetSimulator(); f.mApp->Pause(true); const uint64 tick=sim.GetScheduler()->GetTick64(); const uint32 cold=sim.GetColdStartId(); const uint16 pc=sim.GetCPU().GetPC();
		ATKeyboardSettingsTestActions *actions=[[[ATKeyboardSettingsTestActions alloc] init] autorelease]; actions->mpApplication=f.mApp;
		NSMenu *menu=CreateKeyboardSettingsMenu(actions); NSMenu *keyboard=[menu itemWithTitle:@"Keyboard"].submenu;
		AT_PORTABLE_TEST_ASSERT(context,keyboard && [keyboard itemWithTitle:@"Layout"].submenu && [keyboard itemWithTitle:@"Key press mode"].submenu && [keyboard itemWithTitle:@"Arrow key mode"].submenu);
		NSMenuItem *natural=(NSMenuItem *)ATFindMacMenuCommand((void *)menu,"Input.KeyboardLayoutNatural");
		NSMenuItem *direct=(NSMenuItem *)ATFindMacMenuCommand((void *)menu,"Input.KeyboardLayoutDirect");
		NSMenuItem *raw=(NSMenuItem *)ATFindMacMenuCommand((void *)menu,"Input.KeyboardModeRaw");
		NSMenuItem *fn=(NSMenuItem *)ATFindMacMenuCommand((void *)menu,"Input.Toggle1200XLFunctionKeys");
		NSMenuItem *copy=(NSMenuItem *)ATFindMacMenuCommand((void *)menu,"Input.KeyboardCopyToCustomLayout");
		AT_PORTABLE_TEST_ASSERT(context,natural && direct && raw && fn && copy && [actions validateMenuItem:natural] && natural.state==NSControlStateValueOn && [actions validateMenuItem:direct] && direct.state==NSControlStateValueOff && [actions validateMenuItem:raw] && raw.state==NSControlStateValueOn && [actions validateMenuItem:fn] && [actions validateMenuItem:copy]);
		vdrefptr<ATMacSystemSettings> settings=ATCreateMacSystemSettings(); settings->Attach((void *)f.mApp->GetWindow().GetWindowHandle(),menu); settings->Show();
		NSWindow *window=(NSWindow *)settings->GetWindowHandle(); NSButton *keyboardButton=FindButton(window.contentView,@"Keyboard…");
		AT_PORTABLE_TEST_ASSERT(context,window && window.visible && keyboardButton && keyboardButton.enabled);
		AT_PORTABLE_TEST_ASSERT(context,[NSApp sendAction:direct.action to:direct.target from:direct] && f.mApp->GetKeyboardOptions().mLayoutMode==ATUIKeyboardOptions::kLM_Raw);
		ATExecuteMacUICommand(*f.mApp,"Input.KeyboardModeFullScan",true);
		AT_PORTABLE_TEST_ASSERT(context,[actions validateMenuItem:(NSMenuItem *)ATFindMacMenuCommand((void *)menu,"Input.KeyboardModeFullScan")] && sim.GetScheduler()->GetTick64()==tick && sim.GetColdStartId()==cold && sim.GetCPU().GetPC()==pc && sim.IsPaused());
		settings->Show(); keyboardButton=FindButton(window.contentView,@"Keyboard…");
		AT_PORTABLE_TEST_ASSERT(context,keyboardButton && keyboardButton.enabled);
		settings->Detach();
	}
	return true;
}

bool ATTestAltirraKeyboardSettingsMacCustomLayoutControlsDisabled(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; f.Create(); ATUIKeyboardOptions options=f.mApp->GetKeyboardOptions(); options.mLayoutMode=ATUIKeyboardOptions::kLM_Custom;
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetKeyboardOptions(options));
		ATKeyboardSettingsTestActions *actions=[[[ATKeyboardSettingsTestActions alloc] init] autorelease]; actions->mpApplication=f.mApp;
		NSMenu *menu=CreateKeyboardSettingsMenu(actions); NSMenuItem *fn=(NSMenuItem *)ATFindMacMenuCommand((void *)menu,"Input.Toggle1200XLFunctionKeys"); NSMenuItem *copy=(NSMenuItem *)ATFindMacMenuCommand((void *)menu,"Input.KeyboardCopyToCustomLayout"); NSMenuItem *customize=(NSMenuItem *)ATFindMacMenuCommand((void *)menu,"Input.KeyboardCustomizeLayoutDialog");
		AT_PORTABLE_TEST_ASSERT(context,fn && copy && customize && ![actions validateMenuItem:fn] && ![actions validateMenuItem:copy] && ![actions validateMenuItem:customize]);
		vdrefptr<ATMacSystemSettings> settings=ATCreateMacSystemSettings(); settings->Attach((void *)f.mApp->GetWindow().GetWindowHandle(),menu); settings->Show();
		NSWindow *window=(NSWindow *)settings->GetWindowHandle(); NSButton *keyboardButton=FindButton(window.contentView,@"Keyboard…");
		AT_PORTABLE_TEST_ASSERT(context,window && window.visible && keyboardButton && keyboardButton.enabled);
		settings->Detach();
	}
	return true;
}
