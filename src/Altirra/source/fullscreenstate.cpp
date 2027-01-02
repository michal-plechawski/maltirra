//	Altirra - Atari 800/800XL/5200 emulator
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

#include <fullscreenstate.h>

namespace {

ATFullscreenAction StartTransition(ATFullscreenState& state, bool canTransition) {
	if (state.mbTransitioning || !canTransition || state.mbRequested == state.mbActual)
		return ATFullscreenAction::None;

	state.mbTransitioning = true;
	state.mbTransitionTarget = state.mbRequested;
	return state.mbTransitionTarget ? ATFullscreenAction::Enter : ATFullscreenAction::Exit;
}

}

ATFullscreenAction ATRequestFullscreen(ATFullscreenState& state, bool enabled, bool canTransition) {
	state.mbRequested = enabled;
	return StartTransition(state, canTransition);
}

ATFullscreenAction ATReconcileFullscreen(ATFullscreenState& state, bool canTransition) {
	return StartTransition(state, canTransition);
}

void ATNotifyFullscreenWillChange(ATFullscreenState& state, bool target) {
	if (!state.mbTransitioning) {
		state.mbRequested = target;
		state.mbTransitioning = true;
		state.mbTransitionTarget = target;
	}
}

ATFullscreenAction ATNotifyFullscreenDidChange(ATFullscreenState& state, bool actual, bool canTransition) {
	state.mbActual = actual;
	state.mbTransitioning = false;
	state.mbTransitionTarget = actual;
	return StartTransition(state, canTransition);
}

void ATNotifyFullscreenFailure(ATFullscreenState& state, bool actual) {
	state.mbActual = actual;
	state.mbRequested = actual;
	state.mbTransitioning = false;
	state.mbTransitionTarget = actual;
}
