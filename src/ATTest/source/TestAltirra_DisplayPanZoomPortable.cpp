#include <at/attest/portabletest.h>
#include <displaypanzoom.h>
#include <cmath>
#include <limits>

namespace {
bool Near(float actual, float expected) {
	return std::fabs(actual - expected) < 0.0001f;
}

bool Same(const ATDisplayPanZoomState& a, const ATDisplayPanZoomState& b) {
	return a.mZoom == b.mZoom && a.mPan.x == b.mPan.x && a.mPan.y == b.mPan.y;
}

bool Has(const ATDisplayPanZoomState& state, float zoom, float panX, float panY) {
	return Near(state.mZoom, zoom) && Near(state.mPan.x, panX) && Near(state.mPan.y, panY);
}
}

bool ATTestAltirraDisplayPanDragSignedAndScaled(ATPortableTestContext& context) {
	const vdrect32f area(100, 50, 500, 250);
	ATDisplayPanZoomState state { 2, { 0.2f, -0.1f } };
	auto result = ATComputeDisplayPanDrag(state, area, { 40, -20 });
	AT_PORTABLE_TEST_ASSERT(context, Has(result, 2, 0.1f, 0));
	result = ATComputeDisplayPanDrag(result, area, { -80, 40 });
	AT_PORTABLE_TEST_ASSERT(context, Has(result, 2, 0.3f, -0.2f));
	result = ATComputeDisplayPanDrag(state, vdrect32f(0, 0, 800, 400), { 40, -20 });
	AT_PORTABLE_TEST_ASSERT(context, Has(result, 2, 0.15f, -0.05f));
	return true;
}

bool ATTestAltirraDisplayZoomWindowsCurveAndPanCompensation(ATPortableTestContext& context) {
	const vdrect32f area(100, 50, 500, 250);
	const ATDisplayPanZoomState centered { 2, { 0.2f, -0.1f } };
	auto result = ATComputeDisplayZoom(centered, area, { 300, 150 }, 20);
	AT_PORTABLE_TEST_ASSERT(context, Has(result, 4, 0, 0));
	result = ATComputeDisplayZoom({ 1, { 0, 0 } }, area, { 100, 50 }, 20);
	AT_PORTABLE_TEST_ASSERT(context, Has(result, 2, -0.5f, -0.5f));
	result = ATComputeDisplayZoom({ 1, { 0, 0 } }, area, { 500, 250 }, 20);
	AT_PORTABLE_TEST_ASSERT(context, Has(result, 2, 0.5f, 0.5f));

	const float rootTwo = std::sqrt(2.0f);
	result = ATComputeDisplayZoom({ 1, { 0.25f, -0.25f } }, area, { 100, 250 }, 10);
	AT_PORTABLE_TEST_ASSERT(context, Has(result, rootTwo, 0.25f + (-0.75f) * (rootTwo - 1), -0.25f + (0.75f) * (rootTwo - 1)));
	return true;
}

bool ATTestAltirraDisplayZoomRepeatedAndClamped(ATPortableTestContext& context) {
	const vdrect32f area(0, 0, 400, 200);
	auto result = ATComputeDisplayZoom({ 1, { 0, 0 } }, area, { 200, 100 }, 10);
	result = ATComputeDisplayZoom(result, area, { 200, 100 }, 10);
	AT_PORTABLE_TEST_ASSERT(context, Has(result, 2, 0, 0));
	result = ATComputeDisplayZoom({ 90, { 0.25f, -0.25f } }, area, { 400, 200 }, 20);
	AT_PORTABLE_TEST_ASSERT(context, Has(result, 100, 0.2777778f, -0.1666667f));
	result = ATComputeDisplayZoom({ 100, { 0.25f, -0.25f } }, area, { 400, 200 }, 20);
	AT_PORTABLE_TEST_ASSERT(context, Has(result, 100, 0.25f, -0.25f));
	result = ATComputeDisplayZoom({ 0.02f, { 0.25f, -0.25f } }, area, { 0, 0 }, -20);
	AT_PORTABLE_TEST_ASSERT(context, Has(result, 0.01f, 0.625f, -0.125f));
	result = ATComputeDisplayZoom({ 1, { 9, -9 } }, area, { 400, 0 }, -20);
	AT_PORTABLE_TEST_ASSERT(context, Has(result, 0.5f, 10, -10));
	result = ATComputeDisplayZoom({ 1, { 0, 0 } }, area, { 200, 100 }, std::numeric_limits<float>::max());
	AT_PORTABLE_TEST_ASSERT(context, Has(result, 100, 0, 0));
	result = ATComputeDisplayZoom({ 1, { 0, 0 } }, area, { 200, 100 }, -std::numeric_limits<float>::max());
	AT_PORTABLE_TEST_ASSERT(context, Has(result, 0.01f, 0, 0));
	return true;
}

bool ATTestAltirraDisplayPanZoomEmptyAndInvalidInputs(ATPortableTestContext& context) {
	const ATDisplayPanZoomState initial { 2, { 0.25f, -0.5f } };
	const vdrect32f empty(10, 20, 10, 20);
	auto result = ATComputeDisplayZoom(initial, empty, { 10, 20 }, 20);
	AT_PORTABLE_TEST_ASSERT(context, Has(result, 4, initial.mPan.x, initial.mPan.y));
	AT_PORTABLE_TEST_ASSERT(context, Same(ATComputeDisplayPanDrag(initial, empty, { 1, 1 }), initial));

	const float nan = std::numeric_limits<float>::quiet_NaN();
	const float inf = std::numeric_limits<float>::infinity();
	AT_PORTABLE_TEST_ASSERT(context, Same(ATComputeDisplayPanDrag(initial, vdrect32f(0, 0, 100, 100), { nan, 0 }), initial));
	AT_PORTABLE_TEST_ASSERT(context, Same(ATComputeDisplayPanDrag(initial, vdrect32f(0, 0, inf, 100), { 1, 1 }), initial));
	AT_PORTABLE_TEST_ASSERT(context, Same(ATComputeDisplayZoom(initial, vdrect32f(0, 0, 100, 100), { nan, 50 }, 20), initial));
	AT_PORTABLE_TEST_ASSERT(context, Same(ATComputeDisplayZoom(initial, vdrect32f(0, 0, 100, 100), { 50, 50 }, inf), initial));
	AT_PORTABLE_TEST_ASSERT(context, Same(ATComputeDisplayZoom(initial, vdrect32f(0, 0, 100, 100), { inf, 50 }, 20), initial));
	result = ATComputeDisplayZoom({ 0, initial.mPan }, vdrect32f(0, 0, 100, 100), { 50, 50 }, 20);
	AT_PORTABLE_TEST_ASSERT(context, result.mZoom == 0 && result.mPan == initial.mPan);
	result = ATComputeDisplayPanDrag({ nan, initial.mPan }, vdrect32f(0, 0, 100, 100), { 1, 1 });
	AT_PORTABLE_TEST_ASSERT(context, std::isnan(result.mZoom) && result.mPan == initial.mPan);
	return true;
}
