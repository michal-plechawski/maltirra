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

#include <stdafx.h>
#include <at/atcore/consoleoutput.h>
#include <at/atcore/snapshotimpl.h>
#include <at/atcore/scheduler.h>
#include <at/atemulation/via.h>

ATVIA6522Emulator::ATVIA6522Emulator()
	: mIRB(0)
	, mIRA(0)
	, mORB(0)
	, mORA(0)
	, mDDRB(0)
	, mDDRA(0)
	, mT1C(0)
	, mT1L(0)
	, mT2C(0)
	, mT2L(0)
	, mSR(0)
	, mACR(0)
	, mPCR(0)
	, mIFR(0)
	, mIER(0)
	, mTimerPB7(0xFF)
	, mTimerPB7Mask(0x00)
	, mbTimer1UnderflowInProgress(false)
	, mCA1Input(true)
	, mCA2Input(true)
	, mCB1Input(true)
	, mCB2Input(true)
	, mCA2(true)
	, mCB2(true)
	, mbIrqState(false)
	, mpScheduler(nullptr)
	, mpEventCA2Update(nullptr)
	, mpEventCB2Update(nullptr)
{
	mpOutputFn = nullptr;
}

ATVIA6522Emulator::~ATVIA6522Emulator() {
	Shutdown();
}

void ATVIA6522Emulator::Init(ATScheduler *sch) {
	mpScheduler = sch;

	Reset();
}

void ATVIA6522Emulator::Shutdown() {
	if (mpScheduler) {
		mpScheduler->UnsetEvent(mpEventCA2Update);
		mpScheduler->UnsetEvent(mpEventCB2Update);
		mpScheduler->UnsetEvent(mpEventT1Update);
		mpScheduler->UnsetEvent(mpEventT2Update);
		mpScheduler->UnsetEvent(mpEventShiftClock);
		mpScheduler->UnsetEvent(mpEventShiftSample);
		mpScheduler = nullptr;
	}
}

void ATVIA6522Emulator::DumpStatus(ATConsoleOutput& out) {
	const uint32 output = ComputeOutput();

	out("Port A:  [ORA $%02X] & [DDRA $%02X] <+> input $%02X => read $%02X, output $%02X", mORA, mDDRA, mPortAInput, DebugReadByte(1), output & 0xFF);
	out("Port B:  [ORB $%02X] & [DDRB $%02X] <+> input $%02X => read $%02X, output $%02X", mORB, mDDRB, mPortBInput, DebugReadByte(0), (output >> 8) & 0xFF);
	out("CA1/CB1: CA1%c, CB1%c", mCA1Input ? '+' : '-', mCB1Input ? '+' : '-');

	static constexpr const char *kShiftModes[8] {
		"Shift off",
		"Shift in T2",
		"Shift in sysclk",
		"Shift in xclk",
		"Shift free T2",
		"Shift out T2",
		"Shift out sysclk",
		"Shift out xclk",
	};

	out("ACR:     $%02X | %s | %s | %s | %s | %s"
		, mACR
		, mACR & 0x80 ? "T1 -> PB7" : "No PB7"
		, mACR & 0x40 ? "T1 free-run": "T1 one-shot"
		, mACR & 0x20 ? "T2 count" : "T2 one-shot"
		, kShiftModes[(mACR >> 2) & 7]
		, mACR & 0x02 ? "PB latched" : "PB no latch"
		, mACR & 0x02 ? "PA latched" : "PA no latch"
	);

	static constexpr const char *kC2Modes[8] {
		"-in auto",
		"-in manual",
		"+in auto",
		"+in manual",
		"out handshake",
		"out pulse",
		"-manual",
		"+manual",
	};

	out("PCR:     $%02X | CB2 %s | CB1 %c | CA2 %s | CA1 %c"
		, mPCR
		, kC2Modes[(mPCR >> 5) & 7]
		, mPCR & 0x10 ? '+' : '-'
		, kC2Modes[(mPCR >> 1) & 7]
		, mPCR & 0x01 ? '+' : '-'
	);

	out("IFR:     $%02X", mIFR);
	out("IER:     $%02X", mIER);

	double t1period = (double)mT1L * 1000.0 * mpScheduler->GetRate().AsInverseDouble();
	if (mpEventT1Update)
		out("T1L:     $%04X (%.2f ms) - %u cycles to next active update", mT1L, t1period, mpScheduler->GetTicksToEvent(mpEventT1Update));
	else
		out("T1L:     $%04X (%.2f ms)", mT1L, t1period);
}

void ATVIA6522Emulator::SetPortAInput(uint8 val, uint8 mask) {
	val = mPortAInput ^ ((mPortAInput ^ val) & mask);

	if (mPortAInput == val)
		return;

	mPortAInput = val;

	if (!(mACR & 0x01))
		mIRA = val;
}

void ATVIA6522Emulator::SetPortBInput(uint8 val, uint8 mask) {
	val = mPortBInput ^ ((mPortBInput ^ val) & mask);

	if (mPortBInput == val)
		return;

	const bool previousPB6 = GetPB6Input();
	mPortBInput = val;

	if (!(mACR & 0x02))
		mIRB = val;
	UpdatePB6(previousPB6);
}

void ATVIA6522Emulator::SetCA1Input(bool state) {
	if (mCA1Input == state)
		return;

	mCA1Input = state;

	// check if we got the required transition to assert IRQ
	if ((mPCR & 0x01) == (state ? 1 : 0))
		SetIF(kIF_CA1);

	// check for handshake mode on CA2 -- we need to deassert CA2 on CA1
	// transition
	if ((mPCR & 0x0E) == 0x08 && bool(mPCR & 1) == state)
		mpScheduler->SetEvent(1, this, kEventId_CA2Deassert, mpEventCA2Update);
}

void ATVIA6522Emulator::SetCA2Input(bool state) {
	if (mCA2Input != state) {
		mCA2Input = state;

		//	000 = Input, IRQ on negative edge, clear IRQ on read/write
		//	001 = Input, IRQ on negative edge
		//	010 = Input, IRQ on positive edge, clear IRQ on read/write
		//	011 = Input, IRQ on positive edge
		//	100 = Output, set low on read/write, reset on CA1 edge
		//	101 = Output, set low for one cycle on read/write
		//	110 = Output, low
		//	111 = Output, high
		switch(mPCR & 0x0E) {
			case 0x00:
			case 0x02:
			case 0x04:
			case 0x06:
				if (state == bool(mPCR & 0x04))
					SetIF(kIF_CA2);
				break;
			case 0x08:

				break;
			case 0x0A:
			case 0x0C:
			case 0x0E:
				break;
			default:
				VDNEVERHERE;
		}
	}
}

void ATVIA6522Emulator::SetCB1Input(bool state) {
	if (mCB1Input == state)
		return;

	mCB1Input = state;
	if (IsCB1OutputEnabled())
		return;

	// check if we got the required transition to assert IRQ
	if (bool(mPCR & 0x10) == state)
		SetIF(kIF_CB1);

	// check for handshake mode on CB2 -- we need to deassert CB2 on CB1
	// transition
	if (!(mACR & 0x1C) && (mPCR & 0xE0) == 0x80 && bool(mPCR & 0x10) == state)
		mpScheduler->SetEvent(1, this, kEventId_CB2Deassert, mpEventCB2Update);

	if ((mACR & 0x1C) == 0x0C || (mACR & 0x1C) == 0x1C)
		ClockShift(state);
}

void ATVIA6522Emulator::SetCB2Input(bool state) {
	if (mCB2Input != state) {
		mCB2Input = state;
		if (mACR & 0x1C)
			return;

		//	000 = Input, IRQ on negative edge, clear IRQ on read/write
		//	001 = Input, IRQ on negative edge
		//	010 = Input, IRQ on positive edge, clear IRQ on read/write
		//	011 = Input, IRQ on positive edge
		//	100 = Output, set low on read/write, reset on CA1 edge
		//	101 = Output, set low for one cycle on read/write
		//	110 = Output, low
		//	111 = Output, high
		switch(mPCR & 0xE0) {
			case 0x00:
			case 0x20:
			case 0x40:
			case 0x60:
				if (state == bool(mPCR & 0x40))
					SetIF(kIF_CB2);
				break;
			case 0x80:

				break;
			case 0xA0:
			case 0xC0:
			case 0xE0:
				break;
			default:
				VDNEVERHERE;
		}
	}
}

void ATVIA6522Emulator::SetInterruptFn(const vdfunction<void(bool)>& fn) {
	mInterruptFn = fn;
}

void ATVIA6522Emulator::Reset() {
	mIRA = mPortAInput;
	mIRB = mPortBInput;
	mORB = 0;
	mORA = 0;
	mDDRB = 0;
	mDDRA = 0;
	mT1C = 0;
	mT1L = 0;
	mT2C = 0;
	mT2L = 0;
	mSR = 0;
	mACR = 0;
	mPCR = 0;
	mIFR = 0;
	mIER = 0;
	mTimerPB7 = 0xFF;
	mTimerPB7Mask = 0x00;
	mCA2 = true;
	mCB2 = true;
	mbIrqState = false;
	mbTimer1UnderflowInProgress = false;
	mbTimer1Started = false;
	mbTimer2Started = false;
	mbTimer2Armed = false;
	mbTimer2LoadDelay = false;
	mbTimer2UnderflowInProgress = false;
	mbShiftActive = false;
	mbShiftDividerStarted = false;
	mShiftClock = true;
	mShiftOutput = true;
	mShiftCount = 0;

	if (mInterruptFn)
		mInterruptFn(false);
	
	mpScheduler->UnsetEvent(mpEventCA2Update);
	mpScheduler->UnsetEvent(mpEventCB2Update);
	mpScheduler->UnsetEvent(mpEventT1Update);
	mpScheduler->UnsetEvent(mpEventT2Update);
	mpScheduler->UnsetEvent(mpEventShiftClock);
	mpScheduler->UnsetEvent(mpEventShiftSample);

	mT1LastUpdate = mpScheduler->GetTick64();
	mT2LastUpdate = mT1LastUpdate;

	UpdateOutput();
}

uint8 ATVIA6522Emulator::DebugReadByte(uint8 address) const {
	switch(address & 15) {
		case 0:
			return (mIRB & ~mDDRB) | ((mORB ^ ((mORB ^ mTimerPB7) & mTimerPB7Mask)) & mDDRB);

		case 1:
			return (mIRA & ~mDDRA) | (mORA & mDDRA);

		case 2:
			return mDDRB;

		case 3:
			return mDDRA;

		case 4:
			return (uint8)GetT1Counter();

		case 5:
			return (uint8)(GetT1Counter() >> 8);

		case 6:
			return (uint8)mT1L;

		case 7:
			return (uint8)(mT1L >> 8);

		case 8:
			return (uint8)GetT2State().counter;

		case 9:
			return (uint8)(GetT2State().counter >> 8);

		case 10:
			return mSR;

		case 11:
			return mACR;

		case 12:
			return mPCR;

		case 13:
			{
				uint8 value = mIFR;

				if (mIER & mIFR)
					value |= 0x80;

				return value;
			}
			break;

		case 14:
			return mIER | 0x80;

		case 15:
			return (mIRA & ~mDDRA) | (mORA & mDDRA);

		default:
			VDNEVERHERE;
	}
}

uint8 ATVIA6522Emulator::ReadByte(uint8 address) {
	UpdateT1State();
	UpdateT2State();
	switch(address & 15) {
		case 0:
			// check for read-sensitive modes on CB2
			switch((mACR & 0x1C) ? 0x100 : mPCR & 0xE0) {
				case 0x00:	// input mode, negative transition - clear IFR0
				case 0x40:	// input mode, positive transition - clear IFR0
					ClearIF(kIF_CB2);
					break;

				case 0x80:	// handshake mode - assert CB2
				case 0xA0:	// pulse mode
					mpScheduler->SetEvent(1, this, kEventId_CB2Assert, mpEventCB2Update);
					break;
			}

			// clear CB1/CB2 interrupts
			ClearIF(kIF_CB1);

			return DebugReadByte(0);

		case 1:
			// check for read-sensitive modes on CA2
			switch(mPCR & 0x0E) {
				case 0x00:	// input mode, negative transition - clear IFR0
				case 0x04:	// input mode, positive transition - clear IFR0
					ClearIF(kIF_CA2);
					break;

				case 0x08:	// handshake mode - assert CA2
				case 0x0A:	// pulse mode
					mpScheduler->SetEvent(1, this, kEventId_CA2Assert, mpEventCA2Update);
					break;
			}

			// clear CA1/CA2 interrupts
			ClearIF(kIF_CA1);
			return DebugReadByte(1);

		case 2:
			return mDDRB;

		case 3:
			return mDDRA;

		case 4:
			ClearIF(kIF_T1);
			return (uint8)mT1C;

		case 5:
			return (uint8)(mT1C >> 8);

		case 6:
			return (uint8)mT1L;

		case 7:
			return (uint8)(mT1L >> 8);

		case 8:
			ClearIF(kIF_T2);
			return (uint8)mT2C;

		case 9:
			return (uint8)(mT2C >> 8);

		case 10:
			RestartShift();
			return mSR;

		case 11:
			return mACR;

		case 12:
			return mPCR;

		case 13:
			return mIFR + ((mIER & mIFR) ? 0x80 : 0x00);

		case 14:
			return mIER | 0x80;

		case 15:
			return DebugReadByte(1);

		default:
			VDNEVERHERE;
	}
}

void ATVIA6522Emulator::WriteByte(uint8 address, uint8 value) {
	UpdateT1State();
	UpdateT2State();
	switch(address & 15) {
		case 0:
			if (mORB != value) {
				const bool previousPB6 = GetPB6Input();
				uint8 delta = (mORB ^ value) & mDDRB;

				mORB = value;
				UpdatePB6(previousPB6);

				if (delta)
					UpdateOutput();
			}

			// check for write-sensitive modes on CB2
			switch((mACR & 0x1C) ? 0x100 : mPCR & 0xE0) {
				case 0x00:	// input mode, negative transition
				case 0x40:	// input mode, positive transition
					ClearIF(kIF_CB2);
					break;

				case 0x80:	// handshake mode
				case 0xA0:	// pulse mode
					mpScheduler->SetEvent(1, this, kEventId_CB2Assert, mpEventCB2Update);
					break;
			}

			// clear CB1/CB2 interrupts
			ClearIF(kIF_CB1);
			break;

		case 1:
			if (mORA != value) {
				uint8 delta = (mORA ^ value) & mDDRA;

				mORA = value;

				if (delta)
					UpdateOutput();
			}

			// check for write-sensitive modes on CA2
			switch(mPCR & 0x0E) {
				case 0x00:	// input mode, negative transition
				case 0x04:	// input mode, positive transition
					ClearIF(kIF_CA2);
					break;

				case 0x08:	// handshake mode
				case 0x0A:	// pulse mode
					mpScheduler->SetEvent(1, this, kEventId_CA2Assert, mpEventCA2Update);
					break;
			}

			// clear CA1/CA2 interrupts
			ClearIF(kIF_CA1);
			break;

		case 2:
			if (mDDRB != value) {
				const bool previousPB6 = GetPB6Input();
				uint8 delta = ~mORB & (mDDRB ^ value);

				mDDRB = value;
				UpdatePB6(previousPB6);

				if (delta)
					UpdateOutput();
			}
			break;

		case 3:
			if (mDDRA != value) {
				uint8 delta = ~mORA & (mDDRA ^ value);

				mDDRA = value;

				if (delta)
					UpdateOutput();
			}
			break;

		case 4:
		case 6:
			mT1L = (uint16)((mT1L & 0xff00) + value);
			break;

		case 5:
			mT1L = (uint16)((mT1L & 0x00ff) + ((uint32)value << 8));
			mT1C = mT1L;
			mbTimer1UnderflowInProgress = false;
			mbTimer1Started = true;
			mT1LastUpdate = mpScheduler->GetTick64();
			mTimerPB7 &= 0x7F;
			ClearIF(kIF_T1);
			UpdateT1Event();
			UpdateOutput();
			break;

		case 7:
			mT1L = (uint16)((mT1L & 0x00ff) + ((uint32)value << 8));
			ClearIF(kIF_T1);
			break;

		case 8:
			if (mbShiftDividerStarted)
				mShiftNextClock = mpScheduler->GetTick64() + GetShiftClockDelay();
			mT2L = value;
			UpdateT2Event();
			break;

		case 9:
			mT2C = (uint16)(mT2L + ((uint32)value << 8));
			mbTimer2Started = true;
			mbTimer2Armed = true;
			mbTimer2LoadDelay = !(mACR & 0x20);
			mbTimer2UnderflowInProgress = false;
			mT2LastUpdate = mpScheduler->GetTick64();
			ClearIF(kIF_T2);
			UpdateT2Event();
			break;

		case 10:
			mSR = value;
			RestartShift();
			break;

		case 11:
			// |  7  |  6  |  5  |  4  |  3  |  2  |  1  |  0  |
			// | T1control |T2ctl|  Shift control  |PBLtc|PALtc|
			//
			if (uint8 delta = mACR ^ value) {
				mACR = value;

				// check if PA latch has been enabled
				if (delta & value & 0x01) {
					// latch current port A value
					mIRA = mPortAInput;
				}

				// check if PB latch has been enabled
				if (delta & value & 0x02) {
					// latch current port B value
					mIRB = mPortBInput;
				}

				// check if timer 1 PB7 output has been changed
				if (delta & 0x80) {
					mTimerPB7Mask = value & 0x80;

					UpdateOutput();
				}
				if (delta & 0xC0)
					UpdateT1Event();
				if (delta & 0x1C) {
					StopShift();
					mpScheduler->UnsetEvent(mpEventCB2Update);
					if (!(value & 0x1C)) ClearIF(kIF_SR);
					UpdateOutput();
				}
				if (delta & 0x3C) {
					if (value & 0x20) mbTimer2LoadDelay = false;
					if ((value & 0x20) || !IsT2ShiftClock()) mbTimer2UnderflowInProgress = false;
					UpdateT2Event();
				}
			}
			break;

		case 12:
			// |  7  |  6  |  5  |  4  |  3  |  2  |  1  |  0  |
			// |       CB2       | CB1 |       CA2       | CA1 |
			//
			// CA2/CB2:
			//	000 = Input, IRQ on negative edge, clear IRQ on read/write
			//	001 = Input, IRQ on negative edge
			//	010 = Input, IRQ on positive edge, clear IRQ on read/write
			//	011 = Input, IRQ on positive edge
			//	100 = Output, set low on read/write, reset on CA1 edge
			//	101 = Output, set low for one cycle on read/write
			//	110 = Output, low
			//	111 = Output, high
			//
			if (uint8 delta = mPCR ^ value) {
				mPCR = value;

				// CB2
				if (delta & 0xE0) {
					switch(value >> 5) {
						case 0:
						case 1:
						case 2:
						case 3:
						case 7:
							mpScheduler->UnsetEvent(mpEventCB2Update);
							mCB2 = true;
							break;

						case 6:
							mpScheduler->UnsetEvent(mpEventCB2Update);
							mCB2 = false;
							break;

						case 4:
						case 5:
						default:
							break;
					}
				}

				// CA2
				if (delta & 0x0E) {
					switch((value >> 1) & 7) {
						case 0:
						case 1:
						case 2:
						case 3:
						case 7:
							mpScheduler->UnsetEvent(mpEventCA2Update);
							mCA2 = true;
							break;

						case 6:
							mpScheduler->UnsetEvent(mpEventCA2Update);
							mCA2 = false;
							break;

						case 4:
						case 5:
						default:
							break;
					}
				}

				UpdateOutput();
			}
			break;

		case 13:
			ClearIF(value);
			break;

		case 14:
			{
				const uint8 mask = (value & 0x7f);

				if (value & 0x80) {
					if (~mIER & mask) {
						mIER |= mask;

						if (!mbIrqState && (mIER & mIFR)) {
							mbIrqState = true;

							if (mInterruptFn)
								mInterruptFn(true);
						}
					}
				} else {
					if (mIER & mask) {
						mIER &= ~mask;

						if (mbIrqState && !(mIER & mIFR)) {
							mbIrqState = false;

							if (mInterruptFn)
								mInterruptFn(false);
						}
					}
				}
			}
			break;

		case 15:
			mORA = value;
			UpdateOutput();
			break;
	}
}

struct ATSaveStateVIA6522 final : public ATSnapExchangeObject<ATSaveStateVIA6522, "ATSaveStateVIA6522"> {
public:
	template<ATExchanger T>
	void Exchange(T& ex);

	uint8 mIRA = 0;
	uint8 mIRB = 0;
	uint8 mORA = 0;
	uint8 mORB = 0;
	uint8 mDDRA = 0;
	uint8 mDDRB = 0;
	uint16 mT1L = 0;
	uint16 mT1C = 0;
	uint16 mT2L = 0;
	uint16 mT2C = 0;
	uint8 mSR = 0;
	uint8 mACR = 0;
	uint8 mPCR = 0;
	uint8 mIFR = 0;
	uint8 mIER = 0;
	bool mbTimer1Started = false;
	bool mbTimer1Underflow = false;
	uint8 mTimerPB7 = 0xFF;
	bool mbTimer2Started = false;
	bool mbTimer2Armed = false;
	bool mbTimer2LoadDelay = false;
	bool mbTimer2Underflow = false;
	bool mbShiftActive = false;
	bool mShiftClock = true;
	bool mShiftOutput = true;
	uint8 mShiftCount = 0;
	bool mCB1Input = true;
	bool mCB2Input = true;
	uint32 mShiftClockDelay = 0;
	uint32 mShiftSampleDelay = 0;
};

template<ATExchanger T>
void ATSaveStateVIA6522::Exchange(T& ex) {
	ex.Transfer("arch_ira", &mIRA);
	ex.Transfer("arch_irb", &mIRB);

	ex.Transfer("arch_ora", &mORA);
	ex.Transfer("arch_orb", &mORB);
	ex.Transfer("arch_ddra", &mDDRA);
	ex.Transfer("arch_ddrb", &mDDRB);

	ex.Transfer("arch_t1l", &mT1L);
	ex.Transfer("arch_t1c", &mT1C);
	ex.Transfer("arch_t2l", &mT2L);
	ex.Transfer("arch_t2c", &mT2C);

	ex.Transfer("arch_sr", &mSR);
	ex.Transfer("arch_acr", &mACR);
	ex.Transfer("arch_pcr", &mPCR);

	ex.Transfer("arch_ifr", &mIFR);
	ex.Transfer("arch_ier", &mIER);
	ex.Transfer("timer1_started", &mbTimer1Started);
	ex.Transfer("timer1_underflow", &mbTimer1Underflow);
	ex.Transfer("timer1_pb7", &mTimerPB7);
	ex.Transfer("timer2_started", &mbTimer2Started);
	ex.Transfer("timer2_armed", &mbTimer2Armed);
	ex.Transfer("timer2_load_delay", &mbTimer2LoadDelay);
	ex.Transfer("timer2_underflow", &mbTimer2Underflow);
	ex.Transfer("shift_active", &mbShiftActive);
	ex.Transfer("shift_clock", &mShiftClock);
	ex.Transfer("shift_output", &mShiftOutput);
	ex.Transfer("shift_count", &mShiftCount);
	ex.Transfer("shift_cb1_input", &mCB1Input);
	ex.Transfer("shift_cb2_input", &mCB2Input);
	ex.Transfer("shift_clock_delay", &mShiftClockDelay);
	ex.Transfer("shift_sample_delay", &mShiftSampleDelay);
}

void ATVIA6522Emulator::LoadState(const IATObjectState *state) {
	Reset();

	if (!state)
		return;

	const auto& viastate = atser_cast<const ATSaveStateVIA6522&>(*state);

	mORA = viastate.mORA;
	mORB = viastate.mORB;
	mDDRA = viastate.mDDRA;
	mDDRB = viastate.mDDRB;

	mT1L = viastate.mT1L;
	mT1C = viastate.mT1C;
	mT2L = viastate.mT2L;
	mT2C = viastate.mT2C;

	mSR = viastate.mSR;
	mACR = viastate.mACR;
	mbTimer1Started = viastate.mbTimer1Started;
	mbTimer1UnderflowInProgress = viastate.mbTimer1Underflow;
	mTimerPB7 = viastate.mTimerPB7;
	mTimerPB7Mask = mACR & 0x80;
	mbTimer2Started = viastate.mbTimer2Started;
	mbTimer2Armed = viastate.mbTimer2Armed;
	mbTimer2LoadDelay = viastate.mbTimer2LoadDelay;
	mbTimer2UnderflowInProgress = viastate.mbTimer2Underflow;
	mbShiftActive = viastate.mbShiftActive && (mACR & 0x1C);
	mShiftClock = viastate.mShiftClock;
	mShiftOutput = viastate.mShiftOutput;
	mShiftCount = viastate.mShiftCount <= 8 ? viastate.mShiftCount : 0;
	mCB1Input = viastate.mCB1Input;
	mCB2Input = viastate.mCB2Input;
	mbShiftDividerStarted = IsT2ShiftClock() && viastate.mShiftClockDelay;
	mShiftNextClock = mpScheduler->GetTick64() + viastate.mShiftClockDelay;

	if (mACR & 0x01)
		mIRA = viastate.mIRA;
	else
		mIRA = mPortAInput;

	if (mACR & 0x02)
		mIRB = viastate.mIRB;
	else
		mIRB = mPortBInput;

	// Invoke write path to ensure invariants are upheld for PCR and IER
	WriteByte(12, viastate.mPCR);

	mIFR = viastate.mIFR & 0x7F;
	WriteByte(14, viastate.mIER | 0x80);
	WriteByte(14, ~viastate.mIER & 0x7F);
	UpdateT1Event();
	UpdateT2Event();
	if (mbShiftActive && IsCB1OutputEnabled() && viastate.mShiftClockDelay)
		mpScheduler->SetEvent(viastate.mShiftClockDelay, this, kEventId_ShiftClock, mpEventShiftClock);
	if (viastate.mShiftSampleDelay && (mACR & 0x1C) && (mACR & 0x1C) < 0x10)
		mpScheduler->SetEvent(viastate.mShiftSampleDelay, this, kEventId_ShiftSample, mpEventShiftSample);

	UpdateOutput();
}

vdrefptr<IATObjectState> ATVIA6522Emulator::SaveState() {
	UpdateT1State();
	UpdateT2State();
	vdrefptr viastate { new ATSaveStateVIA6522 };

	viastate->mIRA = mIRA;
	viastate->mIRB = mIRB;

	viastate->mORA = mORA;
	viastate->mORB = mORB;
	viastate->mDDRA = mDDRA;
	viastate->mDDRB = mDDRB;

	viastate->mT1L = mT1L;
	viastate->mT1C = mT1C;
	viastate->mT2L = mT2L;
	viastate->mT2C = mT2C;
	viastate->mSR = mSR;
	viastate->mACR = mACR;
	viastate->mPCR = mPCR;

	// encode derived IFR bit 7 for consistency with spec even though we don't use it
	viastate->mIFR = DebugReadByte(13);

	viastate->mIER = mIER;
	viastate->mbTimer1Started = mbTimer1Started;
	viastate->mbTimer1Underflow = mbTimer1UnderflowInProgress;
	viastate->mTimerPB7 = mTimerPB7;
	viastate->mbTimer2Started = mbTimer2Started;
	viastate->mbTimer2Armed = mbTimer2Armed;
	viastate->mbTimer2LoadDelay = mbTimer2LoadDelay;
	viastate->mbTimer2Underflow = mbTimer2UnderflowInProgress;
	viastate->mbShiftActive = mbShiftActive;
	viastate->mShiftClock = mShiftClock;
	viastate->mShiftOutput = mShiftOutput;
	viastate->mShiftCount = mShiftCount;
	viastate->mCB1Input = mCB1Input;
	viastate->mCB2Input = mCB2Input;
	viastate->mShiftClockDelay = mpEventShiftClock ? mpScheduler->GetTicksToEvent(mpEventShiftClock) : mbShiftDividerStarted ? GetShiftClockDelay() : 0;
	viastate->mShiftSampleDelay = mpEventShiftSample ? mpScheduler->GetTicksToEvent(mpEventShiftSample) : 0;

	return viastate;
}

void ATVIA6522Emulator::OnScheduledEvent(uint32 id) {
	switch(id) {
		case kEventId_CA2Assert:
			mpEventCA2Update = nullptr;
			if (mCA2) {
				mCA2 = false;
				UpdateOutput();
			}
			if ((mPCR & 0x0E) == 0x0A)
				mpScheduler->SetEvent(1, this, kEventId_CA2Deassert, mpEventCA2Update);
			break;

		case kEventId_CA2Deassert:
			mpEventCA2Update = nullptr;
			if (!mCA2) {
				mCA2 = true;
				UpdateOutput();
			}
			break;

		case kEventId_CB2Assert:
			mpEventCB2Update = nullptr;
			if (mCB2) {
				mCB2 = false;
				UpdateOutput();
			}
			if ((mPCR & 0xE0) == 0xA0)
				mpScheduler->SetEvent(1, this, kEventId_CB2Deassert, mpEventCB2Update);
			break;

		case kEventId_CB2Deassert:
			mpEventCB2Update = nullptr;
			if (!mCB2) {
				mCB2 = true;
				UpdateOutput();
			}
			break;

		case kEventId_T1Update:
			mpEventT1Update = nullptr;

			UpdateT1Event();
			break;

		case kEventId_T2Update:
			mpEventT2Update = nullptr;
			UpdateT2Event();
			break;

		case kEventId_ShiftClock:
			mpEventShiftClock = nullptr;
			mShiftNextClock = mpScheduler->GetTick64() + uint32(mT2L) + 2;
			ClockShift(!mShiftClock);
			if (mbShiftActive && IsCB1OutputEnabled())
				mpScheduler->SetEvent(IsT2ShiftClock() ? uint32(mT2L) + 2 : 1, this, kEventId_ShiftClock, mpEventShiftClock);
			break;

		case kEventId_ShiftSample:
			mpEventShiftSample = nullptr;
			mSR = uint8((mSR << 1) | (mCB2Input ? 1 : 0));
			if (++mShiftCount == 8) {
				mShiftCount = 0;
				SetIF(kIF_SR);
			}
			break;
	}
}

void ATVIA6522Emulator::SetIF(uint8 mask) {
	// Each active edge captures the pins, including an edge with a pending IRQ.
	if ((mask & kIF_CA1) && (mACR & 1)) mIRA = mPortAInput;
	if ((mask & kIF_CB1) && (mACR & 2)) mIRB = mPortBInput;
	if (~mIFR & mask) {
		mIFR |= mask;

		if (!mbIrqState && (mIFR & mIER)) {
			mbIrqState = true;

			if (mInterruptFn)
				mInterruptFn(true);
		}
	}
}

void ATVIA6522Emulator::ClearIF(uint8 mask) {
	if (mIFR & mask) {
		mIFR &= ~mask;

		if (mbIrqState && !(mIFR & mIER)) {
			mbIrqState = false;

			if (mInterruptFn)
				mInterruptFn(false);
		}

		// if T1 flag is being disabled, we have to re-enable active T1
		if (mask & kIF_T1)
			UpdateT1Event();
	}
}

uint32 ATVIA6522Emulator::ComputeOutput() const {
	uint8 porta = mORA | ~mDDRA;
	uint8 portb = mORB | ~mDDRB;

	portb ^= (portb ^ mTimerPB7) & mTimerPB7Mask & mDDRB;

	uint32 val = ((uint32)portb << 8) + porta;

	if (mCA2)
		val |= kATVIAOutputBit_CA2;

	const unsigned shiftMode = (mACR >> 2) & 7;
	if (shiftMode ? shiftMode < 4 || mShiftOutput : mCB2)
		val |= kATVIAOutputBit_CB2;
	if (IsCB1OutputEnabled() && mShiftClock)
		val |= kATVIAOutputBit_CB1;

	return val;
}

void ATVIA6522Emulator::UpdateOutput() {
	const uint32 val = ComputeOutput();

	if (mCurrentOutput != val) {
		mCurrentOutput = val;

		if (mpOutputFn)
			mpOutputFn(mpOutputFnData, val);
	}
}

void ATVIA6522Emulator::UpdateT1Event() {
	if (!mbTimer1Started)
		return;
	if (!(mACR & 0x40) && (mTimerPB7 & 0x80)) {
		mpScheduler->UnsetEvent(mpEventT1Update);
		return;
	}
	// If the T1 IRQ flag is already set and PB7 output is disabled, we don't
	// need the timer.
	if (!(mACR & 0x80) && (mIFR & kIF_T1)) {
		mpScheduler->UnsetEvent(mpEventT1Update);
		return;
	}

	UpdateT1State();
	
	// If an underflow is in progress, the counter is 0xFFFF and in the process
	// of being reloaded from the latch. We have to distinguish this from an
	// actual counter value of 0xFFFF loaded from a latch value of 0xFFFF.
	mpScheduler->SetEvent(mbTimer1UnderflowInProgress ? mT1L + 2 : mT1C + 1, this, kEventId_T1Update, mpEventT1Update);
}

uint16 ATVIA6522Emulator::GetT1Counter() const {
	if (!mbTimer1Started || !mpScheduler) return mT1C;
	const uint64 dt = mpScheduler->GetTick64() - mT1LastUpdate;
	if (!dt) return mT1C;
	const uint32 first = mbTimer1UnderflowInProgress ? uint32(mT1L) + 2 : uint32(mT1C) + 1;
	if (dt < first)
		return mbTimer1UnderflowInProgress ? uint16(mT1L - (dt - 1)) : uint16(mT1C - dt);
	const uint32 phase = uint32((dt - first) % (uint32(mT1L) + 2));
	return phase ? uint16(mT1L - (phase - 1)) : 0xFFFF;
}

void ATVIA6522Emulator::UpdateT1State() {
	if (!mbTimer1Started || !mpScheduler) return;
	const uint64 now = mpScheduler->GetTick64();
	const uint64 dt = now - mT1LastUpdate;
	if (!dt) return;
	const uint32 first = mbTimer1UnderflowInProgress ? uint32(mT1L) + 2 : uint32(mT1C) + 1;
	if (dt < first) {
		mT1C = GetT1Counter();
		mbTimer1UnderflowInProgress = false;
		mT1LastUpdate = now;
		return;
	}
	// Preserve the existing Rockwell model: one underflow cycle, then reload.
	// Subsequent underflows are separated by latch+2 cycles, including latch=0.
	const uint64 remaining = dt - first;
	const uint32 period = uint32(mT1L) + 2;
	const uint64 underflows = 1 + remaining / period;
	const uint32 phase = uint32(remaining % period);
	mT1C = phase ? uint16(mT1L - (phase - 1)) : 0xFFFF;
	mbTimer1UnderflowInProgress = !phase;
	mT1LastUpdate = now;
	if (mACR & 0x40) {
		if (underflows & 1) mTimerPB7 ^= 0x80;
		UpdateOutput();
		SetIF(kIF_T1);
	} else if (!(mTimerPB7 & 0x80)) {
		mTimerPB7 |= 0x80;
		UpdateOutput();
		SetIF(kIF_T1);
	}
}

bool ATVIA6522Emulator::IsT2ShiftClock() const {
	const unsigned mode = (mACR >> 2) & 7;
	return mode == 1 || mode == 4 || mode == 5;
}

ATVIA6522Emulator::Timer2State ATVIA6522Emulator::GetT2State() const {
	Timer2State state {mT2C, mbTimer2UnderflowInProgress, mbTimer2LoadDelay, false};
	if (!mbTimer2Started || !mpScheduler || (mACR & 0x20))
		return state;
	uint64 dt = mpScheduler->GetTick64() - mT2LastUpdate;
	// A high-byte write takes one complete cycle to transfer the latch.
	if (state.loadDelay && dt) { --dt; state.loadDelay = false; }
	if (!dt) return state;
	if (!IsT2ShiftClock()) {
		state.counter = uint16(mT2C - dt);
		state.reload = false;
		state.underflow = dt > mT2C;
		return state;
	}
	// In serial T2 modes the low byte reloads via $FF; every low-byte borrow
	// still decrements the high byte. Keep the reload cycle separate from a
	// genuine loaded count of $FF, just as for T1.
	const uint32 period = uint32(mT2L) + 2;
	const uint32 first = state.reload ? period : uint32(mT2C & 255) + 1;
	if (dt < first) {
		state.counter = (mT2C & 0xFF00) | uint8(state.reload ? mT2L - (dt - 1) : mT2C - dt);
		state.reload = false;
		return state;
	}
	const uint64 borrows = 1 + (dt - first) / period;
	const uint32 phase = uint32((dt - first) % period);
	state.counter = (uint16(uint8((mT2C >> 8) - borrows)) << 8) | (phase ? uint8(mT2L - (phase - 1)) : 0xFF);
	state.reload = !phase;
	state.underflow = borrows > (mT2C >> 8);
	return state;
}

void ATVIA6522Emulator::UpdateT2State() {
	if (!mpScheduler) return;
	const auto state = GetT2State();
	mT2C = state.counter;
	mbTimer2UnderflowInProgress = state.reload;
	mbTimer2LoadDelay = state.loadDelay;
	mT2LastUpdate = mpScheduler->GetTick64();
	if (state.underflow && mbTimer2Armed) {
		mbTimer2Armed = false;
		SetIF(kIF_T2);
	}
}

void ATVIA6522Emulator::UpdateT2Event() {
	UpdateT2State();
	if (!mbTimer2Armed || (mACR & 0x20)) {
		mpScheduler->UnsetEvent(mpEventT2Update);
		return;
	}
	uint32 delay = uint32(mT2C) + 1;
	if (IsT2ShiftClock()) {
		const uint32 period = uint32(mT2L) + 2;
		delay = (mbTimer2UnderflowInProgress ? period : uint32(mT2C & 255) + 1) + (mT2C >> 8) * period;
	}
	mpScheduler->SetEvent(delay + (mbTimer2LoadDelay ? 1 : 0), this, kEventId_T2Update, mpEventT2Update);
}

bool ATVIA6522Emulator::GetPB6Input() const {
	return ((mDDRB & 0x40) ? mORB : mPortBInput) & 0x40;
}

void ATVIA6522Emulator::UpdatePB6(bool previous) {
	if (!previous || GetPB6Input() || !(mACR & 0x20) || !mbTimer2Started)
		return;
	if (!mT2C-- && mbTimer2Armed) {
		mbTimer2Armed = false;
		SetIF(kIF_T2);
	}
}

bool ATVIA6522Emulator::IsCB1OutputEnabled() const {
	const unsigned mode = (mACR >> 2) & 7;
	return mode && mode != 3 && mode != 7;
}

void ATVIA6522Emulator::StopShift() {
	mpScheduler->UnsetEvent(mpEventShiftClock);
	mpScheduler->UnsetEvent(mpEventShiftSample);
	mbShiftActive = false;
	mbShiftDividerStarted = false;
	mShiftClock = true;
	mShiftCount = 0;
}

void ATVIA6522Emulator::RestartShift() {
	ClearIF(kIF_SR);
	mpScheduler->UnsetEvent(mpEventShiftSample);
	mShiftCount = 0;
	mbShiftActive = (mACR & 0x1C) != 0;
	// An SR access rearms the bit counter without moving a running CB1 clock.
	if (mbShiftActive && IsCB1OutputEnabled() && !mpEventShiftClock) {
		mShiftClock = true;
		const uint32 delay = IsT2ShiftClock() ? GetShiftClockDelay() : 2;
		mbShiftDividerStarted = IsT2ShiftClock();
		mShiftNextClock = mpScheduler->GetTick64() + delay;
		mpScheduler->SetEvent(delay, this, kEventId_ShiftClock, mpEventShiftClock);
	}
	UpdateOutput();
}

uint32 ATVIA6522Emulator::GetShiftClockDelay() const {
	const uint32 period = uint32(mT2L) + 2;
	if (!mbShiftDividerStarted) return period;
	const uint64 now = mpScheduler->GetTick64();
	if (mShiftNextClock > now) return uint32(mShiftNextClock - now);
	// The divider keeps its phase while CB1 parks after eight bits. Advance it
	// arithmetically rather than queueing idle events on every low-byte period.
	return period - uint32((now - mShiftNextClock) % period);
}

void ATVIA6522Emulator::ClockShift(bool level) {
	const unsigned mode = (mACR >> 2) & 7;
	if (IsCB1OutputEnabled()) {
		mShiftClock = level;
		if (bool(mPCR & 0x10) == level) SetIF(kIF_CB1);
	}
	if (!mbShiftActive) return;
	if (mode >= 4) {
		if (!level) {
			mShiftOutput = (mSR & 0x80) != 0;
			mSR = uint8((mSR << 1) | (mShiftOutput ? 1 : 0));
			if (++mShiftCount == 8 && (mode == 4 || mode == 7)) {
				mShiftCount = 0;
				if (mode == 7) SetIF(kIF_SR);
			}
		} else if (mShiftCount == 8) {
			mbShiftActive = false;
			SetIF(kIF_SR);
		}
	} else if (mode && level && !mpEventShiftSample) {
		// R6522 samples on the first PHI2 cycle following CB1's positive edge.
		mpScheduler->SetEvent(1, this, kEventId_ShiftSample, mpEventShiftSample);
		if (mode != 3 && mShiftCount == 7) mbShiftActive = false;
	}
	UpdateOutput();
}
