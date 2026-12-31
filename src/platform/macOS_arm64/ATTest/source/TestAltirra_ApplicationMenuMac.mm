// Verify AppKit menu construction from the canonical portable menu definition.
#import <AppKit/AppKit.h>
#include <applicationmenu_macos.h>
#include <menudefinition.h>
#include <oshelper.h>
#include <at/attest/portabletest.h>
#include <vd2/system/Error.h>
#include <vd2/system/strutil.h>
#include "../../../../Altirra/res/resource.h"
#include <cstring>
#include <string>

namespace {
ATMenuDefinition LoadCanonicalMenu() {
	vdfastvector<uint8> bytes;
	if(!ATLoadMiscResource(IDR_MENU_DEFAULT,bytes)) return {};
	const VDStringW text=VDTextU8ToW(reinterpret_cast<const char *>(bytes.data()),static_cast<int>(bytes.size()));
	return ATParseMenuDefinition(text.data(),text.size());
}
std::string UTF8(const wchar_t *text) { return VDTextWToU8(text ? text : L"",-1).c_str(); }
std::string ExpectedTitle(const ATMenuDefinitionItem& entry) {
	VDStringW title=ATStripMenuMnemonics(entry.mText.c_str());
	const bool drive=entry.mCommand.size()>=11
		&& (!std::memcmp(entry.mCommand.c_str(),"Disk.Attach",11) || !std::memcmp(entry.mCommand.c_str(),"Disk.Detach",11));
	if(drive && !title.empty() && title.back()==L'%') title.pop_back();
	return UTF8(title.c_str());
}
bool CompareLevel(NSMenu *menu,const ATMenuDefinition& definition,size_t& pos,uint32 depth) {
	NSUInteger nativeIndex=0;
	while(pos<definition.size() && definition[pos].mDepth==depth) {
		const auto& entry=definition[pos++];
		if(nativeIndex>=menu.itemArray.count) return false;
		NSMenuItem *native=menu.itemArray[nativeIndex++];
		if(entry.mKind==ATMenuDefinitionKind::Separator) {
			if(!native.isSeparatorItem) return false;
			continue;
		}
		if(native.isSeparatorItem || ![native.title isEqualToString:[NSString stringWithUTF8String:ExpectedTitle(entry).c_str()]]) return false;
		if(entry.mCommand.empty()) {
			if(native.identifier || native.representedObject) return false;
		} else {
			NSString *identity=[NSString stringWithUTF8String:entry.mCommand.c_str()];
			if(![native.identifier isEqualToString:identity] || ![native.representedObject isEqual:identity]) return false;
		}
		if(entry.mKind==ATMenuDefinitionKind::Popup) {
			if(!native.submenu || !CompareLevel(native.submenu,definition,pos,depth+1)) return false;
		} else if(entry.mKind==ATMenuDefinitionKind::InlineDynamic) {
			if(!native.hidden || native.enabled || native.action) return false;
		} else if(entry.mKind==ATMenuDefinitionKind::Command) {
			if(native.enabled || native.action || native.target) return false;
		} else return false;
	}
	return nativeIndex==menu.itemArray.count;
}
ATMenuDefinition TestDefinition() {
	const wchar_t source[]=L"&Root\r\n\t&Open {Test.Open}\r\n\t&Run {Test.Run}\r\n\t&Recent {$mru}\r\n\t{$videooutputs}\r\n\tText && More &Here {Test.Text}\r\n";
	return ATParseMenuDefinition(source,sizeof source/sizeof source[0]-1);
}
}

@interface ATMenuDefinitionTestTarget : NSObject { @public NSUInteger mCallCount; }
-(void)dispatchMenuCommand:(id)sender;
@end
@implementation ATMenuDefinitionTestTarget
-(void)dispatchMenuCommand:(id)sender { (void)sender; ++mCallCount; }
@end

bool ATTestAltirraApplicationMenuMacCanonicalHierarchyAndOrder(ATPortableTestContext& context) {
	@autoreleasepool {
		const auto definition=LoadCanonicalMenu(); AT_PORTABLE_TEST_ASSERT(context,!definition.empty());
		NSMenu *bar=(NSMenu *)ATCreateMacApplicationMenuBar(definition,{});
		AT_PORTABLE_TEST_ASSERT(context,bar);
		size_t pos=0; AT_PORTABLE_TEST_ASSERT(context,CompareLevel(bar,definition,pos,0) && pos==definition.size());
		const wchar_t *expected[]={L"File",L"View",L"System",L"Input",L"Cheat",L"Debug",L"Record",L"Tools",L"Window",L"Help"};
		AT_PORTABLE_TEST_ASSERT(context,bar.itemArray.count==sizeof expected/sizeof expected[0]);
		for(NSUInteger i=0;i<bar.itemArray.count;++i) {
			AT_PORTABLE_TEST_ASSERT(context,[bar.itemArray[i].title isEqualToString:[NSString stringWithUTF8String:UTF8(expected[i]).c_str()]]);
			AT_PORTABLE_TEST_ASSERT(context,bar.itemArray[i].submenu);
		}
	}
	return true;
}

bool ATTestAltirraApplicationMenuMacCommandIdentityAndDisabledFallback(ATPortableTestContext& context) {
	@autoreleasepool {
		const auto definition=LoadCanonicalMenu(); NSMenu *bar=(NSMenu *)ATCreateMacApplicationMenuBar(definition,{});
		AT_PORTABLE_TEST_ASSERT(context,bar);
		for(const char *command:{"File.BootImage","File.OpenImage","File.LoadState","System.WarmReset","System.PowerOnDelayAuto","Input.InputMappingsDialog"}) {
			NSMenuItem *item=(NSMenuItem *)ATFindMacMenuCommand(bar,command);
			AT_PORTABLE_TEST_ASSERT(context,item && !item.enabled && !item.action && !item.target);
			AT_PORTABLE_TEST_ASSERT(context,[item.identifier isEqualToString:[NSString stringWithUTF8String:command]] && [item.representedObject isEqual:item.identifier]);
		}
		AT_PORTABLE_TEST_ASSERT(context,!ATFindMacMenuCommand(bar,"Missing.Command"));
	}
	return true;
}

bool ATTestAltirraApplicationMenuMacResolvedActionDispatch(ATPortableTestContext& context) {
	@autoreleasepool {
		ATMenuDefinition definition=TestDefinition(); ATMenuDefinitionTestTarget *target=[[ATMenuDefinitionTestTarget alloc] init];
		unsigned resolverCalls=0;
		NSMenu *bar=(NSMenu *)ATCreateMacApplicationMenuBar(definition,[&](const ATMenuDefinitionItem& entry,void *raw) {
			if(entry.mKind!=ATMenuDefinitionKind::Command) return false;
			++resolverCalls;
			if(entry.mCommand!="Test.Run") return false;
			NSMenuItem *item=(NSMenuItem *)raw; item.target=target; item.action=@selector(dispatchMenuCommand:); return true;
		});
		AT_PORTABLE_TEST_ASSERT(context,bar && resolverCalls==3);
		NSMenuItem *run=(NSMenuItem *)ATFindMacMenuCommand(bar,"Test.Run");
		NSMenuItem *open=(NSMenuItem *)ATFindMacMenuCommand(bar,"Test.Open");
		AT_PORTABLE_TEST_ASSERT(context,run && run.enabled && run.target==target && open && !open.enabled && !open.target);
		AT_PORTABLE_TEST_ASSERT(context,[NSApplication sharedApplication] && [NSApp sendAction:run.action to:run.target from:run]);
		AT_PORTABLE_TEST_ASSERT(context,target->mCallCount==1);
		[target release];
	}
	return true;
}

bool ATTestAltirraApplicationMenuMacDynamicAnchorsAndMnemonics(ATPortableTestContext& context) {
	@autoreleasepool {
		const auto definition=TestDefinition(); NSMenu *bar=(NSMenu *)ATCreateMacApplicationMenuBar(definition,{});
		NSMenuItem *root=bar.itemArray.firstObject; AT_PORTABLE_TEST_ASSERT(context,root && [root.title isEqualToString:@"Root"]);
		NSMenuItem *recent=(NSMenuItem *)ATFindMacMenuCommand(bar,"$mru");
		NSMenuItem *video=(NSMenuItem *)ATFindMacMenuCommand(bar,"$videooutputs");
		NSMenuItem *text=(NSMenuItem *)ATFindMacMenuCommand(bar,"Test.Text");
		AT_PORTABLE_TEST_ASSERT(context,recent && recent.submenu && recent.enabled && [recent.title isEqualToString:@"Recent"]);
		AT_PORTABLE_TEST_ASSERT(context,video && video.hidden && !video.enabled && [video.identifier isEqualToString:@"$videooutputs"]);
		AT_PORTABLE_TEST_ASSERT(context,text && [text.title isEqualToString:@"Text & More Here"]);
	}
	return true;
}

bool ATTestAltirraApplicationMenuMacAutoreleaseAndRebuildOwnership(ATPortableTestContext& context) {
	@autoreleasepool {
		ATMenuDefinition definition=TestDefinition(); NSMenu *first=nil;
		NSAutoreleasePool *nested=[[NSAutoreleasePool alloc] init];
		first=(NSMenu *)ATCreateMacApplicationMenuBar(definition,{}); [first retain]; [nested drain];
		AT_PORTABLE_TEST_ASSERT(context,first && ATFindMacMenuCommand(first,"Test.Open"));
		NSMenu *second=(NSMenu *)ATCreateMacApplicationMenuBar(definition,{});
		AT_PORTABLE_TEST_ASSERT(context,second && second!=first && ATFindMacMenuCommand(second,"Test.Run"));
		AT_PORTABLE_TEST_ASSERT(context,ATFindMacMenuCommand(first,"Test.Open") && first.itemArray.count==1 && second.itemArray.count==1);
		[first release];
	}
	return true;
}

bool ATTestAltirraApplicationMenuMacRejectsInvalidDepth(ATPortableTestContext& context) {
	@autoreleasepool {
		ATMenuDefinition invalid; ATMenuDefinitionItem item; item.mKind=ATMenuDefinitionKind::Command; item.mDepth=1; item.mLine=17; item.mCommand="Test.Invalid"; invalid.push_back(item);
		bool rejected=false; try { (void)ATCreateMacApplicationMenuBar(invalid,{}); } catch(const MyError& error) { rejected=std::string(error.c_str()).find("17")!=std::string::npos; }
		AT_PORTABLE_TEST_ASSERT(context,rejected);
	}
	return true;
}
