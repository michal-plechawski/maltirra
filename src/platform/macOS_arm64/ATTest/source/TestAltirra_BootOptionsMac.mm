// Native boot option commands, persistence, and one-shot seed edits.
#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <commands_macos.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>
#include <vd2/system/Error.h>
#include <cmath>

namespace {
struct DefaultsGuard {
	static constexpr const char *kKeys[]={"Altirra.Mac.ProgramLoadMode","Altirra.Mac.ProgramLaunchDelayRandomization"};
	id mValues[2]{}; bool mHad[2]{};
	DefaultsGuard() { for(unsigned i=0;i<2;++i) { NSString *key=[NSString stringWithUTF8String:kKeys[i]]; id value=[NSUserDefaults.standardUserDefaults objectForKey:key]; mHad[i]=value!=nil; mValues[i]=[value retain]; [NSUserDefaults.standardUserDefaults removeObjectForKey:key]; } }
	~DefaultsGuard() { for(unsigned i=0;i<2;++i) { NSString *key=[NSString stringWithUTF8String:kKeys[i]]; if(mHad[i]) [NSUserDefaults.standardUserDefaults setObject:mValues[i] forKey:key]; else [NSUserDefaults.standardUserDefaults removeObjectForKey:key]; [mValues[i] release]; } }
};
struct Fixture {
	IVDRegistryProvider *mPrevious=VDGetRegistryProvider(); VDStringA mPreviousKey{VDRegistryAppKey::getDefaultKey()}; VDRegistryProviderMemory mRegistry; DefaultsGuard mDefaults;
	vdrefptr<ATMacApplication> mApp=ATCreateMacApplication();
	Fixture() { VDSetRegistryProvider(&mRegistry); VDRegistryAppKey::setDefaultKey("NativeBootOptionsTests"); }
	~Fixture() { if(mApp) mApp->Destroy(); VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mPrevious); }
	void Create(bool persist=false) { ATMacApplicationOptions o; o.observeApplicationActivity=false; o.visible=false; o.runTimer=false; o.persistPreferences=persist; o.muted=true; o.allowFilePanels=false; mApp->Create(o); }
};
}

bool ATTestAltirraBootOptionsMacCommandsAndSeed(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(); auto& sim=f.mApp->GetSimulator();
		const ATHLEProgramLoadMode modes[]={kATHLEProgramLoadMode_Default,kATHLEProgramLoadMode_DiskBoot,kATHLEProgramLoadMode_Type3Poll,kATHLEProgramLoadMode_Deferred};
		const char *commands[]={"System.ProgramLoadModeDefault","System.ProgramLoadModeDiskBoot","System.ProgramLoadModeType3Poll","System.ProgramLoadModeDeferred"};
		const uint64 tick=sim.GetScheduler()->GetTick64(),reset=sim.TicksSinceColdReset(),cold=sim.GetColdStartId(); const uint16 pc=sim.GetCPU().GetPC();
		for(unsigned i=0;i<4;++i) {
			ATExecuteMacUICommand(*f.mApp,commands[i],true);
			AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetProgramLoadMode()==modes[i] && sim.GetScheduler()->GetTick64()==tick && sim.TicksSinceColdReset()==reset && sim.GetColdStartId()==cold && sim.GetCPU().GetPC()==pc);
		}
		const bool random=f.mApp->IsProgramLaunchDelayRandomized();
		ATExecuteMacUICommand(*f.mApp,"System.ToggleProgramLaunchDelayRandomization",true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsProgramLaunchDelayRandomized()!=random && sim.GetScheduler()->GetTick64()==tick && sim.TicksSinceColdReset()==reset && sim.GetColdStartId()==cold && sim.GetCPU().GetPC()==pc);
		ATExecuteMacUICommand(*f.mApp,"System.ToggleProgramLaunchDelayRandomization",true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsProgramLaunchDelayRandomized()==random);
		bool rejected=false; try { ATExecuteMacUICommand(*f.mApp,"System.ProgramLoadModeDefault extra",true); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && f.mApp->GetProgramLoadMode()==modes[3]);
		rejected=false; try { f.mApp->SetProgramLoadMode((ATHLEProgramLoadMode)99); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && f.mApp->GetProgramLoadMode()==modes[3]);
		const uint32 seed=sim.GetRandomSeed();
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->ApplyBootSeedText(L"4294967295") && sim.GetLockedRandomSeed()==0xFFFFFFFFU && sim.GetRandomSeed()==seed);
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->ApplyBootSeedText(L"12x") && sim.GetLockedRandomSeed()==0xFFFFFFFFU);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->ApplyBootSeedText(L"") && sim.GetLockedRandomSeed()==0);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->ApplyBootSeedText(L"42") && sim.GetLockedRandomSeed()==42 && sim.GetRandomSeed()==seed);
		sim.ColdReset(); AT_PORTABLE_TEST_ASSERT(context,sim.GetRandomSeed()==42);
	}
	return true;
}

bool ATTestAltirraBootOptionsMacPreferenceValidationAndRecreate(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; NSUserDefaults *defaults=NSUserDefaults.standardUserDefaults;
		[defaults setObject:@(kATHLEProgramLoadMode_Deferred) forKey:@"Altirra.Mac.ProgramLoadMode"];
		[defaults setObject:@NO forKey:@"Altirra.Mac.ProgramLaunchDelayRandomization"];
		f.Create(true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetProgramLoadMode()==kATHLEProgramLoadMode_Deferred && !f.mApp->IsProgramLaunchDelayRandomized());
		f.mApp->SetProgramLoadMode(kATHLEProgramLoadMode_Type3Poll); f.mApp->SetProgramLaunchDelayRandomized(true);
		AT_PORTABLE_TEST_ASSERT(context,[[defaults objectForKey:@"Altirra.Mac.ProgramLoadMode"] integerValue]==kATHLEProgramLoadMode_Type3Poll && [[defaults objectForKey:@"Altirra.Mac.ProgramLaunchDelayRandomization"] boolValue]);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->ApplyBootSeedText(L"17")); f.mApp->Destroy();
		f.Create(true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetProgramLoadMode()==kATHLEProgramLoadMode_Type3Poll && f.mApp->IsProgramLaunchDelayRandomized() && f.mApp->GetSimulator().GetLockedRandomSeed()==0);
		f.mApp->Destroy();
		[defaults setObject:@(99) forKey:@"Altirra.Mac.ProgramLoadMode"];
		[defaults setObject:@(2) forKey:@"Altirra.Mac.ProgramLaunchDelayRandomization"];
		f.Create(true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetProgramLoadMode()==kATHLEProgramLoadMode_Default && f.mApp->IsProgramLaunchDelayRandomized());
		f.mApp->SetProgramLoadMode(kATHLEProgramLoadMode_DiskBoot); f.mApp->SetProgramLaunchDelayRandomized(false); f.mApp->Destroy();
		[defaults setObject:@(1.5) forKey:@"Altirra.Mac.ProgramLoadMode"];
		[defaults setObject:@"no" forKey:@"Altirra.Mac.ProgramLaunchDelayRandomization"];
		f.Create(true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetProgramLoadMode()==kATHLEProgramLoadMode_Default && f.mApp->IsProgramLaunchDelayRandomized());
		f.mApp->SetProgramLoadMode(kATHLEProgramLoadMode_Deferred); f.mApp->SetProgramLaunchDelayRandomized(false); f.mApp->Destroy();
		[defaults setObject:@(kATHLEProgramLoadMode_DiskBoot) forKey:@"Altirra.Mac.ProgramLoadMode"];
		[defaults setObject:@YES forKey:@"Altirra.Mac.ProgramLaunchDelayRandomization"];
		f.Create(false);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetProgramLoadMode()==kATHLEProgramLoadMode_Default && f.mApp->IsProgramLaunchDelayRandomized());
		f.mApp->SetProgramLoadMode(kATHLEProgramLoadMode_Deferred); f.mApp->SetProgramLaunchDelayRandomized(false);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetProgramLoadMode()==kATHLEProgramLoadMode_Deferred && !f.mApp->IsProgramLaunchDelayRandomized());
		AT_PORTABLE_TEST_ASSERT(context,[[defaults objectForKey:@"Altirra.Mac.ProgramLoadMode"] integerValue]==kATHLEProgramLoadMode_DiskBoot && [[defaults objectForKey:@"Altirra.Mac.ProgramLaunchDelayRandomization"] boolValue]);
	}
	return true;
}
