// Exercise app activity handling through NSApp notifications and the real NSTimer.
#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <commands_macos.h>
#include <vd2/system/Error.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>
#include <chrono>
#include <cstdio>
#include <string>

namespace {
struct ActivityDefaultsGuard {
	static constexpr const char *kKey="Altirra.Mac.PauseWhenInactive";
	id mValue=nil;
	bool mHad=false;
	ActivityDefaultsGuard() {
		NSUserDefaults *defaults=NSUserDefaults.standardUserDefaults;
		NSString *key=[NSString stringWithUTF8String:kKey]; mValue=[[defaults objectForKey:key] retain]; mHad=mValue!=nil; [defaults removeObjectForKey:key];
	}
	~ActivityDefaultsGuard() {
		NSString *key=[NSString stringWithUTF8String:kKey];
		if(mHad) [NSUserDefaults.standardUserDefaults setObject:mValue forKey:key]; else [NSUserDefaults.standardUserDefaults removeObjectForKey:key];
		[mValue release];
	}
};

struct ActivityFixture {
	IVDRegistryProvider *mPreviousProvider=VDGetRegistryProvider();
	VDStringA mPreviousKey{VDRegistryAppKey::getDefaultKey()};
	VDRegistryProviderMemory mRegistry;
	ActivityDefaultsGuard mDefaults;
	vdrefptr<ATMacApplication> mApp=ATCreateMacApplication();
	ActivityFixture() { VDSetRegistryProvider(&mRegistry); VDRegistryAppKey::setDefaultKey("NativeApplicationActivityTests"); }
	~ActivityFixture() { if(mApp) mApp->Destroy(); VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mPreviousProvider); }
	void Create(bool timer=true,bool persist=false,bool observe=true) {
		ATMacApplicationOptions options; options.visible=false; options.runTimer=timer; options.persistPreferences=persist; options.muted=true; options.allowFilePanels=false; options.observeApplicationActivity=observe; mApp->Create(options);
	}
	std::string Screen() const {
		auto& sim=mApp->GetSimulator(); const uint16 base=sim.DebugReadWord(0x58); std::string text;
		for(unsigned i=0;i<960;++i) { const uint8 c=sim.DebugReadByte(uint16(base+i))&127; text.push_back(char(c<64?c+32:c<96?c-64:c)); } return text;
	}
	bool PumpUntil(const vdfunction<bool()>& ready,double timeout=6.0) {
		const auto deadline=std::chrono::steady_clock::now()+std::chrono::duration<double>(timeout);
		while(std::chrono::steady_clock::now()<deadline) { if(ready()) return true; CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.01,false); }
		return ready();
	}
	void PumpFor(double duration) {
		const auto deadline=std::chrono::steady_clock::now()+std::chrono::duration<double>(duration);
		while(std::chrono::steady_clock::now()<deadline) CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.01,false);
	}
	bool Boot() {
		Create(true,false,true); Activate();
		const bool ready=PumpUntil([&] { const auto text=Screen(); return text.find("Altirra 8K BASIC")!=std::string::npos && text.find("Ready")!=std::string::npos; });
		if(!ready) std::fprintf(stderr,"Activity test boot failed: PC=%04X tick=%llu running=%d powered=%d screen=%s\n",mApp->GetSimulator().GetCPU().GetPC(),(unsigned long long)mApp->GetSimulator().GetScheduler()->GetTick64(),mApp->GetSimulator().IsRunning(),mApp->GetSimulator().IsPowered(),Screen().c_str());
		return ready;
	}
	void Resign() { [NSNotificationCenter.defaultCenter postNotificationName:NSApplicationDidResignActiveNotification object:NSApp]; }
	void Activate() { [NSNotificationCenter.defaultCenter postNotificationName:NSApplicationDidBecomeActiveNotification object:NSApp]; }
	bool WaitForTickAfter(uint64 tick,double timeout=3.0) { return PumpUntil([&] { return mApp->GetSimulator().GetScheduler()->GetTick64()>tick; },timeout); }
};
}

bool ATTestAltirraApplicationActivityMacInactiveFreezeAndResume(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivityFixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot()); auto& sim=f.mApp->GetSimulator();
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsPauseWhenInactiveEnabled() && sim.IsRunning() && !sim.IsPaused());
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetWindowCaptionTemplate("isRunning ? \"active\" : \"suspended\""));
		NSWindow *window=reinterpret_cast<NSWindow *>(f.mApp->GetWindow().GetWindowHandle());
		const uint64 initial=sim.GetScheduler()->GetTick64(); AT_PORTABLE_TEST_ASSERT(context,f.WaitForTickAfter(initial));
		f.Resign(); const uint64 frozenTick=sim.GetScheduler()->GetTick64(); const uint16 frozenPC=sim.GetCPU().GetPC();
		f.PumpFor(0.25); AT_PORTABLE_TEST_ASSERT(context,sim.IsRunning() && !sim.IsPaused());
		AT_PORTABLE_TEST_ASSERT(context,sim.GetScheduler()->GetTick64()==frozenTick && sim.GetCPU().GetPC()==frozenPC);
		AT_PORTABLE_TEST_ASSERT(context,[window.title isEqualToString:@"suspended"]);
		f.Activate(); AT_PORTABLE_TEST_ASSERT(context,f.WaitForTickAfter(frozenTick));
		AT_PORTABLE_TEST_ASSERT(context,[window.title isEqualToString:@"active"]);
	}
	return true;
}

bool ATTestAltirraApplicationActivityMacDisabledContinuesAndChildWindow(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivityFixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot()); auto& sim=f.mApp->GetSimulator();
		f.mApp->SetPauseWhenInactiveEnabled(false); f.Resign(); const uint64 before=sim.GetScheduler()->GetTick64();
		AT_PORTABLE_TEST_ASSERT(context,f.WaitForTickAfter(before) && sim.IsRunning() && !sim.IsPaused());
		f.Activate(); f.mApp->SetPauseWhenInactiveEnabled(true);
		const uint64 childBefore=sim.GetScheduler()->GetTick64(); f.mApp->ShowDevices();
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetDevicesUI().IsVisible());
		AT_PORTABLE_TEST_ASSERT(context,f.WaitForTickAfter(childBefore) && sim.IsRunning());
		f.mApp->GetDevicesUI().Hide();
	}
	return true;
}

bool ATTestAltirraApplicationActivityMacManualPauseAndDebuggerStop(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivityFixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot()); auto& sim=f.mApp->GetSimulator();
		f.mApp->Pause(true); const uint64 pausedTick=sim.GetScheduler()->GetTick64(); f.Resign(); f.Activate(); f.PumpFor(0.25);
		AT_PORTABLE_TEST_ASSERT(context,sim.IsPaused() && sim.GetScheduler()->GetTick64()==pausedTick);
		f.mApp->Pause(false); AT_PORTABLE_TEST_ASSERT(context,f.WaitForTickAfter(pausedTick));
		f.mApp->ShowDebugger(); AT_PORTABLE_TEST_ASSERT(context,!sim.IsRunning());
		const uint64 stoppedTick=sim.GetScheduler()->GetTick64(); f.Resign(); f.Activate(); f.PumpFor(0.25);
		AT_PORTABLE_TEST_ASSERT(context,!sim.IsRunning() && sim.GetScheduler()->GetTick64()==stoppedTick);
	}
	return true;
}

bool ATTestAltirraApplicationActivityMacToggleWhileInactive(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivityFixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot()); auto& sim=f.mApp->GetSimulator();
		const uint32 coldStart=sim.GetColdStartId(); f.Resign(); const uint64 before=sim.GetScheduler()->GetTick64();
		bool rejected=false;
		try { ATExecuteMacUICommand(*f.mApp,"System.TogglePauseWhenInactive extra",true); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && f.mApp->IsPauseWhenInactiveEnabled() && sim.GetScheduler()->GetTick64()==before);
		ATExecuteMacUICommand(*f.mApp,"System.TogglePauseWhenInactive",true);
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->IsPauseWhenInactiveEnabled() && sim.GetScheduler()->GetTick64()==before && sim.GetColdStartId()==coldStart);
		AT_PORTABLE_TEST_ASSERT(context,f.WaitForTickAfter(before) && sim.GetColdStartId()==coldStart);
		ATExecuteMacUICommand(*f.mApp,"System.TogglePauseWhenInactive",true); const uint64 frozen=sim.GetScheduler()->GetTick64();
		AT_PORTABLE_TEST_ASSERT(context,sim.GetColdStartId()==coldStart); f.PumpFor(0.25);
		AT_PORTABLE_TEST_ASSERT(context,sim.GetScheduler()->GetTick64()==frozen && sim.IsRunning());
		f.Activate(); AT_PORTABLE_TEST_ASSERT(context,f.WaitForTickAfter(frozen));
	}
	return true;
}

bool ATTestAltirraApplicationActivityMacPersistenceAndEmbeddingOptOut(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivityFixture f; f.Create(true,true,true); AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsPauseWhenInactiveEnabled());
		f.mApp->SetPauseWhenInactiveEnabled(false); f.mApp->Destroy(); f.Create(true,true,true);
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->IsPauseWhenInactiveEnabled());
		f.mApp->Destroy(); f.Create(true,false,true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsPauseWhenInactiveEnabled());
		f.mApp->Destroy(); f.Create(true,false,false); AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsPauseWhenInactiveEnabled());
		f.Resign(); const uint64 before=f.mApp->GetSimulator().GetScheduler()->GetTick64();
		AT_PORTABLE_TEST_ASSERT(context,f.WaitForTickAfter(before) && f.mApp->GetSimulator().IsRunning());
		f.Activate();
	}
	return true;
}

@interface ATActivityCloseFromTitleObserver : NSObject { @public ATMacApplication *app; BOOL closed; }
@end
@implementation ATActivityCloseFromTitleObserver
-(void)observeValueForKeyPath:(NSString *)path ofObject:(id)object change:(NSDictionary *)change context:(void *)context {
	if(closed) return; closed=YES; [object removeObserver:self forKeyPath:@"title"]; if(app) app->Destroy();
}
@end

bool ATTestAltirraApplicationActivityMacDestroyDetachesNotifications(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivityFixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot());
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetWindowCaptionTemplate("isRunning ? \"active\" : \"suspended\""));
		ATActivityCloseFromTitleObserver *observer=[[ATActivityCloseFromTitleObserver alloc] init]; observer->app=f.mApp;
		NSWindow *window=reinterpret_cast<NSWindow *>(f.mApp->GetWindow().GetWindowHandle());
		[window addObserver:observer forKeyPath:@"title" options:0 context:nullptr];
		f.Resign();
		AT_PORTABLE_TEST_ASSERT(context,observer->closed && !f.mApp->GetWindow().IsValid());
		[observer release];
		f.Activate(); f.Resign(); f.Activate();
		f.Create(true,false,false); const uint64 before=f.mApp->GetSimulator().GetScheduler()->GetTick64();
		AT_PORTABLE_TEST_ASSERT(context,f.WaitForTickAfter(before) && f.mApp->GetSimulator().IsRunning());
		f.mApp->Destroy(); f.Create(true,false,true); f.Activate();
		const uint64 active=f.mApp->GetSimulator().GetScheduler()->GetTick64();
		AT_PORTABLE_TEST_ASSERT(context,f.WaitForTickAfter(active));
	}
	return true;
}
