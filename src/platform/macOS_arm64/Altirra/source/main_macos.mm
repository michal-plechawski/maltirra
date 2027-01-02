// Native macOS application entry point. GPL v2 or later.
#import <AppKit/AppKit.h>
#include <Carbon/Carbon.h>
#include <application_macos.h>
#include <keyboardcustomize_macos.h>
#include <keyboardshortcutseditor_macos.h>
#include <uicommandcatalog.h>
#include <bootsettings_macos.h>
#include <lightpensettings.h>
#include <keyboardlayout.h>
#include <constants.h>
#include <uiresetflags.h>
#include <commands_macos.h>
#include <applicationmenu_macos.h>
#include <systemsettings_macos.h>
#include <menudefinition.h>
#include "../../../../Altirra/res/resource.h"
#include <captionsettings_macos.h>
#include <firmwaremenus_macos.h>
#include <firmwaremanager.h>
#include <oshelper.h>
#include <consoletext.h>
#include <console_macos.h>
#include <debugger.h>
#include <pipeserial.h>
#include <inputmanager.h>
#include <vd2/system/cpuaccel.h>
#include <vd2/system/Error.h>
#include <vd2/system/strutil.h>
#include <vd2/system/registrymemory.h>
#include <memory>
#include <cstdlib>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <array>
#include <string>
#include <utility>

namespace {
int gExitCode=0;
VDStringW Wide(NSString *text) { const char *bytes=text.UTF8String; return bytes ? VDTextU8ToW(bytes,int(std::strlen(bytes))) : VDStringW(); }
NSString *String(const wchar_t *text) { const auto utf8=VDTextWToU8(VDStringW(text)); return [NSString stringWithUTF8String:utf8.c_str()]; }
NSView *FindControl(NSView *view,NSString *identifier) {
	if([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(NSView *found=FindControl(child,identifier)) return found;
	return nil;
}
void ShowError(const MyError& error) {
	NSAlert *alert=[[[NSAlert alloc] init] autorelease]; alert.messageText=@"Altirra"; alert.informativeText=[NSString stringWithUTF8String:error.c_str()]; [alert runModal];
}
std::string Screen(ATSimulator& sim) {
	const uint16 base=sim.DebugReadWord(0x58); std::string text;
	for(unsigned i=0;i<960;++i) { const uint8 c=sim.DebugReadByte(uint16(base+i))&127; text.push_back(char(c<64 ? c+32 : c<96 ? c-64 : c)); }
	return text;
}
}
@interface ATApplicationDelegate : NSObject<NSApplicationDelegate,NSMenuItemValidation,NSMenuDelegate> {
@public
	vdrefptr<ATMacApplication> application;
	vdrefptr<ATMacFirmwareMenus> firmwareMenus;
	vdrefptr<ATMacSystemSettings> systemSettings;
	NSMenu *settingsMenu;
	BOOL smoke;
	NSString *initialPath;
	NSTimer *smokeTimer;
	NSTextField *pipeSerialPathField;
	NSMenu *mouseMenu;
	NSMenu *joystickMenu;
	unsigned smokePhase;
	std::chrono::steady_clock::time_point smokeStart;
	std::chrono::steady_clock::time_point smokeReady;
}
-(void)executeCommand:(const char *)command;
-(void)executeDisplayCommand:(id)sender;
-(void)openFile:(id)sender;
-(void)bootImage:(id)sender;
-(void)loadState:(id)sender;
-(void)configureSystem:(id)sender;
-(void)coldResetComputerOnly:(id)sender;
-(void)toggleFullScreen:(id)sender;
-(void)toggleDebugger:(id)sender;
-(void)debugRunBreak:(id)sender;
-(void)debugStepInto:(id)sender;
-(void)saveState:(id)sender;
-(void)quickSaveState:(id)sender;
-(void)quickLoadState:(id)sender;
-(void)selectMouseInput:(id)sender;
-(void)captureMouse:(id)sender;
-(void)releaseMouse:(id)sender;
-(void)toggleMouseAutoCapture:(id)sender;
-(void)selectJoystickInput:(id)sender;
-(void)rescanJoysticks:(id)sender;
-(void)joystickSetup:(id)sender;
-(void)joystickStatus:(id)sender;
-(void)pause:(id)sender;
-(void)setPowerOnDelay:(NSMenuItem *)sender;
-(void)toggleSettingsFlag:(NSMenuItem *)sender;
-(void)selectProgramLoadMode:(NSMenuItem *)sender;
-(void)toggleProgramLaunchDelayRandomization:(id)sender;
-(void)bootSettings:(id)sender;
-(void)togglePauseWhenInactive:(id)sender;
-(void)warmReset:(id)sender;
-(void)coldReset:(id)sender;
-(void)toggleBasic:(id)sender;
-(void)attachCartridge:(id)sender;
-(void)detachCartridge:(id)sender;
-(void)attachSecondCartridge:(id)sender;
-(void)detachSecondCartridge:(id)sender;
-(void)browser:(id)sender;
-(void)addCustom:(id)sender;
-(void)removeCustom:(id)sender;
-(void)addPipeSerial:(id)sender;
-(void)removePipeSerial:(id)sender;
-(void)configureDevices:(id)sender;
-(void)firmwareCatalog:(id)sender;
-(void)updatePipeSerialPath:(id)sender;
-(void)pipeSerialNameChanged:(NSNotification *)notification;
-(void)setNTSC:(id)sender;
-(void)setPAL:(id)sender;
-(void)setSpeedPreset:(NSMenuItem *)sender;
-(void)toggleTurbo:(id)sender;
-(void)toggleSlowMotion:(id)sender;
-(void)setFrameRateMode:(NSMenuItem *)sender;
-(void)selectEnhancedText:(id)sender;
-(void)editWindowTitle:(id)sender;
-(void)toggleWindowTitleFPS:(id)sender;
-(void)copy:(id)sender;
-(void)audio:(id)sender;
-(void)customize:(id)sender;
-(void)diagnostics:(id)sender;
-(void)debugger:(id)sender;
-(void)help:(id)sender;
-(void)paste:(id)sender;
-(void)quitAfterClose;
-(void)checkSmoke:(NSTimer *)timer;
-(void)finishSmoke;
-(BOOL)verifyFirmwareMenusForSmoke;
-(BOOL)verifyWindowsMenuLayoutForSmoke;
-(BOOL)verifyEnhancedTextMenusForSmoke;
-(BOOL)verifySpeedMenuForSmoke;
-(BOOL)verifyCaptionMenuForSmoke;
-(BOOL)verifyPauseWhenInactiveMenuForSmoke;
-(BOOL)verifyPowerOnDelayMenuForSmoke;
-(BOOL)verifyBootUnloadMenuForSmoke;
-(BOOL)verifyProgramLoadSettingsMenuForSmoke;
-(BOOL)verifyDisplayOptionsMenuForSmoke;
-(BOOL)verifyPanZoomToolForSmoke;
-(BOOL)verifyLightPenCalibrationForSmoke;
-(BOOL)verifyLightPenSettingsCommandForSmoke;
-(BOOL)verifyKeyboardSettingsForSmoke;
-(BOOL)verifyKeyboardShortcutsForSmoke;
-(BOOL)verifyFullscreenCommandForSmoke;
-(BOOL)verifyResetPolicyMenuForSmoke;
-(BOOL)verifyCartridgeMenuBindingsForSmoke;
@end
@implementation ATApplicationDelegate
-(void)applicationDidFinishLaunching:(NSNotification *)notification {
	application=ATCreateMacApplication();
	application->SetOnClosed([self] { if(!smoke) [self performSelector:@selector(quitAfterClose) withObject:nil afterDelay:0]; });
	try {
		ATMacApplicationOptions options; options.visible=!smoke; options.persistPreferences=!smoke; options.muted=smoke; options.allowFilePanels=!smoke; options.observeApplicationActivity=!smoke;
		options.executeUICommand=[self](const char *command) {
			NSMenuItem *item=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,command);
			if(!item || !item.action) return false;
			if(item.target==self && ![self validateMenuItem:item]) return true;
			return bool([NSApp sendAction:item.action to:item.target from:item]);
		};
		application->Create(options);
		firmwareMenus=ATCreateMacFirmwareMenus();
		systemSettings=ATCreateMacSystemSettings();
		systemSettings->Attach((void *)application->GetWindow().GetWindowHandle(),(void *)settingsMenu);
		firmwareMenus->Attach(*application,(void *)settingsMenu);
		if(smoke && ![self verifyFirmwareMenusForSmoke]) { gExitCode=1; [self finishSmoke]; return; }
		if(initialPath) application->OpenFile(Wide(initialPath).c_str(),true);
		if(smoke) {
			smokeStart=std::chrono::steady_clock::now(); smokePhase=0;
			smokeTimer=[[NSTimer scheduledTimerWithTimeInterval:0.02 target:self selector:@selector(checkSmoke:) userInfo:nil repeats:YES] retain];
		}
	} catch(const MyError& error) {
		if(smoke) { std::fprintf(stderr,"APP SMOKE FAILED: %s\n",error.c_str()); gExitCode=1; [self performSelector:@selector(finishSmoke) withObject:nil afterDelay:0]; }
		else { ShowError(error); [NSApp terminate:nil]; }
	}
}
-(void)applicationWillTerminate:(NSNotification *)notification { [smokeTimer invalidate]; if(firmwareMenus) firmwareMenus->Detach(); if(systemSettings) systemSettings->Detach(); if(application) application->Destroy(); }
// Closing the emulator window schedules quit through SetOnClosed. Auxiliary
// windows may close while the emulator window is hidden or minimized.
-(BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)sender { return NO; }
-(BOOL)application:(NSApplication *)sender openFile:(NSString *)filename {
	if(!application || !application->GetWindow().IsValid()) { [initialPath release]; initialPath=[filename copy]; return YES; }
	try { application->OpenFile(Wide(filename).c_str(),true); return YES; } catch(const MyError& error) { ShowError(error); return NO; }
}
-(void)quitAfterClose { [NSApp terminate:nil]; }
-(void)executeCommand:(const char *)command {
	try { ATExecuteMacUICommand(*application,command,false); } catch(const MyError& error) { ShowError(error); }
}
-(void)executeDisplayCommand:(id)sender {
	const char *command=[sender respondsToSelector:@selector(identifier)] ? [(NSMenuItem *)sender identifier].UTF8String : nullptr;
	if(command) [self executeCommand:command];
}
-(void)openFile:(id)sender { [self executeCommand:"File.OpenImage"]; }
-(void)bootImage:(id)sender { [self executeCommand:"File.BootImage"]; }
-(void)loadState:(id)sender { [self executeCommand:"File.LoadState"]; }
-(void)configureSystem:(id)sender { if(systemSettings) systemSettings->Show(); }
-(void)coldResetComputerOnly:(id)sender { [self executeCommand:"System.ColdResetComputerOnly"]; }
-(void)toggleFullScreen:(id)sender { application->SetFullscreen(!application->IsFullscreen()); }
-(void)toggleDebugger:(id)sender { [self executeCommand:"Debug.ToggleDebugger"]; }
-(void)debugRunBreak:(id)sender {
	if(application->GetDebuggerUI().GetDebugger().IsRunning()) application->ShowDebugger();
	else application->GetDebuggerUI().Execute("g");
}
-(void)debugStepInto:(id)sender { application->GetDebuggerUI().Execute("t"); }
-(void)saveState:(id)sender {
	NSSavePanel *panel=NSSavePanel.savePanel; panel.nameFieldStringValue=@"Altirra.atstate";
	if([panel runModal]==NSModalResponseOK) try { application->SaveSnapshot(Wide(panel.URL.path).c_str()); } catch(const MyError& error) { ShowError(error); }
}
-(void)quickSaveState:(id)sender {
	try { application->QuickSaveState(); } catch(const MyError& error) { ShowError(error); }
}
-(void)quickLoadState:(id)sender {
	try { application->QuickLoadState(); } catch(const MyError& error) { ShowError(error); }
}
-(void)menuNeedsUpdate:(NSMenu *)menu {
	if(menu!=mouseMenu && menu!=joystickMenu) return;
	const bool joystick=menu==joystickMenu;
	[menu removeAllItems];
	const SEL select=joystick ? @selector(selectJoystickInput:) : @selector(selectMouseInput:);
	NSMenuItem *disabled=[[[NSMenuItem alloc] initWithTitle:@"Disabled" action:select keyEquivalent:@""] autorelease];
	disabled.target=self; disabled.representedObject=@""; [menu addItem:disabled];
	if(!application || !application->GetWindow().IsValid()) return;
	[menu addItem:NSMenuItem.separatorItem];
	const auto names=joystick ? application->GetJoystickInputPresets() : application->GetMouseInputPresets();
	for(const auto& name:names) {
		NSString *title=String(name.c_str());
		NSMenuItem *item=[[[NSMenuItem alloc] initWithTitle:title action:select keyEquivalent:@""] autorelease];
		item.target=self; item.representedObject=title; [menu addItem:item];
	}
	if(joystick) {
		[menu addItem:NSMenuItem.separatorItem];
		bool connected=false;
		for(int i=0;i<32;++i) {
			const wchar_t *name=application->GetSimulator().GetInputManager()->GetInputUnitName(i);
			if(!name) continue;
			connected=true;
			NSMenuItem *item=[[[NSMenuItem alloc] initWithTitle:[NSString stringWithFormat:@"Controller %d: %@",i+1,String(name)] action:nil keyEquivalent:@""] autorelease];
			item.enabled=NO; [menu addItem:item];
		}
		if(!connected) { NSMenuItem *item=[[[NSMenuItem alloc] initWithTitle:@"No controllers connected" action:nil keyEquivalent:@""] autorelease]; item.enabled=NO; [menu addItem:item]; }
	}
}
-(void)selectMouseInput:(id)sender {
	try { application->SetMouseInputPreset(Wide([(NSMenuItem *)sender representedObject]).c_str()); application->GetWindow().Focus(); }
	catch(const MyError& error) { ShowError(error); }
}
-(void)captureMouse:(id)sender { application->CaptureMouse(); }
-(void)releaseMouse:(id)sender { application->ReleaseMouse(); }
-(void)toggleMouseAutoCapture:(id)sender { application->SetMouseAutoCapture(!application->IsMouseAutoCapture()); }
-(void)selectJoystickInput:(id)sender {
	try {
		const auto name=Wide([(NSMenuItem *)sender representedObject]);
		if(name.empty()) application->SetJoystickInputPreset(nullptr);
		else application->SetJoystickInputPresetEnabled(name.c_str(),!application->IsJoystickInputPresetEnabled(name.c_str()));
		application->GetWindow().Focus();
	}
	catch(const MyError& error) { ShowError(error); }
}
-(void)rescanJoysticks:(id)sender { application->RescanJoysticks(); }
-(void)joystickSetup:(id)sender { application->ShowJoystickSetup(); }
-(void)joystickStatus:(id)sender {
	const auto status=application->GetJoystickInputStatus();
	NSAlert *alert=[[[NSAlert alloc] init] autorelease];
	alert.messageText=@"Controller Input";
	alert.informativeText=status.empty() ? @"Controller input is initialized." : String(status.c_str());
	[alert runModal];
}
-(void)pause:(id)sender { [self executeCommand:"System.TogglePause"]; }
-(void)setPowerOnDelay:(NSMenuItem *)sender { if(application) application->SetPowerOnDelay((int)sender.tag); }
-(void)toggleSettingsFlag:(NSMenuItem *)sender {
	const char *command=sender.identifier.UTF8String;
	if(!command) return;
	[self executeCommand:command];
	NSMenuItem *source=(NSMenuItem *)ATFindMacMenuCommand((void *)settingsMenu,command);
	if(source && [self validateMenuItem:source]) sender.state=source.state;
}
-(void)selectProgramLoadMode:(NSMenuItem *)sender { if(application) application->SetProgramLoadMode((ATHLEProgramLoadMode)sender.tag); }
-(void)toggleProgramLaunchDelayRandomization:(id)sender { if(application) application->SetProgramLaunchDelayRandomized(!application->IsProgramLaunchDelayRandomized()); }
-(void)bootSettings:(id)sender { if(application) ATUIShowMacBootSettingsDialog(*application); }
-(void)togglePauseWhenInactive:(id)sender { if(application) application->SetPauseWhenInactiveEnabled(!application->IsPauseWhenInactiveEnabled()); }
-(void)warmReset:(id)sender { application->Reset(false); }
-(void)coldReset:(id)sender { application->Reset(true); }
-(void)toggleBasic:(id)sender { application->RequestBASIC(!application->GetSimulator().IsBASICEnabled()); }
-(void)attachCartridge:(id)sender { [self executeCommand:"Cart.Attach"]; }
-(void)detachCartridge:(id)sender { [self executeCommand:"Cart.Detach"]; }
-(void)attachSecondCartridge:(id)sender { [self executeCommand:"Cart.AttachSecond"]; }
-(void)detachSecondCartridge:(id)sender { [self executeCommand:"Cart.DetachSecond"]; }
-(void)browser:(id)sender {
	try { application->SetBrowserEnabled(!application->IsBrowserEnabled()); } catch(const MyError& error) { ShowError(error); }
}
-(void)addCustom:(id)sender {
	NSOpenPanel *panel=NSOpenPanel.openPanel;
	panel.title=@"Select Custom Device Description"; panel.canChooseFiles=YES; panel.canChooseDirectories=NO;
	NSView *accessory=[[[NSView alloc] initWithFrame:NSMakeRect(0,0,420,58)] autorelease];
	NSButton *reload=[NSButton checkboxWithTitle:@"Reload when this file changes" target:nil action:nil];
	NSButton *commands=[NSButton checkboxWithTitle:@"Allow emulator UI commands" target:nil action:nil];
	reload.frame=NSMakeRect(0,30,420,24); commands.frame=NSMakeRect(0,2,420,24);
	[accessory addSubview:reload]; [accessory addSubview:commands]; panel.accessoryView=accessory;
	if([panel runModal]!=NSModalResponseOK) return;
	try { application->AddCustomDevice(Wide(panel.URL.path).c_str(),reload.state==NSControlStateValueOn,commands.state==NSControlStateValueOn); }
	catch(const MyError& error) { ShowError(error); }
}
-(void)removeCustom:(id)sender { application->RemoveCustomDevices(); }
-(void)addPipeSerial:(id)sender {
	NSAlert *alert=[[[NSAlert alloc] init] autorelease];
	alert.messageText=@"Local Serial Port";
	alert.informativeText=@"This creates an R-Verter on the Atari SIO bus. Load an R-Verter R: handler in your Atari software, then connect your local client to the socket path shown below.";
	[alert addButtonWithTitle:@"Add Port"]; [alert addButtonWithTitle:@"Cancel"];
	NSView *accessory=[[[NSView alloc] initWithFrame:NSMakeRect(0,0,460,104)] autorelease];
	NSTextField *nameLabel=[NSTextField labelWithString:@"Logical name:"]; nameLabel.frame=NSMakeRect(0,76,108,20);
	NSTextField *name=[NSTextField textFieldWithString:@"AltirraSerial"]; name.frame=NSMakeRect(112,74,348,24);
	NSTextField *baudLabel=[NSTextField labelWithString:@"Baud rate:"]; baudLabel.frame=NSMakeRect(0,44,108,20);
	NSTextField *baud=[NSTextField textFieldWithString:@"9600"]; baud.frame=NSMakeRect(112,42,120,24);
	NSTextField *pathLabel=[NSTextField labelWithString:@"Socket path:"]; pathLabel.frame=NSMakeRect(0,8,108,20);
	NSTextField *path=[NSTextField labelWithString:@""]; path.frame=NSMakeRect(112,4,348,30); path.lineBreakMode=NSLineBreakByTruncatingMiddle; path.selectable=YES;
	[accessory addSubview:nameLabel]; [accessory addSubview:name]; [accessory addSubview:baudLabel]; [accessory addSubview:baud]; [accessory addSubview:pathLabel]; [accessory addSubview:path];
	alert.accessoryView=accessory;
	pipeSerialPathField=path; [name setTarget:self]; [name setAction:@selector(updatePipeSerialPath:)]; [self updatePipeSerialPath:name];
	[[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(pipeSerialNameChanged:) name:NSControlTextDidChangeNotification object:name];
	const NSModalResponse response=[alert runModal]; pipeSerialPathField=nil;
	[[NSNotificationCenter defaultCenter] removeObserver:self name:NSControlTextDidChangeNotification object:name];
	if(response!=NSAlertFirstButtonReturn) return;
	const VDStringW logicalName=Wide(name.stringValue);
	const char *baudText=baud.stringValue.UTF8String; char *end=nullptr; const unsigned long baudRate=baudText ? std::strtoul(baudText,&end,10) : 0;
	if(logicalName.empty() || !baudText || end==baudText || *end || baudRate<1 || baudRate>1000000) {
		NSAlert *error=[[[NSAlert alloc] init] autorelease]; error.messageText=@"Invalid Local Serial Port";
		error.informativeText=@"Enter a logical name and a whole-number baud rate from 1 through 1000000."; [error runModal]; return;
	}
	try {
		application->AddPipeSerialDevice(logicalName.c_str(),uint32(baudRate));
	}
	catch(const MyError& error) { ShowError(error); }
}
-(void)updatePipeSerialPath:(id)sender {
	if(!pipeSerialPathField) return;
	const VDStringW logicalName=Wide([(NSTextField *)sender stringValue]);
	pipeSerialPathField.stringValue=logicalName.empty() ? @"Enter a logical name to see its socket path." : String(ATGetPipeSerialPath(logicalName.c_str()).c_str());
}
-(void)pipeSerialNameChanged:(NSNotification *)notification { [self updatePipeSerialPath:notification.object]; }
-(void)removePipeSerial:(id)sender { application->RemovePipeSerialDevices(); }
-(void)configureDevices:(id)sender { application->ShowDevices(); }
-(void)firmwareCatalog:(id)sender { application->ShowFirmwareCatalog(); }
-(void)setNTSC:(id)sender { application->RequestVideoStandard(kATVideoStandard_NTSC); }
-(void)setPAL:(id)sender { application->RequestVideoStandard(kATVideoStandard_PAL); }
-(void)setSpeedPreset:(NSMenuItem *)sender {
	const NSInteger percent=sender.tag;
	if(percent!=25 && percent!=50 && percent!=100 && percent!=200) { ShowError(MyError("Invalid speed preset.")); return; }
	try { application->SetSpeedModifier((float)percent/100.0f-1.0f); }
	catch(const MyError& error) { ShowError(error); }
}
-(void)toggleTurbo:(id)sender {
	try { application->SetTurboEnabled(!application->IsTurboEnabled()); }
	catch(const MyError& error) { ShowError(error); }
}
-(void)toggleSlowMotion:(id)sender {
	try { application->SetSlowMotionEnabled(!application->IsSlowMotionEnabled()); }
	catch(const MyError& error) { ShowError(error); }
}
-(void)setFrameRateMode:(NSMenuItem *)sender {
	const auto mode=(ATFrameRateMode)sender.tag;
	if(mode<kATFrameRateMode_Hardware || mode>=kATFrameRateModeCount) { ShowError(MyError("Invalid frame-rate mode.")); return; }
	try { application->SetFrameRateMode(mode); }
	catch(const MyError& error) { ShowError(error); }
}
-(void)selectEnhancedText:(NSMenuItem *)sender {
	try { application->SetEnhancedTextMode((ATUIEnhancedTextMode)sender.tag); }
	catch(const MyError& error) { ShowError(error); }
}
-(void)editWindowTitle:(id)sender { if(application && application->GetWindow().IsValid()) ATUIShowMacCaptionTemplateDialog(*application); }
-(void)toggleWindowTitleFPS:(id)sender { if(!application || !application->GetWindow().IsValid()) return; try { application->SetWindowCaptionFPSShown(!application->IsWindowCaptionFPSShown()); } catch(const MyError& error) { ShowError(error); } }
-(void)copy:(id)sender {
	if(!application || application->GetEnhancedTextMode()==kATUIEnhancedTextMode_None) return;
	const auto text=application->GetEnhancedTextUI().GetText();
	NSString *value=[[[NSString alloc] initWithBytes:text.data() length:text.size()*sizeof(char32_t) encoding:NSUTF32LittleEndianStringEncoding] autorelease];
	if(value) { NSPasteboard *pasteboard=NSPasteboard.generalPasteboard; [pasteboard clearContents]; [pasteboard writeObjects:@[value]]; }
}
-(void)audio:(id)sender { application->ShowAudio(!application->GetRenderer().GetAudioWindow().IsVisible()); }
-(void)customize:(id)sender { application->GetRenderer().BeginCustomization(); }
-(void)diagnostics:(id)sender { ATOpenConsole(); }
-(void)debugger:(id)sender { application->ShowDebugger(); }
-(void)help:(id)sender { [NSWorkspace.sharedWorkspace openURL:[NSURL fileURLWithPath:String(ATGetHelpPath().c_str())]]; }
-(void)paste:(id)sender {
	NSString *text=[NSPasteboard.generalPasteboard stringForType:NSPasteboardTypeString]; if(!text) return;
	const VDStringW wide=Wide(text); std::u32string scalars; for(wchar_t c:wide) scalars.push_back(char32_t(c));
	application->TypeText(scalars); application->GetWindow().Focus();
}
-(BOOL)validateMenuItem:(NSMenuItem *)item {
	if(!application || !application->GetWindow().IsValid()) return NO;
	if(item.action==@selector(executeDisplayCommand:)) {
		const char *command=item.identifier.UTF8String;
		if(!command) return NO;
		if(!std::strcmp(command,"Tools.KeyboardShortcutsDialog")) return ATCanShowMacKeyboardShortcutsDialog(*application);
		if(!std::strcmp(command,"Input.LightPenDialog")) return application->AreFilePanelsAllowed();
		if(!std::strncmp(command,"Input.Keyboard",14) || !std::strncmp(command,"Input.Toggle",12)) {
			const auto options=application->GetKeyboardOptions();
			if(!std::strcmp(command,"Input.KeyboardLayoutNatural")) item.state=options.mLayoutMode==ATUIKeyboardOptions::kLM_Natural ? NSControlStateValueOn : NSControlStateValueOff;
			else if(!std::strcmp(command,"Input.KeyboardLayoutDirect")) item.state=options.mLayoutMode==ATUIKeyboardOptions::kLM_Raw ? NSControlStateValueOn : NSControlStateValueOff;
			else if(!std::strcmp(command,"Input.KeyboardLayoutCustom")) item.state=options.mLayoutMode==ATUIKeyboardOptions::kLM_Custom ? NSControlStateValueOn : NSControlStateValueOff;
			else if(!std::strcmp(command,"Input.KeyboardModeCooked")) item.state=!options.mbRawKeys ? NSControlStateValueOn : NSControlStateValueOff;
			else if(!std::strcmp(command,"Input.KeyboardModeRaw")) item.state=options.mbRawKeys && !options.mbFullRawKeys ? NSControlStateValueOn : NSControlStateValueOff;
			else if(!std::strcmp(command,"Input.KeyboardModeFullScan")) item.state=options.mbFullRawKeys ? NSControlStateValueOn : NSControlStateValueOff;
			else if(!std::strcmp(command,"Input.KeyboardArrowModeDefault")) item.state=options.mArrowKeyMode==ATUIKeyboardOptions::kAKM_InvertCtrl ? NSControlStateValueOn : NSControlStateValueOff;
			else if(!std::strcmp(command,"Input.KeyboardArrowModeAutoCtrl")) item.state=options.mArrowKeyMode==ATUIKeyboardOptions::kAKM_AutoCtrl ? NSControlStateValueOn : NSControlStateValueOff;
			else if(!std::strcmp(command,"Input.KeyboardArrowModeRaw")) item.state=options.mArrowKeyMode==ATUIKeyboardOptions::kAKM_DefaultCtrl ? NSControlStateValueOn : NSControlStateValueOff;
			else if(!std::strcmp(command,"Input.ToggleAllowShiftOnReset")) item.state=options.mbAllowShiftOnColdReset ? NSControlStateValueOn : NSControlStateValueOff;
			else if(!std::strcmp(command,"Input.Toggle1200XLFunctionKeys")) { item.state=options.mbEnableFunctionKeys ? NSControlStateValueOn : NSControlStateValueOff; return options.mLayoutMode!=ATUIKeyboardOptions::kLM_Custom; }
			else if(!std::strcmp(command,"Input.ToggleAllowInputMapKeyboardOverlap")) item.state=options.mbAllowInputMapOverlap ? NSControlStateValueOn : NSControlStateValueOff;
			else if(!std::strcmp(command,"Input.ToggleAllowInputMapKeyboardModifierOverlap")) item.state=options.mbAllowInputMapModifierOverlap ? NSControlStateValueOn : NSControlStateValueOff;
			else if(!std::strcmp(command,"Input.KeyboardCopyToCustomLayout")) return options.mLayoutMode!=ATUIKeyboardOptions::kLM_Custom;
			else if(!std::strcmp(command,"Input.KeyboardCustomizeLayoutDialog")) return ATCanShowMacKeyboardCustomizeDialog(*application);
			return YES;
		}
		const auto filter=application->GetDisplayFilterMode();
		const auto stretch=application->GetDisplayStretchMode();
		if(!std::strcmp(command,"View.FilterModePoint")) item.state=filter==kATDisplayFilterMode_Point ? NSControlStateValueOn : NSControlStateValueOff;
		else if(!std::strcmp(command,"View.FilterModeBilinear")) item.state=filter==kATDisplayFilterMode_Bilinear ? NSControlStateValueOn : NSControlStateValueOff;
		else if(!std::strcmp(command,"View.FilterModeSharpBilinear")) item.state=filter==kATDisplayFilterMode_SharpBilinear ? NSControlStateValueOn : NSControlStateValueOff;
		else if(!std::strcmp(command,"View.FilterModeBicubic")) item.state=filter==kATDisplayFilterMode_Bicubic ? NSControlStateValueOn : NSControlStateValueOff;
		else if(!std::strcmp(command,"View.FilterModeDefault")) item.state=filter==kATDisplayFilterMode_AnySuitable ? NSControlStateValueOn : NSControlStateValueOff;
		else if(!std::strcmp(command,"View.FilterSharpnessSofter")) item.state=application->GetDisplayFilterSharpness()==-2 ? NSControlStateValueOn : NSControlStateValueOff;
		else if(!std::strcmp(command,"View.FilterSharpnessSoft")) item.state=application->GetDisplayFilterSharpness()==-1 ? NSControlStateValueOn : NSControlStateValueOff;
		else if(!std::strcmp(command,"View.FilterSharpnessNormal")) item.state=application->GetDisplayFilterSharpness()==0 ? NSControlStateValueOn : NSControlStateValueOff;
		else if(!std::strcmp(command,"View.FilterSharpnessSharp")) item.state=application->GetDisplayFilterSharpness()==1 ? NSControlStateValueOn : NSControlStateValueOff;
		else if(!std::strcmp(command,"View.FilterSharpnessSharper")) item.state=application->GetDisplayFilterSharpness()==2 ? NSControlStateValueOn : NSControlStateValueOff;
		else if(!std::strcmp(command,"View.StretchFitToWindow")) item.state=stretch==kATDisplayStretchMode_Unconstrained ? NSControlStateValueOn : NSControlStateValueOff;
		else if(!std::strcmp(command,"View.StretchPreserveAspectRatio")) item.state=stretch==kATDisplayStretchMode_PreserveAspectRatio ? NSControlStateValueOn : NSControlStateValueOff;
		else if(!std::strcmp(command,"View.StretchPreserveAspectRatioInt")) item.state=stretch==kATDisplayStretchMode_IntegralPreserveAspectRatio ? NSControlStateValueOn : NSControlStateValueOff;
		else if(!std::strcmp(command,"View.StretchSquarePixels")) item.state=stretch==kATDisplayStretchMode_SquarePixels ? NSControlStateValueOn : NSControlStateValueOff;
		else if(!std::strcmp(command,"View.StretchSquarePixelsInt")) item.state=stretch==kATDisplayStretchMode_Integral ? NSControlStateValueOn : NSControlStateValueOff;
		if(!std::strncmp(command,"View.FilterSharpness",20)) return filter==kATDisplayFilterMode_SharpBilinear;
		return YES;
	}
	if(item.action==@selector(toggleFullScreen:)) item.state=application->IsFullscreen() ? NSControlStateValueOn : NSControlStateValueOff;
	if(item.action==@selector(toggleDebugger:)) item.state=application->GetDebuggerUI().IsVisible() ? NSControlStateValueOn : NSControlStateValueOff;
	if(item.action==@selector(debugStepInto:)) return !application->GetDebuggerUI().GetDebugger().IsRunning();
	if(item.action==@selector(quickLoadState:)) return application->HasQuickState();
	if(item.action==@selector(copy:)) return application->GetEnhancedTextMode()!=kATUIEnhancedTextMode_None && !application->GetEnhancedTextUI().GetText().empty();
	if(item.action==@selector(selectEnhancedText:)) item.state=application->GetEnhancedTextMode()==item.tag ? NSControlStateValueOn : NSControlStateValueOff;
	if(item.action==@selector(toggleWindowTitleFPS:)) item.state=application->IsWindowCaptionFPSShown() ? NSControlStateValueOn : NSControlStateValueOff;
	if(item.action==@selector(selectMouseInput:)) item.state=application->GetMouseInputPreset()==Wide(item.representedObject).c_str() ? NSControlStateValueOn : NSControlStateValueOff;
	if(item.action==@selector(selectJoystickInput:)) {
		const auto name=Wide(item.representedObject);
		item.state=(name.empty() ? application->GetEnabledJoystickInputPresets().empty() : application->IsJoystickInputPresetEnabled(name.c_str())) ? NSControlStateValueOn : NSControlStateValueOff;
	}
	if(item.action==@selector(captureMouse:)) return application->GetSimulator().IsRunning() && application->GetSimulator().GetInputManager()->IsMouseMapped() && !application->IsMouseCaptured() && !application->IsDisplayPanZoomToolActive() && !application->IsFullscreenTransitioning();
	if(item.action==@selector(releaseMouse:)) return application->IsMouseCaptured();
	if(item.action==@selector(toggleMouseAutoCapture:)) item.state=application->IsMouseAutoCapture() ? NSControlStateValueOn : NSControlStateValueOff;
	if(item.action==@selector(setSpeedPreset:)) item.state=std::fabs(application->GetSpeedModifier()-((float)item.tag/100.0f-1.0f))<0.0001f ? NSControlStateValueOn : NSControlStateValueOff;
	if(item.action==@selector(toggleTurbo:)) item.state=application->IsTurboEnabled() ? NSControlStateValueOn : NSControlStateValueOff;
	if(item.action==@selector(toggleSlowMotion:)) item.state=application->IsSlowMotionEnabled() ? NSControlStateValueOn : NSControlStateValueOff;
	if(item.action==@selector(setFrameRateMode:)) item.state=application->GetFrameRateMode()==(ATFrameRateMode)item.tag ? NSControlStateValueOn : NSControlStateValueOff;
	if(item.action==@selector(pause:)) item.state=application->GetSimulator().IsPaused() ? NSControlStateValueOn : NSControlStateValueOff;
	if(item.action==@selector(setPowerOnDelay:)) item.state=application->GetPowerOnDelay()==(int)item.tag ? NSControlStateValueOn : NSControlStateValueOff;
	if(item.action==@selector(selectProgramLoadMode:)) item.state=application->GetProgramLoadMode()==(ATHLEProgramLoadMode)item.tag ? NSControlStateValueOn : NSControlStateValueOff;
	if(item.action==@selector(toggleProgramLaunchDelayRandomization:)) item.state=application->IsProgramLaunchDelayRandomized() ? NSControlStateValueOn : NSControlStateValueOff;
	if(item.action==@selector(toggleSettingsFlag:)) {
		const char *command=item.identifier.UTF8String;
		uint32 bit=command && !std::strcmp(command,"Options.ToggleBootUnloadCartridges") ? kATStorageTypeMask_Cartridge : command && !std::strcmp(command,"Options.ToggleBootUnloadDisks") ? kATStorageTypeMask_Disk : command && !std::strcmp(command,"Options.ToggleBootUnloadTapes") ? kATStorageTypeMask_Tape : command && !std::strcmp(command,"Options.ToggleAutoResetCartridge") ? kATUIResetFlag_CartridgeChange : command && !std::strcmp(command,"Options.ToggleAutoResetBasic") ? kATUIResetFlag_BasicChange : command && !std::strcmp(command,"Options.ToggleAutoResetVideoStandard") ? kATUIResetFlag_VideoStandardChange : 0;
		if(!bit) return NO;
		const bool isReset=command && (!std::strcmp(command,"Options.ToggleAutoResetCartridge") || !std::strcmp(command,"Options.ToggleAutoResetBasic") || !std::strcmp(command,"Options.ToggleAutoResetVideoStandard"));
		item.state=((isReset ? application->GetResetFlags() : application->GetBootUnloadStorageMask())&bit) ? NSControlStateValueOn : NSControlStateValueOff;
	}
	if(item.action==@selector(togglePauseWhenInactive:)) item.state=application->IsPauseWhenInactiveEnabled() ? NSControlStateValueOn : NSControlStateValueOff;
	if(item.action==@selector(toggleBasic:)) {
		const bool supported=application->GetSimulator().SupportsInternalBasic();
		item.state=supported && application->GetSimulator().IsBASICEnabled() ? NSControlStateValueOn : NSControlStateValueOff;
		return supported;
	}
	if(item.action==@selector(detachCartridge:)) return application->GetSimulator().IsCartridgeAttached(0);
	if(item.action==@selector(detachSecondCartridge:)) return application->GetSimulator().IsCartridgeAttached(1);
	if(item.action==@selector(browser:)) item.state=application->IsBrowserEnabled() ? NSControlStateValueOn : NSControlStateValueOff;
	if(item.action==@selector(removeCustom:)) return application->GetCustomDeviceCount()!=0;
	if(item.action==@selector(removePipeSerial:)) return application->GetPipeSerialDeviceCount()!=0;
	if(item.action==@selector(setPAL:)) { item.state=application->GetSimulator().GetVideoStandard()==kATVideoStandard_PAL ? NSControlStateValueOn : NSControlStateValueOff; return application->GetSimulator().GetHardwareMode()!=kATHardwareMode_5200; }
	if(item.action==@selector(setNTSC:)) item.state=application->GetSimulator().GetVideoStandard()==kATVideoStandard_NTSC ? NSControlStateValueOn : NSControlStateValueOff;
	if(item.action==@selector(audio:)) item.state=application->GetRenderer().GetAudioWindow().IsVisible() ? NSControlStateValueOn : NSControlStateValueOff;
	return YES;
}
-(void)checkSmoke:(NSTimer *)timer {
	if(!application || !application->GetWindow().IsValid()) return;
	const auto text=Screen(application->GetSimulator());
	if(smokePhase==0 && text.find("Altirra 8K BASIC")!=std::string::npos && text.find("Ready")!=std::string::npos) {
		smokePhase=100; // Menu actions may process native events before phase one.
		if(![self verifyWindowsMenuLayoutForSmoke] || ![self verifySpeedMenuForSmoke] || ![self verifyCaptionMenuForSmoke] || ![self verifyPauseWhenInactiveMenuForSmoke] || ![self verifyPowerOnDelayMenuForSmoke] || ![self verifyBootUnloadMenuForSmoke] || ![self verifyProgramLoadSettingsMenuForSmoke] || ![self verifyDisplayOptionsMenuForSmoke] || ![self verifyPanZoomToolForSmoke] || ![self verifyLightPenCalibrationForSmoke] || ![self verifyLightPenSettingsCommandForSmoke] || ![self verifyKeyboardSettingsForSmoke] || ![self verifyKeyboardShortcutsForSmoke] || ![self verifyFullscreenCommandForSmoke] || ![self verifyResetPolicyMenuForSmoke] || ![self verifyCartridgeMenuBindingsForSmoke]) { gExitCode=1; [self finishSmoke]; return; }
		if(![self verifyEnhancedTextMenusForSmoke]) { gExitCode=1; [self finishSmoke]; return; }
		[self menuNeedsUpdate:mouseMenu];
		NSMenuItem *mouse=[mouseMenu itemWithTitle:@"Mouse -> ST Mouse (port 1)"];
		if(!mouse || ![NSApp sendAction:mouse.action to:mouse.target from:mouse] || !application->GetSimulator().GetInputManager()->IsMouseMapped()) {
			std::fprintf(stderr,"APP SMOKE FAILED: mouse input menu selection\n"); gExitCode=1; [self finishSmoke]; return;
		}
		NSMenuItem *noMouse=[mouseMenu itemWithTitle:@"Disabled"];
		if(!noMouse || ![NSApp sendAction:noMouse.action to:noMouse.target from:noMouse] || application->GetSimulator().GetInputManager()->IsMouseMapped()) {
			std::fprintf(stderr,"APP SMOKE FAILED: mouse input menu disable\n"); gExitCode=1; [self finishSmoke]; return;
		}
		[self menuNeedsUpdate:joystickMenu];
		NSMenuItem *joystick=[joystickMenu itemWithTitle:@"Gamepad -> Joystick (port 1)"];
		if(!joystick || ![NSApp sendAction:joystick.action to:joystick.target from:joystick] || application->GetJoystickInputPreset()!=L"Gamepad -> Joystick (port 1)" || !application->GetSimulator().GetJoystickManager()) {
			std::fprintf(stderr,"APP SMOKE FAILED: controller input menu selection\n"); gExitCode=1; [self finishSmoke]; return;
		}
		NSMenuItem *noJoystick=[joystickMenu itemWithTitle:@"Disabled"];
		if(!noJoystick || ![NSApp sendAction:noJoystick.action to:noJoystick.target from:noJoystick] || !application->GetJoystickInputPreset().empty()) {
			std::fprintf(stderr,"APP SMOKE FAILED: controller input menu disable\n"); gExitCode=1; [self finishSmoke]; return;
		}
		NSMenuItem *setup=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,"Input.InputSetupDialog");
		if(!setup || ![NSApp sendAction:setup.action to:setup.target from:setup]) {
			std::fprintf(stderr,"APP SMOKE FAILED: controller setup menu\n"); gExitCode=1; [self finishSmoke]; return;
		}
		NSWindow *setupWindow=nil;
		for(NSWindow *window in NSApp.windows) if([window.identifier isEqualToString:@"altirra.joystick.setup"]) { setupWindow=window; break; }
		NSButton *cancel=static_cast<NSButton *>(FindControl(setupWindow.contentView,@"altirra.joystick.cancel"));
		if(!setupWindow.visible || !cancel || ![cancel sendAction:cancel.action to:cancel.target] || setupWindow.visible) {
			std::fprintf(stderr,"APP SMOKE FAILED: controller setup cancellation\n"); gExitCode=1; [self finishSmoke]; return;
		}
		NSMenu *file=[NSApp.mainMenu itemWithTitle:@"File"].submenu;
		NSMenuItem *quickSave=[file itemWithTitle:@"Quick Save State"];
		NSMenuItem *quickLoad=[file itemWithTitle:@"Quick Load State"];
		auto& sim=application->GetSimulator();
		const uint8 original=sim.DebugReadByte(0x7000);
		if(!quickSave || !quickLoad || [self validateMenuItem:quickLoad]) {
			std::fprintf(stderr,"APP SMOKE FAILED: quick state menu availability\n"); gExitCode=1; [self finishSmoke]; return;
		}
		sim.DebugGlobalWriteByte(0x7000,0x6B);
		if(![NSApp sendAction:quickSave.action to:quickSave.target from:quickSave] || ![self validateMenuItem:quickLoad]) {
			std::fprintf(stderr,"APP SMOKE FAILED: quick state menu save\n"); gExitCode=1; [self finishSmoke]; return;
		}
		sim.DebugGlobalWriteByte(0x7000,0x17);
		if(![NSApp sendAction:quickLoad.action to:quickLoad.target from:quickLoad] || sim.DebugReadByte(0x7000)!=0x6B) {
			std::fprintf(stderr,"APP SMOKE FAILED: quick state menu restore\n"); gExitCode=1; [self finishSmoke]; return;
		}
		sim.DebugGlobalWriteByte(0x7000,original);
		NSMenuItem *browserItem=[[settingsMenu itemWithTitle:@"Devices"].submenu itemWithTitle:@"Browser (B:)"];
		if(!browserItem || ![NSApp sendAction:browserItem.action to:browserItem.target from:browserItem] || !application->IsBrowserEnabled()) {
			std::fprintf(stderr,"APP SMOKE FAILED: B: menu did not enable the browser device\n"); gExitCode=1; [self finishSmoke]; return;
		}
		[self validateMenuItem:browserItem];
		if(browserItem.state!=NSControlStateValueOn || ![NSApp sendAction:browserItem.action to:browserItem.target from:browserItem] || application->IsBrowserEnabled()) {
			std::fprintf(stderr,"APP SMOKE FAILED: B: menu did not disable the browser device\n"); gExitCode=1; [self finishSmoke]; return;
		}
		[NSApp sendAction:browserItem.action to:browserItem.target from:browserItem];
		NSMenuItem *catalogItem=[settingsMenu itemWithTitle:@"ROM Images…"];
		if(!catalogItem || ![NSApp sendAction:catalogItem.action to:catalogItem.target from:catalogItem] || !application->GetFirmwareCatalogUI().IsVisible()) {
			std::fprintf(stderr,"APP SMOKE FAILED: ROM catalog menu open\n"); gExitCode=1; [self finishSmoke]; return;
		}
		application->GetFirmwareCatalogUI().Hide();
		if(application->GetFirmwareCatalogUI().IsVisible()) {
			std::fprintf(stderr,"APP SMOKE FAILED: ROM catalog menu close\n"); gExitCode=1; [self finishSmoke]; return;
		}
		NSWindow *window=reinterpret_cast<NSWindow *>(application->GetWindow().GetWindowHandle());
		[window makeFirstResponder:reinterpret_cast<NSView *>(application->GetWindow().GetClientViewHandle())];
		id responder=window.firstResponder;
		if(![responder respondsToSelector:@selector(insertText:replacementRange:)]) { std::fprintf(stderr,"APP SMOKE FAILED: native text input unavailable\n"); gExitCode=1; [self finishSmoke]; return; }
		[(id<NSTextInputClient>)responder insertText:@"OPEN #1,8,0,\"B:\":CLOSE #1:PRINT 2+2\r" replacementRange:NSMakeRange(NSNotFound,0)]; smokePhase=1;
	}
	const auto command=text.find("PRINT 2+2");
	const auto value=command==std::string::npos ? std::string::npos : text.find('4',command+9);
	if(smokePhase==1 && value!=std::string::npos && text.find("Ready",value)!=std::string::npos) {
		smokePhase=2; smokeReady=std::chrono::steady_clock::now();
	}
	if(smokePhase==2 && std::chrono::steady_clock::now()-smokeReady>=std::chrono::milliseconds(100)) {
		application->SetBrowserEnabled(false);
		if(const char *path=std::getenv("ALTIRRA_APPLICATION_SNAPSHOT")) {
			NSView *view=reinterpret_cast<NSView *>(application->GetWindow().GetClientViewHandle());
			NSBitmapImageRep *image=[view bitmapImageRepForCachingDisplayInRect:view.bounds]; [view cacheDisplayInRect:view.bounds toBitmapImageRep:image];
			if(![[image representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:[NSString stringWithUTF8String:path] atomically:YES]) { std::fprintf(stderr,"APP SMOKE FAILED: cannot save native view capture\n"); gExitCode=1; [self finishSmoke]; return; }
		}
		NSMenuItem *breakItem=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,"Debug.Break");
		if(!breakItem || ![NSApp sendAction:breakItem.action to:breakItem.target from:breakItem]) { std::fprintf(stderr,"APP SMOKE FAILED: canonical debugger Break menu\n"); gExitCode=1; [self finishSmoke]; return; }
		auto& debugger=application->GetDebuggerUI();
		debugger.Execute("e $2000 $A9 $5A $8D $00 $70 $4C $00 $20"); debugger.Execute("e $7000 $00"); debugger.Execute("r pc $2000"); debugger.Execute("bp $2002"); debugger.Execute("g"); smokePhase=3;
	}
	if(smokePhase==3 && !application->GetSimulator().IsRunning() && application->GetDebuggerUI().GetDebugger().GetPC()==0x2002 && application->GetSimulator().DebugReadByte(0x7000)==0) {
		NSMenuItem *step=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,"Debug.StepInto");
		if(!step || ![self validateMenuItem:step] || ![NSApp sendAction:step.action to:step.target from:step]) { std::fprintf(stderr,"APP SMOKE FAILED: canonical debugger Step Into menu\n"); gExitCode=1; [self finishSmoke]; return; }
		smokePhase=4;
	}
	if(smokePhase==4 && !application->GetSimulator().IsRunning() && application->GetDebuggerUI().GetDebugger().GetPC()==0x2005 && application->GetSimulator().DebugReadByte(0x7000)==0x5a) {
		if(const char *path=std::getenv("ALTIRRA_DEBUGGER_SNAPSHOT")) {
			NSWindow *window=reinterpret_cast<NSWindow *>(application->GetDebuggerUI().GetWindowHandle()); NSView *view=window.contentView; [view layoutSubtreeIfNeeded]; [window displayIfNeeded];
			NSBitmapImageRep *image=[view bitmapImageRepForCachingDisplayInRect:view.bounds]; [view cacheDisplayInRect:view.bounds toBitmapImageRep:image];
			if(![[image representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:[NSString stringWithUTF8String:path] atomically:YES]) { std::fprintf(stderr,"APP SMOKE FAILED: cannot save debugger capture\n"); gExitCode=1; [self finishSmoke]; return; }
		}
		std::printf("APP SMOKE PASSED: bundled firmware, native kernel/BASIC firmware menus and Autoselect, native ROM catalog, AppKit text input, B: menu and guest CIO, BASIC PRINT 2+2 = 4, native debugger breakpoint and step, quick save/load menu, mouse/controller/light pen input menus, controller setup panel, enhanced-text, display filters/stretch/reset commands, pan/zoom, light pen calibration and configuration, keyboard layout/options/custom-editor and shortcut-editor availability, fullscreen, speed, caption, inactive-pause, power-on delay, canonical Windows menu layout and native system configuration\n"); std::fflush(stdout); [self finishSmoke];
	} else if(std::chrono::steady_clock::now()-smokeStart>std::chrono::seconds(40)) {
		std::fprintf(stderr,"APP SMOKE FAILED: timeout waiting for BASIC response (PC=%04X)\n",application->GetSimulator().GetCPU().GetPC()); gExitCode=1; [self finishSmoke];
	}
}
-(void)finishSmoke {
	[smokeTimer invalidate]; if(firmwareMenus) firmwareMenus->Detach(); if(systemSettings) systemSettings->Detach(); if(application) application->Destroy(); [NSApp stop:nil];
	[NSApp postEvent:[NSEvent otherEventWithType:NSEventTypeApplicationDefined location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:0 context:nil subtype:0 data1:0 data2:0] atStart:NO];
}
-(BOOL)verifyWindowsMenuLayoutForSmoke {
	NSMutableArray<NSString *> *actual=[NSMutableArray array];
	for(NSMenuItem *heading in NSApp.mainMenu.itemArray)
		if(![heading.title isEqualToString:@"Altirra"] && ![heading.title isEqualToString:@"Edit"]) [actual addObject:heading.title];
	NSArray<NSString *> *expected=@[@"File",@"View",@"System",@"Input",@"Cheat",@"Debug",@"Record",@"Tools",@"Window",@"Help"];
	if(![actual isEqualToArray:expected] || [NSApp.mainMenu itemWithTitle:@"Emulation"] || [NSApp.mainMenu itemWithTitle:@"Devices"]) {
		std::fprintf(stderr,"APP SMOKE FAILED: menu headings do not follow the Windows definition\n"); return NO;
	}
	struct Binding { const char *command; SEL selector; };
	const Binding bindings[]={{"File.BootImage",@selector(bootImage:)},{"File.OpenImage",@selector(openFile:)},{"File.LoadState",@selector(loadState:)},
		{"System.WarmReset",@selector(warmReset:)},{"System.ColdResetComputerOnly",@selector(coldResetComputerOnly:)},
		{"System.Configure",@selector(configureSystem:)},{"Input.CaptureMouse",@selector(captureMouse:)},{"Debug.Break",@selector(debugger:)},
		{"Debug.StepInto",@selector(debugStepInto:)},{"Help.Contents",@selector(help:)}};
	for(const auto& binding:bindings) {
		NSMenuItem *item=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,binding.command);
		if(!item || item.target!=self || item.action!=binding.selector || !item.enabled) {
			std::fprintf(stderr,"APP SMOKE FAILED: canonical command binding %s\n",binding.command); return NO;
		}
	}
	NSMenuItem *pending=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,"Record.Video");
	if(!pending || pending.enabled || pending.target || pending.action) { std::fprintf(stderr,"APP SMOKE FAILED: unavailable menu command is actionable\n"); return NO; }
	NSMenuItem *configure=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,"System.Configure");
	auto& sim=application->GetSimulator(); const uint64 tick=sim.GetScheduler()->GetTick64(),reset=sim.TicksSinceColdReset(); const uint16 pc=sim.GetCPU().GetPC();
	if(!systemSettings || ![NSApp sendAction:configure.action to:configure.target from:configure] || !systemSettings->IsVisible()) {
		std::fprintf(stderr,"APP SMOKE FAILED: native system configuration menu\n"); return NO;
	}
	NSWindow *window=(NSWindow *)systemSettings->GetWindowHandle();
	if(![window.identifier isEqualToString:@"altirra.system.settings"]) { systemSettings->Hide(); std::fprintf(stderr,"APP SMOKE FAILED: native configuration window identity\n"); return NO; }
	systemSettings->Hide();
	if(systemSettings->IsVisible() || !application->GetWindow().IsValid() || sim.GetScheduler()->GetTick64()!=tick || sim.TicksSinceColdReset()!=reset || sim.GetCPU().GetPC()!=pc) {
		std::fprintf(stderr,"APP SMOKE FAILED: showing system configuration changed the machine\n"); return NO;
	}
	return YES;
}
-(BOOL)verifyResetPolicyMenuForSmoke {
	NSMenu *environment=[settingsMenu itemWithTitle:@"Environment"].submenu;
	NSMenuItem *items[]={ [environment itemWithTitle:@"Reset when changing cartridges"], [environment itemWithTitle:@"Reset when toggling internal BASIC"], [environment itemWithTitle:@"Reset when changing video standard"] };
	const uint32 bits[]={kATUIResetFlag_CartridgeChange,kATUIResetFlag_BasicChange,kATUIResetFlag_VideoStandardChange};
	if(!environment || !items[0] || !items[1] || !items[2]) { std::fprintf(stderr,"APP SMOKE FAILED: reset policy menu missing\n"); return NO; }
	auto& sim=application->GetSimulator(); const uint32 original=application->GetResetFlags();
	const uint64 ticks=sim.GetScheduler()->GetTick64(),resetTicks=sim.TicksSinceColdReset(); const uint16 pc=sim.GetCPU().GetPC(); const uint8 ram=sim.DebugReadByte(0x200);
	auto unchanged=[&] { return sim.GetScheduler()->GetTick64()==ticks && sim.TicksSinceColdReset()==resetTicks && sim.GetCPU().GetPC()==pc && sim.DebugReadByte(0x200)==ram; };
	auto restore=[&] { application->SetResetFlags(original); };
	for(unsigned i=0;i<3;++i) {
		if(![self validateMenuItem:items[i]] || items[i].state!=((original&bits[i]) ? NSControlStateValueOn : NSControlStateValueOff)) { restore(); std::fprintf(stderr,"APP SMOKE FAILED: initial reset policy checkmark\n"); return NO; }
		for(unsigned pass=0;pass<2;++pass) {
			const uint32 expected=original^(pass==0 ? bits[i] : 0);
			if(![NSApp sendAction:items[i].action to:items[i].target from:items[i]] || application->GetResetFlags()!=expected || !unchanged()) { restore(); std::fprintf(stderr,"APP SMOKE FAILED: reset policy toggle/mask\n"); return NO; }
			for(unsigned j=0;j<3;++j) if(![self validateMenuItem:items[j]] || items[j].state!=((expected&bits[j]) ? NSControlStateValueOn : NSControlStateValueOff)) { restore(); std::fprintf(stderr,"APP SMOKE FAILED: reset policy checkmark\n"); return NO; }
		}
	}
	if(application->GetResetFlags()!=original || !unchanged()) { restore(); std::fprintf(stderr,"APP SMOKE FAILED: reset policy restore\n"); return NO; }
	return YES;
}
-(BOOL)verifyCartridgeMenuBindingsForSmoke {
	const char *commands[]={"Cart.Attach","Cart.Detach","Cart.AttachSecond","Cart.DetachSecond"};
	for(const char *command:commands) {
		NSMenuItem *item=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,command);
		if(!item || item.target!=self) { std::fprintf(stderr,"APP SMOKE FAILED: canonical cartridge command binding %s\n",command); return NO; }
		const bool enabled=[self validateMenuItem:item];
		if((!std::strcmp(command,"Cart.Detach") && enabled!=application->GetSimulator().IsCartridgeAttached(0)) || (!std::strcmp(command,"Cart.DetachSecond") && enabled!=application->GetSimulator().IsCartridgeAttached(1)) || ((!std::strcmp(command,"Cart.Attach") || !std::strcmp(command,"Cart.AttachSecond")) && !enabled)) { std::fprintf(stderr,"APP SMOKE FAILED: cartridge menu validation %s\n",command); return NO; }
	}
	return YES;
}
-(BOOL)verifyBootUnloadMenuForSmoke {
	NSMenu *boot=[settingsMenu itemWithTitle:@"Boot"].submenu;
	NSMenuItem *items[]={ [boot itemWithTitle:@"Unload Cartridges When Booting"], [boot itemWithTitle:@"Unload Disks When Booting"], [boot itemWithTitle:@"Unload Tapes When Booting"] };
	const uint32 bits[]={kATStorageTypeMask_Cartridge,kATStorageTypeMask_Disk,kATStorageTypeMask_Tape};
	if(!boot || !items[0] || !items[1] || !items[2]) { std::fprintf(stderr,"APP SMOKE FAILED: boot unload settings menu missing\n"); return NO; }
	auto& sim=application->GetSimulator(); const uint32 original=application->GetBootUnloadStorageMask();
	const bool running=sim.IsRunning(),paused=sim.IsPaused(); const uint64 ticks=sim.GetScheduler()->GetTick64(),resetTicks=sim.TicksSinceColdReset(); const uint16 pc=sim.GetCPU().GetPC();
	auto unchanged=[&] { return sim.IsRunning()==running && sim.IsPaused()==paused && sim.GetScheduler()->GetTick64()==ticks && sim.TicksSinceColdReset()==resetTicks && sim.GetCPU().GetPC()==pc; };
	auto restore=[&] { application->SetBootUnloadStorageMask(original); };
	if(original&~kATStorageTypeMask_All) { std::fprintf(stderr,"APP SMOKE FAILED: invalid boot unload mask\n"); return NO; }
	for(unsigned i=0;i<3;++i) {
		if(![self validateMenuItem:items[i]] || items[i].state!=((original&bits[i]) ? NSControlStateValueOn : NSControlStateValueOff)) { restore(); std::fprintf(stderr,"APP SMOKE FAILED: initial boot unload checkmark\n"); return NO; }
		for(unsigned pass=0;pass<2;++pass) {
			const uint32 expected=original^(pass==0 ? bits[i] : 0);
			if(![NSApp sendAction:items[i].action to:items[i].target from:items[i]] || application->GetBootUnloadStorageMask()!=expected || !unchanged()) {
				restore(); std::fprintf(stderr,"APP SMOKE FAILED: boot unload toggle/mask\n"); return NO;
			}
			for(unsigned j=0;j<3;++j) if(![self validateMenuItem:items[j]] || items[j].state!=((expected&bits[j]) ? NSControlStateValueOn : NSControlStateValueOff)) {
				restore(); std::fprintf(stderr,"APP SMOKE FAILED: boot unload checkmark\n"); return NO;
			}
		}
	}
	if(application->GetBootUnloadStorageMask()!=original || !unchanged()) { restore(); std::fprintf(stderr,"APP SMOKE FAILED: boot unload restore\n"); return NO; }
	return YES;
}
-(BOOL)verifyProgramLoadSettingsMenuForSmoke {
	NSMenu *boot=[settingsMenu itemWithTitle:@"Boot"].submenu;
	NSMenu *modes=[[boot itemWithTitle:@"Program Load Mode"] submenu];
	NSMenuItem *items[]={ [modes itemWithTitle:@"Default"], [modes itemWithTitle:@"Disk Boot"], [modes itemWithTitle:@"Type 3 Poll"], [modes itemWithTitle:@"Deferred"] };
	const ATHLEProgramLoadMode values[]={kATHLEProgramLoadMode_Default,kATHLEProgramLoadMode_DiskBoot,kATHLEProgramLoadMode_Type3Poll,kATHLEProgramLoadMode_Deferred};
	NSMenuItem *random=[boot itemWithTitle:@"Randomize Program Launch Delay"];
	NSMenuItem *dialog=[boot itemWithTitle:@"Boot Settings…"];
	if(!modes || !random || !dialog || !dialog.target || !dialog.action) { std::fprintf(stderr,"APP SMOKE FAILED: boot settings menu missing\n"); return NO; }
	auto& sim=application->GetSimulator(); const ATHLEProgramLoadMode original=application->GetProgramLoadMode(); const bool randomOriginal=application->IsProgramLaunchDelayRandomized();
	const bool running=sim.IsRunning(),paused=sim.IsPaused(); const uint64 ticks=sim.GetScheduler()->GetTick64(),resetTicks=sim.TicksSinceColdReset(); const uint16 pc=sim.GetCPU().GetPC();
	auto unchanged=[&] { return sim.IsRunning()==running && sim.IsPaused()==paused && sim.GetScheduler()->GetTick64()==ticks && sim.TicksSinceColdReset()==resetTicks && sim.GetCPU().GetPC()==pc; };
	auto restore=[&] { application->SetProgramLoadMode(original); application->SetProgramLaunchDelayRandomized(randomOriginal); };
	for(unsigned i=0;i<4;++i) {
		if(!items[i] || ![self validateMenuItem:items[i]] || items[i].state!=(application->GetProgramLoadMode()==values[i] ? NSControlStateValueOn : NSControlStateValueOff)) { restore(); std::fprintf(stderr,"APP SMOKE FAILED: program load mode checkmark\n"); return NO; }
		if(![NSApp sendAction:items[i].action to:items[i].target from:items[i]] || application->GetProgramLoadMode()!=values[i] || !unchanged()) { restore(); std::fprintf(stderr,"APP SMOKE FAILED: program load mode selection changed machine\n"); return NO; }
		for(unsigned j=0;j<4;++j) if(![self validateMenuItem:items[j]] || items[j].state!=(i==j ? NSControlStateValueOn : NSControlStateValueOff)) { restore(); std::fprintf(stderr,"APP SMOKE FAILED: program load mode radio state\n"); return NO; }
	}
	for(unsigned pass=0;pass<2;++pass) {
		const bool expected=pass ? randomOriginal : !randomOriginal;
		if(![self validateMenuItem:random] || random.state!=(application->IsProgramLaunchDelayRandomized() ? NSControlStateValueOn : NSControlStateValueOff) || ![NSApp sendAction:random.action to:random.target from:random] || application->IsProgramLaunchDelayRandomized()!=expected || ![self validateMenuItem:random] || random.state!=(expected ? NSControlStateValueOn : NSControlStateValueOff) || !unchanged()) { restore(); std::fprintf(stderr,"APP SMOKE FAILED: random launch delay toggle\n"); return NO; }
	}
	restore();
	if(!unchanged() || application->GetProgramLoadMode()!=original || application->IsProgramLaunchDelayRandomized()!=randomOriginal) { std::fprintf(stderr,"APP SMOKE FAILED: boot settings restore\n"); return NO; }
	return YES;
}
-(BOOL)verifyDisplayOptionsMenuForSmoke {
	const char *filterCommands[]={"View.FilterModePoint","View.FilterModeBilinear","View.FilterModeSharpBilinear","View.FilterModeBicubic","View.FilterModeDefault"};
	const ATDisplayFilterMode filters[]={kATDisplayFilterMode_Point,kATDisplayFilterMode_Bilinear,kATDisplayFilterMode_SharpBilinear,kATDisplayFilterMode_Bicubic,kATDisplayFilterMode_AnySuitable};
	const char *sharpnessCommands[]={"View.FilterSharpnessSofter","View.FilterSharpnessSoft","View.FilterSharpnessNormal","View.FilterSharpnessSharp","View.FilterSharpnessSharper"};
	const int sharpnessValues[]={-2,-1,0,1,2};
	const char *stretchCommands[]={"View.StretchFitToWindow","View.StretchPreserveAspectRatio","View.StretchPreserveAspectRatioInt","View.StretchSquarePixels","View.StretchSquarePixelsInt"};
	const ATDisplayStretchMode stretches[]={kATDisplayStretchMode_Unconstrained,kATDisplayStretchMode_PreserveAspectRatio,kATDisplayStretchMode_IntegralPreserveAspectRatio,kATDisplayStretchMode_SquarePixels,kATDisplayStretchMode_Integral};
	auto& sim=application->GetSimulator();
	const ATDisplayFilterMode originalFilter=application->GetDisplayFilterMode(); const int originalSharpness=application->GetDisplayFilterSharpness(); const ATDisplayStretchMode originalStretch=application->GetDisplayStretchMode();
	const float originalZoom=application->GetDisplayZoom(); const vdfloat2 originalPan=application->GetDisplayPanOffset();
	const uint64 tick=sim.GetScheduler()->GetTick64(); const uint32 cold=sim.GetColdStartId(); const uint16 pc=sim.GetCPU().GetPC(); const bool running=sim.IsRunning(),paused=sim.IsPaused();
	auto unchanged=[&] { return sim.GetScheduler()->GetTick64()==tick && sim.GetColdStartId()==cold && sim.GetCPU().GetPC()==pc && sim.IsRunning()==running && sim.IsPaused()==paused; };
	auto restore=[&] { application->SetDisplayFilterMode(originalFilter); application->SetDisplayFilterSharpness(originalSharpness); application->SetDisplayStretchMode(originalStretch); application->SetDisplayZoom(originalZoom); application->SetDisplayPanOffset(originalPan); };
	auto run=[&](const char *command) -> bool {
		NSMenuItem *item=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,command);
		return item && item.target==self && item.action==@selector(executeDisplayCommand:) && [NSApp sendAction:item.action to:item.target from:item] && unchanged();
	};
	bool ok=true;
	for(unsigned i=0;i<5 && ok;++i) {
		ok=run(filterCommands[i]) && application->GetDisplayFilterMode()==filters[i];
		for(unsigned j=0;j<5 && ok;++j) { NSMenuItem *item=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,filterCommands[j]); ok=item && [self validateMenuItem:item] && item.state==(i==j ? NSControlStateValueOn : NSControlStateValueOff); }
	}
	ok=ok && run("View.NextFilterMode") && application->GetDisplayFilterMode()==kATDisplayFilterMode_Point;
	NSMenuItem *disabledSharpness=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,sharpnessCommands[0]);
	ok=ok && disabledSharpness && ![self validateMenuItem:disabledSharpness];
	for(unsigned i=0;i<5 && ok;++i) {
		application->SetDisplayFilterMode(kATDisplayFilterMode_SharpBilinear);
		ok=run(sharpnessCommands[i]) && application->GetDisplayFilterSharpness()==sharpnessValues[i];
		for(unsigned j=0;j<5 && ok;++j) { NSMenuItem *item=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,sharpnessCommands[j]); ok=item && [self validateMenuItem:item] && item.state==(i==j ? NSControlStateValueOn : NSControlStateValueOff); }
	}
	for(unsigned i=0;i<5 && ok;++i) {
		ok=run(stretchCommands[i]) && application->GetDisplayStretchMode()==stretches[i];
		for(unsigned j=0;j<5 && ok;++j) { NSMenuItem *item=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,stretchCommands[j]); ok=item && [self validateMenuItem:item] && item.state==(i==j ? NSControlStateValueOn : NSControlStateValueOff); }
	}
	if(ok) {
		application->SetDisplayPanOffset({1.0f,-1.0f}); application->SetDisplayZoom(2.0f);
		ok=run("View.ResetPan") && application->GetDisplayPanOffset().x==0 && application->GetDisplayPanOffset().y==0 && application->GetDisplayZoom()==2.0f;
		ok=ok && run("View.ResetZoom") && application->GetDisplayZoom()==1.0f;
		application->SetDisplayPanOffset({1.0f,1.0f}); application->SetDisplayZoom(3.0f);
		ok=ok && run("View.ResetViewFrame") && application->GetDisplayPanOffset().x==0 && application->GetDisplayPanOffset().y==0 && application->GetDisplayZoom()==1.0f;
	}
	restore();
	if(!ok || !unchanged()) { std::fprintf(stderr,"APP SMOKE FAILED: display option commands, checkmarks, or machine preservation\n"); return NO; }
	return YES;
}
-(BOOL)verifyPanZoomToolForSmoke {
	NSMenuItem *tool=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,"View.PanZoomTool");
	NSMenuItem *capture=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,"Input.CaptureMouse");
	if(!tool || !capture || tool.target!=self || tool.action!=@selector(executeDisplayCommand:)) { std::fprintf(stderr,"APP SMOKE FAILED: Pan/Zoom Tool menu binding\n"); return NO; }
	auto& sim=application->GetSimulator(); const bool wasActive=application->IsDisplayPanZoomToolActive();
	const uint64 tick=sim.GetScheduler()->GetTick64(); const uint32 cold=sim.GetColdStartId(); const uint16 pc=sim.GetCPU().GetPC(); const bool running=sim.IsRunning(),paused=sim.IsPaused();
	auto unchanged=[&] { return sim.GetScheduler()->GetTick64()==tick && sim.GetColdStartId()==cold && sim.GetCPU().GetPC()==pc && sim.IsRunning()==running && sim.IsPaused()==paused; };
	auto activate=[&] { return [NSApp sendAction:tool.action to:tool.target from:tool] && application->IsDisplayPanZoomToolActive() && unchanged(); };
	bool ok=activate() && activate() && ![self validateMenuItem:capture];
	bool rejected=false; try { ATExecuteMacUICommand(*application,"View.PanZoomTool extra",true); } catch(const MyError&) { rejected=true; }
	ok=ok && rejected && application->IsDisplayPanZoomToolActive() && unchanged();
	ATNativeInputEvent escape; escape.mType=ATNativeInputType::KeyDown; escape.mNativeKeyCode=kVK_Escape;
	ok=ok && application->HandleInput(escape) && !application->IsDisplayPanZoomToolActive() && unchanged();
	application->SetDisplayPanZoomToolActive(wasActive);
	if(!ok || !unchanged()) { std::fprintf(stderr,"APP SMOKE FAILED: Pan/Zoom Tool activation, Escape, or machine preservation\n"); return NO; }
	return YES;
}
-(BOOL)verifyLightPenCalibrationForSmoke {
	NSMenuItem *calibrate=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,"Input.RecalibrateLightPen");
	NSMenuItem *panZoom=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,"View.PanZoomTool");
	if(!calibrate || !panZoom || calibrate.target!=self || calibrate.action!=@selector(executeDisplayCommand:)) { std::fprintf(stderr,"APP SMOKE FAILED: light pen calibration menu binding\n"); return NO; }
	auto& sim=application->GetSimulator(); const bool wasCalibration=application->IsLightPenCalibrationActive(); const bool wasPanZoom=application->IsDisplayPanZoomToolActive();
	const std::wstring oldMousePreset=application->GetMouseInputPreset(); application->SetMouseInputPreset(L"Mouse -> ST Mouse (port 1)");
	NSMenuItem *capture=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,"Input.CaptureMouse");
	const uint64 tick=sim.GetScheduler()->GetTick64(); const uint32 cold=sim.GetColdStartId(); const uint16 pc=sim.GetCPU().GetPC(); const bool running=sim.IsRunning(),paused=sim.IsPaused();
	auto unchanged=[&] { return sim.GetScheduler()->GetTick64()==tick && sim.GetColdStartId()==cold && sim.GetCPU().GetPC()==pc && sim.IsRunning()==running && sim.IsPaused()==paused; };
	application->SetLightPenCalibrationActive(false); application->SetDisplayPanZoomToolActive(false);
	bool ok=[NSApp sendAction:panZoom.action to:panZoom.target from:panZoom] && application->IsDisplayPanZoomToolActive() && unchanged();
	ok=ok && [NSApp sendAction:calibrate.action to:calibrate.target from:calibrate] && application->IsLightPenCalibrationActive() && !application->IsDisplayPanZoomToolActive() && capture && [self validateMenuItem:capture] && unchanged();
	ok=ok && [NSApp sendAction:calibrate.action to:calibrate.target from:calibrate] && application->IsLightPenCalibrationActive() && unchanged();
	bool rejected=false; try { ATExecuteMacUICommand(*application,"Input.RecalibrateLightPen extra",true); } catch(const MyError&) { rejected=true; }
	ok=ok && rejected && application->IsLightPenCalibrationActive() && unchanged();
	ATNativeInputEvent escape; escape.mType=ATNativeInputType::KeyDown; escape.mNativeKeyCode=kVK_Escape;
	ok=ok && application->HandleInput(escape) && !application->IsLightPenCalibrationActive() && unchanged();
	ok=ok && [NSApp sendAction:calibrate.action to:calibrate.target from:calibrate] && application->IsLightPenCalibrationActive() && unchanged();
	ok=ok && [NSApp sendAction:panZoom.action to:panZoom.target from:panZoom] && !application->IsLightPenCalibrationActive() && application->IsDisplayPanZoomToolActive() && unchanged();
	ok=ok && application->HandleInput(escape) && !application->IsDisplayPanZoomToolActive() && unchanged();
	application->SetLightPenCalibrationActive(wasCalibration); application->SetDisplayPanZoomToolActive(wasPanZoom);
	application->SetMouseInputPreset(oldMousePreset.empty()?nullptr:oldMousePreset.c_str());
	if(!ok || !unchanged()) { std::fprintf(stderr,"APP SMOKE FAILED: light pen calibration command, exclusivity, Escape, or machine preservation\n"); return NO; }
	return YES;
}
-(BOOL)verifyLightPenSettingsCommandForSmoke {
	NSMenuItem *dialog=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,"Input.LightPenDialog");
	if(!dialog || dialog.target!=self || dialog.action!=@selector(executeDisplayCommand:) || bool([self validateMenuItem:dialog])!=application->AreFilePanelsAllowed()) { std::fprintf(stderr,"APP SMOKE FAILED: light pen settings menu binding or availability\n"); return NO; }
	auto& sim=application->GetSimulator(); const ATLightPenSettings original=application->GetLightPenSettings();
	const bool wasCalibration=application->IsLightPenCalibrationActive(),wasPanZoom=application->IsDisplayPanZoomToolActive();
	const uint64 tick=sim.GetScheduler()->GetTick64(); const uint32 cold=sim.GetColdStartId(); const uint16 pc=sim.GetCPU().GetPC(); const bool running=sim.IsRunning(),paused=sim.IsPaused();
	auto unchanged=[&] { return sim.GetScheduler()->GetTick64()==tick && sim.GetColdStartId()==cold && sim.GetCPU().GetPC()==pc && sim.IsRunning()==running && sim.IsPaused()==paused; };
	auto same=[](const ATLightPenSettings& a,const ATLightPenSettings& b) { return a.mGunAdjust==b.mGunAdjust && a.mPenAdjust==b.mPenAdjust && a.mNoiseMode==b.mNoiseMode; };
	ATLightPenSettings changed=original; changed.mGunAdjust=vdint2(original.mGunAdjust.x+3,original.mGunAdjust.y-2); changed.mPenAdjust=vdint2(original.mPenAdjust.x-4,original.mPenAdjust.y+5); changed.mNoiseMode=ATLightPenNoiseMode::High;
	bool ok=application->SetLightPenSettings(changed) && same(application->GetLightPenSettings(),changed) && unchanged()
		&& application->IsLightPenCalibrationActive()==wasCalibration && application->IsDisplayPanZoomToolActive()==wasPanZoom;
	ok=ok && [NSApp sendAction:dialog.action to:dialog.target from:dialog] && same(application->GetLightPenSettings(),changed) && unchanged();
	bool rejected=false; try { ATExecuteMacUICommand(*application,"Input.LightPenDialog extra",true); } catch(const MyError&) { rejected=true; }
	ok=ok && rejected && same(application->GetLightPenSettings(),changed) && unchanged();
	const bool restored=application->SetLightPenSettings(original) && same(application->GetLightPenSettings(),original);
	if(!ok || !restored || !unchanged()) { application->SetLightPenSettings(original); std::fprintf(stderr,"APP SMOKE FAILED: light pen settings command or machine preservation\n"); return NO; }
	return YES;
}
-(BOOL)verifyKeyboardSettingsForSmoke {
	NSMenuItem *group=[settingsMenu itemWithTitle:@"Keyboard"];
	const char *commands[]={"Input.KeyboardLayoutNatural","Input.KeyboardLayoutDirect","Input.KeyboardLayoutCustom","Input.KeyboardModeCooked","Input.KeyboardModeRaw","Input.KeyboardModeFullScan","Input.KeyboardArrowModeDefault","Input.KeyboardArrowModeAutoCtrl","Input.KeyboardArrowModeRaw","Input.ToggleAllowShiftOnReset","Input.Toggle1200XLFunctionKeys","Input.ToggleAllowInputMapKeyboardOverlap","Input.ToggleAllowInputMapKeyboardModifierOverlap","Input.KeyboardCopyToCustomLayout","Input.KeyboardCustomizeLayoutDialog"};
	if(!group || !group.submenu) { std::fprintf(stderr,"APP SMOKE FAILED: keyboard settings group missing\n"); return NO; }
	for(const char *command:commands) { NSMenuItem *item=(NSMenuItem *)ATFindMacMenuCommand((void *)settingsMenu,command); if(!item || item.action!=@selector(executeDisplayCommand:)) { std::fprintf(stderr,"APP SMOKE FAILED: keyboard command binding %s\n",command); return NO; } }
	auto& sim=application->GetSimulator(); const uint64 tick=sim.GetScheduler()->GetTick64(); const uint32 cold=sim.GetColdStartId(); const uint16 pc=sim.GetCPU().GetPC(); const bool running=sim.IsRunning(),paused=sim.IsPaused();
	auto unchanged=[&] { return sim.GetScheduler()->GetTick64()==tick && sim.GetColdStartId()==cold && sim.GetCPU().GetPC()==pc && sim.IsRunning()==running && sim.IsPaused()==paused; };
	const ATUIKeyboardOptions original=application->GetKeyboardOptions(); vdfastvector<uint32> originalMap; application->GetCustomKeyboardMap(originalMap);
	NSMenuItem *natural=(NSMenuItem *)ATFindMacMenuCommand((void *)settingsMenu,"Input.KeyboardLayoutNatural");
	NSMenuItem *direct=(NSMenuItem *)ATFindMacMenuCommand((void *)settingsMenu,"Input.KeyboardLayoutDirect");
	NSMenuItem *fullScan=(NSMenuItem *)ATFindMacMenuCommand((void *)settingsMenu,"Input.KeyboardModeFullScan");
	NSMenuItem *custom=(NSMenuItem *)ATFindMacMenuCommand((void *)settingsMenu,"Input.KeyboardLayoutCustom");
	NSMenuItem *arrow=(NSMenuItem *)ATFindMacMenuCommand((void *)settingsMenu,"Input.KeyboardArrowModeAutoCtrl");
	NSMenuItem *allowShift=(NSMenuItem *)ATFindMacMenuCommand((void *)settingsMenu,"Input.ToggleAllowShiftOnReset");
	NSMenuItem *functionKeys=(NSMenuItem *)ATFindMacMenuCommand((void *)settingsMenu,"Input.Toggle1200XLFunctionKeys");
	NSMenuItem *overlap=(NSMenuItem *)ATFindMacMenuCommand((void *)settingsMenu,"Input.ToggleAllowInputMapKeyboardOverlap");
	NSMenuItem *modifierOverlap=(NSMenuItem *)ATFindMacMenuCommand((void *)settingsMenu,"Input.ToggleAllowInputMapKeyboardModifierOverlap");
	NSMenuItem *copy=(NSMenuItem *)ATFindMacMenuCommand((void *)settingsMenu,"Input.KeyboardCopyToCustomLayout");
	NSMenuItem *customize=(NSMenuItem *)ATFindMacMenuCommand((void *)settingsMenu,"Input.KeyboardCustomizeLayoutDialog");
	bool ok=[self validateMenuItem:natural] && natural.state==NSControlStateValueOn && ![self validateMenuItem:customize];
	try {
		ATExecuteMacUICommand(*application,"Input.KeyboardLayoutDirect",true);
		ATExecuteMacUICommand(*application,"Input.KeyboardModeFullScan",true);
		ATExecuteMacUICommand(*application,"Input.KeyboardArrowModeAutoCtrl",true);
		ATExecuteMacUICommand(*application,"Input.ToggleAllowShiftOnReset",true);
		ATExecuteMacUICommand(*application,"Input.Toggle1200XLFunctionKeys",true);
		ATExecuteMacUICommand(*application,"Input.ToggleAllowInputMapKeyboardOverlap",true);
		ATExecuteMacUICommand(*application,"Input.ToggleAllowInputMapKeyboardModifierOverlap",true);
		ok=ok && [self validateMenuItem:direct] && direct.state==NSControlStateValueOn && [self validateMenuItem:fullScan] && fullScan.state==NSControlStateValueOn && [self validateMenuItem:arrow] && arrow.state==NSControlStateValueOn && [self validateMenuItem:allowShift] && allowShift.state==NSControlStateValueOn && [self validateMenuItem:functionKeys] && functionKeys.state==NSControlStateValueOn && [self validateMenuItem:overlap] && overlap.state==NSControlStateValueOn && [self validateMenuItem:modifierOverlap] && modifierOverlap.state==NSControlStateValueOff;
		ATExecuteMacUICommand(*application,"Input.KeyboardLayoutCustom",true);
		ok=ok && [self validateMenuItem:custom] && custom.state==NSControlStateValueOn;
		ATExecuteMacUICommand(*application,"Input.KeyboardLayoutNatural",true);
		ATExecuteMacUICommand(*application,"Input.KeyboardCopyToCustomLayout",true);
		const auto customOptions=application->GetKeyboardOptions(); vdfastvector<uint32> copiedMap; application->GetCustomKeyboardMap(copiedMap);
		ok=ok && ([self validateMenuItem:customize] == ATCanShowMacKeyboardCustomizeDialog(*application)) && customOptions.mLayoutMode==ATUIKeyboardOptions::kLM_Custom && !copiedMap.empty() && [self validateMenuItem:custom] && custom.state==NSControlStateValueOn && [self validateMenuItem:functionKeys]==NO && [self validateMenuItem:copy]==NO && unchanged();
		bool rejected=false; try { ATExecuteMacUICommand(*application,"Input.KeyboardModeRaw invalid",true); } catch(const MyError&) { rejected=true; }
		ok=ok && rejected && unchanged();
		rejected=false; try { ATExecuteMacUICommand(*application,"Input.KeyboardCustomizeLayoutDialog invalid",true); } catch(const MyError&) { rejected=true; }
		ok=ok && rejected && unchanged();
		if(!ATCanShowMacKeyboardCustomizeDialog(*application)) {
			ATExecuteMacUICommand(*application,"Input.KeyboardCustomizeLayoutDialog",true);
			ok=ok && ![self validateMenuItem:customize] && unchanged();
		}
	} catch(const MyError& error) { std::fprintf(stderr,"APP SMOKE FAILED: keyboard command error: %s\n",error.c_str()); ok=false; }
	const bool restored=application->SetCustomKeyboardMap(originalMap.data(),originalMap.size()) && application->SetKeyboardOptions(original);
	if(!ok || !restored || !unchanged()) { application->SetCustomKeyboardMap(originalMap.data(),originalMap.size()); application->SetKeyboardOptions(original); std::fprintf(stderr,"APP SMOKE FAILED: keyboard command state or machine preservation\n"); return NO; }
	return YES;
}
-(BOOL)verifyKeyboardShortcutsForSmoke {
	NSMenuItem *item=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,"Tools.KeyboardShortcutsDialog");
	if(!item || item.target!=self || item.action!=@selector(executeDisplayCommand:) || bool([self validateMenuItem:item])!=ATCanShowMacKeyboardShortcutsDialog(*application)) { std::fprintf(stderr,"APP SMOKE FAILED: shortcut editor menu binding or availability\n"); return NO; }
	const auto before=application->GetKeyboardAccelerators();
	auto& sim=application->GetSimulator(); const uint64 tick=sim.GetScheduler()->GetTick64(); const uint32 cold=sim.GetColdStartId(); const uint16 pc=sim.GetCPU().GetPC();
	bool rejected=false; try { ATExecuteMacUICommand(*application,"Tools.KeyboardShortcutsDialog extra",true); } catch(const MyError&) { rejected=true; }
	if(!rejected || ATGetUICommandNames().empty()) { std::fprintf(stderr,"APP SMOKE FAILED: shortcut editor command validation or catalog\n"); return NO; }
	if(!ATCanShowMacKeyboardShortcutsDialog(*application)) ATExecuteMacUICommand(*application,"Tools.KeyboardShortcutsDialog",true);
	const auto after=application->GetKeyboardAccelerators();
	for(int context=0;context<kATUIAccelContextCount;++context) {
		const auto& a=before.GetTables()[context]; const auto& b=after.GetTables()[context];
		if(a.GetSize()!=b.GetSize()) return NO;
		for(uint32 i=0;i<a.GetSize();++i) if(a[i].mAccel.mVirtKey!=b[i].mAccel.mVirtKey || a[i].mAccel.mModifiers!=b[i].mAccel.mModifiers || std::strcmp(a[i].mpCommand,b[i].mpCommand)) return NO;
	}
	if(sim.GetScheduler()->GetTick64()!=tick || sim.GetColdStartId()!=cold || sim.GetCPU().GetPC()!=pc) { std::fprintf(stderr,"APP SMOKE FAILED: shortcut editor changed emulation state\n"); return NO; }
	return YES;
}
-(BOOL)verifyFullscreenCommandForSmoke {
	NSMenuItem *item=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,"View.ToggleFullScreen");
	if(!item || item.target!=self || item.action!=@selector(toggleFullScreen:)) { std::fprintf(stderr,"APP SMOKE FAILED: fullscreen menu binding\n"); return NO; }
	auto& sim=application->GetSimulator(); const uint64 tick=sim.GetScheduler()->GetTick64(); const uint32 cold=sim.GetColdStartId(); const uint16 pc=sim.GetCPU().GetPC(); const bool running=sim.IsRunning(),paused=sim.IsPaused();
	auto unchanged=[&] { return sim.GetScheduler()->GetTick64()==tick && sim.GetColdStartId()==cold && sim.GetCPU().GetPC()==pc && sim.IsRunning()==running && sim.IsPaused()==paused; };
	bool ok=!application->IsFullscreen() && !application->IsFullscreenActive() && !application->IsFullscreenTransitioning();
	ok=ok && [NSApp sendAction:item.action to:item.target from:item] && application->IsFullscreen() && !application->IsFullscreenActive() && !application->IsFullscreenTransitioning() && [self validateMenuItem:item] && item.state==NSControlStateValueOn && unchanged();
	ok=ok && [NSApp sendAction:item.action to:item.target from:item] && !application->IsFullscreen() && !application->IsFullscreenActive() && !application->IsFullscreenTransitioning() && [self validateMenuItem:item] && item.state==NSControlStateValueOff && unchanged();
	bool rejected=false; try { ATExecuteMacUICommand(*application,"View.ToggleFullScreen extra",true); } catch(const MyError&) { rejected=true; }
	if(!ok || !rejected || !unchanged()) { application->SetFullscreen(false); std::fprintf(stderr,"APP SMOKE FAILED: deferred fullscreen command or machine preservation\n"); return NO; }
	return YES;
}
-(BOOL)verifyPowerOnDelayMenuForSmoke {
	NSMenu *emulation=[[NSApp.mainMenu itemWithTitle:@"System"] submenu];
	NSMenu *delays=[[emulation itemWithTitle:@"Power-On Delay"] submenu];
	if(!delays || delays.numberOfItems!=5) { std::fprintf(stderr,"APP SMOKE FAILED: power-on delay menu missing\n"); return NO; }
	const std::array<std::pair<NSString *,int>,5> choices={{{@"Auto",-1},{@"None",0},{@"1 Second",10},{@"2 Seconds",20},{@"3 Seconds",30}}};
	auto& sim=application->GetSimulator(); const int original=application->GetPowerOnDelay();
	const uint64 ticks=sim.GetScheduler()->GetTick64(),resetTicks=sim.TicksSinceColdReset(); const uint16 pc=sim.GetCPU().GetPC(); const bool running=sim.IsRunning(),paused=sim.IsPaused();
	auto unchanged=[&] { return sim.GetScheduler()->GetTick64()==ticks && sim.TicksSinceColdReset()==resetTicks && sim.GetCPU().GetPC()==pc && sim.IsRunning()==running && sim.IsPaused()==paused; };
	auto restore=[&] { application->SetPowerOnDelay(original); };
	for(const auto& [title,value]:choices) {
		NSMenuItem *selected=[delays itemWithTitle:title];
		if(!selected || ![NSApp sendAction:selected.action to:selected.target from:selected] || application->GetPowerOnDelay()!=value || ![self validateMenuItem:selected] || selected.state!=NSControlStateValueOn || !unchanged()) {
			restore(); std::fprintf(stderr,"APP SMOKE FAILED: power-on delay selection %s\n",title.UTF8String); return NO;
		}
		for(const auto& [otherTitle,otherValue]:choices) {
			NSMenuItem *item=[delays itemWithTitle:otherTitle];
			if(!item || ![self validateMenuItem:item] || item.state!=(otherValue==value?NSControlStateValueOn:NSControlStateValueOff)) {
				restore(); std::fprintf(stderr,"APP SMOKE FAILED: power-on delay radio state %s\n",otherTitle.UTF8String); return NO;
			}
		}
	}
	restore();
	NSMenuItem *restored=nil;
	for(const auto& [title,value]:choices) if(value==original) { restored=[delays itemWithTitle:title]; break; }
	if(application->GetPowerOnDelay()!=original || !restored || ![self validateMenuItem:restored] || restored.state!=NSControlStateValueOn || !unchanged()) {
		std::fprintf(stderr,"APP SMOKE FAILED: power-on delay restore\n"); return NO;
	}
	return YES;
}
-(BOOL)verifyPauseWhenInactiveMenuForSmoke {
	NSMenu *emulation=[[NSApp.mainMenu itemWithTitle:@"System"] submenu];
	NSMenuItem *item=[emulation itemWithTitle:@"Pause When Inactive"];
	if(!item) { std::fprintf(stderr,"APP SMOKE FAILED: inactive-pause menu missing\n"); return NO; }
	auto& sim=application->GetSimulator(); const bool original=application->IsPauseWhenInactiveEnabled();
	const bool running=sim.IsRunning(),paused=sim.IsPaused(); const uint64 ticks=sim.GetScheduler()->GetTick64(),resetTicks=sim.TicksSinceColdReset();
	if(![self validateMenuItem:item] || (item.state==NSControlStateValueOn)!=original) { std::fprintf(stderr,"APP SMOKE FAILED: inactive-pause initial menu checkmark\n"); return NO; }
	auto unchanged=[&] { return sim.IsRunning()==running && sim.IsPaused()==paused && sim.GetScheduler()->GetTick64()==ticks && sim.TicksSinceColdReset()==resetTicks; };
	if(![NSApp sendAction:item.action to:item.target from:item] || application->IsPauseWhenInactiveEnabled()==original || ![self validateMenuItem:item] || (item.state==NSControlStateValueOn)==original || !unchanged()) {
		application->SetPauseWhenInactiveEnabled(original);
		std::fprintf(stderr,"APP SMOKE FAILED: inactive-pause menu toggle\n"); return NO;
	}
	if(![NSApp sendAction:item.action to:item.target from:item] || application->IsPauseWhenInactiveEnabled()!=original || ![self validateMenuItem:item] || (item.state==NSControlStateValueOn)!=original || !unchanged()) {
		application->SetPauseWhenInactiveEnabled(original);
		std::fprintf(stderr,"APP SMOKE FAILED: inactive-pause menu restore\n"); return NO;
	}
	return YES;
}
-(BOOL)verifyCaptionMenuForSmoke {
	NSMenu *caption=[settingsMenu itemWithTitle:@"Window Title"].submenu;
	NSMenuItem *fps=[caption itemWithTitle:@"Show FPS in Title"];
	NSWindow *window=(NSWindow *)application->GetWindow().GetWindowHandle();
	if(!fps || !window || !application->SetWindowCaptionTemplate("")) { std::fprintf(stderr,"APP SMOKE FAILED: caption menu or default template\n"); return NO; }
	if(![self validateMenuItem:fps] || fps.state!=NSControlStateValueOff) { std::fprintf(stderr,"APP SMOKE FAILED: initial FPS title menu state\n"); return NO; }
	auto& sim=application->GetSimulator(); const uint64 ticks=sim.GetScheduler()->GetTick64(); const uint64 resetTicks=sim.TicksSinceColdReset();
	if(![NSApp sendAction:fps.action to:fps.target from:fps] || !application->IsWindowCaptionFPSShown() || ![self validateMenuItem:fps] || fps.state!=NSControlStateValueOn) { std::fprintf(stderr,"APP SMOKE FAILED: FPS title menu toggle on\n"); return NO; }
	NSString *title=window.title;
	if([title rangeOfString:@"XL"].location==NSNotFound || [title rangeOfString:@"NTSC"].location==NSNotFound || [title rangeOfString:@"64K"].location==NSNotFound || [title rangeOfString:@"fps" options:NSCaseInsensitiveSearch].location==NSNotFound || sim.GetScheduler()->GetTick64()!=ticks || sim.TicksSinceColdReset()!=resetTicks) { std::fprintf(stderr,"APP SMOKE FAILED: live caption omitted machine/video/RAM/FPS or changed emulation time\n"); return NO; }
	if(![NSApp sendAction:fps.action to:fps.target from:fps] || application->IsWindowCaptionFPSShown() || ![self validateMenuItem:fps] || fps.state!=NSControlStateValueOff || sim.GetScheduler()->GetTick64()!=ticks || sim.TicksSinceColdReset()!=resetTicks) { std::fprintf(stderr,"APP SMOKE FAILED: FPS title menu toggle off\n"); return NO; }
	return YES;
}
-(BOOL)verifySpeedMenuForSmoke {
	NSMenu *speed=[[settingsMenu itemWithTitle:@"Speed"] submenu];
	NSMenu *frame=[[speed itemWithTitle:@"Frame Rate"] submenu];
	NSMenuItem *turbo=(NSMenuItem *)ATFindMacMenuCommand((void *)NSApp.mainMenu,"System.ToggleWarpSpeed");
	NSMenuItem *slow=[speed itemWithTitle:@"Slow Motion"];
	if(!speed || !frame || !turbo || !slow) { std::fprintf(stderr,"APP SMOKE FAILED: speed menu is missing\n"); return NO; }
	auto send=[&](NSMenuItem *item) -> bool { return item && item.target && [NSApp sendAction:item.action to:item.target from:item]; };
	auto *sim=&application->GetSimulator();
	const uint64 initialTick=sim->GetScheduler()->GetTick64();
	const uint16 initialPC=sim->GetCPU().GetPC();
	const uint64 initialResetTicks=sim->TicksSinceColdReset();
	for(NSInteger percent : {25,50,100,200}) {
		NSString *title=[NSString stringWithFormat:@"%ld%%",(long)percent];
		NSMenuItem *item=[speed itemWithTitle:title];
		if(!send(item) || std::fabs(application->GetSpeedModifier()-((float)percent/100.0f-1.0f))>=0.0001f || ![self validateMenuItem:item] || item.state!=NSControlStateValueOn) {
			std::fprintf(stderr,"APP SMOKE FAILED: speed preset %ld%%\n",(long)percent); return NO;
		}
	}
	if(!send(turbo) || !application->IsTurboEnabled() || ![self validateMenuItem:turbo] || turbo.state!=NSControlStateValueOn
		|| !send(turbo) || application->IsTurboEnabled() || ![self validateMenuItem:turbo] || turbo.state!=NSControlStateValueOff) {
		std::fprintf(stderr,"APP SMOKE FAILED: turbo speed toggle\n"); return NO;
	}
	if(!send(slow) || !application->IsSlowMotionEnabled() || ![self validateMenuItem:slow] || slow.state!=NSControlStateValueOn
		|| !send(slow) || application->IsSlowMotionEnabled() || ![self validateMenuItem:slow] || slow.state!=NSControlStateValueOff) {
		std::fprintf(stderr,"APP SMOKE FAILED: slow-motion toggle\n"); return NO;
	}
	for(ATFrameRateMode mode : {kATFrameRateMode_Broadcast,kATFrameRateMode_Integral,kATFrameRateMode_Hardware}) {
		NSString *title=mode==kATFrameRateMode_Hardware ? @"Match Hardware" : mode==kATFrameRateMode_Broadcast ? @"Broadcast (59.94/50)" : @"Integral (60/50)";
		NSMenuItem *item=[frame itemWithTitle:title];
		if(!send(item) || application->GetFrameRateMode()!=mode || ![self validateMenuItem:item] || item.state!=NSControlStateValueOn) {
			std::fprintf(stderr,"APP SMOKE FAILED: frame-rate menu mode %u\n",(unsigned)mode); return NO;
		}
	}
	application->SetTurboPulse(false);
	application->SetSpeedModifier(0.0f);
	application->SetFrameRateMode(kATFrameRateMode_Hardware);
	application->SetTurboEnabled(false);
	application->SetSlowMotionEnabled(false);
	if(sim->GetScheduler()->GetTick64()!=initialTick || sim->GetCPU().GetPC()!=initialPC || sim->TicksSinceColdReset()!=initialResetTicks) {
		std::fprintf(stderr,"APP SMOKE FAILED: speed changes advanced or reset the machine\n"); return NO;
	}
	return YES;
}
-(BOOL)verifyEnhancedTextMenusForSmoke {
	NSMenu *text=[settingsMenu itemWithTitle:@"Enhanced Text"].submenu;
	NSMenuItem *hardware=[text itemWithTitle:@"Hardware Text"],*off=[text itemWithTitle:@"Off"],*software=[text itemWithTitle:@"Software Terminal"];
	if(!hardware || !off || !software || hardware.tag!=kATUIEnhancedTextMode_Hardware || off.tag!=kATUIEnhancedTextMode_None || software.tag!=kATUIEnhancedTextMode_Software
		|| ![NSApp sendAction:hardware.action to:hardware.target from:hardware]
		|| application->GetEnhancedTextMode()!=kATUIEnhancedTextMode_Hardware
		|| application->GetEnhancedTextUI().GetText().find(U"Ready")==std::u32string::npos) {
		std::fprintf(stderr,"APP SMOKE FAILED: enhanced-text hardware menu or BASIC presentation\n"); return NO;
	}
	if(![self validateMenuItem:hardware] || hardware.state!=NSControlStateValueOn
		|| ![NSApp sendAction:off.action to:off.target from:off] || application->GetEnhancedTextMode()!=kATUIEnhancedTextMode_None) {
		std::fprintf(stderr,"APP SMOKE FAILED: enhanced-text menu selection or return to video\n"); return NO;
	}
	return YES;
}
-(BOOL)verifyFirmwareMenusForSmoke {
	NSMenu *kernel=[[settingsMenu itemWithTitle:@"Operating System Firmware"] submenu];
	NSMenu *basic=[[settingsMenu itemWithTitle:@"BASIC Firmware"] submenu];
	if(!firmwareMenus || !kernel || !basic || ![kernel.title isEqualToString:@"Operating System Firmware"] || ![basic.title isEqualToString:@"BASIC Firmware"]) {
		std::fprintf(stderr,"APP SMOKE FAILED: native firmware menus are missing\n"); return NO;
	}
	auto findFirmware=[](NSMenu *menu,uint64 id) -> NSMenuItem * {
		for(NSMenuItem *item in menu.itemArray)
			if([item.representedObject isKindOfClass:NSNumber.class] && [item.representedObject unsignedLongLongValue]==id) return item;
		return nil;
	};
	auto send=[](NSMenuItem *item) -> bool { return item && item.target && [NSApp sendAction:item.action to:item.target from:item]; };
	firmwareMenus->Refresh();
	NSMenuItem *autoselectKernel=findFirmware(kernel,0);
	NSMenuItem *standardKernel=findFirmware(kernel,kATFirmwareId_Kernel_LLE);
	NSMenuItem *autoselectBasic=findFirmware(basic,0);
	if(!autoselectKernel || !standardKernel || !autoselectBasic || autoselectKernel!=kernel.itemArray.firstObject) {
		std::fprintf(stderr,"APP SMOKE FAILED: firmware menus lack Autoselect or built-in entries\n"); return NO;
	}
	auto& sim=application->GetSimulator();
	const uint64 originalKernel=sim.GetKernelId();
	const uint64 originalBasic=sim.GetBasicId();
	if(!send(standardKernel) || sim.GetKernelId()!=kATFirmwareId_Kernel_LLE) {
		std::fprintf(stderr,"APP SMOKE FAILED: selecting built-in kernel menu item\n"); return NO;
	}
	firmwareMenus->Refresh();
	autoselectKernel=findFirmware(kernel,0);
	if(!send(autoselectKernel) || sim.GetKernelId()!=0) {
		std::fprintf(stderr,"APP SMOKE FAILED: selecting kernel Autoselect\n"); return NO;
	}
	if(!application->SelectKernelFirmware(originalKernel)) {
		std::fprintf(stderr,"APP SMOKE FAILED: restoring kernel after menu exercise\n"); return NO;
	}
	firmwareMenus->Refresh();
	autoselectBasic=findFirmware(basic,0);
	if(!send(autoselectBasic) || sim.GetBasicId()!=0 || !application->SelectBASICFirmware(originalBasic)) {
		std::fprintf(stderr,"APP SMOKE FAILED: BASIC firmware menu or Autoselect\n"); return NO;
	}
	firmwareMenus->Refresh();
	NSMenuItem *selectedKernel=findFirmware(kernel,originalKernel);
	NSMenuItem *selectedBasic=findFirmware(basic,originalBasic);
	if(!selectedKernel || selectedKernel.state!=NSControlStateValueOn || !selectedBasic || selectedBasic.state!=NSControlStateValueOn) {
		std::fprintf(stderr,"APP SMOKE FAILED: firmware menu checkmarks did not follow restored selections\n"); return NO;
	}
	return YES;
}
-(void)dealloc { [smokeTimer invalidate]; [smokeTimer release]; [initialPath release]; if(firmwareMenus) firmwareMenus->Detach(); firmwareMenus=nullptr; if(systemSettings) systemSettings->Detach(); systemSettings=nullptr; [settingsMenu release]; settingsMenu=nil; application=nullptr; [super dealloc]; }
@end

namespace {
NSMenu *Menu(NSMenu *bar,NSString *title) {
	NSMenuItem *heading=[[[NSMenuItem alloc] initWithTitle:title action:nil keyEquivalent:@""] autorelease]; NSMenu *menu=[[[NSMenu alloc] initWithTitle:title] autorelease]; heading.submenu=menu; [bar addItem:heading]; return menu;
}
NSMenuItem *Item(NSMenu *menu,NSString *title,SEL action,NSString *key,id target,const char *command=nullptr) {
	NSMenuItem *item=[[[NSMenuItem alloc] initWithTitle:title action:action keyEquivalent:key] autorelease];
	item.target=target;
	if(command) { item.identifier=[NSString stringWithUTF8String:command]; item.representedObject=item.identifier; }
	[menu addItem:item]; return item;
}
NSMenu *CreateSystemSettingsMenu(ATApplicationDelegate *delegate) {
	NSMenu *settings=[[[NSMenu alloc] initWithTitle:@"Configure System"] autorelease];
	NSMenu *video=Menu(settings,@"Video Standard");
	Item(video,@"NTSC",@selector(setNTSC:),@"",delegate,"Video.StandardNTSC");
	Item(video,@"PAL",@selector(setPAL:),@"",delegate,"Video.StandardPAL");
	NSMenu *speed=Menu(settings,@"Speed");
	for(NSInteger percent : {25,50,100,200}) {
		NSMenuItem *item=Item(speed,[NSString stringWithFormat:@"%ld%%",(long)percent],@selector(setSpeedPreset:),@"",delegate); item.tag=percent;
	}
	[speed addItem:NSMenuItem.separatorItem]; Item(speed,@"Slow Motion",@selector(toggleSlowMotion:),@"",delegate,"System.ToggleSlowMotion");
	NSMenu *frame=Menu(speed,@"Frame Rate");
	Item(frame,@"Match Hardware",@selector(setFrameRateMode:),@"",delegate,"System.FrameRateModeHardware").tag=kATFrameRateMode_Hardware;
	Item(frame,@"Broadcast (59.94/50)",@selector(setFrameRateMode:),@"",delegate,"System.FrameRateModeBroadcast").tag=kATFrameRateMode_Broadcast;
	Item(frame,@"Integral (60/50)",@selector(setFrameRateMode:),@"",delegate,"System.FrameRateModeIntegral").tag=kATFrameRateMode_Integral;
	NSMenu *text=Menu(settings,@"Enhanced Text");
	const char *textCommands[]={"Video.EnhancedTextOff","Video.EnhancedTextHardware","Video.EnhancedTextSoftware"};
	for(NSInteger mode=0;mode<kATUIEnhancedTextModeCount;++mode) {
		NSString *title=mode==kATUIEnhancedTextMode_None ? @"Off" : mode==kATUIEnhancedTextMode_Hardware ? @"Hardware Text" : @"Software Terminal";
		Item(text,title,@selector(selectEnhancedText:),@"",delegate,textCommands[mode]).tag=mode;
	}
	NSMenu *caption=Menu(settings,@"Window Title");
	Item(caption,@"Window Title…",@selector(editWindowTitle:),@"",delegate,"Mac.WindowTitle.Edit");
	Item(caption,@"Show FPS in Title",@selector(toggleWindowTitleFPS:),@"",delegate,"Mac.WindowTitle.ShowFPS");
	Item(settings,@"ROM Images…",@selector(firmwareCatalog:),@"",delegate,"System.ROMImagesDialog");
	NSMenu *environment=Menu(settings,@"Environment");
	Item(environment,@"Reset when changing cartridges",@selector(toggleSettingsFlag:),@"",delegate,"Options.ToggleAutoResetCartridge");
	Item(environment,@"Reset when toggling internal BASIC",@selector(toggleSettingsFlag:),@"",delegate,"Options.ToggleAutoResetBasic");
	Item(environment,@"Reset when changing video standard",@selector(toggleSettingsFlag:),@"",delegate,"Options.ToggleAutoResetVideoStandard");
	NSMenu *boot=Menu(settings,@"Boot");
	Item(boot,@"Unload Cartridges When Booting",@selector(toggleSettingsFlag:),@"",delegate,"Options.ToggleBootUnloadCartridges");
	Item(boot,@"Unload Disks When Booting",@selector(toggleSettingsFlag:),@"",delegate,"Options.ToggleBootUnloadDisks");
	Item(boot,@"Unload Tapes When Booting",@selector(toggleSettingsFlag:),@"",delegate,"Options.ToggleBootUnloadTapes");
	[boot addItem:NSMenuItem.separatorItem];
	NSMenu *loadMode=Menu(boot,@"Program Load Mode");
	const struct { NSString *title; const char *command; ATHLEProgramLoadMode mode; } modes[]={
		{@"Default","System.ProgramLoadModeDefault",kATHLEProgramLoadMode_Default},
		{@"Disk Boot","System.ProgramLoadModeDiskBoot",kATHLEProgramLoadMode_DiskBoot},
		{@"Type 3 Poll","System.ProgramLoadModeType3Poll",kATHLEProgramLoadMode_Type3Poll},
		{@"Deferred","System.ProgramLoadModeDeferred",kATHLEProgramLoadMode_Deferred},
	};
	for(const auto& mode:modes) Item(loadMode,mode.title,@selector(selectProgramLoadMode:),@"",delegate,mode.command).tag=mode.mode;
	Item(boot,@"Randomize Program Launch Delay",@selector(toggleProgramLaunchDelayRandomization:),@"",delegate,"System.ToggleProgramLaunchDelayRandomization");
	[boot addItem:NSMenuItem.separatorItem];
	Item(boot,@"Boot Settings…",@selector(bootSettings:),@"",delegate,"Mac.BootSettings");
	NSMenu *keyboard=Menu(settings,@"Keyboard");
	auto keyboardItem=[delegate](NSMenu *menu,NSString *title,const char *command,NSString *help=nil) {
		NSMenuItem *item=Item(menu,title,@selector(executeDisplayCommand:),@"",delegate,command); if(help) item.toolTip=help; return item;
	};
	NSMenu *layout=Menu(keyboard,@"Layout");
	keyboardItem(layout,@"Natural: Map host keys by typed character","Input.KeyboardLayoutNatural",@"Natural maps letters and symbols and is best for typing (Shift+2 = @). Direct maps keys by position instead for programs that have non-typing keyboard usage (Shift+2 = \"). Custom allows all key combinations to be remapped as needed.");
	keyboardItem(layout,@"Direct: Map host keys by location","Input.KeyboardLayoutDirect",@"Direct maps keys by position instead for programs that have non-typing keyboard usage (Shift+2 = \"). Natural maps letters and symbols and is best for typing (Shift+2 = @).");
	keyboardItem(layout,@"Custom layout","Input.KeyboardLayoutCustom",@"Custom allows all key combinations to be remapped as needed.");
	NSMenu *keyMode=Menu(keyboard,@"Key press mode");
	keyboardItem(keyMode,@"Cooked keys","Input.KeyboardModeCooked",@"Control how keys are sent to the emulation. Cooked mode sends key presses, reducing dropped or duplicate characters for easier typing in productivity apps. Raw mode lets programs sense held keys for better compatibility with non-typing uses and is best for games. Full raw scan is the most accurate mode and emulates keyboard scanning delays (seldom needed).");
	keyboardItem(keyMode,@"Raw keys","Input.KeyboardModeRaw",@"Control how keys are sent to the emulation. Raw mode lets programs sense held keys for better compatibility with non-typing uses and is best for games. Cooked mode sends key presses, reducing dropped or duplicate characters for easier typing in productivity apps. Full raw scan is the most accurate mode and emulates keyboard scanning delays (seldom needed).");
	keyboardItem(keyMode,@"Full raw keyboard scan","Input.KeyboardModeFullScan",@"Control how keys are sent to the emulation. Full raw scan is the most accurate mode and emulates keyboard scanning delays (seldom needed). Cooked mode sends key presses, reducing dropped or duplicate characters for easier typing in productivity apps. Raw mode lets programs sense held keys for better compatibility with non-typing uses and is best for games.");
	NSMenu *arrowMode=Menu(keyboard,@"Arrow key mode");
	keyboardItem(arrowMode,@"Arrows by default; Ctrl inverted","Input.KeyboardArrowModeDefault",@"The default mode flips Ctrl on arrow keys so they work naturally as arrows and Ctrl must be held to access the non-arrow functions.");
	keyboardItem(arrowMode,@"Arrows by default; Ctrl/Shift states mapped directly","Input.KeyboardArrowModeAutoCtrl",@"This mode maps Shift+arrow and Ctrl+arrow directly but does not allow access to the non-arrow states of the keys.");
	keyboardItem(arrowMode,@"Map host keys directly to -/=/+/*","Input.KeyboardArrowModeRaw",@"This mode directly maps the host arrow keys to -/=/+/* as on the original keyboard.");
	keyboardItem(keyboard,@"Allow SHIFT key to be detected on cold reset","Input.ToggleAllowShiftOnReset",@"Control whether the emulation detects the SHIFT key if it is held when a cold reset occurs. By default this is suppressed so that the default Shift+F5 shortcut for a cold reset does not also cause cartridges to see SHIFT held on boot. Enabling this option allows SHIFT to be sensed.");
	keyboardItem(keyboard,@"Enable F1-F4 as 1200XL function keys","Input.Toggle1200XLFunctionKeys",@"Map F1-F4 in the default keyboard layouts to the F1-F4 keys on the 1200XL keyboard. These keys were only present on the 1200XL and are rarely used. Note that this overrides the default F2-F4 keys for Start/Select/Option unless you remap those in a custom layout.");
	keyboardItem(keyboard,@"Share non-modifier host keys between keyboard and input maps","Input.ToggleAllowInputMapKeyboardOverlap",@"Allow the same non-Ctrl/Shift key to be mapped by the keyboard and an input map. If disabled, input maps have priority and conflicting keyboard mappings are ignored. If enabled, both the input map and keyboard mapping activate; for instance, the joystick and keyboard can both use the host arrow keys.");
	keyboardItem(keyboard,@"Share modifier host keys between keyboard and input maps","Input.ToggleAllowInputMapKeyboardModifierOverlap",@"Allow Ctrl/Shift keys to be shared between the keyboard and input maps. If disabled, input maps using Ctrl/Shift block those keys from the keyboard. If enabled, both the keyboard and input maps respond when those keys are bound.");
	keyboardItem(keyboard,@"Copy default layout to custom layout","Input.KeyboardCopyToCustomLayout",@"Copy one of the default layouts to the custom layout as a starting point.");
	keyboardItem(keyboard,@"Customize layout…","Input.KeyboardCustomizeLayoutDialog",@"Open the custom keyboard layout editor.");
	NSMenu *devices=Menu(settings,@"Devices");
	Item(devices,@"Configure Devices…",@selector(configureDevices:),@"",delegate,"System.DevicesDialog");
	[devices addItem:NSMenuItem.separatorItem];
	Item(devices,@"Browser (B:)",@selector(browser:),@"",delegate,"Mac.Devices.Browser");
	Item(devices,@"Add Custom Device…",@selector(addCustom:),@"",delegate,"Mac.Devices.AddCustom");
	Item(devices,@"Remove Custom Devices",@selector(removeCustom:),@"",delegate,"Mac.Devices.RemoveCustom");
	[devices addItem:NSMenuItem.separatorItem];
	Item(devices,@"Local Serial Port…",@selector(addPipeSerial:),@"",delegate,"Mac.Devices.AddLocalSerial");
	Item(devices,@"Remove Local Serial Ports",@selector(removePipeSerial:),@"",delegate,"Mac.Devices.RemoveLocalSerial");
	return settings;
}
void CreateMenu(ATApplicationDelegate *delegate) {
	vdfastvector<uint8> resource;
	if(!ATLoadMiscResource(IDR_MENU_DEFAULT,resource)) throw MyError("Cannot load the default menu definition.");
	const VDStringW text=VDTextU8ToW((const char *)resource.data(),(int)resource.size());
	const ATMenuDefinition definition=ATParseMenuDefinition(text.data(),text.size());
	auto resolve=[delegate](const ATMenuDefinitionItem& entry,void *nativeItem) -> bool {
		NSMenuItem *item=(NSMenuItem *)nativeItem; const char *command=entry.mCommand.c_str();
		struct Binding { const char *command; SEL action; NSString *key; };
		const Binding bindings[]={
			{"File.BootImage",@selector(bootImage:),@"b"}, {"File.OpenImage",@selector(openFile:),@"o"},
			{"File.LoadState",@selector(loadState:),@"l"}, {"File.SaveState",@selector(saveState:),@"s"},
			{"File.QuickLoadState",@selector(quickLoadState:),@"l"}, {"File.QuickSaveState",@selector(quickSaveState:),@"s"},
			{"View.ToggleFullScreen",@selector(toggleFullScreen:),@"f"}, {"View.CustomizeHUD",@selector(customize:),@""},
			{"Edit.CopyText",@selector(copy:),@""}, {"Edit.PasteText",@selector(paste:),@""},
			{"System.Configure",@selector(configureSystem:),@""},
			{"System.WarmReset",@selector(warmReset:),@"r"}, {"System.ColdReset",@selector(coldReset:),@"R"},
			{"System.ColdResetComputerOnly",@selector(coldResetComputerOnly:),@""}, {"System.TogglePause",@selector(pause:),@"p"},
			{"System.ToggleWarpSpeed",@selector(toggleTurbo:),@""}, {"System.TogglePauseWhenInactive",@selector(togglePauseWhenInactive:),@""},
			{"System.ToggleBASIC",@selector(toggleBasic:),@""},
			{"Cart.Attach",@selector(attachCartridge:),@""}, {"Cart.Detach",@selector(detachCartridge:),@""},
			{"Cart.AttachSecond",@selector(attachSecondCartridge:),@""}, {"Cart.DetachSecond",@selector(detachSecondCartridge:),@""},
			{"Input.InputSetupDialog",@selector(joystickSetup:),@""}, {"Input.CaptureMouse",@selector(captureMouse:),@"m"},
			{"Input.RecalibrateLightPen",@selector(executeDisplayCommand:),@""},
			{"Input.LightPenDialog",@selector(executeDisplayCommand:),@""},
			{"Tools.KeyboardShortcutsDialog",@selector(executeDisplayCommand:),@""},
			{"Input.ToggleAutoCaptureMouse",@selector(toggleMouseAutoCapture:),@""},
			{"Debug.ToggleDebugger",@selector(toggleDebugger:),@"d"}, {"Debug.RunStop",@selector(debugRunBreak:),@""},
			{"Debug.Break",@selector(debugger:),@""}, {"Debug.StepInto",@selector(debugStepInto:),@""},
			{"Help.Contents",@selector(help:),@""}
		};
		const char *displayCommands[]={
			"View.NextFilterMode","View.FilterModePoint","View.FilterModeBilinear","View.FilterModeSharpBilinear","View.FilterModeBicubic","View.FilterModeDefault",
			"View.FilterSharpnessSofter","View.FilterSharpnessSoft","View.FilterSharpnessNormal","View.FilterSharpnessSharp","View.FilterSharpnessSharper",
			"View.StretchFitToWindow","View.StretchPreserveAspectRatio","View.StretchPreserveAspectRatioInt","View.StretchSquarePixels","View.StretchSquarePixelsInt",
			"View.ResetViewFrame","View.ResetPan","View.ResetZoom","View.PanZoomTool"
		};
		for(const char *displayCommand:displayCommands) if(!std::strcmp(command,displayCommand)) { item.target=delegate; item.action=@selector(executeDisplayCommand:); return true; }
		for(const auto& binding:bindings) if(!std::strcmp(command,binding.command)) {
			item.target=delegate; item.action=binding.action; item.keyEquivalent=binding.key;
			if(!std::strcmp(command,"File.QuickLoadState") || !std::strcmp(command,"File.QuickSaveState") || !std::strcmp(command,"Input.CaptureMouse"))
				item.keyEquivalentModifierMask=NSEventModifierFlagCommand|NSEventModifierFlagShift;
			if(!std::strcmp(command,"View.ToggleFullScreen")) item.keyEquivalentModifierMask=NSEventModifierFlagCommand|NSEventModifierFlagControl;
			if(!std::strcmp(command,"Input.CaptureMouse")) item.toolTip=@"Press Escape to release the mouse.";
			return true;
		}
		const std::pair<const char *,int> delays[]={{"System.PowerOnDelayAuto",-1},{"System.PowerOnDelayNone",0},{"System.PowerOnDelay1s",10},{"System.PowerOnDelay2s",20},{"System.PowerOnDelay3s",30}};
		for(const auto& [name,value]:delays) if(!std::strcmp(command,name)) { item.target=delegate; item.action=@selector(setPowerOnDelay:); item.tag=value; return true; }
		if(!std::strcmp(command,"File.Exit") || !std::strcmp(command,"Help.About")) { item.target=NSApp; item.action=!std::strcmp(command,"File.Exit") ? @selector(terminate:) : @selector(orderFrontStandardAboutPanel:); return true; }
		if(!std::strcmp(command,"Window.Close")) { item.target=nil; item.action=@selector(performClose:); item.keyEquivalent=@"w"; return true; }
		return false;
	};
	NSMenu *bar=(NSMenu *)ATCreateMacApplicationMenuBar(definition,resolve);
	NSMenu *app=Menu(bar,@"Altirra");
	Item(app,@"About Altirra",@selector(orderFrontStandardAboutPanel:),@"",NSApp);
	[app addItem:NSMenuItem.separatorItem]; Item(app,@"Hide Altirra",@selector(hide:),@"h",NSApp);
	[app addItem:NSMenuItem.separatorItem]; Item(app,@"Quit Altirra",@selector(terminate:),@"q",NSApp);
	NSMenuItem *appItem=[[bar.itemArray lastObject] retain]; [bar removeItem:appItem]; [bar insertItem:appItem atIndex:0]; [appItem release];
	NSMenu *edit=Menu(bar,@"Edit"); Item(edit,@"Copy",@selector(copy:),@"c",nil); Item(edit,@"Paste",@selector(paste:),@"v",nil);
	NSMenuItem *editItem=[[bar.itemArray lastObject] retain]; [bar removeItem:editItem]; [bar insertItem:editItem atIndex:2]; [editItem release];
	NSMenu *input=[bar itemWithTitle:@"Input"].submenu;
	[input addItem:NSMenuItem.separatorItem];
	delegate->mouseMenu=Menu(input,@"Mouse"); delegate->mouseMenu.delegate=delegate;
	delegate->joystickMenu=Menu(input,@"Controller"); delegate->joystickMenu.delegate=delegate;
	Item(input,@"Release Mouse",@selector(releaseMouse:),@"",delegate,"Mac.Input.ReleaseMouse");
	Item(input,@"Rescan Controllers",@selector(rescanJoysticks:),@"",delegate,"Mac.Input.RescanControllers");
	Item(input,@"Controller Status…",@selector(joystickStatus:),@"",delegate,"Mac.Input.ControllerStatus");
	NSMenu *debugWindow=[[bar itemWithTitle:@"Debug"].submenu itemWithTitle:@"Window"].submenu;
	[debugWindow addItem:NSMenuItem.separatorItem];
	Item(debugWindow,@"Audio Monitor",@selector(audio:),@"",delegate,"Mac.Debug.AudioMonitor");
	Item(debugWindow,@"Diagnostic Console",@selector(diagnostics:),@"",delegate,"Mac.Debug.Diagnostics");
	NSMenu *windows=[bar itemWithTitle:@"Window"].submenu;
	[windows addItem:NSMenuItem.separatorItem];
	Item(windows,@"Minimize",@selector(performMiniaturize:),@"m",nil);
	Item(windows,@"Zoom",@selector(performZoom:),@"",nil);
	NSApp.windowsMenu=windows; NSApp.helpMenu=[bar itemWithTitle:@"Help"].submenu;
	delegate->settingsMenu=[CreateSystemSettingsMenu(delegate) retain];
	NSApp.mainMenu=bar;
}
}
int main(int argc,char **argv) {
	@autoreleasepool {
		CPUEnableExtensions(CPUCheckForExtensions()); [NSApplication sharedApplication];
		ATApplicationDelegate *delegate=[[ATApplicationDelegate alloc] init];
		for(int i=1;i<argc;++i) { if(!std::strcmp(argv[i],"--smoke-test")) delegate->smoke=YES; else if(argv[i][0]!='-') { [delegate->initialPath release]; delegate->initialPath=[[NSString alloc] initWithUTF8String:argv[i]]; } }
		IVDRegistryProvider *previousRegistry=VDGetRegistryProvider(); std::unique_ptr<VDRegistryProviderMemory> smokeRegistry;
		if(delegate->smoke) { smokeRegistry=std::make_unique<VDRegistryProviderMemory>(); VDSetRegistryProvider(smokeRegistry.get()); }
		[NSApp setActivationPolicy:delegate->smoke ? NSApplicationActivationPolicyProhibited : NSApplicationActivationPolicyRegular];
		NSApp.delegate=delegate; CreateMenu(delegate); [NSApp run];
		if(delegate->firmwareMenus) delegate->firmwareMenus->Detach(); if(delegate->systemSettings) delegate->systemSettings->Detach(); if(delegate->application) delegate->application->Destroy(); NSApp.delegate=nil; [delegate release]; VDSetRegistryProvider(previousRegistry); VDCPUCleanupExtensions();
	}
	return gExitCode;
}
