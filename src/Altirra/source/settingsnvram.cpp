// Shared machine binding for profile-specific and legacy global device NVRAM.
#include "settings.h"
#include "devicemanager.h"

void ATSettingsExchangeDeviceNVRAM(ATDeviceManager& devices, bool write,
	uint32 profileId, ATSettingsCategory category, VDRegistryKey& profileKey) {
	if (!(category & kATSettingsCategory_NVRAM))
		return;

	if (profileId) {
		VDRegistryKey key(profileKey, "Nonvolatile RAM", write);
		if (write) devices.SaveSettings(key); else devices.LoadSettings(key);
	} else {
		VDRegistryAppKey key("Nonvolatile RAM", write);
		if (write) devices.SaveSettings(key); else devices.LoadSettings(key);
	}
}
