//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2022 Avery Lee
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
//	You should have received a copy of the GNU General Public License along
//	with this program; if not, see <http://www.gnu.org/licenses/>.

#include "firmwarecompatibility.h"

ATHardwareMode ATGetKernelFirmwareHardwareMode(ATHardwareMode currentMode, ATFirmwareType firmwareType) {
	if ((uint32)currentMode >= kATHardwareModeCount)
		return currentMode;

	switch(firmwareType) {
		case kATFirmwareType_Kernel1200XL:
			if (!kATHardwareModeTraits[currentMode].mbRunsXLOS)
				return kATHardwareMode_1200XL;
			break;

		case kATFirmwareType_KernelXL:
			if (!kATHardwareModeTraits[currentMode].mbRunsXLOS)
				return kATHardwareMode_800XL;
			break;

		case kATFirmwareType_KernelXEGS:
			if (!kATHardwareModeTraits[currentMode].mbRunsXLOS)
				return kATHardwareMode_XEGS;
			break;

		case kATFirmwareType_Kernel800_OSA:
		case kATFirmwareType_Kernel800_OSB:
			if (currentMode == kATHardwareMode_5200)
				return kATHardwareMode_800;
			break;

		case kATFirmwareType_Kernel5200:
			return kATHardwareMode_5200;

		default:
			break;
	}

	return currentMode;
}

ATMemoryMode ATGetKernelFirmwareMemoryMode(ATMemoryMode currentMode, ATFirmwareType firmwareType) {
	if (firmwareType != kATFirmwareType_KernelXL && firmwareType != kATFirmwareType_Kernel1200XL)
		return currentMode;

	switch(currentMode) {
		case kATMemoryMode_8K:
		case kATMemoryMode_24K:
		case kATMemoryMode_32K:
		case kATMemoryMode_40K:
		case kATMemoryMode_48K:
		case kATMemoryMode_52K:
			return kATMemoryMode_64K;

		default:
			return currentMode;
	}
}
