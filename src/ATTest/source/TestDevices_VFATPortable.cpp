// Portable contracts for the original read-only virtual FAT16/FAT32 devices.

#include <algorithm>
#include <array>
#include <cwchar>
#include <cstring>
#include <string>
#include <unordered_set>
#include <vector>

#include <at/atcore/blockdevice.h>
#include <at/atcore/device.h>
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <vd2/system/error.h>
#include "devicemanager.h"
#include "hostdeviceportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefBlockDevVFAT16;
extern const ATDeviceDefinition g_ATDeviceDefBlockDevVFAT32;

namespace {

using Bytes = std::vector<uint8>;

uint16 ReadLE16(const uint8 *p) {
	return uint16(p[0]) | (uint16(p[1]) << 8);
}

uint32 ReadLE32(const uint8 *p) {
	return uint32(p[0]) | (uint32(p[1]) << 8) | (uint32(p[2]) << 16) | (uint32(p[3]) << 24);
}

struct MountedVFAT {
	ATDeviceManager manager;
	IATDevice *device = nullptr;
	IATBlockDevice *disk = nullptr;
	IATBlockDeviceDynamic *dynamic = nullptr;

	MountedVFAT(const ATDeviceDefinition& definition, const wchar_t *path) {
		manager.Init();
		manager.AddDeviceDefinition(&definition);
		ATPropertySet settings;
		settings.SetString("path", path);
		device = manager.AddDevice(&definition, settings);
		if (device) {
			disk = static_cast<IATBlockDevice *>(device->AsInterface(IATBlockDevice::kTypeID));
			dynamic = static_cast<IATBlockDeviceDynamic *>(device->AsInterface(IATBlockDeviceDynamic::kTypeID));
		}
	}

	~MountedVFAT() {
		if (device)
			manager.RemoveDevice(device);
	}

	Bytes Read(uint32 lba, uint32 count = 1) const {
		Bytes bytes(size_t(count) * 512);
		disk->ReadSectors(bytes.data(), lba, count);
		return bytes;
	}

	void Rescan() { dynamic->RescanDynamicDisk(); }
};

struct FATVolumeInfo {
	uint32 mPartitionLBA = 0;
	uint32 mReserved = 0;
	uint32 mSectorsPerFAT = 0;
	uint32 mRootLBA = 0;
	uint32 mDataLBA = 0;
	uint32 mRootCluster = 0;
};

FATVolumeInfo ReadVolumeInfo(const MountedVFAT& volume, bool fat16) {
	const Bytes mbr = volume.Read(0);
	FATVolumeInfo info;
	info.mPartitionLBA = ReadLE32(&mbr[0x1C6]);
	const Bytes boot = volume.Read(info.mPartitionLBA);
	info.mReserved = ReadLE16(&boot[14]);
	info.mSectorsPerFAT = fat16 ? ReadLE16(&boot[22]) : ReadLE32(&boot[36]);
	info.mRootLBA = info.mPartitionLBA + info.mReserved + 2 * info.mSectorsPerFAT;
	info.mDataLBA = info.mRootLBA + (fat16 ? 32 : 0);
	if (!fat16) {
		info.mRootCluster = ReadLE32(&boot[44]);
		info.mRootLBA = info.mDataLBA + (info.mRootCluster - 2) * 8;
	}
	return info;
}

bool FindShortEntry(const MountedVFAT& volume, uint32 rootLBA, const char name[11], uint8 entry[32]) {
	const Bytes root = volume.Read(rootLBA);
	for (uint32 offset = 32; offset + 32 <= 512; offset += 32) {
		if (!root[offset])
			break;
		if (root[offset + 11] == 0x0F)
			continue;
		if (!memcmp(root.data() + offset, name, 11)) {
			memcpy(entry, root.data() + offset, 32);
			return true;
		}
	}
	return false;
}

uint32 ReadFATLink(const MountedVFAT& volume, const FATVolumeInfo& layout, bool fat16, uint32 cluster) {
	const uint32 bytesPerEntry = fat16 ? 2 : 4;
	const uint32 byteOffset = cluster * bytesPerEntry;
	const Bytes sector = volume.Read(layout.mPartitionLBA + layout.mReserved + byteOffset / 512);
	const uint8 *p = sector.data() + byteOffset % 512;
	return fat16 ? ReadLE16(p) : (ReadLE32(p) & 0x0FFFFFFF);
}

Bytes ReadRootDirectory(const MountedVFAT& volume, bool fat16) {
	const FATVolumeInfo layout = ReadVolumeInfo(volume, fat16);
	if (fat16) {
		const Bytes boot = volume.Read(layout.mPartitionLBA);
		const uint32 rootSectors = (uint32(ReadLE16(&boot[17])) * 32 + 511) / 512;
		return volume.Read(layout.mRootLBA, rootSectors);
	}

	Bytes root;
	std::unordered_set<uint32> visited;
	uint32 cluster = layout.mRootCluster;
	for (uint32 i = 0; i < 128; ++i) {
		if (cluster < 2 || !visited.insert(cluster).second)
			break;
		const uint32 lba = layout.mDataLBA + (cluster - 2) * 8;
		const Bytes data = volume.Read(lba, 8);
		root.insert(root.end(), data.begin(), data.end());
		const uint32 next = ReadFATLink(volume, layout, false, cluster);
		if (next >= 0x0FFFFFF8)
			break;
		cluster = next;
	}
	return root;
}

bool FindShortEntryInRoot(const Bytes& root, const char name[11], uint8 entry[32], uint32 *entryOffset = nullptr) {
	for (uint32 offset = 0; offset + 32 <= root.size(); offset += 32) {
		if (!root[offset])
			break;
		if (root[offset + 11] == 0x0F)
			continue;
		if (!memcmp(root.data() + offset, name, 11)) {
			memcpy(entry, root.data() + offset, 32);
			if (entryOffset)
				*entryOffset = offset;
			return true;
		}
	}
	return false;
}

std::vector<uint16> ToUTF16(const wchar_t *s) {
	std::vector<uint16> result;
	for (; *s; ++s) {
		uint32 c = static_cast<uint32>(*s);
		if constexpr (sizeof(wchar_t) > 2) {
			if (c >= 0x10000) {
				c -= 0x10000;
				result.push_back(static_cast<uint16>(0xD800 + (c >> 10)));
				result.push_back(static_cast<uint16>(0xDC00 + (c & 0x3FF)));
				continue;
			}
		}
		result.push_back(static_cast<uint16>(c));
	}
	return result;
}

bool HasLongName(const Bytes& root, const wchar_t *expected) {
	static constexpr uint8 kNameOffsets[13] {1,3,5,7,9,14,16,18,20,22,24,28,30};
	const std::vector<uint16> expectedUnits = ToUTF16(expected);
	for (uint32 offset = 32; offset + 32 <= root.size(); offset += 32) {
		if (!root[offset])
			break;
		if (root[offset + 11] == 0x0F)
			continue;

		uint32 firstLFN = offset;
		while (firstLFN >= 32 && root[firstLFN - 32 + 11] == 0x0F)
			firstLFN -= 32;
		const uint32 lfnCount = (offset - firstLFN) / 32;
		if (!lfnCount)
			continue;

		uint8 shortChecksum = 0;
		for (uint32 i = 0; i < 11; ++i)
			shortChecksum = static_cast<uint8>((shortChecksum >> 1) + (shortChecksum << 7) + root[offset + i]);

		std::vector<uint16> actualUnits(lfnCount * 13, 0xFFFF);
		bool valid = true;
		for (uint32 i = 0; i < lfnCount; ++i) {
			const uint8 *record = root.data() + firstLFN + i * 32;
			const uint32 ordinal = record[0] & 0x1F;
			const uint8 expectedOrdinal = static_cast<uint8>(lfnCount - i) | (i == 0 ? 0x40 : 0);
			if (record[11] != 0x0F || record[12] != 0 || record[26] != 0 || record[27] != 0 || record[13] != shortChecksum || record[0] != expectedOrdinal || !ordinal || ordinal > lfnCount) {
				valid = false;
				break;
			}
			for (uint32 j = 0; j < 13; ++j)
				actualUnits[(ordinal - 1) * 13 + j] = ReadLE16(record + kNameOffsets[j]);
		}
		if (!valid)
			continue;
		auto end = std::find(actualUnits.begin(), actualUnits.end(), uint16(0));
		if (end == actualUnits.end())
			end = std::find(actualUnits.begin(), actualUnits.end(), uint16(0xFFFF));
		actualUnits.erase(end, actualUnits.end());
		if (actualUnits == expectedUnits)
			return true;
	}
	return false;
}

Bytes MakePayload(uint32 size, uint8 seed) {
	Bytes data(size);
	for (uint32 i = 0; i < size; ++i)
		data[i] = uint8(seed + i * 29 + i / 5);
	return data;
}

void AddPayload(HostDevicePortable::Sandbox& files, const wchar_t *name, const Bytes& data) {
	files.Write(name, data);
}

}

bool ATTestLibraryVFATFactoryGeometryAndBPB(ATPortableTestContext& context) {
	HostDevicePortable::Sandbox files;
	AddPayload(files, L"HELLO.TXT", MakePayload(513, 0x35));
	for (const auto [definition, fat16] : {std::pair{&g_ATDeviceDefBlockDevVFAT16, true}, std::pair{&g_ATDeviceDefBlockDevVFAT32, false}}) {
		MountedVFAT volume(*definition, files.path.c_str());
		AT_PORTABLE_TEST_ASSERT(context, volume.device && volume.disk && volume.dynamic);
		ATDeviceInfo info {};
		volume.device->GetDeviceInfo(info);
		AT_PORTABLE_TEST_ASSERT(context, info.mpDef == definition && volume.disk->IsReadOnly());
		ATPropertySet settings;
		volume.device->GetSettings(settings);
		AT_PORTABLE_TEST_ASSERT(context, VDStringW(settings.GetString("path", L"")) == files.path);
		AT_PORTABLE_TEST_ASSERT(context, volume.disk->GetSectorCount() > 8);
		AT_PORTABLE_TEST_ASSERT(context, volume.disk->GetGeometry().mbSolidState);

		const Bytes mbr = volume.Read(0);
		AT_PORTABLE_TEST_ASSERT(context, mbr[0x1FE] == 0x55 && mbr[0x1FF] == 0xAA);
		AT_PORTABLE_TEST_ASSERT(context, mbr[0x1C2] == (fat16 ? 0x0E : 0x0C));
		AT_PORTABLE_TEST_ASSERT(context, ReadLE32(&mbr[0x1C6]) == 8);
		AT_PORTABLE_TEST_ASSERT(context, ReadLE32(&mbr[0x1CA]) == volume.disk->GetSectorCount() - 8);

		const Bytes boot = volume.Read(8);
		AT_PORTABLE_TEST_ASSERT(context, boot[510] == 0x55 && boot[511] == 0xAA);
		AT_PORTABLE_TEST_ASSERT(context, ReadLE16(&boot[11]) == 512 && boot[13] == 8);
		AT_PORTABLE_TEST_ASSERT(context, ReadLE16(&boot[14]) == (fat16 ? 1 : 16));
		AT_PORTABLE_TEST_ASSERT(context, boot[16] == 2 && ReadLE32(&boot[28]) == 8);
		AT_PORTABLE_TEST_ASSERT(context, !memcmp(&boot[fat16 ? 54 : 82], fat16 ? "FAT16   " : "FAT32   ", 8));
	}
	return true;
}

bool ATTestLibraryVFATDirectoryFATAndFileData(ATPortableTestContext& context) {
	HostDevicePortable::Sandbox files;
	const Bytes payload = MakePayload(513, 0xA7);
	AddPayload(files, L"HELLO.TXT", payload);
	for (const auto [definition, fat16] : {std::pair{&g_ATDeviceDefBlockDevVFAT16, true}, std::pair{&g_ATDeviceDefBlockDevVFAT32, false}}) {
		MountedVFAT volume(*definition, files.path.c_str());
		const FATVolumeInfo layout = ReadVolumeInfo(volume, fat16);
		uint8 entry[32] {};
		static constexpr char kShortName[11] {'H','E','L','L','O',' ',' ',' ','T','X','T'};
		AT_PORTABLE_TEST_ASSERT(context, FindShortEntry(volume, layout.mRootLBA, kShortName, entry));
		const uint32 firstCluster = ReadLE16(&entry[26]) | (uint32(ReadLE16(&entry[20])) << 16);
		AT_PORTABLE_TEST_ASSERT(context, ReadLE32(&entry[28]) == payload.size());
		AT_PORTABLE_TEST_ASSERT(context, firstCluster == 2);

		const uint32 firstFATLBA = layout.mPartitionLBA + layout.mReserved;
		const Bytes fat = volume.Read(firstFATLBA);
		const uint32 fileLink = fat16 ? ReadLE16(&fat[4]) : (ReadLE32(&fat[8]) & 0x0FFFFFFF);
		AT_PORTABLE_TEST_ASSERT(context, fileLink == (fat16 ? 0xFFFF : 0x0FFFFFFF));

		const uint32 fileLBA = layout.mDataLBA + (firstCluster - 2) * 8;
		const Bytes data = volume.Read(fileLBA, 2);
		AT_PORTABLE_TEST_ASSERT(context, std::equal(payload.begin(), payload.end(), data.begin()));
		AT_PORTABLE_TEST_ASSERT(context, data[513] == 0);
		AT_PORTABLE_TEST_ASSERT(context, std::all_of(data.begin() + 514, data.end(), [](uint8 v) { return v == 0; }));
	}
	return true;
}

bool ATTestLibraryVFATMirrorsBackupAndSerial(ATPortableTestContext& context) {
	HostDevicePortable::Sandbox files;
	AddPayload(files, L"HELLO.TXT", MakePayload(513, 0x4B));
	for (const auto [definition, fat16] : {std::pair{&g_ATDeviceDefBlockDevVFAT16, true}, std::pair{&g_ATDeviceDefBlockDevVFAT32, false}}) {
		MountedVFAT volume(*definition, files.path.c_str());
		const FATVolumeInfo layout = ReadVolumeInfo(volume, fat16);
		const Bytes boot = volume.Read(layout.mPartitionLBA);
		const Bytes firstFAT = volume.Read(layout.mPartitionLBA + layout.mReserved, layout.mSectorsPerFAT);
		const Bytes secondFAT = volume.Read(layout.mPartitionLBA + layout.mReserved + layout.mSectorsPerFAT, layout.mSectorsPerFAT);
		AT_PORTABLE_TEST_ASSERT(context, firstFAT == secondFAT);
		if (!fat16) {
			const Bytes fsInfo = volume.Read(layout.mPartitionLBA + 1);
			AT_PORTABLE_TEST_ASSERT(context, ReadLE32(fsInfo.data()) == 0x41615252 && ReadLE32(fsInfo.data() + 484) == 0x61417272);
			AT_PORTABLE_TEST_ASSERT(context, ReadLE32(fsInfo.data() + 508) == 0xAA550000);
			AT_PORTABLE_TEST_ASSERT(context, volume.Read(layout.mPartitionLBA + 6) == boot);
			const Bytes backupInfo = volume.Read(layout.mPartitionLBA + 7);
			// The backup's allocation hints may be older than the primary copy.
			AT_PORTABLE_TEST_ASSERT(context, std::equal(fsInfo.begin(), fsInfo.begin() + 488, backupInfo.begin()));
			AT_PORTABLE_TEST_ASSERT(context, std::equal(fsInfo.begin() + 496, fsInfo.end(), backupInfo.begin() + 496));
		}

		// FAT16's volume serial is at BPB offset 39; FAT32's is at offset 67.
		// The MBR signature reuses this identifier for the read-only disk.
		const uint32 volumeId = ReadLE32(boot.data() + (fat16 ? 39 : 67));
		const Bytes mbr = volume.Read(0);
		AT_PORTABLE_TEST_ASSERT(context, volumeId == volume.disk->GetSerialNumber());
		AT_PORTABLE_TEST_ASSERT(context, ReadLE32(mbr.data() + 0x1B8) == volumeId);
	}
	return true;
}

bool ATTestLibraryVFATFreeClusterAccounting(ATPortableTestContext& context) {
	HostDevicePortable::Sandbox files;
	AddPayload(files, L"HELLO.TXT", MakePayload(513, 0x82));
	MountedVFAT volume(g_ATDeviceDefBlockDevVFAT32, files.path.c_str());
	const FATVolumeInfo layout = ReadVolumeInfo(volume, false);
	const Bytes boot = volume.Read(layout.mPartitionLBA);
	const Bytes fsInfo = volume.Read(layout.mPartitionLBA + ReadLE16(boot.data() + 48));
	const Bytes fat = volume.Read(layout.mPartitionLBA + layout.mReserved, layout.mSectorsPerFAT);
	const uint32 dataSectors = ReadLE32(boot.data() + 32) - layout.mReserved - 2 * layout.mSectorsPerFAT;
	const uint32 clusterCount = dataSectors / boot[13];
	AT_PORTABLE_TEST_ASSERT(context, clusterCount + 2 <= fat.size() / 4);
	uint32 freeClusters = 0;
	for (uint32 cluster = 2; cluster < clusterCount + 2; ++cluster) {
		if (!(ReadLE32(fat.data() + cluster * 4) & 0x0FFFFFFF))
			++freeClusters;
	}
	const uint32 reportedFree = ReadLE32(fsInfo.data() + 488);
	AT_PORTABLE_TEST_ASSERT(context, reportedFree == ~uint32(0) || reportedFree == freeClusters);
	return true;
}

bool ATTestLibraryVFATEmptyAndZeroLength(ATPortableTestContext& context) {
	for (const auto [definition, fat16] : {std::pair{&g_ATDeviceDefBlockDevVFAT16, true}, std::pair{&g_ATDeviceDefBlockDevVFAT32, false}}) {
		HostDevicePortable::Sandbox files;
		MountedVFAT volume(*definition, files.path.c_str());
		AT_PORTABLE_TEST_ASSERT(context, volume.disk && volume.dynamic);
		FATVolumeInfo layout = ReadVolumeInfo(volume, fat16);
		const Bytes emptyFAT = volume.Read(layout.mPartitionLBA + layout.mReserved);
		AT_PORTABLE_TEST_ASSERT(context, emptyFAT[0] == 0xF8);
		const Bytes emptyRoot = ReadRootDirectory(volume, fat16);
		AT_PORTABLE_TEST_ASSERT(context, emptyRoot[11] == 0x08);
		AT_PORTABLE_TEST_ASSERT(context, std::all_of(emptyRoot.begin() + 32, emptyRoot.end(), [](uint8 v) { return v == 0; }));

		AddPayload(files, L"EMPTY.BIN", {});
		volume.Rescan();
		uint8 entry[32] {};
		static constexpr char kEmptyName[11] {'E','M','P','T','Y',' ',' ',' ','B','I','N'};
		AT_PORTABLE_TEST_ASSERT(context, FindShortEntryInRoot(ReadRootDirectory(volume, fat16), kEmptyName, entry));
		AT_PORTABLE_TEST_ASSERT(context, ReadLE32(entry + 28) == 0 && ReadLE16(entry + 26) == 0 && ReadLE16(entry + 20) == 0);
		layout = ReadVolumeInfo(volume, fat16);
		const Bytes zeroLengthFAT = volume.Read(layout.mPartitionLBA + layout.mReserved);
		AT_PORTABLE_TEST_ASSERT(context, zeroLengthFAT[0] == 0xF8);
		AT_PORTABLE_TEST_ASSERT(context, ReadFATLink(volume, layout, fat16, 2) == (fat16 ? 0U : 0x0FFFFFFFU));
	}
	return true;
}

bool ATTestLibraryVFATUnrepresentableFileSize(ATPortableTestContext& context) {
	HostDevicePortable::Sandbox files;
	{
		VDFile oversized(files.File(L"HUGE.BIN").c_str(), nsVDFile::kWrite | nsVDFile::kCreateAlways);
		oversized.seek(0x100000200LL);
		oversized.truncate();
		AT_PORTABLE_TEST_ASSERT(context, oversized.size() == 0x100000200LL);
	}
	const Bytes payload = MakePayload(23, 0x64);
	AddPayload(files, L"SMALL.TXT", payload);
	static constexpr char kHugeName[11] {'H','U','G','E',' ',' ',' ',' ','B','I','N'};
	static constexpr char kSmallName[11] {'S','M','A','L','L',' ',' ',' ','T','X','T'};
	for (const auto [definition, fat16] : {std::pair{&g_ATDeviceDefBlockDevVFAT16, true}, std::pair{&g_ATDeviceDefBlockDevVFAT32, false}}) {
		MountedVFAT volume(*definition, files.path.c_str());
		const Bytes root = ReadRootDirectory(volume, fat16);
		uint8 entry[32] {};
		AT_PORTABLE_TEST_ASSERT(context, !FindShortEntryInRoot(root, kHugeName, entry));
		AT_PORTABLE_TEST_ASSERT(context, FindShortEntryInRoot(root, kSmallName, entry));
		AT_PORTABLE_TEST_ASSERT(context, ReadLE32(entry + 28) == payload.size());
		const FATVolumeInfo layout = ReadVolumeInfo(volume, fat16);
		const uint32 cluster = ReadLE16(entry + 26) | (uint32(ReadLE16(entry + 20)) << 16);
		const Bytes actual = volume.Read(layout.mDataLBA + (cluster - 2) * 8);
		AT_PORTABLE_TEST_ASSERT(context, std::equal(payload.begin(), payload.end(), actual.begin()));
	}
	return true;
}

bool ATTestLibraryVFATZeroLengthInterleaving(ATPortableTestContext& context) {
	HostDevicePortable::Sandbox files;
	for (uint32 i = 0; i < 12; ++i) {
		VDStringW name;
		name.sprintf(L"F%03u.BIN", i);
		AddPayload(files, name.c_str(), i & 1 ? Bytes {} : Bytes {uint8(i + 1), 0xC0});
	}
	for (const auto [definition, fat16] : {std::pair{&g_ATDeviceDefBlockDevVFAT16, true}, std::pair{&g_ATDeviceDefBlockDevVFAT32, false}}) {
		MountedVFAT volume(*definition, files.path.c_str());
		const FATVolumeInfo layout = ReadVolumeInfo(volume, fat16);
		const Bytes root = ReadRootDirectory(volume, fat16);
		uint32 fileEntries = 0;
		for (uint32 offset = 0; offset + 32 <= root.size() && root[offset]; offset += 32) {
			const uint8 *entry = root.data() + offset;
			if (entry[11] == 0x0F || (entry[11] & 0x08))
				continue;
			++fileEntries;
			const uint32 number = (entry[1] - '0') * 100 + (entry[2] - '0') * 10 + entry[3] - '0';
			AT_PORTABLE_TEST_ASSERT(context, entry[0] == 'F' && number < 12);
			const uint32 cluster = ReadLE16(entry + 26) | (uint32(ReadLE16(entry + 20)) << 16);
			if (number & 1) {
				AT_PORTABLE_TEST_ASSERT(context, ReadLE32(entry + 28) == 0 && cluster == 0);
			} else {
				AT_PORTABLE_TEST_ASSERT(context, ReadLE32(entry + 28) == 2 && cluster >= 2);
				AT_PORTABLE_TEST_ASSERT(context, ReadFATLink(volume, layout, fat16, cluster) == (fat16 ? 0xFFFFU : 0x0FFFFFFFU));
				const Bytes data = volume.Read(layout.mDataLBA + (cluster - 2) * 8);
				AT_PORTABLE_TEST_ASSERT(context, data[0] == number + 1 && data[1] == 0xC0);
			}
		}
		AT_PORTABLE_TEST_ASSERT(context, fileEntries == 12);
	}
	return true;
}

bool ATTestLibraryVFATMultiClusterAndLargeRoot(ATPortableTestContext& context) {
	HostDevicePortable::Sandbox files;
	for (uint32 i = 0; i < 20; ++i) {
		wchar_t name[16];
		name[0] = L'F';
		name[1] = L'0' + wchar_t(i / 10);
		name[2] = L'0' + wchar_t(i % 10);
		wcscpy(name + 3, L".TXT");
		AddPayload(files, name, MakePayload(31 + i, static_cast<uint8>(i)));
	}
	const Bytes payload = MakePayload(19001, 0x6E);
	AddPayload(files, L"BIG.BIN", payload);
	static constexpr char kBigName[11] {'B','I','G',' ',' ',' ',' ',' ','B','I','N'};

	for (const auto [definition, fat16] : {std::pair{&g_ATDeviceDefBlockDevVFAT16, true}, std::pair{&g_ATDeviceDefBlockDevVFAT32, false}}) {
		MountedVFAT volume(*definition, files.path.c_str());
		const FATVolumeInfo layout = ReadVolumeInfo(volume, fat16);
		const Bytes root = ReadRootDirectory(volume, fat16);
		uint32 fileEntries = 0;
		for (uint32 offset = 0; offset + 32 <= root.size(); offset += 32) {
			if (!root[offset])
				break;
			if (root[offset + 11] != 0x0F && !(root[offset + 11] & 0x08))
				++fileEntries;
		}
		AT_PORTABLE_TEST_ASSERT(context, fileEntries == 21);
		AT_PORTABLE_TEST_ASSERT(context, std::any_of(root.begin() + 512, root.end(), [](uint8 v) { return v != 0; }));

		uint8 entry[32] {};
		AT_PORTABLE_TEST_ASSERT(context, FindShortEntryInRoot(root, kBigName, entry));
		AT_PORTABLE_TEST_ASSERT(context, ReadLE32(&entry[28]) == payload.size());
		uint32 cluster = ReadLE16(&entry[26]) | (uint32(ReadLE16(&entry[20])) << 16);
		std::unordered_set<uint32> visited;
		Bytes actual;
		while (actual.size() < payload.size()) {
			AT_PORTABLE_TEST_ASSERT(context, cluster >= 2 && visited.insert(cluster).second);
			const Bytes clusterData = volume.Read(layout.mDataLBA + (cluster - 2) * 8, 8);
			const size_t count = std::min<size_t>(clusterData.size(), payload.size() - actual.size());
			actual.insert(actual.end(), clusterData.begin(), clusterData.begin() + count);
			const uint32 next = ReadFATLink(volume, layout, fat16, cluster);
			if (actual.size() < payload.size()) {
				AT_PORTABLE_TEST_ASSERT(context, next >= 2 && next < (fat16 ? 0xFFF8U : 0x0FFFFFF8U));
				cluster = next;
			} else {
				AT_PORTABLE_TEST_ASSERT(context, next >= (fat16 ? 0xFFF8U : 0x0FFFFFF8U));
			}
		}
		AT_PORTABLE_TEST_ASSERT(context, actual == payload && visited.size() == 5);
	}
	return true;
}

bool ATTestLibraryVFATRootCapacity(ATPortableTestContext& context) {
	for (const bool longNames : {false, true}) {
		HostDevicePortable::Sandbox files;
		const uint32 hostFileCount = longNames ? 172 : 512;
		const uint32 slotsPerFile = longNames ? 3 : 1;
		for (uint32 i = 0; i < hostFileCount; ++i) {
			VDStringW name;
			name.sprintf(longNames ? L"long-file-%03u.txt" : L"F%03u.TXT", i);
			AddPayload(files, name.c_str(), Bytes {0x6E});
		}
		for (const auto [definition, fat16] : {std::pair{&g_ATDeviceDefBlockDevVFAT16, true}, std::pair{&g_ATDeviceDefBlockDevVFAT32, false}}) {
			MountedVFAT volume(*definition, files.path.c_str());
			const FATVolumeInfo layout = ReadVolumeInfo(volume, fat16);
			const Bytes root = ReadRootDirectory(volume, fat16);
			uint32 fileEntries = 0;
			for (uint32 offset = 0; offset + 32 <= root.size() && root[offset]; offset += 32) {
				if (root[offset + 11] == 0x0F || (root[offset + 11] & 0x08))
					continue;
				++fileEntries;
				const uint8 *entry = root.data() + offset;
				AT_PORTABLE_TEST_ASSERT(context, ReadLE32(entry + 28) == 1);
				const uint32 cluster = ReadLE16(entry + 26) | (uint32(ReadLE16(entry + 20)) << 16);
				AT_PORTABLE_TEST_ASSERT(context, volume.Read(layout.mDataLBA + (cluster - 2) * 8)[0] == 0x6E);
			}
			AT_PORTABLE_TEST_ASSERT(context, fileEntries == (fat16 ? 511 / slotsPerFile : hostFileCount));

			const Bytes boot = volume.Read(layout.mPartitionLBA);
			const Bytes fat = volume.Read(layout.mPartitionLBA + layout.mReserved, layout.mSectorsPerFAT);
			const uint32 firstData = layout.mReserved + 2 * layout.mSectorsPerFAT + (fat16 ? 32 : 0);
			const uint32 clusterCount = (ReadLE32(boot.data() + 32) - firstData) / boot[13];
			AT_PORTABLE_TEST_ASSERT(context, clusterCount + 2 <= fat.size() / (fat16 ? 2 : 4));
			uint32 allocated = 0;
			for (uint32 cluster = 2; cluster < clusterCount + 2; ++cluster) {
				const uint32 link = fat16 ? ReadLE16(fat.data() + cluster * 2) : ReadLE32(fat.data() + cluster * 4) & 0x0FFFFFFF;
				if (link)
					++allocated;
			}
			// Every allocated cluster belongs to a visible file or the FAT32 root.
			const uint32 rootClusters = fat16 ? 0 : (1 + fileEntries * slotsPerFile + 127) / 128;
			AT_PORTABLE_TEST_ASSERT(context, allocated == fileEntries + rootClusters);
		}
	}
	return true;
}

bool ATTestLibraryVFATLongNamesUnicode(ATPortableTestContext& context) {
	HostDevicePortable::Sandbox files;
	static constexpr wchar_t kNFDName[] = L"Cafe\u0301_\U0001F680.txt";
	static constexpr wchar_t kLongNFDName[] = L"Cafe\u0301_\U0001F680_report_backup.txt";
	AddPayload(files, kNFDName, MakePayload(57, 0x51));
	AddPayload(files, kLongNFDName, MakePayload(83, 0x92));
	for (const auto [definition, fat16] : {std::pair{&g_ATDeviceDefBlockDevVFAT16, true}, std::pair{&g_ATDeviceDefBlockDevVFAT32, false}}) {
		MountedVFAT volume(*definition, files.path.c_str());
		const Bytes root = ReadRootDirectory(volume, fat16);
		AT_PORTABLE_TEST_ASSERT(context, HasLongName(root, kNFDName));
		AT_PORTABLE_TEST_ASSERT(context, HasLongName(root, kLongNFDName));
	}
	return true;
}

bool ATTestLibraryVFATReadOnlyAndBounds(ATPortableTestContext& context) {
	HostDevicePortable::Sandbox files;
	AddPayload(files, L"HELLO.TXT", MakePayload(64, 0x63));
	for (const ATDeviceDefinition *definition : {&g_ATDeviceDefBlockDevVFAT16, &g_ATDeviceDefBlockDevVFAT32}) {
		MountedVFAT volume(*definition, files.path.c_str());
		AT_PORTABLE_TEST_ASSERT(context, volume.disk && volume.disk->IsReadOnly());
		Bytes sentinel(512, 0xCC);
		bool threw = false;
		try { volume.disk->WriteSectors(sentinel.data(), 0, 1); } catch (const MyError&) { threw = true; }
		AT_PORTABLE_TEST_ASSERT(context, threw);
		const Bytes outOfRange = volume.Read(volume.disk->GetSectorCount() + 2, 2);
		AT_PORTABLE_TEST_ASSERT(context, std::all_of(outOfRange.begin(), outOfRange.end(), [](uint8 v) { return v == 0; }));
		const Bytes wrapped = volume.Read(~uint32(0), 2);
		AT_PORTABLE_TEST_ASSERT(context, wrapped.size() == 1024 && std::all_of(wrapped.begin(), wrapped.end(), [](uint8 v) { return v == 0; }));
	}
	return true;
}

bool ATTestLibraryVFATDynamicRescanAndLifecycle(ATPortableTestContext& context) {
	HostDevicePortable::Sandbox files;
	const Bytes original = MakePayload(700, 0x21);
	AddPayload(files, L"HELLO.TXT", original);
	MountedVFAT volume(g_ATDeviceDefBlockDevVFAT32, files.path.c_str());
	FATVolumeInfo layout = ReadVolumeInfo(volume, false);
	uint8 entry[32] {};
	static constexpr char kHelloName[11] {'H','E','L','L','O',' ',' ',' ','T','X','T'};
	AT_PORTABLE_TEST_ASSERT(context, FindShortEntry(volume, layout.mRootLBA, kHelloName, entry));
	uint32 cluster = ReadLE16(&entry[26]) | (uint32(ReadLE16(&entry[20])) << 16);
	const uint32 helloLBA = layout.mDataLBA + (cluster - 2) * 8;
	AT_PORTABLE_TEST_ASSERT(context, std::equal(original.begin(), original.end(), volume.Read(helloLBA, 2).begin()));

	const Bytes added = MakePayload(91, 0xD4);
	AddPayload(files, L"NEW.TXT", added);
	volume.Rescan();
	layout = ReadVolumeInfo(volume, false);
	static constexpr char kNewName[11] {'N','E','W',' ',' ',' ',' ',' ','T','X','T'};
	AT_PORTABLE_TEST_ASSERT(context, FindShortEntry(volume, layout.mRootLBA, kNewName, entry));
	cluster = ReadLE16(&entry[26]) | (uint32(ReadLE16(&entry[20])) << 16);
	const uint32 newLBA = layout.mDataLBA + (cluster - 2) * 8;
	const Bytes data = volume.Read(newLBA);
	AT_PORTABLE_TEST_ASSERT(context, std::equal(added.begin(), added.end(), data.begin()));

	volume.device->WarmReset();
	AT_PORTABLE_TEST_ASSERT(context, volume.Read(newLBA) == data);
	volume.manager.RemoveDevice(volume.device);
	volume.device = nullptr;
	volume.disk = nullptr;
	volume.dynamic = nullptr;
	MountedVFAT reloaded(g_ATDeviceDefBlockDevVFAT32, files.path.c_str());
	AT_PORTABLE_TEST_ASSERT(context, reloaded.disk && reloaded.Read(newLBA) == data);
	return true;
}
