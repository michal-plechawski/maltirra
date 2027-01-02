//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2022 Avery Lee
//
//	This program is free software; you can redistribute it and/or modify
//	it under the terms of the GNU General Public License as published by
//	the Free Software Foundation; either version 2 of the License, or
//	(at your option) any later version.
//
//	This program is distributed in the hope that it will be useful,
//	but WITHOUT ANY WARRANTY; without even the implied warranty of
//	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//	GNU General Public License for more details.
//
//	You should have received a copy of the GNU General Public License
//	along with this program; if not, write to the Free Software
//	Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

#include <displaypanzoom.h>
#include <algorithm>
#include <cmath>

namespace {
bool IsFiniteState(const ATDisplayPanZoomState& state) {
	return std::isfinite(state.mZoom) && state.mZoom > 0 && std::isfinite(state.mPan.x) && std::isfinite(state.mPan.y);
}

bool GetAreaSize(const vdrect32f& area, float& width, float& height) {
	if (!std::isfinite(area.left) || !std::isfinite(area.top) || !std::isfinite(area.right) || !std::isfinite(area.bottom))
		return false;

	width = area.width();
	height = area.height();
	return std::isfinite(width) && std::isfinite(height) && width > 0 && height > 0;
}

vdfloat2 ClampPan(const vdfloat2& pan) {
	return { std::clamp(pan.x, -10.0f, 10.0f), std::clamp(pan.y, -10.0f, 10.0f) };
}
}

ATDisplayPanZoomState ATComputeDisplayPanDrag(const ATDisplayPanZoomState& state, const vdrect32f& outputArea, const vdfloat2& delta) {
	if (!IsFiniteState(state) || !std::isfinite(delta.x) || !std::isfinite(delta.y))
		return state;

	float width, height;
	if (!GetAreaSize(outputArea, width, height))
		return state;

	ATDisplayPanZoomState result = state;
	result.mPan = ClampPan(state.mPan - vdfloat2(delta.x / width, delta.y / height));
	return result;
}

ATDisplayPanZoomState ATComputeDisplayZoom(const ATDisplayPanZoomState& state, const vdrect32f& outputArea, const vdfloat2& anchor, float wheelDelta) {
	if (!IsFiniteState(state) || !std::isfinite(anchor.x) || !std::isfinite(anchor.y) || !std::isfinite(wheelDelta))
		return state;

	// This bound safely exceeds the exponent needed to reach either zoom clamp,
	// while keeping powf finite for every valid current zoom.
	const float exponent = std::clamp(wheelDelta / 20.0f, -32.0f, 32.0f);
	ATDisplayPanZoomState result = state;
	result.mZoom = std::clamp(state.mZoom * powf(2.0f, exponent), 0.01f, 100.0f);

	float width, height;
	if (!GetAreaSize(outputArea, width, height))
		return result;

	vdfloat2 origin;
	origin.x = (anchor.x - outputArea.left) / width - 0.5f;
	origin.y = (anchor.y - outputArea.top) / height - 0.5f;
	if (!std::isfinite(origin.x) || !std::isfinite(origin.y))
		return state;

	result.mPan = ClampPan(state.mPan + (origin - state.mPan) * (result.mZoom / state.mZoom - 1.0f));
	return result;
}
