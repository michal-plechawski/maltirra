// Exercise the real simulator-backed machine settings exchanges on both native platforms.
#include <settingsmachine.h>
#include <settings.h>
#include <simulatorportablefixture.h>
#include <firmwaremanager.h>
#include <vd2/system/registry.h>
#include <vd2/system/filesys.h>
#include <at/attest/portabletest.h>
#include <array>
#include <string>
#include <vector>

namespace {
void ExchangeHardware(ATSimulator& sim,bool write,VDRegistryKey& key) {
	ATSettingsExchangeMachineHardware(sim,write,key);
}

ATFirmwareInfo AddCustomFirmware(ATSimulator& sim,const wchar_t *path,const wchar_t *name,ATFirmwareType type) {
	ATFirmwareInfo info {};
	info.mId=ATGetFirmwareIdFromPath(path);
	info.mPath=path;
	info.mName=name;
	info.mType=type;
	info.mbVisible=true;
	sim.GetFirmwareManager()->AddFirmware(info);
	return info;
}
}

bool ATTestAltirraSettingsMachineHardwareWriteFormat(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	ATSimulator& sim=*machine.sim;
	VDRegistryKey key("SettingsMachineHardwareFormat",false,true);
	key.setString("Unrelated",L"preserved");
	sim.SetHardwareMode(kATHardwareMode_1400XL);
	sim.SetVideoStandard(kATVideoStandard_NTSC50);
	sim.SetMemoryMode(kATMemoryMode_576K);
	sim.SetAxlonMemoryMode(7);
	sim.SetAxlonAliasingEnabled(true);
	sim.SetHighMemoryBanks(3);
	sim.SetMapRAMEnabled(true);
	sim.SetUltimate1MBEnabled(true);
	sim.SetFloatingIoBusEnabled(true);
	sim.SetPreserveExtRAMEnabled(true);
	sim.SetMemoryClearMode(kATMemoryClearMode_DRAM3);
	sim.GetCPU().SetNMIBlockingEnabled(true);
	sim.GetCPU().SetIllegalInsnsEnabled(false);
	sim.SetCPUMode(kATCPUMode_65C816,2);
	sim.SetShadowROMEnabled(false);
	sim.SetShadowCartridgeEnabled(true);
	sim.GetGTIA().SetCTIAMode(true);
	sim.SetDualPokeysEnabled(true);
	ExchangeHardware(sim,true,key);
	AT_PORTABLE_TEST_ASSERT(context,key.getInt("Hardware mode")==kATHardwareMode_1400XL);
	AT_PORTABLE_TEST_ASSERT(context,key.getBool("PAL mode",false) && !key.getBool("SECAM mode",true) && key.getBool("Mixed video mode",false));
	AT_PORTABLE_TEST_ASSERT(context,key.getInt("Memory mode")==kATMemoryMode_1088K && key.getInt("Memory: Axlon size")==7 && key.getBool("Memory: Axlon aliasing",false));
	AT_PORTABLE_TEST_ASSERT(context,key.getInt("Memory: High banks")==3 && key.getBool("Memory: MapRAM",false) && key.getBool("Memory: Ultimate1MB",false));
	AT_PORTABLE_TEST_ASSERT(context,key.getBool("Memory: Floating IO bus",false) && key.getBool("Memory: Preserve extRAM",false) && key.getInt("Memory: Cold start pattern")==kATMemoryClearMode_DRAM3);
	AT_PORTABLE_TEST_ASSERT(context,key.getBool("CPU: Allow NMI blocking",false) && !key.getBool("CPU: Allow illegal instructions",true));
	AT_PORTABLE_TEST_ASSERT(context,key.getInt("CPU: Chip type")==kATCPUMode_65C816 && key.getInt("CPU: Clock multiplier")==2);
	AT_PORTABLE_TEST_ASSERT(context,!key.getBool("CPU: Shadow ROMs",true) && key.getBool("CPU: Shadow cartridges",false));
	AT_PORTABLE_TEST_ASSERT(context,key.getBool("GTIA: CTIA mode",false) && key.getBool("Audio: Dual POKEYs enabled",false));
	VDStringW unrelated;
	AT_PORTABLE_TEST_ASSERT(context,key.getString("Unrelated",unrelated) && unrelated==L"preserved");
	return true;
}

bool ATTestAltirraSettingsMachineHardwareRoundTrip(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	ATSimulator& sim=*machine.sim;
	VDRegistryKey key("SettingsMachineHardwareRoundTrip",false,true);
	sim.SetHardwareMode(kATHardwareMode_130XE);
	sim.SetVideoStandard(kATVideoStandard_SECAM);
	sim.SetMemoryMode(kATMemoryMode_1088K);
	sim.SetAxlonMemoryMode(5);
	sim.SetAxlonAliasingEnabled(true);
	sim.SetHighMemoryBanks(2);
	sim.SetMapRAMEnabled(true);
	sim.SetUltimate1MBEnabled(true);
	sim.SetFloatingIoBusEnabled(true);
	sim.SetPreserveExtRAMEnabled(true);
	sim.SetMemoryClearMode(kATMemoryClearMode_DRAM2);
	sim.GetCPU().SetNMIBlockingEnabled(true);
	sim.GetCPU().SetIllegalInsnsEnabled(false);
	sim.SetCPUMode(kATCPUMode_65C816,3);
	sim.SetShadowROMEnabled(false);
	sim.SetShadowCartridgeEnabled(true);
	sim.GetGTIA().SetCTIAMode(true);
	sim.SetDualPokeysEnabled(true);
	ExchangeHardware(sim,true,key);
	sim.SetHardwareMode(kATHardwareMode_800);
	sim.SetVideoStandard(kATVideoStandard_NTSC);
	sim.SetMemoryMode(kATMemoryMode_48K);
	sim.SetAxlonMemoryMode(0);
	sim.SetAxlonAliasingEnabled(false);
	sim.SetHighMemoryBanks(0);
	sim.SetMapRAMEnabled(false);
	sim.SetUltimate1MBEnabled(false);
	sim.SetFloatingIoBusEnabled(false);
	sim.SetPreserveExtRAMEnabled(false);
	sim.SetMemoryClearMode(kATMemoryClearMode_Zero);
	sim.GetCPU().SetNMIBlockingEnabled(false);
	sim.GetCPU().SetIllegalInsnsEnabled(true);
	sim.SetCPUMode(kATCPUMode_6502,1);
	sim.SetShadowROMEnabled(true);
	sim.SetShadowCartridgeEnabled(false);
	sim.GetGTIA().SetCTIAMode(false);
	sim.SetDualPokeysEnabled(false);
	ExchangeHardware(sim,false,key);
	AT_PORTABLE_TEST_ASSERT(context,sim.GetHardwareMode()==kATHardwareMode_130XE && sim.GetVideoStandard()==kATVideoStandard_SECAM && sim.GetMemoryMode()==kATMemoryMode_1088K);
	AT_PORTABLE_TEST_ASSERT(context,sim.GetAxlonMemoryMode()==5 && sim.GetAxlonAliasingEnabled() && sim.GetHighMemoryBanks()==2 && sim.IsMapRAMEnabled() && sim.IsUltimate1MBEnabled());
	AT_PORTABLE_TEST_ASSERT(context,sim.IsFloatingIoBusEnabled() && sim.IsPreserveExtRAMEnabled() && sim.GetMemoryClearMode()==kATMemoryClearMode_DRAM2);
	AT_PORTABLE_TEST_ASSERT(context,sim.GetCPU().IsNMIBlockingEnabled() && !sim.GetCPU().AreIllegalInsnsEnabled() && sim.GetCPUMode()==kATCPUMode_65C816 && sim.GetCPUSubCycles()==3);
	AT_PORTABLE_TEST_ASSERT(context,!sim.GetShadowROMEnabled() && sim.GetShadowCartridgeEnabled() && sim.GetGTIA().IsCTIAMode() && sim.IsDualPokeysEnabled());
	return true;
}

bool ATTestAltirraSettingsMachineVideoEncodings(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	ATSimulator& sim=*machine.sim;
	VDRegistryKey key("SettingsMachineVideoEncodings",false,true);
	const struct { ATVideoStandard mode; bool pal,secam,mixed; } cases[]={
		{kATVideoStandard_NTSC,false,false,false}, {kATVideoStandard_PAL,true,false,false},
		{kATVideoStandard_SECAM,true,true,false}, {kATVideoStandard_PAL60,false,false,true},
		{kATVideoStandard_NTSC50,true,false,true}
	};
	for(const auto& item:cases) {
		sim.SetVideoStandard(item.mode);
		ExchangeHardware(sim,true,key);
		AT_PORTABLE_TEST_ASSERT(context,key.getBool("PAL mode",!item.pal)==item.pal && key.getBool("SECAM mode",!item.secam)==item.secam && key.getBool("Mixed video mode",!item.mixed)==item.mixed);
	}
	const struct { bool pal,secam,mixed; ATVideoStandard expected; } loads[]={
		{false,false,false,kATVideoStandard_NTSC},{true,false,false,kATVideoStandard_PAL},{true,true,false,kATVideoStandard_SECAM},
		{false,false,true,kATVideoStandard_PAL60},{true,false,true,kATVideoStandard_NTSC50},{false,true,true,kATVideoStandard_SECAM},
		{true,true,true,kATVideoStandard_SECAM},{false,true,false,kATVideoStandard_SECAM}
	};
	for(const auto& item:loads) {
		key.setBool("PAL mode",item.pal); key.setBool("SECAM mode",item.secam); key.setBool("Mixed video mode",item.mixed);
		ExchangeHardware(sim,false,key);
		AT_PORTABLE_TEST_ASSERT(context,sim.GetVideoStandard()==item.expected);
	}
	return true;
}

bool ATTestAltirraSettingsMachineDefaultsAndInvalidEnums(ATPortableTestContext& context) {
	const struct { ATHardwareMode hw; ATMemoryMode memory; } defaults[]={
		{kATHardwareMode_800,kATMemoryMode_48K},{kATHardwareMode_800XL,kATMemoryMode_320K},{kATHardwareMode_5200,kATMemoryMode_16K},
		{kATHardwareMode_XEGS,kATMemoryMode_320K},{kATHardwareMode_1200XL,kATMemoryMode_320K},{kATHardwareMode_130XE,kATMemoryMode_320K},{kATHardwareMode_1400XL,kATMemoryMode_320K}
	};
	for(const auto& item:defaults) {
		ATSimulatorTest::Machine machine;
		VDRegistryKey key("SettingsMachineDefaults",false,true);
		key.setInt("Hardware mode",item.hw);
		ExchangeHardware(*machine.sim,false,key);
		AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetHardwareMode()==item.hw && machine.sim->GetMemoryMode()==item.memory);
	}
	ATSimulatorTest::Machine machine;
	VDRegistryKey key("SettingsMachineInvalidEnums",false,true);
	machine.sim->SetHardwareMode(kATHardwareMode_5200);
	key.setInt("Hardware mode",kATHardwareModeCount+9);
	key.setInt("Memory mode",kATMemoryModeCount+7);
	key.setInt("CPU: Chip type",kATCPUModeCount+5);
	key.setInt("Memory: Cold start pattern",kATMemoryClearModeCount+3);
	ExchangeHardware(*machine.sim,false,key);
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetHardwareMode()==kATHardwareMode_5200 && machine.sim->GetMemoryMode()==kATMemoryMode_16K);
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetCPUMode()==kATCPUMode_6502 && machine.sim->GetMemoryClearMode()==kATMemoryClearMode_DRAM1);
	return true;
}

bool ATTestAltirraSettingsMachineCPUAndMemoryOptions(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	VDRegistryKey key("SettingsMachineCPUAndMemory",false,true);
	for(ATCPUMode mode:{kATCPUMode_6502,kATCPUMode_65C02,kATCPUMode_65C816}) for(uint32 multiplier:{1U,2U,3U,4U}) {
		key.setInt("CPU: Chip type",mode); key.setInt("CPU: Clock multiplier",multiplier);
		ExchangeHardware(*machine.sim,false,key);
		const uint32 actualMultiplier=mode==kATCPUMode_65C816?multiplier:1;
		AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetCPUMode()==mode && machine.sim->GetCPUSubCycles()==actualMultiplier);
	}
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetCPUMode()==kATCPUMode_65C816 && machine.sim->GetCPUSubCycles()==4);
	key.setInt("Memory: High banks",6); key.setBool("Memory: Ultimate1MB",false); key.setBool("Memory: MapRAM",false);
	ExchangeHardware(*machine.sim,false,key);
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetHighMemoryBanks()==6 && !machine.sim->IsUltimate1MBEnabled() && !machine.sim->IsMapRAMEnabled());
	key.setInt("Memory: High banks",2); key.setBool("Memory: Ultimate1MB",true); key.setBool("Memory: MapRAM",true);
	ExchangeHardware(*machine.sim,false,key);
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetHighMemoryBanks()==2 && machine.sim->IsUltimate1MBEnabled() && machine.sim->IsMapRAMEnabled());
	return true;
}

bool ATTestAltirraSettingsMachineFirmwareInternalReferences(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	ATSimulator& sim=*machine.sim;
	VDRegistryKey key("SettingsMachineFirmwareInternal",false,true);
	sim.SetKernel(kATFirmwareId_Kernel_LLEXL);
	sim.SetBasic(kATFirmwareId_Basic_ATBasic);
	ATSettingsExchangeMachineFirmware(sim,true,key);
	VDStringW kernelPath,basicPath; VDStringA kernelType;
	AT_PORTABLE_TEST_ASSERT(context,key.getString("Kernel path",kernelPath) && kernelPath==L"internal:00000003");
	AT_PORTABLE_TEST_ASSERT(context,key.getString("Kernel type",kernelType) && kernelType=="kernelxl");
	AT_PORTABLE_TEST_ASSERT(context,key.getString("Basic path",basicPath) && basicPath==L"internal:00000005");
	sim.SetKernel(kATFirmwareId_NoKernel); sim.SetBasic(0);
	ATSettingsExchangeMachineFirmware(sim,false,key);
	AT_PORTABLE_TEST_ASSERT(context,sim.GetKernelId()==kATFirmwareId_Kernel_LLEXL && sim.GetBasicId()==kATFirmwareId_Basic_ATBasic);
	return true;
}

bool ATTestAltirraSettingsMachineFirmwareCustomAndFallback(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	ATSimulator& sim=*machine.sim;
	VDRegistryKey key("SettingsMachineFirmwareCustom",false,true);
	const ATFirmwareInfo custom=AddCustomFirmware(sim,L"user-kernel-custom.rom",L"User Kernel",kATFirmwareType_KernelXL);
	const ATFirmwareInfo basic=AddCustomFirmware(sim,L"user-basic-custom.rom",L"User BASIC",kATFirmwareType_Basic);
	AT_PORTABLE_TEST_ASSERT(context,custom.mId>=UINT64_C(0x8000000000000000) && basic.mId>=UINT64_C(0x8000000000000000) && custom.mId!=basic.mId);
	sim.SetKernel(custom.mId); sim.SetBasic(basic.mId);
	ATSettingsExchangeMachineFirmware(sim,true,key);
	VDStringW kernelPath,basicPath;
	const VDStringW expectedKernelPath=VDMakePath(VDGetProgramPath().c_str(),custom.mPath.c_str());
	const VDStringW expectedBasicPath=VDMakePath(VDGetProgramPath().c_str(),basic.mPath.c_str());
	AT_PORTABLE_TEST_ASSERT(context,key.getString("Kernel path",kernelPath) && kernelPath==expectedKernelPath);
	AT_PORTABLE_TEST_ASSERT(context,key.getString("Basic path",basicPath) && basicPath==expectedBasicPath);
	key.setString("Kernel path",L"missing-kernel-path.rom"); key.setString("Kernel type","kernelxl");
	key.setString("Basic path",L"missing-basic-path.rom");
	ATSettingsExchangeMachineFirmware(sim,false,key);
	AT_PORTABLE_TEST_ASSERT(context,sim.GetKernelId()==custom.mId && sim.GetBasicId()==0);
	key.setString("Kernel type","unrecognized-kernel-type");
	ATSettingsExchangeMachineFirmware(sim,false,key);
	AT_PORTABLE_TEST_ASSERT(context,sim.GetKernelId()==kATFirmwareId_NoKernel && sim.GetBasicId()==0);
	return true;
}

bool ATTestAltirraSettingsMachineFirmwareEmptyAndWrongKind(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	ATSimulator& sim=*machine.sim;
	VDRegistryKey key("SettingsMachineFirmwareEmpty",false,true);
	key.setString("Kernel path",L""); key.setString("Kernel type","kernelxl"); key.setString("Basic path",L"");
	ATSettingsExchangeMachineFirmware(sim,false,key);
	AT_PORTABLE_TEST_ASSERT(context,sim.GetKernelId()==0 && sim.GetBasicId()==0);
	const ATFirmwareInfo wrong=AddCustomFirmware(sim,L"not-a-kernel.rom",L"Not a kernel",kATFirmwareType_Basic);
	key.setString("Kernel path",wrong.mPath.c_str()); key.setString("Kernel type","kernelxl");
	ATSettingsExchangeMachineFirmware(sim,false,key);
	AT_PORTABLE_TEST_ASSERT(context,sim.GetKernelId()==kATFirmwareId_NoKernel);
	const ATFirmwareInfo wrongBasic=AddCustomFirmware(sim,L"not-basic.rom",L"Not BASIC",kATFirmwareType_KernelXL);
	key.setString("Kernel path",L""); key.setString("Basic path",wrongBasic.mPath.c_str());
	ATSettingsExchangeMachineFirmware(sim,false,key);
	AT_PORTABLE_TEST_ASSERT(context,sim.GetKernelId()==0 && sim.GetBasicId()==0);
	return true;
}

bool ATTestAltirraSettingsMachineStartupWriteAndRoundTrip(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	ATSimulator& sim=*machine.sim;
	VDRegistryKey key("SettingsMachineStartup",false,true);
	key.setInt("Unrelated setting",12345);
	sim.SetBASICEnabled(false); sim.SetKeyboardPresent(false); sim.SetForcedSelfTest(true); sim.SetCartridgeSwitch(true); sim.SetPowerOnDelay(27);
	ATSettingsExchangeMachineStartupConfig(sim,true,key);
	AT_PORTABLE_TEST_ASSERT(context,!key.getBool("BASIC enabled",true) && !key.getBool("Console: Keyboard present",true));
	AT_PORTABLE_TEST_ASSERT(context,key.getBool("Console: Force self test",false) && key.getBool("Console: Cartridge switch",false) && key.getInt("System: Power-On Delay")==27);
	AT_PORTABLE_TEST_ASSERT(context,key.getInt("Unrelated setting")==12345);
	sim.SetBASICEnabled(true); sim.SetKeyboardPresent(true); sim.SetForcedSelfTest(false); sim.SetCartridgeSwitch(false); sim.SetPowerOnDelay(0);
	ATSettingsExchangeMachineStartupConfig(sim,false,key);
	AT_PORTABLE_TEST_ASSERT(context,!sim.IsBASICEnabled() && !sim.IsKeyboardPresent() && sim.IsForcedSelfTest() && sim.GetCartridgeSwitch() && sim.GetPowerOnDelay()==27);
	return true;
}

bool ATTestAltirraSettingsMachineStartupMissingPreservesCurrent(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	ATSimulator& sim=*machine.sim;
	VDRegistryKey key("SettingsMachineStartupMissing",false,true);
	sim.SetBASICEnabled(false); sim.SetKeyboardPresent(false); sim.SetForcedSelfTest(true); sim.SetCartridgeSwitch(true); sim.SetPowerOnDelay(13);
	ATSettingsExchangeMachineStartupConfig(sim,false,key);
	AT_PORTABLE_TEST_ASSERT(context,!sim.IsBASICEnabled() && !sim.IsKeyboardPresent() && sim.IsForcedSelfTest() && sim.GetCartridgeSwitch() && sim.GetPowerOnDelay()==13);
	key.setBool("Console: Keyboard present",true); key.setInt("System: Power-On Delay",4);
	ATSettingsExchangeMachineStartupConfig(sim,false,key);
	AT_PORTABLE_TEST_ASSERT(context,!sim.IsBASICEnabled() && sim.IsKeyboardPresent() && sim.IsForcedSelfTest() && sim.GetCartridgeSwitch() && sim.GetPowerOnDelay()==4);
	return true;
}

bool ATTestAltirraSettingsMachineNoImplicitReset(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	ATSimulator& sim=*machine.sim;
	VDRegistryKey hardware("SettingsMachineNoResetHardware",false,true), firmware("SettingsMachineNoResetFirmware",false,true), startup("SettingsMachineNoResetStartup",false,true);
	const uint64 tick=sim.GetScheduler()->GetTick64();
	const uint32 coldStartId=sim.GetColdStartId();
	ATSettingsExchangeMachineHardware(sim,false,hardware);
	ATSettingsExchangeMachineFirmware(sim,false,firmware);
	ATSettingsExchangeMachineStartupConfig(sim,false,startup);
	const ATHardwareMode hw=sim.GetHardwareMode();
	const ATVideoStandard video=sim.GetVideoStandard();
	const ATMemoryMode memory=sim.GetMemoryMode();
	const uint64 kernel=sim.GetKernelId(),basic=sim.GetBasicId();
	ATSettingsExchangeMachineHardware(sim,true,hardware);
	ATSettingsExchangeMachineFirmware(sim,true,firmware);
	ATSettingsExchangeMachineStartupConfig(sim,true,startup);
	AT_PORTABLE_TEST_ASSERT(context,!sim.IsPowered() && !sim.IsRunning() && sim.GetScheduler()->GetTick64()==tick && sim.GetColdStartId()==coldStartId);
	AT_PORTABLE_TEST_ASSERT(context,sim.GetHardwareMode()==hw && sim.GetVideoStandard()==video && sim.GetMemoryMode()==memory && sim.GetKernelId()==kernel && sim.GetBasicId()==basic);
	return true;
}

bool ATTestAltirraSettingsMachineLoadedROMProfileRoundTrip(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	AT_PORTABLE_TEST_ASSERT(context,machine.BootReady());
	ATSimulator& sim=*machine.sim;
	const uint64 kernel=sim.GetKernelId(),basic=sim.GetBasicId();
	const uint64 actualKernel=sim.GetActualKernelId(),actualBasic=sim.GetActualBasicId();
	VDRegistryKey key("SettingsMachineLoadedROMs",false,true);
	ATSettingsExchangeMachineFirmware(sim,true,key);
	sim.SetKernel(kATFirmwareId_NoKernel); sim.SetBasic(0);
	ATSettingsExchangeMachineFirmware(sim,false,key);
	AT_PORTABLE_TEST_ASSERT(context,sim.GetKernelId()==kernel && sim.GetBasicId()==basic);
	AT_PORTABLE_TEST_ASSERT(context,sim.GetActualKernelId()==actualKernel && sim.GetActualBasicId()==actualBasic);
	return true;
}

bool ATTestAltirraSettingsMachineProfileInheritance(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	ATSimulator& sim=*machine.sim;
	const uint32 oldProfile=ATSettingsGetCurrentProfileId();
	const bool oldTemporary=ATSettingsGetTemporaryProfileMode();
	const bool oldBootstrap=ATSettingsGetBootstrapProfileMode();
	uint32 afterLoads=0;
	ATSettingsHostServices services;
	services.mpExchangeCategory=[&](bool write,ATSettingsCategory category,VDRegistryKey& key) {
		if(category==kATSettingsCategory_Hardware) ATSettingsExchangeMachineHardware(sim,write,key);
		else if(category==kATSettingsCategory_Firmware) ATSettingsExchangeMachineFirmware(sim,write,key);
		else if(category==kATSettingsCategory_StartupConfig) ATSettingsExchangeMachineStartupConfig(sim,write,key);
	};
	services.mpAfterLoad=[&] { ++afterLoads; };
	ATSettingsHostServices previous=ATSettingsSetHostServices(std::move(services));
	auto restore=[&] {
		ATSettingsLoadProfile(oldProfile,kATSettingsCategory_None);
		ATSettingsSetTemporaryProfileMode(oldTemporary);
		ATSettingsSetBootstrapProfileMode(oldBootstrap);
		ATSettingsSetHostServices(std::move(previous));
	};
	struct Restore {
		decltype(restore)& mAction;
		~Restore() { mAction(); }
	} restoreScope{restore};
	constexpr ATSettingsCategory hardwareAndStartup=ATSettingsCategory(uint32(kATSettingsCategory_Hardware)|uint32(kATSettingsCategory_StartupConfig));
	constexpr ATSettingsCategory allThree=ATSettingsCategory(uint32(hardwareAndStartup)|uint32(kATSettingsCategory_Firmware));
	ATSettingsProfileSetName(7,L"Firmware base"); ATSettingsProfileSetCategoryMask(7,kATSettingsCategory_Firmware); ATSettingsProfileSetParent(7,0);
	ATSettingsProfileSetSavedCategoryMask(7,kATSettingsCategory_None);
	ATSettingsProfileSetName(17,L"Machine child"); ATSettingsProfileSetCategoryMask(17,hardwareAndStartup); ATSettingsProfileSetParent(17,7);
	ATSettingsProfileSetSavedCategoryMask(17,kATSettingsCategory_None);
	ATSettingsLoadProfile(7,kATSettingsCategory_None);
	sim.SetKernel(kATFirmwareId_Kernel_LLEXL); sim.SetBasic(kATFirmwareId_Basic_ATBasic);
	ATSaveSettings(kATSettingsCategory_Firmware);
	ATSettingsLoadProfile(17,kATSettingsCategory_None);
	sim.SetHardwareMode(kATHardwareMode_800XL); sim.SetVideoStandard(kATVideoStandard_PAL); sim.SetMemoryMode(kATMemoryMode_64K);
	sim.SetBASICEnabled(false); sim.SetKeyboardPresent(false); sim.SetForcedSelfTest(true); sim.SetCartridgeSwitch(true); sim.SetPowerOnDelay(21);
	ATSaveSettings(hardwareAndStartup);
	AT_PORTABLE_TEST_ASSERT(context,ATSettingsProfileGetSavedCategoryMask(7)==kATSettingsCategory_Firmware && ATSettingsProfileGetSavedCategoryMask(17)==hardwareAndStartup);
	VDRegistryAppKey child("Profiles\\00000011",false),parent("Profiles\\00000007",false);
	VDStringW savedKernel;
	AT_PORTABLE_TEST_ASSERT(context,child.getInt("Hardware mode")==kATHardwareMode_800XL && child.getInt("System: Power-On Delay")==21);
	AT_PORTABLE_TEST_ASSERT(context,parent.getString("Kernel path",savedKernel) && savedKernel==L"internal:00000003");
	sim.SetHardwareMode(kATHardwareMode_5200); sim.SetVideoStandard(kATVideoStandard_NTSC); sim.SetMemoryMode(kATMemoryMode_16K);
	sim.SetKernel(kATFirmwareId_NoKernel); sim.SetBasic(0);
	sim.SetBASICEnabled(true); sim.SetKeyboardPresent(true); sim.SetForcedSelfTest(false); sim.SetCartridgeSwitch(false); sim.SetPowerOnDelay(0);
	afterLoads=0;
	ATSettingsLoadProfile(17,allThree);
	AT_PORTABLE_TEST_ASSERT(context,afterLoads==1 && ATSettingsGetCurrentProfileId()==17);
	AT_PORTABLE_TEST_ASSERT(context,sim.GetHardwareMode()==kATHardwareMode_800XL && sim.GetVideoStandard()==kATVideoStandard_PAL && sim.GetMemoryMode()==kATMemoryMode_64K);
	AT_PORTABLE_TEST_ASSERT(context,sim.GetKernelId()==kATFirmwareId_Kernel_LLEXL && sim.GetBasicId()==kATFirmwareId_Basic_ATBasic);
	AT_PORTABLE_TEST_ASSERT(context,!sim.IsBASICEnabled() && !sim.IsKeyboardPresent() && sim.IsForcedSelfTest() && sim.GetCartridgeSwitch() && sim.GetPowerOnDelay()==21);
	return true;
}
