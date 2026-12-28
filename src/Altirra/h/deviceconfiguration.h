// Portable operations for editing and persisting a device tree.
#ifndef f_AT_DEVICECONFIGURATION_H
#define f_AT_DEVICECONFIGURATION_H
#include <vd2/system/refcount.h>
#include <vd2/system/VDString.h>
class ATDeviceManager;
class IATDevice;
class ATPropertySet;

class ATDeviceConfiguration {
public:
	explicit ATDeviceConfiguration(ATDeviceManager& manager) : mManager(manager) {}
	vdrefptr<IATDevice> Add(const char *tag, const ATPropertySet& properties, IATDevice *parent = nullptr, uint32 busIndex = 0);
	void Update(IATDevice& device, const ATPropertySet& properties);
	void Remove(IATDevice& device);
	VDStringW Export() const;
	// Validate the full document before replacing anything. An exception while
	// constructing the new tree restores the previous tree and is propagated.
	void Import(const wchar_t *document, bool replace = true);
private:
	ATDeviceManager& mManager;
};
#endif
