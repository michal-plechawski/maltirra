//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2008-2016 Avery Lee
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

#ifndef f_AT_ATNATIVEUI_UIPROGRESS_H
#define f_AT_ATNATIVEUI_UIPROGRESS_H

#include <vd2/system/vdtypes.h>

VDGUIHandle ATUIGetProgressParent();
VDGUIHandle ATUIPushProgressParent(VDGUIHandle parent);
void ATUIPopProgressParent(VDGUIHandle current, VDGUIHandle prev);

class ATUIProgressParentScope {
public:
	explicit ATUIProgressParentScope(VDGUIHandle parent)
		: mParent(parent)
		, mPrevious(ATUIPushProgressParent(parent))
	{}

	ATUIProgressParentScope(const ATUIProgressParentScope&) = delete;
	ATUIProgressParentScope& operator=(const ATUIProgressParentScope&) = delete;

	~ATUIProgressParentScope() {
		ATUIPopProgressParent(mParent, mPrevious);
	}

private:
	VDGUIHandle mParent;
	VDGUIHandle mPrevious;
};

#endif
