// Native speed-control tests over the production app, scheduler and audio path.
#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <commands_macos.h>
#include <speedtiming.h>
#include <at/attest/portabletest.h>
#include <vd2/system/Error.h>
#include <vd2/system/registrymemory.h>
#include <at/ataudio/audiooutput.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>

namespace {
struct DefaultsGuard {
	static constexpr const char *kKeys[]={"Altirra.Mac.SpeedModifier","Altirra.Mac.FrameRateMode","Altirra.Mac.Turbo","Altirra.Mac.SlowMotion"};
	id mValues[4]{};
	bool mHad[4]{};
	DefaultsGuard() {
		NSUserDefaults *defaults=NSUserDefaults.standardUserDefaults;
		for(unsigned i=0;i<4;++i) {
			NSString *key=[NSString stringWithUTF8String:kKeys[i]];
			id value=[defaults objectForKey:key];
			mHad[i]=value!=nil; mValues[i]=[value retain];
			[defaults removeObjectForKey:key];
		}
	}
	~DefaultsGuard() {
		NSUserDefaults *defaults=NSUserDefaults.standardUserDefaults;
		for(unsigned i=0;i<4;++i) {
			NSString *key=[NSString stringWithUTF8String:kKeys[i]];
			if(mHad[i]) [defaults setObject:mValues[i] forKey:key];
			else [defaults removeObjectForKey:key];
			[mValues[i] release];
		}
	}
};

struct Fixture {
	IVDRegistryProvider *previous=VDGetRegistryProvider();
	VDStringA previousKey {VDRegistryAppKey::getDefaultKey()};
	VDRegistryProviderMemory registry;
	DefaultsGuard defaults;
	vdrefptr<ATMacApplication> app=ATCreateMacApplication();
	Fixture() { VDSetRegistryProvider(&registry); VDRegistryAppKey::setDefaultKey("NativeSpeedApplicationTests"); }
	~Fixture() { if(app) app->Destroy(); VDRegistryAppKey::setDefaultKey(previousKey.c_str()); VDSetRegistryProvider(previous); }
	void Create(bool persist=false) {
		ATMacApplicationOptions options; options.observeApplicationActivity=false; options.visible=false; options.runTimer=false; options.persistPreferences=persist; options.muted=true; options.allowFilePanels=false;
		app->Create(options);
	}
	std::string Screen() const {
		auto& sim=app->GetSimulator(); const uint16 base=sim.DebugReadWord(0x58); std::string text;
		for(unsigned i=0;i<960;++i) { const uint8 c=sim.DebugReadByte(uint16(base+i))&127; text.push_back(char(c<64?c+32:c<96?c-64:c)); }
		return text;
	}
	bool Until(const vdfunction<bool()>& ready) {
		for(unsigned i=0;i<900;++i) { if(ready()) return true; app->Advance(1.0/60); CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false); }
		return ready();
	}
	bool BootReady() {
		Create();
		const bool result=Until([&] { const auto s=Screen(); return s.find("Altirra 8K BASIC")!=std::string::npos && s.find("Ready")!=std::string::npos; });
		if(!result) std::fprintf(stderr,"Speed test boot failed: PC=%04X tick=%llu screen=%s\n",app->GetSimulator().GetCPU().GetPC(),(unsigned long long)app->GetSimulator().GetScheduler()->GetTick64(),Screen().c_str());
		return result;
	}
};
bool Close(double a,double b,double tolerance=1e-6) { return std::abs(a-b)<=tolerance*std::max({1.0,std::abs(a),std::abs(b)}); }
}

bool ATTestAltirraSpeedMacRateBudgetAndAudio(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.BootReady());
		auto& sim=f.app->GetSimulator();
		struct Case { float modifier; double scale; };
		const Case cases[]={{-0.75f,0.25},{-0.5f,0.5},{0.0f,1.0},{1.0f,2.0}};
		for(const auto& item:cases) {
			f.app->SetTurboEnabled(false); f.app->SetTurboPulse(false); f.app->SetSlowMotionEnabled(false);
			f.app->SetFrameRateMode(kATFrameRateMode_Hardware); f.app->SetSpeedModifier(item.modifier);
			const auto timing=ATComputeSpeedTiming(sim.GetVideoStandard(),kATFrameRateMode_Hardware,item.modifier,false,false,0.5f);
			const double expectedCycles=0.15*timing.mCyclesPerSecond*timing.mRate;
			const uint64 start=sim.GetScheduler()->GetTick64();
			f.app->Advance(0.15);
			for(unsigned i=0;i<96 && double(sim.GetScheduler()->GetTick64()-start)<expectedCycles;++i) {
				f.app->Advance(0); CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
			}
			const double actualCycles=double(sim.GetScheduler()->GetTick64()-start);
			const double frameCycles=timing.mRawSecondsPerFrame*timing.mCyclesPerSecond;
			AT_PORTABLE_TEST_ASSERT(context,actualCycles+1>=expectedCycles && actualCycles<=expectedCycles+frameCycles+2048);
			const auto audio=sim.GetAudioOutput()->GetAudioStatus();
			AT_PORTABLE_TEST_ASSERT(context,Close(audio.mExpectedRate,timing.mCyclesPerSecond/28.0));
			AT_PORTABLE_TEST_ASSERT(context,Close(timing.mRate,item.scale));
		}
	}
	return true;
}

bool ATTestAltirraSpeedMacFrameModesAndVideoStandards(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.BootReady()); auto& sim=f.app->GetSimulator();
		const ATVideoStandard standards[]={kATVideoStandard_NTSC,kATVideoStandard_PAL,kATVideoStandard_SECAM,kATVideoStandard_PAL60,kATVideoStandard_NTSC50};
		const char *commands[]={"System.FrameRateModeHardware","System.FrameRateModeBroadcast","System.FrameRateModeIntegral"};
		for(ATVideoStandard standard:standards) {
			f.app->SetVideoStandard(standard);
			const uint64 coldStart=sim.GetColdStartId();
			for(unsigned i=0;i<3;++i) {
				ATExecuteMacUICommand(*f.app,commands[i],true);
				const auto mode=(ATFrameRateMode)i;
				AT_PORTABLE_TEST_ASSERT(context,f.app->GetFrameRateMode()==mode && sim.GetColdStartId()==coldStart);
				const auto timing=ATComputeSpeedTiming(standard,mode,0.0f,false,false,0.5f);
				AT_PORTABLE_TEST_ASSERT(context,Close(sim.GetAudioOutput()->GetAudioStatus().mExpectedRate,timing.mCyclesPerSecond/28.0));
			}
		}
	}
	return true;
}

bool ATTestAltirraSpeedMacWarpSourcesAndSlowMotion(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.BootReady()); auto& sim=f.app->GetSimulator();
		ATExecuteMacUICommand(*f.app,"System.ToggleWarpSpeed",true);
		AT_PORTABLE_TEST_ASSERT(context,f.app->IsTurboEnabled() && sim.IsTurboModeEnabled());
		ATExecuteMacUICommand(*f.app,"System.PulseWarpOn",true);
		ATExecuteMacUICommand(*f.app,"System.ToggleWarpSpeed",true);
		AT_PORTABLE_TEST_ASSERT(context,!f.app->IsTurboEnabled() && sim.IsTurboModeEnabled());
		ATExecuteMacUICommand(*f.app,"System.PulseWarpOff",true);
		AT_PORTABLE_TEST_ASSERT(context,!sim.IsTurboModeEnabled());
		f.app->SetTurboPulse(true); f.app->SetTurboEnabled(true); f.app->SetTurboPulse(false);
		AT_PORTABLE_TEST_ASSERT(context,f.app->IsTurboEnabled() && sim.IsTurboModeEnabled());
		f.app->SetTurboEnabled(false); AT_PORTABLE_TEST_ASSERT(context,!sim.IsTurboModeEnabled());
		f.app->SetSpeedModifier(0.0f); ATExecuteMacUICommand(*f.app,"System.ToggleSlowMotion",true);
		const auto slow=ATComputeSpeedTiming(sim.GetVideoStandard(),f.app->GetFrameRateMode(),0.0f,false,true,0.5f);
		AT_PORTABLE_TEST_ASSERT(context,f.app->IsSlowMotionEnabled() && Close(slow.mRate,0.5));
		AT_PORTABLE_TEST_ASSERT(context,Close(sim.GetAudioOutput()->GetAudioStatus().mExpectedRate,slow.mCyclesPerSecond/28.0));
		const uint64 before=sim.GetScheduler()->GetTick64();
		f.app->Pause(true); f.app->Advance(0.1);
		AT_PORTABLE_TEST_ASSERT(context,sim.IsPaused() && sim.GetScheduler()->GetTick64()==before);
		f.app->Pause(false);
		const double expected=0.1*slow.mCyclesPerSecond*slow.mRate;
		f.app->Advance(0.1);
		for(unsigned i=0;i<64 && double(sim.GetScheduler()->GetTick64()-before)<expected;++i) {
			f.app->Advance(0); CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
		}
		const double actual=double(sim.GetScheduler()->GetTick64()-before);
		AT_PORTABLE_TEST_ASSERT(context,actual+1>=expected && actual<=expected+slow.mCyclesPerSecond*slow.mRawSecondsPerFrame+2048);
	}
	return true;
}

bool ATTestAltirraSpeedMacPersistenceAndRecreateDefaults(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(true);
		f.app->SetSpeedModifier(0.625f); f.app->SetFrameRateMode(kATFrameRateMode_Integral);
		f.app->SetTurboEnabled(true); f.app->SetSlowMotionEnabled(true);
		f.app->SetTurboPulse(true);
		f.app->Destroy(); f.Create(true);
		AT_PORTABLE_TEST_ASSERT(context,Close(f.app->GetSpeedModifier(),0.625));
		AT_PORTABLE_TEST_ASSERT(context,f.app->GetFrameRateMode()==kATFrameRateMode_Integral && f.app->IsTurboEnabled() && f.app->IsSlowMotionEnabled());
		AT_PORTABLE_TEST_ASSERT(context,f.app->GetSimulator().IsTurboModeEnabled());
		f.app->SetTurboEnabled(false); f.app->SetTurboPulse(true);
		f.app->Destroy(); f.Create(true);
		AT_PORTABLE_TEST_ASSERT(context,!f.app->IsTurboEnabled() && f.app->IsSlowMotionEnabled() && !f.app->GetSimulator().IsTurboModeEnabled());
		// A second controller lifetime without persisted preferences starts at defaults.
		f.app->Destroy(); f.Create(false);
		AT_PORTABLE_TEST_ASSERT(context,f.app->GetSpeedModifier()==0.0f && f.app->GetFrameRateMode()==kATFrameRateMode_Hardware);
		AT_PORTABLE_TEST_ASSERT(context,!f.app->IsTurboEnabled() && !f.app->IsSlowMotionEnabled() && !f.app->GetSimulator().IsTurboModeEnabled());
	}
	return true;
}

bool ATTestAltirraSpeedMacValidationAndNoReset(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.BootReady()); auto& sim=f.app->GetSimulator();
		f.app->SetSpeedModifier(-0.25f); f.app->SetFrameRateMode(kATFrameRateMode_Broadcast);
		const uint64 coldStart=sim.GetColdStartId(),tick=sim.GetScheduler()->GetTick64();
		bool rejected=false;
		try { f.app->SetSpeedModifier(std::numeric_limits<float>::quiet_NaN()); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && Close(f.app->GetSpeedModifier(),-0.25));
		rejected=false;
		try { f.app->SetSpeedModifier(std::numeric_limits<float>::infinity()); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && Close(f.app->GetSpeedModifier(),-0.25));
		rejected=false;
		try { f.app->SetFrameRateMode((ATFrameRateMode)kATFrameRateModeCount); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && f.app->GetFrameRateMode()==kATFrameRateMode_Broadcast);
		rejected=false;
		try { f.app->SetFrameRateMode((ATFrameRateMode)std::numeric_limits<uint32>::max()); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && f.app->GetFrameRateMode()==kATFrameRateMode_Broadcast);
		rejected=false;
		try { ATExecuteMacUICommand(*f.app,"System.PulseWarpOn unexpected",true); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && !f.app->IsTurboEnabled() && !sim.IsTurboModeEnabled());
		AT_PORTABLE_TEST_ASSERT(context,sim.GetColdStartId()==coldStart && sim.GetScheduler()->GetTick64()==tick && sim.IsRunning());
	}
	return true;
}

bool ATTestAltirraSpeedMacInvalidPreferencesUseDefaults(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f;
		NSUserDefaults *defaults=NSUserDefaults.standardUserDefaults;
		[defaults setFloat:std::numeric_limits<float>::quiet_NaN() forKey:@"Altirra.Mac.SpeedModifier"];
		[defaults setInteger:kATFrameRateModeCount+2 forKey:@"Altirra.Mac.FrameRateMode"];
		[defaults setBool:false forKey:@"Altirra.Mac.Turbo"];
		[defaults setBool:false forKey:@"Altirra.Mac.SlowMotion"];
		f.Create(true);
		AT_PORTABLE_TEST_ASSERT(context,f.app->GetSpeedModifier()==0.0f && f.app->GetFrameRateMode()==kATFrameRateMode_Hardware);
		AT_PORTABLE_TEST_ASSERT(context,!f.app->IsTurboEnabled() && !f.app->IsSlowMotionEnabled());
	}
	return true;
}
