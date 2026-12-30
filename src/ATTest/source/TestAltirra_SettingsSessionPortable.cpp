// Real simulator tests for the shared session-level profile exchanges.
#include <settingssession.h>
#include <cmath>
#include <autosavemanager.h>
#include <simulator.h>
#include <at/attest/portabletest.h>
#include <vd2/system/Error.h>
#include <vd2/system/registry.h>
#include <uiresetflags.h>
#include "simulatorportablefixture.h"

namespace {
struct SpeedState {
	float modifier=0.0f;
	ATFrameRateMode frameRate=kATFrameRateMode_Hardware;
	bool adaptive=false;
	bool turbo=false;
};
ATSettingsSpeedSessionHost BindSpeed(SpeedState& state) {
	ATSettingsSpeedSessionHost host;
	host.mpGetSpeedModifier=[&] { return state.modifier; };
	host.mpSetSpeedModifier=[&](float v) { state.modifier=v; };
	host.mpGetFrameRateMode=[&] { return state.frameRate; };
	host.mpSetFrameRateMode=[&](ATFrameRateMode v) { state.frameRate=v; };
	host.mpGetAdaptiveVSync=[&] { return state.adaptive; };
	host.mpSetAdaptiveVSync=[&](bool v) { state.adaptive=v; };
	host.mpGetTurbo=[&] { return state.turbo; };
	host.mpSetTurbo=[&](bool v) { state.turbo=v; };
	return host;
}
struct EnvironmentState {
	bool pause=false;
	uint32 resetFlags=kATUIResetFlag_Default;
	std::string caption;
};
ATSettingsEnvironmentSessionHost BindEnvironment(EnvironmentState& state) {
	ATSettingsEnvironmentSessionHost host;
	host.mpGetPauseWhenInactive=[&] { return state.pause; };
	host.mpSetPauseWhenInactive=[&](bool v) { state.pause=v; };
	host.mpGetResetFlags=[&] { return state.resetFlags; };
	host.mpSetResetFlags=[&](uint32 v) { state.resetFlags=v; };
	host.mpGetWindowCaptionTemplate=[&] { return state.caption; };
	host.mpSetWindowCaptionTemplate=[&](const std::string& v) { state.caption=v; };
	return host;
}
struct BootState { uint32 unloadMask=0; };
ATSettingsBootSessionHost BindBoot(BootState& state) {
	ATSettingsBootSessionHost host;
	host.mpGetBootUnloadStorageMask=[&] { return state.unloadMask; };
	host.mpSetBootUnloadStorageMask=[&](uint32 v) { state.unloadMask=v; };
	return host;
}
struct FullscreenState { bool fullscreen=false; };
ATSettingsFullscreenSessionHost BindFullscreen(FullscreenState& state) {
	ATSettingsFullscreenSessionHost host;
	host.mpGetFullscreen=[&] { return state.fullscreen; };
	host.mpSetFullscreen=[&](bool v) { state.fullscreen=v; };
	return host;
}
}

bool ATTestAltirraSettingsSessionSpeedStorageAndRoundTrip(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine; ATSimulator& sim=*machine.sim;
	VDRegistryKey key("SettingsSessionSpeedRoundTrip",false,true);
	SpeedState speed {0.234f,kATFrameRateMode_Integral,true,true};
	auto host=BindSpeed(speed);
	sim.GetAutoSaveManager().SetRewindEnabled(true);
	ATSettingsExchangeSpeedSession(sim,true,key,host);
	AT_PORTABLE_TEST_ASSERT(context,key.getValueType("Speed: Frame rate modifier")==VDRegistryKey::kTypeInt && key.getInt("Speed: Frame rate modifier")==123);
	AT_PORTABLE_TEST_ASSERT(context,key.getValueType("Speed: Frame rate mode")==VDRegistryKey::kTypeInt && key.getInt("Speed: Frame rate mode")==kATFrameRateMode_Integral);
	// Legacy writer stores this boolean as an integer, while the reader uses getBool.
	AT_PORTABLE_TEST_ASSERT(context,key.getValueType("Speed: VSync adaptive")==VDRegistryKey::kTypeInt && key.getInt("Speed: VSync adaptive")==1);
	AT_PORTABLE_TEST_ASSERT(context,key.getBool("Turbo mode",false) && key.getBool("Speed: Enable rewind recording",false));
	speed={-0.8f,kATFrameRateMode_Hardware,false,false}; sim.GetAutoSaveManager().SetRewindEnabled(false);
	ATSettingsExchangeSpeedSession(sim,false,key,host);
	AT_PORTABLE_TEST_ASSERT(context,std::fabs(speed.modifier-0.23f)<0.000001f && speed.frameRate==kATFrameRateMode_Integral && speed.adaptive && speed.turbo);
	AT_PORTABLE_TEST_ASSERT(context,sim.GetAutoSaveManager().GetRewindEnabled());
	return true;
}

bool ATTestAltirraSettingsSessionSpeedDefaultsAndInvalidEnum(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine; ATSimulator& sim=*machine.sim;
	VDRegistryKey key("SettingsSessionSpeedDefaults",false,true);
	SpeedState speed {0.5f,kATFrameRateMode_Broadcast,true,true};
	key.setInt("Speed: Frame rate mode",kATFrameRateModeCount+4);
	auto host=BindSpeed(speed);
	sim.GetAutoSaveManager().SetRewindEnabled(true);
	ATSettingsExchangeSpeedSession(sim,false,key,host);
	AT_PORTABLE_TEST_ASSERT(context,speed.modifier==0.5f && speed.frameRate==kATFrameRateMode_Broadcast);
	AT_PORTABLE_TEST_ASSERT(context,!speed.adaptive && speed.turbo && sim.GetAutoSaveManager().GetRewindEnabled());
	key.setInt("Speed: Frame rate modifier",175);
	bool frameGetterSawNewSpeed=false;
	host.mpGetFrameRateMode=[&] { frameGetterSawNewSpeed=speed.modifier==0.75f; return speed.frameRate; };
	ATSettingsExchangeSpeedSession(sim,false,key,host);
	AT_PORTABLE_TEST_ASSERT(context,frameGetterSawNewSpeed && speed.modifier==0.75f);
	return true;
}

bool ATTestAltirraSettingsSessionEnvironmentStorage(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	VDRegistryKey key("SettingsSessionEnvironmentStorage",false,true);
	EnvironmentState env {true,kATUIResetFlag_All,"Atari \xE2\x80\x94 caf\xC3\xA9 \xF0\x9F\x9B\xB0"};
	auto host=BindEnvironment(env);
	ATSettingsExchangeEnvironmentSession(true,key,host);
	AT_PORTABLE_TEST_ASSERT(context,key.getBool("Pause when inactive",false));
	AT_PORTABLE_TEST_ASSERT(context,key.getInt("Auto-reset flags")==kATUIResetFlag_All && key.getInt("Auto-reset flag mask")==kATUIResetFlag_All);
	VDStringW caption;
	AT_PORTABLE_TEST_ASSERT(context,key.getValueType("Window caption template")==VDRegistryKey::kTypeString && key.getString("Window caption template",caption));
	AT_PORTABLE_TEST_ASSERT(context,caption==L"Atari \u2014 caf\u00E9 \U0001F6F0");
	env.caption.clear(); ATSettingsExchangeEnvironmentSession(true,key,host);
	AT_PORTABLE_TEST_ASSERT(context,key.getValueType("Window caption template")==VDRegistryKey::kTypeUnknown);
	return true;
}

bool ATTestAltirraSettingsSessionEnvironmentLoadAndMasks(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	VDRegistryKey key("SettingsSessionEnvironmentMasks",false,true);
	key.setBool("Pause when inactive",true);
	key.setInt("Auto-reset flags",0x100);
	key.setInt("Auto-reset flag mask",0x107);
	key.setString("Window caption template",L"\u5C4F\u5E55 \u2014 Caf\u00E9");
	EnvironmentState env {false,0,"old"}; auto host=BindEnvironment(env);
	ATSettingsExchangeEnvironmentSession(false,key,host);
	AT_PORTABLE_TEST_ASSERT(context,env.pause && env.resetFlags==0x100 && env.caption=="\xE5\xB1\x8F\xE5\xB9\x95 \xE2\x80\x94 Caf\xC3\xA9");
	VDRegistryKey missing("SettingsSessionEnvironmentMissing",false,true);
	env={false,kATUIResetFlag_Default,"before"};
	ATSettingsExchangeEnvironmentSession(false,missing,host);
	AT_PORTABLE_TEST_ASSERT(context,!env.pause && env.resetFlags==kATUIResetFlag_Default && env.caption.empty());
	return true;
}

bool ATTestAltirraSettingsSessionBootStorageAndRoundTrip(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine; ATSimulator& sim=*machine.sim;
	VDRegistryKey key("SettingsSessionBootRoundTrip",false,true);
	BootState boot {kATStorageTypeMask_Disk|kATStorageTypeMask_Tape}; auto host=BindBoot(boot);
	sim.SetHLEProgramLoadMode(kATHLEProgramLoadMode_Type3Poll);
	sim.SetRandomProgramLaunchDelayEnabled(false);
	ATSettingsExchangeBootSession(sim,true,key,host);
	VDStringA mode;
	AT_PORTABLE_TEST_ASSERT(context,key.getInt("Unload on boot types")==5 && key.getInt("Unload on boot mask")==kATStorageTypeMask_All);
	AT_PORTABLE_TEST_ASSERT(context,key.getValueType("ExeLoader: Mode")==VDRegistryKey::kTypeString && key.getString("ExeLoader: Mode",mode) && mode=="type3poll");
	AT_PORTABLE_TEST_ASSERT(context,!key.getBool("ExeLoader: Randomize launch delay",true));
	boot.unloadMask=0; sim.SetHLEProgramLoadMode(kATHLEProgramLoadMode_Default); sim.SetRandomProgramLaunchDelayEnabled(true);
	ATSettingsExchangeBootSession(sim,false,key,host);
	AT_PORTABLE_TEST_ASSERT(context,boot.unloadMask==5 && sim.GetHLEProgramLoadMode()==kATHLEProgramLoadMode_Type3Poll && !sim.IsRandomProgramLaunchDelayEnabled());
	return true;
}

bool ATTestAltirraSettingsSessionBootMergeAndFallbacks(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine; ATSimulator& sim=*machine.sim;
	VDRegistryKey key("SettingsSessionBootMerge",false,true);
	key.setInt("Unload on boot types",0x100);
	key.setInt("Unload on boot mask",0x101);
	key.setString("ExeLoader: Mode","broken-mode");
	BootState boot {0}; auto host=BindBoot(boot);
	sim.SetHLEProgramLoadMode(kATHLEProgramLoadMode_DiskBoot); sim.SetRandomProgramLaunchDelayEnabled(false);
	ATSettingsExchangeBootSession(sim,false,key,host);
	AT_PORTABLE_TEST_ASSERT(context,boot.unloadMask==0x106);
	AT_PORTABLE_TEST_ASSERT(context,sim.GetHLEProgramLoadMode()==kATHLEProgramLoadMode_Default && sim.IsRandomProgramLaunchDelayEnabled());
	VDRegistryKey missing("SettingsSessionBootMissing",false,true);
	boot.unloadMask=0; sim.SetRandomProgramLaunchDelayEnabled(false);
	ATSettingsExchangeBootSession(sim,false,missing,host);
	AT_PORTABLE_TEST_ASSERT(context,boot.unloadMask==kATStorageTypeMask_All && sim.GetHLEProgramLoadMode()==kATHLEProgramLoadMode_Default && sim.IsRandomProgramLaunchDelayEnabled());
	return true;
}

bool ATTestAltirraSettingsSessionFullscreenDirectionAndDefault(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	VDRegistryKey key("SettingsSessionFullscreen",false,true);
	FullscreenState fullscreen {true}; auto host=BindFullscreen(fullscreen);
	ATSettingsExchangeFullscreenSession(false,key,host);
	AT_PORTABLE_TEST_ASSERT(context,!fullscreen.fullscreen);
	fullscreen.fullscreen=true; ATSettingsExchangeFullscreenSession(true,key,host);
	AT_PORTABLE_TEST_ASSERT(context,key.getValueType("Display: Full screen")==VDRegistryKey::kTypeInt && key.getBool("Display: Full screen",false));
	key.setBool("Display: Full screen",false); ATSettingsExchangeFullscreenSession(false,key,host);
	AT_PORTABLE_TEST_ASSERT(context,!fullscreen.fullscreen);
	return true;
}

bool ATTestAltirraSettingsSessionCallbackValidation(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine; ATSimulator& sim=*machine.sim;
	VDRegistryKey key("SettingsSessionCallbackValidation",false,true);
	SpeedState speed {0.2f,kATFrameRateMode_Broadcast,false,true}; auto speedHost=BindSpeed(speed);
	speedHost.mpGetAdaptiveVSync={}; bool rejected=false;
	try { ATSettingsExchangeSpeedSession(sim,true,key,speedHost); } catch(const MyError&) { rejected=true; }
	AT_PORTABLE_TEST_ASSERT(context,rejected && key.getValueType("Speed: Frame rate modifier")==VDRegistryKey::kTypeUnknown);
	EnvironmentState env {false,kATUIResetFlag_Default,"unchanged"}; auto envHost=BindEnvironment(env);
	key.setBool("Pause when inactive",true);
	key.setInt("Auto-reset flags",kATUIResetFlag_All); key.setInt("Auto-reset flag mask",kATUIResetFlag_All);
	envHost.mpSetWindowCaptionTemplate={}; rejected=false;
	try { ATSettingsExchangeEnvironmentSession(false,key,envHost); } catch(const MyError&) { rejected=true; }
	AT_PORTABLE_TEST_ASSERT(context,rejected && env.caption=="unchanged" && !env.pause && env.resetFlags==kATUIResetFlag_Default);
	BootState boot {0x55}; auto bootHost=BindBoot(boot); bootHost.mpSetBootUnloadStorageMask={}; rejected=false;
	try { ATSettingsExchangeBootSession(sim,false,key,bootHost); } catch(const MyError&) { rejected=true; }
	AT_PORTABLE_TEST_ASSERT(context,rejected && boot.unloadMask==0x55);
	FullscreenState fullscreen {true}; auto fullHost=BindFullscreen(fullscreen); fullHost.mpSetFullscreen={}; rejected=false;
	try { ATSettingsExchangeFullscreenSession(false,key,fullHost); } catch(const MyError&) { rejected=true; }
	AT_PORTABLE_TEST_ASSERT(context,rejected && fullscreen.fullscreen);
	return true;
}

bool ATTestAltirraSettingsSessionNoImplicitReset(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine; ATSimulator& sim=*machine.sim;
	VDRegistryKey key("SettingsSessionNoImplicitReset",false,true);
	const uint64 coldStartId=sim.GetColdStartId(); const uint64 tick=sim.GetScheduler()->GetTick64();
	SpeedState speed {0.25f,kATFrameRateMode_Hardware,true,false}; auto speedHost=BindSpeed(speed);
	EnvironmentState env {true,kATUIResetFlag_All,"A"}; auto envHost=BindEnvironment(env);
	BootState boot {kATStorageTypeMask_All}; auto bootHost=BindBoot(boot);
	ATSettingsExchangeSpeedSession(sim,true,key,speedHost); ATSettingsExchangeSpeedSession(sim,false,key,speedHost);
	ATSettingsExchangeEnvironmentSession(true,key,envHost); ATSettingsExchangeEnvironmentSession(false,key,envHost);
	ATSettingsExchangeBootSession(sim,true,key,bootHost); ATSettingsExchangeBootSession(sim,false,key,bootHost);
	AT_PORTABLE_TEST_ASSERT(context,sim.GetColdStartId()==coldStartId && sim.GetScheduler()->GetTick64()==tick && !sim.IsPowered());
	return true;
}
