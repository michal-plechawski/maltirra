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

#include <at/atcore/propertyset.h>
#include <uiconfgeneric.h>

namespace {
constexpr const wchar_t *kSwitchLabels[] = {
	L"1: Ignore printer fault line",
	L"2: Enable hard disk and high speed floppy SIO (16K ROM only)",
	L"3: Enable printer port",
	L"4: Enable RS232 port",
	L"5: Enable printer linefeeds",
	L"6: ProWriter printer mode (disable for Epson)",
	L"7: MIO compatibility mode",
	L"8: Unused"
};
constexpr const char *kSwitchTags[] = { "dip1", "dip2", "dip3", "dip4", "dip5", "dip6", "dip7", "dip8" };
}

void ATUIBuildConfigDevBlackBox(IATUIConfigView& view) {
	for (uint32 i = 0; i < 8; ++i) {
		const uint32 bit = 1U << i;
		auto& dip = view.AddCheckbox();
		dip.SetText(kSwitchLabels[i]).SetTag(kSwitchTags[i]).SetDefault(i < 4)
			.SetReadMapping([bit](const ATPropertySet& props) {
				return (props.GetUint32("dipsw", 0x0F) & bit) != 0;
			})
			.SetWriteMapping([bit](ATPropertySet& props, bool enabled) {
				uint32 flags = props.GetUint32("dipsw", 0x0F) & 0xFF;
				if (enabled)
					flags |= bit;
				else
					flags &= ~bit;
				props.SetUint32("dipsw", flags);
			});
	}

	auto& blockSize = view.AddIntDropDown();
	blockSize.SetLabel(L"SCSI block size").SetTag("blksize").SetDefault(512)
		.AddChoice(256, L"256 bytes")
		.AddChoice(512, L"512 bytes")
		.SetReadMapping([](const ATPropertySet& props) {
			return props.GetUint32("blksize", 0) == 256 ? 256 : 512;
		})
		.SetWriteMapping([](ATPropertySet& props, sint32 value) {
			props.SetUint32("blksize", value == 256 ? 256 : 512);
		});

	auto& ramSize = view.AddIntDropDown();
	ramSize.SetLabel(L"RAM size").SetTag("ramsize").SetDefault(8)
		.AddChoice(8, L"8K")
		.AddChoice(32, L"32K")
		.AddChoice(64, L"64K")
		.SetReadMapping([](const ATPropertySet& props) {
			const uint32 value = props.GetUint32("ramsize", 0);
			return value == 32 || value == 64 ? (sint32)value : 8;
		})
		.SetWriteMapping([](ATPropertySet& props, sint32 value) {
			props.SetUint32("ramsize", value == 32 || value == 64 ? (uint32)value : 8);
		});
}

bool ATUIConfDevBlackBox(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"Black Box setup", ATUIBuildConfigDevBlackBox);
}
