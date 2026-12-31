// Native AppKit application orchestration of the complete shared machine.
#import <AppKit/AppKit.h>
#include <Carbon/Carbon.h>
#include <application_macos.h>
#include <rverter.h>
#include <at/atcore/deviceparent.h>
#include <commands_macos.h>
#include <devicecatalog.h>
#include <pipeserial.h>
#include <quickstate.h>
#include <virtualscreen.h>
#include <speedtiming.h>
#include <uicaptionupdater.h>
#include <uiactivity.h>
#include <uiresetpolicy.h>
#include <antic.h>
#include <firmwarecatalog_macos.h>
#include <keyboardmap.h>
#include <inputmanager.h>
#include <inputmap.h>
#include <mouseinput.h>
#include <joystick_macos.h>
#include <joysticksetup_macos.h>
#include <firmwaremanager.h>
#include <firmwarecompatibility.h>
#include <disk.h>
#include <mediamanager.h>
#include <bootstorage.h>
#include <at/atio/blobimage.h>
#include <at/atio/programimage.h>
#include <devicemanager.h>
#include <at/atcore/propertyset.h>
#include <at/atcore/devicesnapshot.h>
#include <savestateio.h>
#include <at/ataudio/audiooutput.h>
#include <at/atnetworksockets/nativesockets.h>
#include <vd2/VDDisplay/display_macos.h>
#include <vd2/VDDisplay/displayview_macos.h>
#include <vd2/system/error.h>
#include <vd2/system/strutil.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <cwchar>
#include <ctime>
#include <memory>
#include <limits>
#include <vector>

extern const ATDeviceDefinition g_ATDeviceDefBrowser;
extern const ATDeviceDefinition g_ATDeviceDefCustom;
extern const ATDeviceDefinition g_ATDeviceDefPipeSerial;

namespace {
// AppKit controllers share the process-wide lookup and socket workers.
struct SocketServices {
	SocketServices() { if (!ATSocketInit()) throw MyError("Cannot start networking services."); }
	~SocketServices() { ATSocketShutdown(); }
};
std::shared_ptr<SocketServices> AcquireSocketServices() {
	static std::weak_ptr<SocketServices> active;
	auto services = active.lock();
	if (!services) {
		services = std::make_shared<SocketServices>();
		active = services;
	}
	return services;
}
}

class ATMacApplicationImpl;
@interface ATApplicationTimer : NSObject { @public ATMacApplicationImpl *owner; }
-(void)fire:(NSTimer *)timer;
@end
@interface ATApplicationActivityObserver : NSObject { @public ATMacApplicationImpl *owner; }
-(void)becameActive:(NSNotification *)notification;
-(void)resignedActive:(NSNotification *)notification;
@end
class ATApplicationWindow final : public ATUINativeWindow {
public:
	ATMacApplicationImpl *owner=nullptr;
protected:
	void OnSize() override;
	void OnDestroy() override;
	bool OnInput(const ATNativeInputEvent& event) override;
	void OnKillFocus() override;
	void OnMouseCaptureLost() override;
};
class ATMacApplicationImpl final : public vdrefcounted<ATMacApplication>, public IATInputConsoleCallback {
public:
	~ATMacApplicationImpl() override { DestroyNow(); }
	ATUINativeWindow& GetWindow() override { return *mWindow; }
	ATSimulator& GetSimulator() override { return *mSim; }
	ATUIRendererMac& GetRenderer() override { return *mRenderer; }
	ATMacDebugger& GetDebuggerUI() override { return *mDebugger; }
	ATMacDevicesUI& GetDevicesUI() override { return *mDevices; }
	ATMacFirmwareCatalog& GetFirmwareCatalogUI() override { return *mFirmwareCatalog; }
	ATMacEnhancedText& GetEnhancedTextUI() override { return *mEnhancedText; }
	ATUIEnhancedTextMode GetEnhancedTextMode() const override { return mEnhancedText ? mEnhancedText->GetMode() : kATUIEnhancedTextMode_None; }
	void SetEnhancedTextMode(ATUIEnhancedTextMode mode) override {
		if(!mInitialized || mDestroying || mDestroyRequested || !mEnhancedText) return;
		if(mode<kATUIEnhancedTextMode_None || mode>=kATUIEnhancedTextModeCount) throw MyError("Invalid enhanced-text mode.");
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		ReleaseMouse(); if(mDestroyRequested) return;
		mEnhancedText->SetMode(mode);
		if(mDestroyRequested) return;
		Layout(); mEnhancedText->Refresh();
		if(mOptions.persistPreferences) [NSUserDefaults.standardUserDefaults setInteger:mode forKey:@"Altirra.Mac.EnhancedText"];
	}
	std::string GetWindowCaptionTemplate() const override { return mCaptionSource; }
	bool SetWindowCaptionTemplate(const char *text,uint32 *errorPos) override {
		if(!mInitialized || mDestroying || mDestroyRequested || !mCaption) return false;
		const std::string source=text ? text : "";
		if(![NSString stringWithUTF8String:source.c_str()]) { if(errorPos) *errorPos=0; return false; }
		const sint32 error=source.empty() ? -1 : ATUIParseWindowCaptionFormat(source.c_str());
		if(error>=0) { if(errorPos) *errorPos=(uint32)error; return false; }
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		if(!mCaption->SetTemplate(source.c_str(),errorPos)) return false;
		mCaptionSource=source; SaveCaptionPreferences(); RefreshWindowCaption(true);
		return true;
	}
	uint32 GetResetFlags() const override { return mResetFlags; }
	void SetResetFlags(uint32 flags) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		mResetFlags=flags;
		if(mOptions.persistPreferences) [NSUserDefaults.standardUserDefaults setInteger:flags forKey:@"Altirra.Mac.ResetFlags"];
	}
	bool RequestBASIC(bool enabled) override {
		if(!CanRequestConfigurationChange() || !mSim->SupportsInternalBasic()) return false;
		if(mSim->IsBASICEnabled()==enabled) return true;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this); ConfigurationChangeOperation busy(*this);
		const auto policy=ATUIGetResetChangePolicy(mResetFlags,kATUIResetFlag_BasicChange,mSim->TicksSinceColdReset());
		if(!ConfirmResetChange(policy,@"Changing BASIC") || mDestroyRequested) return false;
		mSim->SetBASICEnabled(enabled);
		if(mDestroyRequested) return false;
		if(policy.mbShouldColdReset) mSim->ColdReset();
		if(mDestroyRequested) return false;
		UpdateSpeedTiming(true); RefreshWindowCaption(true);
		if(!mDestroyRequested && mOptions.persistPreferences) [NSUserDefaults.standardUserDefaults setBool:enabled forKey:@"Altirra.Mac.Basic"];
		return !mDestroyRequested;
	}
	bool RequestVideoStandard(ATVideoStandard standard) override {
		if(!CanRequestConfigurationChange()) return false;
		if((unsigned)standard>=kATVideoStandardCount) throw MyError("Invalid video standard.");
		if(mSim->GetHardwareMode()==kATHardwareMode_5200) return false;
		if(mSim->GetVideoStandard()==standard) return true;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this); ConfigurationChangeOperation busy(*this);
		const auto policy=ATUIGetResetChangePolicy(mResetFlags,kATUIResetFlag_VideoStandardChange,mSim->TicksSinceColdReset());
		if(!ConfirmResetChange(policy,@"Changing video standard") || mDestroyRequested) return false;
		mSim->SetVideoStandard(standard);
		if(mDestroyRequested) return false;
		if(policy.mbShouldColdReset) mSim->ColdReset();
		if(mDestroyRequested) return false;
		UpdateSpeedTiming(true); Layout(); RefreshWindowCaption(true);
		if(!mDestroyRequested && mOptions.persistPreferences) [NSUserDefaults.standardUserDefaults setBool:mSim->IsVideo50Hz() forKey:@"Altirra.Mac.PAL"];
		return !mDestroyRequested;
	}
	uint32 GetBootUnloadStorageMask() const override { return mBootUnloadStorageMask; }
	void SetBootUnloadStorageMask(uint32 mask) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		mBootUnloadStorageMask=mask&kATStorageTypeMask_All;
		if(mOptions.persistPreferences) [NSUserDefaults.standardUserDefaults setInteger:mBootUnloadStorageMask forKey:@"Altirra.Mac.BootUnloadStorageMask"];
	}
	int GetPowerOnDelay() const override { return mSim ? mSim->GetPowerOnDelay() : 0; }
	void SetPowerOnDelay(int tenthsOfSeconds) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		mSim->SetPowerOnDelay(tenthsOfSeconds);
		if(mOptions.persistPreferences) [NSUserDefaults.standardUserDefaults setInteger:tenthsOfSeconds forKey:@"Altirra.Mac.PowerOnDelay"];
	}
	bool IsPauseWhenInactiveEnabled() const override { return mbPauseWhenInactive; }
	void SetPauseWhenInactiveEnabled(bool enabled) override {
		if(!mInitialized || mDestroying || mDestroyRequested || mbPauseWhenInactive==enabled) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		mbPauseWhenInactive=enabled;
		if(mOptions.persistPreferences) [NSUserDefaults.standardUserDefaults setBool:enabled forKey:@"Altirra.Mac.PauseWhenInactive"];
		RebaseActivityClock(); RefreshWindowCaption(true);
	}
	bool IsWindowCaptionFPSShown() const override { return mbCaptionShowFPS; }
	void SetWindowCaptionFPSShown(bool enabled) override {
		if(!mInitialized || mDestroying || mDestroyRequested || !mCaption || mbCaptionShowFPS==enabled) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		mbCaptionShowFPS=enabled; mCaption->SetShowFps(enabled);
		SaveCaptionPreferences(); RefreshWindowCaption(true);
	}
	float GetSpeedModifier() const override { return mSpeedModifier; }
	void SetSpeedModifier(float modifier) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		if(!std::isfinite(modifier)) throw MyError("Speed modifier must be finite.");
		if(mSpeedModifier==modifier) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		mSpeedModifier=modifier; UpdateSpeedTiming(true); SaveSpeedPreferences();
	}
	ATFrameRateMode GetFrameRateMode() const override { return mFrameRateMode; }
	void SetFrameRateMode(ATFrameRateMode mode) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		if(mode>=kATFrameRateModeCount) throw MyError("Invalid frame-rate mode.");
		if(mFrameRateMode==mode) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		mFrameRateMode=mode; UpdateSpeedTiming(true); SaveSpeedPreferences();
	}
	bool IsTurboEnabled() const override { return (mSpeedFlags&kATUISpeedFlags_Turbo)!=0; }
	void SetTurboEnabled(bool enabled) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		ChangeSpeedFlags(kATUISpeedFlags_Turbo,enabled ? kATUISpeedFlags_Turbo : 0); SaveSpeedPreferences();
	}
	void SetTurboPulse(bool enabled) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		ChangeSpeedFlags(kATUISpeedFlags_TurboPulse,enabled ? kATUISpeedFlags_TurboPulse : 0);
	}
	bool IsSlowMotionEnabled() const override { return (mSpeedFlags&kATUISpeedFlags_Slow)!=0; }
	void SetSlowMotionEnabled(bool enabled) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		ChangeSpeedFlags(kATUISpeedFlags_Slow,enabled ? kATUISpeedFlags_Slow : 0); SaveSpeedPreferences();
	}
	void ShowFirmwareCatalog() override {
		if(!mInitialized || mDestroying || mDestroyRequested || !mFirmwareCatalog) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this); mFirmwareCatalog->Show();
	}
	void ShowDevices() override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this); mDevices->Show();
	}
	void ShowDebugger() override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this); mDebugger->Break(); RefreshWindowCaption(true);
	}
	void SetOnClosed(vdfunction<void()> fn) override { mClosed=std::move(fn); }
	void Create(const ATMacApplicationOptions& options) override {
		vdrefptr<ATMacApplicationImpl> pin(this); if(mInitialized) throw MyError("The application is already running.");
		Operation operation(*this);
		mOptions=options; mDestroyRequested=false; mbLastCR=false;
		mKeyboardConsoleButtons=0; mJoystickConsoleButtons=0; mbJoystickTurbo=false;
		mSpeedModifier=0; mFrameRateMode=kATFrameRateMode_Hardware; mSpeedFlags=0; mSpeedTiming={};
		mCaptionSource.clear(); mbCaptionShowFPS=false; mCaptionFps=0; mCaptionCpu=0;
		mbApplicationActive=true; mbPauseWhenInactive=true; mActivityEpoch=0;
		mBootUnloadStorageMask=kATBootUnloadDefaultMask; mMediaLoadBusy=false;
		mResetFlags=kATUIResetFlag_Default; mConfigurationChangeBusy=false;
		mQuickState.Clear();
		try {
			mSockets=AcquireSocketServices();
			mSim=std::make_unique<ATSimulator>();
			mDebugger=ATCreateMacDebugger();
			mWindow->owner=this;
			if(!mWindow->CreateWindow({80,80,1000,720},L"Altirra",false)) throw MyError("Cannot create the emulator window.");
			mView=VDCreateDisplayViewMac(); if(!mView) throw MyError("Cannot create the native video view.");
			NSView *view=reinterpret_cast<NSView *>(mView); [reinterpret_cast<NSView *>(mWindow->GetClientViewHandle()) addSubview:view];
			mDisplay=VDCreateVideoDisplayMac(mView); if(!mDisplay) throw MyError("Cannot create the native video display.");
			mDisplay->SetFilterMode(IVDVideoDisplay::kFilterPoint);
			mRenderer=ATCreateUIRendererMac(); mRenderer->Attach(mWindow->GetClientViewHandle(),options.persistPreferences);
			mSafeHeightChanged=[this] { Layout(); }; mRenderer->AddIndicatorSafeHeightChangedHandler(&mSafeHeightChanged);
			ATSimulatorHostServices host; host.mpCreateUIRenderer=[this]() -> vdrefptr<IATUIRenderer> { return mRenderer; };
			host.mpGetDebugger=[this]() -> IATDebugger * { return mDebugger ? &mDebugger->GetDebugger() : nullptr; };
			host.mpQueueUICommand=[](vdfunction<void()> step) {
				auto pending=std::make_shared<vdfunction<void()>>(std::move(step));
				dispatch_async(dispatch_get_main_queue(), ^{ (*pending)(); });
			};
			host.mpExecuteUICommand=[this](const char *command,bool quiet) {
				if(!mInitialized || mDestroying || mDestroyRequested) return;
				vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
				try { ATExecuteMacUICommand(*this,command,quiet); }
				catch(const MyError& error) { error.post(reinterpret_cast<VDExceptionPostContext>(mWindow->GetWindowHandle()),"Altirra Error"); }
			};
			ATInitSaveStateDeserializer(); mSim->Init(host); mInitialized=true;
			mSim->GetInputManager()->SetConsoleCallback(this);
			ATRegisterDeviceDefinitions(*mSim->GetDeviceManager());
			ATRegisterMacDeviceConfigurers(*mSim->GetDeviceManager());
			if(options.persistPreferences && [NSUserDefaults.standardUserDefaults boolForKey:@"Altirra.Mac.Browser"])
				SetBrowserEnabled(true);
			ATMacDebuggerHostServices debuggerHost; debuggerHost.mbAllowFilePanels=options.allowFilePanels;
			debuggerHost.mpRunMachineAction=[this](const vdfunction<void()>& action) {
				if(!mInitialized || mDestroying || mDestroyRequested) return;
				vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this); action();
			};
			debuggerHost.mpSetFullscreen=[this](bool enabled) {
				NSWindow *window=reinterpret_cast<NSWindow *>(mWindow->GetWindowHandle());
				if(window && bool(window.styleMask&NSWindowStyleMaskFullScreen)!=enabled) [window toggleFullScreen:nil];
			};
			mDebugger->Attach(*mSim,debuggerHost);
			mDevices=ATCreateMacDevicesUI();
			ATMacDevicesHostServices devicesHost;
			devicesHost.mbAllowFilePanels=options.allowFilePanels;
			devicesHost.mpRunMachineAction=debuggerHost.mpRunMachineAction;
			devicesHost.mpConfigurationChanged=[this](bool reboot) {
				if(!mInitialized || mDestroying || mDestroyRequested) return;
				vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
				if(reboot) Reset(true);
			};
			mDevices->Attach(*mSim->GetDeviceManager(),devicesHost);
			mFirmwareCatalog=ATCreateMacFirmwareCatalog();
			ATMacFirmwareCatalogHostServices firmwareHost;
			firmwareHost.mbAllowFilePanels=options.allowFilePanels;
			firmwareHost.mbPersistPreferences=options.persistPreferences;
			firmwareHost.mpRunMachineAction=debuggerHost.mpRunMachineAction;
			firmwareHost.mpCanChange=[this] { return mInitialized && !mDestroying && !mDestroyRequested; };
			firmwareHost.mpConfigurationChanged=[this] {
				if(!mInitialized || mDestroying || mDestroyRequested) return;
				vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this); OnFirmwareCatalogChanged();
			};
			mFirmwareCatalog->Attach(*mSim->GetFirmwareManager(),firmwareHost);
			mSim->GetAudioOutput()->SetMute(options.muted); mSim->GetAudioOutput()->InitNativeAudio();
			mSim->GetGTIA().SetColorSettings(mSim->GetGTIA().GetDefaultColorSettings()); mSim->GetGTIA().SetVideoOutput(mDisplay);
			mSim->GetGTIA().SetArtifactingMode(ATArtifactMode::None);
			mEnhancedText=ATCreateMacEnhancedText();
			ATMacEnhancedTextHost textHost;
			textHost.mpSetVideoEnabled=[this](bool enabled) {
				if(mView) [reinterpret_cast<NSView *>(mView) setHidden:!enabled];
				if(mSim) mSim->GetGTIA().SetVideoOutput(enabled ? mDisplay : nullptr);
			};
			mEnhancedText->Attach(*mSim,mWindow->GetClientViewHandle(),textHost);
			mSim->SetMemoryMode(kATMemoryMode_64K); mSim->SetMemoryClearMode(kATMemoryClearMode_Zero);
			mSim->SetHardwareMode(kATHardwareMode_800XL); mSim->SetPowerOnDelay(0); mSim->SetFrameSkipEnabled(false);
			mSim->SetKernel(kATFirmwareId_Kernel_LLEXL); mSim->SetBasic(kATFirmwareId_Basic_ATBasic);
			RestoreFirmwarePreferences();
			RestoreStartupPreferences();
			const bool basic=!options.persistPreferences || ![NSUserDefaults.standardUserDefaults objectForKey:@"Altirra.Mac.Basic"] || [NSUserDefaults.standardUserDefaults boolForKey:@"Altirra.Mac.Basic"];
			mSim->SetBASICEnabled(basic);
			mSim->SetVideoStandard(mSim->GetHardwareMode()!=kATHardwareMode_5200 && options.persistPreferences && [NSUserDefaults.standardUserDefaults boolForKey:@"Altirra.Mac.PAL"] ? kATVideoStandard_PAL : kATVideoStandard_NTSC);
			mSim->LoadROMs(); mSim->ColdReset(); mSim->Resume(); mTargetTick=double(mSim->GetScheduler()->GetTick64());
			RestoreSpeedPreferences();
			ApplySpeedFlags();
			InitializeMouseInput();
			InitializeJoystickInput();
			if(options.persistPreferences) {
				const NSInteger savedMode=[NSUserDefaults.standardUserDefaults integerForKey:@"Altirra.Mac.EnhancedText"];
				if(savedMode>kATUIEnhancedTextMode_None && savedMode<kATUIEnhancedTextModeCount) SetEnhancedTextMode((ATUIEnhancedTextMode)savedMode);
			}
			InitializeWindowCaption();
			if(mDestroyRequested) return;
			StartObservingApplicationActivity();
			if(mDestroyRequested) return;
			Layout(); mWindow->SetVisible(options.visible); if(options.visible) { mWindow->Activate(); mWindow->Focus(); }
			if(options.runTimer) StartTimer();
		} catch(...) { DestroyNow(); throw; }
	}
	void Destroy() override {
		if(mDestroying) return;
		vdrefptr<ATMacApplicationImpl> pin(this); StopTimer();
		if(mDepth) { mDestroyRequested=true; return; }
		DestroyNow();
	}
	void Advance(double seconds) override {
		if(!mInitialized || mDepth || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		if(!std::isfinite(seconds) || seconds<0) return;
		const uint64 activityEpoch=mActivityEpoch;
		mDebugger->Tick(); if(mDestroyRequested) return;
		if(auto *joysticks=mSim->GetJoystickManager()) joysticks->Poll();
		if(mDestroyRequested) return;
		if(ATUIShouldAdvanceEmulation(mSim->IsRunning(),mbApplicationActive,mbPauseWhenInactive)) {
			UpdateSpeedTiming(false);
			const double elapsed=activityEpoch==mActivityEpoch ? seconds : 0.0;
			mTargetTick+=std::min(elapsed,0.2)*mSpeedTiming.mCyclesPerSecond*mSpeedTiming.mRate;
			const bool turbo=mSim->IsTurboModeEnabled() && elapsed>0;
			const auto sliceStart=std::chrono::steady_clock::now();
			for(unsigned steps=0;steps<256 && (turbo || double(mSim->GetScheduler()->GetTick64())<mTargetTick) && !mDestroyRequested
				&& ATUIShouldAdvanceEmulation(mSim->IsRunning(),mbApplicationActive,mbPauseWhenInactive);++steps) {
				const auto result=mSim->Advance(false);
				if(result==ATSimulator::kAdvanceResult_WaitingForFrame) { mDisplay->Update(0); if(!turbo) break; }
				if(result==ATSimulator::kAdvanceResult_Stopped) break;
				if(turbo && std::chrono::steady_clock::now()-sliceStart>=std::chrono::milliseconds(4)) break;
			}
			if(turbo) mTargetTick=double(mSim->GetScheduler()->GetTick64());
		} else mTargetTick=double(mSim->GetScheduler()->GetTick64());
		if(!mDestroyRequested) mDebugger->Tick();
		if(!mDestroyRequested && !mSim->IsRunning()) ReleaseMouse();
		if(!mDestroyRequested && mEnhancedText) mEnhancedText->Refresh();
		if(!mDestroyRequested) { mDisplay->Update(0); mRenderer->Refresh(); }
		if(!mDestroyRequested) RefreshWindowCaption(false);
	}
	bool HandleInput(const ATNativeInputEvent& e) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return false;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		if(e.mType==ATNativeInputType::KeyDown && IsMouseCaptured() && (e.mNativeKeyCode==kVK_Escape || e.mNativeKeyCode==kVK_RightOption)) { ReleaseMouse(); return true; }
		if(e.mType>=ATNativeInputType::PointerDown && e.mType<=ATNativeInputType::Scroll) return HandleMouseInput(e);
		if(e.mModifiers&kATNativeInputCommand) return false;
		if(mEnhancedText && mEnhancedText->HandleInput(e)) return true;
		if(e.mType==ATNativeInputType::Text) { QueueCharacter(e.mCodePoint,(e.mModifiers&kATNativeInputControl)!=0,(e.mModifiers&kATNativeInputShift)!=0); return true; }
		if(e.mType!=ATNativeInputType::KeyDown && e.mType!=ATNativeInputType::KeyUp) return false;
		const bool down=e.mType==ATNativeInputType::KeyDown;
		mSim->GetPokey().SetShiftKeyState((e.mModifiers&kATNativeInputShift)!=0,true);
		mSim->GetPokey().SetControlKeyState((e.mModifiers&kATNativeInputControl)!=0);
		uint8 console=0;
		if(e.mNativeKeyCode==kVK_F2) console=1;
		if(e.mNativeKeyCode==kVK_F3) console=2;
		if(e.mNativeKeyCode==kVK_F4) console=4;
		if(console) {
			if(down) mKeyboardConsoleButtons|=console; else mKeyboardConsoleButtons&=uint8(~console);
			UpdateConsoleButtons(console); return true;
		}
		if(e.mNativeKeyCode==kVK_F7) { mSim->GetPokey().SetBreakKeyState(down,true); return true; }
		if(!down) return false;
		if(e.mNativeKeyCode==kVK_F5) { Reset((e.mModifiers&kATNativeInputShift)!=0); return true; }
		uint8 code=0xff;
		switch(e.mNativeKeyCode) {
			case kVK_Return: case kVK_ANSI_KeypadEnter: code=0x0c; break;
			case kVK_Tab: code=0x2c; break;
			case kVK_Delete: code=0x34; break;
			case kVK_Escape: code=0x1c; break;
			case kVK_LeftArrow: code=0x86; break;
			case kVK_RightArrow: code=0x87; break;
			case kVK_UpArrow: code=0x8e; break;
			case kVK_DownArrow: code=0x8f; break;
		}
		if(code==0xff) {
			if((e.mModifiers&kATNativeInputControl) && e.mCodePoint) {
				QueueCharacter(e.mCodePoint,true,(e.mModifiers&kATNativeInputShift)!=0);
				return true;
			}
			return false;
		}
		if(e.mModifiers&kATNativeInputShift) code|=0x40;
		if(e.mModifiers&kATNativeInputControl) code|=0x80;
		mSim->GetPokey().PushKey(code,e.mbRepeat,true,false,true); return true;
	}
	void SetConsoleTrigger(uint32 trigger,bool state) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		if(state && NSApp.modalWindow) return;
		uint8 console=0;
		if(trigger==kATInputTrigger_Start) console=1;
		if(trigger==kATInputTrigger_Select) console=2;
		if(trigger==kATInputTrigger_Option) console=4;
		if(console) {
			if(state) mJoystickConsoleButtons|=console; else mJoystickConsoleButtons&=uint8(~console);
			UpdateConsoleButtons(console); return;
		}
		if(trigger==kATInputTrigger_Turbo && mbJoystickTurbo!=state) {
			mbJoystickTurbo=state;
			ApplySpeedFlags();
		} else if(trigger==kATInputTrigger_KeySpace) {
			if(state) mSim->GetPokey().PushRawKey(0x21,true);
			else mSim->GetPokey().ReleaseRawKey(0x21,true);
		} else if(state && (trigger==kATInputTrigger_ColdReset || trigger==kATInputTrigger_WarmReset)) {
			const bool cold=trigger==kATInputTrigger_ColdReset;
			dispatch_async(dispatch_get_main_queue(), ^{ if(!NSApp.modalWindow) pin->Reset(cold); });
		}
	}
	void TypeText(const std::u32string& text) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		if(mEnhancedText && mEnhancedText->GetMode()==kATUIEnhancedTextMode_Software) {
			auto *terminal=mSim->GetVirtualScreenHandler();
			if(terminal && !terminal->IsPassThroughEnabled() && !terminal->IsRawInputActive()) { mEnhancedText->Paste(text); return; }
		}
		for(char32_t c:text) QueueCharacter(c,false,false);
	}
	void Pause(bool pause) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return; vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		if(pause) { ReleaseMouse(); if(mDestroyRequested) return; mSim->Pause(); } else mSim->Resume(); mTargetTick=double(mSim->GetScheduler()->GetTick64()); mRenderer->Refresh(); RefreshWindowCaption(true);
	}
	void Reset(bool cold) override {
		if(!mInitialized || mDestroying || mDestroyRequested || mConfigurationChangeBusy || mMediaLoadBusy) return; vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		if(cold) mSim->ColdReset(); else mSim->WarmReset(); mSim->Resume(); UpdateSpeedTiming(true); RefreshWindowCaption(true);
	}
	void SetBrowserEnabled(bool enabled) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		auto& manager=*mSim->GetDeviceManager();
		auto *device=manager.GetDeviceByTag("browser");
		if(enabled && !device) manager.AddDevice("browser",ATPropertySet());
		else if(!enabled && device) manager.RemoveDevice(device);
		if(mOptions.persistPreferences) [NSUserDefaults.standardUserDefaults setBool:enabled forKey:@"Altirra.Mac.Browser"];
	}
	bool IsBrowserEnabled() const override {
		return mInitialized && mSim && mSim->GetDeviceManager()->GetDeviceByTag("browser")!=nullptr;
	}
	void SetVideoStandard(ATVideoStandard standard) override {
		if(!CanRequestConfigurationChange()) return; vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		mSim->SetVideoStandard(standard); Reset(true);
		if(mOptions.persistPreferences) [NSUserDefaults.standardUserDefaults setBool:mSim->IsVideo50Hz() forKey:@"Altirra.Mac.PAL"];
	}
	void SetBASIC(bool enabled) override {
		if(!CanRequestConfigurationChange()) return; vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		mSim->SetBASICEnabled(enabled); Reset(true);
		if(mOptions.persistPreferences) [NSUserDefaults.standardUserDefaults setBool:enabled forKey:@"Altirra.Mac.Basic"];
	}
	bool SelectKernelFirmware(uint64 id) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return false;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);

		if(id==kATFirmwareId_Kernel_HLE) id=kATFirmwareId_Kernel_LLE;
		if(mSim->GetKernelId()==id) return true;

		ATFirmwareType firmwareType=kATFirmwareType_Unknown;
		if(id) {
			ATFirmwareInfo info {};
			if(!mSim->GetFirmwareManager()->GetFirmwareInfo(id,info) || !ATIsKernelFirmwareType(info.mType))
				throw MyError("The selected firmware is not a valid kernel image.");
			firmwareType=info.mType;
		}

		const ATHardwareMode currentMode=mSim->GetHardwareMode();
		const ATHardwareMode targetMode=ATGetKernelFirmwareHardwareMode(currentMode,firmwareType);
		if(targetMode!=currentMode && !ConfirmFirmwareHardwareChange())
			return false;
		if(mDestroyRequested) return false;

		if(targetMode!=currentMode)
			ApplyHardwareModeForFirmware(targetMode);

		const ATMemoryMode targetMemory=ATGetKernelFirmwareMemoryMode(mSim->GetMemoryMode(),firmwareType);
		if(targetMemory!=mSim->GetMemoryMode()) mSim->SetMemoryMode(targetMemory);
		mSim->SetKernel(id);
		Reset(true);
		if(!mDestroyRequested && mOptions.persistPreferences) SaveFirmwarePreference(id,"Altirra.Mac.KernelFirmware");
		return !mDestroyRequested;
	}
	bool SelectBASICFirmware(uint64 id) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return false;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		if(mSim->GetBasicId()==id) return true;

		if(id) {
			ATFirmwareInfo info {};
			if(!mSim->GetFirmwareManager()->GetFirmwareInfo(id,info) || info.mType!=kATFirmwareType_Basic)
				throw MyError("The selected firmware is not a valid BASIC image.");
		}

		mSim->SetBasic(id);
		Reset(true);
		if(!mDestroyRequested && mOptions.persistPreferences) SaveFirmwarePreference(id,"Altirra.Mac.BasicFirmware");
		return !mDestroyRequested;
	}
	void AddCustomDevice(const wchar_t *path,bool hotReload,bool allowUICommands) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		ATPropertySet properties; properties.SetString("path",path);
		properties.SetBool("hotreload",hotReload); properties.SetBool("allowunsafe",allowUICommands);
		mSim->GetDeviceManager()->AddDevice("custom",properties);
	}
	void RemoveCustomDevices() override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		auto& manager=*mSim->GetDeviceManager();
		while(auto *device=manager.GetDeviceByTag("custom")) manager.RemoveDevice(device);
	}
	uint32 GetCustomDeviceCount() const override {
		if(!mInitialized || !mSim) return 0;
		uint32 count=0;
		while(mSim->GetDeviceManager()->GetDeviceByTag("custom",count)) ++count;
		return count;
	}
	void AddPipeSerialDevice(const wchar_t *name,uint32 baudRate) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		if(!name || !*name) throw MyError("The local serial port name cannot be empty.");
		if(baudRate<1 || baudRate>1000000) throw MyError("The local serial port baud rate must be between 1 and 1000000.");
		bool hasNonPeriod=false;
		for(const wchar_t *p=name;*p;++p) {
			if(*p<32 || *p==L'<' || *p==L'>' || *p==L':' || *p==L'"' || *p==L'/' || *p==L'\\' || *p==L'|' || *p==L'?' || *p==L'*')
				throw MyError("The local serial port name contains an invalid character.");
			if(*p!=L'.') hasNonPeriod=true;
		}
		if(!hasNonPeriod) throw MyError("The local serial port name cannot consist only of periods.");
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		auto& manager=*mSim->GetDeviceManager();
		for(uint32 index=0;IATDevice *existing=manager.GetDeviceByTag("pipeserial",index);++index) {
			ATPropertySet settings; existing->GetSettings(settings);
			if(!std::wcscmp(settings.GetString("pipe_name",L"AltirraSerial"),name))
				throw MyError("A local serial port named '%ls' already exists.",name);
		}
		ATPropertySet properties; properties.SetString("pipe_name",name); properties.SetUint32("baud_rate",baudRate);
		IATDevice *adapter=nullptr;
		IATDevice *port=nullptr;
		try {
			adapter=manager.AddDevice(&g_ATDeviceDefRVerter,ATPropertySet());
			if(!adapter) throw MyError("Cannot create the R-Verter serial adapter.");
			auto *parent=vdpoly_cast<IATDeviceParent *>(adapter);
			auto *bus=parent ? parent->GetDeviceBus(0) : nullptr;
			if(!bus || !bus->GetSupportedType(0) || std::strcmp(bus->GetSupportedType(0),"serial"))
				throw MyError("The R-Verter does not expose a compatible serial bus.");
			port=manager.AddDevice(&g_ATDeviceDefPipeSerial,properties,true);
			if(!port) throw MyError("Cannot create the local serial port device.");
			auto *control=vdpoly_cast<IATPipeSerialControl *>(port);
			VDStringW startupError;
			if(!control || control->GetStartupError(startupError))
				throw MyError("Cannot start the local serial port: %ls",startupError.c_str());
			bus->AddChildDevice(port);
			if(port->GetParent()!=parent || port->GetParentBusIndex()!=0)
				throw MyError("Cannot attach the local serial port to the R-Verter.");
			mPipeSerialBindings.emplace_back(adapter,port);
		} catch(...) {
			if(port) {
				if(auto *parent=port->GetParent()) {
					if(auto *bus=parent->GetDeviceBus(port->GetParentBusIndex())) bus->RemoveChildDevice(port);
				}
				manager.RemoveDevice(port);
			}
			if(adapter) manager.RemoveDevice(adapter);
			throw;
		}
	}
	void RemovePipeSerialDevices() override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		RemovePipeSerialBindings();
	}
	uint32 GetPipeSerialDeviceCount() const override {
		if(!mInitialized || !mSim) return 0;
		uint32 count=0;
		const auto& manager=*mSim->GetDeviceManager();
		for(const auto& binding:mPipeSerialBindings) {
			for(uint32 i=0;i<manager.GetDeviceCount();++i) {
				if(manager.GetDeviceByIndex(i)==binding.mpPort.get()) { ++count; break; }
			}
		}
		return count;
	}
	bool AreFilePanelsAllowed() const override { return mOptions.allowFilePanels; }
	ATMacMediaResult OpenFile(const wchar_t *path,bool adjust,bool boot) override { return LoadMedia(path,adjust,boot,-1); }
	ATMacMediaResult AttachCartridge(const wchar_t *path,bool secondary,bool adjust) override { return LoadMedia(path,adjust,false,secondary ? 1 : 0); }
	bool DetachCartridge(bool secondary) override {
		if(!CanRequestConfigurationChange()) return false;
		const int slot=secondary ? 1 : 0;
		if(!mSim->IsCartridgeAttached(slot)) return true;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this); ConfigurationChangeOperation busy(*this);
		const auto policy=ATUIGetResetChangePolicy(mResetFlags,kATUIResetFlag_CartridgeChange,mSim->TicksSinceColdReset());
		if(!ConfirmStorageDiscard(0,ATStorageId(kATStorageId_Cartridge+slot),false,@"Discard and Detach") || mDestroyRequested) return false;
		if(!ConfirmResetChange(policy,@"Changing cartridge") || mDestroyRequested) return false;
		if(!secondary && mSim->GetHardwareMode()==kATHardwareMode_5200) mSim->LoadCartridge5200Default();
		else mSim->UnloadCartridge(slot);
		if(mDestroyRequested) return false;
		if(policy.mbShouldColdReset) mSim->ColdReset();
		if(mDestroyRequested) return false;
		UpdateSpeedTiming(true); RefreshWindowCaption(true);
		return !mDestroyRequested;
	}
	ATMacMediaResult LoadMedia(const wchar_t *path,bool adjust,bool boot,int cartridgeSlot) {
		if(!mInitialized || mDestroying || mDestroyRequested) throw MyError("The emulator is not running.");
		if(mMediaLoadBusy || mQuickStateBusy || mConfigurationChangeBusy) return ATMacMediaResult::Cancelled;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this); MediaLoadOperation busy(*this);
		ATMediaLoadContext load; load.mOriginalPath=path; load.mImageName=path; load.mWriteMode=kATMediaWriteMode_RO;
		ATImageLoadContext imageContext{};
		if(cartridgeSlot>=0) { imageContext.mLoadType=kATImageType_Cartridge; imageContext.mLoadIndex=cartridgeSlot; load.mpImageLoadContext=&imageContext; }
		const bool wasRunning=mSim->IsRunning();
		const uint32 unloadMask=boot ? mBootUnloadStorageMask : 0;
		load.mbStopOnModeIncompatibility=true; load.mbStopOnMemoryConflictBasic=true;
		// Decode once without installing the image. Requirements and decode errors
		// are resolved before any current media or machine configuration is changed.
		load.mbStopAfterImageLoaded=true;
		mSim->Load(load);
		if(mDestroyRequested) return ATMacMediaResult::Cancelled;
		if(!load.mpImage) throw MyError("The media image could not be decoded.");
		load.mbStopAfterImageLoaded=false;
		const ATImageType type=load.mpImage->GetImageType();
		if(cartridgeSlot>=0 && type!=kATImageType_Cartridge) throw MyError("The selected file is not a cartridge image.");
		const auto cartridgePolicy=ATUIGetResetChangePolicy(mResetFlags,kATUIResetFlag_CartridgeChange,mSim->TicksSinceColdReset());
		const bool requires5200=load.mbMode5200Required && mSim->GetHardwareMode()!=kATHardwareMode_5200;
		const bool requiresComputer=load.mbModeComputerRequired && mSim->GetHardwareMode()==kATHardwareMode_5200;
		if(!adjust && requires5200) return ATMacMediaResult::Needs5200;
		if(!adjust && requiresComputer) return ATMacMediaResult::NeedsComputer;
		if(!adjust && type==kATImageType_Program && mSim->IsBASICEnabled() && mSim->SupportsInternalBasic()) {
			IATBlobImage *program=vdpoly_cast<IATBlobImage *>(load.mpImage.get());
			vdfastvector<ATProgramBlock> blocks;
			ATParseProgramImage(program->GetBuffer(),program->GetSize(),blocks);
			if(ATCheckProgramOverlap(0xA000,0x2000,blocks)) return ATMacMediaResult::NeedsBasicDisabled;
		}
		const bool isState=type==kATImageType_SaveState || type==kATImageType_SaveState2;
		if(!isState) {
			const ATStorageId replacement=type==kATImageType_Disk ? kATStorageId_Disk : type==kATImageType_Cartridge ? ATStorageId(kATStorageId_Cartridge+(cartridgeSlot>0 ? cartridgeSlot : 0)) : type==kATImageType_Tape ? kATStorageId_Tape : kATStorageId_None;
			if(!ConfirmStorageDiscard(unloadMask,replacement,boot,cartridgeSlot>=0 ? @"Discard and Attach" : nil) || mDestroyRequested) return ATMacMediaResult::Cancelled;
			if(cartridgeSlot>=0 && !(adjust && (requires5200 || requiresComputer)) && !ConfirmResetChange(cartridgePolicy,@"Changing cartridge")) return ATMacMediaResult::Cancelled;
			if(mDestroyRequested) return ATMacMediaResult::Cancelled;
			if(boot) ATUnloadStorageForBoot(*mSim,unloadMask);
			if(mDestroyRequested) return ATMacMediaResult::Cancelled;
		}
		bool configurationChanged=false;
		for(unsigned attempt=0;attempt<3;++attempt) {
			load.mbModeIncompatible=load.mbModeComputerRequired=load.mbMode5200Required=load.mbMemoryConflictBasic=false;
			const bool loaded=mSim->Load(load);
			if(mDestroyRequested) return ATMacMediaResult::Cancelled;
			if(loaded) {
				if((boot || configurationChanged || (cartridgeSlot>=0 && cartridgePolicy.mbShouldColdReset)) && !isState) mSim->ColdReset();
				if(mDestroyRequested) return ATMacMediaResult::Cancelled;
				if(boot || wasRunning) mSim->Resume(); else mSim->Pause();
				if(mDestroyRequested) return ATMacMediaResult::Cancelled;
				mTargetTick=double(mSim->GetScheduler()->GetTick64()); mLastTime=std::chrono::steady_clock::now(); RefreshWindowCaption(true);
				if(mDestroyRequested) return ATMacMediaResult::Cancelled;
				const auto fileName=VDTextWToU8(VDStringW(path));
				reinterpret_cast<NSWindow *>(mWindow->GetWindowHandle()).representedURL=[NSURL fileURLWithPath:[NSString stringWithUTF8String:fileName.c_str()]];
				if(mDestroyRequested) return ATMacMediaResult::Cancelled;
				mWindow->Focus();
				return ATMacMediaResult::Loaded;
			}
			if(!adjust) return load.mbMode5200Required ? ATMacMediaResult::Needs5200 : load.mbModeComputerRequired ? ATMacMediaResult::NeedsComputer : load.mbMemoryConflictBasic ? ATMacMediaResult::NeedsBasicDisabled : throw MyError("The media could not be loaded.");
			configurationChanged=true;
			if(load.mbMode5200Required) { mSim->SetHardwareMode(kATHardwareMode_5200); mSim->SetKernel(kATFirmwareId_5200_LLE); }
			else if(load.mbModeComputerRequired) { mSim->SetHardwareMode(kATHardwareMode_800XL); mSim->SetKernel(kATFirmwareId_Kernel_LLEXL); }
			else if(load.mbMemoryConflictBasic) mSim->SetBASICEnabled(false);
			else throw MyError("The media could not be loaded.");
			if(mDestroyRequested) return ATMacMediaResult::Cancelled;
		}
		throw MyError("The media configuration could not be resolved.");
	}
	void SaveSnapshot(const wchar_t *path) override { if(!mInitialized || mDestroying || mDestroyRequested) return; if(mMediaLoadBusy || mConfigurationChangeBusy) throw MyError("A machine change is in progress."); vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this); mSim->SaveState(path); }
	bool HasQuickState() const override {
		return mInitialized && !mDestroying && !mDestroyRequested && mQuickState.HasSnapshot();
	}
	bool QuickSaveState() override {
		if(!mInitialized || mDestroying || mDestroyRequested || mQuickStateBusy || mMediaLoadBusy || mConfigurationChangeBusy) return false;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this); QuickStateOperation busy(*this);
		if(!ConfirmQuickSnapshot() || mDestroyRequested) return false;
		mQuickState.Save(*mSim);
		return !mDestroyRequested;
	}
	bool QuickLoadState() override {
		if(!HasQuickState() || mQuickStateBusy || mMediaLoadBusy || mConfigurationChangeBusy) return false;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this); QuickStateOperation busy(*this);
		if(!mQuickState.Load(*mSim) || mDestroyRequested) return false;
		mTargetTick=double(mSim->GetScheduler()->GetTick64());
		mLastTime=std::chrono::steady_clock::now();
		mDisplay->Update(0); mRenderer->Refresh();
		return true;
	}
	std::vector<std::wstring> GetMouseInputPresets() const override {
		std::vector<std::wstring> names;
		if(!mInitialized || mDestroying || mDestroyRequested) return names;
		for(const auto& preset:mMousePresets)
			if(IsInputPresetAvailable(*preset)) names.emplace_back(preset->GetName());
		return names;
	}
	std::wstring GetMouseInputPreset() const override {
		if(!mInitialized || mDestroying || mDestroyRequested || !mMousePreset || !IsInputPresetAvailable(*mMousePreset) || !mSim->GetInputManager()->IsInputMapEnabled(mMousePreset)) return {};
		return mMousePreset->GetName();
	}
	void SetMouseInputPreset(const wchar_t *name) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		vdrefptr<ATInputMap> selected;
		if(name && *name) {
			for(const auto& preset:mMousePresets)
				if(!std::wcscmp(preset->GetName(),name) && IsInputPresetAvailable(*preset)) { selected=preset; break; }
			if(!selected) throw MyError("The selected mouse input preset is not available for this machine.");
		}
		ReleaseMouse();
		IATJoystickManager *const joysticks=BeginInputMapChange();
		auto& manager=*mSim->GetInputManager();
		if(mMousePreset) manager.ActivateInputMap(mMousePreset,false);
		if(selected) {
			bool registered=false;
			for(uint32 i=0;i<manager.GetInputMapCount();++i) {
				vdrefptr<ATInputMap> existing;
				if(manager.GetInputMapByIndex(i,~existing) && existing==selected) { registered=true; break; }
			}
			if(!registered) manager.AddInputMap(selected);
			manager.ActivateInputMap(selected,true);
		}
		mMousePreset=selected;
		EndInputMapChange(joysticks);
		mRenderer->SetPadInputEnabled(manager.HasNonBeamPointer());
		if(mOptions.persistPreferences) {
			if(selected) { const auto text=VDTextWToU8(VDStringW(selected->GetName())); [NSUserDefaults.standardUserDefaults setObject:[NSString stringWithUTF8String:text.c_str()] forKey:@"Altirra.Mac.MousePreset"]; }
			else [NSUserDefaults.standardUserDefaults removeObjectForKey:@"Altirra.Mac.MousePreset"];
		}
	}
	bool CaptureMouse() override {
		if(!mInitialized || mDestroying || mDestroyRequested || !mSim->IsRunning() || !mSim->GetInputManager()->IsMouseMapped()) return false;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		if(!mWindow->IsMouseCaptured() && !mWindow->CaptureMouse(!mSim->GetInputManager()->IsMouseAbsoluteMode())) return false;
		mMouseInput.SetCaptured(true);
		RefreshWindowCaption(true);
		return true;
	}
	void ReleaseMouse() override {
		if(!mInitialized || mDestroying) { ReleaseMouseNow(); return; }
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this); ReleaseMouseNow();
	}
	bool IsMouseCaptured() const override { return mInitialized && mWindow->IsMouseCaptured(); }
	bool IsMouseAutoCapture() const override { return mMouseInput.IsAutoCapture(); }
	void SetMouseAutoCapture(bool enabled) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		mMouseInput.SetAutoCapture(enabled);
		if(mOptions.persistPreferences) [NSUserDefaults.standardUserDefaults setBool:enabled forKey:@"Altirra.Mac.MouseAutoCapture"];
	}
	std::vector<std::wstring> GetJoystickInputPresets() const override {
		std::vector<std::wstring> names;
		if(!mInitialized || mDestroying || mDestroyRequested) return names;
		for(const auto& preset:mJoystickPresets)
			if(IsInputPresetAvailable(*preset)) names.emplace_back(preset->GetName());
		return names;
	}
	std::wstring GetJoystickInputPreset() const override {
		const auto names=GetEnabledJoystickInputPresets();
		return names.size()==1 ? names.front() : std::wstring();
	}
	std::vector<std::wstring> GetEnabledJoystickInputPresets() const override {
		std::vector<std::wstring> names;
		if(!mInitialized || mDestroying || mDestroyRequested) return names;
		for(const auto& preset:mJoystickPresets)
			if(IsInputPresetAvailable(*preset) && mSim->GetInputManager()->IsInputMapEnabled(preset)) names.emplace_back(preset->GetName());
		return names;
	}
	bool IsJoystickInputPresetEnabled(const wchar_t *name) const override {
		if(!name) return false;
		const auto names=GetEnabledJoystickInputPresets();
		return std::find(names.begin(),names.end(),std::wstring(name))!=names.end();
	}
	void SetJoystickInputPreset(const wchar_t *name) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		vdrefptr<ATInputMap> selected;
		if(name && *name) {
			for(const auto& preset:mJoystickPresets)
				if(!std::wcscmp(preset->GetName(),name) && IsInputPresetAvailable(*preset)) { selected=preset; break; }
			if(!selected) throw MyError("The selected controller input preset is not available for this machine.");
		}
		ReleaseMouse();
		IATJoystickManager *const joysticks=BeginInputMapChange();
		auto& manager=*mSim->GetInputManager();
		for(const auto& preset:mJoystickPresets)
			if(manager.IsInputMapEnabled(preset)) manager.ActivateInputMap(preset,false);
		if(selected) {
			bool registered=false;
			for(uint32 i=0;i<manager.GetInputMapCount();++i) {
				vdrefptr<ATInputMap> existing;
				if(manager.GetInputMapByIndex(i,~existing) && existing==selected) { registered=true; break; }
			}
			if(!registered) manager.AddInputMap(selected);
			manager.ActivateInputMap(selected,true);
		}
		EndInputMapChange(joysticks); SaveJoystickSelections();
	}
	void SetJoystickInputPresetEnabled(const wchar_t *name,bool enabled) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		vdrefptr<ATInputMap> selected;
		if(name) for(const auto& preset:mJoystickPresets)
			if(!std::wcscmp(preset->GetName(),name) && IsInputPresetAvailable(*preset)) { selected=preset; break; }
		if(!selected) throw MyError("The selected controller input preset is not available for this machine.");
		auto& manager=*mSim->GetInputManager();
		if(manager.IsInputMapEnabled(selected)==enabled) return;
		ReleaseMouse();
		IATJoystickManager *const joysticks=BeginInputMapChange();
		if(enabled) {
			bool registered=false;
			for(uint32 i=0;i<manager.GetInputMapCount();++i) {
				vdrefptr<ATInputMap> existing;
				if(manager.GetInputMapByIndex(i,~existing) && existing==selected) { registered=true; break; }
			}
			if(!registered) manager.AddInputMap(selected);
		}
		manager.ActivateInputMap(selected,enabled);
		EndInputMapChange(joysticks); SaveJoystickSelections();
	}
	void RescanJoysticks() override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		if(auto *joysticks=mSim->GetJoystickManager()) joysticks->RescanForDevices();
	}
	void ShowJoystickSetup() override {
		if(!mInitialized || mDestroying || mDestroyRequested || !mJoystickSetup) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this); mJoystickSetup->Show();
	}
	std::wstring GetJoystickInputStatus() const override {
		if(!mInitialized || mDestroying || mDestroyRequested || !mpNativeJoystickSource) return {};
		const VDStringW status=ATGetMacJoystickSourceStatus(*mpNativeJoystickSource);
		return status.c_str();
	}
	void ShowAudio(bool visible) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return; vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		mSim->SetAudioMonitorEnabled(visible); mSim->SetAudioScopeEnabled(visible); mSim->SetAudioStatusEnabled(visible); mRenderer->ShowAudioWindow(visible);
	}
	void Layout() {
		if(!mRenderer || !mWindow->IsValid() || !mView || mLayingOut) return;
		mLayingOut=true;
		const auto size=mWindow->GetClientSize(); mRenderer->Relayout(size.w,size.h);
		const int safe=mRenderer->GetIndicatorSafeHeight(); NSView *parent=reinterpret_cast<NSView *>(mWindow->GetClientViewHandle());
		[reinterpret_cast<NSView *>(mView) setFrame:NSMakeRect(0,parent.isFlipped ? 0 : safe,std::max(0,size.w),std::max(0,size.h-safe))];
		if(mEnhancedText) {
			const int top=parent.isFlipped ? 0 : safe;
			mEnhancedText->SetFrame(vdrect32(0,top,std::max(0,size.w),top+std::max(0,size.h-safe)));
		}
		mLayingOut=false;
	}
	void WindowGone() {
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this); StopTimer(); mDestroyRequested=true;
		auto callback=mClosed; if(callback) callback();
	}
	void ReleaseKeys() {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		ReleaseMouse();
		mSim->GetPokey().SetShiftKeyState(false,true); mSim->GetPokey().SetControlKeyState(false); mSim->GetPokey().SetBreakKeyState(false,true);
		const uint8 released=mKeyboardConsoleButtons; mKeyboardConsoleButtons=0; UpdateConsoleButtons(released);
	}
	void ApplicationActivityChanged(bool active) {
		if(!mInitialized || mDestroying || mDestroyRequested || !mOptions.observeApplicationActivity || mbApplicationActive==active) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		mbApplicationActive=active;
		if(!active) { ReleaseKeys(); if(mDestroyRequested) return; }
		RebaseActivityClock(); RefreshWindowCaption(true);
	}
	void TimerFired() {
		const auto now=std::chrono::steady_clock::now(); const double delta=std::chrono::duration<double>(now-mLastTime).count(); mLastTime=now;
		try { Advance(delta); }
		catch(const MyError& error) {
			if(mInitialized && mRenderer) { Pause(true); mRenderer->SetStatusMessage(VDTextU8ToW(error.c_str(),int(std::strlen(error.c_str()))).c_str()); mRenderer->Refresh(); }
		}
	}
private:
	void RebaseActivityClock() {
		++mActivityEpoch;
		mTargetTick=double(mSim->GetScheduler()->GetTick64()); mLastTime=std::chrono::steady_clock::now();
		ResetCaptionStatistics();
	}
	void StartObservingApplicationActivity() {
		if(mOptions.persistPreferences) {
			id value=[NSUserDefaults.standardUserDefaults objectForKey:@"Altirra.Mac.PauseWhenInactive"];
			if([value isKindOfClass:NSNumber.class]) mbPauseWhenInactive=[value boolValue];
		}
		mbApplicationActive=!mOptions.observeApplicationActivity || NSApp.isActive;
		if(mOptions.observeApplicationActivity) {
			mpActivityObserver=[[ATApplicationActivityObserver alloc] init]; mpActivityObserver->owner=this;
			NSNotificationCenter *center=NSNotificationCenter.defaultCenter;
			[center addObserver:mpActivityObserver selector:@selector(becameActive:) name:NSApplicationDidBecomeActiveNotification object:NSApp];
			[center addObserver:mpActivityObserver selector:@selector(resignedActive:) name:NSApplicationDidResignActiveNotification object:NSApp];
		}
		RebaseActivityClock(); RefreshWindowCaption(true);
	}
	void StopObservingApplicationActivity() {
		if(!mpActivityObserver) return;
		mpActivityObserver->owner=nullptr;
		[NSNotificationCenter.defaultCenter removeObserver:mpActivityObserver];
		[mpActivityObserver release]; mpActivityObserver=nil;
	}
	void SaveCaptionPreferences() {
		if(!mOptions.persistPreferences) return;
		NSUserDefaults *preferences=NSUserDefaults.standardUserDefaults;
		if(mCaptionSource.empty()) [preferences removeObjectForKey:@"Altirra.Mac.WindowCaptionTemplate"];
		else [preferences setObject:[NSString stringWithUTF8String:mCaptionSource.c_str()] forKey:@"Altirra.Mac.WindowCaptionTemplate"];
		[preferences setBool:mbCaptionShowFPS forKey:@"Altirra.Mac.ShowFPS"];
	}
	void ResetCaptionStatistics() {
		mCaptionSampleTime=std::chrono::steady_clock::now(); mCaptionCpuTime=std::clock();
		mCaptionSampleFrame=mSim->GetAntic().GetRawFrameCounter(); mCaptionColdStart=mSim->GetColdStartId();
		mCaptionFps=0; mCaptionCpu=0;
	}
	void InitializeWindowCaption() {
		ATUIWindowCaptionHostServices host;
		host.mpIsDebugging=[this] { return mDebugger && mDebugger->IsVisible(); };
		host.mpGetMouseCaptureText=[](bool) { return VDStringW(L"Mouse captured - Escape or right Option to release"); };
		ATUICreateWindowCaptionUpdater(~mCaption,host);
		mCaption->Init([this](const wchar_t *title) {
			if(!mDestroying && !mDestroyRequested && mWindow->IsValid()) mWindow->SetCaption(title);
		});
		if(mDestroyRequested) return;
		mCaption->InitMonitoring(mSim.get());
		if(mOptions.persistPreferences) {
			NSUserDefaults *preferences=NSUserDefaults.standardUserDefaults;
			id saved=[preferences objectForKey:@"Altirra.Mac.WindowCaptionTemplate"];
			if([saved isKindOfClass:NSString.class]) {
				const char *bytes=[saved UTF8String];
				if(bytes && ATUIParseWindowCaptionFormat(bytes)<0) mCaptionSource=bytes;
			}
			mbCaptionShowFPS=[preferences boolForKey:@"Altirra.Mac.ShowFPS"];
		}
		mCaption->SetTemplate(mCaptionSource.c_str()); mCaption->SetShowFps(mbCaptionShowFPS);
		ResetCaptionStatistics(); RefreshWindowCaption(true);
	}
	void RefreshWindowCaption(bool force) {
		if(!mInitialized || mDestroying || mDestroyRequested || !mCaption || !mWindow->IsValid()) return;
		// A title observer may request teardown; keep the updater alive through its callback.
		const vdrefptr<IATUIWindowCaptionUpdater> caption=mCaption;
		if(mCaptionColdStart!=mSim->GetColdStartId()) ResetCaptionStatistics();
		const auto now=std::chrono::steady_clock::now();
		const double elapsed=std::chrono::duration<double>(now-mCaptionSampleTime).count();
		const uint32 frame=mSim->GetAntic().GetRawFrameCounter();
		if(elapsed>=0.25) {
			const std::clock_t cpu=std::clock();
			mCaptionFps=float(uint32(frame-mCaptionSampleFrame)/elapsed);
			mCaptionCpu=cpu!=std::clock_t(-1) && mCaptionCpuTime!=std::clock_t(-1)
				? float(100.0*double(cpu-mCaptionCpuTime)/(CLOCKS_PER_SEC*elapsed)) : 0.0f;
			mCaptionSampleFrame=frame; mCaptionCpuTime=cpu; mCaptionSampleTime=now;
		}
		caption->SetMouseCaptured(IsMouseCaptured(),false);
		caption->SetFullScreen((reinterpret_cast<NSWindow *>(mWindow->GetWindowHandle()).styleMask&NSWindowStyleMaskFullScreen)!=0);
		if(force) caption->CheckForStateChange(true);
		const bool running=ATUIShouldAdvanceEmulation(mSim->IsRunning(),mbApplicationActive,mbPauseWhenInactive);
		caption->Update(running,(int)frame,running ? mCaptionFps : 0.0f,running ? mCaptionCpu : 0.0f);
	}
	void UpdateSpeedTiming(bool rebase) {
		const ATSpeedTiming timing=ATComputeSpeedTiming(mSim->GetVideoStandard(),mFrameRateMode,mSpeedModifier,
			mSim->IsTurboModeEnabled(),IsSlowMotionEnabled(),0.5f);
		if(timing.mCyclesPerSecond!=mSpeedTiming.mCyclesPerSecond || timing.mRate!=mSpeedTiming.mRate)
			mSim->GetAudioOutput()->SetCyclesPerSecond(timing.mCyclesPerSecond,1.0/timing.mRate);
		mSpeedTiming=timing;
		if(rebase) {
			mTargetTick=double(mSim->GetScheduler()->GetTick64());
			mLastTime=std::chrono::steady_clock::now();
		}
	}
	void ApplySpeedFlags() {
		mSim->SetTurboModeEnabled(mbJoystickTurbo || (mSpeedFlags&(kATUISpeedFlags_Turbo|kATUISpeedFlags_TurboPulse))!=0);
		UpdateSpeedTiming(true);
	}
	void ChangeSpeedFlags(uint8 mask,uint8 value) {
		const uint8 flags=(mSpeedFlags&~mask)|(value&mask);
		if(flags==mSpeedFlags) return;
		mSpeedFlags=flags; ApplySpeedFlags();
	}
	void SaveSpeedPreferences() {
		if(!mOptions.persistPreferences) return;
		NSUserDefaults *preferences=NSUserDefaults.standardUserDefaults;
		[preferences setFloat:mSpeedModifier forKey:@"Altirra.Mac.SpeedModifier"];
		[preferences setInteger:mFrameRateMode forKey:@"Altirra.Mac.FrameRateMode"];
		[preferences setBool:IsTurboEnabled() forKey:@"Altirra.Mac.Turbo"];
		[preferences setBool:IsSlowMotionEnabled() forKey:@"Altirra.Mac.SlowMotion"];
	}
	void RestoreStartupPreferences() {
		if(!mOptions.persistPreferences) return;
		NSUserDefaults *preferences=NSUserDefaults.standardUserDefaults;
		id resetFlags=[preferences objectForKey:@"Altirra.Mac.ResetFlags"];
		if([resetFlags isKindOfClass:NSNumber.class]) {
			const double value=[resetFlags doubleValue];
			if(std::isfinite(value) && std::trunc(value)==value && value>=0 && value<=std::numeric_limits<uint32>::max()) mResetFlags=uint32(value);
		}
		id delay=[preferences objectForKey:@"Altirra.Mac.PowerOnDelay"];
		if([delay isKindOfClass:NSNumber.class]) {
			const double value=[delay doubleValue];
			if(std::isfinite(value) && std::trunc(value)==value
				&& value>=std::numeric_limits<int>::min() && value<=std::numeric_limits<int>::max())
				mSim->SetPowerOnDelay((int)value);
		}
		id mask=[preferences objectForKey:@"Altirra.Mac.BootUnloadStorageMask"];
		if([mask isKindOfClass:NSNumber.class]) {
			const double value=[mask doubleValue];
			if(std::isfinite(value) && std::trunc(value)==value && value>=0 && value<=std::numeric_limits<uint32>::max())
				mBootUnloadStorageMask=uint32(value)&kATStorageTypeMask_All;
		}
	}
	void RestoreSpeedPreferences() {
		if(!mOptions.persistPreferences) return;
		NSUserDefaults *preferences=NSUserDefaults.standardUserDefaults;
		id modifier=[preferences objectForKey:@"Altirra.Mac.SpeedModifier"];
		if([modifier isKindOfClass:NSNumber.class] && std::isfinite([modifier floatValue])) mSpeedModifier=[modifier floatValue];
		id mode=[preferences objectForKey:@"Altirra.Mac.FrameRateMode"];
		if([mode isKindOfClass:NSNumber.class] && [mode integerValue]>=0 && [mode integerValue]<kATFrameRateModeCount)
			mFrameRateMode=(ATFrameRateMode)[mode integerValue];
		if([preferences boolForKey:@"Altirra.Mac.Turbo"]) mSpeedFlags|=kATUISpeedFlags_Turbo;
		if([preferences boolForKey:@"Altirra.Mac.SlowMotion"]) mSpeedFlags|=kATUISpeedFlags_Slow;
	}
	void UpdateConsoleButtons(uint8 changed) {
		const uint8 buttons=mKeyboardConsoleButtons|mJoystickConsoleButtons;
		for(uint8 mask:{1,2,4}) if(changed&mask) mSim->GetGTIA().SetConsoleSwitch(mask,(buttons&mask)!=0);
		mRenderer->SetHeldButtonStatus(uint8(~mSim->GetGTIA().ReadConsoleSwitchInputs())&7);
	}
	void ReleaseMouseNow() {
		mWindow->ReleaseMouse();
		mMouseInput.SetCaptured(false);
		mMouseInput.ReleaseButtons();
		RefreshWindowCaption(true);
	}
	bool IsInputPresetAvailable(const ATInputMap& preset) const {
		if(!mSim || !mInitialized) return false;
		// Dialog navigation and rewind need their native frontends before their
		// bindings can be offered as working presets.
		for(uint32 i=0;i<preset.GetMappingCount();++i) {
			const uint32 trigger=preset.GetMapping(i).mCode&kATInputTrigger_Mask;
			if((trigger>=kATInputTrigger_UILeft && trigger<=kATInputTrigger_UIRightShift) || trigger==kATInputTrigger_Rewind || trigger==kATInputTrigger_RewindMenu) return false;
		}
		for(uint32 i=0;i<preset.GetControllerCount();++i) {
			const auto type=preset.GetController(i).mType;
			if(type!=kATInputControllerType_Console && type!=kATInputControllerType_InputState && ATInputIs5200ControllerType(type)!=mSim->GetInputManager()->Is5200Mode()) return false;
		}
		return true;
	}
	IATJoystickManager *BeginInputMapChange() {
		if(mJoystickSetup && mJoystickSetup->IsVisible()) return nullptr;
		auto *joysticks=mSim->GetJoystickManager();
		if(joysticks) joysticks->SetCaptureMode(true);
		return joysticks;
	}
	void EndInputMapChange(IATJoystickManager *joysticks) {
		if(joysticks) { joysticks->SetCaptureMode(false); if(!mDestroyRequested) joysticks->Poll(); }
	}
	void SaveJoystickSelections() {
		if(!mOptions.persistPreferences || mDestroyRequested) return;
		NSMutableArray *names=[NSMutableArray array];
		for(const auto& preset:mJoystickPresets) if(mSim->GetInputManager()->IsInputMapEnabled(preset)) {
			const auto text=VDTextWToU8(VDStringW(preset->GetName()));
			[names addObject:[NSString stringWithUTF8String:text.c_str()]];
		}
		[NSUserDefaults.standardUserDefaults setObject:names forKey:@"Altirra.Mac.JoystickPresets"];
		[NSUserDefaults.standardUserDefaults removeObjectForKey:@"Altirra.Mac.JoystickPreset"];
	}
	void InitializeJoystickInput() {
		auto& manager=*mSim->GetInputManager();
		mJoystickPresets.clear();
		for(uint32 i=0;i<manager.GetPresetInputMapCount();++i) {
			vdrefptr<ATInputMap> preset;
			if(!manager.GetPresetInputMapByIndex(i,~preset)) continue;
			bool joystick=false;
			for(uint32 j=0;j<preset->GetMappingCount();++j)
				if((preset->GetMapping(j).mInputCode&kATInputCode_ClassMask)==kATInputCode_JoyClass) { joystick=true; break; }
			if(!joystick) continue;
			for(uint32 j=0;j<manager.GetInputMapCount();++j) {
				vdrefptr<ATInputMap> existing;
				if(manager.GetInputMapByIndex(j,~existing) && !std::wcscmp(existing->GetName(),preset->GetName())) { preset=existing; break; }
			}
			mJoystickPresets.push_back(preset);
		}
		auto source=mOptions.createJoystickSource ? mOptions.createJoystickSource() : ATCreateMacJoystickSource();
		mpNativeJoystickSource=mOptions.createJoystickSource ? nullptr : source.get();
		std::unique_ptr<IATJoystickManager> joysticks(ATCreateJoystickManagerWithSource(std::move(source)));
		if(!joysticks->Init(mWindow->GetWindowHandle(),&manager)) throw MyError("Cannot initialize controller input.");
		NSUserDefaults *preferences=NSUserDefaults.standardUserDefaults;
		auto transforms=joysticks->GetTransforms();
		if(mOptions.persistPreferences) {
			if([preferences objectForKey:@"Altirra.Mac.Joystick.StickAnalogDeadZone"]) transforms.mStickAnalogDeadZone=(sint32)[preferences integerForKey:@"Altirra.Mac.Joystick.StickAnalogDeadZone"];
			if([preferences objectForKey:@"Altirra.Mac.Joystick.StickDigitalDeadZone"]) transforms.mStickDigitalDeadZone=(sint32)[preferences integerForKey:@"Altirra.Mac.Joystick.StickDigitalDeadZone"];
			if([preferences objectForKey:@"Altirra.Mac.Joystick.StickAnalogPower"]) transforms.mStickAnalogPower=[preferences floatForKey:@"Altirra.Mac.Joystick.StickAnalogPower"];
			if([preferences objectForKey:@"Altirra.Mac.Joystick.TriggerAnalogDeadZone"]) transforms.mTriggerAnalogDeadZone=(sint32)[preferences integerForKey:@"Altirra.Mac.Joystick.TriggerAnalogDeadZone"];
			if([preferences objectForKey:@"Altirra.Mac.Joystick.TriggerDigitalDeadZone"]) transforms.mTriggerDigitalDeadZone=(sint32)[preferences integerForKey:@"Altirra.Mac.Joystick.TriggerDigitalDeadZone"];
			if([preferences objectForKey:@"Altirra.Mac.Joystick.TriggerAnalogPower"]) transforms.mTriggerAnalogPower=[preferences floatForKey:@"Altirra.Mac.Joystick.TriggerAnalogPower"];
		}
		joysticks->SetTransforms(transforms);
		mSim->SetJoystickManager(joysticks.release());
		mJoystickSetup=ATCreateMacJoystickSetupUI();
		ATMacJoystickSetupHostServices host;
		host.mpRunMachineAction=[this](const vdfunction<void()>& action) {
			if(!mInitialized || mDestroying || mDestroyRequested) return;
			vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this); action();
		};
		host.mpTransformsAccepted=[this](const ATJoystickTransforms& value) {
			if(!mInitialized || mDestroying || mDestroyRequested || !mOptions.persistPreferences) return;
			vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
			NSUserDefaults *prefs=NSUserDefaults.standardUserDefaults;
			[prefs setInteger:value.mStickAnalogDeadZone forKey:@"Altirra.Mac.Joystick.StickAnalogDeadZone"];
			[prefs setInteger:value.mStickDigitalDeadZone forKey:@"Altirra.Mac.Joystick.StickDigitalDeadZone"];
			[prefs setFloat:value.mStickAnalogPower forKey:@"Altirra.Mac.Joystick.StickAnalogPower"];
			[prefs setInteger:value.mTriggerAnalogDeadZone forKey:@"Altirra.Mac.Joystick.TriggerAnalogDeadZone"];
			[prefs setInteger:value.mTriggerDigitalDeadZone forKey:@"Altirra.Mac.Joystick.TriggerDigitalDeadZone"];
			[prefs setFloat:value.mTriggerAnalogPower forKey:@"Altirra.Mac.Joystick.TriggerAnalogPower"];
		};
		mJoystickSetup->Attach(*mSim->GetJoystickManager(),manager,host);
		if(mOptions.persistPreferences) {
			std::vector<std::wstring> selections;
			NSArray *saved=[preferences arrayForKey:@"Altirra.Mac.JoystickPresets"];
			if(saved) for(id name in saved) {
				if([name isKindOfClass:NSString.class]) selections.emplace_back(VDTextU8ToW([(NSString *)name UTF8String],-1).c_str());
			}
			else {
				NSString *name=[preferences stringForKey:@"Altirra.Mac.JoystickPreset"];
				if(name.length) selections.emplace_back(VDTextU8ToW(name.UTF8String,-1).c_str());
			}
			for(const auto& name:selections) {
				for(const auto& preset:mJoystickPresets)
					if(!std::wcscmp(preset->GetName(),name.c_str()) && IsInputPresetAvailable(*preset)) { SetJoystickInputPresetEnabled(name.c_str(),true); break; }
			}
		}
	}
	void InitializeMouseInput() {
		auto& manager=*mSim->GetInputManager();
		manager.ResetToDefaults();
		mMouseInput.Attach(&manager);
		mMousePresets.clear(); mMousePreset=nullptr;
		for(uint32 i=0;i<manager.GetPresetInputMapCount();++i) {
			vdrefptr<ATInputMap> preset;
			if(!manager.GetPresetInputMapByIndex(i,~preset)) continue;
			bool mouse=false;
			for(uint32 j=0;j<preset->GetMappingCount();++j)
				if((preset->GetMapping(j).mInputCode&kATInputCode_ClassMask)==kATInputCode_MouseClass) { mouse=true; break; }
			if(!mouse) continue;
			for(uint32 j=0;j<manager.GetInputMapCount();++j) {
				vdrefptr<ATInputMap> existing;
				if(manager.GetInputMapByIndex(j,~existing) && !std::wcscmp(existing->GetName(),preset->GetName())) { preset=existing; break; }
			}
			mMousePresets.push_back(preset);
		}
		NSUserDefaults *preferences=NSUserDefaults.standardUserDefaults;
		mMouseInput.SetAutoCapture(!mOptions.persistPreferences || ![preferences objectForKey:@"Altirra.Mac.MouseAutoCapture"] || [preferences boolForKey:@"Altirra.Mac.MouseAutoCapture"]);
		if(mOptions.persistPreferences) {
			NSString *name=[preferences stringForKey:@"Altirra.Mac.MousePreset"];
			if(name.length) {
				const VDStringW wide=VDTextU8ToW(name.UTF8String,-1);
				for(const auto& preset:mMousePresets)
					if(!std::wcscmp(preset->GetName(),wide.c_str()) && IsInputPresetAvailable(*preset)) { SetMouseInputPreset(wide.c_str()); break; }
			}
		}
	}
	bool MapMouseToBeam(vdfloat2& point) const {
		if(!mView || !mDisplay || !mRenderer) return false;
		NSView *video=reinterpret_cast<NSView *>(mView);
		NSView *parent=reinterpret_cast<NSView *>(mWindow->GetClientViewHandle());
		const NSPoint local=[video convertPoint:NSMakePoint(point.x+NSMinX(parent.bounds)+0.5,point.y+NSMinY(parent.bounds)+0.5) fromView:parent];
		const NSRect bounds=video.bounds;
		if(bounds.size.width<=0 || bounds.size.height<=0 || !NSPointInRect(local,bounds)) return false;
		vdfloat2 normalized{float((local.x-NSMinX(bounds))/bounds.size.width),float((local.y-NSMinY(bounds))/bounds.size.height)};
		if(!video.isFlipped) normalized.y=1.0f-normalized.y;
		if(!VDMapVideoDisplayPointMac(mDisplay,normalized)) return false;
		const auto area=mSim->GetGTIA().GetFrameScanArea();
		if(area.empty()) return false;
		point={float(area.left)+normalized.x*area.width()-0.5f,float(area.top)+normalized.y*area.height()-0.5f};
		return true;
	}
	bool HandleMouseInput(const ATNativeInputEvent& event) {
		if((event.mModifiers&kATNativeInputCommand) && event.mType!=ATNativeInputType::PointerUp) return false;
		mMouseInput.SetCaptured(mWindow->IsMouseCaptured());
		ATMouseInputGeometry geometry;
		geometry.mPadArea=mRenderer->GetPadArea();
		geometry.mpMapToBeam=[this](vdfloat2& point) { return MapMouseToBeam(point); };
		const auto result=mMouseInput.HandleEvent(event,mSim->IsRunning(),geometry);
		if(result.mbRelease) ReleaseMouse();
		else if(result.mbCapture) CaptureMouse();
		return result.mbHandled;
	}
	struct PipeSerialBinding {
		PipeSerialBinding(IATDevice *adapter,IATDevice *port):mpAdapter(adapter),mpPort(port) {}
		vdrefptr<IATDevice> mpAdapter;
		vdrefptr<IATDevice> mpPort;
	};
	struct Operation {
		ATMacApplicationImpl& owner;
		explicit Operation(ATMacApplicationImpl& p):owner(p) { ++owner.mDepth; }
		~Operation() { if(!--owner.mDepth && owner.mDestroyRequested) owner.DestroyNow(); }
	};
	struct ConfigurationChangeOperation {
		ATMacApplicationImpl& owner;
		explicit ConfigurationChangeOperation(ATMacApplicationImpl& p):owner(p) { owner.mConfigurationChangeBusy=true; }
		~ConfigurationChangeOperation() { owner.mConfigurationChangeBusy=false; }
	};
	struct MediaLoadOperation {
		ATMacApplicationImpl& owner;
		explicit MediaLoadOperation(ATMacApplicationImpl& p):owner(p) { owner.mMediaLoadBusy=true; }
		~MediaLoadOperation() { owner.mMediaLoadBusy=false; }
	};
	struct QuickStateOperation {
		ATMacApplicationImpl& owner;
		explicit QuickStateOperation(ATMacApplicationImpl& p):owner(p) { owner.mQuickStateBusy=true; }
		~QuickStateOperation() { owner.mQuickStateBusy=false; }
	};
	bool ConfirmFirmwareHardwareChange() {
		if(!mOptions.allowFilePanels || mDestroyRequested) return false;
		NSAlert *question=[[[NSAlert alloc] init] autorelease];
		question.messageText=@"Change machine configuration?";
		question.informativeText=@"Changing the computer model restarts the emulator. Switching to or from Atari 5200 also unloads the current media and programs.";
		[question addButtonWithTitle:@"Change and restart"];
		[question addButtonWithTitle:@"Cancel"];
		const bool accepted=[question runModal]==NSAlertFirstButtonReturn;
		return accepted && !mDestroyRequested;
	}
	void ApplyHardwareModeForFirmware(ATHardwareMode mode) {
		const ATHardwareMode previousMode=mSim->GetHardwareMode();
		if(previousMode==mode) return;

		const bool switching5200=mode==kATHardwareMode_5200 || previousMode==kATHardwareMode_5200;
		if(switching5200) {
			mSim->UnloadAll();
			if(mode==kATHardwareMode_5200) {
				mSim->LoadCartridge5200Default();
				mSim->SetMemoryMode(kATMemoryMode_16K);
			}
		}

		mSim->SetHardwareMode(mode);
		// UnloadAll restores the console placeholder while the old mode is 5200.
		if(previousMode==kATHardwareMode_5200 && mode!=kATHardwareMode_5200)
			mSim->UnloadCartridge(0);
		switch(mSim->GetKernelMode()) {
			case kATKernelMode_Default:
				break;
			case kATKernelMode_XL:
				if(!kATHardwareModeTraits[mode].mbRunsXLOS) mSim->SetKernel(0);
				break;
			case kATKernelMode_5200:
				if(mode!=kATHardwareMode_5200) mSim->SetKernel(0);
				break;
			default:
				if(mode==kATHardwareMode_5200) mSim->SetKernel(0);
				break;
		}

		if(mode==kATHardwareMode_5200 && mSim->GetVideoStandard()!=kATVideoStandard_NTSC)
			mSim->SetVideoStandard(kATVideoStandard_NTSC);
	}
	void SaveFirmwarePreference(uint64 id,const char *key) {
		const VDStringW ref=mSim->GetFirmwareManager()->GetFirmwareRefString(id);
		const auto text=VDTextWToU8(ref);
		NSString *value=[NSString stringWithUTF8String:text.c_str()];
		if(value) [NSUserDefaults.standardUserDefaults setObject:value forKey:[NSString stringWithUTF8String:key]];
	}
	void RestoreFirmwarePreferences() {
		if(!mOptions.persistPreferences) return;
		NSUserDefaults *preferences=NSUserDefaults.standardUserDefaults;
		ATFirmwareManager& manager=*mSim->GetFirmwareManager();

		id kernelValue=[preferences objectForKey:@"Altirra.Mac.KernelFirmware"];
		if([kernelValue isKindOfClass:NSString.class]) {
			NSString *reference=(NSString *)kernelValue;
			uint64 kernelId=0;
			if(reference.length) {
				const VDStringW wide=VDTextU8ToW(reference.UTF8String,-1);
				kernelId=manager.GetFirmwareByRefString(wide.c_str(),[](ATFirmwareType type) { return ATIsKernelFirmwareType(type); });
			}
			if(!reference.length || kernelId) {
				ATFirmwareType type=kATFirmwareType_Unknown;
				if(kernelId) {
					ATFirmwareInfo info {};
					if(manager.GetFirmwareInfo(kernelId,info)) type=info.mType;
				}
				const ATHardwareMode targetMode=ATGetKernelFirmwareHardwareMode(mSim->GetHardwareMode(),type);
				if(targetMode!=mSim->GetHardwareMode()) ApplyHardwareModeForFirmware(targetMode);
				const ATMemoryMode targetMemory=ATGetKernelFirmwareMemoryMode(mSim->GetMemoryMode(),type);
				if(targetMemory!=mSim->GetMemoryMode()) mSim->SetMemoryMode(targetMemory);
				mSim->SetKernel(kernelId);
			}
		}

		id basicValue=[preferences objectForKey:@"Altirra.Mac.BasicFirmware"];
		if([basicValue isKindOfClass:NSString.class]) {
			NSString *reference=(NSString *)basicValue;
			uint64 basicId=0;
			if(reference.length) {
				const VDStringW wide=VDTextU8ToW(reference.UTF8String,-1);
				basicId=manager.GetFirmwareByRefString(wide.c_str(),[](ATFirmwareType type) { return type==kATFirmwareType_Basic; });
			}
			if(!reference.length || basicId) mSim->SetBasic(basicId);
		}
	}
	void OnFirmwareCatalogChanged() {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		ATFirmwareManager& manager=*mSim->GetFirmwareManager();
		bool badKernel=false,badBasic=false;
		const uint64 kernelId=mSim->GetKernelId();
		const uint64 basicId=mSim->GetBasicId();
		if(kernelId) {
			ATFirmwareInfo info {};
			badKernel=!manager.GetFirmwareInfo(kernelId,info) || !ATIsKernelFirmwareType(info.mType);
		}
		if(basicId) {
			ATFirmwareInfo info {};
			badBasic=!manager.GetFirmwareInfo(basicId,info) || info.mType!=kATFirmwareType_Basic;
		}

		if(badKernel) mSim->SetKernel(0);
		if(badBasic) mSim->SetBasic(0);
		if(mOptions.persistPreferences) {
			SaveFirmwarePreference(mSim->GetKernelId(),"Altirra.Mac.KernelFirmware");
			SaveFirmwarePreference(mSim->GetBasicId(),"Altirra.Mac.BasicFirmware");
		}
		const bool romsChanged=mSim->LoadROMs();
		if(badKernel || badBasic || romsChanged) Reset(true);
	}
	bool CanRequestConfigurationChange() const { return mInitialized && !mDestroying && !mDestroyRequested && !mMediaLoadBusy && !mQuickStateBusy && !mConfigurationChangeBusy; }
	bool ConfirmResetChange(const ATUIResetChangePolicy& policy,NSString *title) {
		if(!policy.mbShouldConfirm) return true;
		if(!mOptions.allowFilePanels || mDestroyRequested) return false;
		NSAlert *question=[[[NSAlert alloc] init] autorelease];
		question.messageText=title;
		question.informativeText=@"This will reset the emulated computer. Are you sure?";
		[question addButtonWithTitle:@"Reset and Change"]; [question addButtonWithTitle:@"Cancel"];
		return [question runModal]==NSAlertFirstButtonReturn && !mDestroyRequested;
	}
	bool ConfirmStorageDiscard(uint32 mask,ATStorageId replacement,bool boot,NSString *actionTitle=nil) {
		const VDStringW message=ATBuildStorageDiscardMessage(*mSim,nullptr,L"OK to discard?",false,mask,false,replacement);
		if(message.empty()) return true;
		if(!mOptions.allowFilePanels || mDestroyRequested) return false;
		NSAlert *question=[[[NSAlert alloc] init] autorelease];
		question.messageText=@"Unsaved Items";
		const VDStringA utf8=VDTextWToU8(message);
		question.informativeText=[NSString stringWithUTF8String:utf8.c_str()];
		[question addButtonWithTitle:actionTitle ? actionTitle : boot ? @"Discard and Boot" : @"Discard and Open"]; [question addButtonWithTitle:@"Cancel"];
		return [question runModal]==NSAlertFirstButtonReturn && !mDestroyRequested;
	}
	bool ConfirmQuickSnapshot() {
		if(!mSim->GetSnapshotStatus().mbPartialAccuracy) return true;
		if(!mOptions.allowFilePanels || mDestroyRequested) return false;
		NSAlert *question=[[[NSAlert alloc] init] autorelease];
		question.messageText=@"Unstable save state";
		question.informativeText=@"A disk I/O operation is in progress that may not save correctly. Capture save state anyway?";
		[question addButtonWithTitle:@"Capture State"]; [question addButtonWithTitle:@"Cancel"];
		return [question runModal]==NSAlertFirstButtonReturn;
	}
	void QueueCharacter(uint32 c,bool control,bool shift) {
		if(c=='\n' && mbLastCR) { mbLastCR=false; return; } mbLastCR=c=='\r';
		uint8 code;
		if(ATUIGetTextScanCode(c,control,code)) {
			if(control && shift) code|=0x40;
			mSim->GetPokey().PushKey(code,false,true,false,true);
		} else mRenderer->SetStatusMessage(L"This character is not available on the Atari keyboard.");
	}
	void StartTimer() {
		mLastTime=std::chrono::steady_clock::now(); mpTarget=[[ATApplicationTimer alloc] init]; mpTarget->owner=this;
		mpTimer=[[NSTimer timerWithTimeInterval:1.0/120 target:mpTarget selector:@selector(fire:) userInfo:nil repeats:YES] retain];
		[NSRunLoop.mainRunLoop addTimer:mpTimer forMode:NSRunLoopCommonModes];
	}
	void RemovePipeSerialBindings() {
		if(mPipeSerialBindings.empty()) return;
		if(!mSim || !mSim->GetDeviceManager()) { mPipeSerialBindings.clear(); return; }
		auto& manager=*mSim->GetDeviceManager();
		while(!mPipeSerialBindings.empty()) {
			const auto binding=mPipeSerialBindings.back(); mPipeSerialBindings.pop_back();
			if(binding.mpPort) {
				if(auto *parent=binding.mpPort->GetParent()) {
					if(auto *bus=parent->GetDeviceBus(binding.mpPort->GetParentBusIndex())) bus->RemoveChildDevice(binding.mpPort);
				}
				manager.RemoveDevice(binding.mpPort);
			}
			if(binding.mpAdapter) manager.RemoveDevice(binding.mpAdapter);
		}
	}
	void StopTimer() {
		if(mpTarget) mpTarget->owner=nullptr;
		[mpTimer invalidate]; [mpTimer release]; mpTimer=nil; [mpTarget release]; mpTarget=nil;
	}
	void DestroyNow() {
		if(mDestroying) return; mDestroying=true;
		StopTimer(); StopObservingApplicationActivity(); mWindow->owner=nullptr;
		mCaption=nullptr;
		if(mJoystickSetup) { mJoystickSetup->Detach(); mJoystickSetup=nullptr; }
		if(mInitialized) mSim->GetInputManager()->SetConsoleCallback(nullptr);
		mJoystickPresets.clear();
		mpNativeJoystickSource=nullptr;
		ReleaseMouse(); mMouseInput.Detach(); mMousePreset=nullptr; mMousePresets.clear();
		mQuickState.Clear();
		if(mDevices) { mDevices->Detach(); mDevices=nullptr; }
		if(mFirmwareCatalog) { mFirmwareCatalog->Detach(); mFirmwareCatalog=nullptr; }
		RemovePipeSerialBindings();
		if(mDebugger) { mDebugger->Detach(); mDebugger=nullptr; }
		if(mRenderer) mRenderer->RemoveIndicatorSafeHeightChangedHandler(&mSafeHeightChanged);
		if(mEnhancedText) { mEnhancedText->Detach(); mEnhancedText=nullptr; }
		if(mSim) mSim->GetGTIA().SetVideoOutput(nullptr);
		if(mDisplay) { mDisplay->Destroy(); mDisplay=nullptr; }
		if(mView) { VDDestroyDisplayViewMac(mView); mView=nullptr; }
		if(mSim) mSim->Shutdown(); mInitialized=false;
		mSockets.reset();
		if(mRenderer) { mRenderer->Destroy(); mRenderer=nullptr; }
		mWindow->Destroy(); mDestroyRequested=false; mTargetTick=0;
		mDestroying=false;
	}
	std::unique_ptr<ATSimulator> mSim;
	std::shared_ptr<SocketServices> mSockets;
	vdrefptr<ATApplicationWindow> mWindow=vdmakerefptr(new ATApplicationWindow);
	vdrefptr<ATUIRendererMac> mRenderer;
	vdrefptr<ATMacDebugger> mDebugger;
	vdrefptr<ATMacDevicesUI> mDevices;
	vdrefptr<ATMacFirmwareCatalog> mFirmwareCatalog;
	vdrefptr<ATMacEnhancedText> mEnhancedText;
	vdrefptr<IATUIWindowCaptionUpdater> mCaption;
	std::string mCaptionSource;
	bool mbCaptionShowFPS=false;
	float mCaptionFps=0,mCaptionCpu=0;
	uint32 mCaptionSampleFrame=0;
	uint64 mCaptionColdStart=0;
	std::clock_t mCaptionCpuTime=0;
	std::chrono::steady_clock::time_point mCaptionSampleTime;
	IVDVideoDisplay *mDisplay=nullptr; VDGUIHandle mView=nullptr;
	ATMacApplicationOptions mOptions;
	ATQuickState mQuickState;
	ATMouseInput mMouseInput;
	std::vector<vdrefptr<ATInputMap>> mMousePresets;
	vdrefptr<ATInputMap> mMousePreset;
	std::vector<vdrefptr<ATInputMap>> mJoystickPresets;
	vdrefptr<ATMacJoystickSetupUI> mJoystickSetup;
	IATJoystickSource *mpNativeJoystickSource=nullptr;
	uint8 mKeyboardConsoleButtons=0,mJoystickConsoleButtons=0;
	bool mbJoystickTurbo=false;
	float mSpeedModifier=0;
	ATFrameRateMode mFrameRateMode=kATFrameRateMode_Hardware;
	uint8 mSpeedFlags=0;
	ATSpeedTiming mSpeedTiming {};
	std::vector<PipeSerialBinding> mPipeSerialBindings;
	vdfunction<void()> mSafeHeightChanged,mClosed;
	unsigned mDepth=0; bool mInitialized=false,mDestroyRequested=false,mDestroying=false,mLayingOut=false,mbLastCR=false,mQuickStateBusy=false;
	double mTargetTick=0;
	std::chrono::steady_clock::time_point mLastTime;
	ATApplicationTimer *mpTarget=nil; NSTimer *mpTimer=nil;
	ATApplicationActivityObserver *mpActivityObserver=nil;
	bool mbApplicationActive=true,mbPauseWhenInactive=true;
	bool mMediaLoadBusy=false,mConfigurationChangeBusy=false;
	uint32 mResetFlags=kATUIResetFlag_Default;
	uint32 mBootUnloadStorageMask=kATBootUnloadDefaultMask;
	uint64 mActivityEpoch=0;
};
void ATApplicationWindow::OnSize() { if(owner) owner->Layout(); }
void ATApplicationWindow::OnDestroy() { if(owner) owner->WindowGone(); }
bool ATApplicationWindow::OnInput(const ATNativeInputEvent& event) { return owner && owner->HandleInput(event); }
void ATApplicationWindow::OnKillFocus() { if(owner) owner->ReleaseKeys(); }
void ATApplicationWindow::OnMouseCaptureLost() { if(owner) owner->ReleaseMouse(); }
@implementation ATApplicationActivityObserver
-(void)becameActive:(NSNotification *)notification {
	[self retain];
	if(owner) { vdrefptr<ATMacApplicationImpl> pin(owner); pin->ApplicationActivityChanged(true); }
	[self release];
}
-(void)resignedActive:(NSNotification *)notification {
	[self retain];
	if(owner) { vdrefptr<ATMacApplicationImpl> pin(owner); pin->ApplicationActivityChanged(false); }
	[self release];
}
@end
@implementation ATApplicationTimer
-(void)fire:(NSTimer *)timer { if(owner) { vdrefptr<ATMacApplicationImpl> pin(owner); pin->TimerFired(); } }
@end
vdrefptr<ATMacApplication> ATCreateMacApplication() { return vdmakerefptr(new ATMacApplicationImpl); }
