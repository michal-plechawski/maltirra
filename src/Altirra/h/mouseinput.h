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

#ifndef f_AT_MOUSEINPUT_H
#define f_AT_MOUSEINPUT_H

#include <at/atnativeui/nativeinput.h>
#include <vd2/system/function.h>
#include <vd2/system/vectors.h>

class ATInputManager;

struct ATMouseInputGeometry {
	vdrect32 mPadArea {};
	vdfunction<bool(vdfloat2&)> mpMapToBeam;
};

struct ATMouseInputResult {
	bool mbHandled = false;
	bool mbCapture = false;
	bool mbRelease = false;
};

vdpoint32 ATMapMousePadPosition(const vdrect32& area, const vdpoint32& point);
vdpoint32 ATMapMouseVirtualStickPosition(const vdrect32& area, const vdpoint32& point);

class ATMouseInput {
public:
	ATMouseInput() = default;
	~ATMouseInput();

	ATMouseInput(const ATMouseInput&) = delete;
	ATMouseInput& operator=(const ATMouseInput&) = delete;

	void Attach(ATInputManager *inputManager);
	void Detach();
	void SetCaptured(bool captured);
	bool IsCaptured() const { return mbCaptured; }
	void SetAutoCapture(bool enabled) { mbAutoCapture = enabled; }
	bool IsAutoCapture() const { return mbAutoCapture; }
	void ReleaseButtons();
	ATMouseInputResult HandleEvent(const ATNativeInputEvent& event, bool running, const ATMouseInputGeometry& geometry);

private:
	bool IsPadPoint(const vdpoint32& point, const ATMouseInputGeometry& geometry) const;
	void UpdateAbsolutePosition(const ATNativeInputEvent& event, const ATMouseInputGeometry& geometry);
	ATInputManager *mpInputManager = nullptr;
	bool mbCaptured = false;
	bool mbAutoCapture = true;
	bool mbHasLastPoint = false;
	vdpoint32 mLastPoint {};
	float mRelativeRemainderX = 0;
	float mRelativeRemainderY = 0;
	bool mbHeldButtons[5] {};
};

#endif
