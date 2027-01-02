#include <at/attest/portabletest.h>
#include <displaysettings.h>
#include <cmath>
#include <limits>

namespace {
bool Near(float actual, float expected) {
	return std::fabs(actual - expected) < 0.001f;
}

bool RectIs(const vdrect32f& r, float left, float top, float right, float bottom) {
	return Near(r.left, left) && Near(r.top, top) && Near(r.right, right) && Near(r.bottom, bottom);
}

ATDisplayFrameParameters Frame(float viewportWidth, float viewportHeight, ATDisplayStretchMode mode) {
	ATDisplayFrameParameters p;
	p.mViewportWidth = viewportWidth;
	p.mViewportHeight = viewportHeight;
	p.mRawWidth = 20;
	p.mRawHeight = 10;
	p.mFrameWidth = 30;
	p.mFrameHeight = 20;
	p.mPixelAspectRatio = 1.5f;
	p.mStretchMode = mode;
	return p;
}
}

bool ATTestAltirraDisplayFrameAllStretchModes(ATPortableTestContext& context) {
	AT_PORTABLE_TEST_ASSERT(context, RectIs(ATComputeDisplayFrame(Frame(83, 80, kATDisplayStretchMode_Unconstrained)), 0, 0, 83, 80));
	AT_PORTABLE_TEST_ASSERT(context, RectIs(ATComputeDisplayFrame(Frame(83, 80, kATDisplayStretchMode_PreserveAspectRatio)), 0, 26.1667f, 83, 53.8333f));
	AT_PORTABLE_TEST_ASSERT(context, RectIs(ATComputeDisplayFrame(Frame(83, 80, kATDisplayStretchMode_SquarePixels)), 0, 12.3333f, 83, 67.6667f));
	AT_PORTABLE_TEST_ASSERT(context, RectIs(ATComputeDisplayFrame(Frame(83, 80, kATDisplayStretchMode_Integral)), 12, 20, 72, 60));
	AT_PORTABLE_TEST_ASSERT(context, RectIs(ATComputeDisplayFrame(Frame(83, 80, kATDisplayStretchMode_IntegralPreserveAspectRatio)), 12, 30, 72, 50));
	return true;
}

bool ATTestAltirraDisplayFrameSmallScaleSnapZoomAndPan(ATPortableTestContext& context) {
	AT_PORTABLE_TEST_ASSERT(context, RectIs(ATComputeDisplayFrame(Frame(10, 5, kATDisplayStretchMode_PreserveAspectRatio)), 0, 0.8333f, 10, 4.1667f));
	AT_PORTABLE_TEST_ASSERT(context, RectIs(ATComputeDisplayFrame(Frame(10, 5, kATDisplayStretchMode_SquarePixels)), 1.25f, 0, 8.75f, 5));
	AT_PORTABLE_TEST_ASSERT(context, RectIs(ATComputeDisplayFrame(Frame(10, 5, kATDisplayStretchMode_Integral)), 1.25f, 0, 8.75f, 5));

	auto p = Frame(100, 80, kATDisplayStretchMode_Unconstrained);
	p.mZoom = 0.5f;
	p.mPan = { 0.05f, 0 };
	AT_PORTABLE_TEST_ASSERT(context, RectIs(ATComputeDisplayFrame(p), 23, 20, 73, 60));
	p.mZoom = 2;
	p.mPan = { 0.1f, 0.2f };
	AT_PORTABLE_TEST_ASSERT(context, RectIs(ATComputeDisplayFrame(p), -70, -72, 130, 88));
	return true;
}

bool ATTestAltirraDisplayFrameInvalidGeometry(ATPortableTestContext& context) {
	auto p = Frame(0, 80, kATDisplayStretchMode_PreserveAspectRatio);
	AT_PORTABLE_TEST_ASSERT(context, RectIs(ATComputeDisplayFrame(p), 0, 0, 0, 0));
	p = Frame(100, 80, kATDisplayStretchMode_PreserveAspectRatio);
	p.mRawWidth = 0;
	AT_PORTABLE_TEST_ASSERT(context, RectIs(ATComputeDisplayFrame(p), 0, 0, 0, 0));
	p = Frame(100, 80, kATDisplayStretchMode_SquarePixels);
	p.mFrameHeight = 0;
	AT_PORTABLE_TEST_ASSERT(context, RectIs(ATComputeDisplayFrame(p), 0, 0, 0, 0));
	p = Frame(100, 80, kATDisplayStretchMode_Unconstrained);
	p.mPixelAspectRatio = std::numeric_limits<float>::infinity();
	AT_PORTABLE_TEST_ASSERT(context, RectIs(ATComputeDisplayFrame(p), 0, 0, 0, 0));
	p = Frame(100, 80, kATDisplayStretchMode_Unconstrained);
	p.mZoom = std::numeric_limits<float>::quiet_NaN();
	AT_PORTABLE_TEST_ASSERT(context, RectIs(ATComputeDisplayFrame(p), 0, 0, 0, 0));
	return true;
}

bool ATTestAltirraDisplayFilterCycleAndModes(ATPortableTestContext& context) {
	const ATDisplayFilterMode expected[] = {
		kATDisplayFilterMode_Bilinear,
		kATDisplayFilterMode_SharpBilinear,
		kATDisplayFilterMode_Bicubic,
		kATDisplayFilterMode_AnySuitable,
		kATDisplayFilterMode_Point
	};
	ATDisplayFilterMode mode = kATDisplayFilterMode_Point;
	for (ATDisplayFilterMode next : expected) {
		mode = ATNextDisplayFilterMode(mode);
		AT_PORTABLE_TEST_ASSERT(context, mode == next);
	}
	AT_PORTABLE_TEST_ASSERT(context, ATNextDisplayFilterMode((ATDisplayFilterMode)99) == kATDisplayFilterMode_Point);
	AT_PORTABLE_TEST_ASSERT(context, ATComputeDisplayFilter(kATDisplayFilterMode_Point, 0, 2, 2, false).mMode == IVDVideoDisplay::kFilterPoint);
	AT_PORTABLE_TEST_ASSERT(context, ATComputeDisplayFilter(kATDisplayFilterMode_Bilinear, 0, 2, 2, false).mMode == IVDVideoDisplay::kFilterBilinear);
	AT_PORTABLE_TEST_ASSERT(context, ATComputeDisplayFilter(kATDisplayFilterMode_Bicubic, 0, 2, 2, false).mMode == IVDVideoDisplay::kFilterBicubic);
	AT_PORTABLE_TEST_ASSERT(context, ATComputeDisplayFilter(kATDisplayFilterMode_AnySuitable, 0, 2, 2, false).mMode == IVDVideoDisplay::kFilterAnySuitable);
	return true;
}

bool ATTestAltirraDisplayFilterSharpnessAndArtifacting(ATPortableTestContext& context) {
	const float factors[] = { 1.259f, 1.587f, 2.0f, 2.520f, 3.175f };
	for (int i = 0; i < 5; ++i) {
		const auto result = ATComputeDisplayFilter(kATDisplayFilterMode_SharpBilinear, i - 2, 1, 1, false);
		AT_PORTABLE_TEST_ASSERT(context, result.mMode == IVDVideoDisplay::kFilterBilinear && Near(result.mSharpnessX, factors[i]) && Near(result.mSharpnessY, factors[i]));
	}
	const auto high = ATComputeDisplayFilter(kATDisplayFilterMode_SharpBilinear, 0, 2, 1, true);
	AT_PORTABLE_TEST_ASSERT(context, Near(high.mSharpnessX, 1) && Near(high.mSharpnessY, 2));
	const auto invalidMultiples = ATComputeDisplayFilter(kATDisplayFilterMode_SharpBilinear, 0, 0, -4, false);
	AT_PORTABLE_TEST_ASSERT(context, Near(invalidMultiples.mSharpnessX, 2) && Near(invalidMultiples.mSharpnessY, 2));
	const auto clampedLow = ATComputeDisplayFilter(kATDisplayFilterMode_SharpBilinear, std::numeric_limits<int>::min(), 1, 1, false);
	const auto clampedHigh = ATComputeDisplayFilter(kATDisplayFilterMode_SharpBilinear, std::numeric_limits<int>::max(), 1, 1, false);
	AT_PORTABLE_TEST_ASSERT(context, Near(clampedLow.mSharpnessX, factors[0]) && Near(clampedHigh.mSharpnessY, factors[4]));
	return true;
}
