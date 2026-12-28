// Altirra - Atari 800/800XL/5200 emulator
// Copyright (C) 2009-2017 Avery Lee
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

#include <at/atcore/propertyset.h>
#include <uiconfgeneric.h>
#include <array>
#include <cstdio>
#include <string>

namespace {

constexpr std::array<const wchar_t *, 2> kSignal1Names = {L"rts", L"dtr"};
constexpr std::array<const wchar_t *, 4> kSignal2Names = {L"cts", L"dsr", L"cd", L"srts"};

sint32 ReadDriveType(const ATPropertySet& props, const char *tag, uint32 defaultValue) {
	const uint32 value = props.GetUint32(tag, defaultValue);
	return value <= 2 ? (sint32)value : (sint32)defaultValue;
}

void AddDriveSelector(IATUIConfigView& view, unsigned driveIndex) {
	static const wchar_t *const kLabels[] = {L"None", L"5.25\"", L"8\""};
	char tagBuffer[16];
	snprintf(tagBuffer, sizeof tagBuffer, "drivetype%u", driveIndex);
	const std::string tag(tagBuffer);
	const sint32 defaultValue = driveIndex ? 0 : 1;
	auto& drive = view.AddIntDropDown();
	drive.AddChoice(0, kLabels[0])
		.AddChoice(1, kLabels[1])
		.AddChoice(2, kLabels[2])
		.SetDefault(defaultValue)
		.SetLabel(driveIndex == 0 ? L"Drive &1" : driveIndex == 1 ? L"Drive &2" : driveIndex == 2 ? L"Drive &3" : L"Drive &4")
		.SetTag(tag.c_str())
		.SetReadMapping([tag, defaultValue](const ATPropertySet& props) {
			return ReadDriveType(props, tag.c_str(), (uint32)defaultValue);
		})
		.SetWriteMapping([tag](ATPropertySet& props, sint32 value) {
			props.SetUint32(tag.c_str(), (uint32)(value >= 0 && value <= 2 ? value : 0));
		});
}

void AddSignal1Selector(IATUIConfigView& view) {
	auto& signal = view.AddIntDropDown();
	signal.AddChoice(0, L"Request To Send (RTS)")
		.AddChoice(1, L"Data Terminal Ready (DTR)")
		.SetDefault(0)
		.SetLabel(L"Serial signal &1")
		.SetTag("signal1")
		.SetReadMapping([](const ATPropertySet& props) {
			const VDStringSpanW value { props.GetString("signal1", L"") };
			return value == kSignal1Names[1] ? 1 : 0;
		})
		.SetWriteMapping([](ATPropertySet& props, sint32 value) {
			const unsigned index = value == 1 ? 1 : 0;
			props.SetString("signal1", kSignal1Names[index]);
		});
}

void AddSignal2Selector(IATUIConfigView& view) {
	auto& signal = view.AddIntDropDown();
	signal.AddChoice(0, L"Clear To Send (CTS)")
		.AddChoice(1, L"Data Set Ready (DSR)")
		.AddChoice(2, L"Carrier Detect (CD)")
		.AddChoice(3, L"Secondary Request To Send (SRTS)")
		.SetDefault(0)
		.SetLabel(L"Serial signal &2")
		.SetTag("signal2")
		.SetReadMapping([](const ATPropertySet& props) {
			const VDStringSpanW value { props.GetString("signal2", L"") };
			for (unsigned i = 0; i < kSignal2Names.size(); ++i)
				if (value == kSignal2Names[i]) return (sint32)i;
			return 0;
		})
		.SetWriteMapping([](ATPropertySet& props, sint32 value) {
			const unsigned index = (unsigned)value < kSignal2Names.size() ? (unsigned)value : 0;
			props.SetString("signal2", kSignal2Names[index]);
		});
}

} // namespace

void ATUIBuildConfigDevATR8000(IATUIConfigView& view) {
	for (unsigned i = 0; i < 4; ++i) AddDriveSelector(view, i);
	AddSignal1Selector(view);
	AddSignal2Selector(view);
}

bool ATUIConfDevATR8000(VDGUIHandle parent, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(parent, props, L"ATR8000 Options", ATUIBuildConfigDevATR8000);
}
