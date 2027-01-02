//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2015 Avery Lee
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

#include <displaysettings.h>
#include <algorithm>
#include <cmath>

vdrect32f ATComputeDisplayFrame(const ATDisplayFrameParameters& p) {
	if (!std::isfinite(p.mViewportWidth) || !std::isfinite(p.mViewportHeight) ||
		!std::isfinite(p.mPixelAspectRatio) || !std::isfinite(p.mZoom) ||
		!std::isfinite(p.mPan.x) || !std::isfinite(p.mPan.y) ||
		p.mViewportWidth <= 0 || p.mViewportHeight <= 0 || p.mZoom <= 0 ||
		p.mPixelAspectRatio <= 0 || p.mRawWidth <= 0 || p.mRawHeight <= 0 ||
		p.mFrameWidth <= 0 || p.mFrameHeight <= 0 || p.mStretchMode >= kATDisplayStretchModeCount)
		return {};

	float w = p.mViewportWidth;
	float h = p.mViewportHeight;

	if (p.mStretchMode == kATDisplayStretchMode_PreserveAspectRatio || p.mStretchMode == kATDisplayStretchMode_IntegralPreserveAspectRatio) {
		const float sourceWidth = (float)p.mRawWidth * p.mPixelAspectRatio;
		const float sourceHeight = (float)p.mRawHeight;
		if (!std::isfinite(sourceWidth) || sourceWidth <= 0 || !std::isfinite(sourceHeight) || sourceHeight <= 0)
			return {};
		float scale = std::min(w / sourceWidth, h / sourceHeight);

		if (p.mStretchMode == kATDisplayStretchMode_IntegralPreserveAspectRatio && scale > 1)
			scale = floorf(scale * 1.0001f);

		w = sourceWidth * scale;
		h = sourceHeight * scale;
	} else if (p.mStretchMode == kATDisplayStretchMode_SquarePixels || p.mStretchMode == kATDisplayStretchMode_Integral) {
		const float sourceWidth = (float)p.mFrameWidth;
		const float sourceHeight = (float)p.mFrameHeight;
		if (!std::isfinite(sourceWidth) || sourceWidth <= 0 || !std::isfinite(sourceHeight) || sourceHeight <= 0)
			return {};
		const float integralScale = floorf(std::min(w / sourceWidth, h / sourceHeight));

		if (integralScale < 1 || p.mStretchMode == kATDisplayStretchMode_SquarePixels) {
			if (w * sourceHeight < h * sourceWidth)
				h = (sourceHeight * w) / sourceWidth;
			else
				w = (sourceWidth * h) / sourceHeight;
		} else {
			w = sourceWidth * integralScale;
			h = sourceHeight * integralScale;
		}
	}

	w *= p.mZoom;
	h *= p.mZoom;
	if (!std::isfinite(w) || !std::isfinite(h) || w <= 0 || h <= 0)
		return {};

	const vdfloat2 relativeSourceOrigin = vdfloat2(0.5f, 0.5f) - p.mPan;
	vdrect32f r(
		w * (relativeSourceOrigin.x - 1.0f),
		h * (relativeSourceOrigin.y - 1.0f),
		w * relativeSourceOrigin.x,
		h * relativeSourceOrigin.y
	);
	r.translate(p.mViewportWidth * 0.5f, p.mViewportHeight * 0.5f);

	const vdrect32f error(
		r.left - roundf(r.left), r.top - roundf(r.top),
		r.right - roundf(r.right), r.bottom - roundf(r.bottom)
	);
	r.translate(-0.5f * (error.left + error.right), -0.5f * (error.top + error.bottom));
	if (!std::isfinite(r.left) || !std::isfinite(r.top) || !std::isfinite(r.right) || !std::isfinite(r.bottom))
		return {};
	return r;
}

ATDisplayFilterParameters ATComputeDisplayFilter(ATDisplayFilterMode mode, int sharpness, int multipleX, int multipleY, bool highArtifacting) {
	ATDisplayFilterParameters result;
	switch (mode) {
		case kATDisplayFilterMode_Point:
			result.mMode = IVDVideoDisplay::kFilterPoint;
			break;
		case kATDisplayFilterMode_Bilinear:
		case kATDisplayFilterMode_SharpBilinear:
			result.mMode = IVDVideoDisplay::kFilterBilinear;
			if (mode == kATDisplayFilterMode_SharpBilinear) {
				static const float kFactors[5] = { 1.259f, 1.587f, 2.0f, 2.520f, 3.175f };
				const int index = std::clamp(sharpness, -2, 2) + 2;
				const float factor = kFactors[index];
				const float mx = (float)std::max(1, multipleX);
				const float my = (float)std::max(1, multipleY);
				result.mSharpnessX = highArtifacting ? 1.0f : std::max(1.0f, factor / mx);
				result.mSharpnessY = std::max(1.0f, factor / my);
			}
			break;
		case kATDisplayFilterMode_Bicubic:
			result.mMode = IVDVideoDisplay::kFilterBicubic;
			break;
		case kATDisplayFilterMode_AnySuitable:
			result.mMode = IVDVideoDisplay::kFilterAnySuitable;
			break;
		default:
			break;
	}
	return result;
}

ATDisplayFilterMode ATNextDisplayFilterMode(ATDisplayFilterMode mode) {
	switch (mode) {
		case kATDisplayFilterMode_Point: return kATDisplayFilterMode_Bilinear;
		case kATDisplayFilterMode_Bilinear: return kATDisplayFilterMode_SharpBilinear;
		case kATDisplayFilterMode_SharpBilinear: return kATDisplayFilterMode_Bicubic;
		case kATDisplayFilterMode_Bicubic: return kATDisplayFilterMode_AnySuitable;
		case kATDisplayFilterMode_AnySuitable: return kATDisplayFilterMode_Point;
		default: return kATDisplayFilterMode_Point;
	}
}
