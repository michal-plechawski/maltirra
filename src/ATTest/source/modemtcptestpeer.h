// Shared real localhost peer used by TCP-driver and full modem contracts.
#ifndef f_ATTEST_MODEMTCPTESTPEER_H
#define f_ATTEST_MODEMTCPTESTPEER_H
#include <algorithm>
#include <chrono>
#include <thread>
#include <vd2/system/thread.h>
#include <vd2/system/time.h>
#include <at/atcore/asyncdispatcherimpl.h>
#include <at/atnetworksockets/nativesockets.h>
namespace ModemTCPPortable {
	using namespace std::chrono_literals;
	class SocketSystemScope {
	public:
		SocketSystemScope() : mbInitialized(ATSocketInit()) {}
		~SocketSystemScope() { if (mbInitialized) ATSocketShutdown(); }
		bool mbInitialized;
	};


	class NativePeer final {
	public:
		NativePeer() {
			mDispatcher.SetWakeCallback([this] { mSignal.signal(); });
		}
		~NativePeer() { Close(); }
		NativePeer(const NativePeer&) = delete;
		NativePeer& operator=(const NativePeer&) = delete;

		bool Connect(ATSocketAddressType type, uint16 port, uint32 timeoutMs = 2000) {
			if (mpClient) {
				mpClient->SetOnEvent(nullptr, nullptr, false);
				mpClient->CloseSocket(true);
				mpClient = nullptr;
			}
			mClientStatus = {};
			mbClientObserved = false;
			const ATSocketAddress address = type == ATSocketAddressType::IPv6
				? ATSocketAddress::CreateLocalhostIPv6(port)
				: ATSocketAddress::CreateLocalhostIPv4(port);
			mpClient = ATNetConnect(address);
			if (!mpClient)
				return false;
			mpClient->SetOnEvent(&mDispatcher, [this](const ATSocketStatus& status) { mClientStatus = status; mbClientObserved = true; }, true);
			return Wait([&] {
				return mbClientObserved && (!mClientStatus.mbConnecting || mClientStatus.mError != ATSocketError::None);
			}, timeoutMs) && mbClientObserved && !mClientStatus.mbConnecting && mClientStatus.mError == ATSocketError::None;
		}

		bool MakeListener(ATSocketAddressType type = ATSocketAddressType::IPv4, bool any = false) {
			const ATSocketAddress bindAddress = type == ATSocketAddressType::IPv6
				? ATSocketAddress::CreateLocalhostIPv6(0)
				: any ? ATSocketAddress::CreateIPv4() : ATSocketAddress::CreateLocalhostIPv4(0);
			mpListener = ATNetListen(bindAddress);
			if (!mpListener)
				return false;
			mpListener->SetOnEvent(&mDispatcher, [this](const ATSocketStatus& status) { mListenerStatus = status; mbListenerObserved = true; }, true);
			if (!Wait([&] { return mpListener->GetLocalAddress().mPort || mListenerStatus.mError != ATSocketError::None; }))
				return false;
			if (mListenerStatus.mError != ATSocketError::None)
				return false;
			return mpListener->GetLocalAddress().mPort != 0;
		}

		bool EnsureServer() {
			if (mpServer)
				return true;
			if (!mpListener)
				return false;
			if (!Wait([&] { return mListenerStatus.mbCanAccept || mListenerStatus.mError != ATSocketError::None; }))
				return false;
			mpServer = mpListener->Accept();
			if (!mpServer)
				return false;
			mpServer->SetOnEvent(&mDispatcher, [this](const ATSocketStatus& status) { mServerStatus = status; }, true);
			return Wait([&] { return mpServer->GetLocalAddress().mPort || mServerStatus.mError != ATSocketError::None; })
				&& mServerStatus.mError == ATSocketError::None;
		}

		bool WaitForServerRead(uint32 timeoutMs = 3000) {
			return EnsureServer() && Wait([&] { return mServerStatus.mbCanRead || mServerStatus.mbRemoteClosed || mServerStatus.mError != ATSocketError::None; }, timeoutMs)
				&& mServerStatus.mbCanRead;
		}
		bool SendServer(const void *data, uint32 size) {
			return EnsureServer() && SendExact(*mpServer, data, size);
		}
		bool SendClient(const void *data, uint32 size) {
			return mpClient && SendExact(*mpClient, data, size);
		}
		uint32 ReadServer(void *data, uint32 size) {
			return EnsureServer() ? (uint32)std::max<sint32>(0, mpServer->Recv(data, size)) : 0;
		}
		uint32 ReadClient(void *data, uint32 size) {
			return mpClient ? (uint32)std::max<sint32>(0, mpClient->Recv(data, size)) : 0;
		}
		bool WaitForClientRead(uint32 timeoutMs = 3000) {
			return Wait([&] { return mClientStatus.mbCanRead || mClientStatus.mbRemoteClosed || mClientStatus.mError != ATSocketError::None; }, timeoutMs)
				&& mClientStatus.mbCanRead;
		}
		bool WaitForServerClosed(uint32 timeoutMs = 3000) {
			return Wait([&] { return mServerStatus.mbRemoteClosed || mServerStatus.mError != ATSocketError::None; }, timeoutMs)
				&& mServerStatus.mbRemoteClosed;
		}
		ATSocketAddress ClientLocalAddress() const { return mpClient ? mpClient->GetLocalAddress() : ATSocketAddress {}; }

		void Close() {
			if (mpServer) { mpServer->SetOnEvent(nullptr, nullptr, false); mpServer->CloseSocket(true); mpServer = nullptr; }
			if (mpClient) { mpClient->SetOnEvent(nullptr, nullptr, false); mpClient->CloseSocket(true); mpClient = nullptr; }
			if (mpListener) { mpListener->SetOnEvent(nullptr, nullptr, false); mpListener->CloseSocket(true); mpListener = nullptr; }
		}

		ATAsyncDispatcher mDispatcher;
		VDSignal mSignal;
		ATSocketStatus mListenerStatus {};
		bool mbListenerObserved = false;
		bool mbClientObserved = false;
		ATSocketStatus mClientStatus {};
		ATSocketStatus mServerStatus {};
		vdrefptr<IATListenSocket> mpListener;
		vdrefptr<IATStreamSocket> mpClient;
		vdrefptr<IATStreamSocket> mpServer;

	private:
		bool SendExact(IATStreamSocket& socket, const void *data, uint32 size) {
			const uint32 deadline = VDGetCurrentTick() + 3000;
			uint32 offset = 0;
			while (offset < size) {
				const sint32 n = socket.Send((const uint8 *)data + offset, size - offset);
				if (n > 0)
					offset += (uint32)n;
				else {
					// An accepted Windows socket may still await worker activation.
					// Retry transient rejection only while the socket reports no
					// permanent error/close, without losing the unsent prefix.
					const auto status = socket.GetSocketStatus();
					if (status.mError != ATSocketError::None || status.mbClosed)
						return false;
				}
				if (offset == size)
					return true;
				if ((sint32)(deadline - VDGetCurrentTick()) <= 0)
					return false;
				mDispatcher.RunCallbacks();
				mSignal.tryWait(1);
			}
			return true;
		}

		template<class Predicate>
		bool Wait(Predicate&& predicate, uint32 timeoutMs = 3000) {
			const uint32 deadline = VDGetCurrentTick() + timeoutMs;
			for (;;) {
				mDispatcher.RunCallbacks();
				if (predicate())
					return true;
				const uint32 now = VDGetCurrentTick();
				if ((sint32)(deadline - now) <= 0)
					return false;
				mSignal.tryWait(std::min<uint32>(deadline - now, 20));
			}
		}
	};


	inline uint16 ReserveLocalPort(ATSocketAddressType type) {
		const ATSocketAddress address = type == ATSocketAddressType::IPv6
			? ATSocketAddress::CreateLocalhostIPv6(0)
			: ATSocketAddress::CreateLocalhostIPv4(0);
		vdrefptr<IATListenSocket> socket = ATNetListen(address);
		if (!socket)
			return 0;
		const uint32 deadline = VDGetCurrentTick() + 2000;
		while (!socket->GetLocalAddress().mPort && (sint32)(deadline - VDGetCurrentTick()) > 0)
			std::this_thread::sleep_for(2ms);
		const uint16 port = socket->GetLocalAddress().mPort;
		socket->CloseSocket(true);
		// Releasing a native socket is asynchronous. Wait for the worker to
		// close its OS handle before using this as an unused/refused port.
		const uint32 closeDeadline = VDGetCurrentTick() + 2000;
		while (!socket->GetSocketStatus().mbClosed && (sint32)(closeDeadline - VDGetCurrentTick()) > 0)
			std::this_thread::sleep_for(1ms);
		return socket->GetSocketStatus().mbClosed ? port : 0;
	}


	inline bool ReadNativeExact(NativePeer& peer, bool serverSide, uint8 *dst, uint32 len, uint32 timeoutMs = 3000) {
		const uint32 deadline = VDGetCurrentTick() + timeoutMs;
		uint32 count = 0;
		while (count < len) {
			const uint32 actual = serverSide ? peer.ReadServer(dst + count, len - count) : peer.ReadClient(dst + count, len - count);
			count += actual;
			if (count == len)
				return true;
			const uint32 now = VDGetCurrentTick();
			if ((sint32)(deadline - now) <= 0)
				return false;
			if (serverSide)
				peer.WaitForServerRead(std::min<uint32>(deadline - now, 100));
			else
				peer.WaitForClientRead(std::min<uint32>(deadline - now, 100));
		}
		return true;
	}


}
#endif
