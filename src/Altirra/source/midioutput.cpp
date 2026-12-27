//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2015 Avery Lee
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

#include <utility>
#include "midioutput.h"
#include "debuggerlog.h"

ATDebuggerLogChannel g_ATLCMIDI(false, false, "MIDI", "MIDI command activity");

ATMidiOutput::ATMidiOutput(vdrefptr<IATNativeMidiOutput> output) : mpOutput(std::move(output)) {

	ResetState();
}

ATMidiOutput::~ATMidiOutput() = default;

void ATMidiOutput::Reset() {
	ResetState();

	if (mpOutput)
		mpOutput->Reset();
}

void *ATMidiOutput::AsInterface(uint32 id) {
	if (id == IATDeviceSerial::kTypeID)
		return static_cast<IATDeviceSerial *>(this);

	return nullptr;
}

void ATMidiOutput::SetOnStatusChange(const vdfunction<void(const ATDeviceSerialStatus&)>& fn) {
}

void ATMidiOutput::SetTerminalState(const ATDeviceSerialTerminalState&) {
}

ATDeviceSerialStatus ATMidiOutput::GetStatus() {
	return ATDeviceSerialStatus{};
}

void ATMidiOutput::SetOnReadReady(vdfunction<void()> fn) {
}

bool ATMidiOutput::Read(uint32 baudRate, uint8& c, bool& framingError) {
	return false;
}

bool ATMidiOutput::Read(uint32& baudRate, uint8& c) {
	return false;
}

void ATMidiOutput::Write(uint32 baudRate, uint8 c) {
	// reject baud rates beyond +/-5% from ideal (31.25KHz)
	if (baudRate < 29687 || baudRate > 32812) {
		mState = 0;
		return;
	}

	// real-time category message -- may be interleaved with SysEx
	if (c >= 0xF8) {
		switch(c) {
			case 0xF8:		// timing clock (24 times/quarter note)
			case 0xFA:		// start
			case 0xFB:		// continue
			case 0xFC:		// stop
			case 0xFE:		// active sensing
			case 0xFF:		// reset
				g_ATLCMIDI("Message out: %02X\n", c);
				if (mpOutput)
					mpOutput->WriteShort(c);
				break;
		}

		return;
	}

	ProcessMessageByte(c);
}

void ATMidiOutput::FlushBuffers() {
}

void ATMidiOutput::ResetState() {
	mbInSysEx = false;
	mState = 0;
	mMsgStatus = 0;
	mMsgData1 = 0;
	mMsgData2 = 0;
}

void ATMidiOutput::ProcessMessageByte(uint8 c) {
	if (mState) {
		if (c >= 0x80) {
			// Uhh... we got a control byte when we were expecting a data byte.
			// Abort the command and process it as a status byte. This is needed by the
			// CZ-101 demo, which sends a bogus $00 byte before a $C0 status.
			mState = 0;
		} else {
			ProcessDataByte(c);
			return;
		}
	}

	if (mbInSysEx) {
		if (c == 0xF7) {
			g_ATLCMIDI("SysEx message (ignored)\n");
			mbInSysEx = false;
		}
		return;
	}

	// check for running status
	if (c < 0x80) {
		// running status
		if (mMsgStatus < 0x80 || mMsgStatus >= 0xF0) {
			// only voice messages can use running status
			return;
		}

		ProcessVoiceMessageStatus(mMsgStatus);
		ProcessDataByte(c);
		return;
	}

	// voice messages are not allowed within system exclusive messages
	if (c < 0xF0 && mbInSysEx)
		return;

	mMsgStatus = c;

	if (c < 0xF0)
		ProcessVoiceMessageStatus(c);
	else
		ProcessSystemCommonMessageStatus(c);
}

void ATMidiOutput::ProcessVoiceMessageStatus(uint8 c) {
	VDASSERT(c >= 0x80 && c < 0xF0);

	switch (c & 0xF0) {
		case 0x80:		// note off
		case 0x90:		// note on
		case 0xA0:		// aftertouch
		case 0xB0:		// control change
		case 0xE0:		// pitch bend change
			mState = 1;
			break;
		case 0xC0:		// program change
		case 0xD0:		// channel pressure
			mState = 3;
			break;
	}
}

void ATMidiOutput::ProcessSystemCommonMessageStatus(uint8 c) {
	VDASSERT(c >= 0xF0 && c < 0xF8);

	switch (c) {
		case 0xF0:		// sysex
			mbInSysEx = true;
			break;

		case 0xF1:		// time code quarter frame
			mState = 3;
			break;

		case 0xF2:		// song position pointer
			mState = 1;
			break;

		case 0xF3:		// song select
			mState = 3;
			break;

		case 0xF7:		// end sysex
			mbInSysEx = false;
			break;

		case 0xF6:		// tune request
			g_ATLCMIDI("Message out: %02X\n", mMsgStatus);
			if (mpOutput)
				mpOutput->WriteShort(mMsgStatus);
			break;
	}
}

void ATMidiOutput::ProcessDataByte(uint8 c) {
	switch(mState) {
		case 1:		// two data bytes, first byte
			mMsgData1 = c;
			++mState;
			break;

		case 2:
			mMsgData2 = c;
			g_ATLCMIDI("Message out: %02X %02X %02X\n", mMsgStatus, mMsgData1, mMsgData2);
			mState = 0;
			if (mpOutput)
				mpOutput->WriteShort(mMsgStatus + ((uint32)mMsgData1 << 8) + ((uint32)mMsgData2 << 16));
			break;

		case 3:
			mMsgData1 = c;
			g_ATLCMIDI("Message out: %02X %02X\n", mMsgStatus, mMsgData1);
			if (mpOutput)
				mpOutput->WriteShort(mMsgStatus + ((uint32)mMsgData1 << 8));
			mState = 0;
			break;
	}
}
