//	Dita - DirectDraw Interface Toolkit for Altirra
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

#include <vd2/Dita/accelformat.h>

void VDUIFormatAccelerator(const VDUIAccelerator& accel, VDStringW& output, const VDUIAcceleratorNameCallback& nameCallback) {
	output.clear();

	if (accel.mModifiers & VDUIAccelerator::kModUp)
		output = L"^";

	if (accel.mModifiers & VDUIAccelerator::kModCooked) {
		output += L'"';

		const wchar_t c = static_cast<wchar_t>(static_cast<uint16>(accel.mVirtKey));
		VDUIAccelerator namedAccel {};

		switch(c) {
			case L' ':
				namedAccel.mVirtKey = 0x20;
				break;

			case L'\t':
				namedAccel.mVirtKey = 0x09;
				break;

			case L'\b':
				namedAccel.mVirtKey = 0x08;
				break;

			case L'\r':
				namedAccel.mVirtKey = 0x0D;
				break;

			case L'\x1b':
				namedAccel.mVirtKey = 0x1B;
				break;
		}

		if (namedAccel.mVirtKey)
			nameCallback(namedAccel, output);
		else
			output += c;

		output += L'"';
	} else {
		// Keep the Windows ordering: Ctrl+Alt+Shift+key.
		if (accel.mModifiers & VDUIAccelerator::kModCtrl) {
			nameCallback({ 0x11, 0 }, output);
			output += L'+';
		}

		if (accel.mModifiers & VDUIAccelerator::kModAlt) {
			nameCallback({ 0x12, 0 }, output);
			output += L'+';
		}

		if (accel.mModifiers & VDUIAccelerator::kModShift) {
			nameCallback({ 0x10, 0 }, output);
			output += L'+';
		}

		nameCallback(accel, output);
	}
}
