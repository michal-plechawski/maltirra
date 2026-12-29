// Shared input map profile exchange.
#ifndef f_AT_SETTINGSINPUTMAPS_H
#define f_AT_SETTINGSINPUTMAPS_H
class ATInputManager;
class VDRegistryKey;
void ATSettingsExchangeInputMapDefinitions(ATInputManager& input, bool write, VDRegistryKey& key);
#endif
