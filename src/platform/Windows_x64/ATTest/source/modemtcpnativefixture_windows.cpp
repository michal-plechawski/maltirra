#include <winsock2.h>
#include <windows.h>

#include <vd2/system/function.h>
#include "modemtcpnativefixture.h"

namespace {

class WinsockScope {
public:
	WinsockScope() {
		WSADATA data{};
		mbInitialized = WSAStartup(MAKEWORD(2, 2), &data) == 0;
	}
	~WinsockScope() {
		if (mbInitialized)
			WSACleanup();
	}
	bool IsInitialized() const { return mbInitialized; }
private:
	bool mbInitialized = false;
};

class SocketHandle {
public:
	SocketHandle() = default;
	explicit SocketHandle(SOCKET s) : mSocket(s) {}
	~SocketHandle() { Reset(); }
	SocketHandle(const SocketHandle&) = delete;
	SocketHandle& operator=(const SocketHandle&) = delete;
	SOCKET Get() const { return mSocket; }
	void Reset(SOCKET s = INVALID_SOCKET) {
		if (mSocket != INVALID_SOCKET)
			closesocket(mSocket);
		mSocket = s;
	}
private:
	SOCKET mSocket = INVALID_SOCKET;
};

bool SendAll(SOCKET socket, const char *data, int length) {
	while (length) {
		int n = send(socket, data, length, 0);
		if (n == SOCKET_ERROR || !n)
			return false;
		data += n;
		length -= n;
	}
	return true;
}

}

bool ATTestModemTCPSendUrgentPeer(const vdfunction<bool(uint16)>& connect) {
	WinsockScope winsock;
	if (!winsock.IsInitialized())
		return false;

	SocketHandle listener(socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
	if (listener.Get() == INVALID_SOCKET)
		return false;

	sockaddr_in local{};
	local.sin_family = AF_INET;
	local.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	local.sin_port = 0;
	if (bind(listener.Get(), (sockaddr *)&local, sizeof local) || listen(listener.Get(), 1))
		return false;

	int localLength = sizeof local;
	if (getsockname(listener.Get(), (sockaddr *)&local, &localLength))
		return false;

	if (!connect(ntohs(local.sin_port)))
		return false;

	fd_set readSet;
	FD_ZERO(&readSet);
	FD_SET(listener.Get(), &readSet);
	timeval timeout{};
	timeout.tv_sec = 3;
	int ready = select(0, &readSet, nullptr, nullptr, &timeout);
	if (ready != 1)
		return false;

	SocketHandle peer(accept(listener.Get(), nullptr, nullptr));
	if (peer.Get() == INVALID_SOCKET)
		return false;

	const char initial[] = { 'A', (char)0xff };
	const char urgent = (char)0xf2;
	const char finalByte = 'B';
	if (!SendAll(peer.Get(), initial, sizeof initial))
		return false;
	if (send(peer.Get(), &urgent, 1, MSG_OOB) != 1)
		return false;
	if (!SendAll(peer.Get(), &finalByte, 1))
		return false;

	peer.Reset();
	listener.Reset();
	return true;
}
