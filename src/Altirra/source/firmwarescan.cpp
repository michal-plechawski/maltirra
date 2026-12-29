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

#include <vd2/system/file.h>
#include <vd2/system/Error.h>
#include <vd2/system/filesys.h>
#include <utility>
#include "firmwaredetect.h"
#include "firmwarescan.h"

namespace {
	bool ReportProgress(const vdfunction<bool(uint32)>& progress, uint32 value) {
		return !progress || progress(value);
	}
}

ATFirmwareScanResult ATScanFirmwareDirectory(const wchar_t *directory, const vdfunction<bool(uint32)>& progress) {
	ATFirmwareScanResult result;
	if (!directory || !*directory)
		return result;

	if (!ReportProgress(progress, 0))
		return result;

	vdvector<VDStringW> paths;
	try {
		VDDirectoryIterator it(VDMakePath(directory, L"*.*").c_str());
		while(it.Next()) {
			if (!ReportProgress(progress, 0))
				return result;

			if (it.GetAttributes() & (kVDFileAttr_System | kVDFileAttr_Hidden))
				continue;

			if (it.IsDirectory() || !ATFirmwareAutodetectCheckSize(it.GetSize()))
				continue;

			paths.push_back(it.GetFullPath());
		}
	} catch(const MyError&) {
		return result;
	}

	if (!ReportProgress(progress, 10))
		return result;

	for(size_t i = 0; i < paths.size(); ++i) {
		const uint32 value = 10 + (uint32)((i * 90) / paths.size());
		if (!ReportProgress(progress, value))
			return result;

		try {
			VDFile file(paths[i].c_str());
			const sint64 size = file.size();
			if (!ATFirmwareAutodetectCheckSize(size))
				continue;

			const uint32 size32 = (uint32)size;
			vdblock<char> data(size32);
			file.read(data.data(), (long)data.size());

			ATFirmwareInfo info {};
			ATSpecificFirmwareType specificType = kATSpecificFirmwareType_None;
			sint32 knownFirmwareIndex = -1;
			if (ATFirmwareAutodetect(data.data(), size32, info, specificType, knownFirmwareIndex) != ATFirmwareDetection::SpecificImage)
				continue;

			info.mId = ATGetFirmwareIdFromPath(paths[i].c_str());
			info.mPath = paths[i];
			result.mEntries.emplace_back(ATFirmwareScanEntry {std::move(info), specificType});
		} catch(const MyError&) {
		}
	}

	if (!ReportProgress(progress, 100))
		return result;

	result.mbComplete = true;
	return result;
}

ATFirmwareScanApplyResult ATApplyFirmwareScan(ATFirmwareManager& manager, const ATFirmwareScanResult& result) {
	ATFirmwareScanApplyResult applyResult;
	if (!result.mbComplete)
		return applyResult;

	applyResult.mbApplied = true;
	applyResult.mRecognized = (uint32)result.mEntries.size();
	for(const ATFirmwareScanEntry& entry : result.mEntries) {
		ATFirmwareInfo existingInfo {};
		const bool existing = manager.GetFirmwareInfo(entry.mInfo.mId, existingInfo);
		if (existing)
			++applyResult.mExisting;

		if (entry.mSpecificType != kATSpecificFirmwareType_None && !manager.GetSpecificFirmware(entry.mSpecificType)) {
			manager.SetSpecificFirmware(entry.mSpecificType, entry.mInfo.mId);
			++applyResult.mSpecificAssignments;
		}

		if (!existing) {
			manager.AddFirmware(entry.mInfo);
			++applyResult.mAdded;
		}
	}

	return applyResult;
}
