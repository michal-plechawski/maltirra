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

#include <stdafx.h>
#include <vd2/system/error.h>
#include <vd2/system/file.h>
#include <vd2/system/filesys.h>
#include <vd2/system/thread.h>
#include <vd2/Dita/services.h>
#include <at/atcore/progress.h>
#include <at/atnativeui/dialog.h>
#include "firmwaremanager.h"
#include "firmwaredetect.h"
#include "firmwarescan.h"

void ATUIScanForFirmware(VDGUIHandle hParent, ATFirmwareManager& fwmgr) {
	const VDStringW& path = VDGetDirectory('FMWR', hParent, L"Select folder to scan for firmware");

	if (path.empty())
		return;

	ATProgress progress;
	progress.InitF(100, NULL, L"Scanning for firmware");
	ATFirmwareScanResult result = ATScanFirmwareDirectory(path.c_str(), [&progress](uint32 value) {
		progress.Update(value);
		return true;
	});

	progress.Shutdown();
	const auto summary = ATApplyFirmwareScan(fwmgr, result);
	if (!summary.mbApplied)
		return;

	VDStringW message;
	message.sprintf(L"Firmware images recognized: %u (%u already present)", summary.mRecognized, summary.mExisting);
	VDDialogFrameW32::ShowInfo(hParent, message.c_str(), L"Altirra Info");
}
