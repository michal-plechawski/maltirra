//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2025 Avery Lee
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

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cstring>
#include <utility>
#include <at/atcore/asyncdispatcher.h>
#include <vd2/system/thread.h>
#include <pipeserial.h>

namespace {
class PipeSerialEngine final : public vdrefcounted<IATPipeSerialEngine>, public VDThread {
public:
	~PipeSerialEngine() override { Shutdown(); }
	bool Init(const wchar_t *path, IATAsyncDispatcher& dispatcher, vdfunction<void()> changed) override;
	void Shutdown() override;
	ATPipeSerialEngineState GetState() override;
	bool Read(uint8& byte) override;
	void Write(uint8 byte) override;

private:
	void ThreadRun() override;
	void QueueChanged();
	void OnDispatcherChanged();
	void CloseHandles();
	void SetError(const wchar_t *error);

	IATAsyncDispatcher *mpAsyncDispatcher = nullptr;
	vdfunction<void()> mpChanged;
	uint64 mAsyncCallback = 0;
	bool mbInitialized = false;
	std::atomic<bool> mbShutdown { false };

	HANDLE mhPipe = nullptr;
	HANDLE mhRecvEvent = nullptr;
	HANDLE mhSendEvent = nullptr;
	HANDLE mhAttentionEvent = nullptr;

	VDRWLock mMutex;
	uint32 mRecvLevel = 0;
	uint32 mRecvReadOffset = 0;
	uint32 mSendLevel = 0;
	uint32 mSendWriteOffset = 0;
	bool mbConnected = false;
	bool mbRecvReadBlocked = false;
	bool mbRecvWriteBlocked = false;
	bool mbSendReadBlocked = false;
	bool mbExitRequested = false;
	VDStringW mError;

	static constexpr uint32 kRecvBufferSize = 256;
	static constexpr uint32 kSendBufferSize = 256;
	uint8 mReadBuffer[kRecvBufferSize] {};
	uint8 mWriteBuffer[kSendBufferSize] {};
};
}

bool PipeSerialEngine::Init(const wchar_t *path, IATAsyncDispatcher& dispatcher, vdfunction<void()> changed) {
	if (mbInitialized)
		return false;

	mbInitialized = true;
	mpAsyncDispatcher = &dispatcher;
	mpChanged = std::move(changed);
	mhRecvEvent = CreateEvent(nullptr, TRUE, FALSE, nullptr);
	mhSendEvent = CreateEvent(nullptr, TRUE, FALSE, nullptr);
	mhAttentionEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
	if (!mhRecvEvent || !mhSendEvent || !mhAttentionEvent) {
		SetError(L"Unable to allocate resources.");
		CloseHandles();
		return false;
	}

	mhPipe = CreateNamedPipe(
		path,
		PIPE_ACCESS_DUPLEX | FILE_FLAG_FIRST_PIPE_INSTANCE | FILE_FLAG_WRITE_THROUGH | FILE_FLAG_OVERLAPPED,
		PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS,
		1, 256, 256, 0, nullptr);
	if (mhPipe == INVALID_HANDLE_VALUE)
		mhPipe = nullptr;
	if (!mhPipe) {
		SetError(L"Unable to create pipe.");
		CloseHandles();
		return false;
	}

	if (!ThreadStart()) {
		SetError(L"Unable to start pipe worker.");
		CloseHandles();
		return false;
	}

	return true;
}


void PipeSerialEngine::Shutdown() {
	if (mbShutdown.exchange(true))
		return;

	if (isThreadActive()) {
		vdsyncexclusive(mMutex) { mbExitRequested = true; }
		if (mhAttentionEvent)
			VDVERIFY(SetEvent(mhAttentionEvent));
		ThreadWait();
	}

	if (mpAsyncDispatcher)
		mpAsyncDispatcher->Cancel(&mAsyncCallback);
	mpChanged = {};
	mpAsyncDispatcher = nullptr;
	CloseHandles();
	vdsyncexclusive(mMutex) {
		mbConnected = false;
		mRecvLevel = 0;
		mSendLevel = 0;
	}
}

void PipeSerialEngine::CloseHandles() {
	if (mhPipe) {
		VDVERIFY(CloseHandle(mhPipe));
		mhPipe = nullptr;
	}
	if (mhRecvEvent) {
		VDVERIFY(CloseHandle(mhRecvEvent));
		mhRecvEvent = nullptr;
	}
	if (mhSendEvent) {
		VDVERIFY(CloseHandle(mhSendEvent));
		mhSendEvent = nullptr;
	}
	if (mhAttentionEvent) {
		VDVERIFY(CloseHandle(mhAttentionEvent));
		mhAttentionEvent = nullptr;
	}
}

void PipeSerialEngine::SetError(const wchar_t *error) {
	vdsyncexclusive(mMutex) { mError = error; }
}

ATPipeSerialEngineState PipeSerialEngine::GetState() {
	ATPipeSerialEngineState state;
	vdsyncexclusive(mMutex) {
		state.mbConnected = mbConnected;
		state.mbReadable = mRecvLevel != 0;
		state.mError = mError;
	}
	return state;
}

bool PipeSerialEngine::Read(uint8& byte) {
	bool unblockRead = false;
	bool anyRead = false;
	vdsyncexclusive(mMutex) {
		if (mRecvLevel) {
			byte = mReadBuffer[mRecvReadOffset];
			if (++mRecvReadOffset >= kRecvBufferSize)
				mRecvReadOffset = 0;
			if (--mRecvLevel == kRecvBufferSize / 2 && mbRecvWriteBlocked) {
				mbRecvWriteBlocked = false;
				unblockRead = true;
			}
			anyRead = true;
		} else if (!mbRecvReadBlocked) {
			mbRecvReadBlocked = true;
		}
	}

	if (unblockRead && mhAttentionEvent)
		VDVERIFY(SetEvent(mhAttentionEvent));
	return anyRead;
}

void PipeSerialEngine::Write(uint8 byte) {
	bool unblock = false;
	vdsyncexclusive(mMutex) {
		if (mbConnected && mSendLevel < kSendBufferSize) {
			mWriteBuffer[mSendWriteOffset] = byte;
			if (++mSendWriteOffset >= kSendBufferSize)
				mSendWriteOffset = 0;
			if (mSendLevel == 0 && mbSendReadBlocked) {
				mbSendReadBlocked = false;
				unblock = true;
			}
			++mSendLevel;
		}
	}
	if (unblock && mhAttentionEvent)
		VDVERIFY(SetEvent(mhAttentionEvent));
}

void PipeSerialEngine::QueueChanged() {
	if (!mpAsyncDispatcher || mbShutdown.load())
		return;
	vdrefptr<PipeSerialEngine> keepAlive(this);
	mpAsyncDispatcher->Queue(&mAsyncCallback, [keepAlive] { keepAlive->OnDispatcherChanged(); });
}

void PipeSerialEngine::OnDispatcherChanged() {
	auto changed = mpChanged;
	if (!mbShutdown.load() && changed)
		changed();
}

VDStringW ATGetPipeSerialPath(const wchar_t *name) {
	return VDStringW(L"\\\\.\\pipe\\") + name;
}

vdrefptr<IATPipeSerialEngine> ATCreatePipeSerialEngine() {
	return vdmakerefptr(new PipeSerialEngine);
}

void PipeSerialEngine::ThreadRun() {
	OVERLAPPED recvOp {};
	OVERLAPPED sendOp {};
	HANDLE handles[3] {
		mhRecvEvent,
		mhSendEvent,
		mhAttentionEvent
	};

	bool connected = false;
	bool connectPending = false;
	bool prevConnected = false;

	bool recvPending = false;
	bool sendPending = false;
	bool recvWriteBlockedLocal = false;
	bool sendReadBlockedLocal = false;
	uint32 recvWriteOffset = 0;
	uint32 sendReadOffset = 0;

	uint32 recvBytesPending = 0;
	uint32 sendBytesPending = 0;

	for(;;) {
		vdsyncexclusive(mMutex) { if (mbExitRequested) break; }
		if (prevConnected != connected) {
			prevConnected = connected;

			// if we are switching back to disconnected, make sure the pipe is clear (though it
			// may already be disconnected)
			if (!connected) {
				(void)CancelIo(mhPipe);
				DWORD actual = 0;
				if (recvPending) (void)GetOverlappedResult(mhPipe, &recvOp, &actual, TRUE);
				if (sendPending) (void)GetOverlappedResult(mhPipe, &sendOp, &actual, TRUE);
				(void)DisconnectNamedPipe(mhPipe);

				sendPending = false;
				recvPending = false;
				recvWriteBlockedLocal = false;
				sendReadBlockedLocal = false;
			}

			vdsyncexclusive(mMutex) {
				mbConnected = connected;

				// flush data on disconnect
				if (!connected) {
					recvWriteOffset = mRecvReadOffset;
					sendReadOffset = mSendWriteOffset;
					mRecvLevel = 0;
					mSendLevel = 0;

					recvBytesPending = 0;
					sendBytesPending = 0;

					mbRecvReadBlocked = true;
					mbRecvWriteBlocked = false;
					mbSendReadBlocked = true;
				}
			}

			QueueChanged();
		}

		if (recvBytesPending) {
			bool unblock = false;

			vdsyncexclusive(mMutex) {
				if (mbRecvReadBlocked) {
					mbRecvReadBlocked = false;
					unblock = true;
				}

				mRecvLevel += recvBytesPending;
				VDASSERT(mRecvLevel <= kRecvBufferSize);
			}

			if (unblock)
				QueueChanged();

			recvWriteOffset += recvBytesPending;
			if (recvWriteOffset >= kRecvBufferSize)
				recvWriteOffset = 0;

			recvBytesPending = 0;
		}

		if (sendBytesPending) {
			vdsyncexclusive(mMutex) {
				VDASSERT(mSendLevel >= sendBytesPending);
				mSendLevel -= sendBytesPending;
			}

			sendReadOffset += sendBytesPending;
			if (sendReadOffset >= kRecvBufferSize)
				sendReadOffset = 0;

			sendBytesPending = 0;
		}

		// If we aren't connected, queue a connect call. Only do this if we don't have a send
		// or receive operation pending, as may be waiting for it to drain.
		if (!connected && !connectPending && !recvPending && !sendPending) {
			memset(&recvOp, 0, sizeof recvOp);
			recvOp.hEvent = mhRecvEvent;

			VDVERIFY(ResetEvent(mhRecvEvent));

			// Per the docs, the pipe may become connected before the call to ConnectNamedPipe(),
			// in which case it will 'fail' with ERROR_PIPE_CONNECTED. We should treat this
			// the same way as success.
			DWORD err = 0;
			if (ConnectNamedPipe(mhPipe, &recvOp))
				err = ERROR_PIPE_CONNECTED;
			else
				err = GetLastError();

			if (err == ERROR_PIPE_CONNECTED) {
				connected = true;
			} else {
				if (err != ERROR_IO_PENDING) {
					SetError(L"The named pipe could not wait for a client.");
					VDFAIL("Connect failed");
					break;
				}

				connectPending = true;
			}

			continue;
		}

		if (connected) {
			if (!recvPending && !recvWriteBlockedLocal) {
				uint32 recvLevel = 0;

				vdsyncexclusive(mMutex) {
					recvLevel = mRecvLevel;

					if (recvLevel >= kRecvBufferSize) {
						mbRecvWriteBlocked = true;
						recvWriteBlockedLocal = true;
					}
				}

				uint32 recvSize = kRecvBufferSize - std::max<uint32>(recvLevel, recvWriteOffset);

				if (recvSize) {
					DWORD avail = 0;
					if (!PeekNamedPipe(mhPipe, nullptr, 0, nullptr, &avail, nullptr)) {
						connected = false;
						continue;
					}

					if (!avail)
						avail = 1;

					if (recvSize > avail)
						recvSize = avail;

					if (recvSize) {
						memset(&recvOp, 0, sizeof recvOp);
						recvOp.hEvent = mhRecvEvent;

						VDVERIFY(ResetEvent(mhRecvEvent));

						DWORD actual = 0;
						if (ReadFile(mhPipe, &mReadBuffer[recvWriteOffset], recvSize, &actual, &recvOp)) {
							VDVERIFY(ResetEvent(mhRecvEvent));
							recvBytesPending = actual;
							continue;
						} else {
							DWORD err = GetLastError();

							if (err != ERROR_IO_PENDING) {
								connected = false;
								continue;
							}

							recvPending = true;
						}
					}
				}
			}

			if (!sendPending && !sendReadBlockedLocal) {
				uint32 sendLevel = 0;

				vdsyncexclusive(mMutex) {
					sendLevel = mSendLevel;

					if (sendLevel == 0) {
						sendReadBlockedLocal = true;
						mbSendReadBlocked = true;
					}
				}

				const uint32 sendSize = std::min<uint32>(sendLevel, kSendBufferSize - sendReadOffset);

				if (sendSize) {
					memset(&sendOp, 0, sizeof sendOp);
					sendOp.hEvent = mhSendEvent;

					VDVERIFY(ResetEvent(mhSendEvent));

					DWORD actual = 0;
					if (WriteFile(mhPipe, &mWriteBuffer[sendReadOffset], sendSize, &actual, &sendOp)) {
						VDVERIFY(ResetEvent(mhSendEvent));

						sendBytesPending = actual;
						continue;
					} else {
						DWORD err = GetLastError();

						if (err != ERROR_IO_PENDING) {
							connected = false;
							continue;
						}

						sendPending = true;
					}
				}
			}
		}

		const DWORD waitResult = WaitForMultipleObjects(3, handles, FALSE, INFINITE);

		if (waitResult == WAIT_OBJECT_0) {
			// read event
			DWORD actual = 0;

			const BOOL completed = GetOverlappedResult(mhPipe, &recvOp, &actual, TRUE);
			VDVERIFY(ResetEvent(mhRecvEvent));
			if (!completed) {
				connected = false;
				connectPending = false;
				recvPending = false;
				continue;
			}

			if (connectPending) {
				connectPending = false;
				connected = true;
			} else {
				recvBytesPending = actual;
				recvPending = false;
			}
		} else if (waitResult == WAIT_OBJECT_0 + 1) {
			// write event
			DWORD actual = 0;

			const BOOL completed = GetOverlappedResult(mhPipe, &sendOp, &actual, TRUE);
			VDVERIFY(ResetEvent(mhSendEvent));
			if (!completed) {
				connected = false;
				sendPending = false;
				continue;
			}

			VDASSERT(!sendBytesPending);
			sendBytesPending = actual;
			sendPending = false;
		} else if (waitResult == WAIT_OBJECT_0 + 2) {
			// attention event
			vdsyncexclusive(mMutex) {
				if (mbExitRequested)
					break;

				recvWriteBlockedLocal = mbRecvWriteBlocked;
				sendReadBlockedLocal = mbSendReadBlocked;
			}
		} else {
			SetError(L"The named pipe worker could not wait for I/O.");
			VDFAIL("Wait failed");
			break;
		}
	}

	CancelIo(mhPipe);

	if (recvPending || connectPending) {
		DWORD actual = 0;

		(void)GetOverlappedResult(mhPipe, &recvOp, &actual, TRUE);
	}

	if (sendPending) {
		DWORD actual = 0;

		(void)GetOverlappedResult(mhPipe, &sendOp, &actual, TRUE);
	}
	vdsyncexclusive(mMutex) {
		mbConnected = false;
		mRecvLevel = mSendLevel = 0;
	}
	QueueChanged();
}
