// Shared GTIA color profile exchange.
#ifndef f_AT_SETTINGSCOLOR_H
#define f_AT_SETTINGSCOLOR_H
class ATGTIAEmulator;
class VDRegistryKey;
void ATSettingsExchangeGTIAColors(ATGTIAEmulator& gtia, bool write, VDRegistryKey& key);
#endif
