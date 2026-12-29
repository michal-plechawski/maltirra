//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2016 Avery Lee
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

#include <at/atcore/propertyset.h>
#include <uiconfgeneric.h>
#include <cwctype>

namespace {

constexpr const wchar_t *kATDongleMappingValidationMessage = L"The mapping string must be a set of 16 hexadecimal digits.";

bool ATUINormalizeDongleMapping(VDStringW& mapping) {
	size_t first = 0;
	size_t last = mapping.size();
	while (first < last && iswspace(mapping[first]))
		++first;
	while (last > first && iswspace(mapping[last - 1]))
		--last;

	mapping.erase(mapping.begin() + last, mapping.end());
	mapping.erase(mapping.begin(), mapping.begin() + first);
	if (mapping.size() != 16)
		return false;

	for (wchar_t& ch : mapping) {
		if (ch >= L'a' && ch <= L'f')
			ch -= L'a' - L'A';
		if (!((ch >= L'0' && ch <= L'9') || (ch >= L'A' && ch <= L'F')))
			return false;
	}
	return true;
}

void ATUIBuildConfigDevDongleImpl(IATUIConfigView& view) {
	auto& port = view.AddIntDropDown();
	port
		.AddChoice(0, L"Port 1")
		.AddChoice(1, L"Port 2")
		.AddChoice(2, L"Port 3 (400/800 only)")
		.AddChoice(3, L"Port 4 (400/800 only)")
		.SetDefault(0)
		.SetLabel(L"Controller port")
		.SetTag("port")
		.SetReadMapping([](const ATPropertySet& props) {
			const uint32 value = props.GetUint32("port", 0);
			return value < 4 ? (sint32)value : 0;
		})
		.SetWriteMapping([](ATPropertySet& props, sint32 value) {
			props.SetUint32("port", (uint32)value < 4 ? (uint32)value : 0);
		});

	auto& mapping = view.AddStringEdit();
	mapping.SetDefault(L"FFFFFFFFFFFFFFFF", true)
		.SetLabel(L"Mapping")
		.SetTag("mapping")
		.SetValidation(ATUINormalizeDongleMapping, kATDongleMappingValidationMessage)
		.SetHelp(L"The mapping determines the dongle's 4-bit response to each possible 4-bit output from the joystick port.");
}

}

void ATUIBuildConfigDevDongle(IATUIConfigView& view) {
	ATUIBuildConfigDevDongleImpl(view);
}

bool ATUIConfDevDongle(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"Joystick dongle options", ATUIBuildConfigDevDongle);
}
