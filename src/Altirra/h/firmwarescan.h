//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2008-2014 Avery Lee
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

#ifndef f_AT_FIRMWARESCAN_H
#define f_AT_FIRMWARESCAN_H

#include "firmwaredetect.h"

struct ATFirmwareScanEntry {
	ATFirmwareInfo mInfo;
	ATSpecificFirmwareType mSpecificType = kATSpecificFirmwareType_None;
};

struct ATFirmwareScanResult {
	vdvector<ATFirmwareScanEntry> mEntries;
	bool mbComplete = false;
};

struct ATFirmwareScanApplyResult {
	bool mbApplied = false;
	uint32 mRecognized = 0;
	uint32 mExisting = 0;
	uint32 mAdded = 0;
	uint32 mSpecificAssignments = 0;
};

ATFirmwareScanResult ATScanFirmwareDirectory(const wchar_t *directory, const vdfunction<bool(uint32)>& progress = {});
ATFirmwareScanApplyResult ATApplyFirmwareScan(ATFirmwareManager& manager, const ATFirmwareScanResult& result);

#endif
