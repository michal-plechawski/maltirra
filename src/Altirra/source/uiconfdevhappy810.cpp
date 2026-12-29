//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2020 Avery Lee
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
#include <algorithm>
#include <cmath>

namespace {

constexpr float kATHappy810DefaultAutoSpeedRate = 266.0f;

void ATUIBuildConfigDevHappy810Impl(IATUIConfigView& view) {
	auto& driveId = view.AddIntDropDown();
	for (sint32 i = 0; i < 4; ++i) {
		const wchar_t label[] = {
			L'D', L'r', L'i', L'v', L'e', L' ', (wchar_t)(L'1' + i),
			L' ', L'(', L'D', (wchar_t)(L'1' + i), L':', L')', 0
		};
		driveId.AddChoice(i, label);
	}
	driveId.SetDefault(0)
		.SetLabel(L"Drive select")
		.SetTag("id")
		.SetReadMapping([](const ATPropertySet& props) {
			return (sint32)(props.GetUint32("id", 0) & 3);
		})
		.SetWriteMapping([](ATPropertySet& props, sint32 value) {
			props.SetUint32("id", (uint32)value & 3);
		});

	auto& autoSpeed = view.AddCheckbox();
	autoSpeed.SetLabel(L"Autospeed mod")
		.SetText(L"Install autospeed mod (3K pre-V7 firmware only)")
		.SetDefault(false)
		.SetTag("autospeed");

	auto* autoSpeedField = &autoSpeed;
	auto& rate = view.AddSlider();
	rate.SetRange(200, 400)
		.SetPage(10)
		.SetDefault(266, true)
		.SetLabel(L"Autospeed rate")
		.SetTag("autospeedrate")
		.SetReadMapping([](const ATPropertySet& props) {
			const float rawRate = props.GetFloat("autospeedrate", kATHappy810DefaultAutoSpeedRate);
			if (!std::isfinite(rawRate))
				return (sint32)kATHappy810DefaultAutoSpeedRate;

			return (sint32)std::clamp(rawRate, 200.0f, 400.0f);
		})
		.SetWriteMapping([](ATPropertySet& props, sint32 value) {
			props.SetFloat("autospeedrate", (float)std::clamp(value, 200, 400));
		})
		.SetDisplaySuffix(L" RPM")
		.SetDisplayEnableExpr([autoSpeedField] { return autoSpeedField->GetValue(); });
}

}

void ATUIBuildConfigDevHappy810(IATUIConfigView& view) {
	ATUIBuildConfigDevHappy810Impl(view);
}

bool ATUIConfDevHappy810(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"Happy 810 Options", ATUIBuildConfigDevHappy810);
}
