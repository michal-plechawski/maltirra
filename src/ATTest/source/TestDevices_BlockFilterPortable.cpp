#include <array>
#include <cstring>
#include <cwchar>
#include <memory>
#include <string>
#include <vector>

#include <at/attest/portabletest.h>
#include <at/atcore/blockdevice.h>
#include <at/atcore/deviceimpl.h>
#include <at/atcore/deviceparent.h>
#include <at/atcore/snapshot.h>
#include <at/atcore/savestate.h>
#include <at/atdevices/blockdevwritefilter.h>
#include <savestateio.h>
#include <iderawimage.h>
#include <vd2/system/Error.h>
#include <vd2/system/VDString.h>
#include <vd2/system/file.h>
#include <vd2/system/filesys.h>
#include <vd2/system/process.h>
#include <vd2/system/time.h>
#include <vd2/system/zip.h>

extern const ATDeviceDefinition g_ATDeviceDefBlockDevTemporaryWriteFilter;

namespace {
void SerializeSnapshot(VDMemoryBufferStream& stream,IATObjectState& state) {
	std::unique_ptr<IVDZipArchiveWriter> writer(VDCreateZipArchiveWriter(stream));
	std::unique_ptr<IATSaveStateSerializer> serializer(ATCreateSaveStateSerializer(L"state.json"));
	serializer->SetCompressionLevel(VDDeflateCompressionLevel::Store);
	serializer->Serialize(*writer,state);
	writer->Finalize();
}
vdrefptr<IATObjectState> ReadSnapshot(VDMemoryBufferStream& stream) {
	stream.Seek(0);
	VDZipArchive archive; archive.Init(&stream);
	vdrefptr<IATSerializable> restored;
	std::unique_ptr<IATSaveStateDeserializer> deserializer(ATCreateSaveStateDeserializer(L"state.json"));
	deserializer->Deserialize(archive, ~restored);
	return vdrefptr<IATObjectState>(static_cast<IATObjectState *>(restored.get()));
}
vdrefptr<IATObjectState> RoundTripSnapshot(IATObjectState& state) {
	VDMemoryBufferStream stream; SerializeSnapshot(stream,state); return ReadSnapshot(stream);
}

class TestReadOnlyBlockDevice final : public ATDeviceT<IATBlockDevice> {
public:
	explicit TestReadOnlyBlockDevice(uint32 sectors) : mData(static_cast<size_t>(sectors) * 512) {
		for (uint32 lba = 0; lba < sectors; ++lba)
			for (uint32 i = 0; i < 512; ++i)
				mData[static_cast<size_t>(lba) * 512 + i] = uint8(lba * 31 + i * 7 + 0x29);
	}
	bool IsReadOnly() const override { return true; }
	uint32 GetSectorCount() const override { return static_cast<uint32>(mData.size() / 512); }
	ATBlockDeviceGeometry GetGeometry() const override { return { 32, 2, GetSectorCount() / 64, false }; }
	uint32 GetSerialNumber() const override { return 0x1234ABCD; }
	void Flush() override { ++mFlushCount; }
	void GetDeviceInfo(ATDeviceInfo&) override {}
	void ReadSectors(void *data, uint32 lba, uint32 n) override {
		++mReadCalls;
		if (lba > GetSectorCount() || n > GetSectorCount() - lba)
			throw MyError("Read outside portable block device.");
		memcpy(data, mData.data() + static_cast<size_t>(lba) * 512, static_cast<size_t>(n) * 512);
	}
	void WriteSectors(const void *, uint32, uint32) override {
		++mWriteCalls;
		throw MyError("Underlying portable block device is read-only.");
	}
	std::vector<uint8> mData;
	uint32 mReadCalls = 0;
	uint32 mWriteCalls = 0;
	uint32 mFlushCount = 0;
};

struct BlockFilterFixture {
	BlockFilterFixture() : mDisk(new TestReadOnlyBlockDevice(192)), mFilter(new ATBlockDeviceTemporaryWriteFilter) {
		mFilter->Init();
		auto *parent = static_cast<IATDeviceParent *>(mFilter->AsInterface(IATDeviceParent::kTypeID));
		parent->GetDeviceBus(0)->AddChildDevice(mDisk.get());
	}
	~BlockFilterFixture() { mFilter->Shutdown(); }
	std::array<uint8, 512> Base(uint32 lba) const {
		std::array<uint8, 512> result {};
		memcpy(result.data(), mDisk->mData.data() + static_cast<size_t>(lba) * 512, result.size());
		return result;
	}
	static std::array<uint8, 512> Pattern(uint8 seed) {
		std::array<uint8, 512> result {};
		for (uint32 i = 0; i < result.size(); ++i)
			result[i] = uint8(seed + i * 13);
		return result;
	}
	std::array<uint8, 512> Read(uint32 lba) {
		std::array<uint8, 512> result {};
		mFilter->ReadSectors(result.data(), lba, 1);
		return result;
	}
	void Write(uint32 lba, const std::array<uint8, 512>& data) {
		mFilter->WriteSectors(data.data(), lba, 1);
	}

	vdrefptr<TestReadOnlyBlockDevice> mDisk;
	vdrefptr<ATBlockDeviceTemporaryWriteFilter> mFilter;
};

struct TemporaryRawFile {
	TemporaryRawFile() {
		static uint32 sequence = 0;
		VDStringW name;
		name.sprintf(L"altirra-block-filter-%u-%llu-%u.img",
			static_cast<unsigned>(VDGetCurrentProcessId()),
			static_cast<unsigned long long>(VDGetCurrentTick64()),
			static_cast<unsigned>(++sequence));
		mPath = VDGetFullPath(name.c_str());
	}
	~TemporaryRawFile() { VDRemoveFile(mPath.c_str()); }
	VDStringW mPath;
};

struct RawBlockFilterFixture {
	explicit RawBlockFilterFixture(const VDStringW& path) : mFilter(new ATBlockDeviceTemporaryWriteFilter), mDisk(new ATIDERawImage) {
		mDisk->Init(path.c_str(), false, false, 0, 0, 0, 0);
		mFilter->Init();
		auto *parent = static_cast<IATDeviceParent *>(mFilter->AsInterface(IATDeviceParent::kTypeID));
		parent->GetDeviceBus(0)->AddChildDevice(mDisk.get());
	}
	~RawBlockFilterFixture() { mFilter->Shutdown(); mDisk->Shutdown(); }
	vdrefptr<ATBlockDeviceTemporaryWriteFilter> mFilter;
	vdrefptr<ATIDERawImage> mDisk;
};
}

bool ATTestBlockFilterPortableInterfacesAndBacking(ATPortableTestContext& context) {
	BlockFilterFixture f;
	ATDeviceInfo info {};
	f.mFilter->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef == &g_ATDeviceDefBlockDevTemporaryWriteFilter);
	AT_PORTABLE_TEST_ASSERT(context, !f.mFilter->IsReadOnly() && f.mFilter->GetSectorCount() == 192);
	AT_PORTABLE_TEST_ASSERT(context, f.mFilter->GetSerialNumber() == 0x1234ABCD);
	const auto geo = f.mFilter->GetGeometry();
	AT_PORTABLE_TEST_ASSERT(context, geo.mSectorsPerTrack == 32 && geo.mHeads == 2 && geo.mCylinders == 3 && !geo.mbSolidState);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(7) == f.Base(7) && f.mDisk->mReadCalls == 1);
	VDStringW blurb;
	f.mFilter->GetSettingsBlurb(blurb);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(blurb.c_str(), L"0 dirty sectors"));
	return true;
}

bool ATTestBlockFilterPortableOverlayAndReadThrough(ATPortableTestContext& context) {
	BlockFilterFixture f;
	const auto first = BlockFilterFixture::Pattern(0xA6);
	const auto second = BlockFilterFixture::Pattern(0x37);
	const auto base3 = f.Base(3);
	const auto base6 = f.Base(6);
	f.mFilter->WriteSectors(first.data(), 4, 1);
	f.mFilter->WriteSectors(second.data(), 5, 1);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(4) == first && f.Read(5) == second);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(3) == base3 && f.Read(6) == base6);
	AT_PORTABLE_TEST_ASSERT(context, f.mDisk->mWriteCalls == 0);
	AT_PORTABLE_TEST_ASSERT(context, f.Base(4) != first && f.Base(5) != second);
	VDStringW blurb;
	f.mFilter->GetSettingsBlurb(blurb);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(blurb.c_str(), L"2 dirty sectors"));
	f.mFilter->Flush();
	AT_PORTABLE_TEST_ASSERT(context, f.mDisk->mFlushCount == 0 && f.Read(4) == first);
	return true;
}

bool ATTestBlockFilterPortableMultiSectorGroups(ATPortableTestContext& context) {
	BlockFilterFixture f;
	std::array<uint8, 512 * 65> written {};
	for (uint32 i = 0; i < written.size(); ++i)
		written[i] = uint8(i * 19 + 0x51);
	f.mFilter->WriteSectors(written.data(), 10, 65);
	std::array<uint8, 512 * 65> read {};
	f.mFilter->ReadSectors(read.data(), 10, 65);
	AT_PORTABLE_TEST_ASSERT(context, read == written);
	AT_PORTABLE_TEST_ASSERT(context, f.mDisk->mWriteCalls == 0 && f.mDisk->mReadCalls == 0);
	AT_PORTABLE_TEST_ASSERT(context, f.mFilter->GetSectorCount() == 192);
	return true;
}

bool ATTestBlockFilterPortableSnapshotRestore(ATPortableTestContext& context) {
	BlockFilterFixture f;
	const auto saved0 = BlockFilterFixture::Pattern(0xA1);
	const auto saved1 = BlockFilterFixture::Pattern(0xB2);
	const auto extra = BlockFilterFixture::Pattern(0xC3);
	f.Write(2, saved0);
	f.Write(5, saved1);
	ATSnapshotContext saveContext;
	auto state = RoundTripSnapshot(*f.mFilter->SaveState(saveContext));
	f.Write(7, extra);
	f.Write(2, BlockFilterFixture::Pattern(0xD4));
	ATSnapshotContext loadContext;
	f.mFilter->LoadState(state.get(), loadContext);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(2) == saved0 && f.Read(5) == saved1);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(7) == f.Base(7));
	BlockFilterFixture empty;
	auto emptyState = RoundTripSnapshot(*empty.mFilter->SaveState(saveContext));
	const auto afterEmptySave = BlockFilterFixture::Pattern(0xE5);
	empty.Write(3, afterEmptySave);
	empty.mFilter->LoadState(emptyState.get(), loadContext);
	AT_PORTABLE_TEST_ASSERT(context, empty.Read(3) == empty.Base(3));
	return true;
}

bool ATTestBlockFilterPortableSkipStorageSnapshot(ATPortableTestContext& context) {
	BlockFilterFixture f;
	const auto existing = BlockFilterFixture::Pattern(0xA6);
	const auto changed = BlockFilterFixture::Pattern(0x37);
	f.Write(11, existing);
	ATSnapshotContext noStorage;
	noStorage.mbSkipStorage = true;
	auto skippedState = RoundTripSnapshot(*f.mFilter->SaveState(noStorage));
	f.Write(11, changed);
	ATSnapshotContext loadStorage;
	f.mFilter->LoadState(skippedState.get(), loadStorage);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(11) == changed);
	ATSnapshotContext skipLoad;
	skipLoad.mbSkipStorage = true;
	f.mFilter->LoadState(nullptr, skipLoad);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(11) == changed);
	return true;
}

bool ATTestBlockFilterPortableClearAndReuse(ATPortableTestContext& context) {
	BlockFilterFixture f;
	const auto newData = BlockFilterFixture::Pattern(0x37);
	std::array<uint8, 512 * 65> oldData {};
	for (uint32 i = 0; i < oldData.size(); ++i)
		oldData[i] = uint8(i * 11 + 0xA6);
	f.mFilter->WriteSectors(oldData.data(), 0, 65);
	ATSnapshotContext ctx;
	f.mFilter->LoadState(nullptr, ctx);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(4) == f.Base(4));
	f.Write(9, newData);
	AT_PORTABLE_TEST_ASSERT(context, f.Read(9) == newData && f.Read(4) == f.Base(4));
	return true;
}

bool ATTestBlockFilterPortableRawImageBasePreserved(ATPortableTestContext& context) {
	TemporaryRawFile file;
	std::array<uint8, 512 * 4> initial {};
	for (uint32 i = 0; i < initial.size(); ++i)
		initial[i] = uint8(i * 29 + 0x53);
	{
		VDFileStream stream(file.mPath.c_str(), nsVDFile::kWrite | nsVDFile::kCreateAlways | nsVDFile::kDenyAll);
		stream.Write(initial.data(), static_cast<uint32>(initial.size()));
	}
	{
		RawBlockFilterFixture f(file.mPath);
		AT_PORTABLE_TEST_ASSERT(context, f.mDisk->IsReadOnly() && f.mFilter->GetSectorCount() == 4);
		std::array<uint8, 512> replacement {};
		for (uint32 i = 0; i < replacement.size(); ++i)
			replacement[i] = uint8(0xA6 - i * 7);
		f.mFilter->WriteSectors(replacement.data(), 2, 1);
		std::array<uint8, 512> read {};
		f.mFilter->ReadSectors(read.data(), 2, 1);
		AT_PORTABLE_TEST_ASSERT(context, read == replacement);
		f.mFilter->Flush();
		f.mFilter->Shutdown();
		f.mDisk->Shutdown();
	}
	std::array<uint8, 512 * 4> persisted {};
	{
		VDFileStream stream(file.mPath.c_str(), nsVDFile::kRead | nsVDFile::kOpenExisting);
		stream.Read(persisted.data(), static_cast<uint32>(persisted.size()));
	}
	AT_PORTABLE_TEST_ASSERT(context, persisted == initial);
	return true;
}

bool ATTestBlockFilterPortableSnapshotRejectsTruncatedSector(ATPortableTestContext& context) {
	BlockFilterFixture f; f.Write(2,BlockFilterFixture::Pattern(0x5A));
	ATSnapshotContext snapshotContext; auto state=f.mFilter->SaveState(snapshotContext);
	VDMemoryBufferStream original; SerializeSnapshot(original,*state); original.Seek(0);
	VDZipArchive archive; archive.Init(&original);
	AT_PORTABLE_TEST_ASSERT(context,archive.FindFile("modifiedblocks.bin")>=0);
	VDMemoryBufferStream damaged;
	{
		std::unique_ptr<IVDZipArchiveWriter> writer(VDCreateZipArchiveWriter(damaged));
		for(sint32 i=0;i<archive.GetFileCount();++i) {
			const auto& info=archive.GetFileInfo(i); vdfastvector<uint8> bytes(info.mUncompressedSize);
			vdautoptr decoded {archive.OpenDecodedStream(i)}; decoded->EnableCRC(); decoded->Read(bytes.data(),sint32(bytes.size())); decoded->VerifyCRC();
			if(info.mDecodedFileName==L"modifiedblocks.bin") { AT_PORTABLE_TEST_ASSERT(context,bytes.size()==512); bytes.pop_back(); }
			writer->BeginFile(info.mDecodedFileName.c_str(),VDDeflateCompressionLevel::Store).Write(bytes.data(),sint32(bytes.size())); writer->EndFile();
		}
		writer->Finalize();
	}
	bool rejected=false;
	try { ReadSnapshot(damaged); } catch(const ATInvalidSaveStateException&) { rejected=true; }
	AT_PORTABLE_TEST_ASSERT(context,rejected && f.Read(2)==BlockFilterFixture::Pattern(0x5A));
	return true;
}
