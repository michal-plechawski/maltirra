// Real simulator device-tree and disk profile category exchange.
#include <at/attest/portabletest.h>
#include <devicecatalog.h>
#include <devicemanager.h>
#include <disk.h>
#include <diskinterface.h>
#include <diskprofile.h>
#include <debugtarget.h>
#include <at/atcore/propertyset.h>
#include <at/atcore/device.h>
#include <settingsdevices.h>
#include <at/atcpu/execstate.h>
#include "simulatorportablefixture.h"

namespace {
bool SetPC(ATSimulator& simulator,uint16 pc) {
	ATCPUExecState state{};
	auto *target=simulator.GetDebugTarget();
	if(!target) return false;
	target->GetExecState(state); state.m6502.mPC=pc; target->SetExecState(state);
	return simulator.GetCPU().GetPC()==pc;
}
}

bool ATTestAltirraSettingsDevicesRealTreeReplacement(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine; auto& sim=*machine.sim; auto *manager=sim.GetDeviceManager();
	ATRegisterDeviceDefinitions(*manager);
	IATDevice *first=manager->AddDevice("rverter",ATPropertySet());
	AT_PORTABLE_TEST_ASSERT(context,first && manager->GetDeviceByTag("rverter")==first && SetPC(sim,0x3456));
	vdrefptr<IATDevice> firstPin(first);
	VDRegistryKey profile("SettingsDevicesTreeReplacement",false,true);
	ATSettingsExchangeDeviceTree(sim,true,profile);
	VDStringW json; AT_PORTABLE_TEST_ASSERT(context,profile.getString("Devices",json) && json.find(L"rverter")!=VDStringW::npos);
	manager->RemoveDevice(first);
	AT_PORTABLE_TEST_ASSERT(context,!manager->GetDeviceByTag("rverter"));
	ATSettingsExchangeDeviceTree(sim,false,profile);
	IATDevice *restored=manager->GetDeviceByTag("rverter");
	AT_PORTABLE_TEST_ASSERT(context,restored && restored!=first && sim.GetCPU().GetPC()==0x3456);
	return true;
}

bool ATTestAltirraSettingsDevicesMissingAndMalformedJSON(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine; auto& sim=*machine.sim; auto *manager=sim.GetDeviceManager();
	ATRegisterDeviceDefinitions(*manager);
	AT_PORTABLE_TEST_ASSERT(context,manager->AddDevice("rverter",ATPropertySet())!=nullptr);
	VDRegistryKey missing("SettingsDevicesMissingJSON",false,true);
	ATSettingsExchangeDeviceTree(sim,false,missing);
	AT_PORTABLE_TEST_ASSERT(context,!manager->GetDeviceByTag("rverter"));
	AT_PORTABLE_TEST_ASSERT(context,manager->AddDevice("rverter",ATPropertySet())!=nullptr);
	VDRegistryKey malformed("SettingsDevicesMalformedJSON",false,true); malformed.setString("Devices",L"[");
	ATSettingsExchangeDeviceTree(sim,false,malformed);
	AT_PORTABLE_TEST_ASSERT(context,!manager->GetDeviceByTag("rverter"));
	return true;
}

bool ATTestAltirraSettingsDevicesDiskBroadcast(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine; auto& sim=*machine.sim;
	for(int i=0;i<15;++i) {
		sim.GetDiskDrive(i).SetEmulationMode((ATDiskEmulationMode)((i+2)%kATDiskEmulationModeCount));
		sim.GetDiskInterface(i).SetAccurateSectorTimingEnabled((i&1)!=0);
	}
	sim.GetDiskDrive(0).SetEmulationMode(kATDiskEmulationMode_IndusGT);
	sim.GetDiskInterface(0).SetAccurateSectorTimingEnabled(true);
	VDRegistryKey profile("SettingsDevicesDiskBroadcast",false,true);
	ATSettingsExchangeDeviceTree(sim,true,profile);
	AT_PORTABLE_TEST_ASSERT(context,profile.getInt("Disk: Emulation mode")==kATDiskEmulationMode_IndusGT && profile.getBool("Disk: Accurate sector timing"));
	for(int i=0;i<15;++i) {
		sim.GetDiskDrive(i).SetEmulationMode(kATDiskEmulationMode_Generic);
		sim.GetDiskInterface(i).SetAccurateSectorTimingEnabled(false);
	}
	ATSettingsExchangeDeviceTree(sim,false,profile);
	for(int i=0;i<15;++i)
		AT_PORTABLE_TEST_ASSERT(context,sim.GetDiskDrive(i).GetEmulationMode()==kATDiskEmulationMode_IndusGT && sim.GetDiskInterface(i).IsAccurateSectorTimingEnabled());
	return true;
}

bool ATTestAltirraSettingsDevicesDiskMissingAndInvalidDefaults(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine; auto& sim=*machine.sim;
	for(int i=0;i<15;++i) {
		sim.GetDiskDrive(i).SetEmulationMode((ATDiskEmulationMode)(i%kATDiskEmulationModeCount));
		sim.GetDiskInterface(i).SetAccurateSectorTimingEnabled((i&1)!=0);
	}
	sim.GetDiskInterface(0).SetAccurateSectorTimingEnabled(true);
	const bool defaultAccurate=sim.GetDiskInterface(0).IsAccurateSectorTimingEnabled();
	VDRegistryKey missing("SettingsDevicesDiskMissing",false,true);
	ATSettingsExchangeDeviceTree(sim,false,missing);
	for(int i=0;i<15;++i)
		AT_PORTABLE_TEST_ASSERT(context,sim.GetDiskDrive(i).GetEmulationMode()==(ATDiskEmulationMode)(i%kATDiskEmulationModeCount) && sim.GetDiskInterface(i).IsAccurateSectorTimingEnabled()==defaultAccurate);
	VDRegistryKey invalid("SettingsDevicesDiskInvalidEnum",false,true); invalid.setInt("Disk: Emulation mode",kATDiskEmulationModeCount+10); invalid.setBool("Disk: Accurate sector timing",false);
	ATSettingsExchangeDeviceTree(sim,false,invalid);
	for(int i=0;i<15;++i)
		AT_PORTABLE_TEST_ASSERT(context,sim.GetDiskDrive(i).GetEmulationMode()==(ATDiskEmulationMode)(i%kATDiskEmulationModeCount) && !sim.GetDiskInterface(i).IsAccurateSectorTimingEnabled());
	return true;
}
