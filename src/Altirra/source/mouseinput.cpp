//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2014 Avery Lee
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

#include <mouseinput.h>
#include <inputmanager.h>
#include <vd2/system/math.h>
#include <algorithm>
#include <cmath>
#include <iterator>

namespace {
	constexpr uint32 kMouseButtonCodes[] = {
		kATInputCode_MouseLMB,
		kATInputCode_MouseRMB,
		kATInputCode_MouseMMB,
		kATInputCode_MouseX1B,
		kATInputCode_MouseX2B
	};

	int MapAxisToFixed(int point, int start, int extent) {
		if (extent <= 1)
			return 0;

		return VDRoundToInt((point - start) * (131072.0 / (extent - 1)) - 65536.0);
	}

	float MapAxisToUnit(int point, int start, int extent) {
		if (extent <= 1)
			return 0.0f;

		return (float)(point - start) * (2.0f / (float)(extent - 1)) - 1.0f;
	}
}

vdpoint32 ATMapMousePadPosition(const vdrect32& area, const vdpoint32& point) {
	return vdpoint32(
		MapAxisToFixed(point.x, area.left, area.width()),
		MapAxisToFixed(point.y, area.top, area.height()));
}

vdpoint32 ATMapMouseVirtualStickPosition(const vdrect32& area, const vdpoint32& point) {
	const float width = (float)area.width() - 1.0f;
	const float height = (float)area.height() - 1.0f;
	if (width <= 0 || height <= 0)
		return {};

	float x = MapAxisToUnit(point.x, area.left, area.width());
	float y = MapAxisToUnit(point.y, area.top, area.height());
	if (width > height)
		x *= width / height;
	else if (height > width)
		y *= height / width;

	return vdpoint32(VDRoundToInt32(x * 0x1.0p+17f), VDRoundToInt32(y * 0x1.0p+17f));
}

ATMouseInput::~ATMouseInput() {
	Detach();
}

void ATMouseInput::Attach(ATInputManager *inputManager) {
	if (mpInputManager == inputManager)
		return;

	Detach();
	mpInputManager = inputManager;
}

void ATMouseInput::Detach() {
	ReleaseButtons();
	mpInputManager = nullptr;
	mbCaptured = false;
	mbHasLastPoint = false;
	mRelativeRemainderX = 0;
	mRelativeRemainderY = 0;
}

void ATMouseInput::SetCaptured(bool captured) {
	if (mbCaptured == captured)
		return;

	mbCaptured = captured;
	mbHasLastPoint = false;
	mRelativeRemainderX = 0;
	mRelativeRemainderY = 0;
	if (!captured)
		ReleaseButtons();
}

void ATMouseInput::ReleaseButtons() {
	if (mpInputManager) {
		for(uint32 i = 0; i < vdcountof(kMouseButtonCodes); ++i) {
			if (mbHeldButtons[i]) {
				mbHeldButtons[i] = false;
				mpInputManager->OnButtonUp(0, (int)kMouseButtonCodes[i]);
			}
		}
		if (mpInputManager)
			mpInputManager->SetMouseVirtualStickPos(0, 0);
	}
	std::fill(std::begin(mbHeldButtons), std::end(mbHeldButtons), false);
}

bool ATMouseInput::IsPadPoint(const vdpoint32& point, const ATMouseInputGeometry& geometry) const {
	return geometry.mPadArea.contains(point);
}

void ATMouseInput::UpdateAbsolutePosition(const ATNativeInputEvent& event, const ATMouseInputGeometry& geometry) {
	if (!mpInputManager)
		return;
	if (mpInputManager->HasNonBeamPointer() && !IsPadPoint(event.mPosition, geometry))
		return;

	const vdpoint32 padPos = ATMapMousePadPosition(geometry.mPadArea, event.mPosition);
	mpInputManager->SetMousePadPos(padPos.x, padPos.y);

	if (geometry.mpMapToBeam) {
		vdfloat2 beamPos((float)event.mPosition.x, (float)event.mPosition.y);
		if (geometry.mpMapToBeam(beamPos)) {
			const int beamX = VDRoundToInt((beamPos.x - 128.0f) * (65536.0f / 94.0f));
			const int beamY = VDRoundToInt((beamPos.y - 128.0f) * (65536.0f / 188.0f));
			mpInputManager->SetMouseBeamPos(beamX, beamY);
		}
	}

	const vdpoint32 stickPos = ATMapMouseVirtualStickPosition(geometry.mPadArea, event.mPosition);
	mpInputManager->SetMouseVirtualStickPos(stickPos.x, stickPos.y);
}

ATMouseInputResult ATMouseInput::HandleEvent(const ATNativeInputEvent& event, bool running, const ATMouseInputGeometry& geometry) {
	ATMouseInputResult result;
	if (!mpInputManager)
		return result;

	if (event.mType == ATNativeInputType::PointerUp) {
		if (event.mButton < vdcountof(kMouseButtonCodes) && mbHeldButtons[event.mButton]) {
			mbHeldButtons[event.mButton] = false;
			mpInputManager->OnButtonUp(0, (int)kMouseButtonCodes[event.mButton]);
			result.mbHandled = true;
		} else if (mpInputManager->IsMouseMapped() && (mbCaptured || mpInputManager->IsMouseAbsoluteMode())) {
			result.mbHandled = true;
		}
		return result;
	}

	if (event.mType == ATNativeInputType::PointerLeave) {
		mpInputManager->SetMouseVirtualStickPos(0, 0);
		return result;
	}

	if (event.mModifiers & kATNativeInputAlt)
		return result;
	if (!mpInputManager->IsMouseMapped())
		return result;

	const bool absoluteMode = mpInputManager->IsMouseAbsoluteMode();
	const bool padPoint = IsPadPoint(event.mPosition, geometry);
	const bool nonBeamPointAllowed = !mpInputManager->HasNonBeamPointer() || padPoint;

	if (event.mType == ATNativeInputType::PointerDown) {
		if (!nonBeamPointAllowed)
			return result;
		if (event.mButton == 2 && mbCaptured && !mpInputManager->IsInputMapped(0, kATInputCode_MouseMMB)) {
			result.mbHandled = true;
			result.mbRelease = true;
			SetCaptured(false);
			return result;
		}
		if (!running)
			return result;

		if (mbAutoCapture && !mbCaptured) {
			if (event.mButton == 0) {
				result.mbHandled = true;
				result.mbCapture = true;
			}
			return result;
		}

		if (!mbCaptured && !absoluteMode)
			return result;

		result.mbHandled = true;
		if (absoluteMode)
			UpdateAbsolutePosition(event, geometry);

		if (event.mButton < vdcountof(kMouseButtonCodes)) {
			if (!mbHeldButtons[event.mButton]) {
				mbHeldButtons[event.mButton] = true;
				mpInputManager->OnButtonDown(0, (int)kMouseButtonCodes[event.mButton]);
			}
		}
		return result;
	}

	if (event.mType == ATNativeInputType::PointerMove || event.mType == ATNativeInputType::PointerEnter) {
		if (mbCaptured && !absoluteMode) {
			float dx = 0, dy = 0;
			if (event.mbHasRelativeMotion) {
				dx = event.mDeltaX;
				dy = event.mDeltaY;
			} else if (mbHasLastPoint) {
				dx = (float)(event.mPosition.x - mLastPoint.x);
				dy = (float)(event.mPosition.y - mLastPoint.y);
			}
			mLastPoint = event.mPosition;
			mbHasLastPoint = true;
			mRelativeRemainderX += dx;
			mRelativeRemainderY += dy;
			const int ideltaX = (int)std::trunc(mRelativeRemainderX);
			const int ideltaY = (int)std::trunc(mRelativeRemainderY);
			mRelativeRemainderX -= (float)ideltaX;
			mRelativeRemainderY -= (float)ideltaY;
			if (ideltaX || ideltaY)
				mpInputManager->OnMouseMove(0, ideltaX, ideltaY);
			result.mbHandled = true;
			return result;
		}

		if (absoluteMode && (mbCaptured || !mbAutoCapture) && nonBeamPointAllowed) {
			UpdateAbsolutePosition(event, geometry);
			result.mbHandled = true;
		}
		return result;
	}

	if (event.mType == ATNativeInputType::Scroll) {
		if (!running || (event.mModifiers & kATNativeInputControl))
			return result;
		float dx = event.mScrollX;
		float dy = event.mScrollY;
		if (event.mbPreciseScroll) {
			dx /= 10.0f;
			dy /= 10.0f;
		}
		if (event.mbScrollDirectionInverted) {
			dx = -dx;
			dy = -dy;
		}
		// AppKit positive deltas mean wheel-up/left, while the shared input
		// manager uses negative deltas for those directions.
		dx = -dx;
		dy = -dy;
		if (dy)
			result.mbHandled = mpInputManager->OnMouseWheel(0, dy);
		if (dx)
			result.mbHandled = mpInputManager->OnMouseHWheel(0, dx) || result.mbHandled;
	}

	return result;
}
