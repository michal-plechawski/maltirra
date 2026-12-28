#include <at/attest/portabletest.h>
#include "customdevicevmtypes.h"

#include <array>

namespace {
	struct SegmentStorage {
		std::array<uint8, 32> data {};
		ATDeviceCustomSegment segment {};

		SegmentStorage() {
			segment.mpData = data.data();
			segment.mSize = (uint32)data.size();
		}
	};
}

bool ATTestAltirraCustomVMSegmentEndian(ATPortableTestContext& context) {
	SegmentStorage storage;
	storage.segment.VMCallWriteWord(3, 0xA1B2);
	AT_PORTABLE_TEST_ASSERT(context, storage.segment.VMCallReadByte(3) == 0xB2);
	AT_PORTABLE_TEST_ASSERT(context, storage.segment.VMCallReadByte(4) == 0xA1);
	AT_PORTABLE_TEST_ASSERT(context, storage.segment.VMCallReadWord(3) == 0xA1B2);

	storage.segment.VMCallWriteRevWord(6, 0xC3D4);
	AT_PORTABLE_TEST_ASSERT(context, storage.segment.VMCallReadByte(6) == 0xC3);
	AT_PORTABLE_TEST_ASSERT(context, storage.segment.VMCallReadByte(7) == 0xD4);
	AT_PORTABLE_TEST_ASSERT(context, storage.segment.VMCallReadRevWord(6) == 0xC3D4);
	return true;
}

bool ATTestAltirraCustomVMSegmentRanges(ATPortableTestContext& context) {
	SegmentStorage storage;
	storage.data.fill(0x5A);
	storage.segment.VMCallWriteByte(-1, 0x11);
	storage.segment.VMCallWriteByte(32, 0x22);
	storage.segment.VMCallWriteWord(31, 0x3344);
	storage.segment.VMCallWriteRevWord(-1, 0x5566);
	AT_PORTABLE_TEST_ASSERT(context, storage.segment.VMCallReadByte(-1) == 0);
	AT_PORTABLE_TEST_ASSERT(context, storage.segment.VMCallReadByte(32) == 0);
	AT_PORTABLE_TEST_ASSERT(context, storage.data[0] == 0x5A && storage.data[31] == 0x5A);
	AT_PORTABLE_TEST_ASSERT(context, storage.segment.VMCallReadWord(31) == 0);

	storage.segment.VMCallFill(30, 0xA7, 2);
	AT_PORTABLE_TEST_ASSERT(context, storage.data[30] == 0xA7 && storage.data[31] == 0xA7);
	storage.segment.VMCallFill(30, 0x11, 3);
	AT_PORTABLE_TEST_ASSERT(context, storage.data[30] == 0xA7 && storage.data[31] == 0xA7);
	return true;
}

bool ATTestAltirraCustomVMSegmentBulkOps(ATPortableTestContext& context) {
	SegmentStorage src, dst;
	for (uint32 i = 0; i < src.segment.mSize; ++i)
		src.data[i] = (uint8)(i + 1);

	dst.segment.VMCallCopy(4, &src.segment, 2, 5);
	AT_PORTABLE_TEST_ASSERT(context, dst.data[4] == 3 && dst.data[8] == 7);
	dst.segment.VMCallCopy(32, &src.segment, 0, 1);
	AT_PORTABLE_TEST_ASSERT(context, dst.data[4] == 3 && dst.data[8] == 7);

	// Copy three 2-byte rows, with a one-byte gap on each side.
	dst.segment.VMCallCopyRect(0, 1, &src.segment, 8, 1, 2, 3);
	AT_PORTABLE_TEST_ASSERT(context, dst.data[0] == 9 && dst.data[1] == 10);
	AT_PORTABLE_TEST_ASSERT(context, dst.data[3] == 12 && dst.data[4] == 13);
	AT_PORTABLE_TEST_ASSERT(context, dst.data[6] == 15 && dst.data[7] == 16);
	return true;
}

bool ATTestAltirraCustomVMSegmentTranslate(ATPortableTestContext& context) {
	SegmentStorage src, dst;
	std::array<uint8, 256> translation {};
	ATDeviceCustomSegment table {};
	table.mpData = translation.data(); table.mSize = (uint32)translation.size();
	for (uint32 i = 0; i < 256; ++i)
		translation[i] = (uint8)(255 - i);
	src.data[2] = 0x00;
	src.data[3] = 0x39;
	src.data[4] = 0xFF;
	dst.segment.VMCallTranslate(5, &src.segment, 2, 3, &table, 0);
	AT_PORTABLE_TEST_ASSERT(context, dst.data[5] == 0xFF && dst.data[6] == 0xC6 && dst.data[7] == 0x00);
	return true;
}

bool ATTestAltirraCustomVMSegmentReadOnly(ATPortableTestContext& context) {
	SegmentStorage storage, source;
	storage.data.fill(0x6C);
	storage.segment.mbReadOnly = true;
	storage.segment.VMCallClear(0x00);
	storage.segment.VMCallFill(2, 0x00, 4);
	storage.segment.VMCallWriteByte(1, 0x00);
	storage.segment.VMCallWriteWord(4, 0x0000);
	storage.segment.VMCallCopy(0, &source.segment, 0, 4);
	storage.segment.VMCallCopyRect(0, 0, &source.segment, 0, 0, 2, 2);
	AT_PORTABLE_TEST_ASSERT(context, storage.data[0] == 0x6C && storage.data[1] == 0x6C && storage.data[4] == 0x6C);
	AT_PORTABLE_TEST_ASSERT(context, storage.segment.VMCallReadByte(1) == 0x6C);
	return true;
}

bool ATTestAltirraCustomVMImagePixelsAndClipping(ATPortableTestContext& context) {
	ATDeviceCustomImage image;
	image.Init(4, 3);
	image.VMCallClear(0x00112233);
	AT_PORTABLE_TEST_ASSERT(context, image.VMCallGetPixel(0, 0) == 0x112233);
	image.VMCallPutPixel(3, 2, 0x00ABCDEF);
	AT_PORTABLE_TEST_ASSERT(context, image.VMCallGetPixel(3, 2) == 0xABCDEF);
	image.VMCallPutPixel(4, 2, 0x123456);
	AT_PORTABLE_TEST_ASSERT(context, image.VMCallGetPixel(4, 2) == 0);

	image.VMCallFillRect(-1, 1, 3, 4, 0x00654321);
	AT_PORTABLE_TEST_ASSERT(context, image.VMCallGetPixel(0, 1) == 0x654321);
	AT_PORTABLE_TEST_ASSERT(context, image.VMCallGetPixel(1, 2) == 0x654321);
	AT_PORTABLE_TEST_ASSERT(context, image.VMCallGetPixel(2, 2) == 0x112233);
	image.VMCallInvertRect(0, 1, 1, 1);
	AT_PORTABLE_TEST_ASSERT(context, image.VMCallGetPixel(0, 1) == (0x654321 ^ 0xFFFFFF));
	return true;
}

bool ATTestAltirraCustomVMImageBlt(ATPortableTestContext& context) {
	ATDeviceCustomImage image;
	image.Init(5, 1);
	for (sint32 x = 0; x < 5; ++x)
		image.VMCallPutPixel(x, 0, x + 1);

	image.VMCallBlt(1, 0, &image, 0, 0, 4, 1);
	AT_PORTABLE_TEST_ASSERT(context, image.VMCallGetPixel(0, 0) == 1);
	AT_PORTABLE_TEST_ASSERT(context, image.VMCallGetPixel(1, 0) == 1 && image.VMCallGetPixel(2, 0) == 2);
	AT_PORTABLE_TEST_ASSERT(context, image.VMCallGetPixel(4, 0) == 4);
	return true;
}

bool ATTestAltirraCustomVMImageExpand1(ATPortableTestContext& context) {
	ATDeviceCustomImage image;
	image.Init(8, 1);
	SegmentStorage bits;
	bits.data[1] = 0xA5;
	image.VMCallBltExpand1(0, 0, &bits.segment, 1, 1, 8, 1, 0x00010203, 0x00040506);
	for (sint32 x = 0; x < 8; ++x) {
		const uint32 expected = (0xA5 & (0x80 >> x)) ? 0x040506 : 0x010203;
		AT_PORTABLE_TEST_ASSERT(context, image.VMCallGetPixel(x, 0) == expected);
	}
	return true;
}

bool ATTestAltirraCustomVMSoundParams(ATPortableTestContext& context) {
	ATDeviceCustomSoundParams params;
	params.VMCallSetPan(1, 2);
	AT_PORTABLE_TEST_ASSERT(context, params.mPan == 0.5f);
	params.VMCallSetPan(9, 0);
	AT_PORTABLE_TEST_ASSERT(context, params.mPan == 0.0f);
	params.VMCallSetPan(-3, 2);
	AT_PORTABLE_TEST_ASSERT(context, params.mPan == -1.0f);

	params.VMCallSetVolume(1, 4);
	AT_PORTABLE_TEST_ASSERT(context, params.mVolume == 0.25f);
	params.VMCallSetVolume(-1, 4);
	AT_PORTABLE_TEST_ASSERT(context, params.mVolume == 0.0f);
	params.VMCallSetVolume(4, 4);
	AT_PORTABLE_TEST_ASSERT(context, params.mVolume == 1.0f);

	params.VMCallSetRate(2, 1);
	AT_PORTABLE_TEST_ASSERT(context, params.mRate == 2.0f);
	params.VMCallSetRate(1, 100);
	AT_PORTABLE_TEST_ASSERT(context, params.mRate == 0.1f);
	params.VMCallSetRate(0, 0);
	AT_PORTABLE_TEST_ASSERT(context, params.mRate == 1.0f);
	params.VMCallSetLooping(1);
	AT_PORTABLE_TEST_ASSERT(context, params.mbLooping);
	params.VMCallSetLooping(0);
	AT_PORTABLE_TEST_ASSERT(context, !params.mbLooping);
	return true;
}
