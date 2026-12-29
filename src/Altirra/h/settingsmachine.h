// Shared machine profile category exchanges.
#ifndef f_AT_SETTINGSMACHINE_H
#define f_AT_SETTINGSMACHINE_H
class ATSimulator;
class VDRegistryKey;
void ATSettingsExchangeMachineHardware(ATSimulator& simulator, bool write, VDRegistryKey& key);
void ATSettingsExchangeMachineFirmware(ATSimulator& simulator, bool write, VDRegistryKey& key);
void ATSettingsExchangeMachineStartupConfig(ATSimulator& simulator, bool write, VDRegistryKey& key);
#endif
