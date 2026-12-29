// Portable tests for firmware directory discovery and catalog application.
#include <array>
#include <cstring>
#include <vector>
#include <at/attest/portabletest.h>
#include <vd2/system/file.h>
#include <vd2/system/filesys.h>
#include <vd2/system/process.h>
#include <vd2/system/registry.h>
#include <vd2/system/registrymemory.h>
#include <vd2/system/time.h>
#include <firmwarescan.h>

namespace {
	void RemoveTree(const VDStringW& path) {
		VDDirectoryIterator it(VDMakePath(path.c_str(), L"*.*").c_str());
		while(it.Next()) {
			const VDStringW child = it.GetFullPath();
			if (it.IsDirectory()) RemoveTree(child);
			else VDRemoveFile(child.c_str());
		}
		VDRemoveDirectory(path.c_str());
	}

	struct RegistryScope {
		IVDRegistryProvider *mpPrevious = VDGetRegistryProvider();
		VDStringA mAppKey {VDRegistryAppKey::getDefaultKey()};
		VDRegistryProviderMemory mProvider;
		RegistryScope() { VDSetRegistryProvider(&mProvider); VDRegistryAppKey::setDefaultKey("FirmwareScanPortableTests"); }
		~RegistryScope() { VDRegistryAppKey::setDefaultKey(mAppKey.c_str()); VDSetRegistryProvider(mpPrevious); }
	};

	struct TempDirectory {
		VDStringW mPath;
		TempDirectory() {
			static uint32 serial = 0;
			VDStringW name;
			name.sprintf(L"altirra-firmware-scan-%u-%llu-%u", static_cast<unsigned>(VDGetCurrentProcessId()),
				static_cast<unsigned long long>(VDGetCurrentTick64()), ++serial);
			mPath = VDGetFullPath(name.c_str());
			VDCreateDirectory(mPath.c_str());
		}
		~TempDirectory() {
			try { RemoveTree(mPath); } catch(...) {}
		}
		VDStringW FilePath(const wchar_t *name) const { return VDMakePath(mPath.c_str(), name); }
		void Write(const wchar_t *name, const std::vector<uint8>& bytes) const {
			const VDStringW path = FilePath(name);
			VDFile file(path.c_str(), nsVDFile::kWrite | nsVDFile::kCreateAlways);
			if (!bytes.empty()) file.write(bytes.data(), (long)bytes.size());
		}
	};

	uint32 ReferenceCRC32(const void *data, size_t len) {
		const auto *src = static_cast<const uint8 *>(data);
		uint32 crc = UINT32_C(0xFFFFFFFF);
		while(len--) {
			crc ^= *src++;
			for(int i = 0; i < 8; ++i)
				crc = (crc >> 1) ^ (UINT32_C(0xEDB88320) & (0 - (crc & 1)));
		}
		return ~crc;
	}

	bool ForgeCRC32(std::vector<uint8>& data, size_t patchOffset, uint32 targetCRC) {
		if (patchOffset + 4 > data.size()) return false;
		const uint32 baseCRC = ReferenceCRC32(data.data(), data.size());
		std::array<uint32, 32> basis {}, basisSelection {};
		for(uint32 bit = 0; bit < 32; ++bit) {
			data[patchOffset + bit / 8] ^= (uint8)(1U << (bit & 7));
			uint32 value = ReferenceCRC32(data.data(), data.size()) ^ baseCRC;
			data[patchOffset + bit / 8] ^= (uint8)(1U << (bit & 7));
			uint32 selection = UINT32_C(1) << bit;
			for(int row = 31; row >= 0; --row) {
				if (!(value & (UINT32_C(1) << row))) continue;
				if (basis[row]) { value ^= basis[row]; selection ^= basisSelection[row]; }
				else { basis[row] = value; basisSelection[row] = selection; break; }
			}
		}
		uint32 value = targetCRC ^ baseCRC, selection = 0;
		for(int row = 31; row >= 0; --row) {
			if (!(value & (UINT32_C(1) << row))) continue;
			if (!basis[row]) return false;
			value ^= basis[row]; selection ^= basisSelection[row];
		}
		if (value) return false;
		for(uint32 bit = 0; bit < 32; ++bit)
			if (selection & (UINT32_C(1) << bit)) data[patchOffset + bit / 8] ^= (uint8)(1U << (bit & 7));
		return ReferenceCRC32(data.data(), data.size()) == targetCRC;
	}

	std::vector<uint8> MakeKnownFirmware(ATFirmwareType type, ATSpecificFirmwareType specificType = kATSpecificFirmwareType_None) {
		for(size_t i = 0; const ATKnownFirmware *known = ATFirmwareGetKnownByIndex(i); ++i) {
			if (known->mType == type && (specificType == kATSpecificFirmwareType_None || known->mSpecificType == specificType)) {
				std::vector<uint8> data(known->mSize);
				if (!ForgeCRC32(data, data.size() - 4, known->mCRC)) return {};
				return data;
			}
		}
		return {};
	}

	void WriteLE16(uint8 *dst, uint16 value) { dst[0] = (uint8)value; dst[1] = (uint8)(value >> 8); }
	void MakePlausibleOSROM(uint8 *segment, uint16 baseAddress) {
		for(int offset = 0; offset < 6; offset += 2) WriteLE16(segment + 0x27FA + offset, baseAddress);
		for(int deviceOffset = 0; deviceOffset < 0x50; deviceOffset += 0x10)
			for(int handlerOffset = 0; handlerOffset < 12; handlerOffset += 2) WriteLE16(segment + 0xC00 + deviceOffset + handlerOffset, (uint16)(baseAddress - 1));
		for(int vectorOffset = 0xC50; vectorOffset < 0xC80; vectorOffset += 3) {
			segment[vectorOffset] = 0x4C;
			WriteLE16(segment + vectorOffset + 1, baseAddress);
		}
	}

	ATFirmwareInfo MakeInfo(const wchar_t *path, const wchar_t *name, ATFirmwareType type) {
		ATFirmwareInfo info {};
		info.mId = ATGetFirmwareIdFromPath(path);
		info.mPath = path;
		info.mName = name;
		info.mType = type;
		info.mbVisible = true;
		return info;
	}
}

bool ATTestAltirraFirmwareScanDiscovery(ATPortableTestContext& context) {
	TempDirectory dir;
	const ATFirmwareScanResult empty = ATScanFirmwareDirectory(dir.mPath.c_str());
	AT_PORTABLE_TEST_ASSERT(context, empty.mbComplete && empty.mEntries.empty());
	const auto known = MakeKnownFirmware(kATFirmwareType_Kernel5200);
	AT_PORTABLE_TEST_ASSERT(context, !known.empty());
	dir.Write(L"known.rom", known);
	dir.Write(L"known", known);
	const ATFirmwareScanResult result = ATScanFirmwareDirectory(dir.mPath.c_str());
	AT_PORTABLE_TEST_ASSERT(context, result.mbComplete && result.mEntries.size() == 2);
	bool foundNamed = false;
	bool foundExtensionless = false;
	uint64 namedId = 0;
	uint64 extensionlessId = 0;
	for(const ATFirmwareScanEntry& entry : result.mEntries) {
		AT_PORTABLE_TEST_ASSERT(context, entry.mInfo.mType == kATFirmwareType_Kernel5200);
		AT_PORTABLE_TEST_ASSERT(context, entry.mInfo.mName == L"Atari 5200 OS (4-port)");
		AT_PORTABLE_TEST_ASSERT(context, entry.mInfo.mId == ATGetFirmwareIdFromPath(entry.mInfo.mPath.c_str()));
		AT_PORTABLE_TEST_ASSERT(context, entry.mSpecificType == kATSpecificFirmwareType_None);
		if (entry.mInfo.mPath == dir.FilePath(L"known.rom")) { foundNamed = true; namedId = entry.mInfo.mId; }
		if (entry.mInfo.mPath == dir.FilePath(L"known")) { foundExtensionless = true; extensionlessId = entry.mInfo.mId; }
	}
	AT_PORTABLE_TEST_ASSERT(context, foundNamed && foundExtensionless && namedId != extensionlessId);
	AT_PORTABLE_TEST_ASSERT(context, !ATScanFirmwareDirectory(nullptr).mbComplete && !ATScanFirmwareDirectory(L"").mbComplete);
	return true;
}

bool ATTestAltirraFirmwareScanFiltering(ATPortableTestContext& context) {
	TempDirectory dir;
	const auto known = MakeKnownFirmware(kATFirmwareType_Basic, kATSpecificFirmwareType_BASICRevA);
	std::vector<uint8> plausibleOS(10 * 1024);
	MakePlausibleOSROM(plausibleOS.data(), 0xD800);
	std::vector<uint8> randomAccepted(8192, 0x35);
	dir.Write(L"visible.rom", known);
	dir.Write(L"type-only.rom", plausibleOS);
	dir.Write(L"random.rom", randomAccepted);
	dir.Write(L"wrong-size.rom", std::vector<uint8>(9000, 0x41));
	const VDStringW hiddenPath = dir.FilePath(L"hidden.rom");
	dir.Write(L"hidden.rom", known);
	VDFileSetAttributes(hiddenPath.c_str(), kVDFileAttr_Hidden | kVDFileAttr_System, kVDFileAttr_Hidden | kVDFileAttr_System);
	const VDStringW nestedPath = dir.FilePath(L"nested");
	VDCreateDirectory(nestedPath.c_str());
	{
		const VDStringW nestedROM = VDMakePath(nestedPath.c_str(), L"nested.rom");
		VDFile file(nestedROM.c_str(), nsVDFile::kWrite | nsVDFile::kCreateAlways);
		file.write(known.data(), (long)known.size());
	}
	const ATFirmwareScanResult result = ATScanFirmwareDirectory(dir.mPath.c_str());
	AT_PORTABLE_TEST_ASSERT(context, result.mbComplete && result.mEntries.size() == 1);
	AT_PORTABLE_TEST_ASSERT(context, result.mEntries[0].mInfo.mName == L"Atari BASIC rev. A");
	AT_PORTABLE_TEST_ASSERT(context, result.mEntries[0].mSpecificType == kATSpecificFirmwareType_BASICRevA);
	return true;
}

bool ATTestAltirraFirmwareScanApplyAndDuplicates(ATPortableTestContext& context) {
	RegistryScope registry;
	TempDirectory dir;
	const auto known = MakeKnownFirmware(kATFirmwareType_Basic, kATSpecificFirmwareType_BASICRevA);
	dir.Write(L"first.rom", known);
	dir.Write(L"second.rom", known);
	ATFirmwareScanResult result = ATScanFirmwareDirectory(dir.mPath.c_str());
	AT_PORTABLE_TEST_ASSERT(context, result.mbComplete && result.mEntries.size() == 2);
	AT_PORTABLE_TEST_ASSERT(context, result.mEntries[0].mInfo.mId != result.mEntries[1].mInfo.mId);

	ATFirmwareManager manager;
	manager.SetDefaultFirmware(kATFirmwareType_Basic, kATFirmwareId_Basic_ATBasic);
	const auto applied = ATApplyFirmwareScan(manager, result);
	AT_PORTABLE_TEST_ASSERT(context, applied.mbApplied && applied.mRecognized == 2 && applied.mExisting == 0 && applied.mAdded == 2);
	AT_PORTABLE_TEST_ASSERT(context, manager.GetDefaultFirmware(kATFirmwareType_Basic) == kATFirmwareId_Basic_ATBasic);
	const auto repeated = ATApplyFirmwareScan(manager, result);
	AT_PORTABLE_TEST_ASSERT(context, repeated.mbApplied && repeated.mRecognized == 2 && repeated.mExisting == 2 && repeated.mAdded == 0);

	ATFirmwareInfo preserved = MakeInfo(result.mEntries[0].mInfo.mPath.c_str(), L"Existing custom name", kATFirmwareType_Basic);
	preserved.mFlags = kATFirmwareFlags_InvertOPTION;
	manager.AddFirmware(preserved);
	result.mEntries[0].mInfo.mName = L"Detected replacement name";
	result.mEntries[0].mInfo.mFlags = 0;
	const auto preserveApply = ATApplyFirmwareScan(manager, result);
	ATFirmwareInfo loaded {};
	AT_PORTABLE_TEST_ASSERT(context, preserveApply.mExisting == 2 && preserveApply.mAdded == 0);
	AT_PORTABLE_TEST_ASSERT(context, manager.GetFirmwareInfo(preserved.mId, loaded) && loaded.mName == L"Existing custom name" && loaded.mFlags == kATFirmwareFlags_InvertOPTION);
	return true;
}

bool ATTestAltirraFirmwareScanSpecificAssignments(ATPortableTestContext& context) {
	RegistryScope registry;
	ATFirmwareManager manager;
	ATFirmwareScanResult result;
	result.mbComplete = true;
	const ATFirmwareInfo first = MakeInfo(L"scan-first-basic.rom", L"First BASIC", kATFirmwareType_Basic);
	const ATFirmwareInfo second = MakeInfo(L"scan-second-basic.rom", L"Second BASIC", kATFirmwareType_Basic);
	result.mEntries.push_back({first, kATSpecificFirmwareType_BASICRevA});
	result.mEntries.push_back({second, kATSpecificFirmwareType_BASICRevA});
	manager.SetDefaultFirmware(kATFirmwareType_Basic, kATFirmwareId_Basic_ATBasic);
	const auto applied = ATApplyFirmwareScan(manager, result);
	AT_PORTABLE_TEST_ASSERT(context, applied.mSpecificAssignments == 1 && applied.mAdded == 2);
	AT_PORTABLE_TEST_ASSERT(context, manager.GetSpecificFirmware(kATSpecificFirmwareType_BASICRevA) == first.mId);
	AT_PORTABLE_TEST_ASSERT(context, manager.GetDefaultFirmware(kATFirmwareType_Basic) == kATFirmwareId_Basic_ATBasic);
	{
		ATFirmwareManager reloaded;
		AT_PORTABLE_TEST_ASSERT(context, reloaded.GetSpecificFirmware(kATSpecificFirmwareType_BASICRevA) == first.mId);
		ATFirmwareInfo info {};
		AT_PORTABLE_TEST_ASSERT(context, reloaded.GetFirmwareInfo(first.mId, info) && info.mName == L"First BASIC");
	}

	ATFirmwareScanResult incomplete;
	incomplete.mEntries.push_back({MakeInfo(L"never-applied.rom", L"Never Applied", kATFirmwareType_Basic), kATSpecificFirmwareType_BASICRevB});
	const auto rejected = ATApplyFirmwareScan(manager, incomplete);
	AT_PORTABLE_TEST_ASSERT(context, !rejected.mbApplied && manager.GetSpecificFirmware(kATSpecificFirmwareType_BASICRevB) == 0);
	return true;
}

bool ATTestAltirraFirmwareScanCancellation(ATPortableTestContext& context) {
	RegistryScope registry;
	TempDirectory dir;
	const auto known = MakeKnownFirmware(kATFirmwareType_Basic, kATSpecificFirmwareType_BASICRevA);
	dir.Write(L"cancel.rom", known);
	uint32 earlyProgressCount = 0;
	const ATFirmwareScanResult earlyCancelled = ATScanFirmwareDirectory(dir.mPath.c_str(), [&](uint32 value) {
		++earlyProgressCount;
		return value != 0;
	});
	AT_PORTABLE_TEST_ASSERT(context, !earlyCancelled.mbComplete && earlyCancelled.mEntries.empty() && earlyProgressCount == 1);

	std::vector<uint32> progressValues;
	const ATFirmwareScanResult cancelled = ATScanFirmwareDirectory(dir.mPath.c_str(), [&](uint32 value) {
		progressValues.push_back(value);
		return value < 10;
	});
	AT_PORTABLE_TEST_ASSERT(context, !cancelled.mbComplete && !cancelled.mEntries.size());
	AT_PORTABLE_TEST_ASSERT(context, progressValues.size() == 3 && progressValues[0] == 0 && progressValues[1] == 0 && progressValues[2] == 10);
	ATFirmwareManager manager;
	const auto rejected = ATApplyFirmwareScan(manager, cancelled);
	vdvector<ATFirmwareInfo> catalog;
	manager.GetFirmwareList(catalog);
	const size_t beforeCount = catalog.size();
	AT_PORTABLE_TEST_ASSERT(context, !rejected.mbApplied);
	ATFirmwareInfo neverAdded {};
	AT_PORTABLE_TEST_ASSERT(context, !manager.GetFirmwareInfo(ATGetFirmwareIdFromPath(dir.FilePath(L"cancel.rom").c_str()), neverAdded));
	manager.GetFirmwareList(catalog);
	AT_PORTABLE_TEST_ASSERT(context, catalog.size() == beforeCount);

	TempDirectory mutationDir;
	mutationDir.Write(L"vanishing.rom", known);
	const VDStringW vanishingPath = mutationDir.FilePath(L"vanishing.rom");
	const ATFirmwareScanResult vanished = ATScanFirmwareDirectory(mutationDir.mPath.c_str(), [&](uint32 value) {
		if (value == 10) VDRemoveFile(vanishingPath.c_str());
		return true;
	});
	AT_PORTABLE_TEST_ASSERT(context, vanished.mbComplete && vanished.mEntries.empty());

	TempDirectory resizeDir;
	resizeDir.Write(L"resized.rom", known);
	const VDStringW resizedPath = resizeDir.FilePath(L"resized.rom");
	bool resized = false;
	const ATFirmwareScanResult resizedResult = ATScanFirmwareDirectory(resizeDir.mPath.c_str(), [&](uint32 value) {
		if (value == 10 && !resized) {
			resized = true;
			VDFile file(resizedPath.c_str(), nsVDFile::kWrite | nsVDFile::kCreateAlways);
			std::array<uint8, 9000> wrongSize {};
			file.write(wrongSize.data(), (long)wrongSize.size());
		}
		return true;
	});
	AT_PORTABLE_TEST_ASSERT(context, resized && resizedResult.mbComplete && resizedResult.mEntries.empty());

	TempDirectory finalCancelDir;
	finalCancelDir.Write(L"recognized.rom", known);
	const VDStringW recognizedPath = finalCancelDir.FilePath(L"recognized.rom");
	bool cancelledAt100 = false;
	const ATFirmwareScanResult finalCancelled = ATScanFirmwareDirectory(finalCancelDir.mPath.c_str(), [&](uint32 value) {
		if (value == 100) { cancelledAt100 = true; return false; }
		return true;
	});
	AT_PORTABLE_TEST_ASSERT(context, cancelledAt100 && !finalCancelled.mbComplete && finalCancelled.mEntries.size() == 1);
	const auto finalRejected = ATApplyFirmwareScan(manager, finalCancelled);
	AT_PORTABLE_TEST_ASSERT(context, !finalRejected.mbApplied);
	ATFirmwareInfo finalNotAdded {};
	AT_PORTABLE_TEST_ASSERT(context, !manager.GetFirmwareInfo(ATGetFirmwareIdFromPath(recognizedPath.c_str()), finalNotAdded));
	AT_PORTABLE_TEST_ASSERT(context, manager.GetSpecificFirmware(kATSpecificFirmwareType_BASICRevA) == 0);

	bool saw100 = false;
	const ATFirmwareScanResult complete = ATScanFirmwareDirectory(dir.mPath.c_str(), [&](uint32 value) { saw100 |= value == 100; return true; });
	AT_PORTABLE_TEST_ASSERT(context, complete.mbComplete && saw100 && complete.mEntries.size() == 1);
	return true;
}
