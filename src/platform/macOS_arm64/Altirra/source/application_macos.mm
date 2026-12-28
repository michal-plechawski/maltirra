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
#include <keyboardmap.h>
#include <inputmanager.h>
#include <inputmap.h>
#include <mouseinput.h>
#include <firmwaremanager.h>
#include <disk.h>
#include <mediamanager.h>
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
#include <memory>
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
class ATMacApplicationImpl final : public vdrefcounted<ATMacApplication> {
public:
	~ATMacApplicationImpl() override { DestroyNow(); }
	ATUINativeWindow& GetWindow() override { return *mWindow; }
	ATSimulator& GetSimulator() override { return *mSim; }
	ATUIRendererMac& GetRenderer() override { return *mRenderer; }
	ATMacDebugger& GetDebuggerUI() override { return *mDebugger; }
	ATMacDevicesUI& GetDevicesUI() override { return *mDevices; }
	void ShowDevices() override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this); mDevices->Show();
	}
	void ShowDebugger() override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this); mDebugger->Break();
	}
	void SetOnClosed(vdfunction<void()> fn) override { mClosed=std::move(fn); }
	void Create(const ATMacApplicationOptions& options) override {
		vdrefptr<ATMacApplicationImpl> pin(this); if(mInitialized) throw MyError("The application is already running.");
		mOptions=options; mDestroyRequested=false; mbLastCR=false;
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
			mSim->GetAudioOutput()->SetMute(options.muted); mSim->GetAudioOutput()->InitNativeAudio();
			mSim->GetGTIA().SetColorSettings(mSim->GetGTIA().GetDefaultColorSettings()); mSim->GetGTIA().SetVideoOutput(mDisplay);
			mSim->GetGTIA().SetArtifactingMode(ATArtifactMode::None);
			mSim->SetMemoryMode(kATMemoryMode_64K); mSim->SetMemoryClearMode(kATMemoryClearMode_Zero);
			mSim->SetHardwareMode(kATHardwareMode_800XL); mSim->SetPowerOnDelay(0); mSim->SetFrameSkipEnabled(false);
			mSim->SetKernel(kATFirmwareId_Kernel_LLEXL); mSim->SetBasic(kATFirmwareId_Basic_ATBasic);
			const bool basic=!options.persistPreferences || ![NSUserDefaults.standardUserDefaults objectForKey:@"Altirra.Mac.Basic"] || [NSUserDefaults.standardUserDefaults boolForKey:@"Altirra.Mac.Basic"];
			mSim->SetBASICEnabled(basic);
			mSim->SetVideoStandard(options.persistPreferences && [NSUserDefaults.standardUserDefaults boolForKey:@"Altirra.Mac.PAL"] ? kATVideoStandard_PAL : kATVideoStandard_NTSC);
			mSim->LoadROMs(); mSim->ColdReset(); mSim->Resume(); mTargetTick=double(mSim->GetScheduler()->GetTick64());
			InitializeMouseInput();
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
		mDebugger->Tick(); if(mDestroyRequested) return;
		if(mSim->IsRunning()) {
			mTargetTick+=std::min(seconds,0.2)*mSim->GetScheduler()->GetRate().asDouble();
			for(unsigned steps=0;steps<256 && double(mSim->GetScheduler()->GetTick64())<mTargetTick && !mDestroyRequested;++steps) {
				const auto result=mSim->Advance(false);
				if(result==ATSimulator::kAdvanceResult_WaitingForFrame) { mDisplay->Update(0); break; }
				if(result==ATSimulator::kAdvanceResult_Stopped) break;
			}
		} else mTargetTick=double(mSim->GetScheduler()->GetTick64());
		if(!mDestroyRequested) mDebugger->Tick();
		if(!mDestroyRequested && !mSim->IsRunning()) ReleaseMouse();
		if(!mDestroyRequested) { mDisplay->Update(0); mRenderer->Refresh(); }
	}
	bool HandleInput(const ATNativeInputEvent& e) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return false;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		if(e.mType==ATNativeInputType::KeyDown && IsMouseCaptured() && (e.mNativeKeyCode==kVK_Escape || e.mNativeKeyCode==kVK_RightOption)) { ReleaseMouse(); return true; }
		if(e.mType>=ATNativeInputType::PointerDown && e.mType<=ATNativeInputType::Scroll) return HandleMouseInput(e);
		if(e.mModifiers&kATNativeInputCommand) return false;
		if(e.mType==ATNativeInputType::Text) { QueueCharacter(e.mCodePoint,(e.mModifiers&kATNativeInputControl)!=0,(e.mModifiers&kATNativeInputShift)!=0); return true; }
		if(e.mType!=ATNativeInputType::KeyDown && e.mType!=ATNativeInputType::KeyUp) return false;
		const bool down=e.mType==ATNativeInputType::KeyDown;
		mSim->GetPokey().SetShiftKeyState((e.mModifiers&kATNativeInputShift)!=0,true);
		mSim->GetPokey().SetControlKeyState((e.mModifiers&kATNativeInputControl)!=0);
		uint8 console=0;
		if(e.mNativeKeyCode==kVK_F2) console=1;
		if(e.mNativeKeyCode==kVK_F3) console=2;
		if(e.mNativeKeyCode==kVK_F4) console=4;
		if(console) { mSim->GetGTIA().SetConsoleSwitch(console,down); mRenderer->SetHeldButtonStatus(uint8(~mSim->GetGTIA().ReadConsoleSwitchInputs())&7); return true; }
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
	void TypeText(const std::u32string& text) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		for(char32_t c:text) QueueCharacter(c,false,false);
	}
	void Pause(bool pause) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return; vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		if(pause) { ReleaseMouse(); mSim->Pause(); } else mSim->Resume(); mTargetTick=double(mSim->GetScheduler()->GetTick64()); mRenderer->Refresh();
	}
	void Reset(bool cold) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return; vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		if(cold) mSim->ColdReset(); else mSim->WarmReset(); mSim->Resume(); mTargetTick=double(mSim->GetScheduler()->GetTick64());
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
		if(!mInitialized || mDestroying || mDestroyRequested) return; vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		mSim->SetVideoStandard(standard); Reset(true);
		if(mOptions.persistPreferences) [NSUserDefaults.standardUserDefaults setBool:mSim->IsVideo50Hz() forKey:@"Altirra.Mac.PAL"];
	}
	void SetBASIC(bool enabled) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return; vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		mSim->SetBASICEnabled(enabled); Reset(true);
		if(mOptions.persistPreferences) [NSUserDefaults.standardUserDefaults setBool:enabled forKey:@"Altirra.Mac.Basic"];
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
	ATMacMediaResult OpenFile(const wchar_t *path,bool adjust,bool boot) override {
		if(!mInitialized || mDestroying || mDestroyRequested) throw MyError("The emulator is not running.");
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		ATMediaLoadContext load; load.mOriginalPath=path; load.mImageName=path; load.mWriteMode=kATMediaWriteMode_RO;
		const bool wasRunning=mSim->IsRunning();
		load.mbStopOnModeIncompatibility=true; load.mbStopOnMemoryConflictBasic=true;
		bool configurationChanged=false;
		for(unsigned attempt=0;attempt<3;++attempt) {
			load.mbModeIncompatible=load.mbModeComputerRequired=load.mbMode5200Required=load.mbMemoryConflictBasic=false;
			if(mSim->Load(load)) {
				const auto type=load.mpImage->GetImageType();
				if((boot || configurationChanged) && type!=kATImageType_SaveState && type!=kATImageType_SaveState2) mSim->ColdReset();
				if(boot || wasRunning) mSim->Resume(); else mSim->Pause();
				mTargetTick=double(mSim->GetScheduler()->GetTick64()); mWindow->SetCaption(path); mWindow->Focus();
				return ATMacMediaResult::Loaded;
			}
			if(!adjust) return load.mbMode5200Required ? ATMacMediaResult::Needs5200 : load.mbModeComputerRequired ? ATMacMediaResult::NeedsComputer : load.mbMemoryConflictBasic ? ATMacMediaResult::NeedsBasicDisabled : throw MyError("The media could not be loaded.");
			configurationChanged=true;
			if(load.mbMode5200Required) { mSim->SetHardwareMode(kATHardwareMode_5200); mSim->SetKernel(kATFirmwareId_5200_LLE); }
			else if(load.mbModeComputerRequired) { mSim->SetHardwareMode(kATHardwareMode_800XL); mSim->SetKernel(kATFirmwareId_Kernel_LLEXL); }
			else if(load.mbMemoryConflictBasic) mSim->SetBASICEnabled(false);
			else throw MyError("The media could not be loaded.");
		}
		throw MyError("The media configuration could not be resolved.");
	}
	void SaveSnapshot(const wchar_t *path) override { if(!mInitialized || mDestroying || mDestroyRequested) return; vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this); mSim->SaveState(path); }
	bool HasQuickState() const override {
		return mInitialized && !mDestroying && !mDestroyRequested && mQuickState.HasSnapshot();
	}
	bool QuickSaveState() override {
		if(!mInitialized || mDestroying || mDestroyRequested || mQuickStateBusy) return false;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this); QuickStateOperation busy(*this);
		if(!ConfirmQuickSnapshot() || mDestroyRequested) return false;
		mQuickState.Save(*mSim);
		return !mDestroyRequested;
	}
	bool QuickLoadState() override {
		if(!HasQuickState() || mQuickStateBusy) return false;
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
			if(IsMousePresetAvailable(*preset)) names.emplace_back(preset->GetName());
		return names;
	}
	std::wstring GetMouseInputPreset() const override {
		if(!mInitialized || mDestroying || mDestroyRequested || !mMousePreset || !IsMousePresetAvailable(*mMousePreset) || !mSim->GetInputManager()->IsInputMapEnabled(mMousePreset)) return {};
		return mMousePreset->GetName();
	}
	void SetMouseInputPreset(const wchar_t *name) override {
		if(!mInitialized || mDestroying || mDestroyRequested) return;
		vdrefptr<ATMacApplicationImpl> pin(this); Operation operation(*this);
		vdrefptr<ATInputMap> selected;
		if(name && *name) {
			for(const auto& preset:mMousePresets)
				if(!std::wcscmp(preset->GetName(),name) && IsMousePresetAvailable(*preset)) { selected=preset; break; }
			if(!selected) throw MyError("The selected mouse input preset is not available for this machine.");
		}
		ReleaseMouse();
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
		reinterpret_cast<NSWindow *>(mWindow->GetWindowHandle()).title=@"Altirra — Mouse captured (Escape to release)";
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
		for(uint8 mask:{1,2,4}) mSim->GetGTIA().SetConsoleSwitch(mask,false);
		mRenderer->SetHeldButtonStatus(0);
	}
	void TimerFired() {
		const auto now=std::chrono::steady_clock::now(); const double delta=std::chrono::duration<double>(now-mLastTime).count(); mLastTime=now;
		try { Advance(delta); }
		catch(const MyError& error) {
			if(mInitialized && mRenderer) { Pause(true); mRenderer->SetStatusMessage(VDTextU8ToW(error.c_str(),int(std::strlen(error.c_str()))).c_str()); mRenderer->Refresh(); }
		}
	}
private:
	void ReleaseMouseNow() {
		mWindow->ReleaseMouse();
		mMouseInput.SetCaptured(false);
		mMouseInput.ReleaseButtons();
		if(mWindow->IsValid()) reinterpret_cast<NSWindow *>(mWindow->GetWindowHandle()).title=@"Altirra";
	}
	bool IsMousePresetAvailable(const ATInputMap& preset) const {
		if(!mSim || !mInitialized) return false;
		for(uint32 i=0;i<preset.GetControllerCount();++i)
			if(ATInputIs5200ControllerType(preset.GetController(i).mType)!=mSim->GetInputManager()->Is5200Mode()) return false;
		return true;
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
					if(!std::wcscmp(preset->GetName(),wide.c_str()) && IsMousePresetAvailable(*preset)) { SetMouseInputPreset(wide.c_str()); break; }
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
	struct QuickStateOperation {
		ATMacApplicationImpl& owner;
		explicit QuickStateOperation(ATMacApplicationImpl& p):owner(p) { owner.mQuickStateBusy=true; }
		~QuickStateOperation() { owner.mQuickStateBusy=false; }
	};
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
		StopTimer(); mWindow->owner=nullptr;
		ReleaseMouse(); mMouseInput.Detach(); mMousePreset=nullptr; mMousePresets.clear();
		mQuickState.Clear();
		if(mDevices) { mDevices->Detach(); mDevices=nullptr; }
		RemovePipeSerialBindings();
		if(mDebugger) { mDebugger->Detach(); mDebugger=nullptr; }
		if(mRenderer) mRenderer->RemoveIndicatorSafeHeightChangedHandler(&mSafeHeightChanged);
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
	IVDVideoDisplay *mDisplay=nullptr; VDGUIHandle mView=nullptr;
	ATMacApplicationOptions mOptions;
	ATQuickState mQuickState;
	ATMouseInput mMouseInput;
	std::vector<vdrefptr<ATInputMap>> mMousePresets;
	vdrefptr<ATInputMap> mMousePreset;
	std::vector<PipeSerialBinding> mPipeSerialBindings;
	vdfunction<void()> mSafeHeightChanged,mClosed;
	unsigned mDepth=0; bool mInitialized=false,mDestroyRequested=false,mDestroying=false,mLayingOut=false,mbLastCR=false,mQuickStateBusy=false;
	double mTargetTick=0;
	std::chrono::steady_clock::time_point mLastTime;
	ATApplicationTimer *mpTarget=nil; NSTimer *mpTimer=nil;
};
void ATApplicationWindow::OnSize() { if(owner) owner->Layout(); }
void ATApplicationWindow::OnDestroy() { if(owner) owner->WindowGone(); }
bool ATApplicationWindow::OnInput(const ATNativeInputEvent& event) { return owner && owner->HandleInput(event); }
void ATApplicationWindow::OnKillFocus() { if(owner) owner->ReleaseKeys(); }
void ATApplicationWindow::OnMouseCaptureLost() { if(owner) owner->ReleaseMouse(); }
@implementation ATApplicationTimer
-(void)fire:(NSTimer *)timer { if(owner) { vdrefptr<ATMacApplicationImpl> pin(owner); pin->TimerFired(); } }
@end
vdrefptr<ATMacApplication> ATCreateMacApplication() { return vdmakerefptr(new ATMacApplicationImpl); }
