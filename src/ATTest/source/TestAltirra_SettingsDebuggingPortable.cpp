// Real simulator/debugger settings exchange tests for the shared debugging category.
#include <settingsdebugging.h>
#include <debugger.h>
#include <simulator.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registry.h>
#include "debuggerportablefixture.h"

bool ATTestAltirraSettingsDebuggingSavedFields(ATPortableTestContext& context) {
	ATDebuggerTest::Fixture fixture;
	ATSimulator& sim=fixture.Sim();
	IATDebugger& debugger=fixture.Debugger();
	VDRegistryKey key("SettingsDebuggingSavedFields",false,true);
	sim.SetRandomFillEXEEnabled(true);
	sim.GetCPU().SetHistoryEnabled(true);
	sim.GetCPU().SetPathfindingEnabled(true);
	sim.GetCPU().SetStopOnBRK(true);
	sim.SetROMAutoReloadEnabled(true);
	sim.SetAutoLoadKernelSymbolsEnabled(true);
	debugger.SetBreakOnEXERunAddrEnabled(true);
	debugger.SetSymbolLoadMode(false,ATDebuggerSymbolLoadMode::Disabled);
	debugger.SetSymbolLoadMode(true,ATDebuggerSymbolLoadMode::Deferred);
	debugger.SetScriptAutoLoadMode(ATDebuggerScriptAutoLoadMode::Enabled);
	debugger.SetAutoLoadSystemSymbols(true);
	debugger.SetDebugLinkEnabled(true);
	uint32 syncCalls=0;
	ATSettingsExchangeDebugging(sim,&debugger,true,key,[&] { ++syncCalls; });
	AT_PORTABLE_TEST_ASSERT(context,syncCalls==0);
	AT_PORTABLE_TEST_ASSERT(context,key.getBool("Memory: Randomize on EXE load",false));
	AT_PORTABLE_TEST_ASSERT(context,key.getBool("CPU: History enabled",false) && key.getBool("CPU: Pathfinding enabled",false) && key.getBool("CPU: Stop on BRK",false));
	AT_PORTABLE_TEST_ASSERT(context,key.getBool("Debugger: Auto-reload firmware",false) && key.getBool("Debugger: Auto-load OS ROM symbols",false));
	AT_PORTABLE_TEST_ASSERT(context,key.getBool("Debugger: Break on EXE run address",false));
	AT_PORTABLE_TEST_ASSERT(context,key.getBool("Debugger: Auto-load system symbols",false) && key.getBool("Debugger: Debug link enabled",false));
	VDStringA pre,post,script;
	AT_PORTABLE_TEST_ASSERT(context,key.getString("Debugger: Pre-start symbol load mode",pre) && pre=="disabled");
	AT_PORTABLE_TEST_ASSERT(context,key.getString("Debugger: Post-start symbol load mode",post) && post=="deferred");
	AT_PORTABLE_TEST_ASSERT(context,key.getString("Debugger: Script auto-load mode",script) && script=="enabled");
	return true;
}

bool ATTestAltirraSettingsDebuggingRoundTripAndSyncOrder(ATPortableTestContext& context) {
	ATDebuggerTest::Fixture fixture;
	ATSimulator& sim=fixture.Sim();
	IATDebugger& debugger=fixture.Debugger();
	VDRegistryKey key("SettingsDebuggingRoundTrip",false,true);
	sim.SetRandomFillEXEEnabled(true); sim.GetCPU().SetHistoryEnabled(true); sim.GetCPU().SetPathfindingEnabled(true); sim.GetCPU().SetStopOnBRK(true);
	sim.SetROMAutoReloadEnabled(true); sim.SetAutoLoadKernelSymbolsEnabled(true);
	debugger.SetBreakOnEXERunAddrEnabled(true);
	debugger.SetSymbolLoadMode(false,ATDebuggerSymbolLoadMode::Disabled);
	debugger.SetSymbolLoadMode(true,ATDebuggerSymbolLoadMode::Deferred);
	debugger.SetScriptAutoLoadMode(ATDebuggerScriptAutoLoadMode::Enabled);
	debugger.SetAutoLoadSystemSymbols(true); debugger.SetDebugLinkEnabled(true);
	ATSettingsExchangeDebugging(sim,&debugger,true,key,{});
	sim.SetRandomFillEXEEnabled(false); sim.GetCPU().SetHistoryEnabled(false); sim.GetCPU().SetPathfindingEnabled(false); sim.GetCPU().SetStopOnBRK(false);
	sim.SetROMAutoReloadEnabled(false); sim.SetAutoLoadKernelSymbolsEnabled(false);
	debugger.SetBreakOnEXERunAddrEnabled(false);
	debugger.SetSymbolLoadMode(false,ATDebuggerSymbolLoadMode::Enabled);
	debugger.SetSymbolLoadMode(true,ATDebuggerSymbolLoadMode::Disabled);
	debugger.SetScriptAutoLoadMode(ATDebuggerScriptAutoLoadMode::Disabled);
	debugger.SetAutoLoadSystemSymbols(false); debugger.SetDebugLinkEnabled(false);
	bool syncSawCoreSettings=false;
	uint32 syncCalls=0;
	ATSettingsExchangeDebugging(sim,&debugger,false,key,[&] {
		++syncCalls;
		syncSawCoreSettings=sim.IsRandomFillEXEEnabled() && sim.GetCPU().IsHistoryEnabled() && sim.GetCPU().IsPathfindingEnabled() && sim.GetCPU().GetStopOnBRK() && sim.IsROMAutoReloadEnabled() && sim.IsAutoLoadKernelSymbolsEnabled();
		// Debugger settings are applied after the original CPU-history synchronization point.
		syncSawCoreSettings=syncSawCoreSettings && !debugger.IsBreakOnEXERunAddrEnabled();
	});
	AT_PORTABLE_TEST_ASSERT(context,syncCalls==1 && syncSawCoreSettings);
	AT_PORTABLE_TEST_ASSERT(context,sim.IsRandomFillEXEEnabled() && sim.GetCPU().IsHistoryEnabled() && sim.GetCPU().IsPathfindingEnabled() && sim.GetCPU().GetStopOnBRK());
	AT_PORTABLE_TEST_ASSERT(context,sim.IsROMAutoReloadEnabled() && sim.IsAutoLoadKernelSymbolsEnabled());
	AT_PORTABLE_TEST_ASSERT(context,debugger.IsBreakOnEXERunAddrEnabled() && debugger.GetSymbolLoadMode(false)==ATDebuggerSymbolLoadMode::Disabled && debugger.GetSymbolLoadMode(true)==ATDebuggerSymbolLoadMode::Deferred);
	AT_PORTABLE_TEST_ASSERT(context,debugger.GetScriptAutoLoadMode()==ATDebuggerScriptAutoLoadMode::Enabled && debugger.IsAutoLoadSystemSymbolsEnabled() && debugger.GetDebugLinkEnabled());
	return true;
}

bool ATTestAltirraSettingsDebuggingMissingAndInvalidDefaults(ATPortableTestContext& context) {
	ATDebuggerTest::Fixture fixture;
	ATSimulator& sim=fixture.Sim();
	IATDebugger& debugger=fixture.Debugger();
	VDRegistryKey key("SettingsDebuggingInvalidEnums",false,true);
	sim.SetRandomFillEXEEnabled(true); sim.GetCPU().SetHistoryEnabled(true); sim.GetCPU().SetPathfindingEnabled(false); sim.GetCPU().SetStopOnBRK(true);
	sim.SetROMAutoReloadEnabled(true); sim.SetAutoLoadKernelSymbolsEnabled(false);
	debugger.SetBreakOnEXERunAddrEnabled(true);
	debugger.SetSymbolLoadMode(false,ATDebuggerSymbolLoadMode::Disabled);
	debugger.SetSymbolLoadMode(true,ATDebuggerSymbolLoadMode::Disabled);
	debugger.SetScriptAutoLoadMode(ATDebuggerScriptAutoLoadMode::Disabled);
	debugger.SetAutoLoadSystemSymbols(false); debugger.SetDebugLinkEnabled(true);
	key.setString("Debugger: Pre-start symbol load mode","not-a-mode");
	key.setString("Debugger: Post-start symbol load mode","invalid");
	key.setString("Debugger: Script auto-load mode","invalid");
	uint32 syncCalls=0;
	ATSettingsExchangeDebugging(sim,&debugger,false,key,[&] { ++syncCalls; });
	AT_PORTABLE_TEST_ASSERT(context,syncCalls==1);
	AT_PORTABLE_TEST_ASSERT(context,sim.IsRandomFillEXEEnabled() && sim.GetCPU().IsHistoryEnabled() && !sim.GetCPU().IsPathfindingEnabled() && sim.GetCPU().GetStopOnBRK());
	AT_PORTABLE_TEST_ASSERT(context,sim.IsROMAutoReloadEnabled() && !sim.IsAutoLoadKernelSymbolsEnabled());
	AT_PORTABLE_TEST_ASSERT(context,debugger.IsBreakOnEXERunAddrEnabled() && debugger.GetSymbolLoadMode(false)==ATDebuggerSymbolLoadMode::Deferred && debugger.GetSymbolLoadMode(true)==ATDebuggerSymbolLoadMode::Enabled);
	AT_PORTABLE_TEST_ASSERT(context,debugger.GetScriptAutoLoadMode()==ATDebuggerScriptAutoLoadMode::AskToLoad && !debugger.IsAutoLoadSystemSymbolsEnabled() && !debugger.GetDebugLinkEnabled());
	return true;
}

bool ATTestAltirraSettingsDebuggingNoDebuggerReadAndWrite(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	ATSimulator& sim=*machine.sim;
	VDRegistryKey key("SettingsDebuggingNoDebugger",false,true);
	key.setBool("Debugger: Break on EXE run address",true);
	key.setString("Debugger: Pre-start symbol load mode","enabled");
	key.setString("Debugger: Post-start symbol load mode","disabled");
	key.setString("Debugger: Script auto-load mode","enabled");
	key.setBool("Debugger: Auto-load system symbols",true);
	key.setBool("Debugger: Debug link enabled",true);
	sim.SetRandomFillEXEEnabled(true); sim.GetCPU().SetHistoryEnabled(true); sim.GetCPU().SetPathfindingEnabled(true); sim.GetCPU().SetStopOnBRK(true);
	sim.SetROMAutoReloadEnabled(true); sim.SetAutoLoadKernelSymbolsEnabled(true);
	uint32 syncCalls=0;
	ATSettingsExchangeDebugging(sim,nullptr,true,key,[&] { ++syncCalls; });
	AT_PORTABLE_TEST_ASSERT(context,syncCalls==0);
	AT_PORTABLE_TEST_ASSERT(context,key.getBool("Debugger: Break on EXE run address",false) && key.getBool("Debugger: Auto-load system symbols",false) && key.getBool("Debugger: Debug link enabled",false));
	VDStringA pre,post,script;
	AT_PORTABLE_TEST_ASSERT(context,key.getString("Debugger: Pre-start symbol load mode",pre) && pre=="enabled");
	AT_PORTABLE_TEST_ASSERT(context,key.getString("Debugger: Post-start symbol load mode",post) && post=="disabled");
	AT_PORTABLE_TEST_ASSERT(context,key.getString("Debugger: Script auto-load mode",script) && script=="enabled");
	sim.SetRandomFillEXEEnabled(false); sim.GetCPU().SetHistoryEnabled(false); sim.GetCPU().SetPathfindingEnabled(false); sim.GetCPU().SetStopOnBRK(false);
	sim.SetROMAutoReloadEnabled(false); sim.SetAutoLoadKernelSymbolsEnabled(false);
	ATSettingsExchangeDebugging(sim,nullptr,false,key,[&] { ++syncCalls; });
	AT_PORTABLE_TEST_ASSERT(context,syncCalls==1 && sim.IsRandomFillEXEEnabled() && sim.GetCPU().IsHistoryEnabled() && sim.GetCPU().IsPathfindingEnabled() && sim.GetCPU().GetStopOnBRK());
	AT_PORTABLE_TEST_ASSERT(context,sim.IsROMAutoReloadEnabled() && sim.IsAutoLoadKernelSymbolsEnabled());
	return true;
}

bool ATTestAltirraSettingsDebuggingNoImplicitReset(ATPortableTestContext& context) {
	ATDebuggerTest::Fixture fixture;
	ATSimulator& sim=fixture.Sim();
	IATDebugger& debugger=fixture.Debugger();
	VDRegistryKey key("SettingsDebuggingNoReset",false,true);
	const uint64 coldStartId=sim.GetColdStartId();
	const uint64 tick=sim.GetScheduler()->GetTick64();
	ATSettingsExchangeDebugging(sim,&debugger,true,key,{});
	ATSettingsExchangeDebugging(sim,&debugger,false,key,[] {});
	AT_PORTABLE_TEST_ASSERT(context,sim.GetColdStartId()==coldStartId && sim.GetScheduler()->GetTick64()==tick);
	AT_PORTABLE_TEST_ASSERT(context,sim.IsPowered() && !sim.IsRunning());
	return true;
}

bool ATTestAltirraSettingsDebuggingHistorySyncBothDirections(ATPortableTestContext& context) {
	ATDebuggerTest::Fixture fixture;
	ATSimulator& sim=fixture.Sim();
	IATDebugger& debugger=fixture.Debugger();
	VDRegistryKey key("SettingsDebuggingHistorySync",false,true);
	uint32 syncCalls=0;
	bool syncSawExpected=false;
	key.setBool("CPU: History enabled",false);
	ATSettingsExchangeDebugging(sim,&debugger,false,key,[&] { ++syncCalls; syncSawExpected=!sim.GetCPU().IsHistoryEnabled(); });
	AT_PORTABLE_TEST_ASSERT(context,syncCalls==1 && syncSawExpected);
	key.setBool("CPU: History enabled",true);
	ATSettingsExchangeDebugging(sim,&debugger,false,key,[&] { ++syncCalls; syncSawExpected=sim.GetCPU().IsHistoryEnabled(); });
	AT_PORTABLE_TEST_ASSERT(context,syncCalls==2 && syncSawExpected && sim.GetCPU().IsHistoryEnabled());
	return true;
}
