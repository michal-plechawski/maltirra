#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <commands_macos.h>
#include <at/attest/portabletest.h>
#include <at/atcore/devicesnapshot.h>
#include <vd2/system/error.h>

namespace {
struct Fixture {
	vdrefptr<ATMacApplication> app=ATCreateMacApplication();
	explicit Fixture(bool allowFilePanels=false) { Create(allowFilePanels); }
	~Fixture() { if(app) app->Destroy(); }
	void Create(bool allowFilePanels=false) {
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible=false;
		options.runTimer=false;
		options.persistPreferences=false;
		options.muted=true;
		options.allowFilePanels=allowFilePanels;
		app->Create(options);
	}
};

struct SnapshotStatusProbe final : IATDeviceSnapshot {
	void GetSnapshotStatus(ATSnapshotStatus& status) const override { status.mbPartialAccuracy=true; }
	void LoadState(const IATObjectState *,ATSnapshotContext&) override {}
	vdrefptr<IATObjectState> SaveState(ATSnapshotContext&) const override { return {}; }
};

std::string ScreenText(ATMacApplication& app) {
	auto& sim=app.GetSimulator();
	const uint16 base=sim.DebugReadWord(0x58);
	std::string text;
	for(unsigned i=0;i<960;++i) {
		const uint8 c=sim.DebugReadByte(uint16(base+i))&127;
		text.push_back(char(c<64?c+32:c<96?c-64:c));
	}
	return text;
}
bool BootReady(ATMacApplication& app) {
	for(unsigned i=0;i<900;++i) {
		const std::string screen=ScreenText(app);
		if(screen.find("Altirra 8K BASIC")!=std::string::npos&&screen.find("Ready")!=std::string::npos) return true;
		app.Advance(1.0/60);
		CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
	}
	return false;
}

void RunQuick(ATMacApplication& app,const char *command) {
	ATExecuteMacUICommand(app,command,true);
}
}

namespace {
NSButton *FindButton(NSView *view,NSString *title) {
	if([view isKindOfClass:NSButton.class] && [((NSButton *)view).title isEqualToString:title]) return (NSButton *)view;
	for(NSView *child in view.subviews) if(NSButton *found=FindButton(child,title)) return found;
	return nil;
}
bool ContainsText(NSView *view,NSString *text) {
	if([view isKindOfClass:NSTextField.class]&&[((NSTextField *)view).stringValue containsString:text]) return true;
	for(NSView *child in view.subviews) if(ContainsText(child,text)) return true;
	return false;
}
}

@interface ATQuickStateCancelAutomation : NSObject {
@public NSInteger mTicks; BOOL mSawWarning; BOOL mTimedOut; BOOL mBusySaveRejected; BOOL mBusyLoadRejected; BOOL mRAMUnchanged; ATMacApplication *mApp;
}
-(void)run:(NSTimer *)timer;
@end

@implementation ATQuickStateCancelAutomation
-(void)run:(NSTimer *)timer {
	++mTicks;
	NSWindow *window=NSApp.modalWindow;
	if(window && ContainsText(window.contentView,@"Unstable save state")) {
		mSawWarning=YES;
		const uint8 before=mApp->GetSimulator().DebugReadByte(0x7567);
		mBusySaveRejected=!mApp->QuickSaveState();
		mBusyLoadRejected=!mApp->QuickLoadState();
		mRAMUnchanged=before==mApp->GetSimulator().DebugReadByte(0x7567);
		if(NSButton *cancel=FindButton(window.contentView,@"Cancel")) [cancel performClick:nil];
		[timer invalidate];
		return;
	}
	if(mTicks>400) {
		mTimedOut=YES;
		if(NSButton *cancel=FindButton(window.contentView,@"Cancel")) [cancel performClick:nil];
		else [NSApp stopModalWithCode:NSModalResponseCancel];
		[timer invalidate];
	}
}
@end

bool ATTestAltirraQuickStateMacEmptyLoadAndArguments(ATPortableTestContext& context) {
	Fixture f;
	auto& sim=f.app->GetSimulator();
	sim.DebugGlobalWriteByte(0x7123,0xA6);
	sim.GetCPU().SetPC(0x3456);
	const bool wasRunning=sim.IsRunning();
	AT_PORTABLE_TEST_ASSERT(context,!f.app->HasQuickState());
	AT_PORTABLE_TEST_ASSERT(context,!f.app->QuickLoadState());
	RunQuick(*f.app,"File.QuickLoadState");
	AT_PORTABLE_TEST_ASSERT(context,sim.DebugReadByte(0x7123)==0xA6&&sim.GetCPU().GetPC()==0x3456&&sim.IsRunning()==wasRunning);
	for(const char *command : {"File.QuickSaveState unexpected","File.QuickLoadState unexpected"}) {
		bool rejected=false;
		try { RunQuick(*f.app,command); }
		catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected&&!f.app->HasQuickState()&&sim.DebugReadByte(0x7123)==0xA6&&sim.GetCPU().GetPC()==0x3456);
	}
	return true;
}

bool ATTestAltirraQuickStateMacRAMCPUAndExecution(ATPortableTestContext& context) {
	Fixture f;
	AT_PORTABLE_TEST_ASSERT(context,BootReady(*f.app));
	auto& sim=f.app->GetSimulator();
	f.app->Pause(true);
	const uint8 program[]={0xEE,0x00,0x70,0x4C,0x00,0x20}; // INC $7000; JMP $2000
	for(size_t i=0;i<sizeof program;++i) sim.DebugGlobalWriteByte(0x2000+(uint32)i,program[i]);
	sim.DebugGlobalWriteByte(0x7000,0);
	sim.GetCPU().SetPC(0x2000);
	RunQuick(*f.app,"File.QuickSaveState");
	AT_PORTABLE_TEST_ASSERT(context,f.app->HasQuickState());
	f.app->Pause(false);
	f.app->Advance(0.02);
	AT_PORTABLE_TEST_ASSERT(context,sim.DebugReadByte(0x7000)>0&&sim.IsRunning());
	f.app->Pause(true);
	sim.DebugGlobalWriteByte(0x7000,0x5A);
	sim.GetCPU().SetPC(0x4567);
	RunQuick(*f.app,"File.QuickLoadState");
	AT_PORTABLE_TEST_ASSERT(context,sim.DebugReadByte(0x7000)==0&&sim.GetCPU().GetPC()==0x2000&&!sim.IsRunning());
	f.app->Pause(false);
	f.app->Advance(0.02);
	AT_PORTABLE_TEST_ASSERT(context,sim.DebugReadByte(0x7000)>0&&sim.IsRunning());
	return true;
}

bool ATTestAltirraQuickStateMacReplaceAndRepeatLoad(ATPortableTestContext& context) {
	Fixture f;
	auto& sim=f.app->GetSimulator();
	f.app->Pause(true);
	sim.DebugGlobalWriteByte(0x7234,0x11);
	RunQuick(*f.app,"File.QuickSaveState");
	sim.DebugGlobalWriteByte(0x7234,0x22);
	RunQuick(*f.app,"File.QuickSaveState");
	AT_PORTABLE_TEST_ASSERT(context,sim.DebugReadByte(0x7234)==0x22&&f.app->HasQuickState());
	sim.DebugGlobalWriteByte(0x7234,0x33);
	RunQuick(*f.app,"File.QuickLoadState");
	AT_PORTABLE_TEST_ASSERT(context,sim.DebugReadByte(0x7234)==0x22);
	sim.DebugGlobalWriteByte(0x7234,0x44);
	RunQuick(*f.app,"File.QuickLoadState");
	AT_PORTABLE_TEST_ASSERT(context,sim.DebugReadByte(0x7234)==0x22);
	return true;
}

bool ATTestAltirraQuickStateMacLifecycleAndAppIsolation(ATPortableTestContext& context) {
	Fixture first;
	Fixture second;
	first.app->Pause(true);
	second.app->Pause(true);
	auto& firstSim=first.app->GetSimulator();
	auto& secondSim=second.app->GetSimulator();
	firstSim.DebugGlobalWriteByte(0x7345,0xA1);
	RunQuick(*first.app,"File.QuickSaveState");
	AT_PORTABLE_TEST_ASSERT(context,first.app->HasQuickState()&&!second.app->HasQuickState());
	secondSim.DebugGlobalWriteByte(0x7345,0xB2);
	RunQuick(*second.app,"File.QuickSaveState");
	AT_PORTABLE_TEST_ASSERT(context,second.app->HasQuickState());
	firstSim.DebugGlobalWriteByte(0x7345,0xC3);
	RunQuick(*first.app,"File.QuickLoadState");
	AT_PORTABLE_TEST_ASSERT(context,firstSim.DebugReadByte(0x7345)==0xA1&&secondSim.DebugReadByte(0x7345)==0xB2);
	secondSim.DebugGlobalWriteByte(0x7345,0xD4);
	RunQuick(*second.app,"File.QuickLoadState");
	AT_PORTABLE_TEST_ASSERT(context,secondSim.DebugReadByte(0x7345)==0xB2&&firstSim.DebugReadByte(0x7345)==0xA1);
	first.app->Destroy();
	AT_PORTABLE_TEST_ASSERT(context,!first.app->HasQuickState()&&!first.app->QuickLoadState());
	first.Create();
	AT_PORTABLE_TEST_ASSERT(context,!first.app->HasQuickState()&&!first.app->QuickLoadState());
	return true;
}

bool ATTestAltirraQuickStateMacPartialSaveCancellation(ATPortableTestContext& context) {
	Fixture headless;
	auto& headlessSim=headless.app->GetSimulator();
	headless.app->Pause(true);
	headlessSim.DebugGlobalWriteByte(0x7456,0xA1);
	AT_PORTABLE_TEST_ASSERT(context,headless.app->QuickSaveState()&&headless.app->HasQuickState());
	SnapshotStatusProbe headlessProbe;
	headlessSim.SetFrontEnd(&headlessProbe);
	headlessSim.DebugGlobalWriteByte(0x7456,0xB2);
	AT_PORTABLE_TEST_ASSERT(context,!headless.app->QuickSaveState()&&headless.app->HasQuickState());
	headlessSim.SetFrontEnd(nullptr);
	AT_PORTABLE_TEST_ASSERT(context,headless.app->QuickLoadState()&&headlessSim.DebugReadByte(0x7456)==0xA1);

	Fixture interactive(true);
	auto& interactiveSim=interactive.app->GetSimulator();
	interactive.app->Pause(true);
	interactiveSim.DebugGlobalWriteByte(0x7567,0xC3);
	AT_PORTABLE_TEST_ASSERT(context,interactive.app->QuickSaveState()&&interactive.app->HasQuickState());
	SnapshotStatusProbe interactiveProbe;
	interactiveSim.SetFrontEnd(&interactiveProbe);
	interactiveSim.DebugGlobalWriteByte(0x7567,0xD4);
	ATQuickStateCancelAutomation *automation=[[ATQuickStateCancelAutomation alloc] init];
	automation->mApp=interactive.app;
	NSTimer *timer=[NSTimer timerWithTimeInterval:0.01 target:automation selector:@selector(run:) userInfo:nil repeats:YES];
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSModalPanelRunLoopMode];
	const bool saved=interactive.app->QuickSaveState();
	[timer invalidate];
	interactiveSim.SetFrontEnd(nullptr);
	AT_PORTABLE_TEST_ASSERT(context,!saved&&automation->mSawWarning&&!automation->mTimedOut&&automation->mBusySaveRejected&&automation->mBusyLoadRejected&&automation->mRAMUnchanged&&interactive.app->HasQuickState());
	AT_PORTABLE_TEST_ASSERT(context,interactive.app->QuickLoadState()&&interactiveSim.DebugReadByte(0x7567)==0xC3);
	[automation release];
	return true;
}
