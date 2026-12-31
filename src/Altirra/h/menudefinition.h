// Altirra - Atari 800/800XL/5200 emulator
// Copyright (C) 2009-2012 Avery Lee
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
//
// You should have received a copy of the GNU General Public License
// along with this program; if not, write to the Free Software
// Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

#ifndef f_AT_MENUDEFINITION_H
#define f_AT_MENUDEFINITION_H

#include <cstddef>
#include <vector>
#include <vd2/system/VDString.h>

enum class ATMenuDefinitionKind {
	Popup,
	Command,
	Separator,
	InlineDynamic
};

struct ATMenuDefinitionItem {
	ATMenuDefinitionKind mKind = ATMenuDefinitionKind::Separator;
	uint32 mDepth = 0;
	uint32 mLine = 0;
	VDStringW mText;
	VDStringA mCommand;
};

using ATMenuDefinition = std::vector<ATMenuDefinitionItem>;

ATMenuDefinition ATParseMenuDefinition(const wchar_t *text, size_t length);
VDStringW ATStripMenuMnemonics(const wchar_t *text);

#endif	// f_AT_MENUDEFINITION_H
