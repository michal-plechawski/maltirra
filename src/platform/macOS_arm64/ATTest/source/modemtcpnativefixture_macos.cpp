// Raw native TCP peer for the portable urgent-data modem test.
#include "modemtcpnativefixture.h"
#include <cerrno>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

namespace {
	struct Socket {
		int fd;
		~Socket() { if (fd >= 0) ::close(fd); }
	};
}

bool ATTestModemTCPSendUrgentPeer(const vdfunction<bool(uint16)>& connect) {
	Socket listener { ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP) };
	if (listener.fd < 0 || ::fcntl(listener.fd, F_SETFL, O_NONBLOCK))
		return false;
	sockaddr_in address {};
	address.sin_len = sizeof address;
	address.sin_family = AF_INET;
	address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	if (::bind(listener.fd, (sockaddr *)&address, sizeof address) || ::listen(listener.fd, 1))
		return false;
	socklen_t size = sizeof address;
	if (::getsockname(listener.fd, (sockaddr *)&address, &size) || !connect(ntohs(address.sin_port)))
		return false;
	pollfd ready { listener.fd, POLLIN, 0 };
	int n;
	do { n = ::poll(&ready, 1, 3000); } while (n < 0 && errno == EINTR);
	if (n <= 0)
		return false;
	Socket peer { ::accept(listener.fd, nullptr, nullptr) };
	if (peer.fd < 0)
		return false;
	const int yes = 1;
	::setsockopt(peer.fd, SOL_SOCKET, SO_NOSIGPIPE, &yes, sizeof yes);
	const uint8 prefix[] = { 'A', 0xFF };
	const uint8 urgent = 0xF2;
	const uint8 suffix = 'B';
	return ::send(peer.fd, prefix, sizeof prefix, 0) == sizeof prefix
		&& ::send(peer.fd, &urgent, 1, MSG_OOB) == 1
		&& ::send(peer.fd, &suffix, 1, 0) == 1;
}
