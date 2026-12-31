// Exercise the native modeless Configure System window with real AppKit menus.
#import <AppKit/AppKit.h>
#include <systemsettings_macos.h>
#include <at/attest/portabletest.h>
#include <string>

namespace {
NSButton *FindButton(NSView *view,NSString *identifier) {
	if([view isKindOfClass:NSButton.class] && [view.identifier isEqualToString:identifier]) return (NSButton *)view;
	for(NSView *child in view.subviews) if(NSButton *found=FindButton(child,identifier)) return found;
	return nil;
}
NSWindow *CreateParentWindow() {
	[NSApplication sharedApplication];
	NSWindow *window=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,420,280)
		styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO];
	window.releasedWhenClosed=NO; window.title=@"Settings Test Parent"; [window orderFront:nil]; return window;
}
NSMenu *CreateSettingsMenu(id target,SEL action) {
	NSMenu *menu=[[NSMenu alloc] initWithTitle:@"System"];
	NSMenuItem *leaf=[[NSMenuItem alloc] initWithTitle:@"Test Action" action:action keyEquivalent:@""];
	leaf.identifier=@"test.system.action"; leaf.target=target; [menu addItem:leaf]; [leaf release];
	NSMenu *submenu=[[NSMenu alloc] initWithTitle:@"Firmware"];
	NSMenuItem *firmware=[[NSMenuItem alloc] initWithTitle:@"Firmware Choice" action:action keyEquivalent:@""];
	firmware.identifier=@"test.system.firmware"; firmware.target=target; firmware.representedObject=@"firmware-stable-id"; [submenu addItem:firmware]; [firmware release];
	NSMenuItem *heading=[[NSMenuItem alloc] initWithTitle:@"Operating System Firmware" action:nil keyEquivalent:@""];
	heading.identifier=@"test.system.firmware-popup"; heading.submenu=submenu; [menu addItem:heading]; [heading release]; [submenu release];
	return menu;
}
}

@interface ATSystemSettingsTestTarget : NSObject { @public NSUInteger mCallCount; ATMacSystemSettings *mSettings; BOOL mSenderSurvivedDetach; }
-(void)selectItem:(id)sender;
-(void)detachFromItem:(id)sender;
@end
@implementation ATSystemSettingsTestTarget
-(void)selectItem:(id)sender { (void)sender; ++mCallCount; }
-(void)detachFromItem:(id)sender { ++mCallCount; if(mSettings) mSettings->Detach(); mSenderSurvivedDetach=[((NSButton *)sender).identifier isEqualToString:@"test.system.action"]; }
@end

bool ATTestAltirraSystemSettingsMacWindowLifecycle(ATPortableTestContext& context) {
	@autoreleasepool {
		NSWindow *parent=CreateParentWindow(); ATSystemSettingsTestTarget *target=[[ATSystemSettingsTestTarget alloc] init];
		NSMenu *menu=CreateSettingsMenu(target,@selector(selectItem:)); vdrefptr<ATMacSystemSettings> settings=ATCreateMacSystemSettings();
		settings->Attach(parent,menu);
		AT_PORTABLE_TEST_ASSERT(context,settings->GetSettingsMenu()==menu && !settings->IsVisible() && !settings->GetWindowHandle());
		settings->Show(); NSWindow *window=(NSWindow *)settings->GetWindowHandle();
		AT_PORTABLE_TEST_ASSERT(context,window && settings->IsVisible() && window.parentWindow==parent);
		settings->Hide(); AT_PORTABLE_TEST_ASSERT(context,!settings->IsVisible());
		settings->Show(); AT_PORTABLE_TEST_ASSERT(context,settings->IsVisible());
		[(NSWindow *)settings->GetWindowHandle() performClose:nil];
		AT_PORTABLE_TEST_ASSERT(context,!settings->IsVisible() && settings->GetWindowHandle());
		settings->Show(); AT_PORTABLE_TEST_ASSERT(context,settings->IsVisible());
		settings->Detach(); AT_PORTABLE_TEST_ASSERT(context,!settings->IsVisible() && !settings->GetWindowHandle() && !settings->GetSettingsMenu());
		[menu release]; [parent close]; [parent release]; [target release];
	}
	return true;
}

bool ATTestAltirraSystemSettingsMacLeafDispatchAndSubmenuOwnership(ATPortableTestContext& context) {
	@autoreleasepool {
		NSWindow *parent=CreateParentWindow(); ATSystemSettingsTestTarget *target=[[ATSystemSettingsTestTarget alloc] init];
		NSMenu *menu=CreateSettingsMenu(target,@selector(selectItem:)); NSMenu *originalSubmenu=[[menu itemWithTitle:@"Operating System Firmware"] submenu];
		vdrefptr<ATMacSystemSettings> settings=ATCreateMacSystemSettings(); settings->Attach(parent,menu); settings->Show();
		NSWindow *window=(NSWindow *)settings->GetWindowHandle();
		NSButton *leaf=FindButton(window.contentView,@"test.system.action");
		NSButton *popup=FindButton(window.contentView,@"test.system.firmware-popup");
		AT_PORTABLE_TEST_ASSERT(context,leaf && leaf.enabled && popup);
		NSMenuItem *heading=[menu itemWithTitle:@"Operating System Firmware"];
		AT_PORTABLE_TEST_ASSERT(context,settings->GetSettingsMenu()==menu && heading.submenu==originalSubmenu && [heading.submenu itemWithTitle:@"Firmware Choice"]);
		AT_PORTABLE_TEST_ASSERT(context,[NSApp sendAction:leaf.action to:leaf.target from:leaf] && target->mCallCount==1);
		AT_PORTABLE_TEST_ASSERT(context,[popup.title isEqualToString:@"Operating System Firmware…"]);
		AT_PORTABLE_TEST_ASSERT(context,[popup valueForKey:@"sourceItem"]==heading && [(NSMenuItem *)[popup valueForKey:@"sourceItem"] submenu]==originalSubmenu);
		settings->Detach(); [menu release]; [parent close]; [parent release]; [target release];
	}
	return true;
}

bool ATTestAltirraSystemSettingsMacRebuildShowsLateMenuItems(ATPortableTestContext& context) {
	@autoreleasepool {
		NSWindow *parent=CreateParentWindow(); ATSystemSettingsTestTarget *target=[[ATSystemSettingsTestTarget alloc] init];
		NSMenu *menu=CreateSettingsMenu(target,@selector(selectItem:)); vdrefptr<ATMacSystemSettings> settings=ATCreateMacSystemSettings();
		settings->Attach(parent,menu); settings->Show(); NSWindow *window=(NSWindow *)settings->GetWindowHandle();
		NSButton *oldButton=[FindButton(window.contentView,@"test.system.action") retain];
		AT_PORTABLE_TEST_ASSERT(context,oldButton);
		NSMenuItem *late=[[NSMenuItem alloc] initWithTitle:@"Added Later" action:@selector(selectItem:) keyEquivalent:@""];
		late.identifier=@"test.system.late"; late.target=target; late.representedObject=@"late-stable-id"; [menu addItem:late]; [late release];
		settings->Show(); NSButton *button=FindButton(window.contentView,@"test.system.late");
		AT_PORTABLE_TEST_ASSERT(context,!oldButton.enabled && !oldButton.target && !oldButton.action && ![oldButton valueForKey:@"sourceItem"]);
		[oldButton release];
		AT_PORTABLE_TEST_ASSERT(context,button && [button.title isEqualToString:@"Added Later"] && [[button valueForKey:@"representedObject"] isEqual:@"late-stable-id"]);
		AT_PORTABLE_TEST_ASSERT(context,[NSApp sendAction:button.action to:button.target from:button] && target->mCallCount==1);
		settings->Detach(); [menu release]; [parent close]; [parent release]; [target release];
	}
	return true;
}

bool ATTestAltirraSystemSettingsMacParentCloseDetaches(ATPortableTestContext& context) {
	@autoreleasepool {
		NSWindow *parent=CreateParentWindow(); ATSystemSettingsTestTarget *target=[[ATSystemSettingsTestTarget alloc] init];
		NSMenu *menu=CreateSettingsMenu(target,@selector(selectItem:)); vdrefptr<ATMacSystemSettings> settings=ATCreateMacSystemSettings();
		settings->Attach(parent,menu); settings->Show(); AT_PORTABLE_TEST_ASSERT(context,settings->IsVisible());
		[parent close];
		AT_PORTABLE_TEST_ASSERT(context,!settings->IsVisible() && !settings->GetWindowHandle() && !settings->GetSettingsMenu());
		[menu release]; [parent release]; [target release];
	}
	return true;
}

bool ATTestAltirraSystemSettingsMacReentrantDetachDuringDispatch(ATPortableTestContext& context) {
	@autoreleasepool {
		NSWindow *parent=CreateParentWindow(); ATSystemSettingsTestTarget *target=[[ATSystemSettingsTestTarget alloc] init];
		NSMenu *menu=CreateSettingsMenu(target,@selector(detachFromItem:)); vdrefptr<ATMacSystemSettings> settings=ATCreateMacSystemSettings(); target->mSettings=(ATMacSystemSettings *)settings;
		settings->Attach(parent,menu); settings->Show(); NSButton *leaf=FindButton(((NSWindow *)settings->GetWindowHandle()).contentView,@"test.system.action");
		AT_PORTABLE_TEST_ASSERT(context,leaf && [NSApp sendAction:leaf.action to:leaf.target from:leaf]);
		AT_PORTABLE_TEST_ASSERT(context,target->mCallCount==1 && target->mSenderSurvivedDetach && !settings->GetWindowHandle() && !settings->GetSettingsMenu());
		settings=nullptr; target->mSettings=nullptr; [menu release]; [parent close]; [parent release]; [target release];
	}
	return true;
}
