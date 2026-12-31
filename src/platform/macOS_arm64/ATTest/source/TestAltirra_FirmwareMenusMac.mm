// Exercise the real AppKit firmware menus and application selection paths.
#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <firmwaremenus_macos.h>
#include <firmwaremanager.h>
#include <at/attest/portabletest.h>
#include <vd2/system/Error.h>
#include <vd2/system/registrymemory.h>
#include <vd2/system/strutil.h>
#include <algorithm>
#include <chrono>
#include <cstring>
#include <initializer_list>
#include <string>

namespace {
NSString * const kKernelPreference = @"Altirra.Mac.KernelFirmware";
NSString * const kBasicPreference = @"Altirra.Mac.BasicFirmware";
NSString * const kPALPreference = @"Altirra.Mac.PAL";

struct RegistryScope {
	IVDRegistryProvider *mpPrevious = VDGetRegistryProvider();
	VDStringA mPreviousKey {VDRegistryAppKey::getDefaultKey()};
	VDRegistryProviderMemory mProvider;
	RegistryScope() {
		VDSetRegistryProvider(&mProvider);
		VDRegistryAppKey::setDefaultKey("FirmwareMenuNativeTests");
	}
	~RegistryScope() {
		VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str());
		VDSetRegistryProvider(mpPrevious);
	}
};

struct PreferenceScope {
	NSUserDefaults *mDefaults = NSUserDefaults.standardUserDefaults;
	id mKernel = [mDefaults objectForKey:kKernelPreference] ? [[mDefaults objectForKey:kKernelPreference] retain] : nil;
	id mBasic = [mDefaults objectForKey:kBasicPreference] ? [[mDefaults objectForKey:kBasicPreference] retain] : nil;
	id mPAL = [mDefaults objectForKey:kPALPreference] ? [[mDefaults objectForKey:kPALPreference] retain] : nil;
	~PreferenceScope() {
		if (mKernel) [mDefaults setObject:mKernel forKey:kKernelPreference];
		else [mDefaults removeObjectForKey:kKernelPreference];
		if (mBasic) [mDefaults setObject:mBasic forKey:kBasicPreference];
		else [mDefaults removeObjectForKey:kBasicPreference];
		if (mPAL) [mDefaults setObject:mPAL forKey:kPALPreference];
		else [mDefaults removeObjectForKey:kPALPreference];
		[mDefaults synchronize];
		[mKernel release];
		[mBasic release];
		[mPAL release];
	}
	void Set(id kernel, id basic, id pal = nil) {
		if (kernel) [mDefaults setObject:kernel forKey:kKernelPreference];
		else [mDefaults removeObjectForKey:kKernelPreference];
		if (basic) [mDefaults setObject:basic forKey:kBasicPreference];
		else [mDefaults removeObjectForKey:kBasicPreference];
		if (pal) [mDefaults setObject:pal forKey:kPALPreference];
		else [mDefaults removeObjectForKey:kPALPreference];
	}
};

struct AppFixture {
	AppFixture() { [NSApplication sharedApplication]; }
	RegistryScope mRegistry;
	vdrefptr<ATMacApplication> mpApp = ATCreateMacApplication();
	~AppFixture() { if (mpApp) mpApp->Destroy(); }
	void Create(bool persistPreferences = false, bool allowFilePanels = false) {
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible = false;
		options.runTimer = false;
		options.persistPreferences = persistPreferences;
		options.muted = true;
		options.allowFilePanels = allowFilePanels;
		mpApp->Create(options);
	}
	ATMacApplication& App() { return *mpApp; }
};

NSMenu *FindSubmenu(NSMenu *host, NSString *title) {
	for (NSMenuItem *item in host.itemArray)
		if ([item.title isEqualToString:title] && item.submenu)
			return item.submenu;
	return nil;
}

bool MenuItemsAreCaseInsensitiveSorted(NSMenu *menu) {
	for (NSInteger i = 2; i < menu.numberOfItems; ++i) {
		const VDStringW previous = VDTextU8ToW(menu.itemArray[i - 1].title.UTF8String, -1);
		const VDStringW current = VDTextU8ToW(menu.itemArray[i].title.UTF8String, -1);
		if (previous.comparei(current) > 0) return false;
	}
	return true;
}

NSMenuItem *FindFirmwareItem(NSMenu *menu, uint64 id) {
	for (NSMenuItem *item in menu.itemArray) {
		if ([item.representedObject isKindOfClass:NSNumber.class] && [item.representedObject unsignedLongLongValue] == id)
			return item;
	}
	return nil;
}

bool MenuHasId(NSMenu *menu, uint64 id) { return FindFirmwareItem(menu, id) != nil; }

bool PerformItem(NSMenu *menu, NSMenuItem *item) {
	const NSInteger index = [menu indexOfItem:item];
	if (index < 0) return false;
	[menu performActionForItemAtIndex:index];
	return true;
}

NSString *FirmwareReference(ATFirmwareManager& manager, uint64 id) {
	const VDStringW ref = manager.GetFirmwareRefString(id);
	const VDStringA text = VDTextWToU8(ref);
	return [NSString stringWithUTF8String:text.c_str()] ?: @"";
}

uint64 AddSyntheticFirmware(ATFirmwareManager& manager, const wchar_t *path, const wchar_t *name, ATFirmwareType type) {
	ATFirmwareInfo info {};
	info.mPath = path;
	info.mName = name;
	info.mType = type;
	manager.AddFirmware(info);
	return ATGetFirmwareIdFromPath(path);
}

NSButton *FindButton(NSView *view, NSString *title) {
	if ([view isKindOfClass:NSButton.class] && [((NSButton *)view).title isEqualToString:title])
		return (NSButton *)view;
	for (NSView *child in view.subviews)
		if (NSButton *found = FindButton(child, title)) return found;
	return nil;
}
}

@interface ATFirmwareMenuAlertAutomation : NSObject {
@public
	NSString *mButtonTitle;
	BOOL mSawModal;
	BOOL mClicked;
	BOOL mTimedOut;
	NSInteger mTicks;
}
-(void)tick:(NSTimer *)timer;
@end

@implementation ATFirmwareMenuAlertAutomation
-(void)tick:(NSTimer *)timer {
	++mTicks;
	NSWindow *window = NSApp.modalWindow;
	if (window) {
		mSawModal = YES;
		if (NSButton *button = FindButton(window.contentView, mButtonTitle)) {
			mClicked = YES;
			[timer invalidate];
			[button performClick:nil];
			return;
		}
	}
	if (mTicks > 500) {
		mTimedOut = YES;
		[timer invalidate];
		if (window) {
			if (NSButton *cancel = FindButton(window.contentView, @"Cancel")) [cancel performClick:nil];
			else [NSApp abortModal];
		}
	}
}
-(void)dealloc {
	[mButtonTitle release];
	[super dealloc];
}
@end

namespace {
bool SelectKernelWithAlert(ATMacApplication& app, uint64 id, NSString *buttonTitle, bool& sawModal, bool& timedOut) {
	ATFirmwareMenuAlertAutomation *automation = [[ATFirmwareMenuAlertAutomation alloc] init];
	automation->mButtonTitle = [buttonTitle copy];
	NSTimer *timer = [[NSTimer timerWithTimeInterval:0.01 target:automation selector:@selector(tick:) userInfo:nil repeats:YES] retain];
	for (NSString *mode in @[NSRunLoopCommonModes, NSModalPanelRunLoopMode, NSDefaultRunLoopMode])
		[[NSRunLoop mainRunLoop] addTimer:timer forMode:mode];
	bool result = false;
	try { result = app.SelectKernelFirmware(id); }
	catch (...) { [timer invalidate]; [timer release]; [automation release]; throw; }
	[timer invalidate];
	sawModal = automation->mSawModal;
	timedOut = automation->mTimedOut;
	[timer release];
	[automation release];
	return result;
}

bool ResetOracle(ATMacApplication& app) {
	ATSimulator& sim = app.GetSimulator();
	// Reset starts with the vector-fetch microsequence; CPU cycles have not
	// consumed the vector value yet. The standalone smoke checks the next boot.
	return sim.TicksSinceColdReset() == 0 && sim.GetCPU().GetPC() == 0xFFFC
		&& sim.GetCPU().GetInsnPC() == 0xFFFC && (sim.GetCPU().GetP() & 0x04);
}
}

bool ATTestAltirraFirmwareMenuMacChoicesAndRefresh(ATPortableTestContext& context) {
	@autoreleasepool {
		AppFixture fixture;
		fixture.Create();
		NSMenu *host = [[NSMenu alloc] initWithTitle:@"Emulation"];
		vdrefptr<ATMacFirmwareMenus> menus = ATCreateMacFirmwareMenus();
		menus->Attach(fixture.App(), host);
		menus->Refresh();
		NSMenu *kernels = FindSubmenu(host, @"Operating System Firmware");
		NSMenu *basics = FindSubmenu(host, @"BASIC Firmware");
		AT_PORTABLE_TEST_ASSERT(context, kernels && basics && kernels.numberOfItems > 1 && basics.numberOfItems > 1);
		AT_PORTABLE_TEST_ASSERT(context, kernels.itemArray[0].representedObject && [kernels.itemArray[0].representedObject unsignedLongLongValue] == 0);
		AT_PORTABLE_TEST_ASSERT(context, basics.itemArray[0].representedObject && [basics.itemArray[0].representedObject unsignedLongLongValue] == 0);
		AT_PORTABLE_TEST_ASSERT(context, !MenuHasId(kernels, kATFirmwareId_5200_LLE) && MenuHasId(kernels, kATFirmwareId_Kernel_LLEXL));
		AT_PORTABLE_TEST_ASSERT(context, MenuItemsAreCaseInsensitiveSorted(basics));
		for (NSMenu *menu : {kernels, basics}) {
			for (NSInteger i = 0; i < menu.numberOfItems; ++i) {
				const uint64 id = [menu.itemArray[i].representedObject unsignedLongLongValue];
				for (NSInteger j = i + 1; j < menu.numberOfItems; ++j)
					AT_PORTABLE_TEST_ASSERT(context, id != [menu.itemArray[j].representedObject unsignedLongLongValue]);
			}
		}

		const uint64 custom = AddSyntheticFirmware(*fixture.App().GetSimulator().GetFirmwareManager(), L"menu-refresh-only.rom", L"Refresh Only BASIC", kATFirmwareType_Basic);
		[basics.delegate menuNeedsUpdate:basics];
		AT_PORTABLE_TEST_ASSERT(context, MenuHasId(basics, custom));
		fixture.App().GetSimulator().GetFirmwareManager()->RemoveFirmware(custom);
		menus->Refresh();
		AT_PORTABLE_TEST_ASSERT(context, !MenuHasId(basics, custom));
		menus->Detach();
		[host release];
	}
	return true;
}

bool ATTestAltirraFirmwareMenuMacSelectionAndReset(ATPortableTestContext& context) {
	@autoreleasepool {
		AppFixture fixture;
		fixture.Create();
		NSMenu *host = [[NSMenu alloc] initWithTitle:@"Emulation"];
		vdrefptr<ATMacFirmwareMenus> menus = ATCreateMacFirmwareMenus();
		menus->Attach(fixture.App(), host);
		NSMenu *kernels = FindSubmenu(host, @"Operating System Firmware");
		NSMenu *basics = FindSubmenu(host, @"BASIC Firmware");
		AT_PORTABLE_TEST_ASSERT(context, kernels && basics);
		ATSimulator& sim = fixture.App().GetSimulator();
		const uint32 beforeNoop = sim.GetConfigChangeCounter();
		fixture.App().Advance(0.02);
		const uint64 tickBeforeNoop = sim.GetScheduler()->GetTick64();
		AT_PORTABLE_TEST_ASSERT(context, PerformItem(kernels, FindFirmwareItem(kernels, kATFirmwareId_Kernel_LLEXL)));
		AT_PORTABLE_TEST_ASSERT(context, PerformItem(basics, FindFirmwareItem(basics, kATFirmwareId_Basic_ATBasic)));
		AT_PORTABLE_TEST_ASSERT(context, sim.GetKernelId() == kATFirmwareId_Kernel_LLEXL && sim.GetConfigChangeCounter() == beforeNoop && sim.GetScheduler()->GetTick64() == tickBeforeNoop);
		AT_PORTABLE_TEST_ASSERT(context, sim.GetBasicId() == kATFirmwareId_Basic_ATBasic);

		AT_PORTABLE_TEST_ASSERT(context, PerformItem(kernels, FindFirmwareItem(kernels, kATFirmwareId_Kernel_LLE)));
		AT_PORTABLE_TEST_ASSERT(context, sim.GetKernelId() == kATFirmwareId_Kernel_LLE && sim.GetActualKernelId() == kATFirmwareId_Kernel_LLE && ResetOracle(fixture.App()));
		AT_PORTABLE_TEST_ASSERT(context, sim.GetMemoryMode() == kATMemoryMode_64K);

		sim.SetMemoryMode(kATMemoryMode_48K);
		AT_PORTABLE_TEST_ASSERT(context, PerformItem(kernels, FindFirmwareItem(kernels, kATFirmwareId_Kernel_LLEXL)));
		AT_PORTABLE_TEST_ASSERT(context, sim.GetKernelId() == kATFirmwareId_Kernel_LLEXL && sim.GetActualKernelId() == kATFirmwareId_Kernel_LLEXL);
		AT_PORTABLE_TEST_ASSERT(context, sim.GetMemoryMode() == kATMemoryMode_64K && ResetOracle(fixture.App()));

		sim.SetMemoryMode(kATMemoryMode_16K);
		AT_PORTABLE_TEST_ASSERT(context, PerformItem(kernels, FindFirmwareItem(kernels, kATFirmwareId_Kernel_LLE)));
		AT_PORTABLE_TEST_ASSERT(context, sim.GetMemoryMode() == kATMemoryMode_16K && ResetOracle(fixture.App()));

		fixture.App().SetBASIC(false);
		AT_PORTABLE_TEST_ASSERT(context, !sim.IsBASICEnabled());
		AT_PORTABLE_TEST_ASSERT(context, PerformItem(basics, FindFirmwareItem(basics, 0)));
		AT_PORTABLE_TEST_ASSERT(context, sim.GetBasicId() == 0 && sim.GetActualBasicId() == kATFirmwareId_Basic_ATBasic && !sim.IsBASICEnabled() && ResetOracle(fixture.App()));
		AT_PORTABLE_TEST_ASSERT(context, PerformItem(basics, FindFirmwareItem(basics, kATFirmwareId_Basic_ATBasic)));
		AT_PORTABLE_TEST_ASSERT(context, sim.GetBasicId() == kATFirmwareId_Basic_ATBasic && !sim.IsBASICEnabled() && ResetOracle(fixture.App()));
		menus->Detach();
		[host release];
	}
	return true;
}

bool ATTestAltirraFirmwareMenuMacPreferencesAndValidation(ATPortableTestContext& context) {
	@autoreleasepool {
		PreferenceScope preferences;
		preferences.Set(@42, @"internal:invalid", @NO);
		AppFixture fixture;
		fixture.Create(true);
		ATSimulator& initialSim = fixture.App().GetSimulator();
		AT_PORTABLE_TEST_ASSERT(context, initialSim.GetKernelId() == kATFirmwareId_Kernel_LLEXL && initialSim.GetBasicId() == kATFirmwareId_Basic_ATBasic);
		preferences.Set(nil, nil);
		fixture.App().Destroy();
		fixture.Create(true);
		AT_PORTABLE_TEST_ASSERT(context, fixture.App().GetSimulator().GetKernelId() == kATFirmwareId_Kernel_LLEXL && fixture.App().GetSimulator().GetBasicId() == kATFirmwareId_Basic_ATBasic);

		ATFirmwareManager& manager = *fixture.App().GetSimulator().GetFirmwareManager();
		NSString *kernelRef = FirmwareReference(manager, kATFirmwareId_5200_LLE);
		NSString *basicRef = FirmwareReference(manager, kATFirmwareId_Basic_ATBasic);
		preferences.Set(kernelRef, basicRef, @YES);
		fixture.App().Destroy();
		fixture.Create(true);
		ATSimulator& sim = fixture.App().GetSimulator();
		AT_PORTABLE_TEST_ASSERT(context, sim.GetHardwareMode() == kATHardwareMode_5200 && sim.GetKernelId() == kATFirmwareId_5200_LLE && sim.GetActualKernelId() == kATFirmwareId_5200_LLE);
		AT_PORTABLE_TEST_ASSERT(context, sim.GetBasicId() == kATFirmwareId_Basic_ATBasic && sim.GetActualBasicId() == kATFirmwareId_Basic_ATBasic);
		AT_PORTABLE_TEST_ASSERT(context, sim.GetMemoryMode() == kATMemoryMode_16K && sim.GetVideoStandard() == kATVideoStandard_NTSC);

		const uint64 oldKernel = sim.GetKernelId();
		const uint64 oldBasic = sim.GetBasicId();
		const id oldKernelPreference = [[NSUserDefaults.standardUserDefaults objectForKey:kKernelPreference] retain];
		const id oldBasicPreference = [[NSUserDefaults.standardUserDefaults objectForKey:kBasicPreference] retain];
		bool wrongKernelRejected = false;
		bool wrongBasicRejected = false;
		bool missingKernelRejected = false;
		bool missingBasicRejected = false;
		try { fixture.App().SelectKernelFirmware(kATFirmwareId_Basic_ATBasic); } catch (const MyError&) { wrongKernelRejected = true; }
		try { fixture.App().SelectBASICFirmware(kATFirmwareId_Kernel_LLE); } catch (const MyError&) { wrongBasicRejected = true; }
		try { fixture.App().SelectKernelFirmware(UINT64_MAX); } catch (const MyError&) { missingKernelRejected = true; }
		try { fixture.App().SelectBASICFirmware(UINT64_MAX); } catch (const MyError&) { missingBasicRejected = true; }
		AT_PORTABLE_TEST_ASSERT(context, wrongKernelRejected && wrongBasicRejected && missingKernelRejected && missingBasicRejected);
		AT_PORTABLE_TEST_ASSERT(context, sim.GetKernelId() == oldKernel && sim.GetBasicId() == oldBasic);
		AT_PORTABLE_TEST_ASSERT(context, [[NSUserDefaults.standardUserDefaults objectForKey:kKernelPreference] isEqual:oldKernelPreference]);
		AT_PORTABLE_TEST_ASSERT(context, [[NSUserDefaults.standardUserDefaults objectForKey:kBasicPreference] isEqual:oldBasicPreference]);
		[oldKernelPreference release];
		[oldBasicPreference release];

		AT_PORTABLE_TEST_ASSERT(context, fixture.App().SelectKernelFirmware(0) && fixture.App().SelectBASICFirmware(0));
		AT_PORTABLE_TEST_ASSERT(context, [NSUserDefaults.standardUserDefaults objectForKey:kKernelPreference] && [[NSUserDefaults.standardUserDefaults objectForKey:kKernelPreference] length] == 0);
		AT_PORTABLE_TEST_ASSERT(context, [NSUserDefaults.standardUserDefaults objectForKey:kBasicPreference] && [[NSUserDefaults.standardUserDefaults objectForKey:kBasicPreference] length] == 0);
		fixture.App().Destroy();
		fixture.Create(true);
		ATSimulator& restoredSim = fixture.App().GetSimulator();
		AT_PORTABLE_TEST_ASSERT(context, restoredSim.GetKernelId() == 0 && restoredSim.GetBasicId() == 0);
	}
	return true;
}

bool ATTestAltirraFirmwareMenuMacHardwareSwitchAndCancel(ATPortableTestContext& context) {
	@autoreleasepool {
		PreferenceScope preferences;
		preferences.Set(nil, nil);
		AppFixture fixture;
		fixture.Create(true, true);
		ATSimulator& sim = fixture.App().GetSimulator();
		const uint64 originalKernel = sim.GetKernelId();
		const uint64 originalActualKernel = sim.GetActualKernelId();
		const uint64 originalBasic = sim.GetBasicId();
		const ATHardwareMode originalMode = sim.GetHardwareMode();
		const ATMemoryMode originalMemory = sim.GetMemoryMode();
		const uint16 originalPC = sim.GetCPU().GetPC();
		NSString *originalPreference = [NSUserDefaults.standardUserDefaults objectForKey:kKernelPreference] ? [[NSUserDefaults.standardUserDefaults objectForKey:kKernelPreference] retain] : nil;
		NSString *originalBasicPreference = [NSUserDefaults.standardUserDefaults objectForKey:kBasicPreference] ? [[NSUserDefaults.standardUserDefaults objectForKey:kBasicPreference] retain] : nil;
		bool sawModal = false, timedOut = false;
		const bool cancelled = SelectKernelWithAlert(fixture.App(), kATFirmwareId_5200_LLE, @"Cancel", sawModal, timedOut);
		AT_PORTABLE_TEST_ASSERT(context, !cancelled && sawModal && !timedOut);
		AT_PORTABLE_TEST_ASSERT(context, sim.GetHardwareMode() == originalMode && sim.GetMemoryMode() == originalMemory && sim.GetKernelId() == originalKernel && sim.GetActualKernelId() == originalActualKernel && sim.GetBasicId() == originalBasic && sim.GetCPU().GetPC() == originalPC);
		if (originalPreference) AT_PORTABLE_TEST_ASSERT(context, [[NSUserDefaults.standardUserDefaults objectForKey:kKernelPreference] isEqual:originalPreference]);
		else AT_PORTABLE_TEST_ASSERT(context, ![NSUserDefaults.standardUserDefaults objectForKey:kKernelPreference]);
		if (originalBasicPreference) AT_PORTABLE_TEST_ASSERT(context, [[NSUserDefaults.standardUserDefaults objectForKey:kBasicPreference] isEqual:originalBasicPreference]);
		else AT_PORTABLE_TEST_ASSERT(context, ![NSUserDefaults.standardUserDefaults objectForKey:kBasicPreference]);

		NSMenu *host = [[[NSMenu alloc] initWithTitle:@"Emulation"] autorelease];
		vdrefptr<ATMacFirmwareMenus> menus = ATCreateMacFirmwareMenus();
		menus->Attach(fixture.App(), host);
		const bool accepted = SelectKernelWithAlert(fixture.App(), kATFirmwareId_5200_LLE, @"Change and restart", sawModal, timedOut);
		AT_PORTABLE_TEST_ASSERT(context, accepted && sawModal && !timedOut);
		AT_PORTABLE_TEST_ASSERT(context, sim.GetHardwareMode() == kATHardwareMode_5200 && sim.GetKernelId() == kATFirmwareId_5200_LLE && sim.GetActualKernelId() == kATFirmwareId_5200_LLE);
		AT_PORTABLE_TEST_ASSERT(context, sim.GetMemoryMode() == kATMemoryMode_16K && sim.GetVideoStandard() == kATVideoStandard_NTSC && sim.GetCartridge(0));
		AT_PORTABLE_TEST_ASSERT(context, ResetOracle(fixture.App()));
		menus->Refresh();
		NSMenu *kernelMenu = FindSubmenu(host, @"Operating System Firmware");
		AT_PORTABLE_TEST_ASSERT(context, MenuHasId(kernelMenu, kATFirmwareId_5200_LLE) && !MenuHasId(kernelMenu, kATFirmwareId_Kernel_LLEXL));

		const bool acceptedBack = SelectKernelWithAlert(fixture.App(), kATFirmwareId_Kernel_LLE, @"Change and restart", sawModal, timedOut);
		AT_PORTABLE_TEST_ASSERT(context, acceptedBack && sawModal && !timedOut);
		AT_PORTABLE_TEST_ASSERT(context, sim.GetHardwareMode() == kATHardwareMode_800 && sim.GetKernelId() == kATFirmwareId_Kernel_LLE && sim.GetActualKernelId() == kATFirmwareId_Kernel_LLE);
		AT_PORTABLE_TEST_ASSERT(context, !sim.GetCartridge(0) && ResetOracle(fixture.App()));
		menus->Refresh();
		AT_PORTABLE_TEST_ASSERT(context, MenuHasId(kernelMenu, kATFirmwareId_Kernel_LLE) && !MenuHasId(kernelMenu, kATFirmwareId_5200_LLE));
		menus->Detach();
		[originalPreference release];
		[originalBasicPreference release];
	}
	return true;
}

bool ATTestAltirraFirmwareMenuMacLifecycle(ATPortableTestContext& context) {
	@autoreleasepool {
		AppFixture fixture;
		fixture.Create();
		NSMenu *host = [[NSMenu alloc] initWithTitle:@"Emulation"];
		vdrefptr<ATMacFirmwareMenus> menus = ATCreateMacFirmwareMenus();
		menus->Attach(fixture.App(), host);
		menus->Attach(fixture.App(), host);
		AT_PORTABLE_TEST_ASSERT(context, FindSubmenu(host, @"Operating System Firmware") && FindSubmenu(host, @"BASIC Firmware"));
		AT_PORTABLE_TEST_ASSERT(context, host.numberOfItems == 3);
		NSMenuItem *selected = FindFirmwareItem(FindSubmenu(host, @"Operating System Firmware"), kATFirmwareId_Kernel_LLEXL);
		AT_PORTABLE_TEST_ASSERT(context, selected);
		NSMenuItem *stale = [selected retain];
		menus->Detach();
		AT_PORTABLE_TEST_ASSERT(context, host.numberOfItems == 0 && !stale.target && stale.action == NULL && !stale.representedObject);
		menus->Attach(fixture.App(), host);
		menus->Refresh();
		AT_PORTABLE_TEST_ASSERT(context, FindSubmenu(host, @"Operating System Firmware"));
		NSMenuItem *attachedStale = [FindFirmwareItem(FindSubmenu(host, @"Operating System Firmware"), kATFirmwareId_Kernel_LLEXL) retain];
		AT_PORTABLE_TEST_ASSERT(context, attachedStale);
		fixture.App().Destroy();
		menus->Refresh();
		AT_PORTABLE_TEST_ASSERT(context, !attachedStale.enabled && !attachedStale.target && attachedStale.action == NULL && !attachedStale.representedObject);
		NSMenuItem *kernelHeading = nil;
		for (NSMenuItem *item in host.itemArray)
			if ([item.title isEqualToString:@"Operating System Firmware"]) kernelHeading = item;
		AT_PORTABLE_TEST_ASSERT(context, kernelHeading && !kernelHeading.enabled && kernelHeading.submenu.numberOfItems == 0);
		menus->Detach();
		AT_PORTABLE_TEST_ASSERT(context, host.numberOfItems == 0);
		[attachedStale release];
		[stale release];
		[host release];
	}
	return true;
}
