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

#ifndef f_AT_DISPLAYSETTINGS_H
#define f_AT_DISPLAYSETTINGS_H

#include <vd2/system/vectors.h>
#include <vd2/VDDisplay/display.h>
#include <uitypes.h>

struct ATDisplayFrameParameters {
	float mViewportWidth = 0;
	float mViewportHeight = 0;
	int mRawWidth = 1;
	int mRawHeight = 1;
	int mFrameWidth = 1;
	int mFrameHeight = 1;
	float mPixelAspectRatio = 1;
	float mZoom = 1;
	vdfloat2 mPan = { 0, 0 };
	ATDisplayStretchMode mStretchMode = kATDisplayStretchMode_PreserveAspectRatio;
};

vdrect32f ATComputeDisplayFrame(const ATDisplayFrameParameters& parameters);

struct ATDisplayFilterParameters {
	IVDVideoDisplay::FilterMode mMode = IVDVideoDisplay::kFilterAnySuitable;
	float mSharpnessX = 1;
	float mSharpnessY = 1;
};

ATDisplayFilterParameters ATComputeDisplayFilter(ATDisplayFilterMode mode, int sharpness, int multipleX, int multipleY, bool highArtifacting);
ATDisplayFilterMode ATNextDisplayFilterMode(ATDisplayFilterMode mode);

#endif
