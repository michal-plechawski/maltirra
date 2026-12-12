// Native macOS transport for the shared TCP/Telnet modem worker.

#include "modemtcptransport.h"
#include <cerrno>
#include <cstdlib>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

namespace {
	class Transport final : public IATModemTCPTransport {
	public:
		~Transport() override {
			Close();
			for (int fd : mWake)
				if (fd >= 0) ::close(fd);
		}

		bool Initialize() {
			if (::pipe(mWake))
				return false;
			return Nonblocking(mWake[0]) && Nonblocking(mWake[1]);
		}

		bool Start(const char *address, const char *service, uint32 port, bool ipv6,
			const std::atomic<bool>& exit, ATModemPhase& phase, ATModemEvent& error) override {
			Close();
			if (!*address)
				return Listen(port, ipv6, exit, phase, error);

			addrinfo hints {};
			hints.ai_family = AF_UNSPEC;
			hints.ai_socktype = SOCK_STREAM;
			addrinfo *raw = nullptr;
			if (::getaddrinfo(address, service, &hints, &raw)) {
				phase = kATModemPhase_NameLookup;
				error = kATModemEvent_NameLookupFailed;
				return false;
			}
			std::unique_ptr<addrinfo, decltype(&freeaddrinfo)> addresses(raw, freeaddrinfo);
			phase = kATModemPhase_Connecting;
			error = kATModemEvent_ConnectFailed;
			for (auto *p = raw; p && !exit; p = p->ai_next) {
				if (p->ai_socktype != SOCK_STREAM || (p->ai_family != AF_INET && p->ai_family != AF_INET6))
					continue;
				mSocket = ::socket(p->ai_family, p->ai_socktype, p->ai_protocol);
				if (mSocket < 0)
					continue;
				if (!Configure(mSocket)) {
					CloseSocket(mSocket);
					continue;
				}
				if (!::connect(mSocket, p->ai_addr, p->ai_addrlen))
					return !exit;
				if (errno == EINPROGRESS || errno == EWOULDBLOCK) {
					while (!exit) {
						pollfd fds[] = { { mWake[0], POLLIN, 0 }, { mSocket, POLLOUT, 0 } };
						if (!Poll(fds, 2))
							return false;
						if (exit)
							return false;
						if (fds[1].revents) {
							int socketError = 0;
							socklen_t length = sizeof socketError;
							if (::getsockopt(mSocket, SOL_SOCKET, SO_ERROR, &socketError, &length))
								return false;
							if (!socketError)
								return true;
							break;
						}
					}
					if (exit)
						return false;
				}
				CloseSocket(mSocket);
			}
			return false;
		}

		bool GetPeerAddress(VDStringA& address, uint32& port) override {
			address.clear();
			port = 0;
			sockaddr_storage peer {};
			socklen_t size = sizeof peer;
			char host[NI_MAXHOST] {}, service[NI_MAXSERV] {};
			if (::getpeername(mSocket, (sockaddr *)&peer, &size)
				|| ::getnameinfo((sockaddr *)&peer, size, host, sizeof host, service, sizeof service,
					NI_NUMERICHOST | NI_NUMERICSERV))
				return false;
			address = host;
			port = (uint32)std::strtoul(service, nullptr, 10);
			return true;
		}

		bool Wait(bool read, bool write, ATModemTCPTransportEvents& events) override {
			events = {};
			// With a full modem read buffer, wait only for its owner to drain it.
			// POLLHUP is level-triggered, so polling a hung-up socket here would spin.
			pollfd fds[] = { { mWake[0], POLLIN, 0 },
				{ read || write ? mSocket : -1, (short)((read ? POLLIN : 0) | (write ? POLLOUT : 0)), 0 } };
			if (!Poll(fds, 2))
				return false;
			if (fds[1].revents & (POLLERR | POLLNVAL)) {
				int error = 0;
				socklen_t length = sizeof error;
				if (::getsockopt(mSocket, SOL_SOCKET, SO_ERROR, &error, &length))
					error = errno;
				SetError(error);
				return false;
			}
			events.mbReadable = (fds[1].revents & POLLIN) != 0;
			events.mbWritable = (fds[1].revents & POLLOUT) != 0;
			events.mbClosing = (fds[1].revents & POLLHUP) != 0;
			return true;
		}

		sint32 Recv(void *data, uint32 length) override {
			ssize_t n;
			do { n = ::recv(mSocket, data, length, 0); } while (n < 0 && errno == EINTR);
			return Result(n);
		}

		sint32 Send(const void *data, uint32 length) override {
			ssize_t n;
			do { n = ::send(mSocket, data, length, 0); } while (n < 0 && errno == EINTR);
			return Result(n);
		}

		ATModemEvent GetLastError() const override { return mError; }

		void Wake() override {
			const uint8 value = 1;
			ssize_t n;
			do { n = ::write(mWake[1], &value, 1); } while (n < 0 && errno == EINTR);
			// EAGAIN means the pipe already contains a wakeup.
		}

		void Close() override {
			if (mSocket >= 0)
				::shutdown(mSocket, SHUT_RDWR);
			CloseSocket(mSocket);
			for (int& fd : mListeners)
				CloseSocket(fd);
		}

	private:
		static void CloseSocket(int& fd) {
			if (fd >= 0) {
				::close(fd);
				fd = -1;
			}
		}

		static bool Nonblocking(int fd) {
			const int flags = ::fcntl(fd, F_GETFL);
			return flags >= 0 && ::fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0
				&& ::fcntl(fd, F_SETFD, FD_CLOEXEC) == 0;
		}

		static bool Configure(int fd) {
			if (!Nonblocking(fd))
				return false;
			const int yes = 1;
			::setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &yes, sizeof yes);
			::setsockopt(fd, SOL_SOCKET, SO_OOBINLINE, &yes, sizeof yes);
			::setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &yes, sizeof yes);
			return true;
		}

		void SetError(int error) {
			mError = error == ECONNRESET || error == ECONNABORTED || error == EPIPE
				? kATModemEvent_ConnectionDropped : kATModemEvent_GenericError;
		}

		sint32 Result(ssize_t n) {
			if (n >= 0)
				return (sint32)n;
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				return -1;
			SetError(errno);
			return -2;
		}

		bool Poll(pollfd *fds, nfds_t count) {
			int n;
			do { n = ::poll(fds, count, -1); } while (n < 0 && errno == EINTR);
			if (n < 0 || (fds[0].revents & (POLLERR | POLLHUP | POLLNVAL))) {
				SetError(n < 0 ? errno : EIO);
				return false;
			}
			if (fds[0].revents & POLLIN) {
				uint8 buffer[256];
				while (::read(mWake[0], buffer, sizeof buffer) > 0) {}
			}
			return true;
		}

		bool Listen(uint32 port, bool ipv6, const std::atomic<bool>& exit,
			ATModemPhase& phase, ATModemEvent& error) {
			phase = kATModemPhase_Init;
			error = kATModemEvent_AllocFail;
			mListeners[0] = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
			if (mListeners[0] < 0)
				return false;
			phase = kATModemPhase_Listen;
			error = kATModemEvent_GenericError;
			const int yes = 1;
			sockaddr_in address {};
			address.sin_len = sizeof address;
			address.sin_family = AF_INET;
			address.sin_port = htons((uint16)port);
			address.sin_addr.s_addr = htonl(INADDR_ANY);
			if (!Nonblocking(mListeners[0]) || ::bind(mListeners[0], (sockaddr *)&address, sizeof address))
				return false;
			// Match the Windows listener's exclusive initial bind. Enabling reuse
			// before bind on BSD can overlap an existing interface-specific listener.
			::setsockopt(mListeners[0], SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
			if (::listen(mListeners[0], 1)) {
				error = errno == EADDRINUSE ? kATModemEvent_LineInUse
					: errno == ENETDOWN ? kATModemEvent_NoDialTone : kATModemEvent_GenericError;
				return false;
			}
			if (ipv6) {
				mListeners[1] = ::socket(AF_INET6, SOCK_STREAM, IPPROTO_TCP);
				if (mListeners[1] >= 0) {
					::setsockopt(mListeners[1], IPPROTO_IPV6, IPV6_V6ONLY, &yes, sizeof yes);
					sockaddr_in6 address6 {};
					address6.sin6_len = sizeof address6;
					address6.sin6_family = AF_INET6;
					address6.sin6_port = address.sin_port;
					if (!port) {
						socklen_t size = sizeof address;
						if (!::getsockname(mListeners[0], (sockaddr *)&address, &size))
							address6.sin6_port = address.sin_port;
					}
					if (!Nonblocking(mListeners[1]) || ::bind(mListeners[1], (sockaddr *)&address6, sizeof address6))
						CloseSocket(mListeners[1]);
					else {
						::setsockopt(mListeners[1], SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
						if (::listen(mListeners[1], 1))
							CloseSocket(mListeners[1]);
					}
				}
			}
			phase = kATModemPhase_Accept;
			error = kATModemEvent_GenericError;
			while (!exit) {
				for (int fd : mListeners) {
					if (fd < 0)
						continue;
					mSocket = ::accept(fd, nullptr, nullptr);
					if (mSocket >= 0) {
						for (int& listener : mListeners)
							CloseSocket(listener);
						return Configure(mSocket) && !exit;
					}
					if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)
						return false;
				}
				pollfd fds[] = { { mWake[0], POLLIN, 0 }, { mListeners[0], POLLIN, 0 }, { mListeners[1], POLLIN, 0 } };
				if (!Poll(fds, 3))
					return false;
			}
			return false;
		}

		int mSocket = -1;
		int mListeners[2] { -1, -1 };
		int mWake[2] { -1, -1 };
		ATModemEvent mError = kATModemEvent_GenericError;
	};
}

std::unique_ptr<IATModemTCPTransport> ATCreateModemTCPTransport() {
	auto transport = std::make_unique<Transport>();
	if (!transport->Initialize())
		return nullptr;
	return transport;
}
