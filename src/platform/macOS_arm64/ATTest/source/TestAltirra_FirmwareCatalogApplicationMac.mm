// Exercise firmware catalog actions through the production macOS application.
#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <debugtarget.h>
#include <firmwaremanager.h>
#include <at/atcpu/execstate.h>
#include <at/attest/portabletest.h>
#include <vd2/system/file.h>
#include <vd2/system/filesys.h>
#include <vd2/system/registrymemory.h>
#include <vd2/system/strutil.h>
#include <array>
#include <chrono>
#include <cstring>
#include <functional>
#include <vector>

namespace {
struct RegistryScope {
	IVDRegistryProvider *mpPrevious=VDGetRegistryProvider();
	VDStringA mPreviousKey {VDRegistryAppKey::getDefaultKey()};
	VDRegistryProviderMemory mProvider;
	RegistryScope() { VDSetRegistryProvider(&mProvider); VDRegistryAppKey::setDefaultKey("FirmwareCatalogApplicationNativeTests"); }
	~RegistryScope() { VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mpPrevious); }
};

struct AppFixture {
	RegistryScope mRegistry;
	vdrefptr<ATMacApplication> mpApp=ATCreateMacApplication();
	AppFixture() { [NSApplication sharedApplication]; }
	~AppFixture() { if(mpApp) mpApp->Destroy(); }
	void Create() {
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible=false; options.runTimer=false; options.persistPreferences=false; options.muted=true; options.allowFilePanels=false;
		mpApp->Create(options);
	}
	ATMacApplication& App() { return *mpApp; }
};

struct TempDirectory {
	NSString *mpPath=nil;
	TempDirectory() {
		mpPath=[[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString] copy];
		[NSFileManager.defaultManager createDirectoryAtPath:mpPath withIntermediateDirectories:YES attributes:nil error:nil];
	}
	~TempDirectory() { [NSFileManager.defaultManager removeItemAtPath:mpPath error:nil]; [mpPath release]; }
	VDStringW File(const wchar_t *leaf) const {
		const VDStringA utf8=VDTextWToU8(leaf,-1);
		NSString *path=[mpPath stringByAppendingPathComponent:[NSString stringWithUTF8String:utf8.c_str()]];
		return VDTextU8ToW(path.fileSystemRepresentation,-1);
	}
	bool Write(const wchar_t *leaf,const vdfastvector<uint8>& bytes) const {
		const VDStringW path=File(leaf);
		VDFile file;
		try { file.open(path.c_str(),nsVDFile::kWrite|nsVDFile::kCreateAlways); if(!bytes.empty()) file.write(bytes.data(),(long)bytes.size()); return true; }
		catch(...) { return false; }
	}
};

NSView *FindView(NSView *view,NSString *identifier) {
	if([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(NSView *found=FindView(child,identifier)) return found;
	return nil;
}
NSWindow *CatalogWindow(ATMacApplication& app) { return (NSWindow *)app.GetFirmwareCatalogUI().GetWindowHandle(); }
NSTableView *CatalogTable(ATMacApplication& app) { return (NSTableView *)FindView(CatalogWindow(app).contentView,@"firmware.catalog.table"); }
NSButton *FindButton(NSView *view,NSString *identifier) {
	NSView *candidate=FindView(view,identifier);
	return [candidate isKindOfClass:NSButton.class]?(NSButton *)candidate:nil;
}
bool Click(NSView *view,NSString *identifier) {
	NSButton *button=FindButton(view,identifier);
	if(!button || !button.enabled) return false;
	[button performClick:nil]; return true;
}
bool SelectCatalogName(ATMacApplication& app,NSString *name) {
	NSTableView *table=CatalogTable(app);
	if(!table) return false;
	for(NSInteger row=0;row<table.numberOfRows;++row) {
		id value=[table.dataSource tableView:table objectValueForTableColumn:table.tableColumns[0] row:row];
		if([value isKindOfClass:NSString.class] && [((NSString *)value) containsString:name]) {
			[table selectRowIndexes:[NSIndexSet indexSetWithIndex:(NSUInteger)row] byExtendingSelection:NO];
			return table.selectedRow==row;
		}
	}
	return false;
}
bool ResetOracle(ATMacApplication& app) {
	ATSimulator& sim=app.GetSimulator();
	return sim.TicksSinceColdReset()==0 && sim.GetCPU().GetPC()==0xFFFC && sim.GetCPU().GetInsnPC()==0xFFFC && (sim.GetCPU().GetP()&0x04);
}
bool SetPC(ATMacApplication& app,uint16 pc) {
	ATCPUExecState state{};
	auto *target=app.GetSimulator().GetDebugTarget();
	if(!target) return false;
	target->GetExecState(state); state.m6502.mPC=pc; target->SetExecState(state);
	return app.GetSimulator().GetCPU().GetPC()==pc;
}
uint64 AddFirmware(ATFirmwareManager& manager,TempDirectory& directory,const wchar_t *filename,const wchar_t *name,ATFirmwareType type,uint64 sourceId) {
	vdfastvector<uint8> bytes;
	if(!manager.LoadFirmware(sourceId,nullptr,0,0,nullptr,nullptr,&bytes) || bytes.empty() || !directory.Write(filename,bytes)) return 0;
	ATFirmwareInfo info{}; info.mPath=directory.File(filename); info.mName=name; info.mType=type; info.mbVisible=true; info.mbAutoselect=false;
	manager.AddFirmware(info);
	return ATGetFirmwareIdFromPath(info.mPath.c_str());
}
void RunModalTimer(NSTimer *timer) {
	for(NSRunLoopMode mode in @[NSRunLoopCommonModes,NSModalPanelRunLoopMode,NSDefaultRunLoopMode]) [[NSRunLoop mainRunLoop] addTimer:timer forMode:mode];
}
struct TimerScope {
	NSTimer *mpTimer=nil;
	explicit TimerScope(NSTimer *timer) : mpTimer([timer retain]) {}
	~TimerScope() { [mpTimer invalidate]; [mpTimer release]; }
};
}

bool ATTestAltirraFirmwareCatalogApplicationLifecycle(ATPortableTestContext& context) {
	@autoreleasepool {
		AppFixture f; f.Create(); auto& app=f.App();
		AT_PORTABLE_TEST_ASSERT(context,!app.GetFirmwareCatalogUI().IsVisible());
		app.ShowFirmwareCatalog();
		NSWindow *window=CatalogWindow(app);
		AT_PORTABLE_TEST_ASSERT(context,window && [window.identifier isEqualToString:@"firmware.catalog.window"] && app.GetFirmwareCatalogUI().IsVisible());
		AT_PORTABLE_TEST_ASSERT(context,Click(window.contentView,@"firmware.catalog.done") && !app.GetFirmwareCatalogUI().IsVisible());
		app.ShowFirmwareCatalog();
		AT_PORTABLE_TEST_ASSERT(context,app.GetFirmwareCatalogUI().IsVisible());
	}
	return true;
}

bool ATTestAltirraFirmwareCatalogActiveRemovalAndReset(ATPortableTestContext& context) {
	@autoreleasepool {
		AppFixture f; TempDirectory files; f.Create(); auto& app=f.App(); auto& manager=*app.GetSimulator().GetFirmwareManager();
		const uint64 kernel=AddFirmware(manager,files,L"active-kernel.rom",L"Active custom kernel",kATFirmwareType_KernelXL,kATFirmwareId_Kernel_LLEXL);
		const uint64 basic=AddFirmware(manager,files,L"active-basic.rom",L"Active custom BASIC",kATFirmwareType_Basic,kATFirmwareId_Basic_ATBasic);
		AT_PORTABLE_TEST_ASSERT(context,kernel && basic);
		AT_PORTABLE_TEST_ASSERT(context,app.SelectKernelFirmware(kernel) && app.SelectBASICFirmware(basic));
		AT_PORTABLE_TEST_ASSERT(context,app.GetSimulator().GetKernelId()==kernel && app.GetSimulator().GetBasicId()==basic);
		app.ShowFirmwareCatalog();
		AT_PORTABLE_TEST_ASSERT(context,SetPC(app,0x3456));
		AT_PORTABLE_TEST_ASSERT(context,SelectCatalogName(app,@"Active custom kernel") && Click(CatalogWindow(app).contentView,@"firmware.catalog.remove"));
		AT_PORTABLE_TEST_ASSERT(context,app.GetSimulator().GetKernelId()==0 && app.GetSimulator().GetBasicId()==basic && ResetOracle(app));
		AT_PORTABLE_TEST_ASSERT(context,SetPC(app,0x4567));
		AT_PORTABLE_TEST_ASSERT(context,SelectCatalogName(app,@"Active custom BASIC") && Click(CatalogWindow(app).contentView,@"firmware.catalog.remove"));
		AT_PORTABLE_TEST_ASSERT(context,app.GetSimulator().GetBasicId()==0 && ResetOracle(app));
		ATFirmwareInfo ignored{};
		AT_PORTABLE_TEST_ASSERT(context,!manager.GetFirmwareInfo(kernel,ignored) && !manager.GetFirmwareInfo(basic,ignored));
	}
	return true;
}

bool ATTestAltirraFirmwareCatalogRetagRepairAndTypedDefault(ATPortableTestContext& context) {
	@autoreleasepool {
		AppFixture f; TempDirectory files; f.Create(); auto& app=f.App(); auto& manager=*app.GetSimulator().GetFirmwareManager();
		const uint64 kernel=AddFirmware(manager,files,L"retag-kernel.rom",L"Retag active kernel",kATFirmwareType_KernelXL,kATFirmwareId_Kernel_LLEXL);
		AT_PORTABLE_TEST_ASSERT(context,kernel && app.SelectKernelFirmware(kernel));
		manager.SetDefaultFirmware(kATFirmwareType_KernelXL,kernel);
		app.ShowFirmwareCatalog();
		AT_PORTABLE_TEST_ASSERT(context,SelectCatalogName(app,@"Retag active kernel"));
		AT_PORTABLE_TEST_ASSERT(context,SetPC(app,0x5678));
		__block bool changedType=false,accepted=false,timedOut=false;
		const auto timerStart=std::chrono::steady_clock::now();
		NSTimer *timer=[NSTimer timerWithTimeInterval:0.005 repeats:YES block:^(NSTimer *t) {
			NSWindow *editor=nil; for(NSWindow *candidate in NSApp.windows) if([candidate.identifier isEqualToString:@"firmware.editor.window"]) { editor=candidate; break; }
			if(accepted || timedOut) return;
			if(editor && std::chrono::steady_clock::now()-timerStart>std::chrono::seconds(5)) {
				timedOut=true; Click(editor.contentView,@"firmware.editor.cancel"); [t invalidate]; return;
			}
			if(!editor) return;
			NSPopUpButton *popup=(NSPopUpButton *)FindView(editor.contentView,@"firmware.editor.type");
			if(popup && !changedType) {
				changedType=true;
				for(NSMenuItem *heading in popup.menu.itemArray) for(NSMenuItem *item in heading.submenu.itemArray)
					if([item.representedObject isKindOfClass:NSNumber.class] && [item.representedObject unsignedIntValue]==kATFirmwareType_Basic) {
						[popup selectItem:item]; [item.target performSelector:item.action withObject:item];
					}
			}
			if(changedType) { accepted=Click(editor.contentView,@"firmware.editor.ok"); }
		}];
		TimerScope timerScope(timer); RunModalTimer(timer);
		// Settings runs a real modal editor. Its production OK action emits the catalog change callback.
		AT_PORTABLE_TEST_ASSERT(context,Click(CatalogWindow(app).contentView,@"firmware.catalog.settings"));
		ATFirmwareInfo retagged{};
		AT_PORTABLE_TEST_ASSERT(context,!timedOut && changedType && accepted && manager.GetFirmwareInfo(kernel,retagged) && retagged.mType==kATFirmwareType_Basic);
		AT_PORTABLE_TEST_ASSERT(context,app.GetSimulator().GetKernelId()==0 && ResetOracle(app));
		AT_PORTABLE_TEST_ASSERT(context,manager.GetDefaultFirmware(kATFirmwareType_KernelXL)==0);
		AT_PORTABLE_TEST_ASSERT(context,app.GetSimulator().GetBasicId()==kATFirmwareId_Basic_ATBasic);
	}
	return true;
}

bool ATTestAltirraFirmwareCatalogRenameKeepsMachineState(ATPortableTestContext& context) {
	@autoreleasepool {
		AppFixture f; TempDirectory files; f.Create(); auto& app=f.App(); auto& manager=*app.GetSimulator().GetFirmwareManager();
		const uint64 basic=AddFirmware(manager,files,L"rename-basic.rom",L"Rename without reset",kATFirmwareType_Basic,kATFirmwareId_Basic_ATBasic);
		AT_PORTABLE_TEST_ASSERT(context,basic && app.SelectBASICFirmware(basic));
		app.ShowFirmwareCatalog(); NSTableView *table=CatalogTable(app);
		AT_PORTABLE_TEST_ASSERT(context,table && SelectCatalogName(app,@"Rename without reset"));
		AT_PORTABLE_TEST_ASSERT(context,SetPC(app,0x3456));
		id replacement=@"Renamed without reset";
		[(id<NSTableViewDataSource>)table.dataSource tableView:table setObjectValue:replacement forTableColumn:table.tableColumns[0] row:table.selectedRow];
		ATFirmwareInfo info{};
		AT_PORTABLE_TEST_ASSERT(context,manager.GetFirmwareInfo(basic,info) && info.mName==L"Renamed without reset");
		AT_PORTABLE_TEST_ASSERT(context,app.GetSimulator().GetBasicId()==basic && app.GetSimulator().GetCPU().GetPC()==0x3456);
	}
	return true;
}
