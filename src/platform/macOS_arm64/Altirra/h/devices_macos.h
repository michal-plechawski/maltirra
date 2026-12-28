#ifndef f_AT_DEVICES_MACOS_H
#define f_AT_DEVICES_MACOS_H
#include <vd2/system/function.h>
#include <vd2/system/refcount.h>
class ATDeviceManager;
class IATDevice;
class ATPropertySet;
struct ATMacDevicesHostServices {
	vdfunction<void(const vdfunction<void()>&)> mpRunMachineAction;
	vdfunction<void(bool)> mpConfigurationChanged;
	bool mbAllowFilePanels = true;
};
class ATMacDevicesUI : public IVDRefCount {
public:
	virtual void Attach(ATDeviceManager& manager, const ATMacDevicesHostServices& host) = 0;
	virtual void Detach() = 0;
	virtual void Show() = 0;
	virtual void Hide() = 0;
	virtual bool IsVisible() const = 0;
	virtual void Refresh() = 0;
	virtual vdrefptr<IATDevice> AddDevice(const char *tag, const ATPropertySet& properties, IATDevice *parent = nullptr, uint32 busIndex = 0) = 0;
	virtual void RemoveDevice(IATDevice& device) = 0;
	virtual void SaveConfiguration(const wchar_t *path) = 0;
	virtual void LoadConfiguration(const wchar_t *path) = 0;
};
vdrefptr<ATMacDevicesUI> ATCreateMacDevicesUI();
void ATRegisterMacDeviceConfigurers(ATDeviceManager& manager);
#endif
