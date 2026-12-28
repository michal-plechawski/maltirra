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

#include <joysticktransform.h>
#include <vd2/system/math.h>
#include <cmath>

ATJoystickTransforms ATJoystickGetDefaultTransforms() {
	return ATJoystickTransforms {
		0x2666,
		0x7333,
		1.0f,
		0x0CCC,
		0x3333,
		1.0f
	};
}

void ATJoystickTransformStick(sint32 dst[2], sint32 x, sint32 y,
	const ATJoystickTransforms& transforms, bool clampComponents, bool scaleBeforeComponents) {
	const float deadZone = (float)transforms.mStickAnalogDeadZone;
	const float fx = (float)x;
	const float fy = (float)y;
	const float mag = sqrtf(fx * fx + fy * fy);
	sint32 rx = 0;
	sint32 ry = 0;

	if (mag > deadZone && deadZone < 65536.0f) {
		float scale = (mag - deadZone) / (mag * (65536.0f - deadZone));
		scale *= powf(mag * scale, transforms.mStickAnalogPower - 1.0f);

		if (scaleBeforeComponents) {
			scale *= 65536.0f;
			rx = VDRoundToInt(fx * scale);
			ry = VDRoundToInt(fy * scale);
		} else {
			rx = VDRoundToInt(fx * scale * 65536.0f);
			ry = VDRoundToInt(fy * scale * 65536.0f);
		}

		if (clampComponents) {
			if (rx < -65536) rx = -65536; else if (rx > 65536) rx = 65536;
			if (ry < -65536) ry = -65536; else if (ry > 65536) ry = 65536;
		}
	}

	dst[0] = rx;
	dst[1] = ry;
}

sint32 ATJoystickTransformSignedTrigger(sint32 value, const ATJoystickTransforms& transforms) {
	const float z = (float)value;
	const float magnitude = fabsf(z);
	const float deadZone = (float)transforms.mTriggerAnalogDeadZone;
	if (magnitude <= deadZone || deadZone >= 65536.0f)
		return 0;

	float scale = (magnitude - deadZone) / (magnitude * (65536.0f - deadZone));
	scale *= powf(magnitude * scale, transforms.mTriggerAnalogPower - 1.0f);
	scale *= 65536.0f;
	return VDRoundToInt32(z * scale);
}

sint32 ATJoystickTransformUnsignedAxis(sint32 value, const ATJoystickTransforms& transforms) {
	if (value < 0)
		value = 0;
	else if (value > 65536)
		value = 65536;

	const float f = (float)value / 65536.0f;
	const float deadZone = (float)transforms.mTriggerAnalogDeadZone / 65536.0f;
	if (f <= deadZone || deadZone >= 1.0f)
		return 0;

	const float deadValue = (f - deadZone) / (1.0f - deadZone);
	return VDRoundToInt32(65536.0f * powf(deadValue, transforms.mTriggerAnalogPower));
}

sint32 ATJoystickTransformUnsignedTrigger(uint8 value, const ATJoystickTransforms& transforms) {
	const float f = (float)value / 255.0f;
	const float deadZone = (float)transforms.mTriggerAnalogDeadZone / 65536.0f;
	sint32 result = 0;

	if (f > deadZone && deadZone < 1.0f) {
		const float deadValue = (f - deadZone) / (1.0f - deadZone);
		result = VDRoundToInt32(65536.0f * powf(deadValue, transforms.mTriggerAnalogPower));
	}

	return result;
}

uint32 ATJoystickConvertAnalogToDirectionMask(sint32 x, sint32 y, sint32 deadZone) {
	const float tan22_5 = 0.4142135623730950488016887242097f;
	const float dx = fabsf((float)x);
	const float dy = fabsf((float)y);
	uint32 mask = 0;

	if (dx * dx + dy * dy < (float)deadZone * (float)deadZone)
		return 0;

	if (dx > dy * tan22_5) {
		if (x < 0) mask |= 1U << 0;
		if (x > 0) mask |= 1U << 1;
	}

	if (dy > dx * tan22_5) {
		if (y > 0) mask |= 1U << 2;
		if (y < 0) mask |= 1U << 3;
	}

	return mask;
}
