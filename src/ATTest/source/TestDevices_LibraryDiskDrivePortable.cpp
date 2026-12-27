// Contracts for the original library disk-drive factory through the real
// simulator, OS SIOV and ATR image implementation.

#include <array>
#include <algorithm>
#include <cstdlib>
#include <vector>

#include <at/atcore/device.h>
#include <at/atcore/deviceparent.h>
#include <at/atcore/devicesio.h>
#include <at/atcore/propertyset.h>
#include <at/atcore/scheduler.h>
#include <at/atcore/ksyms.h>
#include <at/atio/diskimage.h>
#include <at/attest/portabletest.h>
#include <devicemanager.h>
#include "diskinterfaceportablefixture.h"
#include "siomanagerportablefixture.h"
#include "sioguestportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefDiskDrive;

namespace {

using DiskBytes = std::vector<uint8>;

struct ATRMedia {
	DiskInterfaceSandbox files;
	VDStringW path = files.File(L"drive.atr");

	ATRMedia(uint32 sectorSize = 128) {
		vdrefptr<IATDiskImage> image;
		ATCreateDiskImage(720, 3, sectorSize, ~image);
		for (uint32 sector = 0; sector < image->GetVirtualSectorCount(); ++sector) {
			DiskBytes data(image->GetSectorSize(sector));
			for (uint32 i = 0; i < data.size(); ++i)
				data[i] = uint8(0x31 + sector * 7 + i * 13);
			if (!image->WriteVirtualSector(sector, data.data(), static_cast<uint32>(data.size())))
				std::abort();
		}
		image->Save(path.c_str(), kATDiskImageFormat_ATR);
	}

	DiskBytes Read(uint32 sector) const {
		vdrefptr<IATDiskImage> image;
		ATLoadDiskImage(path.c_str(), ~image);
		DiskBytes data(image->GetSectorSize(sector));
		image->ReadVirtualSector(sector, data.data(), static_cast<uint32>(data.size()));
		return data;
	}
};

struct MountedDrive {
	ATSimulatorTest::Machine machine;
	VDStringW mPath;
	bool mbWritable = false;
	IATDevice *device = nullptr;
	IATDeviceSIO *sio = nullptr;
	IATDeviceScheduling *scheduling = nullptr;

	MountedDrive(const wchar_t *path, bool writable) : mPath(path), mbWritable(writable) {}

	bool Boot() {
		if (!machine.BootReady())
			return false;
		ATPropertySet settings;
		settings.SetString("path", mPath.c_str());
		settings.SetBool("writable", mbWritable);
		device = machine.sim->GetDeviceManager()->AddDevice(&g_ATDeviceDefDiskDrive, settings);
		if (device) {
			sio = static_cast<IATDeviceSIO *>(device->AsInterface(IATDeviceSIO::kTypeID));
			scheduling = static_cast<IATDeviceScheduling *>(device->AsInterface(IATDeviceScheduling::kTypeID));
		}
		return device != nullptr;
	}
	bool SIO(uint8 command, uint8 mode, uint16 len, uint16 sector = 1) {
		return ATSIOGuestTest::GuestSIO(machine, 0x31, command, mode, len,
			static_cast<uint8>(sector), static_cast<uint8>(sector >> 8));
	}
	void SetBuffer(const DiskBytes& bytes) {
		for (size_t i = 0; i < bytes.size(); ++i)
			machine.sim->DebugGlobalWriteByte(0x4000 + static_cast<uint32>(i), bytes[i]);
	}
	DiskBytes GetBuffer(uint32 len) const {
		DiskBytes bytes(len);
		for (uint32 i = 0; i < len; ++i)
			bytes[i] = machine.sim->DebugReadByte(0x4000 + i);
		return bytes;
	}
	void Remove() {
		if (device) {
			machine.sim->GetDeviceManager()->RemoveDevice(device);
			device = nullptr;
			sio = nullptr;
			scheduling = nullptr;
		}
	}
};

struct AcceleratedDrive {
	std::unique_ptr<SIOPortableFixture> bus = std::make_unique<SIOPortableFixture>();
	vdrefptr<IATDevice> device;
	IATDeviceSIO *sio = nullptr;
	IATDeviceScheduling *scheduling = nullptr;

	explicit AcceleratedDrive(const wchar_t *path) {
		ATPropertySet settings;
		settings.SetString("path", path);
		settings.SetBool("writable", true);
		g_ATDeviceDefDiskDrive.mpFactoryFn(settings, ~device);
		device->SetSettings(settings);
		device->Init();
		sio = static_cast<IATDeviceSIO *>(device->AsInterface(IATDeviceSIO::kTypeID));
		scheduling = static_cast<IATDeviceScheduling *>(device->AsInterface(IATDeviceScheduling::kTypeID));
		scheduling->InitScheduling(&bus->mMachine.mChips.mVideo.mScheduler, &bus->mMachine.mSlowScheduler);
		sio->InitSIO(&bus->mManager);
		device->ColdReset();
		bus->mManager.SetDiskSIOAccelEnabled(true);
		bus->mManager.SetOtherSIOAccelEnabled(true);
	}
	~AcceleratedDrive() {
		if (device) {
			device->Shutdown();
			device->SetManager(nullptr);
		}
	}

	bool Request(uint8 command, uint8 mode, uint16 len, uint16 sector) {
		auto request = bus->Request(0x31, mode, len);
		request.mCommand = command;
		request.mAUX[0] = static_cast<uint8>(sector);
		request.mAUX[1] = static_cast<uint8>(sector >> 8);
		return bus->mManager.TryAccelRequest(request, false);
	}
	DiskBytes ReadLive(uint16 sector, uint16 length = 128) {
		if (!Request(0x52, 0x40, length, sector) || bus->Mem(ATKernelSymbols::DSTATS) != 1)
			return {};
		DiskBytes bytes(length);
		for (uint32 i = 0; i < bytes.size(); ++i)
			bytes[i] = bus->Mem(static_cast<uint16>(0x4000 + i));
		return bytes;
	}
	DiskBytes ReceiveWrite(const DiskBytes& payload, bool validChecksum) {
		for (uint8 byte : payload) {
			bus->Tick(1);
			bus->mManager.PokeyWriteSIO(byte, false, 94, bus->mMachine.mChips.mVideo.mScheduler.GetTick64(), false, false);
		}
		const uint8 checksum = ATComputeSIOChecksum(payload.data(), static_cast<uint32>(payload.size())) ^ uint8(!validChecksum);
		bus->Tick(1);
		bus->mManager.PokeyWriteSIO(checksum, false, 94, bus->mMachine.mChips.mVideo.mScheduler.GetTick64(), false, false);
		return bus->Collect(10000);
	}
};

}

bool ATTestLibraryDiskDriveFactoryAndSettings(ATPortableTestContext& context) {
	ATRMedia media;
	MountedDrive drive(media.path.c_str(), false);
	AT_PORTABLE_TEST_ASSERT(context, drive.Boot() && drive.device && drive.sio && drive.scheduling);
	ATDeviceInfo info {};
	drive.device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef == &g_ATDeviceDefDiskDrive);
	ATPropertySet settings;
	drive.device->GetSettings(settings);
	AT_PORTABLE_TEST_ASSERT(context, VDStringW(settings.GetString("path", L"")) == media.path);
	AT_PORTABLE_TEST_ASSERT(context, !settings.GetBool("writable", true) && settings.GetUint32("index", 99) == 0);
	AT_PORTABLE_TEST_ASSERT(context, drive.SIO(0x53, 0x40, 4));
	AT_PORTABLE_TEST_ASSERT(context, (drive.GetBuffer(4)[0] & 0x08) != 0); // read-only status bit
	return true;
}

bool ATTestLibraryDiskDriveReadAndWrite(ATPortableTestContext& context) {
	ATRMedia media;
	MountedDrive drive(media.path.c_str(), true);
	AT_PORTABLE_TEST_ASSERT(context, drive.Boot() && drive.device);
	AT_PORTABLE_TEST_ASSERT(context, drive.SIO(0x52, 0x40, 128, 4));
	AT_PORTABLE_TEST_ASSERT(context, drive.GetBuffer(128) == media.Read(3));

	DiskBytes replacement(128);
	for (uint32 i = 0; i < replacement.size(); ++i)
		replacement[i] = uint8(0xE7 ^ i * 19);
	drive.SetBuffer(replacement);
	AT_PORTABLE_TEST_ASSERT(context, drive.SIO(0x50, 0x80, 128, 4)); // put, no verify
	AT_PORTABLE_TEST_ASSERT(context, drive.SIO(0x52, 0x40, 128, 4));
	AT_PORTABLE_TEST_ASSERT(context, drive.GetBuffer(128) == replacement);
	drive.Remove(); // Shutdown flushes the writable ATR.
	AT_PORTABLE_TEST_ASSERT(context, media.Read(3) == replacement);

	MountedDrive reloaded(media.path.c_str(), true);
	AT_PORTABLE_TEST_ASSERT(context, reloaded.Boot() && reloaded.SIO(0x52, 0x40, 128, 4));
	AT_PORTABLE_TEST_ASSERT(context, reloaded.GetBuffer(128) == replacement);
	return true;
}

bool ATTestLibraryDiskDriveReadOnlyAndBounds(ATPortableTestContext& context) {
	ATRMedia media;
	MountedDrive drive(media.path.c_str(), false);
	AT_PORTABLE_TEST_ASSERT(context, drive.Boot() && drive.device);
	const auto before = media.Read(2);
	DiskBytes replacement(128, 0xA6);
	drive.SetBuffer(replacement);
	AT_PORTABLE_TEST_ASSERT(context, !drive.SIO(0x50, 0x80, 128, 3));
	AT_PORTABLE_TEST_ASSERT(context, media.Read(2) == before);
	AT_PORTABLE_TEST_ASSERT(context, !drive.SIO(0x52, 0x40, 128, 0));
	AT_PORTABLE_TEST_ASSERT(context, !drive.SIO(0x52, 0x40, 128, 721));
	return true;
}

bool ATTestLibraryDiskDriveWritePERCOMRoundTrip(ATPortableTestContext& context) {
	ATRMedia media;
	MountedDrive drive(media.path.c_str(), true);
	AT_PORTABLE_TEST_ASSERT(context, drive.Boot() && drive.device);
	DiskBytes percom {40, 1, 0, 18, 0, 0, 1, 0, 0xFF, 0, 0, 0};
	drive.SetBuffer(percom);
	AT_PORTABLE_TEST_ASSERT(context, drive.SIO(0x4F, 0x80, 12));
	AT_PORTABLE_TEST_ASSERT(context, drive.SIO(0x4E, 0x40, 12));
	const auto returned = drive.GetBuffer(12);
	AT_PORTABLE_TEST_ASSERT(context, returned == percom);
	AT_PORTABLE_TEST_ASSERT(context, drive.SIO(0x53, 0x40, 4));
	AT_PORTABLE_TEST_ASSERT(context, (drive.GetBuffer(4)[0] & 0x60) == 0x20);
	return true;
}

bool ATTestLibraryDiskDriveEmptyPathUnmount(ATPortableTestContext& context) {
	ATRMedia media;
	MountedDrive drive(media.path.c_str(), true);
	AT_PORTABLE_TEST_ASSERT(context, drive.Boot() && drive.device);
	ATPropertySet settings;
	drive.device->GetSettings(settings);
	settings.SetString("path", L"");
	bool unmounted = false;
	try { unmounted = drive.device->SetSettings(settings); } catch (...) {}
	AT_PORTABLE_TEST_ASSERT(context, unmounted);
	ATPropertySet after;
	drive.device->GetSettings(after);
	AT_PORTABLE_TEST_ASSERT(context, after.GetString("path", L"x")[0] == 0);
	AT_PORTABLE_TEST_ASSERT(context, drive.SIO(0x53, 0x40, 4));
	return true;
}

bool ATTestLibraryDiskDriveDefaultEmptyImage(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.BootReady());
	auto& manager = *machine.sim->GetDeviceManager();
	manager.AddDeviceDefinition(&g_ATDeviceDefDiskDrive);
	IATDevice *device = manager.AddDevice(&g_ATDeviceDefDiskDrive, ATPropertySet {});
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	AT_PORTABLE_TEST_ASSERT(context, !ATSIOGuestTest::GuestSIO(machine, 0x31, 0x52, 0x40, 128, 1, 0));
	AT_PORTABLE_TEST_ASSERT(context, !ATSIOGuestTest::GuestSIO(machine, 0x31, 0x50, 0x80, 128, 1, 0));
	return true;
}

bool ATTestLibraryDiskDriveEmptyWritableSettings(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.BootReady());
	auto& manager = *machine.sim->GetDeviceManager();
	manager.AddDeviceDefinition(&g_ATDeviceDefDiskDrive);
	ATPropertySet settings;
	settings.SetBool("writable", true);
	IATDevice *device = manager.AddDevice(&g_ATDeviceDefDiskDrive, settings);
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	return true;
}

bool ATTestLibraryDiskDriveAcceleratedShortWrite(ATPortableTestContext& context) {
	ATRMedia media;
	AcceleratedDrive drive(media.path.c_str());
	const auto before = media.Read(1);
	AT_PORTABLE_TEST_ASSERT(context, drive.ReadLive(2) == before);
	for (uint32 i = 0; i < 127; ++i)
		drive.bus->Mem(static_cast<uint16>(0x4000 + i), uint8(0xA3 + i * 7));
	const bool handled = drive.Request(0x50, 0x80, 127, 2);
	AT_PORTABLE_TEST_ASSERT(context, handled);
	AT_PORTABLE_TEST_ASSERT(context, drive.bus->Mem(ATKernelSymbols::DSTATS) != 1);
	AT_PORTABLE_TEST_ASSERT(context, drive.ReadLive(2) == before);
	return true;
}

bool ATTestLibraryDiskDriveFullOSSIORoundTrip(ATPortableTestContext& context) {
	ATRMedia media;
	MountedDrive drive(media.path.c_str(), true);
	AT_PORTABLE_TEST_ASSERT(context, drive.Boot() && drive.device);
	const auto before = media.Read(1);
	AT_PORTABLE_TEST_ASSERT(context, drive.SIO(0x52, 0x40, 128, 2));
	AT_PORTABLE_TEST_ASSERT(context, drive.GetBuffer(128) == before);
	return true;
}

bool ATTestLibraryDiskDriveSectorSizesAndWriteVerify(ATPortableTestContext& context) {
	for (uint16 size : {uint16(128), uint16(256)}) {
		ATRMedia media(size);
		AcceleratedDrive drive(media.path.c_str());
		AT_PORTABLE_TEST_ASSERT(context, drive.ReadLive(1) == media.Read(0));
		AT_PORTABLE_TEST_ASSERT(context, drive.ReadLive(4, size) == media.Read(3));
		DiskBytes replacement(size);
		for (uint32 i = 0; i < size; ++i) {
			replacement[i] = uint8(i * 11 + 0x71);
			drive.bus->Mem(uint16(0x4000 + i), replacement[i]);
		}
		AT_PORTABLE_TEST_ASSERT(context, drive.Request(0x57, 0x80, size, 4) && drive.bus->Mem(ATKernelSymbols::DSTATS) == 1);
		AT_PORTABLE_TEST_ASSERT(context, drive.ReadLive(4, size) == replacement);
		AT_PORTABLE_TEST_ASSERT(context, drive.ReadLive(1) == media.Read(0));
	}
	return true;
}

bool ATTestLibraryDiskDriveShortPERCOMPreservesState(ATPortableTestContext& context) {
	ATRMedia media;
	AcceleratedDrive drive(media.path.c_str());
	const DiskBytes percom {40,1,0,18,0,0,1,0,0xFF,0,0,0};
	for (uint32 i = 0; i < percom.size(); ++i) drive.bus->Mem(uint16(0x4000 + i), percom[i]);
	AT_PORTABLE_TEST_ASSERT(context, drive.Request(0x4F, 0x80, 12, 0) && drive.bus->Mem(ATKernelSymbols::DSTATS) == 1);
	for (uint32 i = 0; i < 11; ++i) drive.bus->Mem(uint16(0x4000 + i), 0xA6);
	AT_PORTABLE_TEST_ASSERT(context, drive.Request(0x4F, 0x80, 11, 0) && drive.bus->Mem(ATKernelSymbols::DSTATS) != 1);
	AT_PORTABLE_TEST_ASSERT(context, drive.Request(0x4E, 0x40, 12, 0) && drive.bus->Mem(ATKernelSymbols::DSTATS) == 1);
	for (uint32 i = 0; i < percom.size(); ++i)
		AT_PORTABLE_TEST_ASSERT(context, drive.bus->Mem(uint16(0x4000 + i)) == percom[i]);
	return true;
}

bool ATTestLibraryDiskDriveBadChecksumDoesNotWrite(ATPortableTestContext& context) {
	ATRMedia media;
	AcceleratedDrive drive(media.path.c_str());
	const auto before = media.Read(3);
	AT_PORTABLE_TEST_ASSERT(context, drive.ReadLive(4) == before);
	drive.bus->ReceiveClock();
	drive.bus->Command(0x31, 0x50, 4, 0);
	AT_PORTABLE_TEST_ASSERT(context, (drive.bus->Collect(5000) == DiskBytes {'A'}));
	const auto reply = drive.ReceiveWrite(DiskBytes(128, 0xA6), false);
	AT_PORTABLE_TEST_ASSERT(context, std::find(reply.begin(), reply.end(), 'N') != reply.end() && std::find(reply.begin(), reply.end(), 'C') == reply.end());
	AT_PORTABLE_TEST_ASSERT(context, drive.ReadLive(4) == before);
	return true;
}

bool ATTestLibraryDiskDriveMediaChangeDuringWrite(ATPortableTestContext& context) {
	ATRMedia original, replacement(256);
	AcceleratedDrive drive(original.path.c_str());
	const auto before = replacement.Read(3);
	drive.bus->ReceiveClock();
	drive.bus->Command(0x31, 0x50, 4, 0);
	AT_PORTABLE_TEST_ASSERT(context, (drive.bus->Collect(5000) == DiskBytes {'A'}));
	ATPropertySet settings;
	drive.device->GetSettings(settings);
	settings.SetString("path", replacement.path.c_str());
	AT_PORTABLE_TEST_ASSERT(context, drive.device->SetSettings(settings));
	const auto reply = drive.ReceiveWrite(DiskBytes(128, 0xA6), true);
	AT_PORTABLE_TEST_ASSERT(context, std::find(reply.begin(), reply.end(), 'E') != reply.end() && std::find(reply.begin(), reply.end(), 'C') == reply.end());
	AT_PORTABLE_TEST_ASSERT(context, drive.ReadLive(4, 256) == before);
	return true;
}
