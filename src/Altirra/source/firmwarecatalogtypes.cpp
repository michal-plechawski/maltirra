//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2014 Avery Lee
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

#include "firmwarecatalogtypes.h"

namespace {
	static const ATFirmwareCategoryEntry kFirmwareCategories[] {
		{
			L"Computer",
			{
				{ kATFirmwareType_Kernel800_OSA, L"400/800 OS-A" },
				{ kATFirmwareType_Kernel800_OSB, L"400/800 OS-B" },
				{ kATFirmwareType_Kernel1200XL, L"1200XL OS" },
				{ kATFirmwareType_KernelXL, L"XL/XE OS" },
				{ kATFirmwareType_KernelXEGS, L"XEGS OS" },
				{ kATFirmwareType_Game, L"XEGS Game" },
				{ kATFirmwareType_1400XLHandler, L"1400XL Handler", L"1400XL/XLD Handler" },
				{ kATFirmwareType_1450XLDiskHandler, L"1450XLD Disk Handler" },
				{ kATFirmwareType_1450XLDiskController, L"1450XLD Disk Controller" },
				{ kATFirmwareType_1450XLTONGDiskController, L"\"TONG\" Disk Controller", L"1450XLD \"TONG\" Disk Controller" },
				{ kATFirmwareType_Kernel5200, L"5200 OS" },
				{ kATFirmwareType_Basic, L"BASIC", L"Internal BASIC (XL/XE/XEGS)" },
			}
		},
		{
			L"Printers",
			{
				{ kATFirmwareType_820, L"820", L"820 40-Column Printer Firmware" },
				{ kATFirmwareType_1025, L"1025", L"1025 80-Column Printer Firmware" },
				{ kATFirmwareType_1029, L"1029", L"1029 80-Column Printer Firmware" },
			}
		},
		{
			L"Disk Drives",
			{
				{ kATFirmwareType_810, L"810", L"810 Disk Drive Firmware" },
				{ kATFirmwareType_Happy810, L"Happy 810", L"Happy 810 Disk Drive Firmware" },
				{ kATFirmwareType_810Archiver, L"810 Archiver", L"810 Archiver Disk Drive Firmware" },
				{ kATFirmwareType_810Turbo, L"810 Turbo", L"810 Turbo Disk Drive Firmware" },
				{ kATFirmwareType_815, L"815", L"815 Disk Drive Firmware" },
				{ kATFirmwareType_1050, L"1050", L"1050 Disk Drive Firmware" },
				{ kATFirmwareType_1050Duplicator, L"1050 Duplicator", L"1050 Duplicator Disk Drive Firmware" },
				{ kATFirmwareType_USDoubler, L"US Doubler", L"US Doubler Disk Drive Firmware" },
				{ kATFirmwareType_Speedy1050, L"Speedy 1050", L"Speedy 1050 Disk Drive Firmware" },
				{ kATFirmwareType_Happy1050, L"Happy 1050", L"Happy 1050 Disk Drive Firmware" },
				{ kATFirmwareType_SuperArchiver, L"Super Archiver", L"Super Archiver Disk Drive Firmware" },
				{ kATFirmwareType_TOMS1050, L"TOMS 1050", L"TOMS 1050 Disk Drive Firmware" },
				{ kATFirmwareType_Tygrys1050, L"Tygrys 1050", L"Tygrys 1050 Disk Drive Firmware" },
				{ kATFirmwareType_IndusGT, L"Indus GT", L"Indus GT Disk Drive Firmware" },
				{ kATFirmwareType_1050Turbo, L"1050 Turbo", L"1050 Turbo Disk Drive Firmware" },
				{ kATFirmwareType_1050TurboII, L"1050 Turbo II", L"1050 Turbo II Disk Drive Firmware" },
				{ kATFirmwareType_ISPlate, L"I.S. Plate", L"I.S. Plate Disk Drive Firmware" },
				{ kATFirmwareType_XF551, L"XF551", L"XF551 Disk Drive Firmware" },
				{ kATFirmwareType_ATR8000, L"ATR8000", L"ATR8000 Disk Drive Firmware" },
				{ kATFirmwareType_Percom, L"PERCOM RFD", L"PERCOM RFD Disk Drive Firmware" },
				{ kATFirmwareType_PercomAT, L"PERCOM AT-88", L"PERCOM AT-88 Disk Drive Firmware" },
				{ kATFirmwareType_PercomATSPD, L"PERCOM AT88-SPD", L"PERCOM AT88-SPD Disk Drive Firmware" },
				{ kATFirmwareType_AMDC, L"Amdek AMDC", L"Amdek AMDC-I/II Disk Drive Firmware" },
				{ kATFirmwareType_SpeedyXF, L"Speedy XF", L"Speedy XF Disk Drive Firmware" },
			}
		},
		{
			L"Hardware",
			{
				{ kATFirmwareType_U1MB, L"Ultimate1MB" },
				{ kATFirmwareType_MyIDE2, L"MyIDE-II" },
				{ kATFirmwareType_SIDE, L"SIDE" },
				{ kATFirmwareType_SIDE2, L"SIDE 2" },
				{ kATFirmwareType_SIDE3, L"SIDE 3" },
				{ kATFirmwareType_KMKJZIDE, L"KMK/JZ IDE" },
				{ kATFirmwareType_KMKJZIDE2, L"KMK/JZ IDE 2 Main", L"KMK/JZ IDE 2 (IDEPlus) main" },
				{ kATFirmwareType_KMKJZIDE2_SDX, L"KMK/JZ IDE 2 SDX", L"KMK/JZ IDE 2 (IDEPlus) SDX" },
				{ kATFirmwareType_BlackBox, L"Black Box" },
				{ kATFirmwareType_BlackBoxFloppy, L"BB Floppy Board", L"Black Box Floppy Board" },
				{ kATFirmwareType_MIO, L"MIO" },
				{ kATFirmwareType_835, L"835", L"835 Modem Internal ROM Firmware" },
				{ kATFirmwareType_850, L"850", L"850 Interface Module" },
				{ kATFirmwareType_1030Firmware, L"1030 Download", L"1030 Modem Download Image" },
				{ kATFirmwareType_1030InternalROM, L"1030 Internal", L"1030 Modem Internal ROM Firmware" },
				{ kATFirmwareType_1030ExternalROM, L"1030 External", L"1030 Modem External ROM Firmware" },
				{ kATFirmwareType_RapidusFlash, L"Rapidus Flash", L"Rapidus Flash Firmware" },
				{ kATFirmwareType_RapidusCorePBI, L"Rapidus Core", L"Rapidus Core PBI Firmware" },
				{ kATFirmwareType_WarpOS, L"APE Warp+", L"APE Warp+ OS 32-in-1 Firmware" },
				{ kATFirmwareType_1090Firmware, L"1090 Firmware", L"1090 80-Column Video Card Firmware" },
				{ kATFirmwareType_1090Charset, L"1090 Charset", L"1090 80-Column Video Card Charset" },
				{ kATFirmwareType_Bit3Firmware, L"Bit3 Firmware", L"Bit 3 Full-View 80 Firmware" },
				{ kATFirmwareType_Bit3Charset, L"Bit3 Charset", L"Bit 3 Full-View 80 Charset" },
			}
		}
	};
}

vdspan<const ATFirmwareCategoryEntry> ATGetFirmwareCategories() {
	return kFirmwareCategories;
}

const wchar_t *ATTryGetFirmwareShortTypeName(ATFirmwareType type) {
	for(const auto& category : kFirmwareCategories) {
		for(const auto& entry : category.mEntries) {
			if(entry.mType == type)
				return entry.mpShortName;
		}
	}

	return nullptr;
}

const wchar_t *ATTryGetFirmwareLongTypeName(ATFirmwareType type) {
	for(const auto& category : kFirmwareCategories) {
		for(const auto& entry : category.mEntries) {
			if(entry.mType == type)
				return entry.mpLongName ? entry.mpLongName : entry.mpShortName;
		}
	}

	return nullptr;
}

const wchar_t *ATGetSpecificFirmwareLabel(ATSpecificFirmwareType type) {
	switch(type) {
		case kATSpecificFirmwareType_BASICRevA: return L"BASIC rev. A";
		case kATSpecificFirmwareType_BASICRevB: return L"BASIC rev. B";
		case kATSpecificFirmwareType_BASICRevC: return L"BASIC rev. C";
		case kATSpecificFirmwareType_OSA: return L"OS-A";
		case kATSpecificFirmwareType_OSB: return L"OS-B";
		case kATSpecificFirmwareType_XLOSr2: return L"XL/XE OS ver. 2";
		case kATSpecificFirmwareType_XLOSr4: return L"XL/XE/XEGS OS ver. 4";
		default: return nullptr;
	}
}
