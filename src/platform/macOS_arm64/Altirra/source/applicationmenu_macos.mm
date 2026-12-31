#import <AppKit/AppKit.h>
#include <applicationmenu_macos.h>
#include <vd2/system/Error.h>
#include <vd2/system/strutil.h>
#include <cstring>
#include <vector>

namespace {
NSString *MenuString(const wchar_t *text) {
	if(!text) return @"";
	const VDStringA utf8=VDTextWToU8(text,-1);
	return [NSString stringWithUTF8String:utf8.c_str()] ?: @"";
}
NSString *CommandString(const char *text) {
	return text ? [NSString stringWithUTF8String:text] : nil;
}
NSString *DisplayTitle(const ATMenuDefinitionItem& definition) {
	const VDStringW stripped=ATStripMenuMnemonics(definition.mText.c_str());
	VDStringW title=stripped;
	const bool diskDriveCommand=definition.mCommand.size()>=11
		&& (!std::memcmp(definition.mCommand.c_str(),"Disk.Attach",11) || !std::memcmp(definition.mCommand.c_str(),"Disk.Detach",11));
	if(diskDriveCommand && title.size() && title.back()==L'%') title.pop_back();
	return MenuString(title.c_str());
}
void SetIdentity(NSMenuItem *item,const ATMenuDefinitionItem& definition) {
	if(definition.mCommand.empty()) return;
	NSString *command=CommandString(definition.mCommand.c_str());
	item.identifier=command;
	item.representedObject=command;
}
void InvalidDepth(const ATMenuDefinitionItem& item) {
	throw MyError("Invalid native menu depth at line %u.",item.mLine);
}
NSMenuItem *FindCommandItem(NSMenu *menu,NSString *command) {
	for(NSMenuItem *item in menu.itemArray) {
		if([item.identifier isEqualToString:command]) return item;
		if(item.submenu) if(NSMenuItem *found=FindCommandItem(item.submenu,command)) return found;
	}
	return nil;
}
}

void *ATCreateMacApplicationMenuBar(
	const ATMenuDefinition& definition,
	const vdfunction<bool(const ATMenuDefinitionItem&, void *menuItem)>& resolver) {
	NSMenu *bar=[[[NSMenu alloc] initWithTitle:@""] autorelease];
	std::vector<NSMenu *> menus;
	menus.push_back(bar);

	for(const ATMenuDefinitionItem& entry:definition) {
		if(entry.mDepth>=menus.size()) InvalidDepth(entry);
		menus.resize(entry.mDepth+1);
		NSMenu *parent=menus[entry.mDepth];
		NSString *title=DisplayTitle(entry);

		switch(entry.mKind) {
			case ATMenuDefinitionKind::Popup: {
				NSMenuItem *item=[[[NSMenuItem alloc] initWithTitle:title action:nil keyEquivalent:@""] autorelease];
				SetIdentity(item,entry);
				NSMenu *submenu=[[[NSMenu alloc] initWithTitle:title] autorelease];
				item.submenu=submenu;
				[parent addItem:item];
				menus.push_back(submenu);
				break;
			}
			case ATMenuDefinitionKind::Command: {
				NSMenuItem *item=[[[NSMenuItem alloc] initWithTitle:title action:nil keyEquivalent:@""] autorelease];
				SetIdentity(item,entry);
				if(!resolver || !resolver(entry,(void *)item)) {
					item.enabled=NO;
					item.action=nil;
					item.target=nil;
				}
				[parent addItem:item];
				break;
			}
			case ATMenuDefinitionKind::Separator:
				[parent addItem:NSMenuItem.separatorItem];
				break;
			case ATMenuDefinitionKind::InlineDynamic: {
				NSMenuItem *item=[[[NSMenuItem alloc] initWithTitle:title action:nil keyEquivalent:@""] autorelease];
				SetIdentity(item,entry);
				item.hidden=YES;
				item.enabled=NO;
				[parent addItem:item];
				break;
			}
			default:
				throw MyError("Invalid native menu item kind at line %u.",entry.mLine);
		}
	}
	return bar;
}

void *ATFindMacMenuCommand(void *menuBar,const char *command) {
	if(!menuBar || !command || !*command) return nullptr;
	NSString *identifier=CommandString(command);
	if(!identifier) return nullptr;
	return FindCommandItem((NSMenu *)menuBar,identifier);
}
