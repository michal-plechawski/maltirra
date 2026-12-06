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
#include <algorithm>
#include <cmath>
#include <at/atcore/logging.h>
#include <at/atcore/scheduler.h>
#include <at/atcore/snapshotimpl.h>
#include <at/atemulation/acia.h>

ATLogChannel g_ATLCACIAIO(false, false, "ACIAIO", "6551 ACIA input/output traffic");

namespace {
	constexpr uint32 kPollRateInitial = 30;
	constexpr uint32 kPollRateMax = 180;
}

ATACIA6551Emulator::ATACIA6551Emulator()
	: mpScheduler(nullptr), mpSlowScheduler(nullptr), mpEventTransmit(nullptr),
	  mpEventReceive(nullptr), mpEventReceivePoll(nullptr), mPollRate(0)
{
}

ATACIA6551Emulator::~ATACIA6551Emulator() { Shutdown(); }

void ATACIA6551Emulator::Init(ATScheduler *sch, ATScheduler *slowsch) {
	Shutdown();
	mpScheduler = sch;
	mpSlowScheduler = slowsch;
	Reset();
}

void ATACIA6551Emulator::CancelEvents() {
	if (mpScheduler) {
		mpScheduler->UnsetEvent(mpEventTransmit);
		mpScheduler->UnsetEvent(mpEventReceive);
		mpScheduler->UnsetEvent(mpEventEcho);
	}
	if (mpSlowScheduler) mpSlowScheduler->UnsetEvent(mpEventReceivePoll);
}

void ATACIA6551Emulator::Shutdown() {
	++mGeneration;
	CancelEvents();
	mpScheduler = nullptr;
	mpSlowScheduler = nullptr;
	mbTransmitShiftBusy = false;
	mCyclesPerByte = mCyclesPerReceive = 0;
	mIRQSources = 0;
	UpdateIRQ();
}

void ATACIA6551Emulator::SetInterruptFn(const vdfunction<void(bool)>& fn) { mpInterruptFn = fn; }
void ATACIA6551Emulator::SetReceiveReadyFn(const vdfunction<void()>& fn) { mpReceiveReadyFn = fn; }
void ATACIA6551Emulator::SetTransmitFn(const vdfunction<void(uint8, uint32)>& fn) { mpTransmitFn = fn; }
void ATACIA6551Emulator::SetControlFn(const vdfunction<void(bool, bool)>& fn) { mpControlFn = fn; }

bool ATACIA6551Emulator::IsReceiveIRQEnabled() const { return (mCommand & 3) == 1; }
bool ATACIA6551Emulator::IsTransmitIRQEnabled() const { return (mCommand & 0x1D) == 5; }
bool ATACIA6551Emulator::IsEchoEnabled() const { return (mCommand & 0x1D) == 0x11; }
bool ATACIA6551Emulator::IsTransmitEnabled() const {
	return mpScheduler && mCyclesPerByte && (mCommand & 1) && !(mCommand & 0x10)
		&& (mCommand & 0x0C) != 0x0C && mbCTS;
}

void ATACIA6551Emulator::SetIRQ(uint8 source) {
	mIRQSources |= source;
	UpdateIRQ();
}

void ATACIA6551Emulator::UpdateIRQ() {
	const bool previous = (mStatus & 0x80) != 0;
	const bool next = mIRQSources != 0;
	mStatus = (mStatus & 0x7F) | (next ? 0x80 : 0);
	if (previous != next && mpInterruptFn) mpInterruptFn(next);
}

void ATACIA6551Emulator::SetModemInput(uint8 mask, bool asserted, bool triggerIRQ) {
	const uint8 next = asserted ? mModemState & ~mask : mModemState | mask;
	if (next == mModemState) return;
	mModemState = next;
	// Freeze the visible modem levels until the pending modem IRQ is serviced.
	if (!(mIRQSources & kIRQ_Modem)) {
		mStatus = (mStatus & ~0x60) | mModemState;
		if (triggerIRQ && IsReceiveIRQEnabled()) SetIRQ(kIRQ_Modem);
	}
}

void ATACIA6551Emulator::SetDCD(bool asserted, bool triggerIRQ) { SetModemInput(0x20, asserted, triggerIRQ); }
void ATACIA6551Emulator::SetDSR(bool asserted, bool triggerIRQ) { SetModemInput(0x40, asserted, triggerIRQ); }

void ATACIA6551Emulator::SetCTS(bool asserted) {
	if (mbCTS == asserted) return;
	mbCTS = asserted;
	if (!asserted && IsTransmitIRQEnabled()) SetIRQ(kIRQ_Transmit);
	UpdateTransmitEvent(); // an in-flight character finishes before CTS pauses TX
}

void ATACIA6551Emulator::SetExternalClockRate(uint32 clockRate) {
	if (mExternalClockRate == clockRate) return;
	mExternalClockRate = clockRate;
	UpdateBaudRate();
}

bool ATACIA6551Emulator::IsReceiveReady() const {
	return mpScheduler && mpSlowScheduler && mCyclesPerReceive && (mCommand & 1) && !mpEventReceive;
}

uint8 ATACIA6551Emulator::GetDataMask() const { return uint8(255 >> ((mControl >> 5) & 3)); }

void ATACIA6551Emulator::ReceiveByte(uint8 data, uint32 baudRate, bool parityError) {
	if (!IsReceiveReady()) return;
	mpSlowScheduler->UnsetEvent(mpEventReceivePoll);
	mReceiveShiftBaudRate = mReceiveBaudRate;
	mReceiveShift = data & GetDataMask();
	mReceiveErrors = 0;
	// Transport-supplied parity is meaningful only in odd/even check modes.
	if (parityError && (mCommand & 0x20) && !(mCommand & 0x80)) mReceiveErrors |= 1;
	const uint64 difference = baudRate > mReceiveBaudRate ? uint64(baudRate) - mReceiveBaudRate : uint64(mReceiveBaudRate) - baudRate;
	if (baudRate && difference * 20 > mReceiveBaudRate) {
		mReceiveErrors |= 2;
		mReceiveShift = 0x55 & GetDataMask(); // retain the deterministic bad-baud model
	}
	mReceiveEchoDelay = uint32(std::clamp(std::round(mpScheduler->GetRate().asDouble() / mReceiveClockBaud / 2), 1.0, 99999999.0));
	mpScheduler->SetEvent(mCyclesPerReceive, this, kEventId_Receive, mpEventReceive);
}

void ATACIA6551Emulator::Reset() {
	++mGeneration;
	CancelEvents();
	mReceiveData = mReceiveShift = mReceiveErrors = 0;
	mTransmitData = mTransmitShift = 0;
	mbTransmitShiftBusy = false;
	mControl = mCommand = 0;
	mIRQSources = 0;
	UpdateIRQ();
	mStatus = mModemState | 0x10;
	mPollRate = kPollRateInitial;
	UpdateBaudRate(false);
	if (mpControlFn) mpControlFn(false, false);
}

uint8 ATACIA6551Emulator::DebugReadByte(uint8 address) const {
	switch (address & 3) {
		case 0: return mReceiveData;
		case 1: return mbCTS ? mStatus : mStatus & ~0x10;
		case 2: return mCommand;
		default: return mControl;
	}
}

uint8 ATACIA6551Emulator::ReadByte(uint8 address) {
	switch (address & 3) {
		case 0:
			// Reading data clears RDRF and receive errors, but not the latched IRQ.
			mStatus &= ~0x0F;
			return mReceiveData;
		case 1: {
			const uint8 value = DebugReadByte(1);
			const uint32 generation = mGeneration;
			mIRQSources = 0;
			UpdateIRQ();
			if (generation != mGeneration) return value;
			mStatus = (mStatus & ~0x60) | mModemState;
			if (((value ^ mModemState) & 0x60) && IsReceiveIRQEnabled()) SetIRQ(kIRQ_Modem);
			return value;
		}
		default: return DebugReadByte(address);
	}
}

void ATACIA6551Emulator::WriteByte(uint8 address, uint8 value) {
	switch (address & 3) {
		case 0:
			mTransmitData = value;
			mStatus &= ~0x10;
			if (!mbTransmitShiftBusy && IsTransmitEnabled()) LoadTransmitShifter();
			break;
		case 1:
			mStatus &= ~0x04;
			WriteByte(2, mCommand & 0xE0);
			break;
		case 2:
			if (mCommand != value) {
				const uint32 generation = mGeneration;
				mCommand = value;
				if (!(value & 1)) {
					mIRQSources &= ~kIRQ_Modem;
					mStatus = (mStatus & ~0x60) | mModemState;
					UpdateIRQ();
				}
				if (generation != mGeneration) return;
				if (mpControlFn) mpControlFn((value & 0x1C) != 0, (value & 1) != 0);
				if (generation == mGeneration) UpdateBaudRate();
			}
			break;
		case 3:
			if (mControl != value) { mControl = value; UpdateBaudRate(); }
			break;
	}
}

struct ATSaveStateACIA6551 final : public ATSnapExchangeObject<ATSaveStateACIA6551, "ATSaveStateACIA6551"> {
	template<ATExchanger T> void Exchange(T& ex);
	uint8 mArchTransmitData = 0, mArchReceiveData = 0, mArchStatus = 0x10, mArchCommand = 0, mArchControl = 0;
	bool mbIntTransmitShiftBusy = false;
	uint8 mIntTransmitShift = 0;
	uint32 mIntTransmitCyclesLeft = 0, mTransmitBaud = 0;
	bool mbIntReceiveShiftBusy = false, mbIntReceiveShiftFramingError = false;
	uint8 mIntReceiveShift = 0, mReceiveErrors = 0;
	uint32 mIntReceiveCyclesLeft = 0, mReceiveBaud = 0, mReceiveEchoDelay = 0;
	uint32 mPollRate = kPollRateInitial, mPollCyclesLeft = 0;
	uint8 mIRQSources = 0, mEchoData = 0;
	uint32 mEchoBaud = 0, mEchoCyclesLeft = 0;
};

template<ATExchanger T> void ATSaveStateACIA6551::Exchange(T& ex) {
	ex.Transfer("arch_xmit_data", &mArchTransmitData);
	ex.Transfer("arch_recv_data", &mArchReceiveData);
	ex.Transfer("arch_status", &mArchStatus);
	ex.Transfer("arch_command", &mArchCommand);
	ex.Transfer("arch_control", &mArchControl);
	ex.Transfer("int_xmit_shift_busy", &mbIntTransmitShiftBusy);
	ex.Transfer("int_xmit_shift_data", &mIntTransmitShift);
	ex.Transfer("int_xmit_cycles_left", &mIntTransmitCyclesLeft);
	ex.Transfer("int_xmit_baud", &mTransmitBaud);
	ex.Transfer("int_recv_shift_busy", &mbIntReceiveShiftBusy);
	ex.Transfer("int_recv_shift_framingerr", &mbIntReceiveShiftFramingError);
	ex.Transfer("int_recv_shift_data", &mIntReceiveShift);
	ex.Transfer("int_recv_cycles_left", &mIntReceiveCyclesLeft);
	ex.Transfer("int_recv_errors", &mReceiveErrors);
	ex.Transfer("int_recv_baud", &mReceiveBaud);
	ex.Transfer("int_recv_echo_delay", &mReceiveEchoDelay);
	ex.Transfer("int_poll_rate", &mPollRate);
	ex.Transfer("int_poll_cycles_left", &mPollCyclesLeft);
	ex.Transfer("int_irq_sources", &mIRQSources);
	ex.Transfer("int_echo_data", &mEchoData);
	ex.Transfer("int_echo_baud", &mEchoBaud);
	ex.Transfer("int_echo_cycles_left", &mEchoCyclesLeft);
}

void ATACIA6551Emulator::LoadState(const IATObjectState *state) {
	if (!state) { Reset(); return; }
	++mGeneration;
	CancelEvents();
	const auto& saved = atser_cast<const ATSaveStateACIA6551&>(*state);
	mTransmitData = saved.mArchTransmitData;
	mReceiveData = saved.mArchReceiveData;
	mCommand = saved.mArchCommand;
	mControl = saved.mArchControl;
	mIRQSources = saved.mIRQSources & 7;
	if (!mIRQSources && (saved.mArchStatus & 0x80)) mIRQSources = kIRQ_Receive;
	mStatus = (saved.mArchStatus & 0x9F) | ((mIRQSources & kIRQ_Modem) ? saved.mArchStatus & 0x60 : mModemState);
	mTransmitShift = saved.mIntTransmitShift;
	mbTransmitShiftBusy = saved.mbIntTransmitShiftBusy && saved.mIntTransmitCyclesLeft;
	mTransmitShiftBaudRate = saved.mTransmitBaud;
	mReceiveShift = saved.mIntReceiveShift;
	mReceiveErrors = saved.mReceiveErrors | (saved.mbIntReceiveShiftFramingError ? 2 : 0);
	mReceiveShiftBaudRate = saved.mReceiveBaud;
	mReceiveEchoDelay = saved.mReceiveEchoDelay;
	mPollRate = std::clamp(saved.mPollRate, kPollRateInitial, kPollRateMax);
	mEchoData = saved.mEchoData;
	mEchoBaudRate = saved.mEchoBaud;
	// Pure rate calculation: loading never consumes a host byte or invents an IRQ.
	UpdateBaudRate(false);
	if (mpScheduler) {
		if (saved.mIntTransmitCyclesLeft)
			mpScheduler->SetEvent(saved.mIntTransmitCyclesLeft, this, kEventId_Transmit, mpEventTransmit);
		if (saved.mbIntReceiveShiftBusy && saved.mIntReceiveCyclesLeft)
			mpScheduler->SetEvent(saved.mIntReceiveCyclesLeft, this, kEventId_Receive, mpEventReceive);
		else if (IsReceiveReady() && saved.mPollCyclesLeft)
			mpSlowScheduler->SetEvent(saved.mPollCyclesLeft, this, kEventId_ReceivePoll, mpEventReceivePoll);
		if (saved.mEchoCyclesLeft)
			mpScheduler->SetEvent(saved.mEchoCyclesLeft, this, kEventId_Echo, mpEventEcho);
	}
	const uint32 generation = mGeneration;
	if (mpControlFn) mpControlFn((mCommand & 0x1C) != 0, (mCommand & 1) != 0);
	if (generation == mGeneration && mpInterruptFn) mpInterruptFn((mStatus & 0x80) != 0);
}

vdrefptr<IATObjectState> ATACIA6551Emulator::SaveState() const {
	vdrefptr saved { new ATSaveStateACIA6551 };
	saved->mArchTransmitData = mTransmitData;
	saved->mArchReceiveData = mReceiveData;
	saved->mArchStatus = mStatus;
	saved->mArchCommand = mCommand;
	saved->mArchControl = mControl;
	saved->mIRQSources = mIRQSources;
	saved->mbIntTransmitShiftBusy = mbTransmitShiftBusy;
	saved->mIntTransmitShift = mTransmitShift;
	saved->mTransmitBaud = mTransmitShiftBaudRate;
	saved->mIntTransmitCyclesLeft = mpEventTransmit ? mpScheduler->GetTicksToEvent(mpEventTransmit) : 0;
	saved->mbIntReceiveShiftBusy = mpEventReceive != nullptr;
	saved->mIntReceiveShift = mReceiveShift;
	saved->mReceiveErrors = mReceiveErrors;
	saved->mbIntReceiveShiftFramingError = (mReceiveErrors & 2) != 0;
	saved->mReceiveBaud = mReceiveShiftBaudRate;
	saved->mReceiveEchoDelay = mReceiveEchoDelay;
	saved->mIntReceiveCyclesLeft = mpEventReceive ? mpScheduler->GetTicksToEvent(mpEventReceive) : 0;
	saved->mPollRate = mPollRate;
	saved->mPollCyclesLeft = mpEventReceivePoll ? mpSlowScheduler->GetTicksToEvent(mpEventReceivePoll) : 0;
	saved->mEchoData = mEchoData;
	saved->mEchoBaud = mEchoBaudRate;
	saved->mEchoCyclesLeft = mpEventEcho ? mpScheduler->GetTicksToEvent(mpEventEcho) : 0;
	return saved;
}

void ATACIA6551Emulator::OnScheduledEvent(uint32 id) {
	const uint32 generation = mGeneration;
	switch (id) {
		case kEventId_Transmit:
			mpEventTransmit = nullptr;
			if (mbTransmitShiftBusy) {
				mbTransmitShiftBusy = false;
				g_ATLCACIAIO("Transmitting byte %02X\n", mTransmitShift);
				if (mpTransmitFn) mpTransmitFn(mTransmitShift, mTransmitShiftBaudRate);
				if (generation != mGeneration || mpEventTransmit) return;
			}
			if (IsTransmitEnabled() && (mStatus & 0x10) && IsTransmitIRQEnabled()) SetIRQ(kIRQ_Transmit);
			if (generation == mGeneration) UpdateTransmitEvent();
			break;
		case kEventId_Receive: {
			mpEventReceive = nullptr;
			const bool overrun = (mStatus & 8) != 0;
			mStatus = (mStatus & ~3) | mReceiveErrors;
			if (overrun) mStatus |= 4;
			else { mReceiveData = mReceiveShift; mStatus |= 8; }
			g_ATLCACIAIO("Received byte %02X%s\n", mReceiveShift, overrun ? " (overrun!)" : "");
			if (!overrun && IsEchoEnabled() && mbCTS) {
				mEchoData = mReceiveShift;
				mEchoBaudRate = mReceiveShiftBaudRate;
				mpScheduler->SetEvent(mReceiveEchoDelay, this, kEventId_Echo, mpEventEcho);
			}
			if (IsReceiveIRQEnabled() && !(mModemState & 0x20)) SetIRQ(kIRQ_Receive);
			if (generation == mGeneration) StartReceivePoll(true);
			break;
		}
		case kEventId_ReceivePoll:
			mpEventReceivePoll = nullptr;
			if (IsReceiveReady() && mpReceiveReadyFn) mpReceiveReadyFn();
			if (generation != mGeneration) return;
			if (IsReceiveReady()) {
				if (mPollRate < kPollRateMax) ++mPollRate;
				mpSlowScheduler->SetEvent(mPollRate, this, kEventId_ReceivePoll, mpEventReceivePoll);
			}
			break;
		case kEventId_Echo:
			mpEventEcho = nullptr;
			if (IsEchoEnabled() && mbCTS && mpTransmitFn) mpTransmitFn(mEchoData, mEchoBaudRate);
			break;
	}
}

void ATACIA6551Emulator::LoadTransmitShifter() {
	if (!IsTransmitEnabled()) return;
	mTransmitShift = mTransmitData & GetDataMask();
	mTransmitShiftBaudRate = mBaudRate;
	mbTransmitShiftBusy = true;
	mStatus |= 0x10;
	mpScheduler->SetEvent(mCyclesPerByte, this, kEventId_Transmit, mpEventTransmit);
	if (IsTransmitIRQEnabled()) SetIRQ(kIRQ_Transmit);
}

void ATACIA6551Emulator::UpdateTransmitEvent() {
	if (!mpScheduler || mbTransmitShiftBusy) return;
	if (!IsTransmitEnabled()) { mpScheduler->UnsetEvent(mpEventTransmit); return; }
	if (!(mStatus & 0x10)) LoadTransmitShifter();
	else if (IsTransmitIRQEnabled() && !mpEventTransmit)
		mpScheduler->SetEvent(mCyclesPerByte, this, kEventId_Transmit, mpEventTransmit);
	else if (!IsTransmitIRQEnabled()) mpScheduler->UnsetEvent(mpEventTransmit);
}

void ATACIA6551Emulator::StartReceivePoll(bool notify) {
	if (!mpSlowScheduler) return;
	if (!IsReceiveReady()) { mpSlowScheduler->UnsetEvent(mpEventReceivePoll); return; }
	const uint32 generation = mGeneration;
	if (notify && mpReceiveReadyFn) mpReceiveReadyFn();
	if (generation != mGeneration) return;
	if (IsReceiveReady() && !mpEventReceivePoll) {
		mPollRate = kPollRateInitial;
		mpSlowScheduler->SetEvent(mPollRate, this, kEventId_ReceivePoll, mpEventReceivePoll);
	}
}

uint32 ATACIA6551Emulator::GetFrameCycles(double baudRate) const {
	if (!mpScheduler || baudRate <= 0) return 0;
	const unsigned bits = 8 - ((mControl >> 5) & 3);
	const bool parity = (mCommand & 0x20) != 0;
	unsigned stops = 2; // half-bit units retain 5N1.5 without truncation
	if (mControl & 0x80) stops = bits == 5 && !parity ? 3 : bits == 8 && parity ? 2 : 4;
	const unsigned halves = 2 + bits * 2 + (parity ? 2 : 0) + stops;
	return uint32(std::clamp(std::round(mpScheduler->GetRate().asDouble() * halves / (2 * baudRate)), 1.0, 99999999.0));
}

void ATACIA6551Emulator::UpdateBaudRate(bool startEvents) {
	static constexpr double baudTable[] = {0,50,75,109.92,134.58,150,300,600,1200,1800,2400,3600,4800,7200,9600,19200};
	const double external = double(mExternalClockRate) / 16;
	const double tx = (mControl & 15) ? baudTable[mControl & 15] : external;
	mReceiveClockBaud = (mControl & 0x10) ? tx : external;
	mBaudRate = uint32(std::round(tx));
	mReceiveBaudRate = uint32(std::round(mReceiveClockBaud));
	mCyclesPerByte = GetFrameCycles(tx);
	mCyclesPerReceive = GetFrameCycles(mReceiveClockBaud);
	if (!startEvents || !mpScheduler) return;
	const uint32 generation = mGeneration;
	if (!(mCommand & 1)) {
		mpScheduler->UnsetEvent(mpEventTransmit);
		mpScheduler->UnsetEvent(mpEventEcho);
		mbTransmitShiftBusy = false;
	}
	UpdateTransmitEvent();
	if (generation == mGeneration) StartReceivePoll(true);
}
