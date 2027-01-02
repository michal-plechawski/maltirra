// Closing the app from a renderer notification during a direct port callback.
#import <AppKit/AppKit.h>
#include <CoreFoundation/CoreFoundation.h>
#include <application_macos.h>
#include <lightpen.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>

namespace {
struct Fixture {
	IVDRegistryProvider *mPrevious=VDGetRegistryProvider();
	VDStringA mPreviousKey {VDRegistryAppKey::getDefaultKey()};
	VDRegistryProviderMemory mRegistry;
	vdrefptr<ATMacApplication> mApp=ATCreateMacApplication();
	Fixture() {
		VDSetRegistryProvider(&mRegistry); VDRegistryAppKey::setDefaultKey("LightPenCalibrationLifetimeTests");
		ATMacApplicationOptions o; o.visible=false; o.runTimer=false; o.persistPreferences=false;
		o.observeApplicationActivity=false; o.muted=true; o.allowFilePanels=false; mApp->Create(o);
	}
	~Fixture() { mApp->Destroy(); VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mPrevious); }
};
struct HeightSubscription {
	vdrefptr<ATUIRendererMac> mRenderer;
	const vdfunction<void()> *mpHandler;
	~HeightSubscription() { mRenderer->RemoveIndicatorSafeHeightChangedHandler(mpHandler); }
};
}

bool ATTestAltirraLightPenCalibrationMacDestroyDuringNotification(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f;
		auto& sim=f.mApp->GetSimulator(); auto *port=sim.GetLightPenPort();
		port->SetAdjust(false,{0,0}); port->SetPosition(false,100,100);
		f.mApp->SetLightPenCalibrationActive(true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsLightPenCalibrationActive() && f.mApp->GetRenderer().GetIndicatorSafeHeight()>0);
		port->TriggerCorrection(true,80,40);
		const uint64 tick=sim.GetScheduler()->GetTick64(); const uint32 cold=sim.GetColdStartId(); const uint16 pc=sim.GetCPU().GetPC();
		unsigned closed=0; bool statePreserved=false;
		vdfunction<void()> closeOnPromptRemoval=[&] {
			if(f.mApp->GetRenderer().GetIndicatorSafeHeight()) return;
			++closed;
			const auto adjust=port->GetAdjust(false);
			statePreserved=adjust.x==5 && adjust.y==2 && sim.GetScheduler()->GetTick64()==tick && sim.GetColdStartId()==cold && sim.GetCPU().GetPC()==pc;
			f.mApp->Destroy();
		};
		HeightSubscription subscription {vdrefptr<ATUIRendererMac>(&f.mApp->GetRenderer()),&closeOnPromptRemoval};
		subscription.mRenderer->AddIndicatorSafeHeightChangedHandler(subscription.mpHandler);
		port->TriggerCorrection(true,75,38);
		AT_PORTABLE_TEST_ASSERT(context,closed==1 && statePreserved && !f.mApp->IsLightPenCalibrationActive());
		// The port's notification list remains alive until InvokeAll returns.
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetWindow().IsValid());
		for(unsigned i=0;i<100 && f.mApp->GetWindow().IsValid();++i) CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->GetWindow().IsValid() && !f.mApp->IsMouseCaptured());
	}
	return true;
}
