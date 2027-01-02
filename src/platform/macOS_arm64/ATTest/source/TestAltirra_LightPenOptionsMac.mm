// Native light pen option commands, validation, persistence, and calibration save.
#import <AppKit/AppKit.h>
#include <Carbon/Carbon.h>
#include <application_macos.h>
#include <commands_macos.h>
#include <lightpensettings_macos.h>
#include <lightpensettings.h>
#include <lightpen.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>
#include <vd2/system/Error.h>

namespace {
constexpr const char *kProfile="Profiles\\00000000";
struct RegistryScope {
	IVDRegistryProvider *mPrevious=VDGetRegistryProvider(); VDStringA mPreviousKey{VDRegistryAppKey::getDefaultKey()}; VDRegistryProviderMemory mRegistry;
	RegistryScope() { VDSetRegistryProvider(&mRegistry); VDRegistryAppKey::setDefaultKey("NativeLightPenOptionsTests"); }
	~RegistryScope() { VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mPrevious); }
};
struct AppFixture {
	vdrefptr<ATMacApplication> mApp=ATCreateMacApplication();
	void Create(bool persist) { ATMacApplicationOptions o; o.observeApplicationActivity=false; o.visible=false; o.runTimer=false; o.persistPreferences=persist; o.muted=true; o.allowFilePanels=false; mApp->Create(o); }
	~AppFixture() { if(mApp) mApp->Destroy(); }
};
struct MachineState {
	ATSimulator& mSim; uint64 mTick; uint32 mCold; uint16 mPC; bool mRunning,mPaused;
	explicit MachineState(ATSimulator& sim):mSim(sim),mTick(sim.GetScheduler()->GetTick64()),mCold(sim.GetColdStartId()),mPC(sim.GetCPU().GetPC()),mRunning(sim.IsRunning()),mPaused(sim.IsPaused()) {}
	bool Unchanged() const { return mSim.GetScheduler()->GetTick64()==mTick && mSim.GetColdStartId()==mCold && mSim.GetCPU().GetPC()==mPC && mSim.IsRunning()==mRunning && mSim.IsPaused()==mPaused; }
};
bool Same(const ATLightPenSettings& a,const ATLightPenSettings& b) {
	return a.mGunAdjust==b.mGunAdjust && a.mPenAdjust==b.mPenAdjust && a.mNoiseMode==b.mNoiseMode;
}
}

bool ATTestAltirraLightPenOptionsMacDefaultsSetterInvalidAtomicAndNoReset(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; AppFixture f; f.Create(false); auto& sim=f.mApp->GetSimulator(); f.mApp->Pause(true); MachineState machine(sim);
		ATLightPenSettings defaults; AT_PORTABLE_TEST_ASSERT(context,Same(f.mApp->GetLightPenSettings(),defaults));
		ATLightPenSettings requested; requested.mGunAdjust=vdint2(9,-4); requested.mPenAdjust=vdint2(-3,12); requested.mNoiseMode=ATLightPenNoiseMode::Low;
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetLightPenSettings(requested) && Same(f.mApp->GetLightPenSettings(),requested) && machine.Unchanged());
		f.mApp->SetDisplayPanZoomToolActive(true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetLightPenSettings(requested) && f.mApp->IsDisplayPanZoomToolActive() && machine.Unchanged());
		f.mApp->SetDisplayPanZoomToolActive(false);
		ATLightPenSettings invalid=requested; invalid.mGunAdjust=vdint2(99,100); invalid.mPenAdjust=vdint2(77,88); invalid.mNoiseMode=(ATLightPenNoiseMode)99;
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->SetLightPenSettings(invalid) && Same(f.mApp->GetLightPenSettings(),requested) && machine.Unchanged());
		f.mApp->SetLightPenCalibrationActive(true);
		ATLightPenSettings duringCalibration=requested; duringCalibration.mNoiseMode=ATLightPenNoiseMode::High;
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetLightPenSettings(duringCalibration) && Same(f.mApp->GetLightPenSettings(),duringCalibration) && f.mApp->IsLightPenCalibrationActive() && machine.Unchanged());
		f.mApp->SetLightPenCalibrationActive(false);
	}
	return true;
}

bool ATTestAltirraLightPenOptionsMacDialogCommandAndArguments(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; AppFixture f; f.Create(false); auto& sim=f.mApp->GetSimulator(); MachineState machine(sim);
		const ATLightPenSettings original=f.mApp->GetLightPenSettings();
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->AreFilePanelsAllowed());
		AT_PORTABLE_TEST_ASSERT(context,!ATUIShowMacLightPenSettingsDialog(*f.mApp));
		ATExecuteMacUICommand(*f.mApp,"Input.LightPenDialog",true);
		AT_PORTABLE_TEST_ASSERT(context,Same(f.mApp->GetLightPenSettings(),original) && machine.Unchanged());
		bool rejected=false; try { ATExecuteMacUICommand(*f.mApp,"Input.LightPenDialog 1",true); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && Same(f.mApp->GetLightPenSettings(),original) && machine.Unchanged());
	}
	return true;
}

bool ATTestAltirraLightPenOptionsMacPersistenceEmbeddingAndMalformedRead(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; AppFixture f; VDRegistryAppKey key(kProfile,true);
		ATLightPenSettings stored; stored.mGunAdjust=vdint2(21,-8); stored.mPenAdjust=vdint2(-7,13); stored.mNoiseMode=ATLightPenNoiseMode::High;
		f.Create(true); AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetLightPenSettings(stored)); f.mApp->Destroy();
		VDRegistryAppKey readKey(kProfile,false); VDStringW noise;
		AT_PORTABLE_TEST_ASSERT(context,readKey.getInt("Light Gun: Adjust X 2")==21 && readKey.getInt("Light Gun: Adjust Y 2")==-8 && readKey.getInt("Light Pen: Adjust X 2")==-7 && readKey.getInt("Light Pen: Adjust Y 2")==13 && readKey.getString("Light Pen: Noise Mode",noise) && noise==L"high");
		f.Create(true); AT_PORTABLE_TEST_ASSERT(context,Same(f.mApp->GetLightPenSettings(),stored)); f.mApp->Destroy();
		key.setInt("Light Gun: Adjust X 2",31); key.setString("Light Gun: Adjust Y 2",L"not-integer"); key.setInt("Light Pen: Adjust X 2",33); key.setInt("Light Pen: Adjust Y 2",-34); key.setString("Light Pen: Noise Mode",L"invalid-noise");
		ATLightPenSettings malformed; malformed.mGunAdjust=vdint2(31,0); malformed.mPenAdjust=vdint2(33,-34); malformed.mNoiseMode=ATLightPenNoiseMode::None;
		f.Create(true); AT_PORTABLE_TEST_ASSERT(context,Same(f.mApp->GetLightPenSettings(),malformed));
		ATLightPenSettings embedded; embedded.mGunAdjust=vdint2(-1,2); embedded.mPenAdjust=vdint2(3,-4); embedded.mNoiseMode=ATLightPenNoiseMode::Low;
		f.mApp->Destroy(); f.Create(false);
		ATLightPenSettings defaults; AT_PORTABLE_TEST_ASSERT(context,Same(f.mApp->GetLightPenSettings(),defaults));
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetLightPenSettings(embedded)); f.mApp->Destroy();
		VDRegistryAppKey afterEmbedding(kProfile,false);
		VDStringW malformedY;
		AT_PORTABLE_TEST_ASSERT(context,afterEmbedding.getInt("Light Gun: Adjust X 2")==31 && afterEmbedding.getString("Light Gun: Adjust Y 2",malformedY) && malformedY==L"not-integer" && afterEmbedding.getInt("Light Pen: Adjust Y 2")==-34 && afterEmbedding.getString("Light Pen: Noise Mode",noise) && noise==L"invalid-noise");
	}
	return true;
}

bool ATTestAltirraLightPenOptionsMacCalibrationPersistsCorrection(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; AppFixture f; f.Create(true); auto& sim=f.mApp->GetSimulator(); f.mApp->Pause(true); MachineState machine(sim);
		ATLightPenSettings initial; initial.mGunAdjust=vdint2(4,5); initial.mPenAdjust=vdint2(6,7); initial.mNoiseMode=ATLightPenNoiseMode::Low;
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetLightPenSettings(initial));
		ATLightPenPort *pen=sim.GetLightPenPort(); AT_PORTABLE_TEST_ASSERT(context,pen);
		f.mApp->SetLightPenCalibrationActive(true);
		pen->SetPosition(false,120,100); pen->TriggerCorrection(false,120,100);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsLightPenCalibrationActive());
		pen->SetPosition(false,100,70); pen->TriggerCorrection(false,100,70);
		ATLightPenSettings corrected=initial; corrected.mGunAdjust=vdint2(24,35);
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->IsLightPenCalibrationActive() && Same(f.mApp->GetLightPenSettings(),corrected) && machine.Unchanged());
		f.mApp->Destroy(); f.Create(true);
		AT_PORTABLE_TEST_ASSERT(context,Same(f.mApp->GetLightPenSettings(),corrected));
	}
	return true;
}
