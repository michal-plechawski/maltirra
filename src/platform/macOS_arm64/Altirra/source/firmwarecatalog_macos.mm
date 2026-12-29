// Native AppKit firmware catalog and ROM settings editor.
#import <AppKit/AppKit.h>
#include <firmwarecatalog_macos.h>
#include <firmwarecatalogtypes.h>
#include <firmwaredetect.h>
#include <firmwaremanager.h>
#include <firmwarescan.h>
#include <vd2/system/Error.h>
#include <vd2/system/file.h>
#include <vd2/system/filesys.h>
#include <vd2/system/strutil.h>
#include <vd2/system/zip.h>
#include <algorithm>
#include <atomic>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

class ATMacFirmwareCatalogImpl;

@interface ATMacFirmwareCatalogDelegate : NSObject<NSWindowDelegate,NSTableViewDataSource,NSTableViewDelegate,NSMenuDelegate> {
@public
	ATMacFirmwareCatalogImpl *owner;
}
-(void)addFirmware:(id)sender;
-(void)removeFirmware:(id)sender;
-(void)editSettings:(id)sender;
-(void)scanFirmware:(id)sender;
-(void)setDefault:(id)sender;
-(void)setSpecific:(id)sender;
-(void)showSpecific:(id)sender;
-(void)clearSpecific:(id)sender;
-(void)auditFirmware:(id)sender;
-(void)clearFirmware:(id)sender;
-(void)done:(id)sender;
-(void)cancelWork:(id)sender;
-(void)filterChanged:(id)sender;
-(void)typeChanged:(id)sender;
-(void)commitEditor:(id)sender;
-(void)cancelEditor:(id)sender;
-(void)updateEditorOptions:(id)sender;
-(void)menuNeedsUpdate:(NSMenu *)menu;
-(void)workerTick:(NSTimer *)timer;
-(NSInteger)numberOfRowsInTableView:(NSTableView *)tableView;
-(id)tableView:(NSTableView *)tableView objectValueForTableColumn:(NSTableColumn *)column row:(NSInteger)row;
-(BOOL)tableView:(NSTableView *)tableView shouldEditTableColumn:(NSTableColumn *)column row:(NSInteger)row;
-(void)tableView:(NSTableView *)tableView setObjectValue:(id)value forTableColumn:(NSTableColumn *)column row:(NSInteger)row;
-(BOOL)windowShouldClose:(NSWindow *)window;
-(void)windowWillClose:(NSNotification *)notification;
@end

@interface ATMacFirmwareDropTable : NSTableView {
@public
	ATMacFirmwareCatalogImpl *owner;
}
@end

namespace {
NSString *String(const wchar_t *text) {
	const auto utf8=VDTextWToU8(text ? text : L"",-1);
	return [NSString stringWithUTF8String:utf8.c_str()] ?: @"";
}
VDStringW Wide(NSString *text) {
	const char *bytes=text.UTF8String;
	return bytes ? VDTextU8ToW(bytes,(int)std::strlen(bytes)) : VDStringW();
}
void SetIdentifier(NSView *view, NSString *identifier) { view.identifier=identifier; }
void ClearMenuTargets(NSMenu *menu) {
	if(!menu) return;
	for(NSMenuItem *item in menu.itemArray) {
		item.target=nil; item.action=NULL; item.representedObject=nil;
		if(item.submenu) ClearMenuTargets(item.submenu);
	}
}
void ClearViewTargets(NSView *view) {
	if(!view) return;
	if([view isKindOfClass:NSControl.class]) { NSControl *control=(NSControl *)view; control.target=nil; control.action=NULL; }
	if([view isKindOfClass:NSPopUpButton.class]) ClearMenuTargets(((NSPopUpButton *)view).menu);
	for(NSView *child in view.subviews) ClearViewTargets(child);
}
void ShowError(const MyError& error, NSString *title= @"Firmware Catalog Error") {
	NSAlert *alert=[[[NSAlert alloc] init] autorelease];
	alert.messageText=title;
	alert.informativeText=[NSString stringWithUTF8String:error.c_str()] ?: @"The firmware operation failed.";
	[alert runModal];
}
bool IsCustom(uint64 id) { return id >= kATFirmwareId_Custom; }

struct CatalogRow {
	ATFirmwareInfo mInfo {};
	bool mbPlaceholder=false;
	bool mbDefault=false;
	std::vector<ATSpecificFirmwareType> mSpecific;
};
struct AuditRow {
	ATKnownFirmware mKnown {};
	size_t mKnownIndex=0;
	VDStringW mImageName;
};
struct AuditInput { uint64 mId=0; VDStringW mPath; };
struct AuditMatch { uint64 mId=0; sint32 mKnownIndex=-1; };
struct WorkerState {
	enum class Kind { Scan, Audit } mKind=Kind::Scan;
	std::atomic<bool> mbCancel{false};
	std::atomic<bool> mbDone{false};
	std::atomic<uint32> mProgress{0};
	ATFirmwareScanResult mScanResult;
	std::vector<AuditMatch> mAuditMatches;
};

NSButton *Button(NSView *parent, NSString *title, NSString *identifier, id target, SEL action, NSRect frame) {
	NSButton *button=[[[NSButton alloc] initWithFrame:frame] autorelease];
	button.title=title;
	button.bezelStyle=NSBezelStyleRounded;
	button.target=target;
	button.action=action;
	SetIdentifier(button,identifier);
	[parent addSubview:button];
	return button;
}

void AddFirmwareTypeItems(NSMenu *root, id target, SEL action, bool includeAll) {
	if(includeAll) {
		NSMenuItem *all=[[[NSMenuItem alloc] initWithTitle:@"(All types)" action:action keyEquivalent:@""] autorelease];
		all.target=target;
		all.representedObject=@0;
		[root addItem:all];
		[root addItem:[NSMenuItem separatorItem]];
	} else {
		NSMenuItem *unknown=[[[NSMenuItem alloc] initWithTitle:@"(Select type)" action:action keyEquivalent:@""] autorelease];
		unknown.target=target;
		unknown.representedObject=@0;
		[root addItem:unknown];
		[root addItem:[NSMenuItem separatorItem]];
	}
	for(const ATFirmwareCategoryEntry& category : ATGetFirmwareCategories()) {
		NSMenu *submenu=[[[NSMenu alloc] initWithTitle:String(category.mpCategoryName)] autorelease];
		std::vector<const ATFirmwareTypeEntry *> entries;
		for(const ATFirmwareTypeEntry& entry : category.mEntries) entries.push_back(&entry);
		std::sort(entries.begin(),entries.end(),[](const auto *a,const auto *b) { return vdwcsicmp(a->mpShortName,b->mpShortName)<0; });
		for(const ATFirmwareTypeEntry *entry : entries) {
			NSMenuItem *leaf=[[[NSMenuItem alloc] initWithTitle:String(entry->mpShortName) action:action keyEquivalent:@""] autorelease];
			leaf.target=target;
			leaf.representedObject=@((uint32)entry->mType);
			[submenu addItem:leaf];
		}
		NSMenuItem *heading=[[[NSMenuItem alloc] initWithTitle:String(category.mpCategoryName) action:nil keyEquivalent:@""] autorelease];
		heading.submenu=submenu;
		[root addItem:heading];
	}
}

NSPopUpButton *TypePopup(NSView *parent, NSString *identifier, id target, SEL action, NSRect frame, bool includeAll) {
	NSPopUpButton *popup=[[[NSPopUpButton alloc] initWithFrame:frame pullsDown:YES] autorelease];
	popup.title=includeAll?@"Filter…":@"Select type…";
	SetIdentifier(popup,identifier);
	NSMenu *menu=[[[NSMenu alloc] initWithTitle:@""] autorelease];
	[menu addItemWithTitle:@"Select type…" action:nil keyEquivalent:@""];
	AddFirmwareTypeItems(menu,target,action,includeAll);
	popup.menu=menu;
	[parent addSubview:popup];
	return popup;
}
}

class ATMacFirmwareCatalogImpl final : public vdrefcounted<ATMacFirmwareCatalog> {
public:
	~ATMacFirmwareCatalogImpl() override { Detach(); }
	void Attach(ATFirmwareManager& manager,const ATMacFirmwareCatalogHostServices& host) override {
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		Detach();
		mManager=&manager;
		mHost=host;
		mFilterType=kATFirmwareType_Unknown;
		mAttached=true;
		mDelegate=[[ATMacFirmwareCatalogDelegate alloc] init];
		mDelegate->owner=this;
		CreateMainWindow();
		Refresh();
	}
	void Detach() override {
		if(!mAttached && !mWindow && !mDelegate && !mAuditWindow) return;
		mAttached=false;
		CancelWork();
		if(mEditorWindow) {
			mEditorAccepted=false;
			if(NSApp.modalWindow==mEditorWindow) [NSApp stopModal];
			DestroyEditorWindow();
		}
		if(mTimer) { [mTimer invalidate]; [mTimer release]; mTimer=nil; }
		if(mDelegate) mDelegate->owner=nullptr;
		if(mTable) { ((ATMacFirmwareDropTable *)mTable)->owner=nullptr; mTable.dataSource=nil; mTable.delegate=nil; }
		if(mFilter) ClearMenuTargets(mFilter.menu);
		if(mWindow) { ClearViewTargets(mWindow.contentView); mWindow.delegate=nil; [mWindow orderOut:nil]; [mWindow close]; [mWindow release]; mWindow=nil; }
		if(mAuditTable) { mAuditTable.dataSource=nil; mAuditTable.delegate=nil; }
		if(mAuditWindow) { mAuditWindow.delegate=nil; [mAuditWindow orderOut:nil]; [mAuditWindow close]; [mAuditWindow release]; mAuditWindow=nil; }
		[mTable release]; mTable=nil; [mFilter release]; mFilter=nil; [mFilterLabel release]; mFilterLabel=nil; [mStatus release]; mStatus=nil;
		mAdd=nil; mRemove=nil; mSettings=nil; mScan=nil; mDefault=nil; mSpecific=nil; mAudit=nil; mClear=nil; mCancelWork=nil; mTypeColumn=nil;
		[mAuditTable release]; mAuditTable=nil; [mAuditStatus release]; mAuditStatus=nil;
		[mEditorWindow release]; mEditorWindow=nil; [mEditorName release]; mEditorName=nil; [mEditorPath release]; mEditorPath=nil;
		[mEditorType release]; mEditorType=nil; [mEditorCRC release]; mEditorCRC=nil; [mEditorInvert release]; mEditorInvert=nil;
		[mDelegate release]; mDelegate=nil;
		mRows.clear(); mAuditRows.clear(); mManager=nullptr; mHost={}; mEditingInfo=nullptr; mSelectedRow=-1;
	}
	void Show() override {
		if(!mAttached || !mWindow) return;
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		Refresh(); [mWindow makeKeyAndOrderFront:nil]; [NSApp activateIgnoringOtherApps:YES];
	}
	void Hide() override { vdrefptr<ATMacFirmwareCatalogImpl> pin(this); CancelWork(); if(mWindow) [mWindow orderOut:nil]; if(mAuditWindow) [mAuditWindow orderOut:nil]; }
	bool IsVisible() const override { return mWindow && mWindow.isVisible; }
	void Refresh() override {
		if(!mAttached || !mManager || !mTable) return;
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		uint64 selectedId=0;
		if(mTable.selectedRow>=0 && (size_t)mTable.selectedRow<mRows.size()) selectedId=mRows[(size_t)mTable.selectedRow].mInfo.mId;
		mRows.clear();
		vdvector<ATFirmwareInfo> firmwares;
		mManager->GetFirmwareList(firmwares);
		for(const ATFirmwareInfo& info : firmwares) {
			if(!info.mbVisible || (mFilterType && info.mType!=mFilterType)) continue;
			CatalogRow row; row.mInfo=info; row.mbDefault=mManager->GetDefaultFirmware(info.mType)==info.mId;
			if(info.mId) for(uint32 i=1;i<kATSpecificFirmwareTypeCount;++i) {
				const auto type=(ATSpecificFirmwareType)i;
				if(mManager->GetSpecificFirmware(type)==info.mId) row.mSpecific.push_back(type);
			}
			mRows.push_back(std::move(row));
		}
		if(!mFilterType) {
			for(const ATFirmwareCategoryEntry& category : ATGetFirmwareCategories()) for(const ATFirmwareTypeEntry& entry : category.mEntries) {
				const bool found=std::any_of(mRows.begin(),mRows.end(),[&](const CatalogRow& row) { return !row.mbPlaceholder && row.mInfo.mType==entry.mType; });
				if(!found) {
					CatalogRow row; row.mbPlaceholder=true; row.mInfo.mType=entry.mType; row.mInfo.mName=L"- No firmware -";
					mRows.push_back(std::move(row));
				}
			}
		}
		std::stable_sort(mRows.begin(),mRows.end(),[this](const CatalogRow& a,const CatalogRow& b) {
			const wchar_t *aType=ATTryGetFirmwareShortTypeName(a.mInfo.mType);
			const wchar_t *bType=ATTryGetFirmwareShortTypeName(b.mInfo.mType);
			if(!mFilterType && a.mInfo.mType!=b.mInfo.mType) {
				if(!aType) return bType!=nullptr;
				if(!bType) return false;
				const int typeCmp=vdwcsicmp(aType,bType);
				if(typeCmp) return typeCmp<0;
			}
			const int cmp=a.mInfo.mName.comparei(b.mInfo.mName);
			if(cmp) return cmp<0;
			return a.mInfo.mId<b.mInfo.mId;
		});
		if(mTypeColumn) mTypeColumn.hidden=mFilterType!=kATFirmwareType_Unknown;
		[mTable deselectAll:nil];
		[mTable reloadData];
		mSelectedRow=-1;
		if(selectedId) for(size_t i=0;i<mRows.size();++i) if(mRows[i].mInfo.mId==selectedId) { mSelectedRow=(sint32)i; [mTable selectRowIndexes:[NSIndexSet indexSetWithIndex:i] byExtendingSelection:NO]; break; }
		UpdateButtons();
		UpdateStatus();
	}
	bool ImportFile(const wchar_t *path) override {
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		if(!CanChange() || mWorker || mEditingInfo || !path || !*path) return false;
		const VDStringW absolutePath=VDGetFullPath(path);
		ATFirmwareInfo info {};
		info.mId=ATGetFirmwareIdFromPath(absolutePath.c_str());
		info.mPath=absolutePath;
		info.mType=kATFirmwareType_Unknown;
		info.mFlags=0;
		info.mbVisible=true;
		info.mbAutoselect=false;
		const VDStringW leaf(VDFileSplitPath(absolutePath.c_str()));
		info.mName=VDFileSplitExtLeft(leaf);
		ATSpecificFirmwareType specific=kATSpecificFirmwareType_None;
		try {
			VDFile file(absolutePath.c_str());
			const sint64 length=file.size();
			if(ATFirmwareAutodetectCheckSize(length)) {
				const uint32 size=(uint32)length;
				vdblock<uint8> bytes(size);
				file.read(bytes.data(),size);
				if(size) {
					const uint8 first=bytes[0];
					if(std::all_of(bytes.begin(),bytes.end(),[first](uint8 value) { return value==first; })) {
						NSAlert *alert=[[[NSAlert alloc] init] autorelease];
						alert.messageText=@"Blank firmware file";
						alert.informativeText=@"The selected file is blank and has no firmware data. Use it anyway?";
						[alert addButtonWithTitle:@"Use It Anyway"];
						[alert addButtonWithTitle:@"Cancel"];
						if(!CanChange() || [alert runModal]!=NSAlertFirstButtonReturn || !CanChange()) return false;
					}
				}
				ATFirmwareInfo detected {};
				sint32 knownIndex=-1;
				const auto result=ATFirmwareAutodetect(bytes.data(),size,detected,specific,knownIndex);
				if(result==ATFirmwareDetection::SpecificImage) {
					info.mName=detected.mName; info.mType=detected.mType; info.mFlags=detected.mFlags;
				} else if(result==ATFirmwareDetection::TypeOnly) info.mType=detected.mType;
			}
		} catch(const MyError&) {
			// The settings editor remains available so the user can classify unreadable files manually.
		}
		if(!CanChange()) return false;
		if(!EditFirmware(info) || !CanChange() || !mAttached || !mManager) return false;
		RunMutation([&] {
			mManager->AddFirmware(info);
			if(specific!=kATSpecificFirmwareType_None && !mManager->GetSpecificFirmware(specific))
				mManager->SetSpecificFirmware(specific,info.mId);
		});
		if(!mAttached) return false;
		Refresh();
		SelectFirmware(info.mId);
		return true;
	}
	void ScanDirectory(const wchar_t *path) override {
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		if(!mAttached || !CanChange() || !path || !*path || mEditingInfo || !CanStartWorker()) return;
		auto state=std::make_shared<WorkerState>();
		state->mKind=WorkerState::Kind::Scan;
		const VDStringW directory(path);
		mWorker=state;
		std::thread([state,directory] {
			try {
				state->mScanResult=ATScanFirmwareDirectory(directory.c_str(),[state](uint32 value) {
					state->mProgress.store(value,std::memory_order_relaxed);
					return !state->mbCancel.load(std::memory_order_relaxed);
				});
			} catch(...) { state->mScanResult.mbComplete=false; }
			state->mbDone.store(true,std::memory_order_release);
		}).detach();
		StartWorkerTimer();
		UpdateStatus(); UpdateButtons();
	}
	bool IsBusy() const override { return (bool)mWorker; }
	void CancelWork() override {
		if(mWorker) {
			mWorker->mbCancel.store(true,std::memory_order_relaxed);
			mRetiredWorker=mWorker;
		}
		mWorker.reset();
		StopWorkerTimer();
		UpdateStatus(); UpdateAuditStatus(); UpdateButtons();
	}
	void *GetWindowHandle() const override { return mWindow; }
	void SetFilter(ATFirmwareType type) {
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		if(!mAttached) return;
		mFilterType=type;
		if(mFilterLabel) mFilterLabel.stringValue=type ? String(ATTryGetFirmwareLongTypeName(type)) : @"(All types)";
		SetMenuType(mFilter.menu,type);
		Refresh();
	}
	void FilterMenuItem(NSMenuItem *item) {
		if(!item || ![item.representedObject isKindOfClass:NSNumber.class]) return;
		SetFilter((ATFirmwareType)[item.representedObject unsignedIntValue]);
	}
	void TypeMenuItem(NSMenuItem *item) {
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		if(!item || ![item.representedObject isKindOfClass:NSNumber.class] || !mEditingInfo) return;
		mEditingInfo->mType=(ATFirmwareType)[item.representedObject unsignedIntValue];
		SetMenuType(mEditorType.menu,mEditingInfo->mType);
		UpdateEditorTypeLabel();
		UpdateEditorOptions();
	}
	NSInteger RowCount(NSTableView *table) const { return table==mAuditTable ? (NSInteger)mAuditRows.size() : (NSInteger)mRows.size(); }
	id CellValue(NSTableView *table,NSTableColumn *column,NSInteger row) const {
		if(table==mAuditTable) {
			if(row<0 || (size_t)row>=mAuditRows.size()) return @"";
			const AuditRow& item=mAuditRows[(size_t)row];
			if([column.identifier isEqualToString:@"type"]) return String(ATTryGetFirmwareShortTypeName(item.mKnown.mType));
			if([column.identifier isEqualToString:@"name"]) return String(item.mKnown.mpDesc);
			if([column.identifier isEqualToString:@"size"]) return [NSString stringWithFormat:@"%u",item.mKnown.mSize];
			if([column.identifier isEqualToString:@"crc"]) return [NSString stringWithFormat:@"%08X",item.mKnown.mCRC];
			return String(item.mImageName.c_str());
		}
		if(row<0 || (size_t)row>=mRows.size()) return @"";
		const CatalogRow& item=mRows[(size_t)row];
		if([column.identifier isEqualToString:@"type"]) return String(ATTryGetFirmwareShortTypeName(item.mInfo.mType));
		if([column.identifier isEqualToString:@"use"]) {
			NSMutableArray *labels=[NSMutableArray array];
			if(item.mbDefault) [labels addObject:@"Default"];
			for(auto type:item.mSpecific) if(const wchar_t *label=ATGetSpecificFirmwareLabel(type)) [labels addObject:String(label)];
			return [labels componentsJoinedByString:@", "];
		}
		if(item.mbPlaceholder) return String(item.mInfo.mName.c_str());
		NSString *name=String(item.mInfo.mName.c_str());
		if(!IsCustom(item.mInfo.mId)) return [name stringByAppendingString:@" (internal)"];
		const VDStringW leaf(VDFileSplitPath(item.mInfo.mPath.c_str()));
		return leaf.empty() ? name : [name stringByAppendingFormat:@" (%@)",String(leaf.c_str())];
	}
	BOOL CanEditRow(NSTableView *table,NSTableColumn *column,NSInteger row) const {
		return table==mTable && [column.identifier isEqualToString:@"name"] && row>=0 && (size_t)row<mRows.size() && !mRows[(size_t)row].mbPlaceholder && IsCustom(mRows[(size_t)row].mInfo.mId);
	}
	void RenameRow(NSInteger row,id value) {
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		if(mWorker) return;
		if(!mAttached || row<0 || (size_t)row>=mRows.size() || ![value isKindOfClass:NSString.class]) return;
		CatalogRow selected=mRows[(size_t)row];
		if(selected.mbPlaceholder || !IsCustom(selected.mInfo.mId) || !CanChange()) return;
		selected.mInfo.mName=Wide((NSString *)value);
		try { RunMutation([&] { mManager->AddFirmware(selected.mInfo); }); Refresh(); }
		catch(const MyError& error) { ShowError(error); Refresh(); }
	}
	void SelectRow(NSInteger row) {
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		mSelectedRow=(row>=0 && (size_t)row<mRows.size()) ? (sint32)row : -1;
		UpdateButtons();
	}
	void SelectFirmware(uint64 id) {
		if(!mAttached || !mTable || !id) return;
		for(size_t i=0;i<mRows.size();++i) if(mRows[i].mInfo.mId==id) {
			[mTable selectRowIndexes:[NSIndexSet indexSetWithIndex:i] byExtendingSelection:NO];
			mSelectedRow=(sint32)i; UpdateButtons(); return;
		}
	}
	void AddFromPanel() {
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		if(mWorker || mEditingInfo) return;
		if(!CanChange()) return;
		if(!mHost.mbAllowFilePanels) { MyError error("Firmware file panels are disabled."); ShowError(error); return; }
		NSOpenPanel *panel=NSOpenPanel.openPanel;
		panel.title=@"Browse for ROM image";
		panel.canChooseFiles=YES; panel.canChooseDirectories=NO; panel.allowsMultipleSelection=NO;
		panel.allowedFileTypes=@[@"rom",@"bin",@"epr",@"epm"];
		panel.allowsOtherFileTypes=YES;
		if([panel runModal]!=NSModalResponseOK || !CanChange()) return;
		try { ImportFile(Wide(panel.URL.path).c_str()); }
		catch(const MyError& error) { ShowError(error); }
	}
	void RemoveSelected() {
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		if(mWorker || mEditingInfo) return;
		const CatalogRow *row=SelectedRow();
		if(!row || !IsCustom(row->mInfo.mId) || !CanChange()) return;
		const uint64 id=row->mInfo.mId;
		try { RunMutation([&] { mManager->RemoveFirmware(id); }); Refresh(); }
		catch(const MyError& error) { ShowError(error); }
	}
	void EditSelected() {
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		if(mWorker || mEditingInfo) return;
		const CatalogRow *row=SelectedRow();
		if(!row || !IsCustom(row->mInfo.mId) || !CanChange()) return;
		ATFirmwareInfo info=row->mInfo;
		try {
			if(!EditFirmware(info) || !CanChange()) return;
			RunMutation([&] { mManager->AddFirmware(info); });
			Refresh();
		} catch(const MyError& error) { ShowError(error); }
	}
	void SetDefaultSelected() {
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		if(mWorker || mEditingInfo) return;
		const CatalogRow *row=SelectedRow();
		if(!row || row->mbPlaceholder || !row->mInfo.mId || !CanChange()) return;
		const ATFirmwareInfo info=row->mInfo;
		try { RunMutation([&] { mManager->SetDefaultFirmware(info.mType,info.mId); }); Refresh(); }
		catch(const MyError& error) { ShowError(error); }
	}
	void ShowSpecificMenu(NSButton *button) {
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		if(mWorker || mEditingInfo) return;
		const CatalogRow *row=SelectedRow();
		if(!row || row->mbPlaceholder || !row->mInfo.mId || !CanChange()) return;
		const ATFirmwareInfo info=row->mInfo;
		NSMenu *menu=[[[NSMenu alloc] initWithTitle:@"Specific firmware"] autorelease];
		NSMenuItem *clear=[[[NSMenuItem alloc] initWithTitle:@"Clear compatibility flags" action:@selector(clearSpecific:) keyEquivalent:@""] autorelease];
		clear.target=mDelegate; clear.representedObject=@{@"id":@(info.mId),@"type":@((uint32)info.mType),@"specific":@0}; [menu addItem:clear]; [menu addItem:[NSMenuItem separatorItem]];
		for(uint32 i=1;i<kATSpecificFirmwareTypeCount;++i) {
			const auto type=(ATSpecificFirmwareType)i;
			if(!ATIsSpecificFirmwareTypeCompatible(info.mType,type)) continue;
			const wchar_t *label=ATGetSpecificFirmwareLabel(type);
			NSMenuItem *item=[[[NSMenuItem alloc] initWithTitle:[NSString stringWithFormat:@"Use for software requiring: %@",String(label)] action:@selector(setSpecific:) keyEquivalent:@""] autorelease];
			item.target=mDelegate; item.representedObject=@{@"id":@(info.mId),@"type":@((uint32)info.mType),@"specific":@(i)}; item.state=mManager->GetSpecificFirmware(type)==info.mId ? NSControlStateValueOn : NSControlStateValueOff; [menu addItem:item];
		}
		[menu popUpMenuPositioningItem:nil atLocation:NSMakePoint(0,button.bounds.size.height) inView:button];
		ClearMenuTargets(menu);
	}
	void ApplySpecific(NSMenuItem *item) {
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		if(!mAttached || !mManager || mWorker || mEditingInfo || !CanChange() || !item || ![item.representedObject isKindOfClass:NSDictionary.class]) return;
		NSDictionary *actionInfo=item.representedObject;
		const uint64 id=[actionInfo[@"id"] unsignedLongLongValue];
		const ATFirmwareType type=(ATFirmwareType)[actionInfo[@"type"] unsignedIntValue];
		const uint32 choice=[actionInfo[@"specific"] unsignedIntValue];
		if(!id || mTable.selectedRow<0 || (size_t)mTable.selectedRow>=mRows.size() || mRows[(size_t)mTable.selectedRow].mInfo.mId!=id) return;
		try {
			RunMutation([&] {
				ATFirmwareInfo current {};
				if(!mManager->GetFirmwareInfo(id,current) || current.mType!=type || (choice && !ATIsSpecificFirmwareTypeCompatible(current.mType,(ATSpecificFirmwareType)choice))) return;
				if(!choice) {
					for(uint32 i=1;i<kATSpecificFirmwareTypeCount;++i) if(mManager->GetSpecificFirmware((ATSpecificFirmwareType)i)==id) mManager->SetSpecificFirmware((ATSpecificFirmwareType)i,0);
				} else {
					const auto specific=(ATSpecificFirmwareType)choice;
					mManager->SetSpecificFirmware(specific,mManager->GetSpecificFirmware(specific)==id ? 0 : id);
				}
			});
			Refresh();
		} catch(const MyError& error) { ShowError(error); }
	}
	void ClearAll() {
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		if(mWorker || mEditingInfo) return;
		if(!CanChange()) return;
		NSAlert *alert=[[[NSAlert alloc] init] autorelease]; alert.messageText=@"Clear Firmware Images"; alert.informativeText=@"This will remove all non-built-in firmware entries. Are you sure?";
		[alert addButtonWithTitle:@"Remove" ]; [alert addButtonWithTitle:@"Cancel"];
		if([alert runModal]!=NSAlertFirstButtonReturn || !CanChange()) return;
		try {
			RunMutation([&] { vdvector<ATFirmwareInfo> list; mManager->GetFirmwareList(list); for(const auto& info:list) if(IsCustom(info.mId)) mManager->RemoveFirmware(info.mId); });
			Refresh();
		} catch(const MyError& error) { ShowError(error); }
	}
	void ShowAudit() {
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		if(!mAttached || !mManager || !CanStartWorker() || mEditingInfo) return;
		BuildAuditRows();
		if(!mAuditWindow) CreateAuditWindow();
		[mAuditTable reloadData];
		[mAuditWindow makeKeyAndOrderFront:nil];
		auto state=std::make_shared<WorkerState>(); state->mKind=WorkerState::Kind::Audit;
		std::vector<AuditInput> inputs;
		vdvector<ATFirmwareInfo> list; mManager->GetFirmwareList(list);
		for(const auto& info:list) if(info.mbVisible && !info.mPath.empty()) inputs.push_back({info.mId,info.mPath});
		mWorker=state;
		std::thread([state,inputs=std::move(inputs)] {
			for(size_t i=0;i<inputs.size() && !state->mbCancel.load(std::memory_order_relaxed);++i) {
				state->mProgress.store(inputs.empty()?100:(uint32)((i*100)/inputs.size()),std::memory_order_relaxed);
				try {
					VDFile file(inputs[i].mPath.c_str()); const sint64 length=file.size();
					if(length<=0 || length>0xFFFFFFFFLL || !ATFirmwareAutodetectCheckSize((uint64)length)) continue;
					const uint32 size=(uint32)length; vdblock<uint8> data(size); file.read(data.data(),size);
					ATFirmwareInfo detected {}; ATSpecificFirmwareType specific=kATSpecificFirmwareType_None; sint32 knownIndex=-1;
					ATFirmwareAutodetect(data.data(),size,detected,specific,knownIndex);
					if(knownIndex>=0) state->mAuditMatches.push_back({inputs[i].mId,knownIndex});
				} catch(...) {}
			}
			state->mbDone.store(true,std::memory_order_release);
		}).detach();
		StartWorkerTimer(); UpdateAuditStatus();
		UpdateButtons();
	}
	void StartScanFromPanel() {
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		if(!CanStartWorker() || mEditingInfo) return;
		if(!CanChange()) return;
		if(!mHost.mbAllowFilePanels) { MyError error("Firmware directory panels are disabled."); ShowError(error); return; }
		NSOpenPanel *panel=NSOpenPanel.openPanel; panel.title=@"Select folder to scan for firmware";
		panel.canChooseFiles=NO; panel.canChooseDirectories=YES; panel.allowsMultipleSelection=NO;
		if([panel runModal]!=NSModalResponseOK || !CanChange()) return;
		const VDStringW directory=Wide(panel.URL.path);
		ScanDirectory(directory.c_str());
	}
	void WorkerTick() {
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		if(!mWorker) { StopWorkerTimer(); return; }
		if(mWorker->mKind==WorkerState::Kind::Scan) UpdateStatus(); else UpdateAuditStatus();
		if(!mWorker->mbDone.load(std::memory_order_acquire)) return;
		auto state=mWorker;
		bool showScanSummary=false;
		uint32 scanRecognized=0,scanExisting=0;
		StopWorkerTimer(); mWorker.reset();
		if(!mAttached) return;
		if(state->mKind==WorkerState::Kind::Scan) {
			if(!state->mbCancel.load(std::memory_order_relaxed) && state->mScanResult.mbComplete && CanChange()) {
				try {
					ATFirmwareScanApplyResult summary {};
					RunMutation([&] { summary=ATApplyFirmwareScan(*mManager,state->mScanResult); },false);
					if(summary.mAdded || summary.mSpecificAssignments) NotifyChanged();
					if(!mAttached) return;
					Refresh();
					if(summary.mbApplied) { showScanSummary=true; scanRecognized=summary.mRecognized; scanExisting=summary.mExisting; }
				} catch(const MyError& error) { ShowError(error); }
			}
		} else {
			std::vector<ATFirmwareInfo> inputs; vdvector<ATFirmwareInfo> list; mManager->GetFirmwareList(list);
			std::vector<AuditMatch> matches=std::move(state->mAuditMatches);
			for(const auto& match:matches) {
				const auto it=std::find_if(list.begin(),list.end(),[&](const ATFirmwareInfo& info) { return info.mId==match.mId; });
				if(it==list.end()) continue;
				for(AuditRow& row:mAuditRows) if(row.mKnownIndex==(size_t)match.mKnownIndex) row.mImageName=it->mName;
			}
			if(mAuditTable) [mAuditTable reloadData];
		}
		UpdateStatus(); UpdateAuditStatus();
		UpdateButtons();
		if(showScanSummary && mAttached) ShowScanSummary(scanRecognized,scanExisting);
	}

	// This implementation class is translation-unit local; AppKit delegates forward to it.
	public:
	bool CanChange() const { return mAttached && (!mHost.mpCanChange || mHost.mpCanChange()); }
	bool CanStartWorker() {
		if(mRetiredWorker && mRetiredWorker->mbDone.load(std::memory_order_acquire)) mRetiredWorker.reset();
		return !mWorker && !mRetiredWorker;
	}
	void RunMutation(const vdfunction<void()>& mutation,bool notify=true) {
		if(!mAttached || !mManager || !CanChange() || !mHost.mpRunMachineAction) throw MyError("The firmware catalog is no longer available.");
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		bool didRun=false;
		vdfunction<void()> guarded=[pin,mutation,&didRun] {
			if(!pin->mAttached || !pin->mManager || !pin->CanChange()) return;
			mutation(); didRun=true;
		};
		mHost.mpRunMachineAction(guarded);
		if(didRun && notify && mAttached) NotifyChanged();
	}
	void NotifyChanged() {
		if(!mAttached) return;
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		auto callback=mHost.mpConfigurationChanged;
		if(callback) callback();
	}
	const CatalogRow *SelectedRow() const {
		const NSInteger selected=mTable ? mTable.selectedRow : mSelectedRow;
		return selected>=0 && (size_t)selected<mRows.size() ? &mRows[(size_t)selected] : nullptr;
	}
	void CreateMainWindow() {
		mWindow=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,900,520) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable|NSWindowStyleMaskResizable backing:NSBackingStoreBuffered defer:NO];
		mWindow.title=@"ROM Images"; mWindow.identifier=@"firmware.catalog.window"; mWindow.delegate=mDelegate; mWindow.releasedWhenClosed=NO;
		mWindow.contentMinSize=NSMakeSize(900,450);
		if(mHost.mbPersistPreferences) [mWindow setFrameAutosaveName:@"Altirra.Mac.FirmwareCatalog"];
		NSView *content=mWindow.contentView;
		mFilter=[[NSPopUpButton alloc] initWithFrame:NSMakeRect(18,content.bounds.size.height-42,190,26) pullsDown:YES]; mFilter.autoresizingMask=NSViewMinYMargin; mFilter.title=@"Filter…"; SetIdentifier(mFilter,@"firmware.catalog.filter");
		NSMenu *filterMenu=[[[NSMenu alloc] initWithTitle:@""] autorelease]; [filterMenu addItemWithTitle:@"Filter…" action:nil keyEquivalent:@""]; AddFirmwareTypeItems(filterMenu,mDelegate,@selector(filterChanged:),true); mFilter.menu=filterMenu; [content addSubview:mFilter];
		mFilterLabel=[[NSTextField alloc] initWithFrame:NSMakeRect(220,content.bounds.size.height-40,400,22)]; mFilterLabel.editable=NO; mFilterLabel.bezeled=NO; mFilterLabel.drawsBackground=NO; mFilterLabel.stringValue=@"(All types)"; mFilterLabel.identifier=@"firmware.catalog.filtervalue"; mFilterLabel.autoresizingMask=NSViewMinYMargin; [content addSubview:mFilterLabel];
		NSScrollView *scroll=[[[NSScrollView alloc] initWithFrame:NSMakeRect(18,66,864,content.bounds.size.height-120)] autorelease]; scroll.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable; scroll.hasVerticalScroller=YES; scroll.borderType=NSBezelBorder;
		mTable=[[ATMacFirmwareDropTable alloc] initWithFrame:scroll.bounds]; ((ATMacFirmwareDropTable *)mTable)->owner=this; mTable.identifier=@"firmware.catalog.table"; mTable.dataSource=mDelegate; mTable.delegate=mDelegate; mTable.allowsColumnSelection=NO; mTable.allowsMultipleSelection=NO; mTable.rowHeight=22;
		for(NSString *pair in @[@"name|Name",@"type|Type",@"use|Use for"]) { NSArray *parts=[pair componentsSeparatedByString:@"|"]; NSTableColumn *col=[[[NSTableColumn alloc] initWithIdentifier:parts[0]] autorelease]; col.title=parts[1]; col.width=[parts[0] isEqualToString:@"name"]?500:([parts[0] isEqualToString:@"type"]?160:180); if([parts[0] isEqualToString:@"name"]) col.editable=YES; if([parts[0] isEqualToString:@"type"]) mTypeColumn=col; [mTable addTableColumn:col]; }
		[mTable registerForDraggedTypes:@[NSPasteboardTypeFileURL]];
		scroll.documentView=mTable; [content addSubview:scroll];
		mStatus=[[NSTextField alloc] initWithFrame:NSMakeRect(18,39,660,19)]; mStatus.editable=NO; mStatus.bezeled=NO; mStatus.drawsBackground=NO; mStatus.selectable=NO; mStatus.autoresizingMask=NSViewWidthSizable|NSViewMaxYMargin; [content addSubview:mStatus];
		const CGFloat y=10; CGFloat x=18;
		MakeMainButton(content,@"Add…",@"firmware.catalog.add",@selector(addFirmware:),x,y,72); x+=76;
		MakeMainButton(content,@"Remove",@"firmware.catalog.remove",@selector(removeFirmware:),x,y,74); x+=78;
		MakeMainButton(content,@"Settings…",@"firmware.catalog.settings",@selector(editSettings:),x,y,84); x+=88;
		MakeMainButton(content,@"Scan…",@"firmware.catalog.scan",@selector(scanFirmware:),x,y,68); x+=72;
		MakeMainButton(content,@"Set as Default",@"firmware.catalog.default",@selector(setDefault:),x,y,112); x+=116;
		MakeMainButton(content,@"Set as Specific…",@"firmware.catalog.specific",@selector(showSpecific:),x,y,125); x+=129;
		MakeMainButton(content,@"Audit…",@"firmware.catalog.audit",@selector(auditFirmware:),x,y,66); x+=70;
		MakeMainButton(content,@"Clear…",@"firmware.catalog.clear",@selector(clearFirmware:),x,y,68);
		MakeMainButton(content,@"Done",@"firmware.catalog.done",@selector(done:),content.bounds.size.width-94,y,76).autoresizingMask=NSViewMinXMargin|NSViewMaxYMargin;
		MakeMainButton(content,@"Cancel Work",@"firmware.catalog.cancelwork",@selector(cancelWork:),content.bounds.size.width-185,36,167).autoresizingMask=NSViewMinXMargin|NSViewMaxYMargin;
		NSWindow *window=mWindow; [window center];
	}
	NSButton *MakeMainButton(NSView *parent,NSString *title,NSString *identifier,SEL action,CGFloat x,CGFloat y,CGFloat width) {
		NSButton *button=Button(parent,title,identifier,mDelegate,action,NSMakeRect(x,y,width,26));
		if([identifier isEqualToString:@"firmware.catalog.add"]) mAdd=button;
		if([identifier isEqualToString:@"firmware.catalog.scan"]) mScan=button;
		if([identifier isEqualToString:@"firmware.catalog.audit"]) mAudit=button;
		if([identifier isEqualToString:@"firmware.catalog.clear"]) mClear=button;
		if([identifier isEqualToString:@"firmware.catalog.remove"]) mRemove=button;
		if([identifier isEqualToString:@"firmware.catalog.settings"]) mSettings=button;
		if([identifier isEqualToString:@"firmware.catalog.default"]) mDefault=button;
		if([identifier isEqualToString:@"firmware.catalog.specific"]) mSpecific=button;
		if([identifier isEqualToString:@"firmware.catalog.cancelwork"]) mCancelWork=button;
		return button;
	}
	void UpdateButtons() {
		const CatalogRow *row=SelectedRow();
		const bool has=row && !row->mbPlaceholder && row->mInfo.mId;
		const bool custom=has && IsCustom(row->mInfo.mId);
		const bool idle=!mWorker && !mEditingInfo;
		mAdd.enabled=idle; mScan.enabled=idle; mAudit.enabled=idle; mClear.enabled=idle;
		mRemove.enabled=idle && custom; mSettings.enabled=idle && custom; mDefault.enabled=idle && has; mSpecific.enabled=idle && has;
	}
	void UpdateStatus() {
		if(!mStatus) return;
		if(mWorker && mWorker->mKind==WorkerState::Kind::Scan) mStatus.stringValue=[NSString stringWithFormat:@"Scanning firmware… %u%%",mWorker->mProgress.load(std::memory_order_relaxed)];
		else if(mWorker && mWorker->mKind==WorkerState::Kind::Audit) mStatus.stringValue=[NSString stringWithFormat:@"Auditing known firmware… %u%%",mWorker->mProgress.load(std::memory_order_relaxed)];
		else mStatus.stringValue=@"";
		mCancelWork.enabled=(bool)mWorker;
	}
	void CreateAuditWindow() {
		mAuditWindow=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,800,440) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable backing:NSBackingStoreBuffered defer:NO];
		mAuditWindow.title=@"Known Firmware Audit"; mAuditWindow.identifier=@"firmware.audit.window"; mAuditWindow.delegate=mDelegate; mAuditWindow.releasedWhenClosed=NO;
		if(mHost.mbPersistPreferences) [mAuditWindow setFrameAutosaveName:@"Altirra.Mac.FirmwareAudit"];
		NSView *content=mAuditWindow.contentView;
		NSScrollView *scroll=[[[NSScrollView alloc] initWithFrame:NSMakeRect(16,44,768,380)] autorelease]; scroll.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable; scroll.hasVerticalScroller=YES;
		mAuditTable=[[NSTableView alloc] initWithFrame:scroll.bounds]; mAuditTable.identifier=@"firmware.audit.table"; mAuditTable.dataSource=mDelegate; mAuditTable.delegate=mDelegate; mAuditTable.rowHeight=22;
		const char *ids[]={"type","name","size","crc","image"}; NSString *titles[]={@"Type",@"Known Firmware",@"Size",@"CRC32",@"Firmware Image"}; CGFloat widths[]={130,280,70,90,190};
		for(int i=0;i<5;++i) { NSTableColumn *col=[[[NSTableColumn alloc] initWithIdentifier:[NSString stringWithUTF8String:ids[i]]] autorelease]; col.title=titles[i]; col.width=widths[i]; col.editable=NO; [mAuditTable addTableColumn:col]; }
		scroll.documentView=mAuditTable; [content addSubview:scroll];
		mAuditStatus=[[NSTextField alloc] initWithFrame:NSMakeRect(16,15,768,20)]; mAuditStatus.editable=NO; mAuditStatus.bezeled=NO; mAuditStatus.drawsBackground=NO; [content addSubview:mAuditStatus];
		[mAuditWindow center];
	}
	void BuildAuditRows() {
		mAuditRows.clear();
		for(size_t i=0;;++i) { const ATKnownFirmware *known=ATFirmwareGetKnownByIndex(i); if(!known) break; mAuditRows.push_back({*known,i,{}}); }
		std::stable_sort(mAuditRows.begin(),mAuditRows.end(),[](const AuditRow& a,const AuditRow& b) {
			if(a.mKnown.mType!=b.mKnown.mType) {
				const wchar_t *an=ATTryGetFirmwareShortTypeName(a.mKnown.mType),*bn=ATTryGetFirmwareShortTypeName(b.mKnown.mType);
				if(!an) return bn!=nullptr;
				if(!bn) return false;
				const int cmp=vdwcsicmp(an,bn);
				if(cmp) return cmp<0;
			}
			return vdwcsicmp(a.mKnown.mpDesc,b.mKnown.mpDesc)<0;
		});
	}
	void UpdateAuditStatus() {
		if(!mAuditStatus) return;
		if(mWorker && mWorker->mKind==WorkerState::Kind::Audit) mAuditStatus.stringValue=[NSString stringWithFormat:@"Auditing… %u%%",mWorker->mProgress.load(std::memory_order_relaxed)];
		else mAuditStatus.stringValue=@"Audit complete";
	}
	void ShowScanSummary(uint32 recognized,uint32 existing) {
		if(mStatus && mAttached) mStatus.stringValue=[NSString stringWithFormat:@"Firmware images recognized: %u (%u already present)",recognized,existing];
	}
	void StartWorkerTimer() {
		if(mTimer) { [mTimer invalidate]; [mTimer release]; }
		mTimer=[[NSTimer timerWithTimeInterval:0.05 target:mDelegate selector:@selector(workerTick:) userInfo:nil repeats:YES] retain];
		for(NSRunLoopMode mode in @[NSRunLoopCommonModes,NSModalPanelRunLoopMode,NSDefaultRunLoopMode]) [NSRunLoop.mainRunLoop addTimer:mTimer forMode:mode];
	}
	void StopWorkerTimer() { if(mTimer) { [mTimer invalidate]; [mTimer release]; mTimer=nil; } }
	void DropPaths(NSArray<NSURL *> *urls) { vdrefptr<ATMacFirmwareCatalogImpl> pin(this); if(urls.count) { const VDStringW path=Wide(urls[0].path); try { ImportFile(path.c_str()); } catch(const MyError& error) { if(mAttached) ShowError(error); } } }
	bool EditFirmware(ATFirmwareInfo& info) {
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		if(!CanChange()) return false;
		mEditingInfo=&info; mEditorAccepted=false;
		CreateEditorWindow(info);
		if(!CanChange()) { DestroyEditorWindow(); mEditingInfo=nullptr; return false; }
		[NSApp runModalForWindow:mEditorWindow];
		const bool accepted=mEditorAccepted;
		DestroyEditorWindow();
		mEditingInfo=nullptr;
		return accepted && CanChange();
	}
	void CreateEditorWindow(const ATFirmwareInfo& info) {
		mEditorWindow=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,590,340) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO];
		mEditorWindow.title=@"Firmware Image Settings"; mEditorWindow.identifier=@"firmware.editor.window"; mEditorWindow.delegate=mDelegate; mEditorWindow.releasedWhenClosed=NO;
		NSView *content=mEditorWindow.contentView;
		AddLabel(content,@"Name",NSMakeRect(20,294,90,22));
		mEditorName=[[NSTextField alloc] initWithFrame:NSMakeRect(115,292,450,24)]; mEditorName.stringValue=String(info.mName.c_str()); mEditorName.identifier=@"firmware.editor.name"; [content addSubview:mEditorName];
		AddLabel(content,@"Path",NSMakeRect(20,256,90,22));
		mEditorPath=[[NSTextField alloc] initWithFrame:NSMakeRect(115,254,450,24)]; mEditorPath.stringValue=String(info.mPath.c_str()); mEditorPath.editable=NO; mEditorPath.selectable=YES; mEditorPath.identifier=@"firmware.editor.path"; [content addSubview:mEditorPath];
		AddLabel(content,@"Type",NSMakeRect(20,218,90,22));
		mEditorType=[TypePopup(content,@"firmware.editor.type",mDelegate,@selector(typeChanged:),NSMakeRect(115,216,240,26),false) retain];
		mEditorTypeLabel=[[NSTextField alloc] initWithFrame:NSMakeRect(365,218,200,22)]; mEditorTypeLabel.editable=NO; mEditorTypeLabel.bezeled=NO; mEditorTypeLabel.drawsBackground=NO; mEditorTypeLabel.identifier=@"firmware.editor.typevalue"; [content addSubview:mEditorTypeLabel];
		SelectType(mEditorType,info.mType);
		UpdateEditorTypeLabel();
		AddLabel(content,@"CRC32",NSMakeRect(20,180,90,22));
		mEditorCRC=[[NSTextField alloc] initWithFrame:NSMakeRect(115,178,180,24)]; mEditorCRC.editable=NO; mEditorCRC.identifier=@"firmware.editor.crc"; mEditorCRC.stringValue=CalculateCRC(info.mPath); [content addSubview:mEditorCRC];
		mEditorInvert=[[NSButton alloc] initWithFrame:NSMakeRect(115,130,450,25)]; mEditorInvert.buttonType=NSButtonTypeSwitch; mEditorInvert.title=@"OPTION key inverted (hold to enable BASIC)"; mEditorInvert.identifier=@"firmware.editor.invertoption"; [content addSubview:mEditorInvert];
		mEditorInvert.state=(info.mFlags&kATFirmwareFlags_InvertOPTION)?NSControlStateValueOn:NSControlStateValueOff;
		Button(content,@"Cancel",@"firmware.editor.cancel",mDelegate,@selector(cancelEditor:),NSMakeRect(380,18,85,27)).keyEquivalent=@"\033";
		Button(content,@"OK",@"firmware.editor.ok",mDelegate,@selector(commitEditor:),NSMakeRect(475,18,90,27)).keyEquivalent=@"\r";
		UpdateEditorOptions(); [mEditorWindow center]; [mEditorWindow makeKeyAndOrderFront:nil]; [NSApp activateIgnoringOtherApps:YES];
	}
	static void AddLabel(NSView *view,NSString *title,NSRect frame) {
		NSTextField *label=[NSTextField labelWithString:title]; label.frame=frame; [view addSubview:label];
	}
	static NSString *CalculateCRC(const VDStringW& path) {
		try { VDFile file(path.c_str()); const sint64 length=file.size(); if(length<0 || length>4*1024*1024) return @""; vdblock<uint8> bytes((uint32)length); if(length) file.read(bytes.data(),(uint32)length); return [NSString stringWithFormat:@"%08X",VDCRCTable::CRC32.CRC(bytes.data(),(uint32)length)]; } catch(...) { return @""; }
	}
	static void SelectType(NSPopUpButton *popup,ATFirmwareType type) {
		SetMenuType(popup.menu,type);
	}
	static void SetMenuType(NSMenu *menu,ATFirmwareType type) {
		if(!menu) return;
		for(NSMenuItem *heading in menu.itemArray) {
			if([heading.representedObject isKindOfClass:NSNumber.class]) heading.state=[heading.representedObject unsignedIntValue]==(uint32)type?NSControlStateValueOn:NSControlStateValueOff;
			for(NSMenuItem *item in heading.submenu.itemArray) if([item.representedObject isKindOfClass:NSNumber.class]) item.state=[item.representedObject unsignedIntValue]==(uint32)type?NSControlStateValueOn:NSControlStateValueOff;
		}
	}
	void UpdateEditorTypeLabel() {
		if(!mEditorTypeLabel || !mEditingInfo) return;
		const wchar_t *name=ATTryGetFirmwareLongTypeName(mEditingInfo->mType);
		mEditorTypeLabel.stringValue=name?String(name):@"No type selected";
	}
	void UpdateEditorOptions() {
		if(!mEditorInvert || !mEditingInfo) return;
		const bool hasOption=mEditingInfo->mType==kATFirmwareType_KernelXL || mEditingInfo->mType==kATFirmwareType_KernelXEGS;
		mEditorInvert.hidden=!hasOption; mEditorInvert.enabled=hasOption;
	}
	void CommitEditor() {
		vdrefptr<ATMacFirmwareCatalogImpl> pin(this);
		if(!mEditingInfo || !CanChange()) return;
		ATFirmwareInfo candidate=*mEditingInfo;
		candidate.mName=Wide(mEditorName.stringValue);
		if(candidate.mType==kATFirmwareType_Unknown) {
			ShowValidation(@"The firmware type has not been set."); return;
		}
		if(candidate.mType==kATFirmwareType_KernelXL || candidate.mType==kATFirmwareType_KernelXEGS) candidate.mFlags=mEditorInvert.state==NSControlStateValueOn?kATFirmwareFlags_InvertOPTION:0;
		else candidate.mFlags=0;
		*mEditingInfo=std::move(candidate); mEditorAccepted=true; [NSApp stopModal]; [mEditorWindow orderOut:nil];
	}
	void CancelEditor() { vdrefptr<ATMacFirmwareCatalogImpl> pin(this); mEditorAccepted=false; if(mEditorWindow) { if(NSApp.modalWindow==mEditorWindow) [NSApp stopModal]; [mEditorWindow orderOut:nil]; } }
	void ShowValidation(NSString *text) { NSAlert *alert=[[[NSAlert alloc] init] autorelease]; alert.messageText=@"Check the entered values"; alert.informativeText=text; [alert addButtonWithTitle:@"OK"]; [alert runModal]; }
	void DestroyEditorWindow() {
		if(mEditorWindow) { ClearViewTargets(mEditorWindow.contentView); mEditorWindow.delegate=nil; [mEditorWindow orderOut:nil]; [mEditorWindow close]; [mEditorWindow release]; mEditorWindow=nil; }
		[mEditorName release]; mEditorName=nil; [mEditorPath release]; mEditorPath=nil; [mEditorType release]; mEditorType=nil; [mEditorTypeLabel release]; mEditorTypeLabel=nil; [mEditorCRC release]; mEditorCRC=nil; [mEditorInvert release]; mEditorInvert=nil;
		mEditingInfo=nullptr;
	}

	ATFirmwareManager *mManager=nullptr;
	ATMacFirmwareCatalogHostServices mHost;
	bool mAttached=false;
	ATMacFirmwareCatalogDelegate *mDelegate=nil;
	NSWindow *mWindow=nil;
	ATMacFirmwareDropTable *mTable=nil;
	NSPopUpButton *mFilter=nil;
	NSTextField *mFilterLabel=nil;
	NSTableColumn *mTypeColumn=nil;
	NSTextField *mStatus=nil;
	NSButton *mAdd=nil,*mRemove=nil,*mSettings=nil,*mScan=nil,*mDefault=nil,*mSpecific=nil,*mAudit=nil,*mClear=nil,*mCancelWork=nil;
	ATFirmwareType mFilterType=kATFirmwareType_Unknown;
	sint32 mSelectedRow=-1;
	std::vector<CatalogRow> mRows;
	NSWindow *mEditorWindow=nil;
	NSTextField *mEditorName=nil,*mEditorPath=nil,*mEditorCRC=nil;
	NSPopUpButton *mEditorType=nil;
	NSTextField *mEditorTypeLabel=nil;
	NSButton *mEditorInvert=nil;
	ATFirmwareInfo *mEditingInfo=nullptr;
	bool mEditorAccepted=false;
	NSWindow *mAuditWindow=nil;
	NSTableView *mAuditTable=nil;
	NSTextField *mAuditStatus=nil;
	std::vector<AuditRow> mAuditRows;
	std::shared_ptr<WorkerState> mWorker;
	std::shared_ptr<WorkerState> mRetiredWorker;
	NSTimer *mTimer=nil;
};

@implementation ATMacFirmwareDropTable
-(NSDragOperation)draggingEntered:(id<NSDraggingInfo>)sender { return NSDragOperationCopy; }
-(BOOL)performDragOperation:(id<NSDraggingInfo>)sender {
	NSArray<NSURL *> *urls=[sender.draggingPasteboard readObjectsForClasses:@[NSURL.class] options:@{NSPasteboardURLReadingFileURLsOnlyKey:@YES}];
	if(!urls.count || !owner) return NO;
	owner->DropPaths(urls); return YES;
}
@end

@implementation ATMacFirmwareCatalogDelegate
-(void)addFirmware:(id)sender { [self retain]; ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->AddFromPanel(); } [self release]; }
-(void)removeFirmware:(id)sender { [self retain]; ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->RemoveSelected(); } [self release]; }
-(void)editSettings:(id)sender { [self retain]; ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->EditSelected(); } [self release]; }
-(void)scanFirmware:(id)sender { [self retain]; ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->StartScanFromPanel(); } [self release]; }
-(void)setDefault:(id)sender { [self retain]; ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->SetDefaultSelected(); } [self release]; }
-(void)setSpecific:(id)sender { [self retain]; ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->ApplySpecific((NSMenuItem *)sender); } [self release]; }
-(void)showSpecific:(id)sender { [self retain]; ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->ShowSpecificMenu((NSButton *)sender); } [self release]; }
-(void)clearSpecific:(id)sender { [self retain]; ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->ApplySpecific((NSMenuItem *)sender); } [self release]; }
-(void)auditFirmware:(id)sender { [self retain]; ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->ShowAudit(); } [self release]; }
-(void)clearFirmware:(id)sender { [self retain]; ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->ClearAll(); } [self release]; }
-(void)done:(id)sender { [self retain]; ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->Hide(); } [self release]; }
-(void)cancelWork:(id)sender { [self retain]; ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->CancelWork(); } [self release]; }
-(void)filterChanged:(id)sender { [self retain]; ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->FilterMenuItem([sender isKindOfClass:NSMenuItem.class]?(NSMenuItem *)sender:((NSPopUpButton *)sender).selectedItem); } [self release]; }
-(void)typeChanged:(id)sender { [self retain]; ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->TypeMenuItem([sender isKindOfClass:NSMenuItem.class]?(NSMenuItem *)sender:((NSPopUpButton *)sender).selectedItem); } [self release]; }
-(void)commitEditor:(id)sender { [self retain]; ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->CommitEditor(); } [self release]; }
-(void)cancelEditor:(id)sender { [self retain]; ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->CancelEditor(); } [self release]; }
-(void)updateEditorOptions:(id)sender { [self retain]; ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->UpdateEditorOptions(); } [self release]; }
-(void)menuNeedsUpdate:(NSMenu *)menu { [self retain]; ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->WorkerTick(); } [self release]; }
-(void)workerTick:(NSTimer *)timer { [self retain]; ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->WorkerTick(); } [self release]; }
-(NSInteger)numberOfRowsInTableView:(NSTableView *)tableView { ATMacFirmwareCatalogImpl *target=owner; if(!target) return 0; vdrefptr<ATMacFirmwareCatalogImpl> pin(target); return target->RowCount(tableView); }
-(id)tableView:(NSTableView *)tableView objectValueForTableColumn:(NSTableColumn *)column row:(NSInteger)row { ATMacFirmwareCatalogImpl *target=owner; if(!target) return @""; vdrefptr<ATMacFirmwareCatalogImpl> pin(target); return target->CellValue(tableView,column,row); }
-(BOOL)tableView:(NSTableView *)tableView shouldEditTableColumn:(NSTableColumn *)column row:(NSInteger)row { ATMacFirmwareCatalogImpl *target=owner; if(!target) return NO; vdrefptr<ATMacFirmwareCatalogImpl> pin(target); return target->CanEditRow(tableView,column,row); }
-(void)tableView:(NSTableView *)tableView setObjectValue:(id)value forTableColumn:(NSTableColumn *)column row:(NSInteger)row { ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->RenameRow(row,value); } }
-(void)tableViewSelectionDidChange:(NSNotification *)notification { ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->SelectRow(target->mTable.selectedRow); } }
-(BOOL)windowShouldClose:(NSWindow *)window {
	ATMacFirmwareCatalogImpl *target=owner;
	if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); if(window==target->mEditorWindow) target->CancelEditor(); else if(window==target->mAuditWindow) { target->CancelWork(); [window orderOut:nil]; } else target->Hide(); }
	return NO;
}
-(void)windowWillClose:(NSNotification *)notification { ATMacFirmwareCatalogImpl *target=owner; if(target) { vdrefptr<ATMacFirmwareCatalogImpl> pin(target); target->CancelWork(); } }
@end

vdrefptr<ATMacFirmwareCatalog> ATCreateMacFirmwareCatalog() { return vdmakerefptr(new ATMacFirmwareCatalogImpl); }
