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
//
//	You should have received a copy of the GNU General Public License along
//	with this program. If not, see <http://www.gnu.org/licenses/>.

#ifndef f_AT_DEBUGGERLOG_H
#define f_AT_DEBUGGERLOG_H

#include <vd2/system/vdtypes.h>
#include <vd2/system/function.h>
#include <at/atcore/logging.h>

typedef ATLogChannel ATDebuggerLogChannel;

class ATAnticEmulator;
class ATCassetteEmulator;
class ATScheduler;

struct ATDebuggerLogContext {
	uint32 mFrame = 0;
	uint32 mVPos = 0;
	uint32 mHPos = 0;
	uint32 mRawTick = 0;
	bool mbCassetteLoaded = false;
	float mCassettePosition = 0;
	double mSimulatedSeconds = 0;
};

// Providers return the requested flags for which observations are available.
using ATDebuggerLogContextProvider = vdfunction<uint32(uint32, ATDebuggerLogContext&)>;
ATDebuggerLogContextProvider ATCreateDebuggerLogContextProvider(ATAnticEmulator& antic,
	ATCassetteEmulator& cassette, ATScheduler& scheduler, vdfunction<double()> elapsedSeconds);

// Configure and deliver on the application thread, like the console and machine
// services. Rebinding or shutdown cancels the old message's pending delivery.
void ATInitDebuggerLogging(vdfunction<void(const char *)> secondaryLogger,
	ATDebuggerLogContextProvider contextProvider = {});
void ATShutdownDebuggerLogging();

#endif
