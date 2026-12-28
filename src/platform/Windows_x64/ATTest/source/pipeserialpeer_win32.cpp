#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <chrono>
#include <thread>

#include <pipeserial.h>
#include "pipeserialportablepeer.h"

namespace PipeSerialPortable {
	namespace {
		using Clock = std::chrono::steady_clock;

		DWORD RemainingMilliseconds(Clock::time_point deadline) {
			const auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - Clock::now()).count();
			if (remaining <= 0) return 0;
			return (DWORD)std::min<int64_t>(remaining, MAXDWORD);
		}

		bool WaitPending(HANDLE pipe, OVERLAPPED& operation, Clock::time_point deadline, DWORD& actual) {
			const DWORD remaining = RemainingMilliseconds(deadline);
			if (remaining) {
				const DWORD waitResult = WaitForSingleObject(operation.hEvent, remaining);
				if (waitResult == WAIT_OBJECT_0)
					return GetOverlappedResult(pipe, &operation, &actual, FALSE) != FALSE;
			}

			// Cancellation is asynchronous: drain completion while the caller's
			// buffer and stack OVERLAPPED are still alive.
			CancelIoEx(pipe, &operation);
			DWORD canceledBytes = 0;
			GetOverlappedResult(pipe, &operation, &canceledBytes, TRUE);
			return false;
		}

		bool Transfer(HANDLE pipe, bool write, uint8_t *buffer, DWORD size, Clock::time_point deadline, DWORD& actual) {
			HANDLE event = CreateEventW(nullptr, TRUE, FALSE, nullptr);
			if (!event) return false;
			OVERLAPPED operation {};
			operation.hEvent = event;
			const BOOL immediate = write
				? WriteFile(pipe, buffer, size, &actual, &operation)
				: ReadFile(pipe, buffer, size, &actual, &operation);
			bool success = immediate != FALSE;
			if (!success && GetLastError() == ERROR_IO_PENDING)
				success = WaitPending(pipe, operation, deadline, actual);
			CloseHandle(event);
			return success && actual != 0;
		}
	}

	Peer::~Peer() { Close(); }

	bool Peer::Connect(const wchar_t *name, uint32_t timeoutMs) {
		Close();
		const VDStringW path = ATGetPipeSerialPath(name);
		const auto deadline = Clock::now() + std::chrono::milliseconds(timeoutMs);
		do {
			HANDLE pipe = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr,
				OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr);
			if (pipe != INVALID_HANDLE_VALUE) {
				mHandle = reinterpret_cast<intptr_t>(pipe);
				return true;
			}
			const DWORD error = GetLastError();
			if (error != ERROR_PIPE_BUSY && error != ERROR_FILE_NOT_FOUND && error != ERROR_PIPE_NOT_CONNECTED)
				return false;
			const DWORD remaining = RemainingMilliseconds(deadline);
			if (!remaining) break;
			WaitNamedPipeW(path.c_str(), std::min<DWORD>(remaining, 20));
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		} while (Clock::now() < deadline);
		return false;
	}

	bool Peer::Send(const uint8_t *data, size_t size, uint32_t timeoutMs) {
		if (mHandle == -1) return false;
		HANDLE pipe = reinterpret_cast<HANDLE>(mHandle);
		const auto deadline = Clock::now() + std::chrono::milliseconds(timeoutMs);
		size_t offset = 0;
		while (offset < size) {
			const DWORD request = (DWORD)std::min<size_t>(size - offset, 128);
			DWORD written = 0;
			if (!Transfer(pipe, true, const_cast<uint8_t *>(data + offset), request, deadline, written))
				return false;
			offset += written;
		}
		return true;
	}

	bool Peer::Receive(uint8_t *data, size_t size, uint32_t timeoutMs) {
		if (mHandle == -1) return false;
		HANDLE pipe = reinterpret_cast<HANDLE>(mHandle);
		const auto deadline = Clock::now() + std::chrono::milliseconds(timeoutMs);
		size_t offset = 0;
		while (offset < size) {
			const DWORD request = (DWORD)std::min<size_t>(size - offset, MAXDWORD);
			DWORD actual = 0;
			if (!Transfer(pipe, false, data + offset, request, deadline, actual))
				return false;
			offset += actual;
		}
		return true;
	}

	bool Peer::WaitDisconnected(uint32_t timeoutMs) {
		if (mHandle == -1) return true;
		HANDLE pipe = reinterpret_cast<HANDLE>(mHandle);
		const auto deadline = Clock::now() + std::chrono::milliseconds(timeoutMs);
		for (;;) {
			DWORD available = 0;
			if (!PeekNamedPipe(pipe, nullptr, 0, nullptr, &available, nullptr)) return true;
			if (Clock::now() >= deadline) return false;
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
	}

	void Peer::Close() {
		if (mHandle != -1) {
			CloseHandle(reinterpret_cast<HANDLE>(mHandle));
			mHandle = -1;
		}
	}
}
