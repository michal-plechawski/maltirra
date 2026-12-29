// Shared simulator/debugger settings exchange.
#ifndef f_AT_SETTINGSDEBUGGING_H
#define f_AT_SETTINGSDEBUGGING_H
#include <vd2/system/function.h>
class ATSimulator;
class IATDebugger;
class VDRegistryKey;
void ATSettingsExchangeDebugging(ATSimulator& simulator, IATDebugger *debugger, bool write, VDRegistryKey& key, const vdfunction<void()>& syncCPUHistoryState);
#endif
