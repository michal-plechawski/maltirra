// Portable public-API tests for the shared CRTC emulator.

#include <cmath>
#include <cstdint>
#include <vd2/system/vdtypes.h>

#include <at/attest/portabletest.h>
#include <at/atemulation/crtc.h>

namespace {
	ATCRTCEmulator MakeCRTC(ATCRTCEmulator::ChipModel model = ATCRTCEmulator::ChipModel::MC6845, float clock = 1.0f) {
		ATCRTCEmulator crtc;
		crtc.Init(model, clock);
		crtc.Reset();
		crtc.CheckTimingChanged();
		crtc.CheckImageInvalidated();
		return crtc;
	}

	void SetDisplay(ATCRTCEmulator& crtc) {
		// 10 character clocks/line, 6 displayed; 4 total character rows, 2 displayed;
		// two raster lines per row.
		crtc.WriteByte(0, 9);
		crtc.WriteByte(1, 6);
		crtc.WriteByte(4, 3);
		crtc.WriteByte(5, 0);
		crtc.WriteByte(6, 2);
		crtc.WriteByte(9, 1);
	}

	void SetVisibleCursor(ATCRTCEmulator& crtc, uint16_t address, uint8_t first, uint8_t last) {
		crtc.WriteByte(10, first);
		crtc.WriteByte(11, last);
		crtc.WriteByte(14, (uint8_t)(address >> 8));
		crtc.WriteByte(15, (uint8_t)address);
		crtc.Advance(0.0f);
	}
}

bool ATTestEmulationCRTCInitReset(ATPortableTestContext& context) {
	ATCRTCEmulator crtc = MakeCRTC();
	crtc.Reset();
	AT_PORTABLE_TEST_ASSERT(context, crtc.CheckTimingChanged());
	AT_PORTABLE_TEST_ASSERT(context, !crtc.CheckTimingChanged());
	AT_PORTABLE_TEST_ASSERT(context, crtc.CheckImageInvalidated());
	AT_PORTABLE_TEST_ASSERT(context, !crtc.CheckImageInvalidated());
	crtc.WriteByte(12, 0x12);
	crtc.WriteByte(13, 0x34);
	crtc.Reset();
	AT_PORTABLE_TEST_ASSERT(context, crtc.ReadByte(12) == 0 && crtc.ReadByte(13) == 0);
	AT_PORTABLE_TEST_ASSERT(context, crtc.CheckTimingChanged());
	AT_PORTABLE_TEST_ASSERT(context, crtc.CheckImageInvalidated());
	return true;
}

bool ATTestEmulationCRTCRegisterMasks(ATPortableTestContext& context) {
	ATCRTCEmulator mc = MakeCRTC();
	ATCRTCEmulator sy = MakeCRTC(ATCRTCEmulator::ChipModel::SY6545);
	const uint8_t regs[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 14, 16};
	const uint8_t masks[] = {0x0F, 0x7F, 0x1F, 0x7F, 0x7F, 0x03, 0x1F, 0x7F, 0x1F, 0x3F, 0x3F, 0x3F};
	for (unsigned i = 0; i < sizeof regs; ++i) {
		mc.WriteByte(regs[i], 0xFF);
		AT_PORTABLE_TEST_ASSERT(context, mc.ReadByte(regs[i]) == masks[i]);
	}
	sy.WriteByte(8, 0xFF);
	sy.WriteByte(18, 0xFF);
	sy.WriteByte(19, 0xFF);
	AT_PORTABLE_TEST_ASSERT(context, sy.ReadByte(8) == 0xFF);
	AT_PORTABLE_TEST_ASSERT(context, sy.ReadByte(18) == 0x3F);
	AT_PORTABLE_TEST_ASSERT(context, sy.ReadByte(19) == 0xFF);
	return true;
}

bool ATTestEmulationCRTCScanRates(ATPortableTestContext& context) {
	ATCRTCEmulator ntsc = MakeCRTC(ATCRTCEmulator::ChipModel::MC6845, 14318180.0f);
	SetDisplay(ntsc);
	const auto n = ntsc.GetScanRates();
	AT_PORTABLE_TEST_ASSERT(context, std::fabs(n.mHoriz - 1431818.0f) < 1.0f);
	AT_PORTABLE_TEST_ASSERT(context, std::fabs(n.mVert - 178977.25f) < 1.0f);
	ATCRTCEmulator pal = MakeCRTC(ATCRTCEmulator::ChipModel::MC6845, 17734475.0f);
	SetDisplay(pal);
	const auto p = pal.GetScanRates();
	AT_PORTABLE_TEST_ASSERT(context, std::fabs(p.mHoriz - 1773447.5f) < 1.0f);
	AT_PORTABLE_TEST_ASSERT(context, std::fabs(p.mVert - 221681.0f) < 1.0f);
	return true;
}

bool ATTestEmulationCRTCDirtyFlags(ATPortableTestContext& context) {
	ATCRTCEmulator crtc = MakeCRTC();
	crtc.WriteByte(0, 9);
	AT_PORTABLE_TEST_ASSERT(context, crtc.CheckTimingChanged());
	AT_PORTABLE_TEST_ASSERT(context, !crtc.CheckTimingChanged());
	crtc.WriteByte(12, 1);
	AT_PORTABLE_TEST_ASSERT(context, crtc.CheckImageInvalidated());
	AT_PORTABLE_TEST_ASSERT(context, !crtc.CheckImageInvalidated());
	crtc.WriteByte(10, 0x20);
	AT_PORTABLE_TEST_ASSERT(context, crtc.CheckImageInvalidated());
	AT_PORTABLE_TEST_ASSERT(context, !crtc.CheckImageInvalidated());
	crtc.WriteByte(10, 0x00);
	AT_PORTABLE_TEST_ASSERT(context, crtc.CheckImageInvalidated());
	crtc.WriteByte(10, 0x20);
	crtc.CheckImageInvalidated();
	crtc.WriteByte(11, 3);
	AT_PORTABLE_TEST_ASSERT(context, !crtc.CheckImageInvalidated());
	crtc.WriteByte(10, 0x00);
	crtc.WriteByte(11, 4);
	AT_PORTABLE_TEST_ASSERT(context, crtc.CheckImageInvalidated());
	crtc.MarkImageDirty();
	AT_PORTABLE_TEST_ASSERT(context, crtc.CheckImageInvalidated());
	return true;
}

bool ATTestEmulationCRTCDisplayInfo(ATPortableTestContext& context) {
	ATCRTCEmulator crtc = MakeCRTC();
	crtc.WriteByte(12, 0x12);
	crtc.WriteByte(13, 0x34);
	crtc.WriteByte(1, 40);
	crtc.WriteByte(6, 25);
	crtc.WriteByte(9, 7);
	const auto d = crtc.GetDisplayInfo();
	AT_PORTABLE_TEST_ASSERT(context, d.mBaseAddr == 0x1234 && d.mCols == 40 && d.mRows == 25);
	AT_PORTABLE_TEST_ASSERT(context, d.mLinesPerRow == 8);
	return true;
}

bool ATTestEmulationCRTCCursorGeometry(ATPortableTestContext& context) {
	ATCRTCEmulator crtc = MakeCRTC();
	SetDisplay(crtc);
	crtc.WriteByte(9, 7);
	crtc.WriteByte(10, 2);
	crtc.WriteByte(11, 5);
	crtc.WriteByte(14, 0);
	crtc.WriteByte(15, 8);
	crtc.Advance(0.0f);
	const auto& c = crtc.GetCursorInfo();
	AT_PORTABLE_TEST_ASSERT(context, c.mRow == 1 && c.mCol == 2);
	AT_PORTABLE_TEST_ASSERT(context, c.mLineMask == 0x3C);
	return true;
}

bool ATTestEmulationCRTCCursorBlinkModes(ATPortableTestContext& context) {
	ATCRTCEmulator crtc = MakeCRTC(ATCRTCEmulator::ChipModel::MC6845, 10.0f);
	crtc.WriteByte(0, 0);
	crtc.WriteByte(1, 1);
	crtc.WriteByte(4, 0);
	crtc.WriteByte(6, 1);
	crtc.WriteByte(9, 0);
	crtc.WriteByte(14, 0);
	crtc.WriteByte(15, 0);
	crtc.WriteByte(11, 0);
	crtc.WriteByte(10, 0x00);
	crtc.Advance(0.0f);
	AT_PORTABLE_TEST_ASSERT(context, crtc.GetCursorInfo().mLineMask == 1);
	crtc.WriteByte(10, 0x20);
	crtc.Advance(0.0f);
	AT_PORTABLE_TEST_ASSERT(context, crtc.GetCursorInfo().mLineMask == 0);
	crtc.WriteByte(10, 0x40);
	crtc.Advance(0.8f); // quarter of the blink phase at a 10 Hz field rate
	AT_PORTABLE_TEST_ASSERT(context, crtc.GetCursorInfo().mLineMask == 1);
	crtc.WriteByte(10, 0x60);
	crtc.Advance(0.8f);
	AT_PORTABLE_TEST_ASSERT(context, crtc.GetCursorInfo().mLineMask == 0);
	return true;
}

bool ATTestEmulationCRTCCursorResetClearsInfo(ATPortableTestContext& context) {
	ATCRTCEmulator crtc = MakeCRTC(ATCRTCEmulator::ChipModel::MC6845,80.0f);
	SetDisplay(crtc);
	SetVisibleCursor(crtc, 0, 0, 7);
	crtc.Advance(8.0f); // one quarter of a blink period at a 1 Hz field rate
	AT_PORTABLE_TEST_ASSERT(context, crtc.GetCursorInfo().mLineMask != 0);
	crtc.Reset();
	AT_PORTABLE_TEST_ASSERT(context, crtc.GetCursorInfo().mLineMask == 0);
	AT_PORTABLE_TEST_ASSERT(context, crtc.GetCursorInfo().mRow == 0 && crtc.GetCursorInfo().mCol == 0);
	SetDisplay(crtc); crtc.WriteByte(10,0x40); crtc.Advance(0);
	AT_PORTABLE_TEST_ASSERT(context, !crtc.GetCursorInfo().mLineMask);
	return true;
}

bool ATTestEmulationCRTCCursorRasterRanges(ATPortableTestContext& context) {
	ATCRTCEmulator crtc=MakeCRTC(); crtc.WriteByte(1,1); crtc.WriteByte(6,1);
	for(unsigned height=1;height<=32;++height) {
		crtc.WriteByte(9,uint8(height-1));
		for(unsigned first=0;first<height;++first) for(unsigned last=0;last<32;++last) {
			SetVisibleCursor(crtc,0,uint8(first),uint8(last));
			uint32 expected=0;
			for(unsigned raster=0;raster<height;++raster) {
				// With the end comparator outside the cell, the cursor latch stays on.
				const bool on=last>=height || (first<=last ? raster>=first && raster<=last : raster>=first || raster<=last);
				if(on) expected|=UINT32_C(1)<<raster;
			}
			AT_PORTABLE_TEST_ASSERT(context, crtc.GetCursorInfo().mLineMask==expected);
		}
		if(height<32) { SetVisibleCursor(crtc,0,uint8(height),0); AT_PORTABLE_TEST_ASSERT(context, !crtc.GetCursorInfo().mLineMask); }
	}
	return true;
}

bool ATTestEmulationCRTCTransparentAddress(ATPortableTestContext& context) {
	ATCRTCEmulator mc = MakeCRTC();
	ATCRTCEmulator sy = MakeCRTC(ATCRTCEmulator::ChipModel::SY6545);
	sy.WriteByte(18, 0x3F);
	sy.WriteByte(19, 0xFE);
	AT_PORTABLE_TEST_ASSERT(context, sy.GetTranspAccessAddr() == 0x3FFE);
	sy.IncrementTranspAccessAddr();
	AT_PORTABLE_TEST_ASSERT(context, sy.GetTranspAccessAddr() == 0x3FFF);
	sy.IncrementTranspAccessAddr();
	AT_PORTABLE_TEST_ASSERT(context, sy.GetTranspAccessAddr() == 0);
	sy.WriteByte(18, 0x12);
	sy.WriteByte(19, 0xFF);
	sy.IncrementTranspAccessAddr();
	AT_PORTABLE_TEST_ASSERT(context, sy.GetTranspAccessAddr() == 0x1300);
	AT_PORTABLE_TEST_ASSERT(context, mc.GetTranspAccessAddr() == 0);
	return true;
}

bool ATTestEmulationCRTCVBlankBoundaries(ATPortableTestContext& context) {
	ATCRTCEmulator crtc = MakeCRTC();
	SetDisplay(crtc);
	AT_PORTABLE_TEST_ASSERT(context, !crtc.IsInVBLANK(0));
	AT_PORTABLE_TEST_ASSERT(context, !crtc.IsInVBLANK(39));
	AT_PORTABLE_TEST_ASSERT(context, crtc.IsInVBLANK(40));
	AT_PORTABLE_TEST_ASSERT(context, crtc.IsInVBLANK(79));
	AT_PORTABLE_TEST_ASSERT(context, !crtc.IsInVBLANK(80));
	return true;
}

bool ATTestEmulationCRTCTranspLatchBoundaries(ATPortableTestContext& context) {
	ATCRTCEmulator crtc = MakeCRTC(ATCRTCEmulator::ChipModel::SY6545);
	SetDisplay(crtc);
	// Active display ends at x=6. Reads need four cycles; edge cases follow the
	// SY6545 application note's stated truncation and retry behavior.
	AT_PORTABLE_TEST_ASSERT(context, crtc.AccessTranspLatch(0) == 10);
	AT_PORTABLE_TEST_ASSERT(context, crtc.AccessTranspLatch(6) == 10);
	AT_PORTABLE_TEST_ASSERT(context, crtc.AccessTranspLatch(8) == 11);
	AT_PORTABLE_TEST_ASSERT(context, crtc.AccessTranspLatch(9) == 20);
	AT_PORTABLE_TEST_ASSERT(context, crtc.AccessTranspLatch(40) == 44);
	return true;
}
