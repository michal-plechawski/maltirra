// Native AppKit firmware catalog and ROM settings editor.
#ifndef f_AT_FIRMWARECATALOG_MACOS_H
#define f_AT_FIRMWARECATALOG_MACOS_H
#include <vd2/system/function.h>
#include <vd2/system/refcount.h>
class ATFirmwareManager;
struct ATMacFirmwareCatalogHostServices {
	vdfunction<void(const vdfunction<void()>&)> mpRunMachineAction;
	vdfunction<bool()> mpCanChange;
	vdfunction<void()> mpConfigurationChanged;
	bool mbAllowFilePanels = true;
	bool mbPersistPreferences = true;
};
class ATMacFirmwareCatalog : public IVDRefCount {
public:
	virtual void Attach(ATFirmwareManager& manager, const ATMacFirmwareCatalogHostServices& host) = 0;
	virtual void Detach() = 0;
	virtual void Show() = 0;
	virtual void Hide() = 0;
	virtual bool IsVisible() const = 0;
	virtual void Refresh() = 0;
	// The chooser and file drop use this same owned-path editor action.
	virtual bool ImportFile(const wchar_t *path) = 0;
	virtual void ScanDirectory(const wchar_t *path) = 0;
	virtual bool IsBusy() const = 0;
	virtual void CancelWork() = 0;
	virtual void *GetWindowHandle() const = 0;
};
vdrefptr<ATMacFirmwareCatalog> ATCreateMacFirmwareCatalog();
#endif
