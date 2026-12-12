#include <winsock2.h>
#include <windows.h>
#include <ws2tcpip.h>

#include <atomic>
#include <memory>
#include <new>
#include <string>
#include <cstdlib>

#include <vd2/system/VDString.h>
#include "modemtcptransport.h"

#ifdef _MSC_VER
#pragma comment(lib, "ws2_32.lib")
#endif

namespace {

class ATModemTCPTransportWindows final : public IATModemTCPTransport {
public:
	ATModemTCPTransportWindows() {
		WSADATA data{};
		if (WSAStartup(MAKEWORD(2, 2), &data))
			return;
		mbWinsock = true;
		mWakeEvent = WSACreateEvent();
		if (mWakeEvent == WSA_INVALID_EVENT) {
			WSACleanup();
			mbWinsock = false;
		}
	}

	~ATModemTCPTransportWindows() override {
		Close();
		if (mWakeEvent != WSA_INVALID_EVENT)
			WSACloseEvent(mWakeEvent);
		if (mbWinsock)
			WSACleanup();
	}

	bool IsValid() const { return mbWinsock && mWakeEvent != WSA_INVALID_EVENT; }

	bool Start(const char *address, const char *service, uint32 port, bool ipv6,
		const std::atomic<bool>& exit, ATModemPhase& phase, ATModemEvent& error) override {
		phase = kATModemPhase_Init;
		error = kATModemEvent_AllocFail;
		if (!IsValid())
			return false;

		if (!address || !*address) {
			SOCKET v4 = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
			if (v4 == INVALID_SOCKET)
				return false;
			sockaddr_in sa{};
			sa.sin_family = AF_INET;
			sa.sin_port = htons((u_short)port);
			sa.sin_addr.s_addr = htonl(INADDR_ANY);
			if (bind(v4, (sockaddr *)&sa, sizeof sa)) {
				closesocket(v4);
				phase = kATModemPhase_Listen;
				error = kATModemEvent_GenericError;
				return false;
			}
			BOOL reuse = TRUE;
			setsockopt(v4, SOL_SOCKET, SO_REUSEADDR, (const char *)&reuse, sizeof reuse);
			if (listen(v4, 1)) {
				int e = WSAGetLastError();
				closesocket(v4);
				phase = kATModemPhase_Listen;
				error = e == WSAEADDRINUSE ? kATModemEvent_LineInUse : e == WSAENETDOWN ? kATModemEvent_NoDialTone : kATModemEvent_GenericError;
				return false;
			}
			WSAEVENT ev4 = WSACreateEvent();
			if (ev4 == WSA_INVALID_EVENT || WSAEventSelect(v4, ev4, FD_ACCEPT)) {
				if (ev4 != WSA_INVALID_EVENT) WSACloseEvent(ev4);
				closesocket(v4);
				phase = kATModemPhase_Accept;
				error = kATModemEvent_GenericError;
				return false;
			}

			SOCKET v6 = INVALID_SOCKET;
			WSAEVENT ev6 = WSA_INVALID_EVENT;
			if (ipv6) {
				v6 = socket(AF_INET6, SOCK_STREAM, IPPROTO_TCP);
				if (v6 != INVALID_SOCKET) {
					sockaddr_in6 sa6{};
					sa6.sin6_family = AF_INET6;
					sa6.sin6_port = htons((u_short)port);
					if (bind(v6, (sockaddr *)&sa6, sizeof sa6) || listen(v6, 1)) {
						closesocket(v6); v6 = INVALID_SOCKET;
					} else {
						setsockopt(v6, SOL_SOCKET, SO_REUSEADDR, (const char *)&reuse, sizeof reuse);
						ev6 = WSACreateEvent();
						if (ev6 == WSA_INVALID_EVENT || WSAEventSelect(v6, ev6, FD_ACCEPT)) {
							if (ev6 != WSA_INVALID_EVENT) WSACloseEvent(ev6);
							closesocket(v6); v6 = INVALID_SOCKET; ev6 = WSA_INVALID_EVENT;
						}
					}
				}
			}

			phase = kATModemPhase_Accept;
			for (;;) {
				if (exit.load(std::memory_order_acquire)) {
					closesocket(v4); if (v6 != INVALID_SOCKET) closesocket(v6);
					WSACloseEvent(ev4); if (ev6 != WSA_INVALID_EVENT) WSACloseEvent(ev6);
					return false;
				}
				HANDLE handles[3] = { mWakeEvent, ev4, ev6 };
				DWORD n = v6 == INVALID_SOCKET ? 2 : 3;
				DWORD wr = WSAWaitForMultipleEvents(n, handles, FALSE, WSA_INFINITE, FALSE);
				if (wr == WSA_WAIT_EVENT_0) {
					WSAResetEvent(mWakeEvent);
					continue;
				}
				if (wr != WSA_WAIT_EVENT_0 + 1 && (n == 2 || wr != WSA_WAIT_EVENT_0 + 2)) {
					closesocket(v4); if (v6 != INVALID_SOCKET) closesocket(v6);
					WSACloseEvent(ev4); if (ev6 != WSA_INVALID_EVENT) WSACloseEvent(ev6);
					error = kATModemEvent_GenericError;
					return false;
				}
				bool from6 = wr == WSA_WAIT_EVENT_0 + 2;
				SOCKET listener = from6 ? v6 : v4;
				WSAEVENT event = from6 ? ev6 : ev4;
				WSANETWORKEVENTS ne{};
				if (WSAEnumNetworkEvents(listener, event, &ne))
					continue;
				if (!(ne.lNetworkEvents & FD_ACCEPT))
					continue;
				sockaddr_storage peer{};
				int peerLen = sizeof peer;
				SOCKET accepted = accept(listener, (sockaddr *)&peer, &peerLen);
				if (accepted == INVALID_SOCKET) {
					if (WSAGetLastError() == WSAEWOULDBLOCK) continue;
					closesocket(v4); if (v6 != INVALID_SOCKET) closesocket(v6);
					WSACloseEvent(ev4); if (ev6 != WSA_INVALID_EVENT) WSACloseEvent(ev6);
					error = kATModemEvent_GenericError;
					return false;
				}
				closesocket(v4); if (v6 != INVALID_SOCKET) closesocket(v6);
				WSACloseEvent(ev4); if (ev6 != WSA_INVALID_EVENT) WSACloseEvent(ev6);
				mSocket = accepted;
				if (!SetSocketOptions()) {
					Close();
					phase = kATModemPhase_Accept;
					error = kATModemEvent_GenericError;
					return false;
				}
				char host[NI_MAXHOST]{};
				char serv[NI_MAXSERV]{};
				if (!getnameinfo((sockaddr *)&peer, peerLen, host, sizeof host, serv, sizeof serv, NI_NUMERICHOST | NI_NUMERICSERV)) {
					mPeerAddress = host;
					mPeerPort = (uint32)std::strtoul(serv, nullptr, 10);
					mbPeerValid = true;
				}
				phase = kATModemPhase_Connected;
				error = kATModemEvent_Connected;
				return true;
			}
		}

		phase = kATModemPhase_NameLookup;
		addrinfo hint{};
		hint.ai_family = AF_UNSPEC;
		hint.ai_socktype = SOCK_STREAM;
		addrinfo *results = nullptr;
		if (getaddrinfo(address, service, &hint, &results)) {
			error = kATModemEvent_NameLookupFailed;
			return false;
		}
		phase = kATModemPhase_Connecting;
		bool connected = false;
		for (addrinfo *p = results; p && !connected; p = p->ai_next) {
			if (exit.load(std::memory_order_acquire)) break;
			if (p->ai_socktype != SOCK_STREAM || (p->ai_family != AF_INET && p->ai_family != AF_INET6)) continue;
			SOCKET s = WSASocket(p->ai_family, p->ai_socktype, p->ai_protocol, nullptr, 0, WSA_FLAG_OVERLAPPED);
			if (s == INVALID_SOCKET) continue;
			mNetworkEvent = WSACreateEvent();
			if (mNetworkEvent == WSA_INVALID_EVENT) { closesocket(s); break; }
			BOOL yes = TRUE;
			setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char *)&yes, sizeof yes);
			if (WSAEventSelect(s, mNetworkEvent, FD_CONNECT | FD_READ | FD_WRITE | FD_CLOSE)) {
				WSACloseEvent(mNetworkEvent); mNetworkEvent = WSA_INVALID_EVENT; closesocket(s); continue;
			}
			int cr = connect(s, p->ai_addr, (int)p->ai_addrlen);
			if (cr && WSAGetLastError() != WSAEWOULDBLOCK) {
				WSACloseEvent(mNetworkEvent); mNetworkEvent = WSA_INVALID_EVENT; closesocket(s); continue;
			}
			mSocket = s;
			if (!cr) { connected = true; break; }
			HANDLE hs[2] = { mWakeEvent, mNetworkEvent };
			for (;;) {
				if (exit.load(std::memory_order_acquire)) break;
				DWORD wr = WSAWaitForMultipleEvents(2, hs, FALSE, WSA_INFINITE, FALSE);
				if (wr == WSA_WAIT_EVENT_0) { WSAResetEvent(mWakeEvent); continue; }
				if (wr != WSA_WAIT_EVENT_0 + 1) break;
				WSANETWORKEVENTS ne{};
				if (WSAEnumNetworkEvents(s, mNetworkEvent, &ne)) break;
				if (ne.lNetworkEvents & FD_CONNECT) {
					connected = ne.iErrorCode[FD_CONNECT_BIT] == 0;
					break;
				}
			}
			if (!connected) { closesocket(mSocket); mSocket = INVALID_SOCKET; WSACloseEvent(mNetworkEvent); mNetworkEvent = WSA_INVALID_EVENT; }
		}
		freeaddrinfo(results);
		if (!connected) {
			if (mSocket != INVALID_SOCKET) { closesocket(mSocket); mSocket = INVALID_SOCKET; }
			error = kATModemEvent_ConnectFailed;
			return false;
		}
		if (!SetSocketOptions()) {
			Close();
			error = kATModemEvent_ConnectFailed;
			return false;
		}
		phase = kATModemPhase_Connected;
		error = kATModemEvent_Connected;
		return true;
	}

	bool GetPeerAddress(VDStringA& address, uint32& port) override {
		if (!mbPeerValid) return false;
		address = mPeerAddress;
		port = mPeerPort;
		return true;
	}

	bool Wait(bool, bool, ATModemTCPTransportEvents& events) override {
		events = {};
		if (mSocket == INVALID_SOCKET || mNetworkEvent == WSA_INVALID_EVENT) return false;
		HANDLE hs[2] = { mWakeEvent, mNetworkEvent };
		for (;;) {
			DWORD wr = WSAWaitForMultipleEvents(2, hs, FALSE, WSA_INFINITE, FALSE);
			if (wr == WSA_WAIT_EVENT_0) { WSAResetEvent(mWakeEvent); return true; }
			if (wr != WSA_WAIT_EVENT_0 + 1) return false;
			WSANETWORKEVENTS ne{};
			if (WSAEnumNetworkEvents(mSocket, mNetworkEvent, &ne)) return false;
			events.mbReadable = !!(ne.lNetworkEvents & FD_READ);
			events.mbWritable = !!(ne.lNetworkEvents & FD_WRITE);
			events.mbClosing = !!(ne.lNetworkEvents & FD_CLOSE);
			if (events.mbReadable || events.mbWritable || events.mbClosing) return true;
		}
	}

	sint32 Recv(void *data, uint32 length) override {
		int n = recv(mSocket, (char *)data, (int)length, 0);
		if (n >= 0) return n;
		return WSAGetLastError() == WSAEWOULDBLOCK ? -1 : -2;
	}
	sint32 Send(const void *data, uint32 length) override {
		int n = send(mSocket, (const char *)data, (int)length, 0);
		if (n >= 0) return n;
		return WSAGetLastError() == WSAEWOULDBLOCK ? -1 : -2;
	}
	ATModemEvent GetLastError() const override {
		int e = WSAGetLastError();
		return e == WSAECONNRESET || e == WSAECONNABORTED || e == WSAESHUTDOWN || e == WSAENETRESET
			? kATModemEvent_ConnectionDropped : kATModemEvent_GenericError;
	}
	void Wake() override { if (mWakeEvent != WSA_INVALID_EVENT) WSASetEvent(mWakeEvent); }
	void Close() override {
		if (mSocket != INVALID_SOCKET) { closesocket(mSocket); mSocket = INVALID_SOCKET; }
		if (mNetworkEvent != WSA_INVALID_EVENT) { WSACloseEvent(mNetworkEvent); mNetworkEvent = WSA_INVALID_EVENT; }
	}

private:
	bool SetSocketOptions() {
		BOOL yes = TRUE;
		setsockopt(mSocket, SOL_SOCKET, SO_OOBINLINE, (const char *)&yes, sizeof yes);
		setsockopt(mSocket, IPPROTO_TCP, TCP_NODELAY, (const char *)&yes, sizeof yes);
		if (mNetworkEvent == WSA_INVALID_EVENT)
			mNetworkEvent = WSACreateEvent();
		return mNetworkEvent != WSA_INVALID_EVENT && !WSAEventSelect(mSocket, mNetworkEvent, FD_READ | FD_WRITE | FD_CLOSE);
	}

	bool mbWinsock = false;
	SOCKET mSocket = INVALID_SOCKET;
	WSAEVENT mWakeEvent = WSA_INVALID_EVENT;
	WSAEVENT mNetworkEvent = WSA_INVALID_EVENT;
	VDStringA mPeerAddress;
	uint32 mPeerPort = 0;
	bool mbPeerValid = false;
};

}

std::unique_ptr<IATModemTCPTransport> ATCreateModemTCPTransport() {
	auto transport = std::unique_ptr<ATModemTCPTransportWindows>(new (std::nothrow) ATModemTCPTransportWindows);
	if (!transport || !transport->IsValid()) return nullptr;
	return transport;
}
