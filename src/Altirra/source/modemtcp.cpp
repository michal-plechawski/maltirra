//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2011 Avery Lee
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

#include "modemtcp.h"
#include "modemtcptransport.h"
#include "rs232.h"
#include <algorithm>
#include <atomic>
#include <bitset>
#include <cctype>
#include <cstdarg>
#include <cstring>
#include <memory>
#include <mutex>
#include <vd2/system/thread.h>
#include <vd2/system/vdstl_fastvector.h>

namespace ATNetTelnetOptions {
	enum ATTelnetOption : uint8 {
		TransmitBinary = 0,
		Echo = 1,
		SuppressGoAhead = 3,
		Status = 5,
		TimingMark = 6,
		TerminalType = 24,
		Naws = 31,
		TerminalSpeed = 32,
		ToggleFlowControl = 33,
		LineMode = 34,
		XDisplayLocation = 35,
		Environ = 36,
		Authentication = 37,
		Encrypt = 38,
		NewEnviron = 39
	};
}

namespace {
	const char *GetTelnetOptionName(uint8 c) {
		using namespace ATNetTelnetOptions;

		switch(c) {
		case TransmitBinary:	return "TRANSMIT-BINARY";
		case Echo:				return "ECHO";
		case SuppressGoAhead:	return "SUPPRESS-GO-AHEAD";
		case Status:			return "STATUS";
		case TimingMark:		return "TIMING-MARK";
		case TerminalType:		return "TERMINAL-TYPE";
		case Naws:				return "NAWS";
		case TerminalSpeed:		return "TERMINAL-SPEED";
		case ToggleFlowControl:	return "TOGGLE-FLOW-CONTROL";
		case LineMode:			return "LINEMODE";
		case XDisplayLocation:	return "X-DISPLAY-LOCATION";
		case Environ:			return "ENVIRON";
		case Authentication:	return "AUTHENTICATION";
		case Encrypt:			return "ENCRYPT";
		case NewEnviron:		return "NEW-ENVIRON";
		default:				return "?";
		}
	}

}

class ATModemDriverTCP final : public IATModemDriver, public VDThread {
public:
	ATModemDriverTCP() : VDThread("Altirra TCP modem worker") {}
	~ATModemDriverTCP() { Shutdown(); }

	bool Init(const char *, const char *, uint32, bool, IATModemDriverCallback *) override;
	void Shutdown() override;
	bool GetLastIncomingAddress(VDStringA&, uint32&) override;
	void SetLoggingEnabled(bool) override;
	void SetConfig(const ATRS232Config&) override;
	uint32 Write(const void *, uint32) override;
	uint32 Read(void *, uint32) override;
	bool ReadLogMessages(VDStringA&) override;

private:
	void ThreadRun() override;
	void RunConnection();
	void NotifyClosing();
	void OnError(ATModemEvent error);
	void OnRead(uint32 bytes);
	void QueueRead();
	void QueueWrite();
	void FlushSpecialReplies() { QueueWrite(); }
	void WakeLocked() { if (mpTransport) mpTransport->Wake(); }
	void SendDo(uint8);
	void SendDont(uint8);
	void SendWill(uint8);
	void SendWont(uint8);
	void SendCommand(uint8, uint8);
	void Log(const char *);
	void LogF(const char *, ...);

	std::mutex mMutex;
	std::unique_ptr<IATModemTCPTransport> mpTransport;
	IATModemDriverCallback *mpCB = nullptr;
	VDSignal mThreadInited;
	std::atomic<bool> mbExit { true };
	VDStringA mAddress, mService, mIncomingAddress, mTelnetTermType;
	uint32 mPort = 0, mIncomingPort = 0;
	bool mbReadEOF = false, mbConnected = false, mbClosingNotified = false;
	bool mbListenIPv6 = true, mbLoggingEnabled = false, mbWorkerLoggingEnabled = false;
	bool mbTelnetEmulation = false;
	uint32 mWriteQueuedBytes = 0, mReadIndex = 0, mReadLevel = 0;
	uint8 mReadBuffer[4096] {}, mWriteBuffer[4096] {};
	vdfastvector<uint8> mSpecialReplies;
	uint32 mSpecialReplyIndex = 0;
	VDStringA mWorkerLog, mLogMessages;
	enum TelnetState {
		kTS_WaitingForIAC,
		kTS_WaitingForCommandByte,
		kTS_WaitingForDoOptionByte,
		kTS_WaitingForDontOptionByte,
		kTS_WaitingForWillOptionByte,
		kTS_WaitingForWontOptionByte
	};

	enum TelnetSubState {
		kTSS_None,
		kTSS_SubOptionCode,
		kTSS_SubData_Discard,
		kTSS_SubData_TerminalType
	};

	TelnetState mTelnetState {};
	TelnetSubState mTelnetSubState {};
	bool mbTelnetListeningMode {};
	bool mbTelnetWaitingForEchoResponse {};
	bool mbTelnetWaitingForSGAResponse {};

	bool mbTelnetLFConversion {};
	bool mbTelnetSawIncomingCR {};
	bool mbTelnetSawOutgoingCR {};
	bool mbTelnetSawIncomingATASCII {};
	bool mbTelnetSentTerminalType {};
	bool mbTelnetBinaryModeIncoming {};
	bool mbTelnetBinaryModeOutgoing {};
	uint32 mTelnetBinaryModeIncomingPending {};

	// Which options we have sent a DO or DONT for, and shouldn't send another
	// one unless we are deliberately asking for a mode change.
	std::bitset<256> mTelnetSentDoDont;
};

IATModemDriver *ATCreateModemDriverTCP() { return new ATModemDriverTCP; }

bool ATModemDriverTCP::Init(const char *address, const char *service, uint32 port,
	bool logging, IATModemDriverCallback *callback) {
	Shutdown();
	auto transport = ATCreateModemTCPTransport();
	if (!transport)
		return false;
	{
		std::lock_guard lock(mMutex);
		mpTransport = std::move(transport);
		mAddress = address ? address : "";
		mService = service ? service : "";
		mPort = port;
		mIncomingAddress.clear();
		mIncomingPort = 0;
		mpCB = callback;
		mWriteQueuedBytes = mReadIndex = mReadLevel = 0;
		mbLoggingEnabled = mbWorkerLoggingEnabled = logging;
		mLogMessages.clear();
		mWorkerLog.clear();
		mbConnected = mbReadEOF = mbClosingNotified = false;
		mbTelnetListeningMode = mAddress.empty();
		mTelnetState = kTS_WaitingForIAC;
		mTelnetSubState = kTSS_None;
		mbTelnetWaitingForEchoResponse = mbTelnetWaitingForSGAResponse = false;
		mbTelnetSawIncomingCR = mbTelnetSawOutgoingCR = mbTelnetSawIncomingATASCII = false;
		mbTelnetSentTerminalType = false;
		mbTelnetBinaryModeIncoming = mbTelnetBinaryModeOutgoing = false;
		mTelnetBinaryModeIncomingPending = 0;
		mTelnetSentDoDont.reset();
		mSpecialReplies.clear();
		mSpecialReplyIndex = 0;
		mbExit = false;
	}
	mThreadInited.tryWait(0);
	if (!ThreadStart()) {
		Shutdown();
		return false;
	}
	mThreadInited.wait();
	return true;
}

void ATModemDriverTCP::Shutdown() {
	mbExit = true;
	{
		std::lock_guard lock(mMutex);
		WakeLocked();
	}
	ThreadWait();
	std::lock_guard lock(mMutex);
	mpTransport.reset();
	mpCB = nullptr;
	mbConnected = false;
	mReadIndex = mReadLevel = mWriteQueuedBytes = 0;
}

bool ATModemDriverTCP::GetLastIncomingAddress(VDStringA& address, uint32& port) {
	std::lock_guard lock(mMutex);
	address = mIncomingAddress;
	port = mIncomingPort;
	return !address.empty();
}

void ATModemDriverTCP::SetLoggingEnabled(bool enabled) {
	std::lock_guard lock(mMutex);
	mbLoggingEnabled = enabled;
	WakeLocked();
}

void ATModemDriverTCP::SetConfig(const ATRS232Config& config) {
	std::lock_guard lock(mMutex);
	if (mbTelnetEmulation != config.mbTelnetEmulation) {
		mTelnetState = kTS_WaitingForIAC;
		mTelnetSubState = kTSS_None;
		mbTelnetBinaryModeIncoming = mbTelnetBinaryModeOutgoing = false;
		mTelnetBinaryModeIncomingPending = 0;
		mbTelnetSentTerminalType = false;
		mbTelnetSawIncomingATASCII = false;
		mbTelnetWaitingForEchoResponse = mbTelnetWaitingForSGAResponse = false;
		mTelnetSentDoDont.reset();
	}
	if (mbTelnetEmulation != config.mbTelnetEmulation
		|| mbTelnetLFConversion != (config.mbTelnetEmulation && config.mbTelnetLFConversion)) {
		mbTelnetSawIncomingCR = mbTelnetSawOutgoingCR = false;
	}
	mbTelnetEmulation = config.mbTelnetEmulation;
	mbTelnetLFConversion = config.mbTelnetEmulation && config.mbTelnetLFConversion;
	mbListenIPv6 = config.mbListenForIPv6;
	mTelnetTermType = config.mTelnetTermType;
	for (char& c : mTelnetTermType)
		c = (char)std::toupper((unsigned char)c);
}

uint32 ATModemDriverTCP::Read(void *buf, uint32 len) {
	if (!len)
		return 0;

	mMutex.lock();
	uint32 tc = mReadLevel - mReadIndex;

	if (tc > len)
		tc = len;

	memcpy(buf, mReadBuffer + mReadIndex, tc);
	mReadIndex += tc;

	if (tc && mReadIndex >= mReadLevel)
		WakeLocked();
	mMutex.unlock();

	return tc;
}

bool ATModemDriverTCP::ReadLogMessages(VDStringA& messages) {
	mMutex.lock();
	messages = mLogMessages;
	mLogMessages.clear();
	mMutex.unlock();

	return !messages.empty();
}

uint32 ATModemDriverTCP::Write(const void *data, uint32 len) {
	if (!len)
		return 0;
	std::lock_guard lock(mMutex);
	if (mbExit || mSpecialReplyIndex < mSpecialReplies.size())
		return 0;
	const auto *input = (const uint8 *)data;
	uint32 accepted = 0;
	while (accepted < len) {
		const uint8 c = input[accepted];
		uint8 encoded[2] { c, 0 };
		uint32 count = 1;
		bool sawCR = mbTelnetSawOutgoingCR;
		if (mbTelnetEmulation) {
			if (mbTelnetLFConversion && !mbTelnetSawIncomingATASCII) {
				if (c == '\r') {
					sawCR = true;
					encoded[1] = '\n';
					count = 2;
				} else if (sawCR) {
					sawCR = false;
					if (c == '\n')
						count = 0;
				}
			} else if (!mbTelnetBinaryModeOutgoing && c == '\r') {
				count = 2; // NVT CR NUL
			}
			if (c == 0xFF) {
				encoded[1] = 0xFF;
				count = 2;
			}
		}
		// Accept an input byte only when its entire wire encoding fits. Neither
		// the input count nor CR/LF state may advance on a partial expansion.
		if (count > sizeof mWriteBuffer - mWriteQueuedBytes)
			break;
		std::memcpy(mWriteBuffer + mWriteQueuedBytes, encoded, count);
		mWriteQueuedBytes += count;
		mbTelnetSawOutgoingCR = sawCR;
		++accepted;
	}
	if (accepted)
		WakeLocked();
	return accepted;
}

void ATModemDriverTCP::ThreadRun() {
	mThreadInited.signal();
	try {
		RunConnection();
	} catch (...) {
		if (mpCB && !mbExit)
			mpCB->OnEvent(this, kATModemPhase_Connected, kATModemEvent_GenericError);
	}
	mpTransport->Close();
	std::lock_guard lock(mMutex);
	mbConnected = false;
	mbExit = true;
}

void ATModemDriverTCP::RunConnection() {
	bool ipv6;
	{
		std::lock_guard lock(mMutex);
		ipv6 = mbListenIPv6;
	}
	ATModemPhase phase = kATModemPhase_Init;
	ATModemEvent error = kATModemEvent_GenericError;
	if (!mpTransport->Start(mAddress.c_str(), mService.c_str(), mPort, ipv6, mbExit, phase, error)) {
		if (mpCB && !mbExit)
			mpCB->OnEvent(this, phase, error);
		return;
	}
	{
		std::lock_guard lock(mMutex);
		if (mbTelnetListeningMode)
			mpTransport->GetPeerAddress(mIncomingAddress, mIncomingPort);
		mbConnected = true;
		if (mbTelnetListeningMode && mbTelnetEmulation) {
			const uint8 initial[] = { 0xFF, 0xFB, ATNetTelnetOptions::Echo,
				0xFF, 0xFD, ATNetTelnetOptions::SuppressGoAhead,
				0xFF, 0xFD, ATNetTelnetOptions::LineMode };
			mSpecialReplies.insert(mSpecialReplies.end(), initial, initial + sizeof initial);
			mbTelnetWaitingForEchoResponse = mbTelnetWaitingForSGAResponse = true;
		}
	}
	if (mpCB && !mbExit)
		mpCB->OnEvent(this, kATModemPhase_Connected, kATModemEvent_Connected);
	while (!mbExit) {
		QueueRead();
		QueueWrite();
		bool read, write, done;
		{
			std::lock_guard lock(mMutex);
			done = mbReadEOF && mReadIndex == mReadLevel;
			read = !mbReadEOF && mReadIndex == mReadLevel;
			write = mbConnected && (mWriteQueuedBytes || mSpecialReplyIndex < mSpecialReplies.size());
		}
		if (done) {
			if (mpCB && !mbExit)
				mpCB->OnEvent(this, kATModemPhase_Connected, kATModemEvent_ConnectionDropped);
			break;
		}
		if (mbExit)
			break;
		ATModemTCPTransportEvents events;
		if (!mpTransport->Wait(read, write, events))
			OnError(mpTransport->GetLastError());
		else if (events.mbClosing) {
			{
				std::lock_guard lock(mMutex);
				mbConnected = false;
			}
			NotifyClosing();
		}
	}
}

void ATModemDriverTCP::NotifyClosing() {
	if (!mbClosingNotified) {
		mbClosingNotified = true;
		if (mpCB && !mbExit)
			mpCB->OnEvent(this, kATModemPhase_Connected, kATModemEvent_ConnectionClosing);
	}
}

void ATModemDriverTCP::OnError(ATModemEvent error) {
	{
		std::lock_guard lock(mMutex);
		mbConnected = false;
		mbReadEOF = true;
	}
	if (error != kATModemEvent_ConnectionDropped && mpCB && !mbExit)
		mpCB->OnEvent(this, kATModemPhase_Connected, error);
	NotifyClosing();
}

void ATModemDriverTCP::QueueRead() {
	while (!mbExit) {
		{
			std::lock_guard lock(mMutex);
			if (mbReadEOF || mReadIndex < mReadLevel)
				return;
		}
		const sint32 n = mpTransport->Recv(mReadBuffer, sizeof mReadBuffer);
		if (n > 0) {
			OnRead((uint32)n);
		} else {
			if (n == 0) {
				{
					std::lock_guard lock(mMutex);
					mbReadEOF = true;
					mbConnected = false;
				}
				NotifyClosing();
			} else if (n == -2)
				OnError(mpTransport->GetLastError());
			return;
		}
	}
}

void ATModemDriverTCP::QueueWrite() {
	while (!mbExit) {
		std::unique_lock lock(mMutex);
		if (!mbConnected) {
			mWriteQueuedBytes = 0;
			mSpecialReplies.clear();
			mSpecialReplyIndex = 0;
			return;
		}
		const uint32 replyBytes = (uint32)std::min<size_t>(sizeof mWriteBuffer - mWriteQueuedBytes,
			mSpecialReplies.size() - mSpecialReplyIndex);
		if (replyBytes) {
			std::memcpy(mWriteBuffer + mWriteQueuedBytes, mSpecialReplies.data() + mSpecialReplyIndex, replyBytes);
			mWriteQueuedBytes += replyBytes;
			mSpecialReplyIndex += replyBytes;
			if (mSpecialReplyIndex == mSpecialReplies.size()) {
				mSpecialReplies.clear();
				mSpecialReplyIndex = 0;
			}
		}
		if (!mWriteQueuedBytes)
			return;
		const uint32 queued = mWriteQueuedBytes;
		lock.unlock();
		const sint32 n = mpTransport->Send(mWriteBuffer, queued);
		if (n <= 0) {
			if (n == -2)
				OnError(mpTransport->GetLastError());
			return;
		}
		lock.lock();
		mWriteQueuedBytes -= (uint32)n;
		std::memmove(mWriteBuffer, mWriteBuffer + n, mWriteQueuedBytes);
		lock.unlock();
		if (mpCB && !mbExit)
			mpCB->OnWriteAvail(this);
	}
}

void ATModemDriverTCP::OnRead(uint32 bytes) {
	std::unique_lock lock(mMutex);
	mbWorkerLoggingEnabled = mbLoggingEnabled;
	if (!bytes) {
		mbReadEOF = true;
		return;
	}

	// Parse the read buffer and strip out any special commands. We immediately
	// queue replies for these.
	uint8 *dst = mReadBuffer;
	TelnetState state = mTelnetState;
	TelnetSubState substate = mTelnetSubState;

	if (!mbTelnetEmulation) {
		state = kTS_WaitingForIAC;
	} else {
		for(uint32 i=0; i<bytes; ++i) {
			uint8 c = mReadBuffer[i];

			switch(state) {
				case kTS_WaitingForIAC:
					if (c == 0xFF) {
						state = kTS_WaitingForCommandByte;
						continue;
					}
					break;

				case kTS_WaitingForCommandByte:
					switch(c) {
						case 0xF0:	// SE
							substate = kTSS_None;
							state = kTS_WaitingForIAC;
							continue;
						case 0xFA:	// SB
							substate = kTSS_SubOptionCode;
							state = kTS_WaitingForIAC;
							continue;
						case 0xFB:	// WILL
							state = kTS_WaitingForWillOptionByte;
							continue;
						case 0xFC:	// WONT
							state = kTS_WaitingForWontOptionByte;
							continue;

						case 0xFD:	// DO
							state = kTS_WaitingForDoOptionByte;
							continue;

						case 0xFE:	// DONT
							state = kTS_WaitingForDontOptionByte;
							continue;

						case 0xFF:	// escape
							state = kTS_WaitingForIAC;
							break;

						default:
							state = kTS_WaitingForIAC;
							continue;
					}
					break;

				case kTS_WaitingForDoOptionByte:
					LogF("Received DO %u (%s)\n", c, GetTelnetOptionName(c));
					switch(c) {
						case ATNetTelnetOptions::TransmitBinary:
							if (mbTelnetLFConversion) {
								SendWont(ATNetTelnetOptions::TransmitBinary);
							} else {
								SendWill(ATNetTelnetOptions::TransmitBinary);

								if (!mbTelnetBinaryModeOutgoing) {
									mbTelnetBinaryModeOutgoing = true;
									mbTelnetSawOutgoingCR = false;

									if (!mbTelnetBinaryModeIncoming) {
										// request that the other side transmit binary
										SendDo(ATNetTelnetOptions::TransmitBinary);

										++mTelnetBinaryModeIncomingPending;
									}
								}
							}
							break;

						case ATNetTelnetOptions::Echo:
							if (mbTelnetWaitingForEchoResponse) {
								mbTelnetWaitingForEchoResponse = false;
								break;
							}

							if (mbTelnetListeningMode) {
								// This is a lie (we don't know what the Atari will do). But in general,
								// BBS programs will echo characters except for specific cases like password
								// entry.
								SendWill(ATNetTelnetOptions::Echo);
							} else {
								// We don't support local echoing.
								SendWont(ATNetTelnetOptions::Echo);
							}
							break;

						case ATNetTelnetOptions::SuppressGoAhead:
							// We do this.
							SendWill(ATNetTelnetOptions::SuppressGoAhead);
							break;

						case ATNetTelnetOptions::TerminalType:	// TERMINAL-TYPE (RFC 1091)
							if (mbTelnetListeningMode || mTelnetTermType.empty()) {
								SendWont(ATNetTelnetOptions::TerminalType);
							} else {
								SendWill(ATNetTelnetOptions::TerminalType);
							}
							break;

						default:
							// Whatever it is, we won't do it.
							SendWont(c);
							break;
					}

					state = kTS_WaitingForIAC;
					continue;

				case kTS_WaitingForDontOptionByte:
					LogF("Received DONT %u (%s)\n", c, GetTelnetOptionName(c));

					switch(c) {
						case ATNetTelnetOptions::TransmitBinary:
							SendWont(ATNetTelnetOptions::TransmitBinary);
							mbTelnetBinaryModeOutgoing = false;

							if (mbTelnetBinaryModeIncoming) {
								SendDont(ATNetTelnetOptions::TransmitBinary);

								++mTelnetBinaryModeIncomingPending;
							}
							break;

						default:
							// Whatever it is, we're already not doing it.
							SendWont(c);
							break;
					}
					state = kTS_WaitingForIAC;
					continue;

				case kTS_WaitingForWillOptionByte:
					LogF("Received WILL %u (%s)\n", c, GetTelnetOptionName(c));

					switch(c) {
						case ATNetTelnetOptions::TransmitBinary:
							if (mTelnetBinaryModeIncomingPending) {
								--mTelnetBinaryModeIncomingPending;

								mbTelnetBinaryModeIncoming = true;
								mbTelnetSawIncomingCR = false;
							}
							break;

						case ATNetTelnetOptions::Echo:
							if (mbTelnetListeningMode)
								SendDont(ATNetTelnetOptions::Echo);
							break;

						case ATNetTelnetOptions::SuppressGoAhead:
							if (mbTelnetWaitingForSGAResponse) {
								mbTelnetWaitingForSGAResponse = false;
								break;
							}

							SendDo(ATNetTelnetOptions::SuppressGoAhead);
							break;

						case ATNetTelnetOptions::LineMode:
							if (mbTelnetListeningMode) {
								// Heeeey... turns out this telnet client supports line mode.
								// Let's turn it off.
								mSpecialReplies.push_back(0xFF);	// IAC
								mSpecialReplies.push_back(0xFA);	// SB
								mSpecialReplies.push_back(ATNetTelnetOptions::LineMode);
								mSpecialReplies.push_back(0x01);	// MODE
								mSpecialReplies.push_back(0x00);	// 0
								mSpecialReplies.push_back(0xFF);	// IAC
								mSpecialReplies.push_back(0xF0);	// SE
							}

							SendDont(c);
							break;

						default:
							SendDont(c);
							break;
					}

					state = kTS_WaitingForIAC;
					continue;

				case kTS_WaitingForWontOptionByte:
					LogF("Received WONT %u (%s)\n", c, GetTelnetOptionName(c));

					// There is no such thing as a WON'T offer, so if we receive a WON'T,
					// it has to be in response to a DO or DON'T, and the only thing we
					// need to do is update local state or send out additional other requests.
					switch(c) {
						case ATNetTelnetOptions::TransmitBinary:
							if (mbTelnetListeningMode) {
								if (mTelnetBinaryModeIncomingPending) {
									--mTelnetBinaryModeIncomingPending;

									if (mbTelnetBinaryModeIncoming) {
										mbTelnetBinaryModeIncoming = false;
									}
								}
							}
							break;

						default:
							break;
					}

					state = kTS_WaitingForIAC;
					continue;
			}

			// We need to process non-command data payloads separately because of a minor issue:
			// IAC IAC pairs are required to encode FF bytes during subnegotiation.
			switch(substate) {
			case kTSS_SubOptionCode:
				if (c == 0x18)		// TERMINAL_TYPE
					substate = kTSS_SubData_TerminalType;
				else
					substate = kTSS_SubData_Discard;
				break;

			case kTSS_SubData_TerminalType:
				if (!mbTelnetListeningMode && c == 0x01) {	// SEND
					Log("Received TERMINAL-TYPE SEND\n");

					if (mTelnetTermType.empty())
						mbTelnetSentTerminalType = true;

					const uint8 *s = mbTelnetSentTerminalType ? (const uint8 *)"UNKNOWN" : (const uint8 *)mTelnetTermType.data();
					const size_t len = mbTelnetSentTerminalType ? 7 : mTelnetTermType.size();
					mbTelnetSentTerminalType = true;

					mSpecialReplies.push_back(0xFF);		// IAC
					mSpecialReplies.push_back(0xFA);		// SB
					mSpecialReplies.push_back(0x18);		// TERMINAL-TYPE
					mSpecialReplies.push_back(0x00);		// IS
					mSpecialReplies.insert(mSpecialReplies.end(), s, s + len);
					mSpecialReplies.push_back(0xFF);		// IAC
					mSpecialReplies.push_back(0xF0);		// SE
				}

				substate = kTSS_SubData_Discard;
				break;

			case kTSS_SubData_Discard:
				break;

			case kTSS_None:
				if (mbTelnetLFConversion && !mbTelnetSawIncomingATASCII) {
					if (c == 0x9B)
						mbTelnetSawIncomingATASCII = true;
					else if (c == 0x0D)
						mbTelnetSawIncomingCR = true;
					else if (mbTelnetSawIncomingCR) {
						mbTelnetSawIncomingCR = false;

						if (c == 0x0A || (c == 0x00 && !mbTelnetBinaryModeIncoming))
							continue;
					}
				} else if (!mbTelnetBinaryModeIncoming) {
					// A CR without a following LF is stuffed as CR NUL, so we must strip the NUL in that case.
					if (c == 0x0D)
						mbTelnetSawIncomingCR = true;
					else if (mbTelnetSawIncomingCR) {
						mbTelnetSawIncomingCR = false;

						if (c == 0x00)
							continue;
					}
				}

				*dst++ = c;
				break;
			}
		}

		bytes = (uint32)(dst - mReadBuffer);
	}

	mTelnetState = state;
	mTelnetSubState = substate;

	bool logs = false;

	mReadIndex = 0;
	mReadLevel = bytes;

	if (!mWorkerLog.empty()) {
		logs = true;
		mLogMessages.append(mWorkerLog);
		mWorkerLog.clear();
	}

	lock.unlock();

	FlushSpecialReplies();

	if (mpCB && (bytes || logs))
		mpCB->OnReadAvail(this, bytes);
}

void ATModemDriverTCP::SendDo(uint8 c) {
	if (mTelnetSentDoDont[c])
		return;

	mTelnetSentDoDont[c] = true;

	LogF("Sending  DO %u (%s)\n", c, GetTelnetOptionName(c));
	SendCommand(0xFD, c);
}

void ATModemDriverTCP::SendDont(uint8 c) {
	// If we have already sent a request on this particular option, don't send
	// another one.
	if (mTelnetSentDoDont[c])
		return;

	mTelnetSentDoDont[c] = true;

	LogF("Sending  DONT %u (%s)\n", c, GetTelnetOptionName(c));
	SendCommand(0xFE, c);
}

void ATModemDriverTCP::SendWill(uint8 c) {
	LogF("Sending  WILL %u (%s)\n", c, GetTelnetOptionName(c));
	SendCommand(0xFB, c);
}

void ATModemDriverTCP::SendWont(uint8 c) {
	LogF("Sending  WONT %u (%s)\n", c, GetTelnetOptionName(c));

	SendCommand(0xFC, c);
}

void ATModemDriverTCP::SendCommand(uint8 cmd, uint8 opt) {
	uint8 c[3] = { 0xFF, cmd, opt };

	mSpecialReplies.insert(mSpecialReplies.end(), c, c+3);
}

void ATModemDriverTCP::Log(const char *msg) {
	if (mbWorkerLoggingEnabled)
		mWorkerLog.append(msg);
}

void ATModemDriverTCP::LogF(const char *format, ...) {
	if (mbWorkerLoggingEnabled) {
		va_list val;
		va_start(val, format);
		mWorkerLog.append_vsprintf(format, val);
		va_end(val);
	}
}
