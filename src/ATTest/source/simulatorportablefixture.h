// Test-only observer at the presentation boundary. All emulated hardware, ROM
// loading, CPU execution, buses, clocks and services are the production machine.
// This observer is never used as the macOS application's renderer.
#ifndef f_ATTEST_SIMULATORPORTABLEFIXTURE_H
#define f_ATTEST_SIMULATORPORTABLEFIXTURE_H
#include <array>
#include <memory>
#include <string>
#include <vd2/system/registrymemory.h>
#include <at/ataudio/audiooutput.h>
#include <simulator.h>
#include <firmwaremanager.h>
#include <uistatus.h>

namespace ATSimulatorTest {
struct RegistryScope {
	IVDRegistryProvider *previous=VDGetRegistryProvider();
	VDStringA previousKey {VDRegistryAppKey::getDefaultKey()};
	VDRegistryProviderMemory provider;
	RegistryScope() { VDSetRegistryProvider(&provider); VDRegistryAppKey::setDefaultKey("SimulatorPortableTests"); }
	~RegistryScope() { VDRegistryAppKey::setDefaultKey(previousKey.c_str()); VDSetRegistryProvider(previous); }
};
class Presentation final : public vdrefcounted<IATUIRenderer> {
public:
	ATUIStatusModel status;
	uint32 frames=0;
	double cyclesPerSecond=0;
	bool visible=true,paused=false,scopeEnabled=false;
	std::array<ATAudioMonitor *,2> monitors {};
	std::array<bool,2> audioDisplays {};
	ATSlightSIDEmulator *sid=nullptr;
	ATUIAudioStatus audioStatus {};
	bool hasAudioStatus=false;
	sint64 tracingSize=-1;
	uint8 leds=0,heldButtons=0,pendingButtons=0;
	int pendingKey=-1;
	vdfunction<void()> onFrame;
	vdfunction<void(bool,ATAudioMonitor *)> onMonitor;

	bool IsVisible() const override { return visible; }
	void SetVisible(bool v) override { visible=v; }
	void SetCyclesPerSecond(double v) override { cyclesPerSecond=v; }
	void SetLedStatus(uint8 v) override { leds=v; }
	void SetHeldButtonStatus(uint8 v) override { heldButtons=v; }
	void SetPendingHoldMode(bool v) override { pendingHold=v; }
	void SetPendingHeldKey(int v) override { pendingKey=v; }
	void SetPendingHeldButtons(uint8 v) override { pendingButtons=v; }
	void ClearWatchedValue(int i) override { if(i>=0 && i<8) formats[i]=WatchFormat::None; }
	void SetWatchedValue(int i,uint32 v,WatchFormat f) override { if(i>=0 && i<8) { watches[i]=v; formats[i]=f; } }
	void SetTracingSize(sint64 v) override { tracingSize=v; }
	void SetAudioStatus(const ATUIAudioStatus *v) override { hasAudioStatus=v!=nullptr; if(v) audioStatus=*v; }
	void SetAudioMonitor(bool second,ATAudioMonitor *v) override { monitors[second]=v; if(onMonitor) onMonitor(second,v); }
	void SetAudioDisplayEnabled(bool second,bool v) override { audioDisplays[second]=v; }
	void SetAudioScopeEnabled(bool v) override { scopeEnabled=v; }
	void SetSlightSID(ATSlightSIDEmulator *v) override { sid=v; }
	vdrect32 GetPadArea() const override { return pad; }
	void SetPadInputEnabled(bool v) override { padEnabled=v; }
	void SetFpsIndicator(float v) override { fps=v; }
	void SetMessage(StatusPriority p,const wchar_t *v) override { status.SetMessage(p,v); }
	void ClearMessage(StatusPriority p) override { status.ClearMessage(p); }
	void SetHoverTip(int x,int y,const wchar_t *v) override { hoverPoint={x,y}; hover=v ? v : L""; }
	void SetPaused(bool v) override { paused=v; }
	void SetUIManager(ATUIManager *v) override { manager=v; }
	void Relayout(int w,int h) override { pad={0,0,w,h}; }
	void Update() override { ++frames; status.AdvanceFrame(); if(onFrame) onFrame(); }
	sint32 GetIndicatorSafeHeight() const override { return 0; }
	void AddIndicatorSafeHeightChangedHandler(const vdfunction<void()> *v) override { handlers.push_back(v); }
	void RemoveIndicatorSafeHeightChangedHandler(const vdfunction<void()> *v) override { std::erase(handlers,v); }
	void BeginCustomization() override { customizing=true; }
	void SetStatusFlags(uint32 v) override { status.SetStatusFlags(v); }
	void ResetStatusFlags(uint32 v,uint32 hold) override { status.ResetStatusFlags(v,hold); }
	void PulseStatusFlags(uint32 v) override { status.PulseStatusFlags(v); }
	void SetStatusCounter(uint32 i,uint32 v) override { status.SetStatusCounter(i,v); }
	void SetDiskLEDState(uint32 i,sint32 v) override { status.SetDiskLEDState(i,v); }
	void SetDiskMotorActivity(uint32 i,bool v) override { status.SetDiskMotorActivity(i,v); }
	void SetDiskErrorState(uint32 i,bool v) override { status.SetDiskErrorState(i,v); }
	void SetHActivity(bool v) override { status.SetHActivity(v); }
	void SetIDEActivity(bool v,uint32 lba) override { status.SetIDEActivity(v,lba); }
	void SetPCLinkActivity(bool v) override { status.SetPCLinkActivity(v); }
	void SetFlashWriteActivity() override { status.SetFlashWriteActivity(); }
	void SetCartridgeActivity(sint32 a,sint32 b) override { status.SetCartridgeActivity(a,b); }
	void SetCassetteIndicatorVisible(bool v) override { status.SetCassetteIndicatorVisible(v); }
	void SetCassettePosition(float p,float l,bool r,bool f) override { status.SetCassettePosition(p,l,r,f); }
	void SetRecordingPosition() override { status.SetRecordingPosition(); }
	void SetRecordingPositionPaused() override { status.SetRecordingPositionPaused(); }
	void SetRecordingPosition(float t,sint64 bytes,bool p) override { status.SetRecordingPosition(t,bytes,p); }
	void SetModemConnection(const char *v) override { status.SetModemConnection(v); }
	void SetStatusMessage(const wchar_t *v) override { status.SetStatusMessage(v); }
	uint32 AllocateErrorSourceId() override { return status.AllocateErrorSourceId(); }
	void ClearErrors(uint32 v) override { status.ClearErrors(v); }
	void ReportError(uint32 i,const wchar_t *v) override { status.ReportError(i,v); }
private:
	std::array<uint32,8> watches {};
	std::array<WatchFormat,8> formats {};
	std::vector<const vdfunction<void()> *> handlers;
	bool pendingHold=false,padEnabled=false,customizing=false;
	float fps=-1;
	vdrect32 pad {};
	vdpoint32 hoverPoint {};
	VDStringW hover;
	ATUIManager *manager=nullptr;
};
struct Machine {
	RegistryScope registry;
	vdrefptr<Presentation> ui=vdmakerefptr(new Presentation);
	std::unique_ptr<ATSimulator> sim=std::make_unique<ATSimulator>();
	vdfunction<void()> pump;
	Machine(vdfunction<IATDebugger *()> getDebugger=nullptr,vdfunction<void(ATSimulatorHostServices&)> configureHost=nullptr) {
		ATSimulatorHostServices host;
		host.mpCreateUIRenderer=[this]() -> vdrefptr<IATUIRenderer> { return ui; };
		host.mpGetDebugger=std::move(getDebugger);
		if(configureHost) configureHost(host);
		sim->Init(host);
	}
	~Machine() { sim->Shutdown(); }
	void Boot(bool pal=false) {
		// Match the application's required audio startup order; the real native
		// backend is initialized, with output muted for unattended test runs.
		sim->GetAudioOutput()->SetMute(true);
		sim->GetAudioOutput()->InitNativeAudio();
		sim->SetPowerOnDelay(0);
		sim->SetMemoryMode(kATMemoryMode_64K);
		sim->SetMemoryClearMode(kATMemoryClearMode_Zero);
		sim->SetHardwareMode(kATHardwareMode_800XL);
		sim->SetVideoStandard(pal ? kATVideoStandard_PAL : kATVideoStandard_NTSC);
		sim->SetKernel(kATFirmwareId_Kernel_LLEXL);
		sim->SetBasic(kATFirmwareId_Basic_ATBasic);
		sim->SetBASICEnabled(true);
		sim->SetFrameSkipEnabled(false);
		sim->LoadROMs(); sim->ColdReset(); sim->Resume();
	}
	bool Frames(uint32 count) {
		const uint32 target=ui->frames+count;
		for(uint32 step=0;step<count*40+100 && ui->frames<target;++step) {
			if(pump) pump();
			const auto result=sim->Advance(false);
			if(result==ATSimulator::kAdvanceResult_Stopped || (result==ATSimulator::kAdvanceResult_WaitingForFrame && !pump)) return false;
		}
		return ui->frames>=target;
	}
	std::string Screen() const {
		std::string screen;
		const uint16 base=uint16(sim->DebugReadByte(0x58)+256*sim->DebugReadByte(0x59));
		for(unsigned i=0;i<960;++i) {
			const uint8 c=sim->DebugReadByte(uint16(base+i))&0x7f;
			screen.push_back(char(c<64 ? c+32 : c<96 ? c-64 : c));
		}
		return screen;
	}
	bool Ready() const { return Screen().find("Ready")!=std::string::npos; }
	bool BootReady(bool pal=false) {
		Boot(pal);
		for(unsigned i=0;i<30 && !Ready();++i) if(!Frames(10)) return false;
		return Ready();
	}
};
}
#endif
