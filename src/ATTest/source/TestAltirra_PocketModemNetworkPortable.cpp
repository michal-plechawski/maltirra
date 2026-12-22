#include <at/attest/portabletest.h>
#include "pocketmodemportablefixture.h"
#include "modemtcptestpeer.h"
using namespace PocketModemPortable;
using namespace ModemTCPPortable;
namespace {
	bool Incoming(Machine& f,NativePeer& peer,uint16 port) {
		const uint64 start=f.Time();
		auto failed=[&](const char *stage) { std::fprintf(stderr,"FAILED: Pocket Modem %s on port %u: %s; model cycles %llu\n",stage,unsigned(port),f.indicators.value.c_str(),(unsigned long long)(f.Time()-start)); return false; };
		if (!f.Wait([&] { return peer.Connect(ATSocketAddressType::IPv4,port,100); })) return failed("TCP connect");
		if (!f.Wait([&] { return f.indicators.value.find("Incoming connection")!=std::string::npos; })) return failed("ring indication");
		f.Shift(7); return f.Wait([&] { return f.Carrier(); }) || failed("carrier");
	}
	bool ReadByte(NativePeer& peer,uint8 expected,bool server=false) {
		uint8 value=0; return ReadNativeExact(peer,server,&value,1) && value==expected;
	}
	Bytes Receive(Machine& f,unsigned count,uint32 cyclesPerBit=5966) {
		f.ReceiveClock(cyclesPerBit); Bytes result;
		f.Wait([&] { auto bytes=f.Collect(10000); result.insert(result.end(),bytes.begin(),bytes.end()); return result.size()>=count; }); return result;
	}
}
bool ATTestAltirraPocketModemNetworkReceive(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); const uint8 bytes[]={0,0xA6,0xFF}; AT_PORTABLE_TEST_ASSERT(context,peer.SendClient(bytes,3) && Receive(f,3)==Bytes({0,0xA6,0xFF})); return true;
}
bool ATTestAltirraPocketModemNetworkTransmit(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); for (uint8 c:{uint8(0),uint8(0xA6),uint8(0xFF)}) { f.Send(c); AT_PORTABLE_TEST_ASSERT(context,ReadByte(peer,c)); } return true;
}
bool ATTestAltirraPocketModemNetworkBaudRates(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port));
	for (uint32 cyclesPerBit:{16271U,8523U,5966U,3580U}) { f.Send(0xA6,cyclesPerBit); AT_PORTABLE_TEST_ASSERT(context,ReadByte(peer,0xA6)); const uint8 bytes[]={0,0xA6,0xFF}; AT_PORTABLE_TEST_ASSERT(context,peer.SendClient(bytes,3) && Receive(f,3,cyclesPerBit)==Bytes({0,0xA6,0xFF})); } return true;
}
bool ATTestAltirraPocketModemNetworkRateBounds(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); for (uint32 cpb:{0U,2999U,3000U,3400U,3760U,5665U,6266U,8095U,8951U,15456U,17086U,100000U}) f.Send(0xA6,cpb);
	AT_PORTABLE_TEST_ASSERT(context,!peer.WaitForClientRead(100)); for (uint32 cpb:{3401U,3759U,5666U,6265U,8096U,8950U,15457U,17085U}) { f.Send(0xA6,cpb); AT_PORTABLE_TEST_ASSERT(context,ReadByte(peer,0xA6)); } return true;
}
bool ATTestAltirraPocketModemNetworkModes(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized);
	for (unsigned word=0;word<16;++word) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.Shift(uint8(word));
		if (!(word&2)) { AT_PORTABLE_TEST_ASSERT(context,!f.Carrier()); continue; }
		AT_PORTABLE_TEST_ASSERT(context,f.Carrier()); f.Send(0xA6); if (word&1) AT_PORTABLE_TEST_ASSERT(context,ReadByte(peer,0xA6)); else AT_PORTABLE_TEST_ASSERT(context,!peer.WaitForClientRead(50));
	} return true;
}
bool ATTestAltirraPocketModemNetworkModeTiming(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized);
	for (uint32 delay:{44801U,44802U,119472U,119473U}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.Shift(0,4,delay); AT_PORTABLE_TEST_ASSERT(context,f.Carrier()==(delay<44802 || delay>119472)); } return true;
}
bool ATTestAltirraPocketModemNetworkPartialMode(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.Shift(0,3); AT_PORTABLE_TEST_ASSERT(context,f.Carrier()); f.Shift(0,1); AT_PORTABLE_TEST_ASSERT(context,!f.Carrier()); return true;
}
bool ATTestAltirraPocketModemNetworkReceiveGate(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.Shift(6); f.ReceiveClock(); const uint8 value=0xA6; AT_PORTABLE_TEST_ASSERT(context,peer.SendClient(&value,1)); f.Run(200000); AT_PORTABLE_TEST_ASSERT(context,f.Collect(200000).empty()); f.Shift(7); AT_PORTABLE_TEST_ASSERT(context,Receive(f,1)==Bytes{value}); return true;
}
bool ATTestAltirraPocketModemNetworkColdReset(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.device->ColdReset(); peer.Close(); AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); const uint8 value=0xA6; AT_PORTABLE_TEST_ASSERT(context,peer.SendClient(&value,1) && Receive(f,1)==Bytes{value}); return true;
}
bool ATTestAltirraPocketModemNetworkRing(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { return peer.Connect(ATSocketAddressType::IPv4,port,100); }) && f.Wait([&] { return f.indicators.value.find("Incoming connection")!=std::string::npos; }));
	for (bool high:{false,true,false,true}) { f.Run(1500*114); AT_PORTABLE_TEST_ASSERT(context,f.LineHigh(false)==high); }
	f.Shift(7); AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { return f.Carrier(); }) && f.LineHigh(false)); return true;
}
bool ATTestAltirraPocketModemNetworkPulseDial(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,peer.MakeListener()); auto settings=Settings(); const auto service=std::to_wstring(peer.mpListener->GetLocalAddress().mPort); settings.SetString("dialaddr",L"127.0.0.1"); settings.SetString("dialsvc",service.c_str()); Machine f(settings);
	f.Shift(0x0B); f.Pulse(); f.Command(false); f.Run(31400*114+114); AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { return f.Carrier(); }) && peer.EnsureServer()); f.Send(0xA6); AT_PORTABLE_TEST_ASSERT(context,ReadByte(peer,0xA6,true)); return true;
}
bool ATTestAltirraPocketModemNetworkInitIdempotent(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer; f.device->Init();
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); return true;
}
bool ATTestAltirraPocketModemNetworkInitialAnswerMode(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { return peer.Connect(ATSocketAddressType::IPv4,port,100); }) && f.Wait([&] { return f.indicators.value.find("Incoming connection")!=std::string::npos; }));
	f.Shift(3); AT_PORTABLE_TEST_ASSERT(context,!f.Carrier()); f.Shift(0); peer.Close(); AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); return true;
}
bool ATTestAltirraPocketModemNetworkSIOIdempotent(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.Bind(*f.device); AT_PORTABLE_TEST_ASSERT(context,f.Carrier()); f.Send(0xA6); AT_PORTABLE_TEST_ASSERT(context,ReadByte(peer,0xA6)); return true;
}
bool ATTestAltirraPocketModemNetworkPulseDeadline(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,peer.MakeListener()); auto settings=Settings(); const auto service=std::to_wstring(peer.mpListener->GetLocalAddress().mPort); settings.SetString("dialaddr",L"127.0.0.1"); settings.SetString("dialsvc",service.c_str()); Machine f(settings);
	f.Shift(0x0B); f.Pulse(); f.Run(15700*114); f.Pulse(); f.Run(31399*114); AT_PORTABLE_TEST_ASSERT(context,!peer.mpListener->GetSocketStatus().mbCanAccept && !f.Carrier());
	f.Run(114); AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { return f.Carrier(); }) && peer.EnsureServer()); return true;
}
bool ATTestAltirraPocketModemNetworkHangupCancelsDial(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); NativePeer proxy,peer; AT_PORTABLE_TEST_ASSERT(context,proxy.MakeListener()); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); auto settings=Settings(port); const auto service=std::to_wstring(proxy.mpListener->GetLocalAddress().mPort); settings.SetString("dialaddr",L"127.0.0.1"); settings.SetString("dialsvc",service.c_str()); Machine f(settings);
	f.Shift(0x0B); f.Pulse(); f.Shift(0); AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.Run(4000000); AT_PORTABLE_TEST_ASSERT(context,f.Carrier() && !proxy.mpListener->GetSocketStatus().mbCanAccept);
	f.Send(0xA6); AT_PORTABLE_TEST_ASSERT(context,ReadByte(peer,0xA6)); return true;
}
bool ATTestAltirraPocketModemNetworkRingSchedulerOwnership(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f; f.Stop(); NativePeer peer;
	auto slow=std::make_unique<ATScheduler>(); slow->SetRate(VDFraction(17897725,1140)); g_ATDeviceDefPocketModem.mpFactoryFn(Settings(port),~f.device); f.device->SetManager(&f.manager); f.Bind(*f.device,slow.get()); f.device->Init(); f.device->ColdReset();
	AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { return peer.Connect(ATSocketAddressType::IPv4,port,100); }));
	AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { for (unsigned i=0;i<100;++i) ATSCHEDULER_ADVANCE(slow.get()); return f.indicators.value.find("Incoming connection")!=std::string::npos; }));
	f.device->Shutdown(); f.device=nullptr; slow.reset(); Counter counter; f.Fast().AddEvent(10,&counter,1); f.Run(11); AT_PORTABLE_TEST_ASSERT(context,counter.calls==1 && f.indicators.cleared); return true;
}
bool ATTestAltirraPocketModemNetworkQueuedShutdown(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port) && peer.SendClient("queued",6) && f.wake.tryWait(3000)); f.Stop(); f.device=nullptr; f.Run(4000000); f.Command(true); f.Motor(true);
	AT_PORTABLE_TEST_ASSERT(context,f.Carrier() && f.LineHigh(false) && f.indicators.cleared && !f.indicators.wrongThread); return true;
}
