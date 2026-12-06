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

#ifndef f_AT_VIA_H
#define f_AT_VIA_H

#include <vd2/system/function.h>
#include <vd2/system/unknown.h>
#include <at/atcore/scheduler.h>

class ATConsoleOutput;
class IATObjectState;
template<typename T> class vdrefptr;

typedef void (*ATVIA6522OutputFn)(void *data, uint32 outputState);

enum ATVIAOutputBit {
	kATVIAOutputBit_CA2 = 0x10000,
	kATVIAOutputBit_CB2 = 0x20000,
	kATVIAOutputBit_CB1 = 0x40000
};

class ATVIA6522Emulator : public IATSchedulerCallback {
public:
	static constexpr auto kTypeID = "ATVIA6522Emulator"_vdtypeid;

	ATVIA6522Emulator();
	~ATVIA6522Emulator();

	void Init(ATScheduler *sch);
	void Shutdown();

	void DumpStatus(ATConsoleOutput& out);

	// Return CB1 (when internally clocked), CB2, CA2, PB and PA as packed bits.
	// Note that this does NOT include inputs, it only includes driven outputs.
	// Undriven port A/B outputs are returned as 1.
	uint32 GetOutput() const {
		return mCurrentOutput;
	}
	bool IsCB1OutputEnabled() const;

	void SetPortAInput(uint8 val, uint8 mask = 0xFF);
	void SetPortBInput(uint8 val, uint8 mask = 0xFF);
	void SetCA1Input(bool state);
	void SetCA2Input(bool state);
	void SetCB1Input(bool state);
	void SetCB2Input(bool state);

	void SetPortOutputFn(ATVIA6522OutputFn fn, void *data) {
		mpOutputFn = fn;
		mpOutputFnData = data;
	}

	void SetInterruptFn(const vdfunction<void(bool)>& fn);

	void Reset();

	uint8 DebugReadByte(uint8 address) const;
	uint8 ReadByte(uint8 address);
	void WriteByte(uint8 address, uint8 value);

	void LoadState(const IATObjectState *state);
	vdrefptr<IATObjectState> SaveState();

public:
	virtual void OnScheduledEvent(uint32 id);

protected:
	enum {
		kIF_CA2	= 0x01,
		kIF_CA1	= 0x02,
		kIF_SR	= 0x04,
		kIF_CB2	= 0x08,
		kIF_CB1	= 0x10,
		kIF_T2	= 0x20,
		kIF_T1	= 0x40
	};

	enum {
		kEventId_CA2Assert = 1,
		kEventId_CA2Deassert,
		kEventId_CB2Assert,
		kEventId_CB2Deassert,
		kEventId_T1Update,
		kEventId_T2Update,
		kEventId_ShiftClock,
		kEventId_ShiftSample,
	};

	void SetIF(uint8 mask);
	void ClearIF(uint8 mask);
	uint32 ComputeOutput() const;
	void UpdateOutput();
	void UpdateT1Event();
	void UpdateT1State();
	uint16 GetT1Counter() const;
	struct Timer2State {
		uint16 counter;
		bool reload;
		bool loadDelay;
		bool underflow;
	};
	Timer2State GetT2State() const;
	void UpdateT2State();
	void UpdateT2Event();
	bool IsT2ShiftClock() const;
	bool GetPB6Input() const;
	void UpdatePB6(bool previous);
	void RestartShift();
	void StopShift();
	void ClockShift(bool level);
	uint32 GetShiftClockDelay() const;

	uint8	mIRB;
	uint8	mIRA;
	uint8	mORB;
	uint8	mORA;
	uint8	mDDRB;
	uint8	mDDRA;
	uint16	mT1C;
	uint16	mT1L;
	uint16	mT2C;
	uint8	mT2L;
	uint8	mSR;
	uint8	mACR;
	uint8	mPCR;
	uint8	mIFR;
	uint8	mIER;
	uint8	mTimerPB7;
	uint8	mTimerPB7Mask;
	bool	mbTimer1UnderflowInProgress = false;
	bool	mbTimer1Started = false;
	bool	mbTimer2Started = false;
	bool	mbTimer2Armed = false;
	bool	mbTimer2LoadDelay = false;
	bool	mbTimer2UnderflowInProgress = false;
	bool	mbShiftActive = false;
	bool	mbShiftDividerStarted = false;
	bool	mShiftClock = true;
	bool	mShiftOutput = true;
	uint8	mShiftCount = 0;
	bool	mCA1Input;
	bool	mCA2Input;
	bool	mCB1Input;
	bool	mCB2Input;
	bool	mCA2;
	bool	mCB2;
	bool	mbIrqState;

	uint8	mPortAInput = 0;
	uint8	mPortBInput = 0;
	uint32	mCurrentOutput = 0x3FFFF;

	uint64	mT1LastUpdate = 0;
	uint64	mT2LastUpdate = 0;
	uint64	mShiftNextClock = 0;

	ATScheduler *mpScheduler = nullptr;
	ATEvent *mpEventCA2Update = nullptr;
	ATEvent *mpEventCB2Update = nullptr;
	ATEvent *mpEventT1Update = nullptr;
	ATEvent *mpEventT2Update = nullptr;
	ATEvent *mpEventShiftClock = nullptr;
	ATEvent *mpEventShiftSample = nullptr;

	ATVIA6522OutputFn mpOutputFn;
	void *mpOutputFnData;

	vdfunction<void(bool)> mInterruptFn;
};

#endif
