// Shared device tree and disk settings profile exchange.
#ifndef f_AT_SETTINGSDEVICES_H
#define f_AT_SETTINGSDEVICES_H
class ATSimulator;
class VDRegistryKey;
void ATSettingsExchangeDeviceTree(ATSimulator& simulator, bool write, VDRegistryKey& key);
#endif
