// Native AppKit device tree and configuration editor.
#import <AppKit/AppKit.h>
#include <devices_macos.h>
#include <devicecatalog.h>
#include <deviceconfiguration.h>
#include <devicemanager.h>
#include <at/atcore/device.h>
#include <at/atcore/deviceparent.h>
#include <at/atcore/propertyset.h>
#include <vd2/system/Error.h>
#include <vd2/system/file.h>
#include <vd2/system/filesys.h>
#include <vd2/system/strutil.h>
#include <algorithm>
#include <atomic>
#include <cerrno>
#include <cstring>
#include <cstdio>
#include <memory>
#include <limits>
#include <set>
#include <string>
#include <vector>

namespace {
NSString *String(const wchar_t *text) {
	const auto utf8=VDTextWToU8(text ? text : L"",-1);
	return [NSString stringWithUTF8String:utf8.c_str()] ?: @"";
}
VDStringW Wide(NSString *text) {
	const char *bytes=text.UTF8String;
	return bytes ? VDTextU8ToW(bytes,(int)std::strlen(bytes)) : VDStringW();
}
void ShowError(const MyError& error) {
	NSAlert *alert=[[[NSAlert alloc] init] autorelease];
	alert.messageText=@"Device Configuration Error";
	alert.informativeText=[NSString stringWithUTF8String:error.c_str()] ?: @"The device operation failed.";
	[alert runModal];
}
}

@class ATMacDevicesTreeNode;
struct TreeItem {
	enum class Kind { Device, Bus } mKind=Kind::Device;
	vdrefptr<IATDevice> mpDevice;
	IATDeviceBus *mpBus=nullptr;
	TreeItem *mpParent=nullptr;
	uint32 mBusIndex=0;
	VDStringW mText;
	std::vector<std::unique_ptr<TreeItem>> mChildren;
	ATMacDevicesTreeNode *mpObject=nil;
	~TreeItem();
};

class ATMacDevicesImpl;
@interface ATMacDevicesTreeNode : NSObject {
@public
	TreeItem *mpItem;
	ATMacDevicesImpl *mpOwner;
	uint64 mGeneration;
}
-(id)initWithItem:(TreeItem *)item owner:(ATMacDevicesImpl *)owner generation:(uint64)generation;
@end
TreeItem::~TreeItem() { if(mpObject) { mpObject->mpItem=nullptr; mpObject->mpOwner=nullptr; [mpObject release]; } }

@interface ATMacDevicesWindowDelegate : NSObject<NSOutlineViewDataSource,NSOutlineViewDelegate,NSWindowDelegate> {
@public
	ATMacDevicesImpl *owner;
}
-(void)addDevice:(id)sender;
-(void)configureDevice:(id)sender;
-(void)removeDevice:(id)sender;
-(void)importConfiguration:(id)sender;
-(void)exportConfiguration:(id)sender;
@end

class ATMacDevicesImpl final : public vdrefcounted<ATMacDevicesUI>, public IATDeviceChangeCallback {
public:
	~ATMacDevicesImpl() override { Detach(); }
	void Attach(ATDeviceManager& manager,const ATMacDevicesHostServices& host) override {
		vdrefptr<ATMacDevicesImpl> pin(this);
		if(mAttached) Detach();
		mManager=&manager; mHost=host; mConfiguration=std::make_unique<ATDeviceConfiguration>(manager); mAttached=true;
		CreateWindow();
		manager.AddDeviceChangeCallback(IATDevice::kTypeID,this);
		mDeviceStatusCallback=[this](IATDevice&) { ScheduleRefresh(); };
		manager.AddDeviceStatusCallback(&mDeviceStatusCallback);
		RefreshNow();
	}
	void Detach() override {
		if(!mAttached && !mWindow && !mDelegate) return;
		mAttached=false; ++mGeneration;
		if(mManager) {
			mManager->RemoveDeviceStatusCallback(&mDeviceStatusCallback);
			mManager->RemoveDeviceChangeCallback(IATDevice::kTypeID,this);
		}
		mManager=nullptr; mConfiguration.reset();
		if(mDelegate) mDelegate->owner=nullptr;
		if(mWindow) {
			mWindow.delegate=nil;
			if(mOutline) { mOutline.dataSource=nil; mOutline.delegate=nil; }
			[mWindow orderOut:nil]; [mWindow close]; [mWindow release]; mWindow=nil;
		}
		[mOutline release]; mOutline=nil; [mDelegate release]; mDelegate=nil;
		mRoots.clear();
	}
	void Show() override { if(!mAttached) return; vdrefptr<ATMacDevicesImpl> pin(this); [mWindow makeKeyAndOrderFront:nil]; [NSApp activateIgnoringOtherApps:YES]; }
	void Hide() override { if(mWindow) [mWindow orderOut:nil]; }
	bool IsVisible() const override { return mWindow && mWindow.isVisible; }
	void Refresh() override { ScheduleRefresh(); }

	vdrefptr<IATDevice> AddDevice(const char *tag,const ATPropertySet& properties,IATDevice *parent,uint32 busIndex) override {
		if(!mAttached || !mManager || !mConfiguration) throw MyError("The device window is not attached to an emulator.");
		if(!tag || !mManager->GetDeviceDefinition(tag)) throw MyError("Unknown device type '%s'.",tag ? tag : "(null)");
		vdrefptr<ATMacDevicesImpl> pin(this);
		vdrefptr<IATDevice> parentPin(parent);
		vdrefptr<IATDevice> result;
		RunMachine([&] { result=mConfiguration->Add(tag,properties,parentPin.get(),busIndex); });
		if(!result) throw MyError("The device '%s' could not be added.",tag);
		ConfigurationChanged(NeedsReboot(*result));
		RefreshNow();
		return result;
	}
	void RemoveDevice(IATDevice& device) override {
		if(!mAttached || !mConfiguration) throw MyError("The device window is not attached to an emulator.");
		vdrefptr<ATMacDevicesImpl> pin(this); vdrefptr<IATDevice> devicePin(&device);
		const bool reboot=NeedsRebootSubtree(device);
		RunMachine([&] { mConfiguration->Remove(*devicePin); });
		ConfigurationChanged(reboot); RefreshNow();
	}
	void SaveConfiguration(const wchar_t *path) override {
		if(!mAttached || !mConfiguration) throw MyError("The device window is not attached to an emulator.");
		vdrefptr<ATMacDevicesImpl> pin(this);
		const VDStringW selected=SelectPath(path,true); if(selected.empty()) return;
		if(!mAttached) return;
		VDStringW document;
		RunMachine([&] { document=mConfiguration->Export(); });
		const VDStringA utf8=VDTextWToU8(document);
		if(utf8.size()>(size_t)std::numeric_limits<sint32>::max()) throw MyError("The device configuration is too large to save.");
		const VDStringW temporary=VDStringW(selected)+L".tmp."+Wide(NSUUID.UUID.UUIDString);
		try {
			{
				VDFileStream file(temporary.c_str(),nsVDFile::kWrite|nsVDFile::kCreateAlways);
				file.Write(utf8.data(),(sint32)utf8.size());
			}
			const VDStringA sourcePath=VDTextWToU8(temporary);
			const VDStringA destinationPath=VDTextWToU8(selected);
			if(std::rename(sourcePath.c_str(),destinationPath.c_str())) throw MyError("Cannot replace the device configuration file (error %d).",errno);
		} catch(...) { VDRemoveFile(temporary.c_str()); throw; }
	}
	void LoadConfiguration(const wchar_t *path) override {
		if(!mAttached || !mConfiguration) throw MyError("The device window is not attached to an emulator.");
		vdrefptr<ATMacDevicesImpl> pin(this);
		const VDStringW selected=SelectPath(path,false); if(selected.empty()) return;
		if(!mAttached) return;
		VDFileStream file(selected.c_str(),nsVDFile::kRead|nsVDFile::kOpenExisting);
		const sint64 length=file.Length();
		if(length<0 || length>64*1024*1024) throw MyError("The device configuration file has an invalid size.");
		std::string bytes((size_t)length,'\0'); if(length) file.Read(bytes.data(),(sint32)length);
		const VDStringW document=VDTextU8ToW(bytes.data(),(int)bytes.size());
		RunMachine([&] { mConfiguration->Import(document.c_str(),true); });
		ConfigurationChanged(true); RefreshNow();
	}

	NSInteger ChildCount(id object) const { auto *item=NodeForObject(object); return item ? (NSInteger)item->mChildren.size() : object ? 0 : (NSInteger)mRoots.size(); }
	id ChildAt(id object,NSInteger index) const {
		if(index<0) return nil;
		TreeItem *item=NodeForObject(object);
		if(!object) return (size_t)index<mRoots.size() ? (id)mRoots[index]->mpObject : nil;
		return item && (size_t)index<item->mChildren.size() ? (id)item->mChildren[index]->mpObject : nil;
	}
	BOOL IsExpandable(id object) const { auto *item=NodeForObject(object); return item && (item->mKind==TreeItem::Kind::Bus || !item->mChildren.empty()); }
	NSString *TextFor(id object) const {
		auto *item=NodeForObject(object);
		return item ? String(item->mText.c_str()) : @"";
	}
	void SelectionChanged() { UpdateButtons(); }
	void AddFromUI() {
		vdrefptr<ATMacDevicesImpl> pin(this);
		if(!mManager || !mWindow) return;
		TreeItem *selected=SelectedItem(); IATDevice *parent=nullptr; IATDeviceBus *exactBus=nullptr; uint32 busIndex=0;
		std::set<std::string> acceptedCategories;
		if(selected && selected->mKind==TreeItem::Kind::Bus) {
			parent=selected->mpParent->mpDevice.get(); exactBus=selected->mpBus; busIndex=selected->mBusIndex;
			for(uint32 i=0;const char *type=exactBus->GetSupportedType(i);++i) acceptedCategories.insert(type);
		} else if(selected && selected->mKind==TreeItem::Kind::Device && selected->mpParent && selected->mpParent->mKind==TreeItem::Kind::Bus) {
			auto *busItem=selected->mpParent; parent=busItem->mpParent->mpDevice.get(); exactBus=busItem->mpBus; busIndex=busItem->mBusIndex;
			for(uint32 i=0;const char *type=exactBus->GetSupportedType(i);++i) acceptedCategories.insert(type);
		} else if(selected && selected->mKind==TreeItem::Kind::Device) {
			if(auto *deviceParent=vdpoly_cast<IATDeviceParent *>(selected->mpDevice.get()); deviceParent && deviceParent->GetDeviceBus(0)) {
				parent=selected->mpDevice.get();
				for(uint32 bi=0;IATDeviceBus *bus=deviceParent->GetDeviceBus(bi);++bi)
					for(uint32 i=0;const char *type=bus->GetSupportedType(i);++i) acceptedCategories.insert(type);
			}
		}
		vdrefptr<IATDevice> parentPin(parent);
		const auto choice=ChooseDevice(acceptedCategories,!parent);
		if(!choice || !mAttached || !mManager) return;
		if(parentPin) {
			if(!ContainsDevice(parentPin.get())) return;
			auto *deviceParent=vdpoly_cast<IATDeviceParent *>(parentPin.get());
			IATDeviceBus *selectedBus=nullptr;
			if(exactBus) selectedBus=deviceParent ? deviceParent->GetDeviceBus(busIndex) : nullptr;
			else if(deviceParent) {
				for(uint32 bi=0;IATDeviceBus *bus=deviceParent->GetDeviceBus(bi);++bi) {
					for(uint32 i=0;const char *type=bus->GetSupportedType(i);++i) if(choice->mCategoryTag==type) { busIndex=bi; selectedBus=bus; break; }
					if(selectedBus) break;
				}
			}
			bool compatible=false;
			if(selectedBus) for(uint32 i=0;const char *type=selectedBus->GetSupportedType(i);++i) if(choice->mCategoryTag==type) { compatible=true; break; }
			if(!compatible) throw MyError("The selected device bus is no longer available or compatible.");
		}
		ATPropertySet properties;
		const auto *definition=mManager->GetDeviceDefinition(choice->mTag.c_str());
		const char *configTag=definition ? (definition->mpConfigTag ? definition->mpConfigTag : definition->mpTag) : nullptr;
		if(auto config=configTag ? mManager->GetDeviceConfigureFn(configTag) : nullptr) {
			if(!config((VDGUIHandle)mWindow,properties)) return;
		}
		if(mAttached) AddDevice(choice->mTag.c_str(),properties,parentPin.get(),busIndex);
	}
	void ConfigureSelected() {
		if(!mAttached || !mManager) return;
		vdrefptr<ATMacDevicesImpl> pin(this);
		TreeItem *item=SelectedItem(); if(!item || item->mKind!=TreeItem::Kind::Device) return;
		vdrefptr<IATDevice> device=item->mpDevice;
		ATDeviceInfo info {}; device->GetDeviceInfo(info);
		const char *tag=info.mpDef ? info.mpDef->mpConfigTag : nullptr;
		auto config=tag ? mManager->GetDeviceConfigureFn(tag) : nullptr;
		if(!config) return;
		ATPropertySet properties; device->GetSettings(properties);
		if(!config((VDGUIHandle)mWindow,properties) || !mAttached || !mManager || !ContainsDevice(device.get())) return;
		const bool reboot=NeedsReboot(*device);
		RunMachine([&] { mConfiguration->Update(*device,properties); });
		ConfigurationChanged(reboot); RefreshNow();
	}
	void RemoveSelected() { TreeItem *item=SelectedItem(); if(item && item->mKind==TreeItem::Kind::Device) RemoveDevice(*item->mpDevice); }
	void ImportFromUI() { try { LoadConfiguration(nullptr); } catch(const MyError& error) { ShowError(error); } }
	void ExportFromUI() { try { SaveConfiguration(nullptr); } catch(const MyError& error) { ShowError(error); } }
	void ConfigureFromUI() { try { ConfigureSelected(); } catch(const MyError& error) { ShowError(error); } }
	void AddFromUIWrapped() { try { AddFromUI(); } catch(const MyError& error) { ShowError(error); } }
	void RemoveFromUI() { try { RemoveSelected(); } catch(const MyError& error) { ShowError(error); } }
	void OnDeviceAdded(uint32,IATDevice *,void *) override { ScheduleRefresh(); }
	void OnDeviceRemoving(uint32,IATDevice *,void *) override { ScheduleRefresh(); }
	void OnDeviceRemoved(uint32,IATDevice *,void *) override { ScheduleRefresh(); }

private:
	struct AddChoice { std::string mTag; std::string mCategoryTag; VDStringW mTitle; };
	TreeItem *NodeForObject(id object) const {
		if(!object || ![object isKindOfClass:ATMacDevicesTreeNode.class]) return nullptr;
		auto *node=(ATMacDevicesTreeNode *)object;
		return node->mpOwner==this && node->mGeneration==mGeneration ? node->mpItem : nullptr;
	}
	TreeItem *SelectedItem() const {
		if(!mOutline) return nullptr;
		const NSInteger row=mOutline.selectedRow;
		return row<0 ? nullptr : NodeForObject([mOutline itemAtRow:row]);
	}
	bool NeedsReboot(IATDevice& device) const {
		ATDeviceInfo info {}; device.GetDeviceInfo(info);
		return info.mpDef && (info.mpDef->mFlags&kATDeviceDefFlag_RebootOnPlug);
	}
	bool NeedsRebootSubtree(IATDevice& device) const {
		if(NeedsReboot(device)) return true;
		if(auto *parent=vdpoly_cast<IATDeviceParent *>(&device)) {
			for(uint32 i=0;IATDeviceBus *bus=parent->GetDeviceBus(i);++i) {
				vdfastvector<IATDevice *> children; bus->GetChildDevices(children);
				for(auto *child:children) if(NeedsRebootSubtree(*child)) return true;
			}
		}
		return false;
	}
	bool HasProtectedDescendant(IATDevice& device) const {
		ATDeviceInfo info {};
		device.GetDeviceInfo(info);
		if(info.mpDef && (info.mpDef->mFlags&(kATDeviceDefFlag_Internal|kATDeviceDefFlag_Hidden))) return true;
		if(auto *parent=vdpoly_cast<IATDeviceParent *>(&device)) {
			for(uint32 i=0;IATDeviceBus *bus=parent->GetDeviceBus(i);++i) {
				vdfastvector<IATDevice *> children; bus->GetChildDevices(children);
				for(auto *child:children) if(HasProtectedDescendant(*child)) return true;
			}
		}
		return false;
	}
	bool HasSettingsConfigurer(IATDevice& device) const {
		if(!mAttached || !mManager) return false;
		ATDeviceInfo info {};
		device.GetDeviceInfo(info);
		const char *tag=info.mpDef ? info.mpDef->mpConfigTag : nullptr;
		return tag && mManager->GetDeviceConfigureFn(tag);
	}
	bool ContainsDevice(IATDevice *device) const {
		if(!mManager || !device) return false;
		for(uint32 i=0;i<mManager->GetDeviceCount();++i) if(mManager->GetDeviceByIndex(i)==device) return true;
		return false;
	}
	void RunMachine(const vdfunction<void()>& action) {
		if(!mAttached || !mHost.mpRunMachineAction) throw MyError("The emulator is no longer available.");
		vdrefptr<ATMacDevicesImpl> pin(this);
		vdfunction<void()> guarded=[pin,action] { if(pin->mAttached) action(); };
		mHost.mpRunMachineAction(guarded);
	}
	void ConfigurationChanged(bool reboot) {
		if(!mAttached) return;
		vdrefptr<ATMacDevicesImpl> pin(this);
		auto callback=mHost.mpConfigurationChanged;
		if(callback) callback(reboot);
	}
	VDStringW SelectPath(const wchar_t *path,bool save) {
		if(path && *path) return VDStringW(path);
		if(!mHost.mbAllowFilePanels) throw MyError("Device configuration file panels are disabled.");
		if(save) {
			NSSavePanel *panel=NSSavePanel.savePanel; panel.title=@"Export Device Configuration"; panel.nameFieldStringValue=@"Altirra.devices.json";
			if([panel runModal]!=NSModalResponseOK) return {};
			return Wide(panel.URL.path);
		}
		NSOpenPanel *panel=NSOpenPanel.openPanel; panel.title=@"Import Device Configuration"; panel.canChooseFiles=YES; panel.canChooseDirectories=NO; panel.allowsMultipleSelection=NO;
		if([panel runModal]!=NSModalResponseOK) return {};
		return Wide(panel.URL.path);
	}
	std::unique_ptr<AddChoice> ChooseDevice(const std::set<std::string>& accepted,bool root) {
		if(!mManager) return {};
		static const std::set<std::string> baseCategories={"pbi","cartridge","internal","joyport","sio","hle","other"};
		const auto definitions=ATGetDeviceCatalogDefinitions();
		std::set<std::string> known;
		for(const auto *def:definitions) if(def && def->mpTag) known.insert(def->mpTag);
		std::vector<AddChoice> choices;
		for(const auto& category:ATGetDeviceCatalogCategories()) {
			const std::string categoryTag=category.mpTag ? category.mpTag : "";
			if(root ? !baseCategories.contains(categoryTag) : !accepted.contains(categoryTag)) continue;
			for(const auto& entry:category.mDevices) {
				if(!entry.mpTag || !known.contains(entry.mpTag) || !mManager->GetDeviceDefinition(entry.mpTag)) continue;
				AddChoice choice; choice.mTag=entry.mpTag; choice.mCategoryTag=categoryTag;
				choice.mTitle=VDStringW(category.mpText ? category.mpText : L"")+L" — "+(entry.mpText ? entry.mpText : L"");
				choices.push_back(std::move(choice));
			}
		}
		if(choices.empty()) { NSAlert *alert=[[[NSAlert alloc] init] autorelease]; alert.messageText=@"No Compatible Devices"; alert.informativeText=@"There are no registered devices compatible with this bus."; [alert runModal]; return {}; }
		NSAlert *alert=[[[NSAlert alloc] init] autorelease]; alert.messageText=@"Add Device"; alert.informativeText=@"Choose a device from the shared device catalog.";
		[alert addButtonWithTitle:@"Continue"]; [alert addButtonWithTitle:@"Cancel"];
		NSPopUpButton *popup=[[[NSPopUpButton alloc] initWithFrame:NSMakeRect(0,0,440,28) pullsDown:NO] autorelease];
		for(size_t i=0;i<choices.size();++i) { [popup addItemWithTitle:String(choices[i].mTitle.c_str())]; popup.lastItem.tag=(NSInteger)i; }
		NSView *accessory=[[[NSView alloc] initWithFrame:NSMakeRect(0,0,440,34)] autorelease]; [accessory addSubview:popup]; alert.accessoryView=accessory;
		if([alert runModal]!=NSAlertFirstButtonReturn) return {};
		const NSInteger index=popup.selectedItem.tag;
		return index>=0 && (size_t)index<choices.size() ? std::make_unique<AddChoice>(choices[index]) : std::unique_ptr<AddChoice>();
	}
	std::unique_ptr<TreeItem> BuildDevice(IATDevice *device,TreeItem *parent) {
		auto item=std::make_unique<TreeItem>(); item->mKind=TreeItem::Kind::Device; item->mpDevice=device; item->mpParent=parent;
		item->mpObject=[[ATMacDevicesTreeNode alloc] initWithItem:item.get() owner:this generation:mGeneration];
		ATDeviceInfo info {}; device->GetDeviceInfo(info);
		item->mText=info.mpDef && info.mpDef->mpName ? info.mpDef->mpName : L"Unknown device";
		VDStringW settings; device->GetSettingsBlurb(settings); if(!settings.empty()) item->mText+=VDStringW(L" — ")+settings;
		for(uint32 i=0;i<16;++i) {
			VDStringW error; if(!device->GetErrorStatus(i,error)) break;
			if(!error.empty()) item->mText+=VDStringW(L" — Error: ")+error;
		}
		if(auto *deviceParent=vdpoly_cast<IATDeviceParent *>(device)) {
			for(uint32 busIndex=0;IATDeviceBus *bus=deviceParent->GetDeviceBus(busIndex);++busIndex) {
				auto busItem=std::make_unique<TreeItem>(); busItem->mKind=TreeItem::Kind::Bus; busItem->mpParent=item.get(); busItem->mpBus=bus; busItem->mBusIndex=busIndex;
				busItem->mpObject=[[ATMacDevicesTreeNode alloc] initWithItem:busItem.get() owner:this generation:mGeneration];
				VDStringW busName(bus->GetBusName() ? bus->GetBusName() : L"Bus"); busItem->mText=VDStringW(L"[")+busName+L"]";
				vdfastvector<IATDevice *> children; bus->GetChildDevices(children);
				for(auto *child:children) busItem->mChildren.push_back(BuildDevice(child,busItem.get()));
				item->mChildren.push_back(std::move(busItem));
			}
		}
		return item;
	}
	void CreateWindow() {
		if(mWindow) return;
		mWindow=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,760,520) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable backing:NSBackingStoreBuffered defer:NO];
		mWindow.title=@"Devices"; mWindow.releasedWhenClosed=NO;
		mDelegate=[[ATMacDevicesWindowDelegate alloc] init]; mDelegate->owner=this; mWindow.delegate=mDelegate;
		NSView *content=mWindow.contentView;
		NSScrollView *scroll=[[[NSScrollView alloc] initWithFrame:NSMakeRect(16,60,728,436)] autorelease]; scroll.hasVerticalScroller=YES; scroll.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
		mOutline=[[NSOutlineView alloc] initWithFrame:scroll.bounds]; mOutline.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable; mOutline.headerView=nil; mOutline.indentationPerLevel=18;
		NSTableColumn *column=[[[NSTableColumn alloc] initWithIdentifier:@"device"] autorelease]; column.width=710; [mOutline addTableColumn:column]; mOutline.outlineTableColumn=column; mOutline.dataSource=mDelegate; mOutline.delegate=mDelegate; scroll.documentView=mOutline; [content addSubview:scroll];
		AddButton(@"Add Device…",@selector(addDevice:),16); AddButton(@"Settings…",@selector(configureDevice:),142); AddButton(@"Remove",@selector(removeDevice:),268); AddButton(@"Import…",@selector(importConfiguration:),394); AddButton(@"Export…",@selector(exportConfiguration:),520);
		UpdateButtons();
	}
	void AddButton(NSString *title,SEL action,CGFloat x) {
		NSButton *button=[NSButton buttonWithTitle:title target:mDelegate action:action]; button.frame=NSMakeRect(x,16,112,30); button.autoresizingMask=NSViewMinYMargin; [mWindow.contentView addSubview:button];
	}
	void UpdateButtons() {
		if(!mOutline) return;
		TreeItem *item=SelectedItem();
		IATDevice *device=item && item->mKind==TreeItem::Kind::Device ? item->mpDevice.get() : nullptr;
		const bool canConfigure=device && HasSettingsConfigurer(*device);
		const bool canRemove=device && !HasProtectedDescendant(*device);
		for(NSView *view in mWindow.contentView.subviews) if([view isKindOfClass:NSButton.class]) {
			NSButton *button=(NSButton *)view;
			if(button.action==@selector(configureDevice:)) button.enabled=canConfigure;
			else if(button.action==@selector(removeDevice:)) button.enabled=canRemove;
		}
	}
	void RefreshNow() {
		if(!mAttached || !mManager || !mOutline) return;
		auto oldRoots=std::move(mRoots); ++mGeneration;
		for(uint32 i=0;i<mManager->GetDeviceCount();++i) {
			IATDevice *device=mManager->GetDeviceByIndex(i);
			if(!device || device->GetParent()) continue;
			ATDeviceInfo info {}; device->GetDeviceInfo(info);
			if(info.mpDef && (info.mpDef->mFlags&kATDeviceDefFlag_Hidden)) continue;
			mRoots.push_back(BuildDevice(device,nullptr));
		}
		[mOutline reloadData];
		for(NSInteger i=0;i<mOutline.numberOfRows;++i) [mOutline expandItem:[mOutline itemAtRow:i] expandChildren:NO];
		oldRoots.clear();
		UpdateButtons();
	}
	void ScheduleRefresh() {
		if(!mAttached) return;
		vdrefptr<ATMacDevicesImpl> pin(this);
		dispatch_async(dispatch_get_main_queue(),^{ if(pin->mAttached) pin->RefreshNow(); });
	}
	ATDeviceManager *mManager=nullptr;
	ATMacDevicesHostServices mHost;
	std::unique_ptr<ATDeviceConfiguration> mConfiguration;
	std::vector<std::unique_ptr<TreeItem>> mRoots;
	vdfunction<void(IATDevice&)> mDeviceStatusCallback;
	ATMacDevicesWindowDelegate *mDelegate=nil;
	NSWindow *mWindow=nil;
	NSOutlineView *mOutline=nil;
	uint64 mGeneration=1;
	std::atomic<bool> mAttached=false;
};

@implementation ATMacDevicesTreeNode
-(id)initWithItem:(TreeItem *)item owner:(ATMacDevicesImpl *)treeOwner generation:(uint64)generation {
	if((self=[super init])) { mpItem=item; mpOwner=treeOwner; mGeneration=generation; }
	return self;
}
@end

@implementation ATMacDevicesWindowDelegate
-(NSInteger)outlineView:(NSOutlineView *)outlineView numberOfChildrenOfItem:(id)item { return owner ? owner->ChildCount(item) : 0; }
-(id)outlineView:(NSOutlineView *)outlineView child:(NSInteger)index ofItem:(id)item { return owner ? owner->ChildAt(item,index) : nil; }
-(BOOL)outlineView:(NSOutlineView *)outlineView isItemExpandable:(id)item { return owner && owner->IsExpandable(item); }
-(id)outlineView:(NSOutlineView *)outlineView objectValueForTableColumn:(NSTableColumn *)column byItem:(id)item { return owner ? owner->TextFor(item) : @""; }
-(void)outlineViewSelectionDidChange:(NSNotification *)notification { if(owner) owner->SelectionChanged(); }
-(BOOL)windowShouldClose:(NSWindow *)sender { [sender orderOut:nil]; return NO; }
-(void)addDevice:(id)sender { if(owner) owner->AddFromUIWrapped(); }
-(void)configureDevice:(id)sender { if(owner) owner->ConfigureFromUI(); }
-(void)removeDevice:(id)sender { if(owner) owner->RemoveFromUI(); }
-(void)importConfiguration:(id)sender { if(owner) owner->ImportFromUI(); }
-(void)exportConfiguration:(id)sender { if(owner) owner->ExportFromUI(); }
@end

vdrefptr<ATMacDevicesUI> ATCreateMacDevicesUI() { return vdmakerefptr(new ATMacDevicesImpl); }
