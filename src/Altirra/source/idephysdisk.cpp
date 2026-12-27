//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2012 Avery Lee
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

#include <algorithm>
#include <limits>
#include <at/atcore/propertyset.h>
#include <vd2/system/error.h>
#include <vd2/system/file.h>
#include "idephysdisk.h"

sint64 ATIDEGetPhysicalDiskSize(const wchar_t *path) {
	try {
		VDFile file(path, nsVDFile::kRead | nsVDFile::kDenyNone | nsVDFile::kOpenExisting);
		return ATIDEGetNativePhysicalDiskSize(file);
	} catch (const MyError&) {
		return -1;
	}
}

void ATCreateDeviceHardDiskPhysical(const ATPropertySet& pset, IATDevice **dev);

extern const ATDeviceDefinition g_ATDeviceDefIDEPhysDisk = { "hdphysdisk", "harddisk", L"Hard disk image (physical disk)", ATCreateDeviceHardDiskPhysical };

ATIDEPhysicalDisk::ATIDEPhysicalDisk() = default;

ATIDEPhysicalDisk::~ATIDEPhysicalDisk() {
	Shutdown();
}

int ATIDEPhysicalDisk::AddRef() {
	return ATDevice::AddRef();
}

int ATIDEPhysicalDisk::Release() {
	return ATDevice::Release();
}

void *ATIDEPhysicalDisk::AsInterface(uint32 iid) {
	switch(iid) {
		case IATBlockDevice::kTypeID: return static_cast<IATBlockDevice *>(this);
		default:
			return ATDevice::AsInterface(iid);
	}
}

void ATIDEPhysicalDisk::GetDeviceInfo(ATDeviceInfo& info) {
	info.mpDef = &g_ATDeviceDefIDEPhysDisk;
}

void ATIDEPhysicalDisk::GetSettings(ATPropertySet& settings) {
	settings.SetString("path", mPath.c_str());
}

bool ATIDEPhysicalDisk::SetSettings(const ATPropertySet& settings) {
	return false;
}

ATBlockDeviceGeometry ATIDEPhysicalDisk::GetGeometry() const {
	return ATBlockDeviceGeometry();
}

uint32 ATIDEPhysicalDisk::GetSerialNumber() const {
	return VDHashString32I(mPath.c_str());
}

void ATIDEPhysicalDisk::Init(const wchar_t *path) {
	Shutdown();

	mPath = path;
	try {
		mDisk.open(path, nsVDFile::kRead | nsVDFile::kDenyNone | nsVDFile::kOpenExisting | nsVDFile::kRandomAccess);
		const sint64 bytes = ATIDEGetNativePhysicalDiskSize(mDisk);
		if (bytes < 512 || (uint64)bytes / 512 > std::numeric_limits<uint32>::max())
			throw MyError("Physical disk size is outside the supported 512-byte sector range.");
		mSectorCount = (uint32)((uint64)bytes / 512);
	} catch (...) {
		Shutdown();
		throw;
	}
}

void ATIDEPhysicalDisk::Shutdown() {
	mDisk.closeNT();
	mSectorCount = 0;
}

void ATIDEPhysicalDisk::Flush() {
}

void ATIDEPhysicalDisk::ReadSectors(void *data, uint32 lba, uint32 n) {
	if (!mDisk.isOpen() || lba > mSectorCount || n > mSectorCount - lba)
		throw MyError("Physical disk read is outside the available sector range.");
	if (!n) return;
	mDisk.seek((sint64)lba << 9);
	while (n) {
		const uint32 sectors = std::min<uint32>(n, 32);
		uint32 bytes = sectors * 512;
		while (bytes) {
			const long actual = mDisk.readData(data, bytes);
			if (!actual) throw MyError("Unexpected end of physical disk.");
			data = (char *)data + actual;
			bytes -= (uint32)actual;
		}
		n -= sectors;
	}
}

void ATIDEPhysicalDisk::WriteSectors(const void *data, uint32 lba, uint32 n) {
}
