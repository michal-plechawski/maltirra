// Native AppKit firmware selection menus.
#import <AppKit/AppKit.h>
#include <firmwaremenus_macos.h>
#include <application_macos.h>
#include <firmwareselection.h>
#include <vd2/system/Error.h>
#include <vd2/system/strutil.h>
#include <cstring>

class ATMacFirmwareMenusImpl;

@interface ATMacFirmwareMenuDelegate : NSObject<NSMenuDelegate> {
@public
	ATMacFirmwareMenusImpl *owner;
}
-(id)initWithOwner:(ATMacFirmwareMenusImpl *)value;
-(void)selectKernel:(id)sender;
-(void)selectBasic:(id)sender;
-(void)menuNeedsUpdate:(NSMenu *)menu;
@end

namespace {
NSString *String(const wchar_t *text) {
	const auto utf8=VDTextWToU8(text ? text : L"",-1);
	return [NSString stringWithUTF8String:utf8.c_str()] ?: @"";
}

void ClearMenuItems(NSMenu *menu) {
	if(!menu) return;
	for(NSMenuItem *item in menu.itemArray) {
		item.enabled=NO;
		item.target=nil;
		item.action=NULL;
		item.representedObject=nil;
	}
	[menu removeAllItems];
}
}

class ATMacFirmwareMenusImpl final : public vdrefcounted<ATMacFirmwareMenus> {
public:
	~ATMacFirmwareMenusImpl() override { Detach(); }

	void Attach(ATMacApplication& application, void *emulationMenu) override {
		vdrefptr<ATMacFirmwareMenusImpl> pin(this);
		Detach();
		if(!emulationMenu) return;

		mApplication=&application;
		mHostMenu=[(NSMenu *)emulationMenu retain];
		mDelegate=[[ATMacFirmwareMenuDelegate alloc] initWithOwner:this];
		mKernelMenu=[[NSMenu alloc] initWithTitle:@"Operating System Firmware"];
		mBasicMenu=[[NSMenu alloc] initWithTitle:@"BASIC Firmware"];
		mKernelMenu.delegate=mDelegate;
		mBasicMenu.delegate=mDelegate;

		mSeparator=[[NSMenuItem separatorItem] retain];
		mKernelHeading=[[NSMenuItem alloc] initWithTitle:@"Operating System Firmware" action:nil keyEquivalent:@""];
		mKernelHeading.submenu=mKernelMenu;
		mBasicHeading=[[NSMenuItem alloc] initWithTitle:@"BASIC Firmware" action:nil keyEquivalent:@""];
		mBasicHeading.submenu=mBasicMenu;
		[mHostMenu addItem:mSeparator];
		[mHostMenu addItem:mKernelHeading];
		[mHostMenu addItem:mBasicHeading];
		mAttached=true;
		Refresh();
	}

	void Detach() override {
		if(!mAttached && !mApplication && !mDelegate && !mKernelHeading && !mBasicHeading && !mSeparator && !mHostMenu) return;
		mAttached=false;
		if(mDelegate) mDelegate->owner=nullptr;

		ClearMenuItems(mKernelMenu);
		ClearMenuItems(mBasicMenu);
		if(mKernelMenu) mKernelMenu.delegate=nil;
		if(mBasicMenu) mBasicMenu.delegate=nil;

		ClearMenuItem(mKernelHeading);
		ClearMenuItem(mBasicHeading);
		ClearMenuItem(mSeparator);
		if(mHostMenu) {
			RemoveOwnedItem(mSeparator);
			RemoveOwnedItem(mKernelHeading);
			RemoveOwnedItem(mBasicHeading);
		}
		if(mKernelHeading) mKernelHeading.submenu=nil;
		if(mBasicHeading) mBasicHeading.submenu=nil;

		mApplication=nullptr;
		[mHostMenu release]; mHostMenu=nil;
		[mKernelHeading release]; mKernelHeading=nil;
		[mBasicHeading release]; mBasicHeading=nil;
		[mSeparator release]; mSeparator=nil;
		[mKernelMenu release]; mKernelMenu=nil;
		[mBasicMenu release]; mBasicMenu=nil;
		[mDelegate release]; mDelegate=nil;
	}

	void Refresh() override {
		if(!mAttached) return;
		vdrefptr<ATMacFirmwareMenusImpl> pin(this);
		if(!mApplication || !mApplication->GetWindow().IsValid()) {
			ClearMenuItems(mKernelMenu);
			ClearMenuItems(mBasicMenu);
			mKernelHeading.enabled=NO;
			mBasicHeading.enabled=NO;
			return;
		}

		mKernelHeading.enabled=YES;
		mBasicHeading.enabled=YES;
		auto& simulator=mApplication->GetSimulator();
		ATFirmwareManager *manager=simulator.GetFirmwareManager();
		if(!manager) {
			ClearMenuItems(mKernelMenu);
			ClearMenuItems(mBasicMenu);
			return;
		}

		vdvector<ATFirmwareInfo> firmwareList;
		vdfastvector<const ATFirmwareInfo *> sortedList;
		ATBuildKernelFirmwareList(*manager,simulator.GetHardwareMode(),firmwareList,sortedList);
		PopulateMenu(mKernelMenu,sortedList,simulator.GetKernelId(),@selector(selectKernel:));

		ATBuildBASICFirmwareList(*manager,firmwareList,sortedList);
		PopulateMenu(mBasicMenu,sortedList,simulator.GetBasicId(),@selector(selectBasic:));
	}

	void Select(bool basic, NSMenuItem *item) {
		if(!mAttached || !mApplication || !item) return;
		vdrefptr<ATMacFirmwareMenusImpl> pin(this);
		vdrefptr<ATMacApplication> application=mApplication;
		NSMenu *expectedMenu=basic ? mBasicMenu : mKernelMenu;
		if(!expectedMenu || [expectedMenu indexOfItem:item]<0 || ![item.representedObject isKindOfClass:NSNumber.class]) return;

		const uint64 id=[item.representedObject unsignedLongLongValue];
		try {
			const bool accepted=basic ? application->SelectBASICFirmware(id) : application->SelectKernelFirmware(id);
			(void)accepted; // False is a declined hardware/profile confirmation or teardown.
			if(mAttached) Refresh();
		} catch(const MyError& error) {
			if(application->GetWindow().IsValid())
				error.post(reinterpret_cast<VDExceptionPostContext>(application->GetWindow().GetWindowHandle()),"Firmware Selection Error");
		}
	}

private:
	void ClearMenuItem(NSMenuItem *item) {
		if(!item) return;
		item.enabled=NO;
		item.target=nil;
		item.action=NULL;
		item.representedObject=nil;
	}

	void RemoveOwnedItem(NSMenuItem *item) {
		if(!item || !mHostMenu) return;
		const NSInteger index=[mHostMenu indexOfItem:item];
		if(index>=0) [mHostMenu removeItemAtIndex:index];
	}

	void PopulateMenu(NSMenu *menu, const vdfastvector<const ATFirmwareInfo *>& firmwares, uint64 currentId, SEL action) {
		ClearMenuItems(menu);
		for(const ATFirmwareInfo *firmware : firmwares) {
			NSMenuItem *item=[[[NSMenuItem alloc] initWithTitle:String(firmware->mName.c_str()) action:action keyEquivalent:@""] autorelease];
			item.target=mDelegate;
			item.representedObject=[NSNumber numberWithUnsignedLongLong:firmware->mId];
			item.state=firmware->mId==currentId ? NSControlStateValueOn : NSControlStateValueOff;
			item.enabled=YES;
			[menu addItem:item];
		}
	}

	vdrefptr<ATMacApplication> mApplication;
	NSMenu *mHostMenu=nil;
	NSMenu *mKernelMenu=nil;
	NSMenu *mBasicMenu=nil;
	NSMenuItem *mSeparator=nil;
	NSMenuItem *mKernelHeading=nil;
	NSMenuItem *mBasicHeading=nil;
	ATMacFirmwareMenuDelegate *mDelegate=nil;
	bool mAttached=false;
};

@implementation ATMacFirmwareMenuDelegate
-(id)initWithOwner:(ATMacFirmwareMenusImpl *)value {
	self=[super init];
	if(self) owner=value;
	return self;
}
-(void)menuNeedsUpdate:(NSMenu *)menu { [self retain]; if(owner) owner->Refresh(); [self release]; }
-(void)selectKernel:(id)sender { [self retain]; if(owner) owner->Select(false,(NSMenuItem *)sender); [self release]; }
-(void)selectBasic:(id)sender { [self retain]; if(owner) owner->Select(true,(NSMenuItem *)sender); [self release]; }
-(void)dealloc { owner=nullptr; [super dealloc]; }
@end

vdrefptr<ATMacFirmwareMenus> ATCreateMacFirmwareMenus() {
	return vdmakerefptr(new ATMacFirmwareMenusImpl);
}
