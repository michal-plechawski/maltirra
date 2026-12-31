// Altirra - Atari 800/800XL/5200 emulator
// Copyright (C) 2009-2018 Avery Lee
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
// You should have received a copy of the GNU General Public License along
// with this program. If not, see <http://www.gnu.org/licenses/>.

#ifndef f_AT_UIRESETPOLICY_H
#define f_AT_UIRESETPOLICY_H

#include <uiresetflags.h>

struct ATUIResetChangePolicy {
	bool mbShouldConfirm;
	bool mbShouldColdReset;
};

constexpr bool ATUIResetFlagEnabled(uint32 flags, uint32 flag) noexcept {
	return (flags & flag) != 0;
}

constexpr uint32 ATUISetResetFlagState(uint32 flags, uint32 flag, bool enabled) noexcept {
	return enabled ? flags | flag : flags & ~flag;
}

constexpr ATUIResetChangePolicy ATUIGetResetChangePolicy(uint32 flags, uint32 flag, uint64 ticksSinceColdReset, bool force = false) noexcept {
	const bool shouldReset = force || ATUIResetFlagEnabled(flags, flag);
	return {shouldReset && ticksSinceColdReset != 0, shouldReset};
}

#endif	// f_AT_UIRESETPOLICY_H
