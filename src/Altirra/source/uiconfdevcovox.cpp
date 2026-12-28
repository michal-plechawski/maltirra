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
//
//	You should have received a copy of the GNU General Public License
//	along with this program; if not, write to the Free Software
//	Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

#include <algorithm>
#include <at/atcore/propertyset.h>
#include <uiconfgeneric.h>

namespace {
struct ATUICovoxRange {
	uint32 mBase;
	uint32 mSize;
};

constexpr ATUICovoxRange kATUICovoxRanges[] = {
	{ 0xD100, 0x100 },
	{ 0xD280, 0x080 },
	{ 0xD500, 0x100 },
	{ 0xD600, 0x040 },
	{ 0xD600, 0x100 },
	{ 0xD700, 0x100 },
};

sint32 ATUICovoxReadRange(const ATPropertySet& props) {
	const uint32 base = std::min<uint32>(props.GetUint32("base", 0xD600), 0xFFFF);
	const uint32 size = std::min<uint32>(props.GetUint32("size", 0), 0x100);
	const uint32 maxSize = size ? size : 0x100;
	sint32 index = -1;
	uint32 bestSize = 0;

	for (uint32 i = 0; i < (uint32)(sizeof kATUICovoxRanges / sizeof kATUICovoxRanges[0]); ++i) {
		const auto& range = kATUICovoxRanges[i];
		if (range.mBase == base && range.mSize <= maxSize && range.mSize > bestSize) {
			index = (sint32)i;
			bestSize = range.mSize;
		}
	}

	return index >= 0 ? index : 4;
}
}

void ATUIBuildConfigDevCovox(IATUIConfigView& view) {
	auto& address = view.AddIntDropDown();
	address
		.AddChoice(0, L"$D100-$D1FF")
		.AddChoice(1, L"$D280-$D2FF")
		.AddChoice(2, L"$D500-$D5FF")
		.AddChoice(3, L"$D600-$D63F")
		.AddChoice(4, L"$D600-$D6FF")
		.AddChoice(5, L"$D700-$D7FF")
		.SetDefault(4)
		.SetLabel(L"&Address range")
		.SetTag("base")
		.SetReadMapping(ATUICovoxReadRange)
		.SetWriteMapping([](ATPropertySet& props, sint32 value) {
			const auto& range = kATUICovoxRanges[(uint32)value];
			props.SetUint32("base", range.mBase);
			props.SetUint32("size", range.mSize);
		});

	auto& channels = view.AddIntDropDown();
	channels
		.AddChoice(1, L"1 channel (mono)")
		.AddChoice(4, L"4 channels (stereo)")
		.SetDefault(4)
		.SetLabel(L"&Channels")
		.SetTag("channels")
		.SetReadMapping([](const ATPropertySet& props) {
			return props.GetUint32("channels", 4) > 1 ? 4 : 1;
		})
		.SetWriteMapping([](ATPropertySet& props, sint32 value) {
			props.SetUint32("channels", value > 1 ? 4 : 1);
		});
}

bool ATUIConfDevCovox(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"Covox options", ATUIBuildConfigDevCovox);
}
