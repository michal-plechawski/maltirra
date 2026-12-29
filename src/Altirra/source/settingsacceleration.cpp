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

#include <settingsacceleration.h>
#include <at/atcore/enumparse.h>
#include <at/atio/cassetteimage.h>
#include <vd2/system/Error.h>
#include <vd2/system/registry.h>
#include <cassette.h>
#include <simulator.h>

void ATSettingsExchangeAcceleration(ATSimulator& simulator, bool write, VDRegistryKey& key, const ATSettingsAccelerationHost& host) {
	if (!host.mpGetEnhancedTextMode || !host.mpSetEnhancedTextMode)
		throw MyError("The acceleration settings exchange requires enhanced-text UI callbacks.");

	auto& cassette = simulator.GetCassette();

	if (write) {
		key.setBool("Cassette: SIO patch enabled", simulator.IsCassetteSIOPatchEnabled());
		key.setBool("Cassette: Auto-boot enabled", simulator.IsCassetteAutoBootEnabled());
		key.setBool("Cassette: Auto BASIC boot enabled", simulator.IsCassetteAutoBasicBootEnabled());
		key.setBool("Cassette: Auto-rewind enabled", simulator.IsCassetteAutoRewindEnabled());
		key.setBool("Cassette: Randomize start position", simulator.IsCassetteRandomizedStartEnabled());
		key.setString("Cassette: Turbo mode", ATEnumToString(cassette.GetTurboMode()));
		key.setString("Cassette: Polarity mode", ATEnumToString(cassette.GetPolarityMode()));
		key.setString("Cassette: Direct sense mode", ATEnumToString(cassette.GetDirectSenseMode()));
		key.setString("Cassette: Turbo decode mode", ATEnumToString(cassette.GetTurboDecodeAlgorithm()));
		key.setBool("Cassette: FSK speed compensation", cassette.GetFSKSpeedCompensationEnabled());
		key.setBool("Cassette: Crosstalk reduction", cassette.GetCrosstalkReductionEnabled());
		key.setBool("Cassette: VBI avoidance enabled", cassette.IsVBIAvoidanceEnabled());

		key.setBool("Kernel: Floating-point patch enabled", simulator.IsFPPatchEnabled());
		key.setBool("Kernel: Fast boot enabled", simulator.IsFastBootEnabled());

		key.setBool("Disk: SIO patch enabled", simulator.IsDiskSIOPatchEnabled());
		key.setBool("Disk: SIO override detection enabled", simulator.IsDiskSIOOverrideDetectEnabled());
		key.setBool("Disk: Burst transfers enabled", simulator.GetDiskBurstTransfersEnabled());

		key.setInt("Video: Enhanced text mode", host.mpGetEnhancedTextMode());

		const vdsize32& virtualScreenSize = simulator.GetVirtualScreenSize();
		key.setInt("Video: Virtual screen width", virtualScreenSize.w);
		key.setInt("Video: Virtual screen height", virtualScreenSize.h);

		key.setBool("Devices: CIO burst transfers enabled", simulator.GetDeviceCIOBurstTransfersEnabled());
		key.setBool("Devices: SIO burst transfers enabled", simulator.GetDeviceSIOBurstTransfersEnabled());

		for(char c : { 'H', 'P', 'R', 'T' }) {
			VDStringA name;
			name.sprintf("Devices: CIO %c: patch enabled", c);
			key.setBool(name.c_str(), simulator.GetCIOPatchEnabled(c));
		}

		key.setBool("Devices: SIO patch enabled", simulator.GetDeviceSIOPatchEnabled());

		key.setBool("Devices: Accelerate with SIO patch", simulator.IsSIOPatchEnabled());
		key.setBool("Devices: Accelerate with PBI patch", simulator.IsSIOPBIPatchEnabled());
		key.setBool("Devices: Use CIO PBI patch", simulator.IsCIOPBIPatchEnabled());
	} else {
		simulator.SetCassetteSIOPatchEnabled(key.getBool("Cassette: SIO patch enabled", simulator.IsCassetteSIOPatchEnabled()));
		simulator.SetCassetteAutoBootEnabled(key.getBool("Cassette: Auto-boot enabled", simulator.IsCassetteAutoBootEnabled()));
		simulator.SetCassetteAutoBasicBootEnabled(key.getBool("Cassette: Auto BASIC boot enabled", simulator.IsCassetteAutoBasicBootEnabled()));
		simulator.SetCassetteAutoRewindEnabled(key.getBool("Cassette: Auto-rewind enabled", simulator.IsCassetteAutoRewindEnabled()));
		simulator.SetCassetteRandomizedStartEnabled(key.getBool("Cassette: Randomize start position", simulator.IsCassetteRandomizedStartEnabled()));

		VDStringA turboMode;
		key.getString("Cassette: Turbo mode", turboMode);
		cassette.SetTurboMode(ATParseEnum<ATCassetteTurboMode>(turboMode).mValue);

		VDStringA polarityMode;
		key.getString("Cassette: Polarity mode", polarityMode);
		cassette.SetPolarityMode(ATParseEnum<ATCassettePolarityMode>(polarityMode).mValue);

		VDStringA turboDecodeMode;
		key.getString("Cassette: Turbo decode mode", turboDecodeMode);
		cassette.SetTurboDecodeAlgorithm(ATParseEnum<ATCassetteTurboDecodeAlgorithm>(turboDecodeMode).mValue);

		cassette.SetFSKSpeedCompensationEnabled(key.getBool("Cassette: FSK speed compensation", false));
		cassette.SetCrosstalkReductionEnabled(key.getBool("Cassette: Crosstalk reduction", false));

		VDStringA directSenseMode;
		key.getString("Cassette: Direct sense mode", directSenseMode);
		cassette.SetDirectSenseMode(ATParseEnum<ATCassetteDirectSenseMode>(directSenseMode).mValue);

		cassette.SetVBIAvoidanceEnabled(key.getBool("Cassette: VBI avoidance enabled", false));

		simulator.SetFPPatchEnabled(key.getBool("Kernel: Floating-point patch enabled", simulator.IsFPPatchEnabled()));
		simulator.SetFastBootEnabled(key.getBool("Kernel: Fast boot enabled", simulator.IsFastBootEnabled()));

		simulator.SetDiskSIOPatchEnabled(key.getBool("Disk: SIO patch enabled", simulator.IsDiskSIOPatchEnabled()));
		simulator.SetDiskSIOOverrideDetectEnabled(key.getBool("Disk: SIO override detection enabled", simulator.IsDiskSIOOverrideDetectEnabled()));
		simulator.SetDiskBurstTransfersEnabled(key.getBool("Disk: Burst transfers enabled", simulator.GetDiskBurstTransfersEnabled()));

		simulator.SetVirtualScreenSize(vdsize32(key.getInt("Video: Virtual screen width", 40), key.getInt("Video: Virtual screen height", 24)));

		host.mpSetEnhancedTextMode((ATUIEnhancedTextMode)key.getEnumInt("Video: Enhanced text mode", kATUIEnhancedTextModeCount, host.mpGetEnhancedTextMode()));

		simulator.SetDeviceCIOBurstTransfersEnabled(key.getBool("Devices: CIO burst transfers enabled", simulator.GetDeviceCIOBurstTransfersEnabled()));
		simulator.SetDeviceSIOBurstTransfersEnabled(key.getBool("Devices: SIO burst transfers enabled", simulator.GetDeviceSIOBurstTransfersEnabled()));

		for(char c : { 'H', 'P', 'R', 'T' }) {
			VDStringA name;
			name.sprintf("Devices: CIO %c: patch enabled", c);
			simulator.SetCIOPatchEnabled(c, key.getBool(name.c_str(), simulator.GetCIOPatchEnabled(c)));
		}

		simulator.SetDeviceSIOPatchEnabled(key.getBool("Devices: SIO patch enabled", simulator.GetDeviceSIOPatchEnabled()));
		// Preserve the original duplicate setter call for profile compatibility.
		simulator.SetDeviceSIOPatchEnabled(key.getBool("Devices: SIO patch enabled", simulator.GetDeviceSIOPatchEnabled()));

		simulator.SetSIOPatchEnabled(key.getBool("Devices: Accelerate with SIO patch", true));
		simulator.SetSIOPBIPatchEnabled(key.getBool("Devices: Accelerate with PBI patch", false));
		simulator.SetCIOPBIPatchEnabled(key.getBool("Devices: Use CIO PBI patch", false));
	}
}
