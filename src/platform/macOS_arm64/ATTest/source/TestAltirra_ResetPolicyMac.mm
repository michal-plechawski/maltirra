// Exercise reset policy requests and cartridge changes through the native app and real simulator.
#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <cartridge.h>
#include <commands_macos.h>
#include <uiresetflags.h>
#include <at/atio/cartridgeimage.h>
#include <at/attest/portabletest.h>
#include <vd2/system/Error.h>
#include <vd2/system/registrymemory.h>
#include <vd2/system/strutil.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>

namespace {
constexpr uint32 kResetCart=kATUIResetFlag_CartridgeChange;
constexpr uint32 kResetBasic=kATUIResetFlag_BasicChange;
constexpr uint32 kResetVideo=kATUIResetFlag_VideoStandardChange;
constexpr uint32 kResetDefault=kATUIResetFlag_Default;
constexpr const char *kPreferenceKey="Altirra.Mac.ResetFlags";

struct DefaultsGuard {
	id mValue=nil; bool mHad=false;
	DefaultsGuard() { NSString *key=[NSString stringWithUTF8String:kPreferenceKey]; mValue=[NSUserDefaults.standardUserDefaults objectForKey:key]; if(mValue) [mValue retain]; mHad=mValue!=nil; [NSUserDefaults.standardUserDefaults removeObjectForKey:key]; }
	~DefaultsGuard() { NSString *key=[NSString stringWithUTF8String:kPreferenceKey]; if(mHad) [NSUserDefaults.standardUserDefaults setObject:mValue forKey:key]; else [NSUserDefaults.standardUserDefaults removeObjectForKey:key]; [mValue release]; }
};
struct TempFile {
	NSString *path=nil;
	explicit TempFile(NSString *name) { NSString *dir=[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString]; [[NSFileManager defaultManager] createDirectoryAtPath:dir withIntermediateDirectories:YES attributes:nil error:nil]; path=[[dir stringByAppendingPathComponent:name] copy]; }
	~TempFile() { if(path) { [[NSFileManager defaultManager] removeItemAtPath:path.stringByDeletingLastPathComponent error:nil]; [path release]; } }
	VDStringW Wide() const { return VDTextU8ToW(path.fileSystemRepresentation,-1); }
	std::string Command(const char *name) const { return std::string(name)+" \""+path.fileSystemRepresentation+"\""; }
};
bool CreateCAR(const TempFile& file,uint8 fill,ATCartridgeMode mode=kATCartridgeMode_8K) {
	vdrefptr<IATCartridgeImage> image; ATCreateCartridgeImage(mode,~image); if(!image) return false;
	std::memset(image->GetBuffer(),fill,image->GetImageSize()); image->SetClean(); ATSaveCartridgeImage(image,file.Wide().c_str(),true);
	return [[NSFileManager defaultManager] fileExistsAtPath:file.path];
}
bool CreateXEX(const TempFile& file) {
	const uint8 data[]={0xFF,0xFF,0x00,0x20,0x07,0x20,0xA9,0x42,0x8D,0x00,0x70,0x4C,0x05,0x20,0xE0,0x02,0xE1,0x02,0x00,0x20};
	return [[NSData dataWithBytes:data length:sizeof data] writeToFile:file.path atomically:YES];
}
struct Fixture {
	IVDRegistryProvider *mPreviousProvider=VDGetRegistryProvider(); VDStringA mPreviousKey{VDRegistryAppKey::getDefaultKey()}; VDRegistryProviderMemory mRegistry; DefaultsGuard mDefaults;
	vdrefptr<ATMacApplication> mApp=ATCreateMacApplication();
	Fixture() { VDSetRegistryProvider(&mRegistry); VDRegistryAppKey::setDefaultKey("NativeResetPolicyTests"); }
	~Fixture() { if(mApp) mApp->Destroy(); VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mPreviousProvider); }
	void Create(bool panels=false,bool persist=false) { ATMacApplicationOptions o; o.observeApplicationActivity=false; o.visible=false; o.runTimer=false; o.persistPreferences=persist; o.muted=true; o.allowFilePanels=panels; mApp->Create(o); }
	ATSimulator& Sim() { return mApp->GetSimulator(); }
	bool AdvanceToRunningTicks() { for(unsigned i=0;i<120 && !Sim().TicksSinceColdReset();++i) mApp->Advance(1.0/60); return Sim().TicksSinceColdReset()!=0; }
	uint16 PC() { return Sim().GetCPU().GetPC(); }
	uint8 RAM(uint16 address) { return Sim().DebugReadByte(address); }
	ATCartridgeEmulator *Cart(unsigned slot=0) { return Sim().GetCartridge(slot); }
	bool HasCart(unsigned slot,const TempFile& file) { auto *cart=Cart(slot); return Sim().IsCartridgeAttached(slot)&&cart&&cart->GetImage()&&cart->GetPath()&&VDStringW(cart->GetPath())==file.Wide(); }
};
}

NSButton *ATResetFindButton(NSView *view,NSString *title);
NSTextField *ATResetFindText(NSView *view,NSString *text);
@interface ATResetPolicyAlertAutomation : NSObject {
@public ATMacApplication *mApp; NSString *mTitle; NSString *mAcceptTitle; NSString *mNestedPath; NSInteger mChoice; BOOL mDestroyApp; BOOL mDoNestedCalls; BOOL mNestedBasicResult; ATMacMediaResult mNestedAttachResult; BOOL mNestedDetachResult; BOOL mQuickSaveResult; BOOL mQuickLoadResult; BOOL mDidRespond; BOOL mSawExpectedAlert; BOOL mTimedOut; NSUInteger mTicks;
}
-(id)initWithApp:(ATMacApplication *)app title:(NSString *)title acceptTitle:(NSString *)accept choice:(NSInteger)choice destroy:(BOOL)destroy;
-(void)fire:(NSTimer *)timer;
@end
@implementation ATResetPolicyAlertAutomation
-(id)initWithApp:(ATMacApplication *)app title:(NSString *)title acceptTitle:(NSString *)accept choice:(NSInteger)choice destroy:(BOOL)destroy {
	self=[super init]; if(self) { mApp=app; mTitle=[title copy]; mAcceptTitle=[accept copy]; mChoice=choice; mDestroyApp=destroy; } return self;
}
-(void)dealloc { [mTitle release]; [mAcceptTitle release]; [mNestedPath release]; [super dealloc]; }
-(void)fire:(NSTimer *)timer {
	if(mDidRespond) return;
	if(++mTicks>600) { mTimedOut=YES; mDidRespond=YES; [timer invalidate]; [NSApp stopModalWithCode:NSAlertSecondButtonReturn]; return; }
	NSWindow *window=NSApp.modalWindow; if(!window) return;
	NSButton *accept=ATResetFindButton(window.contentView,mAcceptTitle), *cancel=ATResetFindButton(window.contentView,@"Cancel");
	if(!accept || !cancel || !ATResetFindText(window.contentView,mTitle)) return;
	mSawExpectedAlert=YES;
	if(mDestroyApp) { mApp->Destroy(); mDidRespond=YES; [timer invalidate]; [NSApp stopModalWithCode:NSAlertSecondButtonReturn]; return; }
	if(mDoNestedCalls) {
		mNestedBasicResult=mApp->RequestBASIC(!mApp->GetSimulator().IsBASICEnabled());
		VDStringW nestedPath=VDTextU8ToW(mNestedPath.fileSystemRepresentation,-1);
		mNestedAttachResult=mApp->AttachCartridge(nestedPath.c_str(),false,false);
		mNestedDetachResult=mApp->DetachCartridge(false);
		mQuickSaveResult=mApp->QuickSaveState(); mQuickLoadResult=mApp->QuickLoadState();
	}
	mDidRespond=YES; [timer invalidate]; [(mChoice==0 ? accept : cancel) performClick:nil];
}
@end
NSButton *ATResetFindButton(NSView *view,NSString *title) {
	if([view isKindOfClass:[NSButton class]] && [((NSButton *)view).title isEqualToString:title]) return (NSButton *)view;
	for(NSView *child in view.subviews) if(NSButton *button=ATResetFindButton(child,title)) return button;
	return nil;
}
NSTextField *ATResetFindText(NSView *view,NSString *text) {
	if([view isKindOfClass:[NSTextField class]] && [((NSTextField *)view).stringValue isEqualToString:text]) return (NSTextField *)view;
	for(NSView *child in view.subviews) if(NSTextField *field=ATResetFindText(child,text)) return field;
	return nil;
}
void ATResetScheduleAlert(ATResetPolicyAlertAutomation *target) {
	NSTimer *timer=[NSTimer timerWithTimeInterval:0.005 target:target selector:@selector(fire:) userInfo:nil repeats:YES]; [[NSRunLoop currentRunLoop] addTimer:timer forMode:NSModalPanelRunLoopMode];
}
void ATResetRunCommand(ATMacApplication& app,const std::string& command) { ATExecuteMacUICommand(app,command.c_str(),true); }

bool ATTestAltirraResetPolicyMacDefaultFlagsAndCommands(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(); auto& sim=f.Sim();
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetResetFlags()==kResetDefault);
		const char *commands[]={"Options.ToggleAutoResetCartridge","Options.ToggleAutoResetBasic","Options.ToggleAutoResetVideoStandard"};
		const uint32 bits[]={kResetCart,kResetBasic,kResetVideo}; f.mApp->SetResetFlags(0);
		for(unsigned i=0;i<3;++i) {
			const uint32 flags=f.mApp->GetResetFlags(); const uint64 ticks=sim.GetScheduler()->GetTick64(); const uint16 pc=f.PC(); const uint32 cold=sim.GetColdStartId(); const bool running=sim.IsRunning();
			ATResetRunCommand(*f.mApp,commands[i]);
			AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetResetFlags()==(flags^bits[i])&&sim.GetScheduler()->GetTick64()==ticks&&f.PC()==pc&&sim.GetColdStartId()==cold&&sim.IsRunning()==running);
			bool rejected=false; try { std::string bad=commands[i]; bad+=" extra"; ATResetRunCommand(*f.mApp,bad); } catch(const MyError&) { rejected=true; }
			AT_PORTABLE_TEST_ASSERT(context,rejected&&f.mApp->GetResetFlags()==(flags^bits[i])&&sim.GetScheduler()->GetTick64()==ticks&&f.PC()==pc&&sim.GetColdStartId()==cold&&sim.IsRunning()==running);
		}
		const uint32 unknown=0x80000000u; f.mApp->SetResetFlags(unknown|kResetBasic); AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetResetFlags()==(unknown|kResetBasic));
	}
	return true;
}

bool ATTestAltirraResetPolicyMacBasicAndVideoOff(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(); auto& sim=f.Sim(); f.mApp->SetResetFlags(0); AT_PORTABLE_TEST_ASSERT(context,f.AdvanceToRunningTicks());
		const bool desiredBasic=!sim.IsBASICEnabled();
		const uint32 cold=sim.GetColdStartId(); const uint16 pc=f.PC(); const uint8 marker=f.RAM(0x7512); const uint64 ticks=sim.GetScheduler()->GetTick64(); const bool running=sim.IsRunning();
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->RequestBASIC(desiredBasic));
		AT_PORTABLE_TEST_ASSERT(context,sim.IsBASICEnabled()==desiredBasic&&sim.GetColdStartId()==cold&&sim.GetScheduler()->GetTick64()==ticks&&f.PC()==pc&&f.RAM(0x7512)==marker&&sim.IsRunning()==running);
		const uint32 afterBasic=sim.GetColdStartId(); AT_PORTABLE_TEST_ASSERT(context,f.mApp->RequestBASIC(sim.IsBASICEnabled())&&sim.GetColdStartId()==afterBasic);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->RequestVideoStandard(kATVideoStandard_PAL));
		AT_PORTABLE_TEST_ASSERT(context,sim.GetVideoStandard()==kATVideoStandard_PAL&&sim.GetColdStartId()==cold&&sim.GetScheduler()->GetTick64()==ticks&&f.PC()==pc&&sim.IsRunning()==running);
		const auto same=sim.GetVideoStandard(); AT_PORTABLE_TEST_ASSERT(context,f.mApp->RequestVideoStandard(same)&&sim.GetColdStartId()==cold&&sim.GetScheduler()->GetTick64()==ticks);
	}
	return true;
}

bool ATTestAltirraResetPolicyMacBasicZeroTickAndAdvancedPrompt(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture zero; zero.Create(false); zero.mApp->SetResetFlags(kResetBasic); auto& sim0=zero.Sim();
		AT_PORTABLE_TEST_ASSERT(context,sim0.TicksSinceColdReset()==0); const uint32 cold0=sim0.GetColdStartId(); const bool desired0=!sim0.IsBASICEnabled();
		AT_PORTABLE_TEST_ASSERT(context,zero.mApp->RequestBASIC(desired0)&&sim0.IsBASICEnabled()==desired0&&sim0.GetColdStartId()!=cold0&&sim0.TicksSinceColdReset()==0);
		Fixture headless; headless.Create(false); headless.mApp->SetResetFlags(kResetBasic); AT_PORTABLE_TEST_ASSERT(context,headless.AdvanceToRunningTicks());
		const uint32 headlessCold=headless.Sim().GetColdStartId(); const bool headlessBasic=headless.Sim().IsBASICEnabled(); const uint16 headlessPC=headless.PC();
		AT_PORTABLE_TEST_ASSERT(context,!headless.mApp->RequestBASIC(!headlessBasic)&&headless.Sim().IsBASICEnabled()==headlessBasic&&headless.Sim().GetColdStartId()==headlessCold&&headless.PC()==headlessPC);
		Fixture f; f.Create(true); TempFile nestedCart(@"nested.car"); AT_PORTABLE_TEST_ASSERT(context,CreateCAR(nestedCart,0x2A)); f.mApp->SetResetFlags(kResetBasic); AT_PORTABLE_TEST_ASSERT(context,f.AdvanceToRunningTicks()); auto& sim=f.Sim();
		const uint32 cold=sim.GetColdStartId(); const uint16 pc=f.PC(); const uint64 ticks=sim.GetScheduler()->GetTick64(); const bool running=sim.IsRunning(); const bool desired=!sim.IsBASICEnabled();
		ATResetPolicyAlertAutomation *automation=[[ATResetPolicyAlertAutomation alloc] initWithApp:f.mApp title:@"Changing BASIC" acceptTitle:@"Reset and Change" choice:1 destroy:NO]; automation->mDoNestedCalls=YES; automation->mNestedPath=[nestedCart.path copy]; ATResetScheduleAlert(automation);
		const bool cancelled=f.mApp->RequestBASIC(desired); const bool saw=automation->mSawExpectedAlert, timeout=automation->mTimedOut; const bool nestedBasic=automation->mNestedBasicResult, nestedDetach=automation->mNestedDetachResult, quickSave=automation->mQuickSaveResult, quickLoad=automation->mQuickLoadResult; const auto nestedAttach=automation->mNestedAttachResult; [automation release];
		AT_PORTABLE_TEST_ASSERT(context,!cancelled&&saw&&!timeout&&!nestedBasic&&nestedAttach==ATMacMediaResult::Cancelled&&!nestedDetach&&!quickSave&&!quickLoad&&sim.IsBASICEnabled()!=desired&&sim.GetColdStartId()==cold&&sim.GetScheduler()->GetTick64()==ticks&&f.PC()==pc&&sim.IsRunning()==running);
		automation=[[ATResetPolicyAlertAutomation alloc] initWithApp:f.mApp title:@"Changing BASIC" acceptTitle:@"Reset and Change" choice:0 destroy:NO]; ATResetScheduleAlert(automation);
		const bool accepted=f.mApp->RequestBASIC(desired); const bool acceptedAlert=automation->mSawExpectedAlert, acceptedTimeout=automation->mTimedOut; [automation release];
		AT_PORTABLE_TEST_ASSERT(context,accepted&&acceptedAlert&&!acceptedTimeout&&sim.IsBASICEnabled()==desired&&sim.GetColdStartId()!=cold&&sim.IsRunning()==running);
	}
	return true;
}

bool ATTestAltirraResetPolicyMacVideoZeroTickAndAdvancedPrompt(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture zero; zero.Create(false); zero.mApp->SetResetFlags(kResetVideo); auto& sim0=zero.Sim(); const uint32 cold0=sim0.GetColdStartId();
		AT_PORTABLE_TEST_ASSERT(context,zero.mApp->RequestVideoStandard(kATVideoStandard_PAL)&&sim0.GetVideoStandard()==kATVideoStandard_PAL&&sim0.GetColdStartId()!=cold0&&sim0.TicksSinceColdReset()==0);
		Fixture f; f.Create(true); f.mApp->SetResetFlags(kResetVideo); AT_PORTABLE_TEST_ASSERT(context,f.AdvanceToRunningTicks()); auto& sim=f.Sim();
		const auto original=sim.GetVideoStandard(); const uint32 cold=sim.GetColdStartId(); const uint16 pc=f.PC(); const uint64 ticks=sim.GetScheduler()->GetTick64(); const bool running=sim.IsRunning(); const auto desired=original==kATVideoStandard_PAL ? kATVideoStandard_NTSC : kATVideoStandard_PAL;
		ATResetPolicyAlertAutomation *automation=[[ATResetPolicyAlertAutomation alloc] initWithApp:f.mApp title:@"Changing video standard" acceptTitle:@"Reset and Change" choice:1 destroy:NO]; ATResetScheduleAlert(automation);
		const bool cancelled=f.mApp->RequestVideoStandard(desired); const bool saw=automation->mSawExpectedAlert, timeout=automation->mTimedOut; [automation release];
		AT_PORTABLE_TEST_ASSERT(context,!cancelled&&saw&&!timeout&&sim.GetVideoStandard()==original&&sim.GetColdStartId()==cold&&sim.GetScheduler()->GetTick64()==ticks&&f.PC()==pc&&sim.IsRunning()==running);
		automation=[[ATResetPolicyAlertAutomation alloc] initWithApp:f.mApp title:@"Changing video standard" acceptTitle:@"Reset and Change" choice:0 destroy:NO]; ATResetScheduleAlert(automation);
		const bool accepted=f.mApp->RequestVideoStandard(desired); const bool acceptedAlert=automation->mSawExpectedAlert, acceptedTimeout=automation->mTimedOut; [automation release];
		AT_PORTABLE_TEST_ASSERT(context,accepted&&acceptedAlert&&!acceptedTimeout&&sim.GetVideoStandard()==desired&&sim.GetColdStartId()!=cold&&sim.IsRunning()==running);
	}
	return true;
}

bool ATTestAltirraResetPolicyMacVideo5200AndSameValue(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(false); auto& sim=f.Sim(); f.mApp->SetResetFlags(kResetVideo); const auto standard=sim.GetVideoStandard(); const uint32 cold=sim.GetColdStartId(); const uint64 tick=sim.GetScheduler()->GetTick64();
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->RequestVideoStandard(standard)&&sim.GetColdStartId()==cold&&sim.GetScheduler()->GetTick64()==tick);
		sim.SetHardwareMode(kATHardwareMode_5200); const auto video=sim.GetVideoStandard(); const uint32 afterMode=sim.GetColdStartId();
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->RequestVideoStandard(video==kATVideoStandard_PAL ? kATVideoStandard_NTSC : kATVideoStandard_PAL)&&sim.GetVideoStandard()==video&&sim.GetColdStartId()==afterMode);
		const bool basic=sim.IsBASICEnabled();
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->RequestBASIC(!basic)&&sim.IsBASICEnabled()==basic&&sim.GetColdStartId()==afterMode);
		bool invalidRejected=false; try { f.mApp->RequestVideoStandard((ATVideoStandard)-1); } catch(const MyError&) { invalidRejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,invalidRejected&&sim.GetVideoStandard()==video&&sim.GetColdStartId()==afterMode);
	}
	return true;
}

bool ATTestAltirraResetPolicyMacCartridgeAttachDetachAndSecondary(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(false); TempFile primary(@"primary.car"),secondary(@"secondary.car"),notCart(@"not-a-cart.xex"); AT_PORTABLE_TEST_ASSERT(context,CreateCAR(primary,0x71)&&CreateCAR(secondary,0x82)&&CreateXEX(notCart));
		for(const char *command:{"Cart.Attach","Cart.AttachSecond"}) { bool rejected=false; try { ATResetRunCommand(*f.mApp,command); } catch(const MyError&) { rejected=true; } AT_PORTABLE_TEST_ASSERT(context,rejected); }
		f.mApp->SetResetFlags(kResetCart); auto& sim=f.Sim(); const uint32 initialCold=sim.GetColdStartId();
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->AttachCartridge(primary.Wide().c_str())==ATMacMediaResult::Loaded&&f.HasCart(0,primary)&&sim.GetColdStartId()!=initialCold);
		const uint32 loadedCold=sim.GetColdStartId(); const bool loaded=sim.IsRunning(); bool wrongTypeRejected=false;
		try { f.mApp->AttachCartridge(notCart.Wide().c_str()); } catch(const MyError&) { wrongTypeRejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,wrongTypeRejected&&f.HasCart(0,primary)&&sim.GetColdStartId()==loadedCold&&sim.IsRunning()==loaded);
		const uint32 primaryCold=sim.GetColdStartId();
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->AttachCartridge(secondary.Wide().c_str(),true)==ATMacMediaResult::Loaded&&f.HasCart(0,primary)&&f.HasCart(1,secondary)&&sim.GetColdStartId()!=primaryCold);
		const uint32 secondaryCold=sim.GetColdStartId();
		ATResetRunCommand(*f.mApp,"Cart.DetachSecond"); AT_PORTABLE_TEST_ASSERT(context,f.HasCart(0,primary)&&!sim.IsCartridgeAttached(1)&&sim.GetColdStartId()!=secondaryCold);
		ATResetRunCommand(*f.mApp,"Cart.Detach"); AT_PORTABLE_TEST_ASSERT(context,!sim.IsCartridgeAttached(0));
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->DetachCartridge(false));
	}
	return true;
}

bool ATTestAltirraResetPolicyMacAdvancedCartridgePromptAndPausedState(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(true); TempFile oldCart(@"old-running.car"),newCart(@"new-running.car"); AT_PORTABLE_TEST_ASSERT(context,CreateCAR(oldCart,0x52)&&CreateCAR(newCart,0x63));
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->AttachCartridge(oldCart.Wide().c_str())==ATMacMediaResult::Loaded&&f.AdvanceToRunningTicks());
		f.mApp->Pause(true); f.mApp->SetResetFlags(kResetCart); const uint32 cold= f.Sim().GetColdStartId(); const uint64 ticks=f.Sim().GetScheduler()->GetTick64(); const uint16 pc=f.PC();
		ATResetPolicyAlertAutomation *automation=[[ATResetPolicyAlertAutomation alloc] initWithApp:f.mApp title:@"Changing cartridge" acceptTitle:@"Reset and Change" choice:1 destroy:NO]; ATResetScheduleAlert(automation);
		const auto cancelled=f.mApp->AttachCartridge(newCart.Wide().c_str()); const bool saw=automation->mSawExpectedAlert,timeout=automation->mTimedOut; [automation release];
		AT_PORTABLE_TEST_ASSERT(context,cancelled==ATMacMediaResult::Cancelled&&saw&&!timeout&&f.HasCart(0,oldCart)&&f.Sim().GetColdStartId()==cold&&f.Sim().GetScheduler()->GetTick64()==ticks&&f.PC()==pc&&!f.Sim().IsRunning());
		automation=[[ATResetPolicyAlertAutomation alloc] initWithApp:f.mApp title:@"Changing cartridge" acceptTitle:@"Reset and Change" choice:0 destroy:NO]; ATResetScheduleAlert(automation);
		const auto accepted=f.mApp->AttachCartridge(newCart.Wide().c_str()); const bool acceptSaw=automation->mSawExpectedAlert,acceptTimeout=automation->mTimedOut; [automation release];
		AT_PORTABLE_TEST_ASSERT(context,accepted==ATMacMediaResult::Loaded&&acceptSaw&&!acceptTimeout&&f.HasCart(0,newCart)&&f.Sim().GetColdStartId()!=cold&&!f.Sim().IsRunning());
	}
	return true;
}

bool ATTestAltirraResetPolicyMacCartridgeOffAndForcedMode(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(false); TempFile cart(@"nocold.car"); AT_PORTABLE_TEST_ASSERT(context,CreateCAR(cart,0x91)); auto& sim=f.Sim(); AT_PORTABLE_TEST_ASSERT(context,f.AdvanceToRunningTicks()); f.mApp->SetResetFlags(0);
		const uint32 cold=sim.GetColdStartId(); const uint64 tick=sim.GetScheduler()->GetTick64(); const uint16 pc=f.PC(); const bool running=sim.IsRunning();
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->AttachCartridge(cart.Wide().c_str())==ATMacMediaResult::Loaded&&f.HasCart(0,cart)&&sim.GetColdStartId()==cold&&sim.GetScheduler()->GetTick64()==tick&&sim.IsRunning()==running);
		const uint32 beforeDetach=sim.GetColdStartId(); AT_PORTABLE_TEST_ASSERT(context,f.mApp->DetachCartridge(false)&&sim.GetColdStartId()==beforeDetach&&sim.GetScheduler()->GetTick64()==tick&&sim.IsRunning()==running);
		// A type that requires a machine-mode switch still cold resets even with its policy bit off.
		TempFile cart5200(@"forced-5200.car"); AT_PORTABLE_TEST_ASSERT(context,CreateCAR(cart5200,0xA2,kATCartridgeMode_5200_8K));
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->AttachCartridge(cart5200.Wide().c_str(),false,false)==ATMacMediaResult::Needs5200&&sim.GetHardwareMode()!=kATHardwareMode_5200);
		f.mApp->Pause(true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->AttachCartridge(cart5200.Wide().c_str(),false,true)==ATMacMediaResult::Loaded&&sim.GetHardwareMode()==kATHardwareMode_5200&&sim.GetColdStartId()!=beforeDetach&&!sim.IsRunning());
		(void)pc;
	}
	return true;
}

bool ATTestAltirraResetPolicyMacDirtyCartridgeCancelAndAccept(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(true); TempFile oldCart(@"dirty-old.car"),newCart(@"dirty-new.car"); AT_PORTABLE_TEST_ASSERT(context,CreateCAR(oldCart,0xB1,kATCartridgeMode_TelelinkII)&&CreateCAR(newCart,0xC2));
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->AttachCartridge(oldCart.Wide().c_str())==ATMacMediaResult::Loaded); f.mApp->SetResetFlags(0);
		f.Sim().DebugGlobalWriteByte(0x8005,0x27); f.Sim().DebugGlobalWriteByte(0xD500,0);
		vdrefptr<IATCartridgeImage> original(f.Cart()->GetImage());
		AT_PORTABLE_TEST_ASSERT(context,f.Cart()->IsDirty()&&original->IsDirty()&&static_cast<const uint8 *>(original->GetBuffer())[8197]==0xF7);
		ATResetPolicyAlertAutomation *automation=[[ATResetPolicyAlertAutomation alloc] initWithApp:f.mApp title:@"Unsaved Items" acceptTitle:@"Discard and Attach" choice:1 destroy:NO]; ATResetScheduleAlert(automation);
		const auto cancelled=f.mApp->AttachCartridge(newCart.Wide().c_str()); const bool saw=automation->mSawExpectedAlert, timeout=automation->mTimedOut; [automation release];
		AT_PORTABLE_TEST_ASSERT(context,cancelled==ATMacMediaResult::Cancelled&&saw&&!timeout&&f.HasCart(0,oldCart)&&f.Cart()->GetImage()==original&&f.Cart()->IsDirty()&&original->IsDirty()&&static_cast<const uint8 *>(original->GetBuffer())[8197]==0xF7);
		const uint32 cold=f.Sim().GetColdStartId(); automation=[[ATResetPolicyAlertAutomation alloc] initWithApp:f.mApp title:@"Unsaved Items" acceptTitle:@"Discard and Attach" choice:0 destroy:NO]; ATResetScheduleAlert(automation);
		const auto accepted=f.mApp->AttachCartridge(newCart.Wide().c_str()); const bool acceptedAlert=automation->mSawExpectedAlert,acceptedTimeout=automation->mTimedOut; [automation release];
		AT_PORTABLE_TEST_ASSERT(context,accepted==ATMacMediaResult::Loaded&&acceptedAlert&&!acceptedTimeout&&f.HasCart(0,newCart)&&f.Sim().GetColdStartId()==cold);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->AttachCartridge(oldCart.Wide().c_str())==ATMacMediaResult::Loaded);
		f.Sim().DebugGlobalWriteByte(0x8005,0x29); f.Sim().DebugGlobalWriteByte(0xD500,0);
		original=f.Cart()->GetImage();
		AT_PORTABLE_TEST_ASSERT(context,f.Cart()->IsDirty()&&static_cast<const uint8 *>(original->GetBuffer())[8197]==0xF9);
		automation=[[ATResetPolicyAlertAutomation alloc] initWithApp:f.mApp title:@"Unsaved Items" acceptTitle:@"Discard and Detach" choice:1 destroy:NO]; ATResetScheduleAlert(automation);
		const bool detachedCancelled=f.mApp->DetachCartridge(); const bool detachSaw=automation->mSawExpectedAlert,detachTimeout=automation->mTimedOut; [automation release];
		AT_PORTABLE_TEST_ASSERT(context,!detachedCancelled&&detachSaw&&!detachTimeout&&f.HasCart(0,oldCart)&&f.Cart()->GetImage()==original&&f.Cart()->IsDirty()&&static_cast<const uint8 *>(original->GetBuffer())[8197]==0xF9&&f.Sim().GetColdStartId()==cold);
		automation=[[ATResetPolicyAlertAutomation alloc] initWithApp:f.mApp title:@"Unsaved Items" acceptTitle:@"Discard and Detach" choice:0 destroy:NO]; ATResetScheduleAlert(automation);
		const bool detached=f.mApp->DetachCartridge(); const bool detachAcceptedSaw=automation->mSawExpectedAlert,detachAcceptedTimeout=automation->mTimedOut; [automation release];
		AT_PORTABLE_TEST_ASSERT(context,detached&&detachAcceptedSaw&&!detachAcceptedTimeout&&!f.Sim().IsCartridgeAttached(0)&&f.Sim().GetColdStartId()==cold);
	}
	return true;
}

bool ATTestAltirraResetPolicyMacGenericOpenAndForceAPI(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(false); TempFile cart(@"generic-open.car"); AT_PORTABLE_TEST_ASSERT(context,CreateCAR(cart,0xD4)); auto& sim=f.Sim(); AT_PORTABLE_TEST_ASSERT(context,f.AdvanceToRunningTicks());
		f.mApp->SetResetFlags(kResetCart); const uint32 cold=sim.GetColdStartId(); const uint64 ticks=sim.GetScheduler()->GetTick64();
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->OpenFile(cart.Wide().c_str(),false,false)==ATMacMediaResult::Loaded&&sim.GetColdStartId()==cold&&sim.GetScheduler()->GetTick64()==ticks);
		const uint32 beforeBasic=sim.GetColdStartId(); f.mApp->SetBASIC(!sim.IsBASICEnabled()); AT_PORTABLE_TEST_ASSERT(context,sim.GetColdStartId()!=beforeBasic);
		const uint32 beforeVideo=sim.GetColdStartId(); f.mApp->SetVideoStandard(sim.GetVideoStandard()==kATVideoStandard_PAL ? kATVideoStandard_NTSC : kATVideoStandard_PAL); AT_PORTABLE_TEST_ASSERT(context,sim.GetColdStartId()!=beforeVideo);
	}
	return true;
}

bool ATTestAltirraResetPolicyMacPreferencesAndDestroyDuringAlert(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; NSUserDefaults *defaults=NSUserDefaults.standardUserDefaults; NSString *key=[NSString stringWithUTF8String:kPreferenceKey];
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetResetFlags()==kResetDefault); f.Create(false,true); f.mApp->SetResetFlags(0x80000002u); f.mApp->Destroy(); f.Create(false,true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetResetFlags()==0x80000002u);
		[defaults setInteger:7 forKey:key]; f.mApp->Destroy(); f.Create(false,false); AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetResetFlags()==kResetDefault); f.mApp->SetResetFlags(0); f.mApp->Destroy(); AT_PORTABLE_TEST_ASSERT(context,[[defaults objectForKey:key] integerValue]==7);
		id invalid[]={@"1",@1.25,@(-1),@((unsigned long long)UINT32_MAX+1),@((double)NAN),@((double)INFINITY)};
		for(id v:invalid) { [defaults setObject:v forKey:key]; f.Create(false,true); AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetResetFlags()==kResetDefault); f.mApp->Destroy(); }
		[defaults setObject:@((unsigned long long)UINT32_MAX) forKey:key]; f.Create(false,true); AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetResetFlags()==UINT32_MAX); f.mApp->Destroy();
		Fixture d; d.Create(true); TempFile cart(@"destroy-alert.car"); AT_PORTABLE_TEST_ASSERT(context,CreateCAR(cart,0xE3)); AT_PORTABLE_TEST_ASSERT(context,d.AdvanceToRunningTicks()); d.mApp->SetResetFlags(kResetCart);
		ATResetPolicyAlertAutomation *automation=[[ATResetPolicyAlertAutomation alloc] initWithApp:d.mApp title:@"Changing cartridge" acceptTitle:@"Reset and Change" choice:1 destroy:YES]; ATResetScheduleAlert(automation);
		const auto result=d.mApp->AttachCartridge(cart.Wide().c_str()); const bool saw=automation->mSawExpectedAlert, timeout=automation->mTimedOut; [automation release];
		AT_PORTABLE_TEST_ASSERT(context,result==ATMacMediaResult::Cancelled&&saw&&!timeout&&!d.mApp->GetWindow().IsValid()); d.Create(false,false); AT_PORTABLE_TEST_ASSERT(context,d.mApp->GetWindow().IsValid());
	}
	return true;
}
