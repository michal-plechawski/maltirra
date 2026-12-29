//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2010 Avery Lee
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

#include "firmwareselection.h"

#include <algorithm>

namespace {

void AddAutoselectEntry(vdvector<ATFirmwareInfo>& firmwareList, vdfastvector<const ATFirmwareInfo *>& sortedFirmwareList) {
	ATFirmwareInfo& autoselect = *firmwareList.insert_as(firmwareList.begin(), ATFirmwareInfo());
	autoselect.mId = 0;
	autoselect.mbVisible = true;
	autoselect.mbAutoselect = false;
	autoselect.mName = L"[Autoselect]";

	sortedFirmwareList.push_back(&autoselect);
}

void SortFirmwareNames(vdfastvector<const ATFirmwareInfo *>& sortedFirmwareList) {
	std::sort(sortedFirmwareList.begin() + 1, sortedFirmwareList.end(),
		[](const ATFirmwareInfo *x, const ATFirmwareInfo *y) { return x->mName.comparei(y->mName) < 0; });
}

}

void ATBuildKernelFirmwareList(const ATFirmwareManager& manager, ATHardwareMode hwmode, vdvector<ATFirmwareInfo>& firmwareList, vdfastvector<const ATFirmwareInfo *>& sortedFirmwareList) {
	sortedFirmwareList.clear();
	manager.GetFirmwareList(firmwareList);
	AddAutoselectEntry(firmwareList, sortedFirmwareList);

	if ((uint32)hwmode >= kATHardwareModeCount)
		return;

	for(const ATFirmwareInfo& fwi : vdspan(firmwareList).subspan(1)) {
		if (!fwi.mbVisible)
			continue;

		switch(fwi.mType) {
			case kATFirmwareType_Kernel800_OSA:
			case kATFirmwareType_Kernel800_OSB:
				if (hwmode == kATHardwareMode_5200)
					continue;
				break;

			case kATFirmwareType_KernelXL:
			case kATFirmwareType_KernelXEGS:
			case kATFirmwareType_Kernel1200XL:
				if (!kATHardwareModeTraits[hwmode].mbRunsXLOS)
					continue;
				break;

			case kATFirmwareType_Kernel5200:
				if (hwmode != kATHardwareMode_5200)
					continue;
				break;

			default:
				continue;
		}

		sortedFirmwareList.push_back(&fwi);
	}

	SortFirmwareNames(sortedFirmwareList);
}

void ATBuildBASICFirmwareList(const ATFirmwareManager& manager, vdvector<ATFirmwareInfo>& firmwareList, vdfastvector<const ATFirmwareInfo *>& sortedFirmwareList) {
	sortedFirmwareList.clear();
	manager.GetFirmwareList(firmwareList);
	AddAutoselectEntry(firmwareList, sortedFirmwareList);

	for(const ATFirmwareInfo& fwi : vdspan(firmwareList).subspan(1)) {
		if (fwi.mbVisible && fwi.mType == kATFirmwareType_Basic)
			sortedFirmwareList.push_back(&fwi);
	}

	SortFirmwareNames(sortedFirmwareList);
}
