//	Altirra - Atari 800/800XL emulator
//	Copyright (C) 2008 Avery Lee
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

#ifndef AT_JOYSTICKTRANSFORM_H
#define AT_JOYSTICKTRANSFORM_H

#include <joystick.h>

ATJoystickTransforms ATJoystickGetDefaultTransforms();

// Stick input is in the caller's signed axis scale. The output is scaled to
// +/-65536; the flags preserve XInput's component clamp and DirectInput's
// scale-before-component rounding order.
void ATJoystickTransformStick(sint32 dst[2], sint32 x, sint32 y,
	const ATJoystickTransforms& transforms, bool clampComponents, bool scaleBeforeComponents = false);

// Signed triggers use the DirectInput +/-65536 axis convention. Unsigned
// triggers use the XInput byte convention and return a 0..65536 axis value.
sint32 ATJoystickTransformSignedTrigger(sint32 value, const ATJoystickTransforms& transforms);
sint32 ATJoystickTransformUnsignedAxis(sint32 value, const ATJoystickTransforms& transforms);
sint32 ATJoystickTransformUnsignedTrigger(uint8 value, const ATJoystickTransforms& transforms);

// Returns the Windows joystick direction bits: left, right, up, down (bits 0..3).
uint32 ATJoystickConvertAnalogToDirectionMask(sint32 x, sint32 y, sint32 deadZone);

#endif
