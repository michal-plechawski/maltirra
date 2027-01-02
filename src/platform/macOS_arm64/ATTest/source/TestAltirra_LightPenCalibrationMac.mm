// Native light pen calibration commands and real simulator correction callbacks.
#import <AppKit/AppKit.h>
#include <Carbon/Carbon.h>
#include <application_macos.h>
#include <commands_macos.h>
#include <lightpen.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>
#include <vd2/system/Error.h>

namespace {
struct RegistryScope {
	IVDRegistryProvider *mPrevious=VDGetRegistryProvider(); VDStringA mPreviousKey{VDRegistryAppKey::getDefaultKey()}; VDRegistryProviderMemory mRegistry;
	RegistryScope() { VDSetRegistryProvider(&mRegistry); VDRegistryAppKey::setDefaultKey("NativeLightPenCalibrationTests"); }
	~RegistryScope() { VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mPrevious); }
};
struct AppFixture {
	vdrefptr<ATMacApplication> mApp=ATCreateMacApplication();
	void Create() { ATMacApplicationOptions o; o.observeApplicationActivity=false; o.visible=false; o.runTimer=false; o.persistPreferences=false; o.muted=true; o.allowFilePanels=false; mApp->Create(o); }
	~AppFixture() { if(mApp) mApp->Destroy(); }
};
struct MachineState {
	ATSimulator& mSim; uint64 mTick; uint32 mCold; uint16 mPC; bool mRunning,mPaused;
	explicit MachineState(ATSimulator& sim):mSim(sim),mTick(sim.GetScheduler()->GetTick64()),mCold(sim.GetColdStartId()),mPC(sim.GetCPU().GetPC()),mRunning(sim.IsRunning()),mPaused(sim.IsPaused()) {}
	bool Unchanged() const { return mSim.GetScheduler()->GetTick64()==mTick && mSim.GetColdStartId()==mCold && mSim.GetCPU().GetPC()==mPC && mSim.IsRunning()==mRunning && mSim.IsPaused()==mPaused; }
};
}

bool ATTestAltirraLightPenCalibrationMacCommandRestartEscapeAndExclusivity(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; AppFixture f; f.Create(); auto& sim=f.mApp->GetSimulator(); f.mApp->Pause(true); MachineState machine(sim);
		ATLightPenPort *pen=sim.GetLightPenPort(); AT_PORTABLE_TEST_ASSERT(context,pen && !f.mApp->IsLightPenCalibrationActive());
		f.mApp->SetDisplayPanOffset({0.2f,-0.3f}); f.mApp->SetDisplayZoom(1.5f);
		const vdfloat2 displayPan=f.mApp->GetDisplayPanOffset(); const float displayZoom=f.mApp->GetDisplayZoom();
		ATExecuteMacUICommand(*f.mApp,"View.PanZoomTool",true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsDisplayPanZoomToolActive() && machine.Unchanged());
		ATExecuteMacUICommand(*f.mApp,"Input.RecalibrateLightPen",true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsLightPenCalibrationActive() && !f.mApp->IsDisplayPanZoomToolActive() && f.mApp->GetDisplayPanOffset()==displayPan && f.mApp->GetDisplayZoom()==displayZoom && machine.Unchanged());
		ATNativeInputEvent background; background.mPosition={200,150}; background.mModifiers=kATNativeInputAlt;
		background.mType=ATNativeInputType::Scroll; background.mScrollY=1;
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->HandleInput(background));
		background.mType=ATNativeInputType::Magnify; background.mMagnification=0.25f;
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->HandleInput(background));
		background.mModifiers=0; background.mButton=2; background.mType=ATNativeInputType::PointerDown;
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->HandleInput(background));
		background.mPosition={220,170}; background.mType=ATNativeInputType::PointerMove;
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->HandleInput(background));
		background.mType=ATNativeInputType::PointerUp;
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->HandleInput(background));
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetDisplayPanOffset()==displayPan && f.mApp->GetDisplayZoom()==displayZoom && !f.mApp->GetWindow().IsMouseCaptured() && machine.Unchanged());
		pen->SetAdjust(false,vdint2(5,-3)); pen->SetPosition(false,100,100); pen->TriggerCorrection(false,100,100);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsLightPenCalibrationActive() && pen->GetAdjust(false)==vdint2(5,-3));
		ATExecuteMacUICommand(*f.mApp,"Input.RecalibrateLightPen",true); // Restart returns to the reference stage.
		pen->SetPosition(false,120,130); pen->TriggerCorrection(false,120,130);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsLightPenCalibrationActive() && pen->GetAdjust(false)==vdint2(5,-3));
		pen->SetPosition(false,100,100); pen->TriggerCorrection(false,100,100);
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->IsLightPenCalibrationActive() && pen->GetAdjust(false)==vdint2(25,27) && machine.Unchanged());
		bool rejected=false; try { ATExecuteMacUICommand(*f.mApp,"Input.RecalibrateLightPen now",true); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && !f.mApp->IsLightPenCalibrationActive() && machine.Unchanged());
		ATExecuteMacUICommand(*f.mApp,"Input.RecalibrateLightPen",true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsLightPenCalibrationActive());
		ATNativeInputEvent escape; escape.mType=ATNativeInputType::KeyDown; escape.mNativeKeyCode=kVK_Escape;
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->HandleInput(escape) && !f.mApp->IsLightPenCalibrationActive() && machine.Unchanged());
		const vdint2 cancelledAdjust=pen->GetAdjust(false); pen->SetPosition(false,100,100); pen->TriggerCorrection(false,100,100); pen->SetPosition(false,70,70); pen->TriggerCorrection(false,70,70);
		AT_PORTABLE_TEST_ASSERT(context,pen->GetAdjust(false)==cancelledAdjust && machine.Unchanged());
		ATExecuteMacUICommand(*f.mApp,"Input.RecalibrateLightPen",true);
		pen->TriggerCorrection(true,100,100);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsLightPenCalibrationActive());
		ATExecuteMacUICommand(*f.mApp,"View.PanZoomTool",true);
		pen->TriggerCorrection(true,70,70);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsDisplayPanZoomToolActive() && !f.mApp->IsLightPenCalibrationActive() && pen->GetAdjust(false)==cancelledAdjust && machine.Unchanged());
	}
	return true;
}

bool ATTestAltirraLightPenCalibrationMacBothCorrectionPhases(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; AppFixture f; f.Create(); auto& sim=f.mApp->GetSimulator(); f.mApp->Pause(true); MachineState machine(sim);
		ATLightPenPort *pen=sim.GetLightPenPort(); AT_PORTABLE_TEST_ASSERT(context,pen);
		vdint2 expectedFalse(1,2),expectedTrue(3,4); pen->SetAdjust(false,expectedFalse); pen->SetAdjust(true,expectedTrue);
		const bool phases[]={false,true};
		for(bool phase:phases) {
			const vdint2 initial=phase ? expectedTrue : expectedFalse;
			const vdint2 reference=phase ? vdint2(110,90) : vdint2(120,100);
			const vdint2 target=phase ? vdint2(80,75) : vdint2(100,70);
			pen->SetAdjust(phase,initial); f.mApp->SetLightPenCalibrationActive(true);
			pen->SetPosition(phase,reference.x,reference.y); pen->TriggerCorrection(phase,reference.x,reference.y);
			AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsLightPenCalibrationActive() && pen->GetAdjust(phase)==initial);
			pen->TriggerCorrection(!phase,target.x,target.y);
			AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsLightPenCalibrationActive() && pen->GetAdjust(phase)==initial && machine.Unchanged());
			pen->SetPosition(phase,target.x,target.y); pen->TriggerCorrection(phase,target.x,target.y);
			AT_PORTABLE_TEST_ASSERT(context,!f.mApp->IsLightPenCalibrationActive());
			const vdint2 expected(initial.x+reference.x-target.x,initial.y+reference.y-target.y);
			if(phase) expectedTrue=expected; else expectedFalse=expected;
			AT_PORTABLE_TEST_ASSERT(context,pen->GetAdjust(phase)==expected);
			AT_PORTABLE_TEST_ASSERT(context,pen->GetAdjust(!phase)==(phase ? expectedFalse : expectedTrue) && machine.Unchanged());
			const vdint2 complete=pen->GetAdjust(phase); pen->SetPosition(phase,64,80); pen->TriggerCorrection(phase,63,79);
			AT_PORTABLE_TEST_ASSERT(context,pen->GetAdjust(phase)==complete && machine.Unchanged());
		}
	}
	return true;
}

bool ATTestAltirraLightPenCalibrationMacEscapeAndInstanceIsolation(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; AppFixture first,second; first.Create(); second.Create();
		ATExecuteMacUICommand(*first.mApp,"Input.RecalibrateLightPen",true);
		ATExecuteMacUICommand(*second.mApp,"View.PanZoomTool",true);
		AT_PORTABLE_TEST_ASSERT(context,first.mApp->IsLightPenCalibrationActive() && !first.mApp->IsDisplayPanZoomToolActive());
		AT_PORTABLE_TEST_ASSERT(context,second.mApp->IsDisplayPanZoomToolActive() && !second.mApp->IsLightPenCalibrationActive());
		ATNativeInputEvent escape; escape.mType=ATNativeInputType::KeyDown; escape.mNativeKeyCode=kVK_Escape;
		AT_PORTABLE_TEST_ASSERT(context,first.mApp->HandleInput(escape) && !first.mApp->IsLightPenCalibrationActive());
		AT_PORTABLE_TEST_ASSERT(context,second.mApp->IsDisplayPanZoomToolActive());
		ATExecuteMacUICommand(*first.mApp,"Input.RecalibrateLightPen",true);
		first.mApp->Destroy(); first.Create();
		AT_PORTABLE_TEST_ASSERT(context,!first.mApp->IsLightPenCalibrationActive() && !first.mApp->IsDisplayPanZoomToolActive());
		AT_PORTABLE_TEST_ASSERT(context,second.mApp->IsDisplayPanZoomToolActive() && !second.mApp->IsLightPenCalibrationActive());
	}
	return true;
}
