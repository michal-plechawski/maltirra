#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <thread>

#include <fcntl.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <vd2/system/strutil.h>
#include <pipeserial.h>
#include "pipeserialportablepeer.h"

namespace PipeSerialPortable {
	namespace {
		using Clock = std::chrono::steady_clock;

		bool WaitFD(int fd, short events, Clock::time_point deadline) {
			for (;;) {
				const auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - Clock::now()).count();
				if (remaining <= 0) return false;
				pollfd pfd { fd, events, 0 };
				const int result = poll(&pfd, 1, (int)std::min<int64_t>(remaining, 100));
				if (result > 0) return (pfd.revents & (events | POLLERR | POLLHUP | POLLNVAL)) != 0;
				if (result < 0 && errno != EINTR) return false;
			}
		}
	}

	Peer::~Peer() { Close(); }

	bool Peer::Connect(const wchar_t *name, uint32_t timeoutMs) {
		Close();
		const VDStringA path8 = VDTextWToU8(ATGetPipeSerialPath(name).c_str(), -1);
		if (path8.empty() || path8.size() >= sizeof(sockaddr_un::sun_path)) return false;
		const auto deadline = Clock::now() + std::chrono::milliseconds(timeoutMs);
		do {
			const int fd = socket(AF_UNIX, SOCK_STREAM, 0);
			if (fd < 0) return false;
			const int noSignal = 1;
			if (setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &noSignal, sizeof noSignal) < 0) { close(fd); return false; }
			const int flags = fcntl(fd, F_GETFL, 0);
			if (flags < 0 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) { close(fd); return false; }
			sockaddr_un address {};
			address.sun_family = AF_UNIX;
			memcpy(address.sun_path, path8.c_str(), path8.size() + 1);
			int result = connect(fd, (sockaddr *)&address, sizeof address);
			if (!result) { mHandle = fd; return true; }
			if (errno == EINPROGRESS && WaitFD(fd, POLLOUT, deadline)) {
				int error = 0;
				socklen_t errorSize = sizeof error;
				if (!getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &errorSize) && !error) { mHandle = fd; return true; }
			}
			const int error = errno;
			close(fd);
			if (error != ENOENT && error != ECONNREFUSED && error != EINPROGRESS) return false;
			std::this_thread::sleep_for(std::chrono::milliseconds(2));
		} while (Clock::now() < deadline);
		return false;
	}

	bool Peer::Send(const uint8_t *data, size_t size, uint32_t timeoutMs) {
		if (mHandle < 0) return false;
		const int fd = (int)mHandle;
		const auto deadline = Clock::now() + std::chrono::milliseconds(timeoutMs);
		size_t offset = 0;
		while (offset < size) {
			if (!WaitFD(fd, POLLOUT, deadline)) return false;
			const ssize_t actual = send(fd, data + offset, size - offset, 0);
			if (actual > 0) offset += (size_t)actual;
			else if (actual < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) return false;
		}
		return true;
	}

	bool Peer::Receive(uint8_t *data, size_t size, uint32_t timeoutMs) {
		if (mHandle < 0) return false;
		const int fd = (int)mHandle;
		const auto deadline = Clock::now() + std::chrono::milliseconds(timeoutMs);
		size_t offset = 0;
		while (offset < size) {
			if (!WaitFD(fd, POLLIN, deadline)) return false;
			const ssize_t actual = recv(fd, data + offset, size - offset, 0);
			if (actual > 0) offset += (size_t)actual;
			else if (actual < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) return false;
			else if (!actual) return false;
		}
		return true;
	}

	bool Peer::WaitDisconnected(uint32_t timeoutMs) {
		if (mHandle < 0) return true;
		const int fd = (int)mHandle;
		const auto deadline = Clock::now() + std::chrono::milliseconds(timeoutMs);
		if (!WaitFD(fd, POLLIN, deadline)) return false;
		uint8_t byte;
		return recv(fd, &byte, 1, MSG_PEEK) == 0;
	}

	void Peer::Close() {
		if (mHandle >= 0) {
			close((int)mHandle);
			mHandle = -1;
		}
	}
}
