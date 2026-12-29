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

#ifndef f_AT_FIRMWARECATALOGTYPES_H
#define f_AT_FIRMWARECATALOGTYPES_H

#include <initializer_list>

#include <vd2/system/vdstl_span.h>
#include "firmwaremanager.h"

struct ATFirmwareTypeEntry {
	ATFirmwareType mType;
	const wchar_t *mpShortName;
	const wchar_t *mpLongName=nullptr;
};

struct ATFirmwareCategoryEntry {
	const wchar_t *mpCategoryName;
	std::initializer_list<ATFirmwareTypeEntry> mEntries;
};

vdspan<const ATFirmwareCategoryEntry> ATGetFirmwareCategories();
const wchar_t *ATTryGetFirmwareShortTypeName(ATFirmwareType type);
const wchar_t *ATTryGetFirmwareLongTypeName(ATFirmwareType type);
const wchar_t *ATGetSpecificFirmwareLabel(ATSpecificFirmwareType type);

#endif
