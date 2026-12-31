// Exercise native window captions through the production application and simulator.
#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <uicaptionupdater.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>
#include <chrono>
#include <string>

namespace {
struct CaptionDefaultsGuard {
	static constexpr const char *kKeys[]={"Altirra.Mac.WindowCaptionTemplate","Altirra.Mac.ShowFPS"};
	id mValues[2]{};
	bool mHad[2]{};
	CaptionDefaultsGuard() {
		NSUserDefaults *defaults=NSUserDefaults.standardUserDefaults;
		for(unsigned i=0;i<2;++i) {
			NSString *key=[NSString stringWithUTF8String:kKeys[i]];
			id value=[defaults objectForKey:key]; mHad[i]=value!=nil; mValues[i]=[value retain]; [defaults removeObjectForKey:key];
		}
	}
	~CaptionDefaultsGuard() {
		NSUserDefaults *defaults=NSUserDefaults.standardUserDefaults;
		for(unsigned i=0;i<2;++i) {
			NSString *key=[NSString stringWithUTF8String:kKeys[i]];
			if(mHad[i]) [defaults setObject:mValues[i] forKey:key]; else [defaults removeObjectForKey:key];
			[mValues[i] release];
		}
	}
};

struct CaptionFixture {
	IVDRegistryProvider *mPreviousProvider=VDGetRegistryProvider();
	VDStringA mPreviousKey{VDRegistryAppKey::getDefaultKey()};
	VDRegistryProviderMemory mRegistry;
	CaptionDefaultsGuard mDefaults;
	vdrefptr<ATMacApplication> mApp=ATCreateMacApplication();
	CaptionFixture() { VDSetRegistryProvider(&mRegistry); VDRegistryAppKey::setDefaultKey("NativeCaptionApplicationTests"); }
	~CaptionFixture() { if(mApp) mApp->Destroy(); VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mPreviousProvider); }
	void Create(bool persist=false) {
		ATMacApplicationOptions options; options.observeApplicationActivity=false; options.visible=false; options.runTimer=false; options.persistPreferences=persist; options.muted=true; options.allowFilePanels=false; mApp->Create(options);
	}
	NSWindow *Window() const { return reinterpret_cast<NSWindow *>(mApp->GetWindow().GetWindowHandle()); }
	std::string Title() const { NSString *title=Window().title; return title ? std::string(title.UTF8String ?: "") : std::string(); }
	bool Until(const vdfunction<bool()>& ready) {
		for(unsigned i=0;i<900;++i) { if(ready()) return true; mApp->Advance(1.0/60); CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false); }
		return ready();
	}
	bool CreateReady() { Create(); return Until([&] { return Title().find("Altirra")!=std::string::npos; }); }
};

NSString *CaptionDefaultsKey(const char *key) { return [NSString stringWithUTF8String:key]; }
}

bool ATTestAltirraCaptionMacDefaultAndLiveMachineState(ATPortableTestContext& context) {
	@autoreleasepool {
		CaptionFixture f; AT_PORTABLE_TEST_ASSERT(context,f.CreateReady());
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetWindowCaptionTemplate().empty());
		AT_PORTABLE_TEST_ASSERT(context,f.Title().find("XL")!=std::string::npos && f.Title().find("NTSC")!=std::string::npos && f.Title().find("BASIC")!=std::string::npos);
		auto& sim=f.mApp->GetSimulator(); sim.SetHardwareMode(kATHardwareMode_130XE); sim.SetMemoryMode(kATMemoryMode_128K);
		AT_PORTABLE_TEST_ASSERT(context,f.Until([&] { return f.Title().find("XE")!=std::string::npos && f.Title().find("128K")!=std::string::npos; }));
		f.mApp->SetVideoStandard(kATVideoStandard_PAL); f.mApp->SetBASIC(false);
		AT_PORTABLE_TEST_ASSERT(context,f.Until([&] { return f.Title().find("PAL")!=std::string::npos && f.Title().find("BASIC")==std::string::npos; }));
		f.mApp->SetVideoStandard(kATVideoStandard_NTSC); f.mApp->SetBASIC(true);
		AT_PORTABLE_TEST_ASSERT(context,f.Until([&] { return f.Title().find("NTSC")!=std::string::npos && f.Title().find("BASIC")!=std::string::npos; }));
	}
	return true;
}

bool ATTestAltirraCaptionMacCustomUnicodeAndDebuggerState(ATPortableTestContext& context) {
	@autoreleasepool {
		CaptionFixture f; AT_PORTABLE_TEST_ASSERT(context,f.CreateReady());
		const char *format="\"雪 ☃ \" mainTitle (isDebugging ? \" DEBUG\" : \"\") (isRunning ? \" RUN\" : \" STOP\")";
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetWindowCaptionTemplate(format));
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetWindowCaptionTemplate()==format);
		AT_PORTABLE_TEST_ASSERT(context,f.Until([&] { return f.Title().find("雪 ☃ Altirra")!=std::string::npos && f.Title().find("RUN")!=std::string::npos; }));
		f.mApp->Pause(true);
		AT_PORTABLE_TEST_ASSERT(context,f.Until([&] { return f.Title().find("STOP")!=std::string::npos; }));
		f.mApp->ShowDebugger();
		AT_PORTABLE_TEST_ASSERT(context,f.Until([&] { return f.Title().find("DEBUG")!=std::string::npos && f.Title().find("STOP")!=std::string::npos && !f.mApp->GetSimulator().IsRunning(); }));
	}
	return true;
}

bool ATTestAltirraCaptionMacFPSAndLiveFrameCounter(ATPortableTestContext& context) {
	@autoreleasepool {
		CaptionFixture f; AT_PORTABLE_TEST_ASSERT(context,f.CreateReady());
		const char *format="showFps ? \"frame=${frame}; fps=${fps}\" : \"FPS off\"";
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetWindowCaptionTemplate(format));
		f.mApp->SetWindowCaptionFPSShown(false);
		AT_PORTABLE_TEST_ASSERT(context,f.Until([&] { return f.Title().find("FPS off")!=std::string::npos; }));
		f.mApp->SetWindowCaptionFPSShown(true);
		AT_PORTABLE_TEST_ASSERT(context,f.Until([&] { return f.Title().find("frame=")!=std::string::npos && f.Title().find("fps=")!=std::string::npos; }));
		const std::string before=f.Title(); f.mApp->Advance(0.20);
		AT_PORTABLE_TEST_ASSERT(context,f.Until([&] { return f.Title()!=before; }));
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->IsWindowCaptionFPSShown());
		f.mApp->Pause(true);
		AT_PORTABLE_TEST_ASSERT(context,f.Title().find("fps=0.000")!=std::string::npos);
	}
	return true;
}

bool ATTestAltirraCaptionMacInvalidTemplateRollsBack(ATPortableTestContext& context) {
	@autoreleasepool {
		CaptionFixture f; AT_PORTABLE_TEST_ASSERT(context,f.CreateReady());
		const char *valid="\"stable \" hardwareType \" / \" videoType";
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetWindowCaptionTemplate(valid));
		AT_PORTABLE_TEST_ASSERT(context,f.Until([&] { return f.Title().find("stable XL / NTSC")!=std::string::npos; }));
		const std::string title=f.Title(); const auto tick=f.mApp->GetSimulator().GetScheduler()->GetTick64(); const auto cold=f.mApp->GetSimulator().GetColdStartId();
		for(const char *invalid : {"noSuchCaptionVariable", "\"prefix ${unknownVariable} suffix\""}) {
			uint32 errorPos=999;
			AT_PORTABLE_TEST_ASSERT(context,!f.mApp->SetWindowCaptionTemplate(invalid,&errorPos));
			AT_PORTABLE_TEST_ASSERT(context,errorPos==0 && f.mApp->GetWindowCaptionTemplate()==valid && f.Title()==title);
		}
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetSimulator().GetScheduler()->GetTick64()==tick && f.mApp->GetSimulator().GetColdStartId()==cold);
	}
	return true;
}

bool ATTestAltirraCaptionMacPreferencePersistenceAndFallback(ATPortableTestContext& context) {
	@autoreleasepool {
		CaptionFixture f;
		NSUserDefaults *defaults=NSUserDefaults.standardUserDefaults;
		[defaults setObject:@"\"persisted ☃\"" forKey:CaptionDefaultsKey("Altirra.Mac.WindowCaptionTemplate")];
		[defaults setBool:YES forKey:CaptionDefaultsKey("Altirra.Mac.ShowFPS")];
		f.Create(true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetWindowCaptionTemplate()=="\"persisted ☃\"" && f.mApp->IsWindowCaptionFPSShown());
		AT_PORTABLE_TEST_ASSERT(context,f.Until([&] { return f.Title().find("persisted ☃")!=std::string::npos; }));
		f.mApp->SetWindowCaptionTemplate("\"written from app\""); f.mApp->SetWindowCaptionFPSShown(false);
		f.mApp->Destroy(); f.Create(true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetWindowCaptionTemplate()=="\"written from app\"" && !f.mApp->IsWindowCaptionFPSShown());
		f.mApp->Destroy(); f.Create(false);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetWindowCaptionTemplate().empty() && !f.mApp->IsWindowCaptionFPSShown());
		f.mApp->Destroy();
		[defaults setObject:@"unknownCaptionToken" forKey:CaptionDefaultsKey("Altirra.Mac.WindowCaptionTemplate")];
		[defaults setBool:YES forKey:CaptionDefaultsKey("Altirra.Mac.ShowFPS")];
		f.Create(true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetWindowCaptionTemplate().empty() && f.mApp->IsWindowCaptionFPSShown());
		AT_PORTABLE_TEST_ASSERT(context,f.Until([&] { return f.Title().find("Altirra")!=std::string::npos; }));
	}
	return true;
}

@interface ATCaptionCloseFromTitleObserver : NSObject { @public ATMacApplication *mApp; BOOL mClosed; }
@end
@implementation ATCaptionCloseFromTitleObserver
-(void)observeValueForKeyPath:(NSString *)path ofObject:(id)object change:(NSDictionary *)change context:(void *)context {
	if(mClosed) return; mClosed=YES; [object removeObserver:self forKeyPath:@"title"]; if(mApp) mApp->Destroy();
}
@end

bool ATTestAltirraCaptionMacDestroyDuringTitleChange(ATPortableTestContext& context) {
	@autoreleasepool {
		CaptionFixture f; AT_PORTABLE_TEST_ASSERT(context,f.CreateReady());
		ATCaptionCloseFromTitleObserver *observer=[[ATCaptionCloseFromTitleObserver alloc] init]; observer->mApp=f.mApp;
		[f.Window() addObserver:observer forKeyPath:@"title" options:0 context:nullptr];
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetWindowCaptionTemplate("\"close during title callback\""));
		AT_PORTABLE_TEST_ASSERT(context,observer->mClosed && !f.mApp->GetWindow().IsValid());
		f.mApp->Destroy(); f.Create(false);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetWindow().IsValid());
		[observer release];
	}
	return true;
}
