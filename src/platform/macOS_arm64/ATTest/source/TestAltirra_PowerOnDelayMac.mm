// Exercise native power-on delay settings against the production simulator.
#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <commands_macos.h>
#include <at/attest/portabletest.h>
#include <vd2/system/Error.h>
#include <vd2/system/registrymemory.h>
#include <chrono>
#include <climits>
#include <cmath>
#include <string>

namespace {
struct PowerOnDelayDefaultsGuard {
	static constexpr const char *kKey="Altirra.Mac.PowerOnDelay";
	id mValue=nil;
	bool mHad=false;
	PowerOnDelayDefaultsGuard() {
		NSUserDefaults *defaults=NSUserDefaults.standardUserDefaults; NSString *key=[NSString stringWithUTF8String:kKey];
		mValue=[[defaults objectForKey:key] retain]; mHad=mValue!=nil; [defaults removeObjectForKey:key];
	}
	~PowerOnDelayDefaultsGuard() {
		NSString *key=[NSString stringWithUTF8String:kKey];
		if(mHad) [NSUserDefaults.standardUserDefaults setObject:mValue forKey:key]; else [NSUserDefaults.standardUserDefaults removeObjectForKey:key];
		[mValue release];
	}
};

struct PowerOnDelayFixture {
	IVDRegistryProvider *mPreviousProvider=VDGetRegistryProvider();
	VDStringA mPreviousKey{VDRegistryAppKey::getDefaultKey()};
	VDRegistryProviderMemory mRegistry;
	PowerOnDelayDefaultsGuard mDefaults;
	vdrefptr<ATMacApplication> mApp=ATCreateMacApplication();
	PowerOnDelayFixture() { VDSetRegistryProvider(&mRegistry); VDRegistryAppKey::setDefaultKey("NativePowerOnDelayTests"); }
	~PowerOnDelayFixture() { if(mApp) mApp->Destroy(); VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mPreviousProvider); }
	void Create(bool persist=false) {
		ATMacApplicationOptions options; options.visible=false; options.runTimer=false; options.persistPreferences=persist; options.muted=true; options.allowFilePanels=false; options.observeApplicationActivity=false; mApp->Create(options);
	}
	std::string Screen() {
		auto& sim=mApp->GetSimulator(); const uint16 base=sim.DebugReadWord(0x58); std::string text;
		for(unsigned i=0;i<960;++i) { const uint8 c=sim.DebugReadByte(uint16(base+i))&127; text.push_back(char(c<64?c+32:c<96?c-64:c)); } return text;
	}
	bool AdvanceUntil(const vdfunction<bool()>& ready,unsigned maxCalls=1200) {
		for(unsigned i=0;i<maxCalls;++i) { if(ready()) return true; mApp->Advance(1.0/60); CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false); }
		return ready();
	}
	bool Boot() {
		Create();
		const bool ready=AdvanceUntil([&] { const auto text=Screen(); return text.find("Altirra 8K BASIC")!=std::string::npos && text.find("Ready")!=std::string::npos; });
		return ready;
	}
	bool AdvanceOneFrame() {
		auto& antic=mApp->GetSimulator().GetAntic(); const uint32 frame=antic.GetRawFrameCounter();
		for(unsigned i=0;i<8 && antic.GetRawFrameCounter()==frame;++i) { mApp->Advance(1.0/60); CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false); }
		return antic.GetRawFrameCounter()>frame;
	}
	bool AdvanceFrames(uint32 count) {
		for(uint32 i=0;i<count;++i) if(!AdvanceOneFrame()) return false;
		return true;
	}
};
}

bool ATTestAltirraPowerOnDelayMacCommandsAndNoReset(ATPortableTestContext& context) {
	@autoreleasepool {
		PowerOnDelayFixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot()); auto& sim=f.mApp->GetSimulator();
		struct Case { const char *command; int value; };
		const Case cases[]={
			{"System.PowerOnDelayAuto",-1}, {"System.PowerOnDelayNone",0}, {"System.PowerOnDelay1s",10}, {"System.PowerOnDelay2s",20}, {"System.PowerOnDelay3s",30}
		};
		for(const auto& item:cases) {
			const uint64 tick=sim.GetScheduler()->GetTick64(); const uint16 pc=sim.GetCPU().GetPC(); const uint32 cold=sim.GetColdStartId(); const bool running=sim.IsRunning();
			ATExecuteMacUICommand(*f.mApp,item.command,true);
			AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetPowerOnDelay()==item.value && sim.GetScheduler()->GetTick64()==tick && sim.GetCPU().GetPC()==pc && sim.GetColdStartId()==cold && sim.IsRunning()==running);
			bool rejected=false; try { std::string invalid=item.command; invalid+=" extra"; ATExecuteMacUICommand(*f.mApp,invalid.c_str(),true); } catch(const MyError&) { rejected=true; }
			AT_PORTABLE_TEST_ASSERT(context,rejected && f.mApp->GetPowerOnDelay()==item.value && sim.GetScheduler()->GetTick64()==tick && sim.GetCPU().GetPC()==pc && sim.GetColdStartId()==cold);
		}
		f.mApp->SetPowerOnDelay(-17);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetPowerOnDelay()==-17 && sim.GetScheduler()->GetTick64()>0);
	}
	return true;
}

bool ATTestAltirraPowerOnDelayMacAppliesOnNextColdReset(ATPortableTestContext& context) {
	@autoreleasepool {
		PowerOnDelayFixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot()); auto& sim=f.mApp->GetSimulator();
		const uint32 cold=sim.GetColdStartId(); const uint64 tick=sim.GetScheduler()->GetTick64(); const uint16 pc=sim.GetCPU().GetPC();
		f.mApp->SetPowerOnDelay(10);
		AT_PORTABLE_TEST_ASSERT(context,sim.IsPowered() && sim.IsRunning() && sim.GetColdStartId()==cold && sim.GetScheduler()->GetTick64()==tick && sim.GetCPU().GetPC()==pc);
		f.mApp->Reset(true);
		AT_PORTABLE_TEST_ASSERT(context,!sim.IsPowered() && sim.IsRunning() && sim.GetColdStartId()!=cold);
		AT_PORTABLE_TEST_ASSERT(context,f.AdvanceFrames(59) && !sim.IsPowered());
		AT_PORTABLE_TEST_ASSERT(context,f.AdvanceFrames(2) && sim.IsPowered());
	}
	return true;
}

bool ATTestAltirraPowerOnDelayMacPALAndNTSCThresholds(ATPortableTestContext& context) {
	@autoreleasepool {
		for(ATVideoStandard standard:{kATVideoStandard_NTSC,kATVideoStandard_PAL}) {
			PowerOnDelayFixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot()); auto& sim=f.mApp->GetSimulator();
			f.mApp->SetVideoStandard(standard); f.mApp->SetPowerOnDelay(10); f.mApp->Reset(true);
			const uint32 delayFrames=standard==kATVideoStandard_PAL ? 50 : 60;
			AT_PORTABLE_TEST_ASSERT(context,!sim.IsPowered() && sim.IsRunning());
			AT_PORTABLE_TEST_ASSERT(context,f.AdvanceFrames(delayFrames-1) && !sim.IsPowered());
			AT_PORTABLE_TEST_ASSERT(context,f.AdvanceFrames(2) && sim.IsPowered());
		}
	}
	return true;
}

bool ATTestAltirraPowerOnDelayMacPreferenceStartupAndRecreate(ATPortableTestContext& context) {
	@autoreleasepool {
		PowerOnDelayFixture f; NSUserDefaults *defaults=NSUserDefaults.standardUserDefaults;
		[defaults setInteger:10 forKey:@"Altirra.Mac.PowerOnDelay"];
		f.Create(true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetPowerOnDelay()==10 && !f.mApp->GetSimulator().IsPowered());
		AT_PORTABLE_TEST_ASSERT(context,f.AdvanceUntil([&] { return f.mApp->GetSimulator().IsPowered(); }));
		f.mApp->SetPowerOnDelay(20); f.mApp->Destroy(); f.Create(true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetPowerOnDelay()==20 && !f.mApp->GetSimulator().IsPowered());
		f.mApp->Destroy(); f.Create(false);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetPowerOnDelay()==0 && f.mApp->GetSimulator().IsPowered());
	}
	return true;
}

bool ATTestAltirraPowerOnDelayMacEmbeddingIgnoresPreferences(ATPortableTestContext& context) {
	@autoreleasepool {
		PowerOnDelayFixture f; NSUserDefaults *defaults=NSUserDefaults.standardUserDefaults;
		[defaults setInteger:30 forKey:@"Altirra.Mac.PowerOnDelay"];
		f.Create(false);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetPowerOnDelay()==0 && f.mApp->GetSimulator().IsPowered());
		f.mApp->SetPowerOnDelay(20); f.mApp->Destroy();
		AT_PORTABLE_TEST_ASSERT(context,[[defaults objectForKey:@"Altirra.Mac.PowerOnDelay"] integerValue]==30);
	}
	return true;
}

bool ATTestAltirraPowerOnDelayMacMalformedPreferencesFallback(ATPortableTestContext& context) {
	@autoreleasepool {
		PowerOnDelayFixture f; NSUserDefaults *defaults=NSUserDefaults.standardUserDefaults;
		id values[]={@"12",@12.5,@((double)NAN),@((double)INFINITY),@((long long)INT_MAX+1),@((long long)INT_MIN-1)};
		for(id value:values) {
			[defaults setObject:value forKey:@"Altirra.Mac.PowerOnDelay"];
			f.Create(true);
			AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetPowerOnDelay()==0 && f.mApp->GetSimulator().IsPowered());
			f.mApp->Destroy();
		}
	}
	return true;
}
