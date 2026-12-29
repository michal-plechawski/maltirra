// Exercise the real AppKit firmware catalog, editor and scan actions.
#import <AppKit/AppKit.h>
#include <firmwarecatalog_macos.h>
#include <firmwaremanager.h>
#include <firmwaredetect.h>
#include <at/attest/portabletest.h>
#include <vd2/system/Error.h>
#include <vd2/system/file.h>
#include <vd2/system/filesys.h>
#include <vd2/system/process.h>
#include <vd2/system/registrymemory.h>
#include <vd2/system/strutil.h>
#include <vd2/system/time.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {
struct RegistryScope {
	IVDRegistryProvider *mpPrevious = VDGetRegistryProvider();
	VDStringA mPreviousKey {VDRegistryAppKey::getDefaultKey()};
	VDRegistryProviderMemory mProvider;
	RegistryScope() { VDSetRegistryProvider(&mProvider); VDRegistryAppKey::setDefaultKey("FirmwareCatalogNativeTests"); }
	~RegistryScope() { VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mpPrevious); }
};

struct TempDirectory {
	VDStringW mPath;
	TempDirectory() {
		static uint32 serial = 0;
		VDStringW name;
		name.sprintf(L"altirra-firmware-catalog-%u-%llu-%u", static_cast<unsigned>(VDGetCurrentProcessId()),
			static_cast<unsigned long long>(VDGetCurrentTick64()), ++serial);
		mPath = VDGetFullPath(name.c_str());
		VDCreateDirectory(mPath.c_str());
	}
	~TempDirectory() {
		try {
			VDDirectoryIterator it(VDMakePath(mPath.c_str(), L"*.*").c_str());
			while(it.Next()) {
				if(it.IsDirectory()) VDRemoveDirectory(it.GetFullPath().c_str());
				else VDRemoveFile(it.GetFullPath().c_str());
			}
			VDRemoveDirectory(mPath.c_str());
		} catch(...) {}
	}
	VDStringW FilePath(const wchar_t *name) const { return VDMakePath(mPath.c_str(), name); }
	void Write(const wchar_t *name, const std::vector<uint8>& bytes) const {
		const VDStringW path=FilePath(name);
		VDFile file(path.c_str(),nsVDFile::kWrite|nsVDFile::kCreateAlways);
		if(!bytes.empty()) file.write(bytes.data(),(long)bytes.size());
	}
};

uint32 RefCRC(const uint8 *p,size_t n) {
	uint32 crc=UINT32_C(0xFFFFFFFF);
	while(n--) { crc^=*p++; for(unsigned i=0;i<8;++i) crc=(crc>>1)^(UINT32_C(0xEDB88320)&(0-(crc&1))); }
	return ~crc;
}
bool ForgeCRC(std::vector<uint8>& data,size_t offset,uint32 target) {
	if(offset+4>data.size()) return false;
	const uint32 base=RefCRC(data.data(),data.size());
	std::array<uint32,32> basis{},selections{};
	for(uint32 bit=0;bit<32;++bit) {
		data[offset+bit/8]^=uint8(1u<<(bit&7)); const uint32 value0=RefCRC(data.data(),data.size())^base; data[offset+bit/8]^=uint8(1u<<(bit&7));
		uint32 value=value0,selection=UINT32_C(1)<<bit;
		for(int row=31;row>=0;--row) if(value&(UINT32_C(1)<<row)) { if(basis[row]) { value^=basis[row]; selection^=selections[row]; } else { basis[row]=value; selections[row]=selection; break; } }
	}
	uint32 value=target^base,selection=0;
	for(int row=31;row>=0;--row) if(value&(UINT32_C(1)<<row)) { if(!basis[row]) return false; value^=basis[row]; selection^=selections[row]; }
	if(value) return false;
	for(uint32 bit=0;bit<32;++bit) if(selection&(UINT32_C(1)<<bit)) data[offset+bit/8]^=uint8(1u<<(bit&7));
	return RefCRC(data.data(),data.size())==target;
}
std::vector<uint8> KnownBasic() {
	for(size_t i=0;const ATKnownFirmware *known=ATFirmwareGetKnownByIndex(i);++i) if(known->mType==kATFirmwareType_Basic && known->mSpecificType==kATSpecificFirmwareType_BASICRevA) {
		std::vector<uint8> data(known->mSize); return ForgeCRC(data,data.size()-4,known->mCRC)?data:std::vector<uint8>();
	}
	return {};
}
std::vector<uint8> KnownAt(size_t index) {
	const ATKnownFirmware *known=ATFirmwareGetKnownByIndex(index);
	if(!known) return {};
	std::vector<uint8> data(known->mSize);
	return ForgeCRC(data,data.size()-4,known->mCRC)?data:std::vector<uint8>();
}
void WriteLE16(uint8 *dst,uint16 value) { dst[0]=(uint8)value; dst[1]=(uint8)(value>>8); }
std::vector<uint8> TypeOnlyOS800() {
	std::vector<uint8> data(10*1024);
	for(int offset=0;offset<6;offset+=2) WriteLE16(data.data()+0x27FA+offset,0xD800);
	for(int device=0;device<0x50;device+=0x10) for(int handler=0;handler<12;handler+=2) WriteLE16(data.data()+0xC00+device+handler,0xD7FF);
	for(int vector=0xC50;vector<0xC80;vector+=3) { data[vector]=0x4C; WriteLE16(data.data()+vector+1,0xD800); }
	return data;
}

NSView *FindView(NSView *view,NSString *identifier) {
	if([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(NSView *found=FindView(child,identifier)) return found;
	return nil;
}
NSWindow *FindWindow(NSString *identifier) {
	for(NSWindow *window in NSApp.windows) if(window.isVisible && [window.identifier isEqualToString:identifier]) return window;
	return nil;
}
NSButton *Button(NSView *root,NSString *identifier) { NSView *view=FindView(root,identifier); return [view isKindOfClass:NSButton.class]?(NSButton *)view:nil; }
bool Click(NSView *root,NSString *identifier) { NSButton *button=Button(root,identifier); if(!button||!button.enabled) return false; [button performClick:nil]; return true; }
void AddModalTimer(NSTimer *timer) {
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSModalPanelRunLoopMode];
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSDefaultRunLoopMode];
}
bool ViewContainsText(NSView *view,NSString *text) {
	if([view isKindOfClass:NSTextField.class] && [((NSTextField *)view).stringValue containsString:text]) return true;
	for(NSView *child in view.subviews) if(ViewContainsText(child,text)) return true;
	return false;
}
NSButton *FindButtonWithTitle(NSView *view,NSString *title);
bool ModalContainsMessage(NSString *text) {
	NSWindow *window=NSApp.modalWindow;
	return window && ViewContainsText(window.contentView,text);
}
void DismissCurrentModal() {
	NSWindow *window=NSApp.modalWindow;
	if(window) {
		if(NSButton *cancel=FindButtonWithTitle(window.contentView,@"Cancel")) [cancel performClick:nil];
		else if(NSButton *ok=FindButtonWithTitle(window.contentView,@"OK")) [ok performClick:nil];
		else [NSApp abortModal];
	}
}
class ScopedModalTimer {
public:
	ScopedModalTimer(std::function<void()> tick,std::function<void()> timeout,double interval=0.01) : mpState(std::make_shared<State>(std::move(tick),std::move(timeout))) {
		auto state=mpState;
		mpTimer=[[NSTimer timerWithTimeInterval:interval repeats:YES block:^(NSTimer *timer) {
			if(std::chrono::steady_clock::now()>=state->mDeadline) {
				state->mbTimedOut=true;
				if(state->mTimeout) state->mTimeout();
				[timer invalidate];
				return;
			}
			if(state->mTick) state->mTick();
		}] retain];
		AddModalTimer(mpTimer);
	}
	~ScopedModalTimer() { [mpTimer invalidate]; [mpTimer release]; }
	void Stop() { [mpTimer invalidate]; }
	bool TimedOut() const { return mpState->mbTimedOut; }
private:
	struct State {
		State(std::function<void()> tick,std::function<void()> timeout) : mTick(std::move(tick)),mTimeout(std::move(timeout)) {}
		std::function<void()> mTick;
		std::function<void()> mTimeout;
		std::chrono::steady_clock::time_point mDeadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
		bool mbTimedOut=false;
	};
	std::shared_ptr<State> mpState;
	NSTimer *mpTimer=nil;
};
bool PumpUntil(const std::function<bool()>& predicate,uint32 timeoutMs=5000) {
	const auto end=std::chrono::steady_clock::now()+std::chrono::milliseconds(timeoutMs);
	while(std::chrono::steady_clock::now()<end) {
		if(predicate()) return true;
		[[NSRunLoop currentRunLoop] runMode:NSRunLoopCommonModes beforeDate:[NSDate dateWithTimeIntervalSinceNow:0.005]];
		[[NSRunLoop currentRunLoop] runMode:NSDefaultRunLoopMode beforeDate:[NSDate dateWithTimeIntervalSinceNow:0.005]];
	}
	return predicate();
}

struct CatalogFixture {
	RegistryScope mRegistry;
	ATFirmwareManager mManager;
	vdrefptr<ATMacFirmwareCatalog> mCatalog=ATCreateMacFirmwareCatalog();
	bool mCanChange=true;
	uint32 mChanged=0;
	CatalogFixture() {
		[NSApplication sharedApplication];
		ATMacFirmwareCatalogHostServices host;
		host.mbAllowFilePanels=false; host.mbPersistPreferences=false;
		host.mpRunMachineAction=[](const vdfunction<void()>& action) { action(); };
		host.mpCanChange=[this] { return mCanChange; };
		host.mpConfigurationChanged=[this] { ++mChanged; };
		mCatalog->Attach(mManager,host);
	}
	~CatalogFixture() { if(mCatalog) { mCatalog->CancelWork(); mCatalog->Detach(); } }
	void Show() { mCatalog->Show(); }
	NSWindow *Window() const { return (NSWindow *)mCatalog->GetWindowHandle(); }
};

ATFirmwareInfo AddRecord(ATFirmwareManager& manager,const wchar_t *path,const wchar_t *name,ATFirmwareType type,uint32 flags=0) {
	ATFirmwareInfo info{}; info.mPath=path; info.mName=name; info.mType=type; info.mFlags=flags; info.mbVisible=true;
	manager.AddFirmware(info); info.mId=ATGetFirmwareIdFromPath(path); return info;
}
bool TableHasText(NSTableView *table,NSString *needle) {
	if(!table) return false;
	for(NSInteger row=0;row<table.numberOfRows;++row) for(NSInteger col=0;col<table.numberOfColumns;++col) {
		id value=[table.dataSource tableView:table objectValueForTableColumn:table.tableColumns[(NSUInteger)col] row:row];
		if([value isKindOfClass:NSString.class] && [value containsString:needle]) return true;
	}
	return false;
}
NSInteger FindTableRow(NSTableView *table,NSString *needle) {
	if(!table) return -1;
	for(NSInteger row=0;row<table.numberOfRows;++row) for(NSTableColumn *column in table.tableColumns) {
		id value=[table.dataSource tableView:table objectValueForTableColumn:column row:row];
		if([value isKindOfClass:NSString.class] && [value containsString:needle]) return row;
	}
	return -1;
}
void SelectRow(NSTableView *table,NSInteger row) {
	if(table && row>=0 && row<table.numberOfRows) [table selectRowIndexes:[NSIndexSet indexSetWithIndex:(NSUInteger)row] byExtendingSelection:NO];
}
NSButton *FindButtonWithTitle(NSView *view,NSString *title) {
	if([view isKindOfClass:NSButton.class] && [((NSButton *)view).title isEqualToString:title]) return (NSButton *)view;
	for(NSView *child in view.subviews) if(NSButton *found=FindButtonWithTitle(child,title)) return found;
	return nil;
}
NSMenuItem *FindMenuItem(NSMenu *menu,uint32 represented) {
	for(NSMenuItem *item in menu.itemArray) {
		if([item.representedObject isKindOfClass:NSNumber.class] && [item.representedObject unsignedIntValue]==represented) return item;
		if(item.submenu) if(NSMenuItem *found=FindMenuItem(item.submenu,represented)) return found;
	}
	return nil;
}
bool SendMenuItem(NSMenuItem *item) { return item && item.target && item.action && [NSApp sendAction:item.action to:item.target from:item]; }
bool SelectFilter(NSTableView *table,NSPopUpButton *filter,uint32 type) {
	NSMenuItem *item=FindMenuItem(filter.menu,type);
	if(!item) return false;
	return SendMenuItem(item);
}
bool SelectSpecific(NSView *root,uint32 choice) {
	struct MenuState { NSMenu *mpTracked=nullptr; bool mbSelected=false; };
	auto state=std::make_shared<MenuState>();
	id observer=[[NSNotificationCenter defaultCenter] addObserverForName:NSMenuDidBeginTrackingNotification object:nil queue:nil usingBlock:^(NSNotification *note) {
		NSMenu *menu=(NSMenu *)note.object;
		if([menu.title isEqualToString:@"Specific firmware"]) state->mpTracked=menu;
	}];
	ScopedModalTimer timer([state,choice] {
		NSMenu *tracked=state->mpTracked;
		if(!tracked || state->mbSelected) return;
		for(NSMenuItem *item in tracked.itemArray) if([item.representedObject isKindOfClass:NSDictionary.class] && [item.representedObject[@"specific"] unsignedIntValue]==choice) {
			const NSInteger index=[tracked indexOfItem:item];
			if(index>=0) { [tracked performActionForItemAtIndex:index]; state->mbSelected=true; [tracked cancelTracking]; }
			return;
		}
	},[state] { if(state->mpTracked) [state->mpTracked cancelTracking]; else DismissCurrentModal(); });
	NSButton *button=Button(root,@"firmware.catalog.specific");
	if(button) [button performClick:nil];
	const bool selected=state->mbSelected && !timer.TimedOut();
	[[NSNotificationCenter defaultCenter] removeObserver:observer];
	return button && selected;
}
}

bool ATTestAltirraFirmwareCatalogMacRowsAndFilters(ATPortableTestContext& context) {
	@autoreleasepool {
		CatalogFixture f; f.Show();
		NSWindow *window=f.Window();
		AT_PORTABLE_TEST_ASSERT(context,window && [window.identifier isEqualToString:@"firmware.catalog.window"]);
		NSTableView *table=(NSTableView *)FindView(window.contentView,@"firmware.catalog.table");
		AT_PORTABLE_TEST_ASSERT(context,table && table.numberOfRows>0 && table.numberOfColumns==3);
		AT_PORTABLE_TEST_ASSERT(context,TableHasText(table,@"(internal)"));
		AT_PORTABLE_TEST_ASSERT(context,TableHasText(table,@"No firmware"));
		ATFirmwareInfo hidden{};
		AT_PORTABLE_TEST_ASSERT(context,f.mManager.GetFirmwareInfo(kATFirmwareId_NoKernel,hidden) && !hidden.mbVisible);
		const VDStringA hiddenUTF8=VDTextWToU8(hidden.mName.c_str(),-1);
		AT_PORTABLE_TEST_ASSERT(context,!TableHasText(table,[NSString stringWithUTF8String:hiddenUTF8.c_str()]));
		const NSInteger builtinRow=FindTableRow(table,@"(internal)");
		AT_PORTABLE_TEST_ASSERT(context,builtinRow>=0);
		SelectRow(table,builtinRow);
		AT_PORTABLE_TEST_ASSERT(context,!Button(window.contentView,@"firmware.catalog.remove").enabled && !Button(window.contentView,@"firmware.catalog.settings").enabled);
		AT_PORTABLE_TEST_ASSERT(context,Button(window.contentView,@"firmware.catalog.default").enabled);
		const ATFirmwareInfo custom=AddRecord(f.mManager,L"firmware-filter-basic.rom",L"Filter BASIC",kATFirmwareType_Basic);
		f.mCatalog->Refresh();
		NSPopUpButton *filter=(NSPopUpButton *)FindView(window.contentView,@"firmware.catalog.filter");
		AT_PORTABLE_TEST_ASSERT(context,filter && SelectFilter(table,filter,(uint32)kATFirmwareType_Basic));
		AT_PORTABLE_TEST_ASSERT(context,TableHasText(table,@"Filter BASIC") && !TableHasText(table,@"No firmware"));
		for(NSInteger row=0;row<table.numberOfRows;++row) {
			id type=[table.dataSource tableView:table objectValueForTableColumn:table.tableColumns[1] row:row];
			AT_PORTABLE_TEST_ASSERT(context,[type isEqual:@"BASIC"]);
		}
		AT_PORTABLE_TEST_ASSERT(context,custom.mId>=kATFirmwareId_Custom);
		return true;
	}
}

bool ATTestAltirraFirmwareCatalogMacImportAndEditor(ATPortableTestContext& context) {
	@autoreleasepool {
		CatalogFixture f; TempDirectory files; f.Show();
		const auto bytes=KnownBasic(); AT_PORTABLE_TEST_ASSERT(context,!bytes.empty());
		files.Write(L"known-basic.rom",bytes);
		bool acted=false; bool editorHadReadOnlyPath=false; bool crcMatched=false;
		ScopedModalTimer timer([&] {
			NSWindow *editor=FindWindow(@"firmware.editor.window");
			if(!editor||acted) return;
			acted=true;
			NSTextField *path=(NSTextField *)FindView(editor.contentView,@"firmware.editor.path");
			NSTextField *crc=(NSTextField *)FindView(editor.contentView,@"firmware.editor.crc");
			editorHadReadOnlyPath=path && !path.isEditable;
			crcMatched=crc && [crc.stringValue isEqualToString:[NSString stringWithFormat:@"%08X",RefCRC(bytes.data(),bytes.size())]];
			Click(editor.contentView,@"firmware.editor.ok");
		},[] { DismissCurrentModal(); });
		const bool result=f.mCatalog->ImportFile(files.FilePath(L"known-basic.rom").c_str());
		AT_PORTABLE_TEST_ASSERT(context,result && !timer.TimedOut() && acted && editorHadReadOnlyPath && crcMatched);
		ATFirmwareInfo info{}; const uint64 id=ATGetFirmwareIdFromPath(files.FilePath(L"known-basic.rom").c_str());
		AT_PORTABLE_TEST_ASSERT(context,f.mManager.GetFirmwareInfo(id,info) && info.mType==kATFirmwareType_Basic && info.mName==L"Atari BASIC rev. A");
		AT_PORTABLE_TEST_ASSERT(context,f.mManager.GetSpecificFirmware(kATSpecificFirmwareType_BASICRevA)==id);
		return true;
	}
}

bool ATTestAltirraFirmwareCatalogMacManualCancelAndValidation(ATPortableTestContext& context) {
	@autoreleasepool {
		CatalogFixture f; TempDirectory files; f.Show();
		std::vector<uint8> unknown(8192); for(size_t i=0;i<unknown.size();++i) unknown[i]=uint8(i*37+11);
		files.Write(L"manual.rom",unknown);
		bool clickedInvalidOK=false; bool validationDismissed=false; bool cancelled=false;
		ScopedModalTimer timer([&] {
			if(ModalContainsMessage(@"The firmware type has not been set.")) {
				validationDismissed=true;
				NSWindow *modal=NSApp.modalWindow;
				if(NSButton *button=FindButtonWithTitle(modal.contentView,@"OK")) [button performClick:nil];
				return;
			}
			NSWindow *editor=FindWindow(@"firmware.editor.window"); if(!editor) return;
			if(!clickedInvalidOK) {
				clickedInvalidOK=true;
				// Let this timer return before OK opens a nested validation alert.
				// The timer can then observe and dismiss that alert.
				dispatch_async(dispatch_get_main_queue(), ^{ Click(editor.contentView,@"firmware.editor.ok"); });
				return;
			}
			if(validationDismissed && !cancelled) { cancelled=true; Click(editor.contentView,@"firmware.editor.cancel"); }
		},[] { DismissCurrentModal(); });
		const bool result=f.mCatalog->ImportFile(files.FilePath(L"manual.rom").c_str()); timer.Stop();
		ATFirmwareInfo info{};
		AT_PORTABLE_TEST_ASSERT(context,!result);
		AT_PORTABLE_TEST_ASSERT(context,!timer.TimedOut());
		AT_PORTABLE_TEST_ASSERT(context,clickedInvalidOK);
		AT_PORTABLE_TEST_ASSERT(context,validationDismissed);
		AT_PORTABLE_TEST_ASSERT(context,cancelled);
		AT_PORTABLE_TEST_ASSERT(context,!f.mManager.GetFirmwareInfo(ATGetFirmwareIdFromPath(files.FilePath(L"manual.rom").c_str()),info));
		bool committed=false; bool selectedType=false; bool inverted=false;
		ScopedModalTimer commitTimer([&] {
			NSWindow *editor=FindWindow(@"firmware.editor.window"); if(!editor||committed) return;
			NSTextField *name=(NSTextField *)FindView(editor.contentView,@"firmware.editor.name");
			if(name) name.stringValue=@"Manually classified XL ROM";
			NSPopUpButton *type=(NSPopUpButton *)FindView(editor.contentView,@"firmware.editor.type");
			NSMenuItem *xl=type?FindMenuItem(type.menu,(uint32)kATFirmwareType_KernelXL):nil;
			if(xl) { selectedType=SendMenuItem(xl); }
			NSButton *invert=Button(editor.contentView,@"firmware.editor.invertoption");
			if(invert) { invert.state=NSControlStateValueOn; inverted=true; }
			committed=Click(editor.contentView,@"firmware.editor.ok");
		},[] { DismissCurrentModal(); });
		const bool committedResult=f.mCatalog->ImportFile(files.FilePath(L"manual.rom").c_str()); commitTimer.Stop();
		const uint64 manualId=ATGetFirmwareIdFromPath(files.FilePath(L"manual.rom").c_str());
		AT_PORTABLE_TEST_ASSERT(context,committedResult);
		AT_PORTABLE_TEST_ASSERT(context,!commitTimer.TimedOut());
		AT_PORTABLE_TEST_ASSERT(context,committed);
		AT_PORTABLE_TEST_ASSERT(context,selectedType);
		AT_PORTABLE_TEST_ASSERT(context,inverted);
		AT_PORTABLE_TEST_ASSERT(context,f.mManager.GetFirmwareInfo(manualId,info) && info.mName==L"Manually classified XL ROM" && info.mType==kATFirmwareType_KernelXL && info.mFlags==kATFirmwareFlags_InvertOPTION);
		const auto typeOnly=TypeOnlyOS800(); files.Write(L"type-only.rom",typeOnly);
		bool typeOnlyCommitted=false; bool typeOnlyDetected=false;
		ScopedModalTimer typeOnlyTimer([&] {
			NSWindow *editor=FindWindow(@"firmware.editor.window"); if(!editor||typeOnlyCommitted) return;
			NSPopUpButton *type=(NSPopUpButton *)FindView(editor.contentView,@"firmware.editor.type");
			NSTextField *typeValue=(NSTextField *)FindView(editor.contentView,@"firmware.editor.typevalue");
			typeOnlyDetected=type && typeValue && [typeValue.stringValue isEqualToString:@"400/800 OS-B"];
			typeOnlyCommitted=Click(editor.contentView,@"firmware.editor.ok");
		},[] { DismissCurrentModal(); });
		const bool typeOnlyResult=f.mCatalog->ImportFile(files.FilePath(L"type-only.rom").c_str()); typeOnlyTimer.Stop();
		const uint64 typeOnlyId=ATGetFirmwareIdFromPath(files.FilePath(L"type-only.rom").c_str());
		AT_PORTABLE_TEST_ASSERT(context,typeOnlyResult && !typeOnlyTimer.TimedOut() && typeOnlyCommitted && typeOnlyDetected);
		AT_PORTABLE_TEST_ASSERT(context,f.mManager.GetFirmwareInfo(typeOnlyId,info) && info.mType==kATFirmwareType_Kernel800_OSB && info.mName==L"type-only");
		return true;
	}
}

bool ATTestAltirraFirmwareCatalogMacBlankConfirmation(ATPortableTestContext& context) {
	@autoreleasepool {
		CatalogFixture f; TempDirectory files; f.Show();
		files.Write(L"blank.rom",std::vector<uint8>(8192,0));
		bool acceptedBlank=false; bool editorCancelled=false;
		ScopedModalTimer timer([&] {
			if(ModalContainsMessage(@"The selected file is blank and has no firmware data. Use it anyway?")) {
				acceptedBlank=true;
				NSWindow *modal=NSApp.modalWindow;
				if(NSButton *button=FindButtonWithTitle(modal.contentView,@"Use It Anyway")) [button performClick:nil];
				return;
			}
			NSWindow *editor=FindWindow(@"firmware.editor.window");
			if(acceptedBlank && editor && !editorCancelled) { editorCancelled=true; Click(editor.contentView,@"firmware.editor.cancel"); }
		},[] { DismissCurrentModal(); });
		const bool result=f.mCatalog->ImportFile(files.FilePath(L"blank.rom").c_str());
		ATFirmwareInfo info{};
		AT_PORTABLE_TEST_ASSERT(context,!result && !timer.TimedOut() && acceptedBlank && editorCancelled && !f.mManager.GetFirmwareInfo(ATGetFirmwareIdFromPath(files.FilePath(L"blank.rom").c_str()),info));
		return true;
	}
}

bool ATTestAltirraFirmwareCatalogMacHostInvalidationDuringEditor(ATPortableTestContext& context) {
	@autoreleasepool {
		CatalogFixture f; TempDirectory files; f.Show();
		const ATFirmwareInfo existing=AddRecord(f.mManager,L"host-invalidation-existing.rom",L"Still Present",kATFirmwareType_Basic);
		f.mCatalog->Refresh();
		NSTableView *table=(NSTableView *)FindView(f.Window().contentView,@"firmware.catalog.table");
		SelectRow(table,FindTableRow(table,@"Still Present"));
		CatalogFixture *fixture=&f;
		std::vector<uint8> unknown(8192); for(size_t i=0;i<unknown.size();++i) unknown[i]=uint8(i*29+7);
		files.Write(L"host-invalidated.rom",unknown);
		bool invalidated=false; bool cancelled=false;
		ScopedModalTimer timer([&] {
			NSWindow *editor=FindWindow(@"firmware.editor.window");
			if(editor && !invalidated) {
				invalidated=true; fixture->mCanChange=false;
				cancelled=Click(editor.contentView,@"firmware.editor.cancel");
			}
		},[] { DismissCurrentModal(); });
		const bool result=f.mCatalog->ImportFile(files.FilePath(L"host-invalidated.rom").c_str());
		ATFirmwareInfo info{};
		AT_PORTABLE_TEST_ASSERT(context,!result && !timer.TimedOut() && invalidated && cancelled && !f.mManager.GetFirmwareInfo(ATGetFirmwareIdFromPath(files.FilePath(L"host-invalidated.rom").c_str()),info));
		AT_PORTABLE_TEST_ASSERT(context,Click(f.Window().contentView,@"firmware.catalog.default"));
		AT_PORTABLE_TEST_ASSERT(context,f.mManager.GetDefaultFirmware(kATFirmwareType_Basic)==0);
		AT_PORTABLE_TEST_ASSERT(context,f.mManager.GetFirmwareInfo(existing.mId,info));
		return true;
	}
}

bool ATTestAltirraFirmwareCatalogMacRenameDefaultsAndSpecific(ATPortableTestContext& context) {
	@autoreleasepool {
		CatalogFixture f; TempDirectory files; f.Show();
		const ATFirmwareInfo basic=AddRecord(f.mManager,files.FilePath(L"catalog-basic.rom").c_str(),L"Catalog BASIC",kATFirmwareType_Basic);
		f.mCatalog->Refresh();
		NSTableView *table=(NSTableView *)FindView(f.Window().contentView,@"firmware.catalog.table");
		AT_PORTABLE_TEST_ASSERT(context,table && TableHasText(table,@"Catalog BASIC"));
		const NSInteger initialRow=FindTableRow(table,@"Catalog BASIC");
		AT_PORTABLE_TEST_ASSERT(context,initialRow>=0);
		const NSInteger nameColumn=[table columnWithIdentifier:@"name"];
		[table editColumn:nameColumn row:initialRow withEvent:nil select:YES];
		NSTextView *fieldEditor=(NSTextView *)[table.window fieldEditor:YES forObject:table];
		AT_PORTABLE_TEST_ASSERT(context,fieldEditor!=nil);
		fieldEditor.string=@"Renamed BASIC";
		[table.window makeFirstResponder:table];
		f.mCatalog->Refresh();
		ATFirmwareInfo renamed{};
		AT_PORTABLE_TEST_ASSERT(context,f.mManager.GetFirmwareInfo(basic.mId,renamed) && renamed.mName==L"Renamed BASIC");
		SelectRow(table,FindTableRow(table,@"Renamed BASIC"));
		AT_PORTABLE_TEST_ASSERT(context,Click(f.Window().contentView,@"firmware.catalog.default"));
		AT_PORTABLE_TEST_ASSERT(context,f.mManager.GetDefaultFirmware(kATFirmwareType_Basic)==basic.mId);
		AT_PORTABLE_TEST_ASSERT(context,SelectSpecific(f.Window().contentView,kATSpecificFirmwareType_BASICRevA));
		AT_PORTABLE_TEST_ASSERT(context,f.mManager.GetSpecificFirmware(kATSpecificFirmwareType_BASICRevA)==basic.mId);
		AT_PORTABLE_TEST_ASSERT(context,SelectSpecific(f.Window().contentView,0));
		AT_PORTABLE_TEST_ASSERT(context,f.mManager.GetSpecificFirmware(kATSpecificFirmwareType_BASICRevA)==0);
		AT_PORTABLE_TEST_ASSERT(context,f.mChanged>0);
		SelectRow(table,FindTableRow(table,@"Renamed BASIC"));
		AT_PORTABLE_TEST_ASSERT(context,Click(f.Window().contentView,@"firmware.catalog.remove"));
		ATFirmwareInfo removed{};
		AT_PORTABLE_TEST_ASSERT(context,!f.mManager.GetFirmwareInfo(basic.mId,removed));
		return true;
	}
}

bool ATTestAltirraFirmwareCatalogMacClearAndBuiltins(ATPortableTestContext& context) {
	@autoreleasepool {
		CatalogFixture f; TempDirectory files; f.Show();
		const ATFirmwareInfo custom=AddRecord(f.mManager,files.FilePath(L"clearable.rom").c_str(),L"Clearable",kATFirmwareType_Basic);
		f.mCatalog->Refresh();
		// The native clear action is confirmation-gated; canceling its alert keeps every custom and built-in row.
		const uint64 builtin=kATFirmwareId_Basic_ATBasic;
		ATFirmwareInfo before{}; AT_PORTABLE_TEST_ASSERT(context,f.mManager.GetFirmwareInfo(custom.mId,before));
		AT_PORTABLE_TEST_ASSERT(context,f.mManager.GetFirmwareInfo(builtin,before));
		bool cancelled=false;
		ScopedModalTimer cancelTimer([&] {
			if(ModalContainsMessage(@"This will remove all non-built-in firmware entries. Are you sure?")) {
				NSWindow *modal=NSApp.modalWindow;
				if(NSButton *button=FindButtonWithTitle(modal.contentView,@"Cancel")) { [button performClick:nil]; cancelled=true; }
			}
		},[] { DismissCurrentModal(); });
		AT_PORTABLE_TEST_ASSERT(context,Click(f.Window().contentView,@"firmware.catalog.clear"));
		cancelTimer.Stop();
		AT_PORTABLE_TEST_ASSERT(context,!cancelTimer.TimedOut() && cancelled && f.mManager.GetFirmwareInfo(custom.mId,before) && f.mManager.GetFirmwareInfo(builtin,before));
		bool confirmed=false;
		ScopedModalTimer confirmTimer([&] {
			if(ModalContainsMessage(@"This will remove all non-built-in firmware entries. Are you sure?")) {
				NSWindow *modal=NSApp.modalWindow;
				if(NSButton *button=FindButtonWithTitle(modal.contentView,@"Remove")) { [button performClick:nil]; confirmed=true; }
			}
		},[] { DismissCurrentModal(); });
		AT_PORTABLE_TEST_ASSERT(context,Click(f.Window().contentView,@"firmware.catalog.clear"));
		confirmTimer.Stop();
		AT_PORTABLE_TEST_ASSERT(context,!confirmTimer.TimedOut() && confirmed && !f.mManager.GetFirmwareInfo(custom.mId,before) && f.mManager.GetFirmwareInfo(builtin,before));
		return true;
	}
}

bool ATTestAltirraFirmwareCatalogMacScanAndDetach(ATPortableTestContext& context) {
	@autoreleasepool {
		CatalogFixture f; TempDirectory files;
		const auto bytes=KnownBasic(); AT_PORTABLE_TEST_ASSERT(context,!bytes.empty()); files.Write(L"scan-basic.rom",bytes);
		f.mCatalog->ScanDirectory(files.mPath.c_str());
		AT_PORTABLE_TEST_ASSERT(context,PumpUntil([&] { return !f.mCatalog->IsBusy(); }));
		f.mCatalog->Refresh();
		ATFirmwareInfo info{};
		AT_PORTABLE_TEST_ASSERT(context,f.mManager.GetFirmwareInfo(ATGetFirmwareIdFromPath(files.FilePath(L"scan-basic.rom").c_str()),info));
		AT_PORTABLE_TEST_ASSERT(context,info.mType==kATFirmwareType_Basic);
		CatalogFixture detached; detached.Show();
		TempDirectory detachedFiles; detachedFiles.Write(L"detached-scan.rom",bytes);
		detached.mCatalog->ScanDirectory(detachedFiles.mPath.c_str());
		const uint64 detachedId=ATGetFirmwareIdFromPath(detachedFiles.FilePath(L"detached-scan.rom").c_str());
		AT_PORTABLE_TEST_ASSERT(context,Click(detached.Window().contentView,@"firmware.catalog.cancelwork"));
		detached.mCatalog->Detach();
		AT_PORTABLE_TEST_ASSERT(context,PumpUntil([&] { return !detached.mCatalog->IsBusy(); }));
		ATFirmwareInfo detachedInfo{};
		AT_PORTABLE_TEST_ASSERT(context,!detached.mManager.GetFirmwareInfo(detachedId,detachedInfo));
		return true;
	}
}

bool ATTestAltirraFirmwareCatalogMacAuditAndLifecycle(ATPortableTestContext& context) {
	@autoreleasepool {
		CatalogFixture f; TempDirectory files; f.Show();
		const auto bytes=KnownAt(0); AT_PORTABLE_TEST_ASSERT(context,!bytes.empty()); files.Write(L"audit-zero.rom",bytes);
		const ATFirmwareInfo info=AddRecord(f.mManager,files.FilePath(L"audit-zero.rom").c_str(),L"Audit Index Zero",kATFirmwareType_Kernel5200);
		size_t knownCount=0; while(ATFirmwareGetKnownByIndex(knownCount)) ++knownCount;
		AT_PORTABLE_TEST_ASSERT(context,knownCount>1);
		const ATKnownFirmware *lastKnown=ATFirmwareGetKnownByIndex(knownCount-1);
		std::vector<uint8> lastBytes(lastKnown->mSize);
		AT_PORTABLE_TEST_ASSERT(context,ForgeCRC(lastBytes,lastBytes.size()-4,lastKnown->mCRC));
		files.Write(L"audit-last.rom",lastBytes);
		const ATFirmwareInfo lastInfo=AddRecord(f.mManager,files.FilePath(L"audit-last.rom").c_str(),L"Audit Last Entry",lastKnown->mType);
		AT_PORTABLE_TEST_ASSERT(context,Click(f.Window().contentView,@"firmware.catalog.audit"));
		AT_PORTABLE_TEST_ASSERT(context,PumpUntil([] { return FindWindow(@"firmware.audit.window")!=nil; }));
		NSWindow *audit=FindWindow(@"firmware.audit.window");
		NSTableView *auditTable=(NSTableView *)FindView(audit.contentView,@"firmware.audit.table");
		AT_PORTABLE_TEST_ASSERT(context,auditTable && PumpUntil([&] { return TableHasText(auditTable,@"Audit Index Zero") && TableHasText(auditTable,@"Audit Last Entry"); }));
		AT_PORTABLE_TEST_ASSERT(context,!auditTable.tableColumns[0].editable && !auditTable.tableColumns[1].editable);
		NSButton *stale=Button(f.Window().contentView,@"firmware.catalog.add"); [stale retain];
		f.mCatalog->Detach(); f.mCanChange=false;
		[stale performClick:nil]; [stale release];
		ATFirmwareInfo stillPresent{};
		AT_PORTABLE_TEST_ASSERT(context,f.mManager.GetFirmwareInfo(info.mId,stillPresent) && f.mManager.GetFirmwareInfo(lastInfo.mId,stillPresent));
		return true;
	}
}
