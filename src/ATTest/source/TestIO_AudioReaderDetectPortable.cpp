// Format selection uses simple silent PCM, with no external audio material.
#include <array>
#include <cstring>
#include <memory>
#include <at/attest/portabletest.h>
#include <at/atio/audioreader.h>
#include <vd2/system/binary.h>
#include <vd2/system/file.h>

bool ATTestIOAudioReaderDetectWAV(ATPortableTestContext& context) {
	std::array<uint8, 60> bytes {};
	memcpy(bytes.data(), "RIFF", 4); VDWriteUnalignedLEU32(bytes.data()+4, 52);
	memcpy(bytes.data()+8, "WAVEfmt ", 8); VDWriteUnalignedLEU32(bytes.data()+16, 16);
	VDWriteUnalignedLEU16(bytes.data()+20, 1); VDWriteUnalignedLEU16(bytes.data()+22, 1);
	VDWriteUnalignedLEU32(bytes.data()+24, 8000); VDWriteUnalignedLEU32(bytes.data()+28, 16000);
	VDWriteUnalignedLEU16(bytes.data()+32, 2); VDWriteUnalignedLEU16(bytes.data()+34, 16);
	memcpy(bytes.data()+36, "data", 4); VDWriteUnalignedLEU32(bytes.data()+40, 16);
	VDMemoryStream stream(bytes.data(), bytes.size());
	std::unique_ptr<IATAudioReader> reader(ATCreateAudioReaderDetect(stream));
	AT_PORTABLE_TEST_ASSERT(context, reader != nullptr);
	const auto format=reader->GetFormatInfo();
	AT_PORTABLE_TEST_ASSERT(context, format.mChannels==1 && format.mSamplesPerSec==8000);
	std::array<sint16, 16> samples; samples.fill(1234);
	AT_PORTABLE_TEST_ASSERT(context, reader->ReadStereo16(samples.data(), 8)==8);
	for (auto sample:samples) AT_PORTABLE_TEST_ASSERT(context, sample==0);
	return true;
}

bool ATTestIOAudioReaderDetectUnsupported(ATPortableTestContext& context) {
	const std::array<uint8, 3> bytes {0,1,2};
	VDMemoryStream stream(bytes.data(), bytes.size());
	std::unique_ptr<IATAudioReader> reader(ATCreateAudioReaderDetect(stream));
	AT_PORTABLE_TEST_ASSERT(context, !reader && stream.Pos()==0);
	return true;
}
