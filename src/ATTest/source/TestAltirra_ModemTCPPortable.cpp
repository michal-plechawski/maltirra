// Contract tests for the modem's production TCP driver on localhost sockets.

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <iterator>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <vd2/system/thread.h>
#include <vd2/system/time.h>
#include <vd2/system/VDString.h>
#include <at/atcore/asyncdispatcherimpl.h>
#include <at/atnetwork/socket.h>
#include <at/atnetworksockets/nativesockets.h>
#include <at/attest/portabletest.h>
#include <modemtcp.h>
#include <rs232.h>
#include "modemtcpnativefixture.h"

namespace {
	using namespace std::chrono_literals;

	class SocketSystemScope {
	public:
		SocketSystemScope() : mbInitialized(ATSocketInit()) {}
		~SocketSystemScope() { if (mbInitialized) ATSocketShutdown(); }
		bool mbInitialized;
	};

	class ModemCallback final : public IATModemDriverCallback {
	public:
		struct Snapshot {
			bool HasEvent(ATModemPhase phase, ATModemEvent event) const {
				return std::find(mEvents.begin(), mEvents.end(), std::make_pair(phase, event)) != mEvents.end();
			}
			bool HasEventAfter(uint32 index, ATModemPhase phase, ATModemEvent event) const {
				return index < mEvents.size()
					&& std::find(mEvents.begin() + index, mEvents.end(), std::make_pair(phase, event)) != mEvents.end();
			}
			std::vector<uint32> mReadSizes;
			std::vector<std::pair<ATModemPhase, ATModemEvent>> mEvents;
			uint32 mWriteNotifications = 0;
		};

		void OnReadAvail(IATModemDriver *, uint32 len) override {
			std::lock_guard lock(mMutex);
			mReadSizes.push_back(len);
			mCondition.notify_all();
		}
		void OnWriteAvail(IATModemDriver *) override {
			std::lock_guard lock(mMutex);
			++mWriteNotifications;
			mCondition.notify_all();
		}
		void OnEvent(IATModemDriver *, ATModemPhase phase, ATModemEvent event) override {
			std::lock_guard lock(mMutex);
			mEvents.emplace_back(phase, event);
			mCondition.notify_all();
		}

		template<class Predicate>
		bool Wait(Predicate&& predicate, uint32 timeoutMs = 3000) {
			std::unique_lock lock(mMutex);
			return mCondition.wait_for(lock, std::chrono::milliseconds(timeoutMs), [&] {
				Snapshot snapshot { mReadSizes, mEvents, mWriteNotifications };
				return predicate(snapshot);
			});
		}

		bool HasEvent(ATModemPhase phase, ATModemEvent event) const {
			std::lock_guard lock(mMutex);
			return std::find(mEvents.begin(), mEvents.end(), std::make_pair(phase, event)) != mEvents.end();
		}
		bool HasEventAfter(uint32 index, ATModemPhase phase, ATModemEvent event) const {
			std::lock_guard lock(mMutex);
			return index < mEvents.size()
				&& std::find(mEvents.begin() + index, mEvents.end(), std::make_pair(phase, event)) != mEvents.end();
		}
		uint32 ReadNotificationCount() const { std::lock_guard lock(mMutex); return (uint32)mReadSizes.size(); }
		uint32 ReadNotificationSize(uint32 i) const { std::lock_guard lock(mMutex); return i < mReadSizes.size() ? mReadSizes[i] : 0; }
		uint32 WriteNotificationCount() const { std::lock_guard lock(mMutex); return mWriteNotifications; }
		std::vector<std::pair<ATModemPhase, ATModemEvent>> Events() const { std::lock_guard lock(mMutex); return mEvents; }

		mutable std::mutex mMutex;
		std::condition_variable mCondition;
		std::vector<uint32> mReadSizes;
		std::vector<std::pair<ATModemPhase, ATModemEvent>> mEvents;
		uint32 mWriteNotifications = 0;
	};

	struct DriverLease {
		DriverLease() : mpDriver(ATCreateModemDriverTCP()) {}
		~DriverLease() { if (mpDriver) mpDriver->Shutdown(); }
		IATModemDriver *operator->() const { return mpDriver.get(); }
		std::unique_ptr<IATModemDriver> mpDriver;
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

	uint16 ReserveLocalPort(ATSocketAddressType type) {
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

	bool WaitForDriverRead(ModemCallback& callback, uint32 previousCount, uint32 timeoutMs = 3000) {
		return callback.Wait([previousCount](const auto& cb) { return cb.mReadSizes.size() > previousCount; }, timeoutMs);
	}

	bool ReadDriverExact(IATModemDriver& driver, uint8 *dst, uint32 len, uint32 timeoutMs = 3000) {
		const uint32 deadline = VDGetCurrentTick() + timeoutMs;
		uint32 count = 0;
		while (count < len) {
			const uint32 actual = driver.Read(dst + count, len - count);
			count += actual;
			if (count == len)
				return true;
			if (!actual) {
				const uint32 now = VDGetCurrentTick();
				if ((sint32)(deadline - now) <= 0)
					return false;
				std::this_thread::sleep_for(1ms);
			}
		}
		return true;
	}

	bool ReadNativeExact(NativePeer& peer, bool serverSide, uint8 *dst, uint32 len, uint32 timeoutMs = 3000) {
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

	bool InitOutbound(IATModemDriver& driver, ModemCallback& callback, const char *address, uint16 port, const ATRS232Config& config) {
		driver.SetConfig(config);
		const std::string service = std::to_string(port);
		return driver.Init(address, service.c_str(), 0, false, &callback);
	}

	bool StartInbound(DriverLease& driver, ModemCallback& callback, NativePeer& peer, uint16& port, bool telnet = false,
		ATSocketAddressType type = ATSocketAddressType::IPv4) {
		for(unsigned attempt = 0; attempt < 8; ++attempt) {
			port = ReserveLocalPort(ATSocketAddressType::IPv4);
			if (!port)
				continue;
			ATRS232Config config;
			config.mbTelnetEmulation = telnet;
			config.mbListenForIPv6 = type == ATSocketAddressType::IPv6;
			driver.mpDriver.reset(ATCreateModemDriverTCP());
			driver->SetConfig(config);
			const uint32 eventStart = (uint32)callback.Events().size();
			if (!driver->Init(nullptr, nullptr, port, false, &callback))
				continue;

			// Startup is acknowledged before either listening socket is bound.
			// Keep the same healthy listener while IPv4/IPv6 activation completes.
			const uint32 deadline = VDGetCurrentTick() + 2000;
			while ((sint32)(deadline - VDGetCurrentTick()) > 0) {
				if (callback.HasEventAfter(eventStart, kATModemPhase_Listen, kATModemEvent_GenericError)
					|| callback.HasEventAfter(eventStart, kATModemPhase_Listen, kATModemEvent_LineInUse)
					|| callback.HasEventAfter(eventStart, kATModemPhase_Init, kATModemEvent_AllocFail))
					break;
				if (peer.Connect(type, port, 250)
					&& callback.Wait([eventStart](const auto& cb) {
						return cb.HasEventAfter(eventStart, kATModemPhase_Connected, kATModemEvent_Connected);
					}, 500))
					return true;
				std::this_thread::sleep_for(2ms);
			}
			driver->Shutdown();
			peer.Close();
		}
		return false;
	}
}

bool ATTestAltirraModemTCPOutboundTransfer(ATPortableTestContext& context) {
	SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	for (ATSocketAddressType type : { ATSocketAddressType::IPv4, ATSocketAddressType::IPv6 }) {
		NativePeer peer;
		AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener(type));
		ModemCallback callback;
		DriverLease driver;
		ATRS232Config config;
		const char *address = type == ATSocketAddressType::IPv6 ? "::1" : "127.0.0.1";
		AT_PORTABLE_TEST_ASSERT(context, InitOutbound(*driver.mpDriver, callback, address, peer.mpListener->GetLocalAddress().mPort, config));
		AT_PORTABLE_TEST_ASSERT(context, callback.Wait([&](const auto& cb) { return cb.HasEvent(kATModemPhase_Connected, kATModemEvent_Connected); }));
		VDStringA incoming;
		uint32 incomingPort = 0;
		AT_PORTABLE_TEST_ASSERT(context, !driver->GetLastIncomingAddress(incoming, incomingPort));

		static constexpr uint8 kHostToPeer[] { 'M', 'O', 'D', 'E', 'M' };
		AT_PORTABLE_TEST_ASSERT(context, driver->Write(kHostToPeer, sizeof kHostToPeer) == sizeof kHostToPeer);
		uint8 received[16] {};
		AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, true, received, sizeof kHostToPeer));
		AT_PORTABLE_TEST_ASSERT(context, !memcmp(received, kHostToPeer, sizeof kHostToPeer));

		static constexpr uint8 kPeerToHost[] { 'T', 'C', 'P', 0x00, 'R', 'X' };
		const uint32 notificationCount = callback.ReadNotificationCount();
		AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(kPeerToHost, sizeof kPeerToHost));
		AT_PORTABLE_TEST_ASSERT(context, WaitForDriverRead(callback, notificationCount));
		AT_PORTABLE_TEST_ASSERT(context, ReadDriverExact(*driver.mpDriver, received, sizeof kPeerToHost));
		AT_PORTABLE_TEST_ASSERT(context, !memcmp(received, kPeerToHost, sizeof kPeerToHost));

		peer.mpServer->ShutdownSocket(true, false);
		AT_PORTABLE_TEST_ASSERT(context, callback.Wait([&](const auto& cb) { return cb.HasEvent(kATModemPhase_Connected, kATModemEvent_ConnectionClosing); }));
		AT_PORTABLE_TEST_ASSERT(context, callback.Wait([&](const auto& cb) { return cb.HasEvent(kATModemPhase_Connected, kATModemEvent_ConnectionDropped); }));
		driver->Shutdown();
	}
	return true;
}

bool ATTestAltirraModemTCPOutboundFailure(ATPortableTestContext& context) {
	SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	const uint16 port = ReserveLocalPort(ATSocketAddressType::IPv4);
	AT_PORTABLE_TEST_ASSERT(context, port != 0);
	ModemCallback callback;
	DriverLease driver;
	ATRS232Config config;
	AT_PORTABLE_TEST_ASSERT(context, InitOutbound(*driver.mpDriver, callback, "127.0.0.1", port, config));
	AT_PORTABLE_TEST_ASSERT(context, callback.Wait([&](const auto& cb) {
		return cb.HasEvent(kATModemPhase_Connecting, kATModemEvent_ConnectFailed);
	}));
	return true;
}

bool ATTestAltirraModemTCPInboundPeerAddress(ATPortableTestContext& context) {
	SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer;
	ModemCallback callback;
	DriverLease driver;
	uint16 port = 0;
	AT_PORTABLE_TEST_ASSERT(context, StartInbound(driver, callback, peer, port));
	AT_PORTABLE_TEST_ASSERT(context, port != 0);
	VDStringA address;
	uint32 peerPort = 0;
	AT_PORTABLE_TEST_ASSERT(context, driver->GetLastIncomingAddress(address, peerPort));
	AT_PORTABLE_TEST_ASSERT(context, address == "127.0.0.1" && peerPort != 0);
	AT_PORTABLE_TEST_ASSERT(context, address == "127.0.0.1" && peerPort == peer.ClientLocalAddress().mPort);

	static constexpr uint8 kIncoming[] { 'I', 'N', 'B', 'O', 'U', 'N', 'D' };
	const uint32 oldReadCount = callback.ReadNotificationCount();
	AT_PORTABLE_TEST_ASSERT(context, peer.SendClient(kIncoming, sizeof kIncoming));
	AT_PORTABLE_TEST_ASSERT(context, WaitForDriverRead(callback, oldReadCount));
	uint8 buffer[16] {};
	AT_PORTABLE_TEST_ASSERT(context, ReadDriverExact(*driver.mpDriver, buffer, sizeof kIncoming));
	AT_PORTABLE_TEST_ASSERT(context, !memcmp(buffer, kIncoming, sizeof kIncoming));

	static constexpr uint8 kOutgoing[] { 0xFF, 'O', 'K' };
	AT_PORTABLE_TEST_ASSERT(context, driver->Write(kOutgoing, sizeof kOutgoing) == sizeof kOutgoing);
	AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, false, buffer, sizeof kOutgoing));
	AT_PORTABLE_TEST_ASSERT(context, !memcmp(buffer, kOutgoing, sizeof kOutgoing));
	return true;
}

bool ATTestAltirraModemTCPReadBufferBackpressure(ATPortableTestContext& context) {
	SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	ModemCallback callback;
	DriverLease driver;
	ATRS232Config config;
	config.mbTelnetEmulation = false;
	AT_PORTABLE_TEST_ASSERT(context, InitOutbound(*driver.mpDriver, callback, "127.0.0.1", peer.mpListener->GetLocalAddress().mPort, config));
	AT_PORTABLE_TEST_ASSERT(context, callback.Wait([&](const auto& cb) { return cb.HasEvent(kATModemPhase_Connected, kATModemEvent_Connected); }));

	std::vector<uint8> payload(5000);
	for(uint32 i = 0; i < payload.size(); ++i)
		payload[i] = static_cast<uint8>(i * 13 + 5);
	const uint32 oldReadCount = callback.ReadNotificationCount();
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(payload.data(), static_cast<uint32>(payload.size())));
	AT_PORTABLE_TEST_ASSERT(context, WaitForDriverRead(callback, oldReadCount));
	AT_PORTABLE_TEST_ASSERT(context, callback.ReadNotificationSize(oldReadCount) <= 4096);
	AT_PORTABLE_TEST_ASSERT(context, callback.ReadNotificationSize(oldReadCount) > 0);

	std::vector<uint8> received(payload.size());
	AT_PORTABLE_TEST_ASSERT(context, ReadDriverExact(*driver.mpDriver, received.data(), 137));
	AT_PORTABLE_TEST_ASSERT(context, std::equal(received.begin(), received.begin() + 137, payload.begin()));
	AT_PORTABLE_TEST_ASSERT(context, ReadDriverExact(*driver.mpDriver, received.data() + 137, static_cast<uint32>(received.size() - 137)));
	AT_PORTABLE_TEST_ASSERT(context, received == payload);
	return true;
}

bool ATTestAltirraModemTCPTelnetWriteCapacity(ATPortableTestContext& context) {
	SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	ModemCallback callback;
	DriverLease driver;
	ATRS232Config config;
	config.mbTelnetEmulation = true;
	config.mbTelnetLFConversion = false;
	AT_PORTABLE_TEST_ASSERT(context, InitOutbound(*driver.mpDriver, callback, "127.0.0.1", peer.mpListener->GetLocalAddress().mPort, config));
	AT_PORTABLE_TEST_ASSERT(context, callback.Wait([&](const auto& cb) { return cb.HasEvent(kATModemPhase_Connected, kATModemEvent_Connected); }));

	std::vector<uint8> payload(8192, 0xFF);
	const uint32 accepted = driver->Write(payload.data(), static_cast<uint32>(payload.size()));
	AT_PORTABLE_TEST_ASSERT(context, accepted > 0 && accepted < payload.size());
	AT_PORTABLE_TEST_ASSERT(context, accepted * 2 == 4096);
	std::vector<uint8> expected(accepted * 2, 0xFF);
	std::vector<uint8> received(expected.size());
	AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, true, received.data(), static_cast<uint32>(received.size())));
	AT_PORTABLE_TEST_ASSERT(context, received == expected);
	return true;
}

bool ATTestAltirraModemTCPTelnetNegotiation(ATPortableTestContext& context) {
	SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	ModemCallback callback;
	DriverLease driver;
	ATRS232Config config;
	config.mbTelnetEmulation = true;
	config.mTelnetTermType = "vt100";
	AT_PORTABLE_TEST_ASSERT(context, InitOutbound(*driver.mpDriver, callback, "127.0.0.1", peer.mpListener->GetLocalAddress().mPort, config));
	AT_PORTABLE_TEST_ASSERT(context, callback.Wait([&](const auto& cb) { return cb.HasEvent(kATModemPhase_Connected, kATModemEvent_Connected); }));

	static constexpr uint8 kNegotiation[] {
		0xFF, 0xFD, 0x18,             // DO TERMINAL-TYPE
		0xFF, 0xFA, 0x18, 0x01, 0xFF, 0xF0 // TERMINAL-TYPE SEND
	};
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(kNegotiation, sizeof kNegotiation));
	static constexpr uint8 kExpected[] {
		0xFF, 0xFB, 0x18,             // WILL TERMINAL-TYPE
		0xFF, 0xFA, 0x18, 0x00, 'V', 'T', '1', '0', '0', 0xFF, 0xF0
	};
	std::vector<uint8> received(sizeof kExpected);
	AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, true, received.data(), static_cast<uint32>(received.size())));
	AT_PORTABLE_TEST_ASSERT(context, std::equal(received.begin(), received.end(), std::begin(kExpected)));
	return true;
}

bool ATTestAltirraModemTCPTelnetEscapingAndCRLF(ATPortableTestContext& context) {
	SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	ModemCallback callback;
	DriverLease driver;
	ATRS232Config config;
	config.mbTelnetEmulation = true;
	config.mbTelnetLFConversion = true;
	AT_PORTABLE_TEST_ASSERT(context, InitOutbound(*driver.mpDriver, callback, "127.0.0.1", peer.mpListener->GetLocalAddress().mPort, config));
	AT_PORTABLE_TEST_ASSERT(context, callback.Wait([&](const auto& cb) { return cb.HasEvent(kATModemPhase_Connected, kATModemEvent_Connected); }));

	static constexpr uint8 kIncoming[] { 'A', '\r', '\n', 'B', '\r', 0x00, 'C', 0xFF, 0xFF };
	const uint32 oldReadCount = callback.ReadNotificationCount();
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(kIncoming, sizeof kIncoming));
	AT_PORTABLE_TEST_ASSERT(context, WaitForDriverRead(callback, oldReadCount));
	static constexpr uint8 kIncomingExpected[] { 'A', '\r', 'B', '\r', 'C', 0xFF };
	uint8 received[32] {};
	AT_PORTABLE_TEST_ASSERT(context, ReadDriverExact(*driver.mpDriver, received, sizeof kIncomingExpected));
	AT_PORTABLE_TEST_ASSERT(context, std::equal(std::begin(kIncomingExpected), std::end(kIncomingExpected), received));

	static constexpr uint8 kOutgoing[] { 'X', '\r', '\n', 'Y', '\r', 'Z', 0xFF };
	AT_PORTABLE_TEST_ASSERT(context, driver->Write(kOutgoing, sizeof kOutgoing) == sizeof kOutgoing);
	static constexpr uint8 kOutgoingExpected[] { 'X', '\r', '\n', 'Y', '\r', '\n', 'Z', 0xFF, 0xFF };
	std::memset(received, 0, sizeof received);
	AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, true, received, sizeof kOutgoingExpected));
	AT_PORTABLE_TEST_ASSERT(context, std::equal(std::begin(kOutgoingExpected), std::end(kOutgoingExpected), received));
	return true;
}

bool ATTestAltirraModemTCPConfigAndShutdown(ATPortableTestContext& context) {
	SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	ModemCallback callback;
	DriverLease driver;
	ATRS232Config config;
	config.mbTelnetEmulation = false;
	AT_PORTABLE_TEST_ASSERT(context, InitOutbound(*driver.mpDriver, callback, "127.0.0.1", peer.mpListener->GetLocalAddress().mPort, config));
	AT_PORTABLE_TEST_ASSERT(context, callback.Wait([&](const auto& cb) { return cb.HasEvent(kATModemPhase_Connected, kATModemEvent_Connected); }));

	static constexpr uint8 kRawTelnet[] { 0xFF, 0xFB, 0x18 };
	uint32 oldReadCount = callback.ReadNotificationCount();
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(kRawTelnet, sizeof kRawTelnet));
	AT_PORTABLE_TEST_ASSERT(context, WaitForDriverRead(callback, oldReadCount));
	uint8 received[32] {};
	AT_PORTABLE_TEST_ASSERT(context, ReadDriverExact(*driver.mpDriver, received, sizeof kRawTelnet));
	AT_PORTABLE_TEST_ASSERT(context, std::equal(std::begin(kRawTelnet), std::end(kRawTelnet), received));

	config.mbTelnetEmulation = true;
	config.mbTelnetLFConversion = false;
	config.mTelnetTermType = "ansi";
	driver->SetConfig(config);
	static constexpr uint8 kDoTerminalType[] { 0xFF, 0xFD, 0x18 };
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(kDoTerminalType, sizeof kDoTerminalType));
	static constexpr uint8 kWillTerminalType[] { 0xFF, 0xFB, 0x18 };
	AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, true, received, sizeof kWillTerminalType));
	AT_PORTABLE_TEST_ASSERT(context, std::equal(std::begin(kWillTerminalType), std::end(kWillTerminalType), received));

	driver->Shutdown();
	return true;
}

namespace {
	bool CheckWriteBoundary(ATPortableTestContext& context, uint8 last, bool lf) {
		SocketSystemScope sockets;
		AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
		NativePeer peer;
		AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
		ModemCallback callback;
		DriverLease driver;
		ATRS232Config config;
		config.mbTelnetLFConversion = lf;
		AT_PORTABLE_TEST_ASSERT(context, InitOutbound(*driver.mpDriver, callback, "127.0.0.1", peer.mpListener->GetLocalAddress().mPort, config));
		AT_PORTABLE_TEST_ASSERT(context, callback.Wait([](const auto& cb) { return cb.HasEvent(kATModemPhase_Connected, kATModemEvent_Connected); }));
		std::vector<uint8> payload(4096, 'A');
		payload.back() = last;
		const uint32 accepted = driver->Write(payload.data(), (uint32)payload.size());
		AT_PORTABLE_TEST_ASSERT(context, accepted == 4095);
		std::vector<uint8> received(4095);
		AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, true, received.data(), (uint32)received.size()));
		AT_PORTABLE_TEST_ASSERT(context, std::equal(received.begin(), received.end(), payload.begin()));
		AT_PORTABLE_TEST_ASSERT(context, driver->Write(&last, 1) == 1);
		uint8 tail[2];
		AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, true, tail, 2));
		AT_PORTABLE_TEST_ASSERT(context, tail[0] == last && tail[1] == (last == 0xFF ? 0xFF : lf ? '\n' : 0));
		return true;
	}
}

bool ATTestAltirraModemTCPIACBoundary(ATPortableTestContext& context) { return CheckWriteBoundary(context, 0xFF, false); }
bool ATTestAltirraModemTCPNVTBoundary(ATPortableTestContext& context) { return CheckWriteBoundary(context, '\r', false); }
bool ATTestAltirraModemTCPCRLFBoundary(ATPortableTestContext& context) { return CheckWriteBoundary(context, '\r', true); }

bool ATTestAltirraModemTCPDrainOnClose(ATPortableTestContext& context) {
	SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	ModemCallback callback;
	DriverLease driver;
	ATRS232Config config;
	config.mbTelnetEmulation = false;
	AT_PORTABLE_TEST_ASSERT(context, InitOutbound(*driver.mpDriver, callback, "127.0.0.1", peer.mpListener->GetLocalAddress().mPort, config));
	AT_PORTABLE_TEST_ASSERT(context, callback.Wait([](const auto& cb) { return cb.HasEvent(kATModemPhase_Connected, kATModemEvent_Connected); }));
	std::vector<uint8> expected(9000);
	for (size_t i = 0; i < expected.size(); ++i)
		expected[i] = (uint8)(i * 13 + 5);
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(expected.data(), (uint32)expected.size()));
	peer.mpServer->ShutdownSocket(true, false);
	std::vector<uint8> received(expected.size());
	AT_PORTABLE_TEST_ASSERT(context, ReadDriverExact(*driver.mpDriver, received.data(), (uint32)received.size()));
	AT_PORTABLE_TEST_ASSERT(context, received == expected);
	AT_PORTABLE_TEST_ASSERT(context, callback.Wait([](const auto& cb) { return cb.HasEvent(kATModemPhase_Connected, kATModemEvent_ConnectionDropped); }));
	const auto events = callback.Events();
	AT_PORTABLE_TEST_ASSERT(context, std::count(events.begin(), events.end(), std::make_pair(kATModemPhase_Connected, kATModemEvent_ConnectionDropped)) == 1);
	return true;
}

bool ATTestAltirraModemTCPReinitialize(ATPortableTestContext& context) {
	SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer first, second;
	AT_PORTABLE_TEST_ASSERT(context, first.MakeListener() && second.MakeListener());
	ModemCallback callback;
	DriverLease driver;
	ATRS232Config config;
	config.mbTelnetEmulation = false;
	AT_PORTABLE_TEST_ASSERT(context, InitOutbound(*driver.mpDriver, callback, "127.0.0.1", first.mpListener->GetLocalAddress().mPort, config));
	AT_PORTABLE_TEST_ASSERT(context, callback.Wait([](const auto& cb) { return cb.HasEvent(kATModemPhase_Connected, kATModemEvent_Connected); }));
	const uint8 old[] = { 'O', 'L', 'D' };
	AT_PORTABLE_TEST_ASSERT(context, first.SendServer(old, sizeof old));
	AT_PORTABLE_TEST_ASSERT(context, WaitForDriverRead(callback, 0));
	const uint32 eventStart = (uint32)callback.Events().size();
	AT_PORTABLE_TEST_ASSERT(context, InitOutbound(*driver.mpDriver, callback, "127.0.0.1", second.mpListener->GetLocalAddress().mPort, config));
	AT_PORTABLE_TEST_ASSERT(context, callback.Wait([eventStart](const auto& cb) { return cb.HasEventAfter(eventStart, kATModemPhase_Connected, kATModemEvent_Connected); }));
	AT_PORTABLE_TEST_ASSERT(context, first.WaitForServerClosed());
	const uint8 value = 'N';
	AT_PORTABLE_TEST_ASSERT(context, second.SendServer(&value, 1));
	uint8 received;
	AT_PORTABLE_TEST_ASSERT(context, ReadDriverExact(*driver.mpDriver, &received, 1) && received == value);
	return true;
}

bool ATTestAltirraModemTCPListenerShutdown(ATPortableTestContext& context) {
	DriverLease driver;
	ATRS232Config config;
	config.mbListenForIPv6 = true;
	driver->SetConfig(config);
	const auto started = std::chrono::steady_clock::now();
	AT_PORTABLE_TEST_ASSERT(context, driver->Init(nullptr, nullptr, 0, false, nullptr));
	driver->Shutdown();
	driver->Shutdown();
	AT_PORTABLE_TEST_ASSERT(context, std::chrono::steady_clock::now() - started < 5s);
	return true;
}

bool ATTestAltirraModemTCPATASCII(ATPortableTestContext& context) {
	SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	ModemCallback callback;
	DriverLease driver;
	ATRS232Config config;
	AT_PORTABLE_TEST_ASSERT(context, InitOutbound(*driver.mpDriver, callback, "127.0.0.1", peer.mpListener->GetLocalAddress().mPort, config));
	AT_PORTABLE_TEST_ASSERT(context, callback.Wait([](const auto& cb) { return cb.HasEvent(kATModemPhase_Connected, kATModemEvent_Connected); }));
	const uint8 atascii = 0x9B;
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(&atascii, 1));
	uint8 received[8];
	AT_PORTABLE_TEST_ASSERT(context, ReadDriverExact(*driver.mpDriver, received, 1) && received[0] == atascii);
	const uint8 outgoing[] = { '\r', '\n', 0x9B };
	AT_PORTABLE_TEST_ASSERT(context, driver->Write(outgoing, sizeof outgoing) == sizeof outgoing);
	const uint8 expected[] = { '\r', 0, '\n', 0x9B };
	AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, true, received, sizeof expected));
	AT_PORTABLE_TEST_ASSERT(context, std::equal(std::begin(expected), std::end(expected), received));
	return true;
}

bool ATTestAltirraModemTCPBinaryMode(ATPortableTestContext& context) {
	SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	ModemCallback callback;
	DriverLease driver;
	ATRS232Config config;
	config.mbTelnetLFConversion = false;
	AT_PORTABLE_TEST_ASSERT(context, InitOutbound(*driver.mpDriver, callback, "127.0.0.1", peer.mpListener->GetLocalAddress().mPort, config));
	AT_PORTABLE_TEST_ASSERT(context, callback.Wait([](const auto& cb) { return cb.HasEvent(kATModemPhase_Connected, kATModemEvent_Connected); }));
	const uint8 request[] = { 0xFF, 0xFD, 0 };
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(request, sizeof request));
	const uint8 expected[] = { 0xFF, 0xFB, 0, 0xFF, 0xFD, 0 };
	uint8 received[8];
	AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, true, received, sizeof expected));
	AT_PORTABLE_TEST_ASSERT(context, std::equal(std::begin(expected), std::end(expected), received));
	const uint8 incoming[] = { 0xFF, 0xFB, 0, '\r', 0 };
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(incoming, sizeof incoming));
	AT_PORTABLE_TEST_ASSERT(context, ReadDriverExact(*driver.mpDriver, received, 2));
	AT_PORTABLE_TEST_ASSERT(context, received[0] == '\r' && received[1] == 0);
	const uint8 cr = '\r';
	AT_PORTABLE_TEST_ASSERT(context, driver->Write(&cr, 1) == 1);
	AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, true, received, 1) && received[0] == '\r');
	return true;
}

bool ATTestAltirraModemTCPListenTelnet(ATPortableTestContext& context) {
	SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer;
	ModemCallback callback;
	DriverLease driver;
	uint16 port;
	AT_PORTABLE_TEST_ASSERT(context, StartInbound(driver, callback, peer, port, true));
	const uint8 expected[] = { 0xFF, 0xFB, 1, 0xFF, 0xFD, 3, 0xFF, 0xFD, 34 };
	uint8 received[16];
	AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, false, received, sizeof expected));
	AT_PORTABLE_TEST_ASSERT(context, std::equal(std::begin(expected), std::end(expected), received));
	const uint8 options[] = { 0xFF, 0xFD, 1, 0xFF, 0xFB, 3, 0xFF, 0xFB, 34 };
	AT_PORTABLE_TEST_ASSERT(context, peer.SendClient(options, sizeof options));
	const uint8 lineMode[] = { 0xFF, 0xFA, 34, 1, 0, 0xFF, 0xF0, 0xFF, 0xFE, 34 };
	AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, false, received, sizeof lineMode));
	AT_PORTABLE_TEST_ASSERT(context, std::equal(std::begin(lineMode), std::end(lineMode), received));
	return true;
}

bool ATTestAltirraModemTCPUnknownOptions(ATPortableTestContext& context) {
	SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	ModemCallback callback;
	DriverLease driver;
	ATRS232Config config;
	AT_PORTABLE_TEST_ASSERT(context, InitOutbound(*driver.mpDriver, callback, "127.0.0.1", peer.mpListener->GetLocalAddress().mPort, config));
	AT_PORTABLE_TEST_ASSERT(context, callback.Wait([](const auto& cb) { return cb.HasEvent(kATModemPhase_Connected, kATModemEvent_Connected); }));
	const uint8 options[] = { 0xFF, 0xFB, 66, 0xFF, 0xFB, 66, 'X' };
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(options, sizeof options));
	uint8 data;
	AT_PORTABLE_TEST_ASSERT(context, ReadDriverExact(*driver.mpDriver, &data, 1) && data == 'X');
	const uint8 marker = '!';
	AT_PORTABLE_TEST_ASSERT(context, driver->Write(&marker, 1) == 1);
	const uint8 expected[] = { 0xFF, 0xFE, 66, '!' };
	uint8 received[sizeof expected];
	AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, true, received, sizeof received));
	AT_PORTABLE_TEST_ASSERT(context, std::equal(std::begin(expected), std::end(expected), received));
	return true;
}

bool ATTestAltirraModemTCPConfigDuringSubnegotiation(ATPortableTestContext& context) {
	SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	ModemCallback callback;
	DriverLease driver;
	ATRS232Config config;
	config.mTelnetTermType = "vt100";
	AT_PORTABLE_TEST_ASSERT(context, InitOutbound(*driver.mpDriver, callback, "127.0.0.1", peer.mpListener->GetLocalAddress().mPort, config));
	AT_PORTABLE_TEST_ASSERT(context, callback.Wait([](const auto& cb) { return cb.HasEvent(kATModemPhase_Connected, kATModemEvent_Connected); }));
	// Receive the IS response before toggling mode: this proves the unfinished
	// subnegotiation has been parsed, independently of TCP packet boundaries.
	const uint8 request[] = { 0xFF, 0xFA, 24, 1 };
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(request, sizeof request));
	const uint8 response[] = { 0xFF, 0xFA, 24, 0, 'V', 'T', '1', '0', '0', 0xFF, 0xF0 };
	uint8 received[sizeof response];
	AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, true, received, sizeof received));
	AT_PORTABLE_TEST_ASSERT(context, std::equal(std::begin(response), std::end(response), received));
	config.mbTelnetEmulation = false;
	driver->SetConfig(config);
	const uint8 raw = 'R';
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(&raw, 1));
	AT_PORTABLE_TEST_ASSERT(context, ReadDriverExact(*driver.mpDriver, received, 1) && received[0] == raw);
	config.mbTelnetEmulation = true;
	driver->SetConfig(config);
	const uint8 value = 'Z';
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(&value, 1));
	AT_PORTABLE_TEST_ASSERT(context, ReadDriverExact(*driver.mpDriver, received, 1) && received[0] == value);
	return true;
}

bool ATTestAltirraModemTCPUrgentData(ATPortableTestContext& context) {
	for (bool telnet : { false, true }) {
		ModemCallback callback;
		DriverLease driver;
		ATRS232Config config;
		config.mbTelnetEmulation = telnet;
		AT_PORTABLE_TEST_ASSERT(context, ATTestModemTCPSendUrgentPeer([&](uint16 port) {
			return InitOutbound(*driver.mpDriver, callback, "127.0.0.1", port, config)
				&& callback.Wait([](const auto& cb) { return cb.HasEvent(kATModemPhase_Connected, kATModemEvent_Connected); });
		}));
		const uint8 raw[] = { 'A', 0xFF, 0xF2, 'B' };
		const uint8 filtered[] = { 'A', 'B' };
		const uint8 *expected = telnet ? filtered : raw;
		const uint32 length = telnet ? sizeof filtered : sizeof raw;
		uint8 received[sizeof raw];
		AT_PORTABLE_TEST_ASSERT(context, ReadDriverExact(*driver.mpDriver, received, length));
		AT_PORTABLE_TEST_ASSERT(context, std::equal(expected, expected + length, received));
	}
	return true;
}

bool ATTestAltirraModemTCPInboundIPv6(ATPortableTestContext& context) {
	SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer;
	ModemCallback callback;
	DriverLease driver;
	uint16 port;
	AT_PORTABLE_TEST_ASSERT(context, StartInbound(driver, callback, peer, port, false, ATSocketAddressType::IPv6));
	VDStringA address;
	uint32 peerPort;
	AT_PORTABLE_TEST_ASSERT(context, driver->GetLastIncomingAddress(address, peerPort));
	AT_PORTABLE_TEST_ASSERT(context, address == "::1" && peerPort == peer.ClientLocalAddress().mPort);
	const uint8 value = '6';
	AT_PORTABLE_TEST_ASSERT(context, peer.SendClient(&value, 1));
	uint8 received;
	AT_PORTABLE_TEST_ASSERT(context, ReadDriverExact(*driver.mpDriver, &received, 1) && received == value);
	return true;
}

bool ATTestAltirraModemTCPListenConflict(ATPortableTestContext& context) {
	SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer;
	// Reserve the same wildcard endpoint that the modem binds on both hosts.
	AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener(ATSocketAddressType::IPv4, true));
	ModemCallback callback;
	DriverLease driver;
	AT_PORTABLE_TEST_ASSERT(context, driver->Init(nullptr, nullptr, peer.mpListener->GetLocalAddress().mPort, false, &callback));
	AT_PORTABLE_TEST_ASSERT(context, callback.Wait([](const auto& cb) {
		return cb.HasEvent(kATModemPhase_Listen, kATModemEvent_GenericError)
			|| cb.HasEvent(kATModemPhase_Listen, kATModemEvent_LineInUse);
	}));
	return true;
}

bool ATTestAltirraModemTCPLogging(ATPortableTestContext& context) {
	SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	ModemCallback callback;
	DriverLease driver;
	ATRS232Config config;
	AT_PORTABLE_TEST_ASSERT(context, InitOutbound(*driver.mpDriver, callback, "127.0.0.1", peer.mpListener->GetLocalAddress().mPort, config));
	AT_PORTABLE_TEST_ASSERT(context, callback.Wait([](const auto& cb) { return cb.HasEvent(kATModemPhase_Connected, kATModemEvent_Connected); }));
	driver->SetLoggingEnabled(true);
	const uint8 request[] = { 0xFF, 0xFD, 66 };
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(request, sizeof request));
	const uint8 response[] = { 0xFF, 0xFC, 66 };
	uint8 received[sizeof response];
	AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, true, received, sizeof received));
	AT_PORTABLE_TEST_ASSERT(context, std::equal(std::begin(response), std::end(response), received));
	AT_PORTABLE_TEST_ASSERT(context, callback.Wait([](const auto& cb) { return std::find(cb.mReadSizes.begin(), cb.mReadSizes.end(), 0) != cb.mReadSizes.end(); }));
	VDStringA messages;
	AT_PORTABLE_TEST_ASSERT(context, driver->ReadLogMessages(messages));
	AT_PORTABLE_TEST_ASSERT(context, std::strstr(messages.c_str(), "Received DO 66") && std::strstr(messages.c_str(), "Sending  WONT 66"));
	AT_PORTABLE_TEST_ASSERT(context, !driver->ReadLogMessages(messages) && messages.empty());
	driver->SetLoggingEnabled(false);
	const uint8 quiet[] = { 0xFF, 0xFD, 67, 'Q' };
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(quiet, sizeof quiet));
	AT_PORTABLE_TEST_ASSERT(context, ReadDriverExact(*driver.mpDriver, received, 1) && received[0] == 'Q');
	AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, true, received, 3) && received[0] == 0xFF && received[1] == 0xFC && received[2] == 67);
	AT_PORTABLE_TEST_ASSERT(context, !driver->ReadLogMessages(messages));
	return true;
}

bool ATTestAltirraModemTCPLocalhostLookup(ATPortableTestContext& context) {
	SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	ModemCallback callback;
	DriverLease driver;
	ATRS232Config config;
	config.mbTelnetEmulation = false;
	AT_PORTABLE_TEST_ASSERT(context, InitOutbound(*driver.mpDriver, callback, "localhost", peer.mpListener->GetLocalAddress().mPort, config));
	AT_PORTABLE_TEST_ASSERT(context, callback.Wait([](const auto& cb) { return cb.HasEvent(kATModemPhase_Connected, kATModemEvent_Connected); }));
	const uint8 value = 'L';
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(&value, 1));
	uint8 received;
	AT_PORTABLE_TEST_ASSERT(context, ReadDriverExact(*driver.mpDriver, &received, 1) && received == value);
	return true;
}

bool ATTestAltirraModemTCPListenerRestart(ATPortableTestContext& context) {
	SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer firstPeer, secondPeer;
	ModemCallback callback;
	DriverLease driver;
	uint16 port;
	AT_PORTABLE_TEST_ASSERT(context, StartInbound(driver, callback, firstPeer, port));
	const uint8 first = '1';
	AT_PORTABLE_TEST_ASSERT(context, firstPeer.SendClient(&first, 1));
	uint8 received;
	AT_PORTABLE_TEST_ASSERT(context, ReadDriverExact(*driver.mpDriver, &received, 1) && received == first);
	driver->Shutdown();
	// The old remote endpoint stays alive: returning to listen must not depend
	// on that peer completing its side of the previous TCP close handshake.
	ATRS232Config config;
	config.mbTelnetEmulation = false;
	config.mbListenForIPv6 = false;
	driver->SetConfig(config);
	const uint32 eventStart = (uint32)callback.Events().size();
	AT_PORTABLE_TEST_ASSERT(context, driver->Init(nullptr, nullptr, port, false, &callback));
	// Init acknowledges worker startup before bind/listen. Retry the client
	// while the same listener starts; a bind error is a separate failure.
	bool connected = false;
	for (unsigned attempt = 0; attempt < 8 && !connected; ++attempt) {
		AT_PORTABLE_TEST_ASSERT(context, !callback.HasEventAfter(eventStart, kATModemPhase_Listen, kATModemEvent_GenericError));
		AT_PORTABLE_TEST_ASSERT(context, !callback.HasEventAfter(eventStart, kATModemPhase_Listen, kATModemEvent_LineInUse));
		connected = secondPeer.Connect(ATSocketAddressType::IPv4, port, 250);
		if (!connected)
			std::this_thread::sleep_for(2ms);
	}
	AT_PORTABLE_TEST_ASSERT(context, !callback.HasEventAfter(eventStart, kATModemPhase_Listen, kATModemEvent_GenericError));
	AT_PORTABLE_TEST_ASSERT(context, connected);
	AT_PORTABLE_TEST_ASSERT(context, callback.Wait([eventStart](const auto& cb) { return cb.HasEventAfter(eventStart, kATModemPhase_Connected, kATModemEvent_Connected); }));
	const uint8 second = '2';
	AT_PORTABLE_TEST_ASSERT(context, secondPeer.SendClient(&second, 1));
	AT_PORTABLE_TEST_ASSERT(context, ReadDriverExact(*driver.mpDriver, &received, 1) && received == second);
	return true;
}
