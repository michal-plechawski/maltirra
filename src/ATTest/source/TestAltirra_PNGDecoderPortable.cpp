// Portable functional tests for PNG header parsing and image decoding.

#include <array>
#include <cstring>
#include <memory>
#include <vector>

#include <at/attest/portabletest.h>
#include <vd2/Kasumi/pixmap.h>
#include <vd2/system/binary.h>

#include <decode_png.h>
#include <encode_png.h>

namespace {
	struct EncodedPNG {
		std::unique_ptr<IVDImageEncoderPNG> encoder { VDCreateImageEncoderPNG() };
		const void *data = nullptr;
		uint32 size = 0;

		bool Encode(const uint32 *pixels, int width, int height) {
			if (!encoder)
				return false;

			VDPixmap pixmap {};
			pixmap.data = const_cast<uint32 *>(pixels);
			pixmap.w = width;
			pixmap.h = height;
			pixmap.pitch = width * sizeof(uint32);
			pixmap.format = nsVDPixmap::kPixFormat_XRGB8888;
			encoder->Encode(pixmap, data, size, false);
			return data != nullptr && size != 0;
		}
	};
}

bool ATTestAltirraPNGDecoderHeader(ATPortableTestContext& context) {
	const std::array<uint32, 6> pixels {
		0x00112233, 0x00445566, 0x00778899,
		0x00AABBCC, 0x00010203, 0x00FEDCBA
	};
	EncodedPNG png;
	AT_PORTABLE_TEST_ASSERT(context, png.Encode(pixels.data(), 3, 2));

	int width = 0;
	int height = 0;
	bool hasAlpha = true;
	AT_PORTABLE_TEST_ASSERT(context,
		VDDecodePNGHeader(png.data, png.size, width, height, hasAlpha));
	AT_PORTABLE_TEST_ASSERT(context, width == 3 && height == 2 && !hasAlpha);
	AT_PORTABLE_TEST_ASSERT(context, png.size >= 29);

	const std::array<uint8, 8> nonPNG {};
	AT_PORTABLE_TEST_ASSERT(context,
		!VDDecodePNGHeader(nonPNG.data(), (uint32)nonPNG.size(), width, height, hasAlpha));
	return true;
}

bool ATTestAltirraPNGDecoderRGBPixels(ATPortableTestContext& context) {
	// The PNG encoder emits RGB data from XRGB pixmaps. Keep a few distinct
	// colors so channel order and row stride errors are visible after decode.
	const std::array<uint32, 6> pixels {
		0x00112233, 0x00445566, 0x00778899,
		0x00AABBCC, 0x00010203, 0x00FEDCBA
	};
	EncodedPNG png;
	AT_PORTABLE_TEST_ASSERT(context, png.Encode(pixels.data(), 3, 2));

	std::unique_ptr<IVDImageDecoderPNG> decoder(VDCreateImageDecoderPNG());
	AT_PORTABLE_TEST_ASSERT(context, decoder != nullptr);
	AT_PORTABLE_TEST_ASSERT(context, decoder->Decode(png.data, png.size) == kPNGDecodeOK);
	AT_PORTABLE_TEST_ASSERT(context, !decoder->IsAlphaPresent());

	const VDPixmap& frame = decoder->GetFrameBuffer();
	AT_PORTABLE_TEST_ASSERT(context,
		frame.w == 3 && frame.h == 2 && frame.format == nsVDPixmap::kPixFormat_RGB888);
	for (int y = 0; y < 2; ++y) {
		const uint8 *row = (const uint8 *)frame.data + frame.pitch * y;
		for (int x = 0; x < 3; ++x) {
			const uint32 pixel = pixels[y * 3 + x];
			AT_PORTABLE_TEST_ASSERT(context,
				row[x * 3 + 0] == (uint8)pixel &&
				row[x * 3 + 1] == (uint8)(pixel >> 8) &&
				row[x * 3 + 2] == (uint8)(pixel >> 16));
		}
	}
	return true;
}

bool ATTestAltirraPNGDecoderInputErrors(ATPortableTestContext& context) {
	const std::array<uint32, 1> pixel { 0x00123456 };
	EncodedPNG png;
	AT_PORTABLE_TEST_ASSERT(context, png.Encode(pixel.data(), 1, 1));
	AT_PORTABLE_TEST_ASSERT(context, png.size > 20);

	std::unique_ptr<IVDImageDecoderPNG> decoder(VDCreateImageDecoderPNG());
	AT_PORTABLE_TEST_ASSERT(context, decoder != nullptr);
	AT_PORTABLE_TEST_ASSERT(context, decoder->Decode("not png", 7) == kPNGDecodeNotPNG);
	AT_PORTABLE_TEST_ASSERT(context, decoder->Decode(png.data, 20) == kPNGDecodeTruncatedChunk);
	return true;
}
