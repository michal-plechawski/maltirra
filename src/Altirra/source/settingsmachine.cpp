//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2015 Avery Lee
//
//	This program is free software; you can redistribute it and/or modify
//	it under the terms of the GNU General Public License as published by
//	the Free Software Foundation; either version 2 of the License, or
//	(at your option) any later version.
//
//	This program is distributed in the hope that it will be useful,
//	but WITHOUT ANY WARRANTY; without even the implied warranty of
//	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//	GNU General Public License for more details.
//
//	You should have received a copy of the GNU General Public License
//	along with this program; if not, write to the Free Software
//	Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

#include <settingsmachine.h>
#include <constants.h>
#include <cpumode.h>
#include <firmwaremanager.h>
#include <simulator.h>
#include <vd2/system/registry.h>

void ATSettingsExchangeMachineHardware(ATSimulator& simulator, bool write, VDRegistryKey& key) {
	ATGTIAEmulator& gtia = simulator.GetGTIA();
	ATCPUEmulator& cpu = simulator.GetCPU();

	if (write) {
		key.setInt("Hardware mode", simulator.GetHardwareMode());

		struct {
			bool mbPAL;
			bool mbSECAM;
			bool mbMixed;
		} kVSModes[]={
			{ false, false, false },	// NTSC
			{ true,  false, false },	// PAL
			{ true,  true,  false },	// SECAM
			{ false, false, true },		// PAL60
			{ true,  false, true },		// NTSC50
		};

		VDASSERTCT(vdcountof(kVSModes) == kATVideoStandardCount);

		const auto& vsmode = kVSModes[simulator.GetVideoStandard()];
		key.setBool("PAL mode", vsmode.mbPAL);
		key.setBool("SECAM mode", vsmode.mbSECAM);
		key.setBool("Mixed video mode", vsmode.mbMixed);

		key.setInt("Memory mode", simulator.GetMemoryMode());
		key.setInt("Memory: Axlon size", simulator.GetAxlonMemoryMode());
		key.setBool("Memory: Axlon aliasing", simulator.GetAxlonAliasingEnabled());
		key.setInt("Memory: High banks", simulator.GetHighMemoryBanks());
		key.setBool("Memory: MapRAM", simulator.IsMapRAMEnabled());
		key.setBool("Memory: Ultimate1MB", simulator.IsUltimate1MBEnabled());
		key.setBool("Memory: Floating IO bus", simulator.IsFloatingIoBusEnabled());
		key.setBool("Memory: Preserve extRAM", simulator.IsPreserveExtRAMEnabled());
		key.setInt("Memory: Cold start pattern", simulator.GetMemoryClearMode());

		key.setBool("CPU: Allow NMI blocking", cpu.IsNMIBlockingEnabled());
		key.setBool("CPU: Allow illegal instructions", cpu.AreIllegalInsnsEnabled());
		key.setInt("CPU: Chip type", simulator.GetCPUMode());
		key.setInt("CPU: Clock multiplier", simulator.GetCPUSubCycles());

		key.setBool("CPU: Shadow ROMs", simulator.GetShadowROMEnabled());
		key.setBool("CPU: Shadow cartridges", simulator.GetShadowCartridgeEnabled());

		key.setBool("GTIA: CTIA mode", gtia.IsCTIAMode());

		key.setBool("Audio: Dual POKEYs enabled", simulator.IsDualPokeysEnabled());
	} else {
		const ATHardwareMode hwmode = (ATHardwareMode)key.getEnumInt("Hardware mode", kATHardwareModeCount, simulator.GetHardwareMode());
		simulator.SetHardwareMode(hwmode);

		const bool isPAL = key.getBool("PAL mode", false);
		const bool isSECAM = key.getBool("SECAM mode", false);
		const bool isMixed = key.getBool("Mixed video mode", false);

		if (isSECAM)
			simulator.SetVideoStandard(kATVideoStandard_SECAM);
		else if (isPAL) {
			if (isMixed)
				simulator.SetVideoStandard(kATVideoStandard_NTSC50);
			else
				simulator.SetVideoStandard(kATVideoStandard_PAL);
		} else {
			if (isMixed)
				simulator.SetVideoStandard(kATVideoStandard_PAL60);
			else
				simulator.SetVideoStandard(kATVideoStandard_NTSC);
		}

		ATMemoryMode defaultMemoryMode = kATMemoryMode_320K;
		switch(hwmode) {
			case kATHardwareMode_800:
				defaultMemoryMode = kATMemoryMode_48K;
				break;

			case kATHardwareMode_5200:
				defaultMemoryMode = kATMemoryMode_16K;
				break;

			default:
				break;
		}

		simulator.SetMemoryMode((ATMemoryMode)key.getEnumInt("Memory mode", kATMemoryModeCount, defaultMemoryMode));
		simulator.SetAxlonMemoryMode(key.getInt("Memory: Axlon size", 0));
		simulator.SetAxlonAliasingEnabled(key.getBool("Memory: Axlon aliasing", false));
		simulator.SetHighMemoryBanks(key.getInt("Memory: High banks", 0));
		simulator.SetMapRAMEnabled(key.getBool("Memory: MapRAM", false));
		simulator.SetUltimate1MBEnabled(key.getBool("Memory: Ultimate1MB", false));
		simulator.SetFloatingIoBusEnabled(key.getBool("Memory: Floating IO bus", false));
		simulator.SetPreserveExtRAMEnabled(key.getBool("Memory: Preserve extRAM", false));
		simulator.SetMemoryClearMode((ATMemoryClearMode)key.getEnumInt("Memory: Cold start pattern", kATMemoryClearModeCount, kATMemoryClearMode_DRAM1));

		cpu.SetNMIBlockingEnabled(key.getBool("CPU: Allow NMI blocking", false));
		cpu.SetIllegalInsnsEnabled(key.getBool("CPU: Allow illegal instructions", true));

		simulator.SetShadowROMEnabled(key.getBool("CPU: Shadow ROMs", true));
		simulator.SetShadowCartridgeEnabled(key.getBool("CPU: Shadow cartridges", false));

		ATCPUMode cpuMode = (ATCPUMode)key.getEnumInt("CPU: Chip type", kATCPUModeCount, kATCPUMode_6502);
		uint32 cpuMultiplier = key.getInt("CPU: Clock multiplier", 1);
		simulator.SetCPUMode(cpuMode, cpuMultiplier);

		gtia.SetCTIAMode(key.getBool("GTIA: CTIA mode", false));

		simulator.SetDualPokeysEnabled(key.getBool("Audio: Dual POKEYs enabled", false));
	}
}

void ATSettingsExchangeMachineFirmware(ATSimulator& simulator, bool write, VDRegistryKey& key) {
	ATFirmwareManager& firmwareManager = *simulator.GetFirmwareManager();

	if (write) {
		const uint64 kernelId = simulator.GetKernelId();

		key.setString("Kernel path", firmwareManager.GetFirmwareRefString(kernelId).c_str());

		ATFirmwareInfo kernelFwInfo{};
		firmwareManager.GetFirmwareInfo(kernelId, kernelFwInfo);
		key.setString("Kernel type", ATGetFirmwareTypeName(kernelFwInfo.mType));

		key.setString("Basic path", firmwareManager.GetFirmwareRefString(simulator.GetBasicId()).c_str());
	} else {
		VDStringW kernelPath;
		key.getString("Kernel path", kernelPath);

		uint64 kernelId = 0;
		if (!kernelPath.empty()) {
			kernelId = firmwareManager.GetFirmwareByRefString(kernelPath.c_str(), [](ATFirmwareType type) { return ATIsKernelFirmwareType(type); });

			if (!kernelId) {
				VDStringA kernelTypeName;
				key.getString("Kernel type", kernelTypeName);

				const ATFirmwareType type = ATGetFirmwareTypeFromName(kernelTypeName.c_str());
				if (ATIsKernelFirmwareType(type))
					kernelId = firmwareManager.GetFirmwareOfType(type, false);
				if (!kernelId)
					kernelId = kATFirmwareId_NoKernel;
			}
		}

		simulator.SetKernel(kernelId);

		VDStringW basicPath;
		key.getString("Basic path", basicPath);
		const uint64 basicId = basicPath.empty() ? 0 : firmwareManager.GetFirmwareByRefString(basicPath.c_str(), [](ATFirmwareType type) { return type == kATFirmwareType_Basic; });
		simulator.SetBasic(basicId);
	}
}

void ATSettingsExchangeMachineStartupConfig(ATSimulator& simulator, bool write, VDRegistryKey& key) {
	if (write) {
		key.setBool("BASIC enabled", simulator.IsBASICEnabled());
		key.setBool("Console: Keyboard present", simulator.IsKeyboardPresent());
		key.setBool("Console: Force self test", simulator.IsForcedSelfTest());
		key.setBool("Console: Cartridge switch", simulator.GetCartridgeSwitch());
		key.setInt("System: Power-On Delay", simulator.GetPowerOnDelay());
	} else {
		simulator.SetBASICEnabled(key.getBool("BASIC enabled", simulator.IsBASICEnabled()));
		simulator.SetKeyboardPresent(key.getBool("Console: Keyboard present", simulator.IsKeyboardPresent()));
		simulator.SetForcedSelfTest(key.getBool("Console: Force self test", simulator.IsForcedSelfTest()));
		simulator.SetCartridgeSwitch(key.getBool("Console: Cartridge switch", simulator.GetCartridgeSwitch()));
		simulator.SetPowerOnDelay(key.getInt("System: Power-On Delay", simulator.GetPowerOnDelay()));
	}
}
