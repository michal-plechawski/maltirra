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

#include <settingsdevices.h>
#include <devicemanager.h>
#include <disk.h>
#include <diskinterface.h>
#include <diskprofile.h>
#include <simulator.h>
#include <vd2/system/registry.h>

void ATSettingsExchangeDeviceTree(ATSimulator& simulator, bool write, VDRegistryKey& key) {
	auto *deviceManager=simulator.GetDeviceManager();
	if(write) {
		VDStringW deviceString;
		deviceManager->SerializeDevice(nullptr,deviceString,true,true);
		key.setString("Devices",deviceString.c_str());

		ATDiskEmulator& disk=simulator.GetDiskDrive(0);
		key.setInt("Disk: Emulation mode",disk.GetEmulationMode());
		key.setBool("Disk: Accurate sector timing",simulator.GetDiskInterface(0).IsAccurateSectorTimingEnabled());
	} else {
		VDStringW deviceString;
		key.getString("Devices",deviceString);
		deviceManager->RemoveAllDevices(false);
		deviceManager->DeserializeDevices(nullptr,nullptr,deviceString.c_str());

		const bool accurateSectorTiming=key.getBool("Disk: Accurate sector timing",simulator.GetDiskInterface(0).IsAccurateSectorTimingEnabled());
		for(int i=0;i<15;++i) {
			ATDiskEmulator& disk=simulator.GetDiskDrive(i);
			disk.SetEmulationMode((ATDiskEmulationMode)key.getEnumInt("Disk: Emulation mode",kATDiskEmulationModeCount,disk.GetEmulationMode()));

			ATDiskInterface& diskInterface=simulator.GetDiskInterface(i);
			diskInterface.SetAccurateSectorTimingEnabled(accurateSectorTiming);
		}
	}
}
