#ifndef f_AT_APPLICATION_MACOS_H
#define f_AT_APPLICATION_MACOS_H
#include <simulator.h>
#include <uitypes.h>
#include <uirender_macos.h>
#include <debugger_macos.h>
#include <devices_macos.h>
#include <firmwarecatalog_macos.h>
#include <enhancedtext_macos.h>
#include <joysticksource.h>
#include <lightpensettings.h>
#include <keyboardoptions.h>
#include <keyboardaccelerators.h>
#include <vd2/system/vdstl.h>
#include <at/atnativeui/nativeinput.h>
#include <at/atnativeui/uinativewindow.h>
#include <string>
#include <vector>

class IVDVideoDisplay;

enum class ATMacMediaResult { Loaded,NeedsComputer,Needs5200,NeedsBasicDisabled,Cancelled };
struct ATMacApplicationOptions {
	bool visible=true,runTimer=true,persistPreferences=true,muted=false,allowFilePanels=true;
	// Embedding hosts can own activity/suspension instead of observing NSApplication.
	bool observeApplicationActivity=true;
	vdfunction<std::unique_ptr<IATJoystickSource>()> createJoystickSource;
	// Optional embedding/menu route; true means the host claimed the command.
	vdfunction<bool(const char *)> executeUICommand;
};
// Real native application controller. The NSTimer and deterministic Advance
// entry share the same production scheduler path. Destruction requested by UI
// notifications is deferred until the current machine operation completes.
class ATMacApplication : public IVDRefCount {
public:
	virtual void Create(const ATMacApplicationOptions& options={})=0;
	virtual void Destroy()=0;
	virtual ATUINativeWindow& GetWindow()=0;
	virtual ATSimulator& GetSimulator()=0;
	virtual ATUIRendererMac& GetRenderer()=0;
	// The application owns the display; the pointer is valid only while live.
	virtual IVDVideoDisplay *GetVideoDisplay() const=0;
	virtual ATDisplayFilterMode GetDisplayFilterMode() const=0;
	virtual void SetDisplayFilterMode(ATDisplayFilterMode mode)=0;
	virtual int GetDisplayFilterSharpness() const=0;
	virtual void SetDisplayFilterSharpness(int sharpness)=0;
	virtual ATDisplayStretchMode GetDisplayStretchMode() const=0;
	virtual void SetDisplayStretchMode(ATDisplayStretchMode mode)=0;
	virtual float GetDisplayZoom() const=0;
	virtual void SetDisplayZoom(float zoom)=0;
	virtual vdfloat2 GetDisplayPanOffset() const=0;
	virtual void SetDisplayPanOffset(const vdfloat2& pan)=0;
	virtual bool IsDisplayPanZoomToolActive() const=0;
	virtual void SetDisplayPanZoomToolActive(bool active)=0;
	virtual bool IsLightPenCalibrationActive() const=0;
	virtual void SetLightPenCalibrationActive(bool active)=0;
	virtual ATLightPenSettings GetLightPenSettings() const=0;
	virtual bool SetLightPenSettings(const ATLightPenSettings& settings)=0;
	// Requested state is distinct from AppKit's confirmed, asynchronous state.
	virtual bool IsFullscreen() const=0;
	virtual bool IsFullscreenActive() const=0;
	virtual bool IsFullscreenTransitioning() const=0;
	virtual bool SetFullscreen(bool enabled)=0;
	virtual ATMacDebugger& GetDebuggerUI()=0;
	virtual void ShowDebugger()=0;
	virtual ATMacDevicesUI& GetDevicesUI()=0;
	virtual void ShowDevices()=0;
	virtual ATMacFirmwareCatalog& GetFirmwareCatalogUI()=0;
	virtual ATMacEnhancedText& GetEnhancedTextUI()=0;
	virtual ATUIEnhancedTextMode GetEnhancedTextMode() const=0;
	virtual void SetEnhancedTextMode(ATUIEnhancedTextMode mode)=0;
	virtual void ShowFirmwareCatalog()=0;
	virtual std::string GetWindowCaptionTemplate() const=0;
	virtual bool SetWindowCaptionTemplate(const char *text,uint32 *errorPos=nullptr)=0;
	virtual bool IsPauseWhenInactiveEnabled() const=0;
	virtual void SetPauseWhenInactiveEnabled(bool enabled)=0;
	virtual bool IsWindowCaptionFPSShown() const=0;
	virtual void SetWindowCaptionFPSShown(bool enabled)=0;
	virtual float GetSpeedModifier() const=0;
	virtual void SetSpeedModifier(float modifier)=0;
	virtual ATFrameRateMode GetFrameRateMode() const=0;
	virtual void SetFrameRateMode(ATFrameRateMode mode)=0;
	virtual bool IsTurboEnabled() const=0;
	virtual void SetTurboEnabled(bool enabled)=0;
	virtual void SetTurboPulse(bool enabled)=0;
	virtual bool IsSlowMotionEnabled() const=0;
	virtual void SetSlowMotionEnabled(bool enabled)=0;
	virtual void Advance(double seconds)=0;
	virtual ATUIKeyboardOptions GetKeyboardOptions() const=0;
	virtual bool SetKeyboardOptions(const ATUIKeyboardOptions& options)=0;
	virtual void GetCustomKeyboardMap(vdfastvector<uint32>& mappings) const=0;
	virtual bool SetCustomKeyboardMap(const uint32 *mappings,size_t count)=0;
	virtual bool CopyKeyboardLayoutToCustom()=0;
	virtual ATKeyboardAccelerators GetKeyboardAccelerators() const=0;
	virtual bool SetKeyboardAccelerators(const ATKeyboardAccelerators& accelerators)=0;
	virtual bool HandleInput(const ATNativeInputEvent& event)=0;
	virtual void TypeText(const std::u32string& text)=0;
	virtual void Pause(bool pause)=0;
	virtual void Reset(bool cold)=0;
	virtual void ResetComputerOnly()=0;
	virtual uint32 GetResetFlags() const=0;
	virtual void SetResetFlags(uint32 flags)=0;
	virtual bool RequestBASIC(bool enabled)=0;
	virtual bool RequestVideoStandard(ATVideoStandard standard)=0;
	virtual ATMacMediaResult AttachCartridge(const wchar_t *path,bool secondary=false,bool adjustConfiguration=false)=0;
	virtual bool DetachCartridge(bool secondary=false)=0;
	virtual uint32 GetBootUnloadStorageMask() const=0;
	virtual void SetBootUnloadStorageMask(uint32 mask)=0;
	// These choices take effect on subsequent program loads/cold resets.
	virtual ATHLEProgramLoadMode GetProgramLoadMode() const=0;
	virtual void SetProgramLoadMode(ATHLEProgramLoadMode mode)=0;
	virtual bool IsProgramLaunchDelayRandomized() const=0;
	virtual void SetProgramLaunchDelayRandomized(bool enabled)=0;
	virtual bool ApplyBootSeedText(const wchar_t *text)=0;
	virtual int GetPowerOnDelay() const=0;
	// Tenths of a second; negative values use attached devices' startup delays.
	// This choice takes effect on the next cold reset.
	virtual void SetPowerOnDelay(int tenthsOfSeconds)=0;
	// Explicit programmatic changes cold-reset without a UI confirmation.
	// User commands and controls use Request* and the configured reset policy.
	virtual void SetVideoStandard(ATVideoStandard standard)=0;
	virtual void SetBASIC(bool enabled)=0;
	virtual bool SelectKernelFirmware(uint64 id)=0;
	virtual bool SelectBASICFirmware(uint64 id)=0;
	virtual void SetBrowserEnabled(bool enabled)=0;
	virtual bool IsBrowserEnabled() const=0;
	virtual void AddCustomDevice(const wchar_t *path,bool hotReload=false,bool allowUICommands=false)=0;
	virtual void RemoveCustomDevices()=0;
	virtual uint32 GetCustomDeviceCount() const=0;
	virtual void AddPipeSerialDevice(const wchar_t *name,uint32 baudRate)=0;
	virtual void RemovePipeSerialDevices()=0;
	virtual uint32 GetPipeSerialDeviceCount() const=0;
	virtual bool AreFilePanelsAllowed() const=0;
	virtual ATMacMediaResult OpenFile(const wchar_t *path,bool adjustConfiguration=false,bool boot=true)=0;
	virtual void SaveSnapshot(const wchar_t *path)=0;
	virtual bool HasQuickState() const=0;
	virtual bool QuickSaveState()=0;
	virtual bool QuickLoadState()=0;
	virtual std::vector<std::wstring> GetMouseInputPresets() const=0;
	virtual std::wstring GetMouseInputPreset() const=0;
	virtual void SetMouseInputPreset(const wchar_t *name)=0;
	virtual bool CaptureMouse()=0;
	virtual void ReleaseMouse()=0;
	virtual bool IsMouseCaptured() const=0;
	virtual bool IsMouseAutoCapture() const=0;
	virtual void SetMouseAutoCapture(bool enabled)=0;
	virtual std::vector<std::wstring> GetJoystickInputPresets() const=0;
	virtual std::wstring GetJoystickInputPreset() const=0;
	virtual void SetJoystickInputPreset(const wchar_t *name)=0;
	virtual std::vector<std::wstring> GetEnabledJoystickInputPresets() const=0;
	virtual bool IsJoystickInputPresetEnabled(const wchar_t *name) const=0;
	virtual void SetJoystickInputPresetEnabled(const wchar_t *name,bool enabled)=0;
	virtual void RescanJoysticks()=0;
	virtual void ShowJoystickSetup()=0;
	virtual std::wstring GetJoystickInputStatus() const=0;
	virtual void ShowAudio(bool visible)=0;
	virtual void SetOnClosed(vdfunction<void()> callback)=0;
};
vdrefptr<ATMacApplication> ATCreateMacApplication();
#endif
