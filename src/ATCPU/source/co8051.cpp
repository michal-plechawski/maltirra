//	Altirra - Atari 800/800XL/5200 emulator
//	Coprocessor library - 8051 emulator
//	Copyright (C) 2024 Avery Lee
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
//	with this program. If not, see <https://www.gnu.org/licenses/>.
//
//	As a special exception, this library can also be redistributed and/or
//	modified under an alternate license. See COPYING.RMT in the same source
//	archive for details.

#include <stdafx.h>
#include <vd2/system/binary.h>
#include <at/atcore/wraptime.h>
#include <at/atcpu/breakpoints.h>
#include <at/atcpu/co8051.h>
#include <at/atcpu/execstate.h>
#include <at/atcpu/history.h>
#include <at/atcpu/memorymap.h>

ATCoProc8051::ATCoProc8051() {
	mpFnReadPort = [this](uint8, uint8 output) -> uint8 { return output; };
	mpFnWritePort = [](uint8, uint8) {};
	mpFnReadBus = [] { return 0xFF; };
	mpFnReadXRAM = [](uint16 addr) -> uint8 { return 0xFF; };
	mpFnWriteXRAM = [](uint16 addr, uint8 data) {};
	mpFnSerialXmit = [](uint8 v) {};
	mpFnReadT0 = [] { return true; }; 
	mpFnReadT1 = [] { return true; }; 
}

void ATCoProc8051::SetProgramROM(const void *rom) {
	mpProgramROM = (const uint8 *)rom;
}

void ATCoProc8051::SetHistoryBuffer(ATCPUHistoryEntry buffer[131072]) {
	mpHistory = buffer;
}

void ATCoProc8051::GetExecState(ATCPUExecState& state) const {
	memset(&state, 0, sizeof state);

	ATCPUExecState8051& state8051 = state.m8051;
	state8051.mPC = mPC;
	state8051.mA = mA;
	state8051.mPSW = mPSW;
	state8051.mP0 = mP0;
	state8051.mP1 = mP1;
	state8051.mP2 = mP2;
	state8051.mP3 = mP3;
	state8051.mB = mB;
	state8051.mSP = mSP;
	state8051.mDPTR = mDPTR;
	for(uint32 i = 0; i < 4; ++i)
		memcpy(state8051.mReg[i], mRAM + i * 8, 8);
}

void ATCoProc8051::SetExecState(const ATCPUExecState& state) {
	const ATCPUExecState8051& state8051 = state.m8051;

	mPC = state8051.mPC;

	mA = state8051.mA;
	mB = state8051.mB;
	mSP = state8051.mSP;
	mDPTR = state8051.mDPTR;
	mPSW = state8051.mPSW;

	for(uint32 i = 0; i < 4; ++i)
		memcpy(mRAM + i * 8, state8051.mReg[i], 8);

	mpRegBank = &mRAM[mPSW & 0x18];
	WriteP0(state8051.mP0);
	WriteP1(state8051.mP1);
	WriteP2(state8051.mP2);
	WriteP3(state8051.mP3);
	mTStatesLeft = 0;
	mPendingInterrupt = 0;
	UpdateParity();
}

void ATCoProc8051::SetT0ReadHandler(const vdfunction<bool()>& fn) {
	mpFnReadT0 = fn;
}

void ATCoProc8051::SetT1ReadHandler(const vdfunction<bool()>& fn) {
	mpFnReadT1 = fn;
}

void ATCoProc8051::SetXRAMReadHandler(const vdfunction<uint8(uint16)>& fn) {
	mpFnReadXRAM= fn;
}

void ATCoProc8051::SetXRAMWriteHandler(const vdfunction<void(uint16, uint8)>& fn) {
	mpFnWriteXRAM = fn;
}

void ATCoProc8051::SetPortReadHandler(const vdfunction<uint8(uint8, uint8)>& fn) {
	mpFnReadPort = fn;
}

void ATCoProc8051::SetPortWriteHandler(const vdfunction<void(uint8, uint8)>& fn) {
	mpFnWritePort = fn;
}

void ATCoProc8051::SetBusReadHandler(const vdfunction<uint8()>& fn) {
	mpFnReadBus = fn;
}

void ATCoProc8051::SetBreakpointMap(const bool bpMap[65536], IATCPUBreakpointHandler *bpHandler) {
	mpBreakpointMap = bpMap;
	mpBreakpointHandler = bpHandler;
}

void ATCoProc8051::SetSerialXmitHandler(vdfunction<void(uint8)> fn) {
	mpFnSerialXmit = std::move(fn);
}

void ATCoProc8051::SendSerialByteDone() {
	// set transmit interrupt flag (SCON.1)
	if (!(mSCON & 0x02)) {
		mSCON |= 0x02;

		AssertInternalIrq(IntMask::Serial);
	}
}

void ATCoProc8051::ReceiveSerialByte(uint8 v) {
	// Receive only in enabled mode and preserve the unread receive buffer.
	if ((mSCON & 0x11) != 0x10)
		return;

	mSerialReadBuffer = v;

	// set receive interrupt flag (SCON.0)
	if (!(mSCON & 0x01)) {
		mSCON |= 0x01;

		AssertInternalIrq(IntMask::Serial);
	}
}

uint8 ATCoProc8051::ReadByte(uint8 addr) const {
	return mRAM[addr];
}

void ATCoProc8051::WriteByte(uint8 addr, uint8 val) {
	mRAM[addr] = val;
}

void ATCoProc8051::ColdReset() {
	memset(mRAM, 0, sizeof mRAM);
	mA = 0;

	WarmReset();
}

void ATCoProc8051::WarmReset() {
	// Keep the clock continuous, but discard any partially executed instruction.
	mCyclesBase = GetTick();
	mCyclesLeft = 0;

	mA = 0;
	mB = 0;
	mDPTR = 0;
	mPSW = 0;
	mSP = 7;
	mPC = 0;
	mpRegBank = &mRAM[0];

	mTimerLastUpdated = mCyclesBase - mCyclesLeft;

	mTCON = 0;
	mTMOD = 0;
	mTH[0] = mTH[1] = 0;
	mTL[0] = mTL[1] = 0;
	mCounterEdge[0] = mCounterEdge[1] = false;
	mPreviousT[0] = mpFnReadT0();
	mPreviousT[1] = mpFnReadT1();
	mIE = 0;
	mIP = 0;
	mSCON = 0;
	mSerialReadBuffer = 0;
	mActiveInterruptMask = IntMask{};
	mbIrqPending = false;
	mbExt0Asserted = false;
	mbExt1Asserted = false;
	mbIrqHoldoff = false;
	mbIntServicingHighPri = false;
	mbIntServicingLowPri = false;
	mbHistoryIrqPending = false;

	mP0 = 0xFF;
	mP1 = 0xFF;
	mpFnWritePort(0, 0xFF);
	mpFnWritePort(1, 0xFF);

	mP2 = mP3 = 0xFF;
	mpFnWritePort(2, 0xFF);
	mpFnWritePort(3, 0xFF);
	mTStatesLeft = 0;
	mPendingInterrupt = 0;
}

void ATCoProc8051::AssertIrq() {
	const bool wasAsserted = mbExt0Asserted;
	mbExt0Asserted = true;
	if ((mTCON & 0x01) && !wasAsserted)
		mTCON |= 0x02;
	UpdateExternalIrq();
}

void ATCoProc8051::NegateIrq() {
	mbExt0Asserted = false;
	UpdateExternalIrq();
}

void ATCoProc8051::AssertIrq1() {
	const bool wasAsserted = mbExt1Asserted;
	mbExt1Asserted = true;
	if ((mTCON & 0x04) && !wasAsserted) mTCON |= 0x08;
	UpdateExternalIrq();
}

void ATCoProc8051::NegateIrq1() {
	mbExt1Asserted = false;
	UpdateExternalIrq();
}

void ATCoProc8051::Run() {
	static const uint8 kInsnBytes[256]={
//		0 1 2 3 4 5 6 7 8 9 A B C D E F
		1,2,3,1,1,2,1,1,1,1,1,1,1,1,1,1,	// 0x
		3,2,3,1,1,2,1,1,1,1,1,1,1,1,1,1,	// 1x
		3,2,1,1,2,2,1,1,1,1,1,1,1,1,1,1,	// 2x
		3,2,1,1,2,2,1,1,1,1,1,1,1,1,1,1,	// 3x
		2,2,2,3,2,2,1,1,1,1,1,1,1,1,1,1,	// 4x
		2,2,2,3,2,2,1,1,1,1,1,1,1,1,1,1,	// 5x
		2,2,2,3,2,2,1,1,1,1,1,1,1,1,1,1,	// 6x
		2,2,2,1,2,3,2,2,2,2,2,2,2,2,2,2,	// 7x
		2,2,2,1,1,3,2,2,2,2,2,2,2,2,2,2,	// 8x
		3,2,2,1,2,2,1,1,1,1,1,1,1,1,1,1,	// 9x
		2,2,2,1,1,1,2,2,2,2,2,2,2,2,2,2,	// Ax
		2,2,2,1,3,3,3,3,3,3,3,3,3,3,3,3,	// Bx
		2,2,2,1,1,2,1,1,1,1,1,1,1,1,1,1,	// Cx
		2,2,2,1,1,3,1,1,2,2,2,2,2,2,2,2,	// Dx
		1,2,1,1,1,2,1,1,1,1,1,1,1,1,1,1,	// Ex
		1,2,1,1,1,2,1,1,1,1,1,1,1,1,1,1,	// Fx
	};

	static const uint8 kInsnCycles[256]={
//		0 1 2 3 4 5 6 7 8 9 A B C D E F
		1,2,2,1,1,1,1,1,1,1,1,1,1,1,1,1,	// 0x
		2,2,2,1,1,1,1,1,1,1,1,1,1,1,1,1,	// 1x
		2,2,2,1,1,1,1,1,1,1,1,1,1,1,1,1,	// 2x
		2,2,2,1,1,1,1,1,1,1,1,1,1,1,1,1,	// 3x
		2,2,1,2,1,1,1,1,1,1,1,1,1,1,1,1,	// 4x
		2,2,1,2,1,1,1,1,1,1,1,1,1,1,1,1,	// 5x
		2,2,1,2,1,1,1,1,1,1,1,1,1,1,1,1,	// 6x
		2,2,2,2,1,2,1,1,1,1,1,1,1,1,1,1,	// 7x
		2,2,2,2,4,2,2,2,2,2,2,2,2,2,2,2,	// 8x
		2,2,2,2,1,1,1,1,1,1,1,1,1,1,1,1,	// 9x
		2,2,2,2,4,1,2,2,2,2,2,2,2,2,2,2,	// Ax
		2,2,1,1,2,2,2,2,2,2,2,2,2,2,2,2,	// Bx
		2,2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,	// Cx
		2,2,1,1,1,2,1,1,2,2,2,2,2,2,2,2,	// Dx
		2,2,2,2,1,1,1,1,1,1,1,1,1,1,1,1,	// Ex
		2,2,2,2,1,1,1,1,1,1,1,1,1,1,1,1,	// Fx
	};

	while(mCyclesLeft > 0) {
		if (!mTStatesLeft) {
			if (mbIrqPending) DispatchInterrupt();
			if (!mTStatesLeft) {
				if (mpBreakpointMap && mpBreakpointMap[mPC] && CheckBreakpoint())
					break;
				mPendingOpcode = mpProgramROM[mPC];
				mPendingOperand = mpProgramROM[uint16(mPC + 1)];
				mPendingOperand2 = mpProgramROM[uint16(mPC + 2)];
				mTStatesLeft = kInsnCycles[mPendingOpcode];
				const uint8 opcode = mPendingOpcode, operand = mPendingOperand;
				if (mpHistory) {
					ATCPUHistoryEntry * VDRESTRICT he = &mpHistory[mHistoryIndex++ & 131071];

					he->mCycle = mCyclesBase - mCyclesLeft;
					he->mUnhaltedCycle = mCyclesBase - mCyclesLeft;
					he->mEA = 0xFFFFFFFFUL;
					he->mPC = mPC;
					he->mA = mA;
					he->mP = mPSW;
					he->m8051_P1 = mP1;
					he->m8051_P2 = mP2;
					he->mExt.m8051_R0 = mpRegBank[0];
					he->mExt.m8051_R1 = mpRegBank[1];
					he->mExt.m8051_R2 = mpRegBank[2];
					he->mExt.m8051_R3 = mpRegBank[3];
					he->m8051_R4 = mpRegBank[4];
					he->m8051_R5 = mpRegBank[5];
					he->m8051_DPTR = mDPTR;
					he->mB = 0;
					he->mK = 0;
					he->mS = mSP;
					he->mbIRQ = mbHistoryIrqPending;
					mbHistoryIrqPending = false;

					he->mOpcode[0] = opcode;
					he->mOpcode[1] = operand;
					he->mOpcode[2] = mPendingOperand2;
				}
			}
		}

		// Timers and external counter samples advance on every machine cycle,
		// including a partial instruction or the hardware interrupt call.
		--mCyclesLeft;
		UpdateTimer();
		if (--mTStatesLeft) continue;
		if (mPendingInterrupt) {
			Push(uint8(mPC));
			Push(uint8(mPC >> 8));
			mPC = mPendingInterrupt;
			mPendingInterrupt = 0;
			mbHistoryIrqPending = true;
			continue;
		}
		const uint8 opcode = mPendingOpcode, operand = mPendingOperand, operand2 = mPendingOperand2;

		mPC += kInsnBytes[opcode];

		switch(opcode) {
			case 0x24:	// ADD A,#data
				DoAdd(operand);
				break;
			case 0x26: case 0x27:	// ADD A,@Ri
				DoAdd(ReadIndirect(mpRegBank[opcode & 1]));
				break;
			case 0x35:	// ADDC A,direct
				DoAddCarry(ReadDirect(operand));
				break;
			case 0x36: case 0x37:	// ADDC A,@Ri
				DoAddCarry(ReadIndirect(mpRegBank[opcode & 1]));
				break;
			case 0x11: case 0x31: case 0x51: case 0x71:
			case 0x91: case 0xB1: case 0xD1: case 0xF1:	// ACALL addr11
				Push(uint8(mPC));
				Push(uint8(mPC >> 8));
				mPC = (mPC & 0xF800) | ((opcode & 0xE0) << 3) | operand;
				break;
			case 0x58: case 0x59: case 0x5A: case 0x5B:
			case 0x5C: case 0x5D: case 0x5E: case 0x5F:	// ANL A,Rn
				mA &= mpRegBank[opcode & 7];
				break;
			case 0x72:	WriteCarry(ReadCarry() || ReadBit(operand)); break;
			case 0xA0:	WriteCarry(ReadCarry() || !ReadBit(operand)); break;
			case 0x82:	WriteCarry(ReadCarry() && ReadBit(operand)); break;
			case 0xB0:	WriteCarry(ReadCarry() && !ReadBit(operand)); break;
			case 0xB2:	WriteBit(operand, !ReadBitRMW(operand)); break;
			case 0xB3:	WriteCarry(!ReadCarry()); break;
			case 0xB6: case 0xB7:	// CJNE @Ri,#data,rel
				{
					const uint8 value = ReadIndirect(mpRegBank[opcode & 1]);
					if (value != operand) mPC += sint8(operand2);
					WriteCarry(value < operand);
				}
				break;
			case 0x16: case 0x17:	// DEC @Ri
				{
					const uint8 addr = mpRegBank[opcode & 1];
					WriteIndirect(addr, ReadIndirect(addr) - 1);
				}
				break;
			case 0xD4:	// DA A: each correction can set carry, neither can clear it.
				{
					uint16 value = mA;
					bool carry = ReadCarry();
					if ((value & 15) > 9 || (mPSW & 0x40)) value += 6;
					carry |= value > 255;
					if ((value & 0xF0) > 0x90 || carry) value += 0x60;
					WriteCarry(carry || value > 255);
					mA = uint8(value);
				}
				break;
			case 0x73:	mPC = uint16(mDPTR + mA); break;
			case 0x76: case 0x77:	WriteIndirect(mpRegBank[opcode & 1], operand); break;
			case 0x86: case 0x87:	WriteDirect(operand, ReadIndirect(mpRegBank[opcode & 1])); break;
			case 0xE6: case 0xE7:	mA = ReadIndirect(mpRegBank[opcode & 1]); break;
			case 0xF7:	WriteIndirect(mpRegBank[1], mA); break;
			case 0xE2: case 0xE3:	mA = ReadXRAM((uint16(mP2) << 8) | mpRegBank[opcode & 1]); break;
			case 0xF2: case 0xF3:	WriteXRAM((uint16(mP2) << 8) | mpRegBank[opcode & 1], mA); break;
			case 0x42:	WriteDirect(operand, ReadDirectRMW(operand) | mA); break;
			case 0x45:	mA |= ReadDirect(operand); break;
			case 0x62:	WriteDirect(operand, ReadDirectRMW(operand) ^ mA); break;
			case 0x63:	WriteDirect(operand, ReadDirectRMW(operand) ^ operand2); break;
			case 0x64:	mA ^= operand; break;
			case 0x65:	mA ^= ReadDirect(operand); break;
			case 0x66: case 0x67:	mA ^= ReadIndirect(mpRegBank[opcode & 1]); break;
			case 0x68: case 0x69: case 0x6A: case 0x6B:
			case 0x6C: case 0x6D: case 0x6E: case 0x6F:	mA ^= mpRegBank[opcode & 7]; break;
			case 0x94:	DoSubBorrow(operand); break;
			case 0x96: case 0x97:	DoSubBorrow(ReadIndirect(mpRegBank[opcode & 1])); break;
			case 0x98: case 0x99: case 0x9A: case 0x9B:
			case 0x9C: case 0x9D: case 0x9E: case 0x9F:	DoSubBorrow(mpRegBank[opcode & 7]); break;
			case 0xC4:	mA = (mA << 4) | (mA >> 4); break;
			case 0xC5:	// XCH A,direct; ordinary port reads sample pins.
				{
					const uint8 value = ReadDirect(operand);
					WriteDirect(operand, mA);
					mA = value;
				}
				break;
			case 0xC6: case 0xC7:
				{
					const uint8 addr = mpRegBank[opcode & 1], value = ReadIndirect(addr);
					WriteIndirect(addr, mA);
					mA = value;
				}
				break;
			case 0xC8: case 0xC9: case 0xCA: case 0xCB:
			case 0xCC: case 0xCD: case 0xCE: case 0xCF:	std::swap(mA, mpRegBank[opcode & 7]); break;
			case 0xD6: case 0xD7:	// XCHD swaps only the low nibbles.
				{
					const uint8 addr = mpRegBank[opcode & 1], value = ReadIndirect(addr);
					WriteIndirect(addr, (value & 0xF0) | (mA & 15));
					mA = (mA & 0xF0) | (value & 15);
				}
				break;
			case 0xA5:	// Reserved encoding: deterministic one-cycle no-op.
				break;

			case 0x25:	// ADD A,direct
				DoAdd(ReadDirect(operand));
				break;

			case 0x28:	// ADD A,R0
			case 0x29:	// ADD A,R1
			case 0x2A:	// ADD A,R2
			case 0x2B:	// ADD A,R3
			case 0x2C:	// ADD A,R4
			case 0x2D:	// ADD A,R5
			case 0x2E:	// ADD A,R6
			case 0x2F:	// ADD A,R7
				DoAdd(mpRegBank[opcode - 0x28]);
				break;

			case 0x34:	// ADDC A,#data
				DoAddCarry(operand);
				break;

			case 0x38:	// ADDC A,R0
			case 0x39:	// ADDC A,R1
			case 0x3A:	// ADDC A,R2
			case 0x3B:	// ADDC A,R3
			case 0x3C:	// ADDC A,R4
			case 0x3D:	// ADDC A,R5
			case 0x3E:	// ADDC A,R6
			case 0x3F:	// ADDC A,R7
				DoAddCarry(mpRegBank[opcode - 0x38]);
				break;

			case 0x01:	// AJMP addr11
			case 0x21:	// AJMP addr11
			case 0x41:	// AJMP addr11
			case 0x61:	// AJMP addr11
			case 0x81:	// AJMP addr11
			case 0xA1:	// AJMP addr11
			case 0xC1:	// AJMP addr11
			case 0xE1:	// AJMP addr11
				mPC = (mPC & 0xF800) + ((uint32)(opcode - 0x01) << 3) + operand;
				break;

			case 0x52:	// ANL direct,A
				WriteDirect(operand, ReadDirectRMW(operand) & mA);
				break;

			case 0x54:	// ANL A,#data
				mA &= operand;
				break;

			case 0x55:	// ANL A,direct
				mA &= ReadDirect(operand);
				break;

			case 0x56:	// ANL A,@R0
			case 0x57:	// ANL A,@R1
				mA &= ReadIndirect(mpRegBank[opcode - 0x56]);
				break;

			case 0x53:	// ANL direct,#data
				WriteDirect(operand, ReadDirectRMW(operand) & operand2);
				break;

			case 0xB4:	// CJNE A,#data,rel
				if (mA != operand)
					mPC += (sint16)(sint8)operand2;

				WriteCarry(mA < operand);
				break;

			case 0xB5:	// CJNE A,direct,rel
				{
					const uint8 v = ReadDirect(operand);

					if (mA != v)
						mPC += (sint16)(sint8)operand2;

					WriteCarry(mA < v);
				}
				break;

			case 0xB8:	// CJNE R0,#data,rel
			case 0xB9:	// CJNE R1,#data,rel
			case 0xBA:	// CJNE R2,#data,rel
			case 0xBB:	// CJNE R3,#data,rel
			case 0xBC:	// CJNE R4,#data,rel
			case 0xBD:	// CJNE R5,#data,rel
			case 0xBE:	// CJNE R6,#data,rel
			case 0xBF:	// CJNE R7,#data,rel
				{
					uint8 rn = mpRegBank[opcode - 0xB8];

					if (rn != operand)
						mPC += (sint16)(sint8)operand2;

					WriteCarry(rn < operand);
				}
				break;

			case 0xC2:	// CLR bit
				WriteBit(operand, false);
				break;

			case 0xE4:	// CLR A
				mA = 0;
				break;

			case 0xC3:	// CLR C
				WriteCarry(false);
				break;

			case 0xF4:	// CPL A
				mA = ~mA;
				break;

			case 0x14:	// DEC A
				--mA;
				break;

			case 0x15:	// DEC direct
				WriteDirect(operand, ReadDirectRMW(operand) - 1);
				break;

			case 0x18:	// DEC R0
			case 0x19:	// DEC R1
			case 0x1A:	// DEC R2
			case 0x1B:	// DEC R3
			case 0x1C:	// DEC R4
			case 0x1D:	// DEC R5
			case 0x1E:	// DEC R6
			case 0x1F:	// DEC R7
				--mpRegBank[opcode - 0x18];
				break;

			case 0x84:	// DIV AB
				{
					// clear C and OV
					mPSW &= 0x7B;

					// if B=0, set OV and trash A/B
					if (!mB) {
						mA = 0xFF;
						mB = 0xFF;
						mPSW |= 0x04;
					} else {
						uint8 q = mA / mB;
						uint8 r = mA % mB;
						mA = q;
						mB = r;
					}
				}
				break;

			case 0xD5:	// DJNZ direct,rel
				{
					uint8 v = ReadDirectRMW(operand) - 1;
					WriteDirect(operand, v);

					if (v)
						mPC += (sint16)(sint8)operand2;
				}
				break;

			case 0xD8:	// DJNZ R0,rel
			case 0xD9:	// DJNZ R1,rel
			case 0xDA:	// DJNZ R2,rel
			case 0xDB:	// DJNZ R3,rel
			case 0xDC:	// DJNZ R4,rel
			case 0xDD:	// DJNZ R5,rel
			case 0xDE:	// DJNZ R6,rel
			case 0xDF:	// DJNZ R7,rel
				if (--mpRegBank[opcode - 0xD8])
					mPC += (sint16)(sint8)operand;
				break;

			case 0x06:	// INC @R0
			case 0x07:	// INC @R1
				{
					uint8 addr = mpRegBank[opcode - 0x06];

					WriteIndirect(addr, ReadIndirect(addr) + 1);
				}
				break;

			case 0x05:	// INC direct
				WriteDirect(operand, ReadDirectRMW(operand) + 1);
				break;

			case 0x04:	// INC A
				++mA;
				break;

			case 0xA3:	// INC DPTR
				++mDPTR;
				break;

			case 0x08:	// INC R0
			case 0x09:	// INC R1
			case 0x0A:	// INC R2
			case 0x0B:	// INC R3
			case 0x0C:	// INC R4
			case 0x0D:	// INC R5
			case 0x0E:	// INC R6
			case 0x0F:	// INC R7
				++mpRegBank[opcode - 0x08];
				break;

			case 0x20:	// JB bit,rel
				if (ReadBit(operand))
					mPC += (sint16)(sint8)operand2;
				break;

			case 0x10:	// JBC bit,rel
				if (ReadBitRMW(operand)) {
					// docs explicitly say bit is not cleared if already zero
					WriteBit(operand, false);

					mPC += (sint16)(sint8)operand2;
				}
				break;

			case 0x40:	// JC rel
				if (mPSW & 0x80)
					mPC += (sint16)(sint8)operand;
				break;

			case 0x30:	// JNB bit,rel
				if (!ReadBit(operand))
					mPC += (sint16)(sint8)operand2;
				break;

			case 0x50:	// JNC rel
				if (!ReadCarry())
					mPC += (sint16)(sint8)operand;
				break;

			case 0x70:	// JNZ rel
				if (mA)
					mPC += (sint16)(sint8)operand;
				break;

			case 0x60:	// JZ rel
				if (!mA)
					mPC += (sint16)(sint8)operand;
				break;

			case 0x12:	// LCALL addr16
				Push((uint8)mPC);
				Push((uint8)(mPC >> 8));
				mPC = (uint16(operand) << 8) | operand2;
				break;

			case 0x02:	// LJUMP addr16
				mPC = (uint16(operand) << 8) | operand2;
				break;

			case 0xA6:	// MOV @R0,direct
			case 0xA7:	// MOV @R1,direct
				WriteIndirect(mpRegBank[opcode - 0xA6], ReadDirect(operand));
				break;

			case 0xF6:	// MOV @R0,A
				WriteIndirect(mpRegBank[0], mA);
				break;

			case 0x92:	// MOV bit,C
				WriteBit(operand, ReadCarry());
				break;

			case 0x75:	// MOV direct,#imm
				WriteDirect(operand, operand2);
				break;

			case 0x85:	// MOV direct,direct
				WriteDirect(operand2, ReadDirect(operand));
				break;

			case 0xF5:	// MOV direct,A
				WriteDirect(operand, mA);
				break;

			case 0x88:	// MOV direct,R0
			case 0x89:	// MOV direct,R1
			case 0x8A:	// MOV direct,R2
			case 0x8B:	// MOV direct,R3
			case 0x8C:	// MOV direct,R4
			case 0x8D:	// MOV direct,R5
			case 0x8E:	// MOV direct,R6
			case 0x8F:	// MOV direct,R7
				WriteDirect(operand, mpRegBank[opcode - 0x88]);
				break;

			case 0x74:	// MOV A,#data
				mA = operand;
				break;

			case 0xE5:	// MOV A,direct
				mA = ReadDirect(operand);
				break;

			case 0xE8:	// MOV A,R0
			case 0xE9:	// MOV A,R1
			case 0xEA:	// MOV A,R2
			case 0xEB:	// MOV A,R3
			case 0xEC:	// MOV A,R4
			case 0xED:	// MOV A,R5
			case 0xEE:	// MOV A,R6
			case 0xEF:	// MOV A,R7
				mA = mpRegBank[opcode - 0xE8];
				break;

			case 0xA2:	// MOV C,bit
				WriteCarry(ReadBit(operand));
				break;

			case 0x90:	// MOV DPTR,#data16
				mDPTR = (uint16(operand) << 8) | operand2;
				break;

			case 0x78:	// MOV R0,#imm
			case 0x79:	// MOV R1,#imm
			case 0x7A:	// MOV R2,#imm
			case 0x7B:	// MOV R3,#imm
			case 0x7C:	// MOV R4,#imm
			case 0x7D:	// MOV R5,#imm
			case 0x7E:	// MOV R6,#imm
			case 0x7F:	// MOV R7,#imm
				mpRegBank[opcode - 0x78] = operand;
				break;

			case 0xA8:	// MOV R0,direct
			case 0xA9:	// MOV R1,direct
			case 0xAA:	// MOV R2,direct
			case 0xAB:	// MOV R3,direct
			case 0xAC:	// MOV R4,direct
			case 0xAD:	// MOV R5,direct
			case 0xAE:	// MOV R6,direct
			case 0xAF:	// MOV R7,direct
				mpRegBank[opcode - 0xA8] = ReadDirect(operand);
				break;

			case 0xF8:	// MOV R0,A
			case 0xF9:	// MOV R1,A
			case 0xFA:	// MOV R2,A
			case 0xFB:	// MOV R3,A
			case 0xFC:	// MOV R4,A
			case 0xFD:	// MOV R5,A
			case 0xFE:	// MOV R6,A
			case 0xFF:	// MOV R7,A
				mpRegBank[opcode - 0xF8] = mA;
				break;

			case 0x93:	// MOVC A,@A+DPTR
				mA = mpProgramROM[(mDPTR + mA) & 0xFFFF];
				break;

			case 0x83:	// MOVC A,@A+PC
				mA = mpProgramROM[(mPC + mA) & 0xFFFF];
				break;

			case 0xF0:	// MOVX @DPTR,A
				WriteXRAM(mDPTR, mA);
				break;

			case 0xE0:	// MOVX A,@DPTR
				mA = ReadXRAM(mDPTR);
				break;

			case 0xA4:	// MUL AB
				{
					uint32 v = (uint32)mA * mB;

					mA = (uint8)v;
					mB = (uint8)(v >> 8);

					// clear C, set OV if B>0
					mPSW &= 0x7B;

					if (mB)
						mPSW |= 0x04;
				}
				break;

			case 0x00:	// NOP
				break;

			case 0x43:	// ORL direct,#data
				WriteDirect(operand, ReadDirectRMW(operand) | operand2);
				break;

			case 0x44:	// ORL A,#imm
				mA |= operand;
				break;

			case 0x46:	// ORL A,@R0
			case 0x47:	// ORL A,@R1
				mA |= ReadIndirect(mpRegBank[opcode - 0x46]);
				break;

			case 0x48:	// ORL A,R0
			case 0x49:	// ORL A,R1
			case 0x4A:	// ORL A,R2
			case 0x4B:	// ORL A,R3
			case 0x4C:	// ORL A,R4
			case 0x4D:	// ORL A,R5
			case 0x4E:	// ORL A,R6
			case 0x4F:	// ORL A,R7
				mA |= mpRegBank[opcode - 0x48];
				break;

			case 0xD0:	// POP direct
				{
					const uint8 value = Pop();
					WriteDirect(operand, value);
				}
				break;

			case 0xC0:	// PUSH direct
				Push(ReadDirect(operand));
				break;

			case 0x22:	// RET
				mPC = Pop();
				mPC = (mPC << 8) + Pop();
				break;

			case 0x32:	// RETI
				// pop PC
				mPC = Pop();
				mPC = (mPC << 8) + Pop();

				// clear the highest priority interrupt FF active, if any, and then hold off
				// interrupts for one instruction; documented as same as RET if no interrupts
				// being serviced
				if (mbIntServicingHighPri) {
					mbIntServicingHighPri = false;
					mbIrqHoldoff = true;
					mbIrqPending = true;
				} else if (mbIntServicingLowPri) {
					mbIntServicingLowPri = false;
					mbIrqHoldoff = true;
					mbIrqPending = true;
				}
				break;

			case 0x23:	// RL A
				mA = (mA << 1) + (mA >> 7);
				break;

			case 0x33:	// RLC A
				{
					uint8 v = (mA << 1) + (mPSW & 0x80 ? 1 : 0);
					
					mPSW &= 0x7F;
					mPSW |= mA & 0x80;

					mA = v;
				}
				break;

			case 0x03:	// RR A
				mA = (mA >> 1) + (mA << 7);
				break;

			case 0x13:	// RRC A
				{
					uint8 v = (mA >> 1) + (mPSW & 0x80);
					
					mPSW &= 0x7F;
					if (mA & 1)
						mPSW |= 0x80;

					mA = v;
				}
				break;

			case 0xD2:	// SETB bit
				WriteBit(operand, true);
				break;

			case 0xD3:	// SETB C
				WriteCarry(true);
				break;

			case 0x80:	// SJMP rel
				mPC += (sint16)(sint8)operand;
				break;

			case 0x95:	// SUBB A,direct
				DoSubBorrow(ReadDirect(operand));
				break;

			default:
				[[unlikely]]
				mCyclesLeft = 0;
				mPC -= kInsnBytes[opcode];
				break;
		}
		UpdateParity();
	}
}

void ATCoProc8051::DoAdd(uint8 v) {
	uint8 a = mA;
	uint32 sum = (uint32)a + v;
	uint32 carries = sum ^ (a ^ v);

	mA = sum;

	mPSW &= 0x3B;

	// set carry
	if (sum & 0x100)
		mPSW += 0x80;

	// set auxiliary carry
	if (carries & 0x10)
		mPSW += 0x40;

	// set overflow
	switch(carries & 0x180) {
		case 0x80:
		case 0x100:
			mPSW += 0x04;
			break;

		default:
			break;
	}
}

void ATCoProc8051::DoAddCarry(uint8 v) {
	uint8 a = mA;
	uint32 sum = (uint32)a + v + (mPSW & 0x80 ? 1 : 0);
	uint32 carries = sum ^ (a ^ v);

	mA = sum;

	mPSW &= 0x3B;

	// set carry
	if (sum & 0x100)
		mPSW += 0x80;

	// set auxiliary carry
	if (carries & 0x10)
		mPSW += 0x40;

	// set overflow
	switch(carries & 0x180) {
		case 0x80:
		case 0x100:
			mPSW += 0x04;
			break;

		default:
			break;
	}
}

void ATCoProc8051::DoSubBorrow(uint8 v) {
	uint8 a = mA;
	uint8 c = (mPSW & 0x80 ? 1 : 0);
	uint32 diff = (uint32)a - v - c;
	uint32 carryIn = diff ^ a ^ v;

	mA = diff;

	mPSW &= 0x3B;

	// set carry
	if (diff & 0x100)
		mPSW += 0x80;

	// set auxiliary carry
	if (carryIn & 0x10)
		mPSW += 0x40;

	// set overflow
	switch(carryIn & 0x180) {
		case 0x80:
		case 0x100:
			mPSW += 0x04;
			break;

		default:
			break;
	}
}

bool ATCoProc8051::CheckBreakpoint() {
	if (mpBreakpointHandler->CheckBreakpoint(mPC)) {
		return true;
	}

	return false;
}

void ATCoProc8051::NegateInternalIrq(IntMask mask) {
	mActiveInterruptMask &= ~mask;
}

void ATCoProc8051::UpdateExternalIrq() {
	if (!(mTCON & 0x01)) mTCON = (mTCON & ~0x02) | (mbExt0Asserted ? 0x02 : 0);
	if (!(mTCON & 0x04)) mTCON = (mTCON & ~0x08) | (mbExt1Asserted ? 0x08 : 0);
	mActiveInterruptMask &= ~(IntMask::Ext0 | IntMask::Ext1);
	if (mTCON & 0x02) mActiveInterruptMask |= IntMask::Ext0;
	if (mTCON & 0x08) mActiveInterruptMask |= IntMask::Ext1;
	mbIrqPending = true;
}

void ATCoProc8051::AssertInternalIrq(IntMask mask) {
	// early out if interrupt is already active
	if (+(mActiveInterruptMask & mask))
		return;

	// set interrupt as active
	mActiveInterruptMask |= mask;

	// check if an interrupt is not already pending
	if (mbIrqPending)
		return;

	// check if interrupt and global interrupts are both enabled
	if ((mIE & (uint8)(mActiveInterruptMask | IntMask::Global)) > (uint8)IntMask::Global) {
		// check if interrupt is not pre-empted by priority and current servicing
		if (mIP & +mActiveInterruptMask) {
			// high priority
			if (!mbIntServicingHighPri)
				mbIrqPending = true;
		} else {
			// low priority
			if (!mbIntServicingHighPri && !mbIntServicingLowPri)
				mbIrqPending = true;
		}
	}
}

void ATCoProc8051::DispatchInterrupt() {
	if (mbIrqPending) {
		// check if a one-instruction holdoff is in effect
		if (mbIrqHoldoff) {
			// yes, clear the holdoff flag but leave pending enabled so interrupts
			// can be re-evaluated
			mbIrqHoldoff = false;
			return;
		}

		// after this point, we will dispatch an interrupt if we can, otherwise no interrupt
		// is eligible and we can stop checking
		mbIrqPending = false;

		// check if interrupts are globally disabled or a high-priority interrupt is already
		// being serviced
		if (!(mIE & 0x80) || mbIntServicingHighPri)
			return;

		// check if a high-priority interrupt is active
		const uint8 activeEnabledInts = mIE & +mActiveInterruptMask;
		uint8 intToService = mIP & activeEnabledInts;
		if (!intToService) {
			// no high-priority interrupts active -- exit if low-priority interrupts are blocked
			if (mbIntServicingLowPri)
				return;

			// exit if no interrupts are active
			intToService = +activeEnabledInts;
			if (!intToService)
				return;
		}

		if (mIP & activeEnabledInts)
			mbIntServicingHighPri = true;
		else
			mbIntServicingLowPri = true;

		// select interrupt vector according to priority:
		//	INT0 -> 0003H
		//	Timer 0 -> 000BH
		//	INT1 -> 0013H
		//	Timer 1 -> 001BH
		//	Serial port -> 0023H

		static constexpr uint8 kInterruptVectors[] {
			0x00, 0x03, 0x0B, 0x03, 0x13, 0x03, 0x0B, 0x03, 0x1B, 0x03, 0x0B, 0x03, 0x13, 0x03, 0x0B, 0x03,
			0x23, 0x03, 0x0B, 0x03, 0x13, 0x03, 0x0B, 0x03, 0x1B, 0x03, 0x0B, 0x03, 0x13, 0x03, 0x0B, 0x03
		};
		static_assert(vdcountof(kInterruptVectors) == 32);

		uint8 selectedInterrupt = 1;
		while (!(intToService & selectedInterrupt))
			selectedInterrupt <<= 1;

		mPendingInterrupt = kInterruptVectors[intToService & 31];
		mTStatesLeft = 2;

		if ((selectedInterrupt & +IntMask::Ext0) && (mTCON & 0x01)) {
			mTCON &= (uint8)~0x02;
			mActiveInterruptMask &= ~IntMask::Ext0;
		}

		if (selectedInterrupt & +IntMask::Timer0) {
			mTCON &= (uint8)~0x20;
			NegateInternalIrq(IntMask::Timer0);
		}
		if ((selectedInterrupt & +IntMask::Ext1) && (mTCON & 0x04)) {
			mTCON &= uint8(~0x08);
			NegateInternalIrq(IntMask::Ext1);
		}
		if (selectedInterrupt & +IntMask::Timer1) {
			mTCON &= uint8(~0x80);
			NegateInternalIrq(IntMask::Timer1);
		}

	}
}

uint32 ATCoProc8051::GetTick() const {
	return mCyclesBase - mCyclesLeft;
}

uint8 ATCoProc8051::ReadPSW() const {
	return mPSW;
}

void ATCoProc8051::WritePSW(uint8 v) {
	if (mPSW != v) {
		uint8 delta = mPSW ^ v;
		mPSW = v;

		if (delta & 0x18)
			mpRegBank = &mRAM[v & 0x18];
	}
}

void ATCoProc8051::WriteIE(uint8 v) {
	// Any write to IE causes a one-insn interrupt holdoff. Note that this needs to
	// happen even if IE wasn't changed.
	mbIrqHoldoff = true;
	mbIrqPending = true;

	mIE = v;
}

void ATCoProc8051::WriteIP(uint8 v) {
	// Any write to IP causes a one-insn interrupt holdoff. Note that this needs to
	// happen even if IP wasn't changed.
	mbIrqHoldoff = true;
	mbIrqPending = true;

	mIP = v;
}

uint8 ATCoProc8051::ReadTCON() { return mTCON; }

void ATCoProc8051::WriteTCON(uint8 v) {
	mTCON = v;
	UpdateExternalIrq();
	for(unsigned i = 0; i < 2; ++i) {
		const auto mask = i ? IntMask::Timer1 : IntMask::Timer0;
		if (mTCON & (0x20 << (2 * i))) AssertInternalIrq(mask);
		else NegateInternalIrq(mask);
	}
}

void ATCoProc8051::WriteTMOD(uint8 v) { mTMOD = v; }

void ATCoProc8051::SetTimerOverflow(unsigned index) {
	mTCON |= index ? 0x80 : 0x20;
	AssertInternalIrq(index ? IntMask::Timer1 : IntMask::Timer0);
}

void ATCoProc8051::AdvanceTimer(unsigned index, unsigned mode, bool signalOverflow) {
	bool overflow = false;
	if (mode == 0) {
		const uint16 count = (uint16(mTH[index]) << 5) | (mTL[index] & 31);
		const uint16 next = count + 1;
		mTH[index] = uint8(next >> 5);
		mTL[index] = (mTL[index] & 0xE0) | (next & 31);
		overflow = next == 0x2000;
	} else if (mode == 1) {
		if (!++mTL[index]) overflow = !++mTH[index];
	} else if (mode == 2) {
		if (!++mTL[index]) { mTL[index] = mTH[index]; overflow = true; }
	} else if (!index) {
		overflow = !++mTL[0];
	}
	if (overflow && signalOverflow) SetTimerOverflow(index);
}

void ATCoProc8051::UpdateTimer() {
	const uint32 t = GetTick();
	uint32 elapsed = t - mTimerLastUpdated;
	mTimerLastUpdated = t;
	while(elapsed--) {
		const uint8 pins = ReadP3();
		const bool input[2] = {bool(pins & 0x10), bool(pins & 0x20)};
		const bool split = (mTMOD & 3) == 3;
		for(unsigned i = 0; i < 2; ++i) {
			const uint8 control = mTMOD >> (i * 4);
			const unsigned mode = control & 3;
			// A falling edge is sampled this cycle; its count appears in the next cycle.
			const bool counterTick = mCounterEdge[i];
			mCounterEdge[i] = mPreviousT[i] && !input[i];
			mPreviousT[i] = input[i];
			const bool enabled = (i && split) ? mode != 3 : bool(mTCON & (0x10 << (i * 2)));
			const bool gate = !(control & 8) || bool(pins & (4 << i));
			if (enabled && gate && (!(control & 4) || counterTick))
				AdvanceTimer(i, mode, !(i && split));
		}
		// In split mode TH0 is an independent internal timer using TR1 and TF1.
		if (split && (mTCON & 0x40) && !++mTH[0]) SetTimerOverflow(1);
	}
}

uint8 ATCoProc8051::ReadP0() const {
	return mP0 & mpFnReadPort(0, mP0);
}

uint8 ATCoProc8051::ReadP1() const {
	return mP1 & mpFnReadPort(1, mP1);
}

uint8 ATCoProc8051::ReadP2() const {
	return mP2 & mpFnReadPort(2, mP2);
}

uint8 ATCoProc8051::ReadP3() const {
	// P3.0 - RXD
	// P3.1 - TXD
	// P3.2 - /INT0
	// P3.3 - /INT1
	// P3.4 - T0
	// P3.5 - T1
	// P3.6 - /WR
	// P3.7 - /RD

	return mP3 & mpFnReadPort(3, mP3) & (uint8)(0xCF
		+ (mpFnReadT0() ? 0x10 : 0x00)
		+ (mpFnReadT1() ? 0x20 : 0x00)
		- (mbExt0Asserted ? 0x04 : 0x00) - (mbExt1Asserted ? 0x08 : 0x00));
}

void ATCoProc8051::WriteP0(uint8 v) {
	if (mP0 != v) {
		mP0 = v;

		mpFnWritePort(0, v);
	}
}

void ATCoProc8051::WriteP1(uint8 v) {
	if (mP1 != v) {
		mP1 = v;

		mpFnWritePort(1, v);
	}
}

void ATCoProc8051::WriteP2(uint8 v) {
	if (mP2 != v) { mP2 = v; mpFnWritePort(2, v); }
}

void ATCoProc8051::WriteP3(uint8 v) {
	if (mP3 != v) { mP3 = v; mpFnWritePort(3, v); }
}

uint8 ATCoProc8051::ReadSCON() const {
	return mSCON;
}

void ATCoProc8051::WriteSCON(uint8 v){
	if (mSCON == v)
		return;

	mSCON = v;
	if (mSCON & 0x03)
		AssertInternalIrq(IntMask::Serial);
	else
		NegateInternalIrq(IntMask::Serial);
}

uint8 ATCoProc8051::ReadSBUF() const {
	return mSerialReadBuffer;
}

void ATCoProc8051::WriteSBUF(uint8 v) {
	// Unlike a lot of UARTs, the 8051 does not have a separate output buffer
	// and shift registers -- SBUF itself is the shift register.
	mpFnSerialXmit(v);
}

void ATCoProc8051::UpdateParity() {
	uint8 bits = mA ^ (mA >> 4);
	bits ^= bits >> 2;
	bits ^= bits >> 1;
	mPSW = (mPSW & 0xFE) | (bits & 1);
}

bool ATCoProc8051::ReadCarry() {
	return (mPSW & 0x80) != 0;
}

void ATCoProc8051::WriteCarry(bool v) {
	if (v)
		mPSW |= 0x80;
	else
		mPSW &= 0x7F;
}

uint8 ATCoProc8051::ReadDirect(uint8 addr) {
	if (addr < 0x80) {
		return mRAM[addr];
	} else {
		switch(addr) {
			case 0x80:	return ReadP0();
			case 0x81:	return mSP;
			case 0x82:	return (uint8)mDPTR;
			case 0x83:	return (uint8)(mDPTR >> 8);
			case 0x88:	return ReadTCON();
			case 0x89:	return mTMOD;
			case 0x8A:	return mTL[0];
			case 0x8C:	return mTH[0];
			case 0x8B:	return mTL[1];
			case 0x8D:	return mTH[1];
			case 0x90:	return ReadP1();
			case 0x98:	return ReadSCON();
			case 0x99:	return ReadSBUF();
			case 0xA0:	return ReadP2();
			case 0xA8:	return mIE;
			case 0xB0:	return ReadP3();
			case 0xB8:	return mIP;
			case 0xD0:	return ReadPSW();
			case 0xE0:	return mA;
			case 0xF0:	return mB;
			default:	return 0;
		}
	}
}

uint8 ATCoProc8051::ReadDirectRMW(uint8 addr) {
	// read/modify/write instructions read the latch instead of the port
	switch(addr) {
		case 0x80:	return mP0;
		case 0x90:	return mP1;
		case 0xA0:	return mP2;
		case 0xB0:	return mP3;
		default:	return ReadDirect(addr);
	}
}

void ATCoProc8051::WriteDirect(uint8 addr, uint8 v) {
	if (addr < 0x80) {
		mRAM[addr] = v;
	} else {
		switch(addr) {
			case 0x80:	WriteP0(v); break;
			case 0x81:	mSP = v; break;
			case 0x82:	mDPTR = (mDPTR & 0xFF00) + v; break;
			case 0x83:	mDPTR = (uint8)mDPTR + ((uint16)v << 8); break;
			case 0x88:	WriteTCON(v); break;
			case 0x89:	WriteTMOD(v); break;
			case 0x8A:	mTL[0] = v; break;
			case 0x8C:	mTH[0] = v; break;
			case 0x8B:	mTL[1] = v; break;
			case 0x8D:	mTH[1] = v; break;
			case 0x90:	WriteP1(v); break;
			case 0x98:	WriteSCON(v); break;
			case 0x99:	WriteSBUF(v); break;
			case 0xA0:	WriteP2(v); break;
			case 0xA8:	WriteIE(v); break;
			case 0xB0:	WriteP3(v); break;
			case 0xB8:	WriteIP(v); break;
			case 0xD0:	WritePSW(v); break;
			case 0xE0:	mA = v; break;
			case 0xF0:	mB = v; break;
			default:	break;
		}
	}
}

// Bit access
//
// Bit accesses in 00.7FH access bits in 20-3FH internal memory, and bit accesses
// in 80..FFH access bits 0-7 in SFR addresses 80H, 88H, 90H....
//
bool ATCoProc8051::ReadBit(uint8 bitAddr) {
	const uint8 byteAddr = bitAddr < 0x80 ? 0x20 + (bitAddr >> 3) : bitAddr & 0xF8;
	const uint8 bv = ReadDirect(byteAddr);

	return (bv & (1 << (bitAddr & 7))) != 0;
}

bool ATCoProc8051::ReadBitRMW(uint8 bitAddr) {
	const uint8 byteAddr = bitAddr < 0x80 ? 0x20 + (bitAddr >> 3) : bitAddr & 0xF8;
	const uint8 bv = ReadDirectRMW(byteAddr);

	return (bv & (1 << (bitAddr & 7))) != 0;
}

void ATCoProc8051::WriteBit(uint8 bitAddr, bool v) {
	const uint8 bit = 1 << (bitAddr & 7);
	const uint8 byteAddr = bitAddr < 0x80 ? 0x20 + (bitAddr >> 3) : bitAddr & 0xF8;
	const uint8 bv = ReadDirectRMW(byteAddr);

	if (v)
		WriteDirect(byteAddr, bv | bit);
	else
		WriteDirect(byteAddr, bv & ~bit);
}

// Indirect access
//
// The 8051 only allows access to internal RAM with indirect access; SFRs are not
// accessible. The 8052 has an extra 128 bytes of internal RAM underneath the SFRs.
//
uint8 ATCoProc8051::ReadIndirect(uint8 addr) {
	return addr < 0x80 ? mRAM[addr] : 0;
}

void ATCoProc8051::WriteIndirect(uint8 addr, uint8 v) {
	if (addr < 0x80)
		mRAM[addr] = v;
}

uint8 ATCoProc8051::ReadXRAM(uint16 addr) {
	return mpFnReadXRAM(addr);
}

void ATCoProc8051::WriteXRAM(uint16 addr, uint8 v) {
	mpFnWriteXRAM(addr, v);
}

void ATCoProc8051::Push(uint8 v) {
	WriteIndirect(++mSP, v);
}

uint8 ATCoProc8051::Pop() {
	const uint8 v = ReadIndirect(mSP);
	--mSP;

	return v;
}
