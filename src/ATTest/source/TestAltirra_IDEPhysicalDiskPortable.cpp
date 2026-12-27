// Read-only physical block adapter tests use controlled temporary files.
#include <algorithm>
#include <array>
#include <cstring>
#include <cwchar>
#include <limits>
#include <vector>
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <vd2/system/error.h>
#include <vd2/system/filesys.h>
#include <vd2/system/time.h>
#include <idephysdisk.h>
#include <iderawimage.h>
#include <idevhdimage.h>

extern const ATDeviceDefinition g_ATDeviceDefIDEPhysDisk;
extern const ATDeviceDefinition g_ATDeviceDefIDERawImage;
extern const ATDeviceDefinition g_ATDeviceDefHardDisks;
void ATCreateDeviceHardDisk(const ATPropertySet&, IATDevice **);
void ATCreateDeviceHardDiskPhysical(const ATPropertySet&, IATDevice **);
#if !defined(__APPLE__)
void ATTestMakePhysicalDiskFixtureSparse(const VDFile&);
#endif

namespace {
class TestFile {
public:
	explicit TestFile(const wchar_t *suffix = L".img") {
		static uint32 sequence = 0;
		VDStringW name;
		name.sprintf(L"altirra-physical-%u-%llu-%u-\u00E9%ls", (unsigned)VDGetCurrentProcessId(),
			(unsigned long long)VDGetCurrentTick64(), (unsigned)++sequence, suffix);
		path = VDGetFullPath(name.c_str());
	}
	~TestFile() { VDRemoveFile(path.c_str()); }
	void Create(uint32 bytes) {
		VDFile file(path.c_str(), nsVDFile::kWrite | nsVDFile::kCreateAlways | nsVDFile::kDenyAll);
		std::vector<uint8> data(bytes);
		for (uint32 i = 0; i < bytes; ++i) data[i] = Pattern(i);
		file.write(data.data(), (long)data.size());
	}
	static uint8 Pattern(uint64 offset) { return (uint8)(offset * 37 + offset / 251 + 11); }
	VDStringW path;
};

template<class F> bool Fails(F&& action) {
	try { action(); } catch (const MyError&) { return true; }
	return false;
}
}

bool ATTestAltirraIDEPhysicalDiskPaths(ATPortableTestContext& context) {
	AT_PORTABLE_TEST_ASSERT(context, !ATIDEIsPhysicalDiskPath(nullptr));
	AT_PORTABLE_TEST_ASSERT(context, !ATIDEIsPhysicalDiskPath(L"disk.img"));
#if defined(__APPLE__)
	for (const wchar_t *path : {L"/dev/disk0", L"/dev/rdisk12", L"/dev/disk12s3", L"/dev/rdisk2s1s1"})
		AT_PORTABLE_TEST_ASSERT(context, ATIDEIsPhysicalDiskPath(path));
	for (const wchar_t *path : {L"/dev/disk", L"/dev/disk0.img", L"/dev/disk0s", L"/dev/disk0/", L"/tmp/disk0"})
		AT_PORTABLE_TEST_ASSERT(context, !ATIDEIsPhysicalDiskPath(path));
#else
	AT_PORTABLE_TEST_ASSERT(context, ATIDEIsPhysicalDiskPath(L"\\\\?\\PhysicalDrive0"));
	AT_PORTABLE_TEST_ASSERT(context, !ATIDEIsPhysicalDiskPath(L"C:\\disk.img"));
#endif
	TestFile missing;
	AT_PORTABLE_TEST_ASSERT(context, ATIDEGetPhysicalDiskSize(missing.path.c_str()) == -1);
	return true;
}

bool ATTestAltirraIDEPhysicalDiskReadOnly(ATPortableTestContext& context) {
	TestFile file;
	file.Create(65 * 512 + 19);
	AT_PORTABLE_TEST_ASSERT(context, ATIDEGetPhysicalDiskSize(file.path.c_str()) == 65 * 512 + 19);
	ATIDEPhysicalDisk disk;
	disk.Init(file.path.c_str());
	AT_PORTABLE_TEST_ASSERT(context, disk.IsReadOnly() && disk.GetSectorCount() == 65);
	AT_PORTABLE_TEST_ASSERT(context, disk.AsInterface(IATBlockDevice::kTypeID) == static_cast<IATBlockDevice *>(&disk));
	const auto geometry = disk.GetGeometry();
	AT_PORTABLE_TEST_ASSERT(context, !geometry.mHeads && !geometry.mSectorsPerTrack && !geometry.mCylinders);
	std::vector<uint8> data(65 * 512 + 2, 0xCD);
	disk.ReadSectors(data.data() + 1, 0, 65); // includes multiple 32-sector chunks
	AT_PORTABLE_TEST_ASSERT(context, data.front() == 0xCD && data.back() == 0xCD);
	for (size_t i = 0; i < 65 * 512; ++i)
		AT_PORTABLE_TEST_ASSERT(context, data[i + 1] == TestFile::Pattern(i));
	std::array<uint8, 512> zeros {}, readback {};
	disk.WriteSectors(zeros.data(), 3, 1);
	disk.Flush();
	disk.ReadSectors(readback.data(), 3, 1);
	for (size_t i = 0; i < readback.size(); ++i)
		AT_PORTABLE_TEST_ASSERT(context, readback[i] == TestFile::Pattern(3 * 512 + i));
	ATPropertySet settings;
	disk.GetSettings(settings);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(settings.GetString("path", L""), file.path.c_str()));
	AT_PORTABLE_TEST_ASSERT(context, !disk.SetSettings(settings));
	const uint32 serial = disk.GetSerialNumber();
	disk.Shutdown(); disk.Init(file.path.c_str());
	AT_PORTABLE_TEST_ASSERT(context, disk.GetSerialNumber() == serial);
	return true;
}

bool ATTestAltirraIDEPhysicalDiskBounds(ATPortableTestContext& context) {
	TestFile file; file.Create(4 * 512);
	ATIDEPhysicalDisk disk;
	std::array<uint8, 512> data; data.fill(0xCD);
	AT_PORTABLE_TEST_ASSERT(context, Fails([&] { disk.ReadSectors(data.data(), 0, 1); }));
	disk.Init(file.path.c_str());
	AT_PORTABLE_TEST_ASSERT(context, Fails([&] { disk.ReadSectors(data.data(), 4, 1); }));
	AT_PORTABLE_TEST_ASSERT(context, Fails([&] { disk.ReadSectors(data.data(), 3, 2); }));
	AT_PORTABLE_TEST_ASSERT(context, Fails([&] { disk.ReadSectors(data.data(), 1, std::numeric_limits<uint32>::max()); }));
	AT_PORTABLE_TEST_ASSERT(context, Fails([&] { disk.ReadSectors(data.data(), std::numeric_limits<uint32>::max(), 2); }));
	disk.ReadSectors(nullptr, 4, 0);
	AT_PORTABLE_TEST_ASSERT(context, std::all_of(data.begin(), data.end(), [](uint8 v) { return v == 0xCD; }));
	disk.ReadSectors(data.data(), 3, 1);
	for (size_t i = 0; i < data.size(); ++i)
		AT_PORTABLE_TEST_ASSERT(context, data[i] == TestFile::Pattern(3 * 512 + i));
	return true;
}

bool ATTestAltirraIDEPhysicalDiskShortRead(ATPortableTestContext& context) {
	TestFile file; file.Create(4 * 512);
	ATIDEPhysicalDisk disk; disk.Init(file.path.c_str());
	{ // Simulate a changed/short device after its capacity has been discovered.
		VDFile writer(file.path.c_str(), nsVDFile::kWrite | nsVDFile::kOpenExisting | nsVDFile::kDenyNone);
		writer.seek(512); writer.truncate();
	}
	std::array<uint8, 1024> data {};
	AT_PORTABLE_TEST_ASSERT(context, Fails([&] { disk.ReadSectors(data.data(), 0, 2); }));
	disk.Shutdown();
	AT_PORTABLE_TEST_ASSERT(context, disk.GetSectorCount() == 0);
	return true;
}

bool ATTestAltirraIDEPhysicalDiskLargeOffset(ATPortableTestContext& context) {
	TestFile file;
	constexpr uint32 lba = 1U << 23; // beyond the 32-bit byte offset limit
	std::array<uint8, 512> expected {}, actual {};
	for (size_t i = 0; i < expected.size(); ++i) expected[i] = TestFile::Pattern(i);
	{
		VDFile writer(file.path.c_str(), nsVDFile::kWrite | nsVDFile::kCreateAlways | nsVDFile::kDenyAll);
#if !defined(__APPLE__)
		ATTestMakePhysicalDiskFixtureSparse(writer);
#endif
		writer.seek((sint64)lba * 512);
		writer.write(expected.data(), (long)expected.size());
	}
	ATIDEPhysicalDisk disk; disk.Init(file.path.c_str());
	AT_PORTABLE_TEST_ASSERT(context, disk.GetSectorCount() == lba + 1);
	disk.ReadSectors(actual.data(), lba, 1);
	AT_PORTABLE_TEST_ASSERT(context, actual == expected);
	return true;
}

bool ATTestAltirraIDEPhysicalDiskLifecycle(ATPortableTestContext& context) {
	TestFile file, small, missing;
	file.Create(3 * 512); small.Create(511);
	ATIDEPhysicalDisk disk;
	AT_PORTABLE_TEST_ASSERT(context, disk.GetSectorCount() == 0);
	for (int i = 0; i < 8; ++i) {
		disk.Init(file.path.c_str());
		AT_PORTABLE_TEST_ASSERT(context, disk.GetSectorCount() == 3);
		AT_PORTABLE_TEST_ASSERT(context, Fails([&] { disk.Init(small.path.c_str()); }));
		AT_PORTABLE_TEST_ASSERT(context, disk.GetSectorCount() == 0);
		AT_PORTABLE_TEST_ASSERT(context, Fails([&] { disk.Init(missing.path.c_str()); }));
		disk.Shutdown(); disk.Shutdown();
	}
	// An initialization failure must release the input file.
	VDFile exclusive(small.path.c_str(), nsVDFile::kRead | nsVDFile::kOpenExisting | nsVDFile::kDenyAll);
	return true;
}

bool ATTestAltirraIDEHardDiskFactoryRaw(ATPortableTestContext& context) {
	TestFile file; file.Create(8 * 512);
	ATPropertySet settings;
	settings.SetString("path", file.path.c_str()); settings.SetBool("write_enabled", false);
	IATDevice *created = nullptr;
	ATCreateDeviceHardDisk(settings, &created);
	vdrefptr<IATDevice> device; device.set(created);
	ATDeviceInfo info {}; device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef == &g_ATDeviceDefIDERawImage);
	auto *block = vdpoly_cast<IATBlockDevice *>(device.get());
	AT_PORTABLE_TEST_ASSERT(context, block && block->IsReadOnly() && block->GetSectorCount() == 8);
	std::array<uint8, 512> data {};
	block->ReadSectors(data.data(), 7, 1);
	for (size_t i = 0; i < data.size(); ++i)
		AT_PORTABLE_TEST_ASSERT(context, data[i] == TestFile::Pattern(7 * 512 + i));
	AT_PORTABLE_TEST_ASSERT(context, g_ATDeviceDefHardDisks.mpFactoryFn == ATCreateDeviceHardDisk);
	return true;
}

bool ATTestAltirraIDEHardDiskFactoryVHD(ATPortableTestContext& context) {
	TestFile file(L".VhD");
	std::array<uint8, 512> expected {}, actual {}; expected.fill(0x79);
	{
		ATIDEVHDImage image; image.InitNew(file.path.c_str(), 4, 8, 128, false, nullptr);
		image.WriteSectors(expected.data(), 77, 1); image.Flush();
	}
	ATPropertySet settings;
	settings.SetString("path", file.path.c_str()); settings.SetBool("write_enabled", false);
	IATDevice *created = nullptr;
	ATCreateDeviceHardDisk(settings, &created);
	vdrefptr<IATDevice> device; device.set(created);
	ATDeviceInfo info {}; device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef == &g_ATDeviceDefIDEVHDImage);
	auto *block = vdpoly_cast<IATBlockDevice *>(device.get());
	AT_PORTABLE_TEST_ASSERT(context, block && block->IsReadOnly() && block->GetSectorCount() == 128);
	block->ReadSectors(actual.data(), 77, 1);
	AT_PORTABLE_TEST_ASSERT(context, actual == expected);
	return true;
}

bool ATTestAltirraIDEHardDiskFactoryPhysical(ATPortableTestContext& context) {
	TestFile file; file.Create(8 * 512);
	ATPropertySet settings;
	settings.SetString("path", file.path.c_str()); settings.SetBool("write_enabled", true);
	IATDevice *created = nullptr;
	ATCreateDeviceHardDiskPhysical(settings, &created);
	vdrefptr<IATDevice> device; device.set(created);
	ATDeviceInfo info {}; device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef == &g_ATDeviceDefIDEPhysDisk);
	auto *block = vdpoly_cast<IATBlockDevice *>(device.get());
	AT_PORTABLE_TEST_ASSERT(context, block && block->IsReadOnly() && block->GetSectorCount() == 8);
	std::array<uint8, 512> data {};
	block->ReadSectors(data.data(), 7, 1);
	for (size_t i = 0; i < data.size(); ++i)
		AT_PORTABLE_TEST_ASSERT(context, data[i] == TestFile::Pattern(7 * 512 + i));
	return true;
}
