// Functional custom-device transport contracts, using controlled streams and localhost.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <future>
#include <mutex>
#include <thread>
#include <vector>
#include <vd2/system/VDString.h>
#include <at/atcore/timerservice.h>
#include <at/attest/portabletest.h>
#include <customdevicenetwork.h>
#include "modemtcptestpeer.h"

namespace {
using namespace std::chrono_literals;
class Timer final : public IATTimerService {
public:
	void Request(uint64 *token, float delay, vdfunction<void()> fn) override {
		std::lock_guard lock(mutex); *token=++sequence; current=*token; seconds=delay; callback=std::move(fn);
	}
	void Cancel(uint64 *token) override {
		vdfunction<void()> retired;
		{ std::lock_guard lock(mutex); if(token && *token==current) { current=0; retired=std::move(callback); } if(token) *token=0; }
	}
	bool Pending() { std::lock_guard lock(mutex); return callback!=nullptr; }
	void Fire() { vdfunction<void()> fn; { std::lock_guard lock(mutex); fn=std::move(callback); current=0; } if(fn) fn(); }
	std::mutex mutex;
	uint64 sequence=0, current=0;
	float seconds=0;
	vdfunction<void()> callback;
};

class Stream final : public vdrefcounted<IATStreamSocket> {
public:
	Stream() { status.mbCanWrite=true; }
	void SetOnEvent(IATAsyncDispatcher *,vdfunction<void(const ATSocketStatus&)> fn,bool ready) override {
		std::lock_guard lock(mutex); event=std::move(fn); if(ready && event) { auto copy=event; copy(status); }
	}
	ATSocketStatus GetSocketStatus() const override { std::lock_guard lock(mutex); return status; }
	void CloseSocket(bool) override { std::lock_guard lock(mutex); ++closes; status.mbClosed=true; }
	void PollSocket() override { std::lock_guard lock(mutex); if(event) { auto copy=event; copy(status); } }
	ATSocketAddress GetLocalAddress() const override { return ATSocketAddress::CreateLocalhostIPv4(1234); }
	ATSocketAddress GetRemoteAddress() const override { return ATSocketAddress::CreateLocalhostIPv4(4321); }
	sint32 Recv(void *data,uint32 len) override {
		std::lock_guard lock(mutex); ++reads;
		if(status.mbClosed) return -1;
		const uint32 n=std::min<uint32>({len,(uint32)input.size(),3});
		if(n) { memcpy(data,input.data(),n); input.erase(input.begin(),input.begin()+n); }
		status.mbCanRead=!input.empty(); return n;
	}
	sint32 Send(const void *data,uint32 len) override {
		std::lock_guard lock(mutex); ++writes;
		if(status.mbClosed) return -1;
		if(blockWrites) return 0;
		const uint32 n=std::min<uint32>(len,5); auto *p=(const uint8 *)data; output.insert(output.end(),p,p+n); return n;
	}
	void ShutdownSocket(bool,bool) override { CloseSocket(true); PollSocket(); }
	void Input(const std::vector<uint8>& data) { { std::lock_guard lock(mutex); input.insert(input.end(),data.begin(),data.end()); status.mbCanRead=!input.empty(); } PollSocket(); }
	void Closed() { CloseSocket(true); PollSocket(); }
	bool HasCallback() { std::lock_guard lock(mutex); return event!=nullptr; }
	mutable std::recursive_mutex mutex;
	ATSocketStatus status {};
	vdfunction<void(const ATSocketStatus&)> event;
	std::vector<uint8> input,output;
	std::atomic<unsigned> reads=0,writes=0;
	unsigned closes=0;
	bool blockWrites=false;
};

struct Fixture {
	Timer timer;
	std::vector<vdrefptr<Stream>> sockets;
	std::atomic<unsigned> notifications=0;
	unsigned connects=0;
	ATSocketAddress address {};
	vdrefptr<IATDeviceCustomNetworkEngine> engine;
	void Start(bool noFirstSocket=false,bool connecting=false) {
		engine=ATCreateDeviceCustomNetworkEngine(4321,timer,[this] { ++notifications; },
			[this,noFirstSocket,connecting](const ATSocketAddress& addr) -> vdrefptr<IATStreamSocket> {
				address=addr; if(!connects++ && noFirstSocket) return nullptr;
				vdrefptr<Stream> socket(new Stream); socket->status.mbConnecting=connecting; sockets.push_back(socket); return socket;
			});
	}
	~Fixture() { if(engine) engine->Shutdown(); }
};

template<class F> bool Wait(F&& fn) {
	const auto deadline=std::chrono::steady_clock::now()+3s;
	while(!fn()) { if(std::chrono::steady_clock::now()>=deadline) return false; std::this_thread::sleep_for(1ms); }
	return true;
}

template<class T> T Finish(std::future<T>& result) {
	if(result.wait_for(3s)!=std::future_status::ready) { std::fprintf(stderr,"Custom transport operation did not terminate.\n"); std::abort(); }
	return result.get();
}

struct EngineScope {
	vdrefptr<IATDeviceCustomNetworkEngine> engine;
	~EngineScope() { if(engine) engine->Shutdown(); }
};
}

bool ATTestAltirraCustomNetworkRestore(ATPortableTestContext& context) {
	Fixture f; f.Start();
	AT_PORTABLE_TEST_ASSERT(context, f.address.mType==ATSocketAddressType::IPv4 && f.address.mIPv4Address==0x7F000001 && f.address.mPort==4321);
	AT_PORTABLE_TEST_ASSERT(context, f.engine->IsConnected() && f.engine->WaitForFirstConnectionAttempt());
	uint8 byte=1;
	AT_PORTABLE_TEST_ASSERT(context, !f.engine->Send(&byte,1) && !f.engine->Recv(&byte,1));
	AT_PORTABLE_TEST_ASSERT(context, f.engine->Restore() && !f.engine->Restore());
	AT_PORTABLE_TEST_ASSERT(context, f.notifications==1);
	return true;
}

bool ATTestAltirraCustomNetworkPartialTransfers(ATPortableTestContext& context) {
	Fixture f; f.Start(); f.engine->Restore();
	std::vector<uint8> expected(97),actual(97);
	for(size_t i=0;i<expected.size();++i) expected[i]=(uint8)(i*37+11);
	AT_PORTABLE_TEST_ASSERT(context, f.engine->Send(expected.data(),(uint32)expected.size()) && f.sockets[0]->output==expected);
	f.sockets[0]->Input(expected);
	AT_PORTABLE_TEST_ASSERT(context, f.engine->Recv(actual.data(),(uint32)actual.size()) && actual==expected);
	AT_PORTABLE_TEST_ASSERT(context, f.engine->Send(nullptr,0) && f.engine->Recv(nullptr,0));
	return true;
}

bool ATTestAltirraCustomNetworkNotifications(ATPortableTestContext& context) {
	Fixture f; f.Start(); f.engine->Restore();
	const auto initial=f.notifications.load();
	AT_PORTABLE_TEST_ASSERT(context, f.engine->SetRecvNotifyEnabled());
	f.sockets[0]->Input({0x37}); f.sockets[0]->PollSocket();
	AT_PORTABLE_TEST_ASSERT(context, f.notifications==initial+1 && !f.engine->SetRecvNotifyEnabled());
	uint8 byte=0; AT_PORTABLE_TEST_ASSERT(context, f.engine->Recv(&byte,1) && byte==0x37);
	AT_PORTABLE_TEST_ASSERT(context, f.engine->SetRecvNotifyEnabled());
	f.sockets[0]->Input({0x68});
	AT_PORTABLE_TEST_ASSERT(context, f.notifications==initial+2);
	return true;
}

bool ATTestAltirraCustomNetworkReconnect(ATPortableTestContext& context) {
	Fixture f; f.Start(); f.engine->Restore(); auto old=f.sockets[0]; old->Closed();
	AT_PORTABLE_TEST_ASSERT(context, !f.engine->IsConnected() && !f.engine->Restore() && f.timer.Pending() && f.timer.seconds==1.0f);
	f.timer.Fire();
	AT_PORTABLE_TEST_ASSERT(context, f.connects==2 && f.engine->IsConnected() && f.engine->Restore() && !f.engine->Restore());
	AT_PORTABLE_TEST_ASSERT(context, !old->HasCallback());
	const auto notifications=f.notifications.load(); old->PollSocket();
	AT_PORTABLE_TEST_ASSERT(context, f.notifications==notifications);
	return true;
}

bool ATTestAltirraCustomNetworkFailedCreation(ATPortableTestContext& context) {
	Fixture f; f.Start(true);
	AT_PORTABLE_TEST_ASSERT(context, !f.engine->IsConnected() && f.timer.Pending());
	auto result=std::async(std::launch::async,[&] { return f.engine->WaitForFirstConnectionAttempt(); });
	const bool completed=result.wait_for(200ms)==std::future_status::ready;
	if(!completed) f.timer.Fire(); // release the original implementation's wait
	const bool connected=Finish(result);
	AT_PORTABLE_TEST_ASSERT(context, completed && !connected);
	f.timer.Fire();
	AT_PORTABLE_TEST_ASSERT(context, f.engine->IsConnected() && f.engine->Restore());
	return true;
}

bool ATTestAltirraCustomNetworkFailedConnection(ATPortableTestContext& context) {
	Fixture f; f.Start(); f.sockets[0]->Closed();
	AT_PORTABLE_TEST_ASSERT(context, !f.engine->WaitForFirstConnectionAttempt() && !f.engine->IsConnected());
	return true;
}

bool ATTestAltirraCustomNetworkShutdown(ATPortableTestContext& context) {
	Fixture f; f.Start(); f.engine->Restore(); auto socket=f.sockets[0]; socket->Closed();
	AT_PORTABLE_TEST_ASSERT(context, f.timer.Pending());
	f.engine->Shutdown(); f.engine->Shutdown();
	AT_PORTABLE_TEST_ASSERT(context, !f.timer.Pending() && !socket->HasCallback() && !f.engine->IsConnected() && !f.engine->Restore());
	const auto count=f.notifications.load(); f.timer.Fire(); socket->PollSocket();
	AT_PORTABLE_TEST_ASSERT(context, f.connects==1 && f.notifications==count);
	return true;
}

bool ATTestAltirraCustomNetworkShutdownWaiters(ATPortableTestContext& context) {
	{
		Fixture f; f.Start(); f.engine->Restore(); f.sockets[0]->blockWrites=true;
		uint8 sent=0x37,received=0;
		auto read=std::async(std::launch::async,[&] { return f.engine->Recv(&received,1); });
		auto write=std::async(std::launch::async,[&] { return f.engine->Send(&sent,1); });
		const bool waiting=Wait([&] { return f.sockets[0]->reads>0 && f.sockets[0]->writes>0; });
		f.engine->Shutdown();
		const bool readResult=Finish(read),writeResult=Finish(write);
		AT_PORTABLE_TEST_ASSERT(context, waiting && !readResult && !writeResult);
	}
	{
		Fixture f; f.Start(false,true);
		auto first=std::async(std::launch::async,[&] { return f.engine->WaitForFirstConnectionAttempt(); });
		AT_PORTABLE_TEST_ASSERT(context, first.wait_for(20ms)==std::future_status::timeout);
		f.engine->Shutdown();
		AT_PORTABLE_TEST_ASSERT(context, !Finish(first));
	}
	return true;
}

bool ATTestAltirraCustomNetworkShutdownFromNotification(ATPortableTestContext& context) {
	Timer timer; vdrefptr<Stream> socket(new Stream);
	vdrefptr<IATDeviceCustomNetworkEngine> engine;
	unsigned notifications=0; bool stop=false;
	engine=ATCreateDeviceCustomNetworkEngine(4321,timer,[&] {
		++notifications;
		if(stop) { engine->Shutdown(); engine=nullptr; }
	},[&](const ATSocketAddress&) -> vdrefptr<IATStreamSocket> { return socket; });
	EngineScope cleanup {engine};
	AT_PORTABLE_TEST_ASSERT(context, engine->Restore() && engine->SetRecvNotifyEnabled());
	cleanup.engine=nullptr; stop=true;
	socket->status.mbRemoteClosed=true;
	socket->Input({0x37});
	AT_PORTABLE_TEST_ASSERT(context, !engine && !socket->HasCallback() && !timer.Pending() && notifications==2);
	return true;
}

bool ATTestAltirraCustomNetworkNativeTransfer(ATPortableTestContext& context) {
	ModemTCPPortable::SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	ModemTCPPortable::NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	Timer timer; std::atomic<unsigned> notifications=0;
	EngineScope scope {ATCreateDeviceCustomNetworkEngine(peer.mpListener->GetLocalAddress().mPort,timer,[&] { ++notifications; })};
	auto& engine=*scope.engine;
	AT_PORTABLE_TEST_ASSERT(context, peer.EnsureServer());
	auto first=std::async(std::launch::async,[&] { return engine.WaitForFirstConnectionAttempt(); });
	AT_PORTABLE_TEST_ASSERT(context, Finish(first) && engine.Restore());
	std::vector<uint8> sent(32768),received(sent.size());
	for(size_t i=0;i<sent.size();++i) sent[i]=(uint8)(i*37+i/251+11);
	auto write=std::async(std::launch::async,[&] { return engine.Send(sent.data(),(uint32)sent.size()); });
	const bool peerReceived=ModemTCPPortable::ReadNativeExact(peer,true,received.data(),(uint32)received.size());
	if(!peerReceived) engine.Shutdown();
	const bool writeResult=Finish(write);
	AT_PORTABLE_TEST_ASSERT(context, peerReceived && writeResult && received==sent);
	std::fill(received.begin(),received.end(),0);
	auto read=std::async(std::launch::async,[&] { return engine.Recv(received.data(),(uint32)received.size()); });
	const bool peerSent=peer.SendServer(sent.data(),(uint32)sent.size());
	if(!peerSent) engine.Shutdown();
	const bool readResult=Finish(read);
	AT_PORTABLE_TEST_ASSERT(context, peerSent && readResult && received==sent && notifications>0);
	return true;
}

bool ATTestAltirraCustomNetworkNativeReconnect(ATPortableTestContext& context) {
	ModemTCPPortable::SocketSystemScope sockets;
	AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	ModemTCPPortable::NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	Timer timer;
	EngineScope scope {ATCreateDeviceCustomNetworkEngine(peer.mpListener->GetLocalAddress().mPort,timer,[] {})};
	auto& engine=*scope.engine;
	AT_PORTABLE_TEST_ASSERT(context, peer.EnsureServer() && Wait([&] { return engine.IsConnected(); }) && engine.Restore());
	peer.mpServer->SetOnEvent(nullptr,nullptr,false); peer.mpServer->CloseSocket(false); peer.mpServer=nullptr;
	AT_PORTABLE_TEST_ASSERT(context, Wait([&] { return timer.Pending() && !engine.IsConnected(); }));
	peer.mListenerStatus={}; timer.Fire();
	AT_PORTABLE_TEST_ASSERT(context, peer.EnsureServer() && Wait([&] { return engine.IsConnected(); }) && engine.Restore());
	const uint8 expected=0x68;
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(&expected,1));
	uint8 actual=0;
	auto read=std::async(std::launch::async,[&] { return engine.Recv(&actual,1); });
	AT_PORTABLE_TEST_ASSERT(context, Finish(read) && actual==expected);
	return true;
}
