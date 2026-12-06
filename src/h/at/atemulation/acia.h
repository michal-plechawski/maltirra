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

#ifndef f_AT_ACIA_H
#define f_AT_ACIA_H

#include <vd2/system/function.h>
#include <at/atcore/scheduler.h>

class IATObjectState;
template<typename T> class vdrefptr;

class ATACIA6551Emulator : public IATSchedulerCallback {
public:
	ATACIA6551Emulator();
	~ATACIA6551Emulator();

	void Init(ATScheduler *sch, ATScheduler *slowsch);
	void Shutdown();

	void SetInterruptFn(const vdfunction<void(bool)>& fn);
	void SetReceiveReadyFn(const vdfunction<void()>& fn);
	void SetTransmitFn(const vdfunction<void(uint8, uint32)>& fn);
	void SetControlFn(const vdfunction<void(bool /* RTS asserted */, bool /* DTR asserted */)>& fn);

	// Set whether /DCD is pulled low (asserted).
	void SetDCD(bool asserted, bool triggerIRQ);

	// Set whether /DSR is pulled low (asserted).
	void SetDSR(bool asserted, bool triggerIRQ);
	void SetCTS(bool asserted);
	// Frequency in Hz on the external 16x clock input; zero means no clock.
	void SetExternalClockRate(uint32 clockRate);

	bool IsReceiveReady() const;
	// Host-decoded data begins a frame. Parity metadata is optional because
	// byte-only transports have already stripped the physical parity bit.
	void ReceiveByte(uint8 data, uint32 baudRate, bool parityError = false);

	void Reset();

	uint8 DebugReadByte(uint8 address) const;
	uint8 ReadByte(uint8 address);
	void WriteByte(uint8 address, uint8 value);

	void LoadState(const IATObjectState *state);
	vdrefptr<IATObjectState> SaveState() const;

public:
	void OnScheduledEvent(uint32 id) override;

protected:
	void LoadTransmitShifter();
	void UpdateBaudRate(bool startEvents = true);
	void UpdateTransmitEvent();
	void StartReceivePoll(bool notify);
	void CancelEvents();
	void SetModemInput(uint8 mask, bool asserted, bool triggerIRQ);
	void SetIRQ(uint8 source);
	void UpdateIRQ();
	bool IsReceiveIRQEnabled() const;
	bool IsTransmitIRQEnabled() const;
	bool IsTransmitEnabled() const;
	bool IsEchoEnabled() const;
	uint32 GetFrameCycles(double baudRate) const;
	uint8 GetDataMask() const;

	enum {
		kEventId_Transmit = 1,
		kEventId_Receive = 2,
		kEventId_ReceivePoll = 3,
		kEventId_Echo = 4
	};
	enum { kIRQ_Receive = 1, kIRQ_Transmit = 2, kIRQ_Modem = 4 };

	uint8 mReceiveData = 0;
	uint8 mReceiveShift = 0;
	uint8 mReceiveErrors = 0;
	uint8 mTransmitData = 0;
	uint8 mTransmitShift = 0;
	bool mbTransmitShiftBusy = false;
	bool mbCTS = true;
	// Unwired inputs are enabled for existing board models (BlackBox/MIO),
	// which expose modem status through their PIA instead of these ACIA pins.
	uint8 mModemState = 0;
	uint8 mIRQSources = 0;
	uint8 mStatus = 0x10;
	uint8 mControl = 0;
	uint8 mCommand = 0;
	uint8 mEchoData = 0;
	uint32 mEchoBaudRate = 0;
	uint32 mReceiveEchoDelay = 0;
	uint32 mTransmitShiftBaudRate = 0;
	uint32 mReceiveShiftBaudRate = 0;
	uint32 mExternalClockRate = 0;
	uint32 mGeneration = 0;
	uint32 mBaudRate = 0;
	uint32 mReceiveBaudRate = 0;
	uint32 mCyclesPerByte = 0;
	uint32 mCyclesPerReceive = 0;
	double mReceiveClockBaud = 0;

	ATScheduler *mpScheduler;
	ATScheduler *mpSlowScheduler;
	ATEvent *mpEventTransmit;
	ATEvent *mpEventReceive;
	ATEvent *mpEventReceivePoll;
	ATEvent *mpEventEcho = nullptr;
	uint32 mPollRate;

	vdfunction<void(bool)> mpInterruptFn;
	vdfunction<void()> mpReceiveReadyFn;
	vdfunction<void(uint8, uint32)> mpTransmitFn;
	vdfunction<void(bool, bool)> mpControlFn;
};

#endif
