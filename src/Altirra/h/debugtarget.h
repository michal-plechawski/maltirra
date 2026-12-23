//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2008-2015 Avery Lee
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

#ifndef f_AT_DEBUGTARGET_H
#define f_AT_DEBUGTARGET_H

#include <vd2/system/vdtypes.h>
#include <utility>
#include <at/atdebugger/target.h>
#include <at/atcpu/history.h>

struct ATCPUExecState;
class ATCPUEmulator;
class ATMemoryManager;
class ATScheduler;

class ATDebuggerDefaultTarget final : public IATDebugTarget, public IATDebugTargetHistory {
public:
	// The machine owns these services and outlives its debugger target.
	ATDebuggerDefaultTarget(ATCPUEmulator& cpu, ATMemoryManager& memory, ATScheduler& scheduler,
		vdfunction<uint8(uint32)> debugRead, vdfunction<void(uint32, uint8)> debugWrite);

	void *AsInterface(uint32) override;

public:
	const char *GetName() override;
	ATDebugDisasmMode GetDisasmMode() override;
	float GetDisplayCPUClock() const override;

	void GetExecState(ATCPUExecState& state) override;
	void SetExecState(const ATCPUExecState& state) override;

	sint32 GetTimeSkew() override;

	uint8 ReadByte(uint32 address) override;
	void ReadMemory(uint32 address, void *dst, uint32 n) override;

	uint8 DebugReadByte(uint32 address) override;
	void DebugReadMemory(uint32 address, void *dst, uint32 n) override;

	void WriteByte(uint32 address, uint8 value) override;
	void WriteMemory(uint32 address, const void *src, uint32 n) override;

public:
	bool GetHistoryEnabled() const override;
	void SetHistoryEnabled(bool enable) override;

	std::pair<uint32, uint32> GetHistoryRange() const override;
	uint32 ExtractHistory(const ATCPUHistoryEntry **hparray, uint32 end, uint32 n) const override;
	uint32 ConvertRawTimestamp(uint32 rawTimestamp) const override;
	double GetTimestampFrequency() const override;

private:
	ATCPUEmulator& mCPU;
	ATMemoryManager& mMemory;
	ATScheduler& mScheduler;
	vdfunction<uint8(uint32)> mDebugRead;
	vdfunction<void(uint32, uint8)> mDebugWrite;
};

#endif	// f_AT_DEBUGTARGET_H
