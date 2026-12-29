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

#include <settingsmedia.h>
#include <vd2/system/refcount.h>
#include <at/atcore/media.h>
#include <at/atio/image.h>
#include <vd2/system/Error.h>
#include <vd2/system/registry.h>
#include <cassette.h>
#include <cartridge.h>
#include <disk.h>
#include <simulator.h>

namespace {

void SaveMountedMedia(ATSimulator& simulator, VDRegistryKey& rootKey) {
	VDRegistryKey key(rootKey, "Mounted Images", true);
	VDStringA name;
	VDStringW imageString;

	for(int i = 0; i < 15; ++i) {
		ATDiskEmulator& disk = simulator.GetDiskDrive(i);
		ATDiskInterface& diskIf = simulator.GetDiskInterface(i);
		name.sprintf("Disk %d", i);

		if (disk.IsEnabled() || diskIf.GetClientCount() > 1) {
			const wchar_t *path = diskIf.GetPath();
			const auto writeMode = diskIf.GetWriteMode();

			wchar_t mode = L'R';
			if (writeMode & kATMediaWriteMode_AllowWrite) {
				if (writeMode & kATMediaWriteMode_AutoFlush)
					mode = L'W';
				else
					mode = L'V';
			}

			if (path && diskIf.IsDiskBacked())
				imageString.sprintf(L"%c%ls", mode, path);
			else
				imageString.sprintf(L"%c", mode);

			key.setString(name.c_str(), imageString.c_str());
		} else {
			key.removeValue(name.c_str());
		}
	}

	for(uint32 cartUnit = 0; cartUnit < 2; ++cartUnit) {
		ATCartridgeEmulator *cart = simulator.GetCartridge(cartUnit);
		const wchar_t *cartPath = nullptr;
		int cartMode = 0;
		if (cart) {
			cartPath = cart->GetPath();
			cartMode = cart->GetMode();
		}

		VDStringA keyName;
		VDStringA keyNameMode;
		keyName.sprintf("Cartridge %u", cartUnit);
		keyNameMode.sprintf("Cartridge %u Mode", cartUnit);

		if (cartPath && *cartPath) {
			key.setString(keyName.c_str(), cartPath);
			key.setInt(keyNameMode.c_str(), cartMode);
		} else if (cartMode == kATCartridgeMode_SuperCharger3D) {
			key.setString(keyName.c_str(), "special:sc3d");
			key.removeValue(keyNameMode.c_str());
		} else {
			key.removeValue(keyName.c_str());
			key.removeValue(keyNameMode.c_str());
		}
	}

	auto& cassette = simulator.GetCassette();
	if (cassette.IsImagePersistent() && *cassette.GetPath())
		key.setString("Cassette", cassette.GetPath());
	else
		key.removeValue("Cassette");

	key.removeValue("IDE: Hardware mode");
	key.removeValue("IDE: Hardware mode 2");
	key.removeValue("IDE: Image path");
	key.removeValue("IDE: Write enabled");
	key.removeValue("IDE: Image cylinders");
	key.removeValue("IDE: Image heads");
	key.removeValue("IDE: Image sectors per track");
}

void LoadMountedMedia(ATSimulator& simulator, VDRegistryKey& rootKey) {
	VDRegistryKey key(rootKey, "Mounted Images", false);
	VDStringA name;
	VDStringW imageString;

	for(int i = 0; i < 15; ++i) {
		name.sprintf("Disk %d", i);

		ATDiskEmulator& disk = simulator.GetDiskDrive(i);
		ATDiskInterface& diskIf = simulator.GetDiskInterface(i);
		if (key.getString(name.c_str(), imageString) && !imageString.empty()) {
			const wchar_t mode = imageString[0];
			ATMediaWriteMode writeMode;

			if (mode == L'V')
				writeMode = kATMediaWriteMode_VRW;
			else if (mode == L'R')
				writeMode = kATMediaWriteMode_RO;
			else if (mode == L'W')
				writeMode = kATMediaWriteMode_RW;
			else if (mode == L'S')
				writeMode = kATMediaWriteMode_VRWSafe;
			else
				continue;

			if (imageString.size() > 1) {
				try {
					if (wcschr(imageString.c_str(), L'*')) {
						diskIf.LoadDisk(imageString.c_str() + 1);

						if (diskIf.GetClientCount() < 2)
							disk.SetEnabled(true);
					} else {
						ATImageLoadContext ctx;
						ctx.mLoadType = kATImageType_Disk;
						ctx.mLoadIndex = i;
						simulator.Load(imageString.c_str() + 1, writeMode, &ctx);
					}
				} catch(const MyError&) {
				}
			} else {
				diskIf.SetWriteMode(writeMode);
				if (diskIf.GetClientCount() < 2)
					disk.SetEnabled(true);
			}
		} else {
			diskIf.UnloadDisk();
			disk.SetEnabled(false);
		}
	}

	const bool is5200 = simulator.GetHardwareMode() == kATHardwareMode_5200;
	for(uint32 cartUnit = 0; cartUnit < 2; ++cartUnit) {
		VDStringA keyName;
		VDStringA keyNameMode;
		keyName.sprintf("Cartridge %u", cartUnit);
		keyNameMode.sprintf("Cartridge %u Mode", cartUnit);
		const bool need5200Default = is5200 && !cartUnit;

		if (key.getString(keyName.c_str(), imageString)) {
			const int cartMode = key.getInt(keyNameMode.c_str(), 0);
			try {
				ATCartLoadContext cartLoadCtx = {};
				cartLoadCtx.mbReturnOnUnknownMapper = false;
				cartLoadCtx.mCartMapper = cartMode;

				if (imageString == L"special:sc3d")
					simulator.LoadNewCartridge(kATCartridgeMode_SuperCharger3D);
				else if (imageString == L"special:basic")
					simulator.LoadCartridgeBASIC();
				else
					simulator.LoadCartridge(cartUnit, imageString.c_str(), &cartLoadCtx);
			} catch(const MyError&) {
				if (need5200Default)
					simulator.LoadCartridge5200Default();
			}
		} else if (need5200Default) {
			simulator.LoadCartridge5200Default();
		} else {
			simulator.UnloadCartridge(cartUnit);
		}
	}

	try {
		auto& cassette = simulator.GetCassette();
		VDStringW cassettePath;
		key.getString("Cassette", cassettePath);

		if (!cassettePath.empty()) {
			ATImageLoadContext ctx {};
			ctx.mLoadType = kATImageType_Tape;
			simulator.Load(cassettePath.c_str(), kATMediaWriteMode_VRW, &ctx);
		} else
			cassette.Unload();
	} catch(const MyError&) {
	}
}

}

void ATSettingsExchangeMountedMedia(ATSimulator& simulator, bool write, VDRegistryKey& key) {
	if (write)
		SaveMountedMedia(simulator, key);
	else
		LoadMountedMedia(simulator, key);
}
