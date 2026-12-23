#include <at/attest/portabletest.h>
#include "mpp1000eportablefixture.h"
#include "modemtcptestpeer.h"
using namespace MPP1000EPortable;
using namespace ModemTCPPortable;
namespace {
	bool Incoming(Machine& f,NativePeer& peer,uint16 port) {
		const uint64 start=f.Time();
		auto failed=[&](const char *stage) { std::fprintf(stderr,"FAILED: MPP-1000E %s on port %u: %s; PIA=%02X, ring=%u; model cycles %llu\n",stage,unsigned(port),f.indicators.value.c_str(),unsigned(f.Mem(0xD300)),unsigned(f.Ring()),(unsigned long long)(f.Time()-start)); return false; };
		if (!f.Wait([&] { return peer.Connect(ATSocketAddressType::IPv4,port,100); })) return failed("TCP connect");
		if (!f.Wait([&] { return f.Ring() || f.Carrier(); })) return failed("ring indication");
		f.Hook(true); return f.Wait([&] { return f.Carrier() && f.indicators.value.find("Connected")!=std::string::npos; }) || failed("carrier");
	}
	bool ReadByte(NativePeer& peer,uint8 expected,bool server=false) { uint8 value=0; return ReadNativeExact(peer,server,&value,1) && value==expected; }
}
bool ATTestAltirraMPP1000ENetworkReceive(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); const uint8 bytes[]={0,0xA6,0xFF}; AT_PORTABLE_TEST_ASSERT(context,peer.SendClient(bytes,3) && f.Receive(3)==Bytes({0,0xA6,0xFF}) && f.validFrames); return true;
}
bool ATTestAltirraMPP1000ENetworkTransmit(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); for (uint8 c:{uint8(0),uint8(0xA6),uint8(0xFF)}) { f.Transmit(c); AT_PORTABLE_TEST_ASSERT(context,ReadByte(peer,c)); } return true;
}
bool ATTestAltirraMPP1000ENetworkBadStop(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.Transmit(0xA6,5966,false); AT_PORTABLE_TEST_ASSERT(context,!peer.WaitForClientRead(100)); f.Transmit(0x37); AT_PORTABLE_TEST_ASSERT(context,ReadByte(peer,0x37)); return true;
}
bool ATTestAltirraMPP1000ENetworkFalseStart(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.TX(false); f.Run(1491); f.TX(true); f.Run(70000); AT_PORTABLE_TEST_ASSERT(context,!peer.WaitForClientRead(100)); f.Transmit(0xA6); AT_PORTABLE_TEST_ASSERT(context,ReadByte(peer,0xA6)); return true;
}
bool ATTestAltirraMPP1000ENetworkStartBoundary(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.TX(false); f.Run(2982); f.TX(true); f.Run(70000); AT_PORTABLE_TEST_ASSERT(context,!peer.WaitForClientRead(100));
	f.TX(false); f.Run(2984); f.TX(true); f.Run(70000); AT_PORTABLE_TEST_ASSERT(context,ReadByte(peer,0xFF)); return true;
}
bool ATTestAltirraMPP1000ENetworkClockRate(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized);
	for (bool changeClock:{false,true}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port),true,false,!changeClock); NativePeer peer;
		AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); if (changeClock) { f.PAL(true); f.device->ColdReset(); peer.Close(); AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); }
		const uint8 value=1; AT_PORTABLE_TEST_ASSERT(context,peer.SendClient(&value,1) && f.Wait([&] { return !f.RX(); },3000,1)); f.Run(5910); AT_PORTABLE_TEST_ASSERT(context,!f.RX()); f.Run(1); AT_PORTABLE_TEST_ASSERT(context,f.RX()); f.Run(10*5911);
		f.Transmit(0xA6,5911); AT_PORTABLE_TEST_ASSERT(context,ReadByte(peer,0xA6));
	} return true;
}
bool ATTestAltirraMPP1000ENetworkInitialHook(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port),true,true); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.Transmit(0xA6); AT_PORTABLE_TEST_ASSERT(context,ReadByte(peer,0xA6)); return true;
}
bool ATTestAltirraMPP1000ENetworkColdResetHook(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.device->ColdReset(); peer.Close(); AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); return true;
}
bool ATTestAltirraMPP1000ENetworkReinitialize(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.Stop(); peer.Close(); f.Restart(); AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); const uint8 value=0xA6; AT_PORTABLE_TEST_ASSERT(context,peer.SendClient(&value,1) && f.Receive(1)==Bytes{value} && f.validFrames); return true;
}
bool ATTestAltirraMPP1000ENetworkInitIdempotent(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer; f.device->Init();
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); return true;
}
bool ATTestAltirraMPP1000ENetworkResetTransmit(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.TX(false); f.Run(4*5966); f.device->ColdReset(); f.Run(10*5966); AT_PORTABLE_TEST_ASSERT(context,!peer.WaitForClientRead(100)); peer.Close(); f.TX(true); AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.Transmit(0xA6); AT_PORTABLE_TEST_ASSERT(context,ReadByte(peer,0xA6)); return true;
}
bool ATTestAltirraMPP1000ENetworkResetReceive(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); const uint8 value=0; AT_PORTABLE_TEST_ASSERT(context,peer.SendClient(&value,1) && f.Wait([&] { return !f.RX(); },3000,1)); f.Run(3*5966); f.device->ColdReset(); AT_PORTABLE_TEST_ASSERT(context,f.RX()); f.Run(20*5966); AT_PORTABLE_TEST_ASSERT(context,f.RX()); return true;
}
bool ATTestAltirraMPP1000ENetworkRing(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { return peer.Connect(ATSocketAddressType::IPv4,port,100); }) && f.Wait([&] { return f.Ring(); })); AT_PORTABLE_TEST_ASSERT(context,!f.Carrier() && f.host->mMachine.mChips.Trigger(0)==1); f.Run(1789772); AT_PORTABLE_TEST_ASSERT(context,f.Ring()); f.Hook(true); AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { return f.Carrier() && !f.Ring(); })); return true;
}
bool ATTestAltirraMPP1000ENetworkHangup(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.Hook(false); AT_PORTABLE_TEST_ASSERT(context,!f.Carrier() && !f.Ring() && f.RX()); return true;
}
bool ATTestAltirraMPP1000ENetworkQueuedShutdown(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port) && peer.SendClient("queued",6) && f.wake.tryWait(3000)); f.Stop(); f.device=nullptr; f.Run(1000000); f.Hook(false); f.TX(false);
	AT_PORTABLE_TEST_ASSERT(context,(f.Mem(0xD300)&0xA0)==0xA0 && !f.Ring() && !f.audio.tap && f.indicators.cleared && !f.indicators.wrongThread); return true;
}
bool ATTestAltirraMPP1000ENetworkPulseDial(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,peer.MakeListener()); auto settings=Settings(); const auto service=std::to_wstring(peer.mpListener->GetLocalAddress().mPort); settings.SetString("dialaddr",L"127.0.0.1"); settings.SetString("dialsvc",service.c_str()); Machine f(settings); f.Hook(true);
	for (unsigned pulse=0;pulse<2;++pulse) { f.Hook(false); f.Run(107386); f.Hook(true); f.Run(71591); } f.Run(3000000); AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { return f.Carrier() && f.indicators.value.find("Connected")!=std::string::npos; }) && peer.EnsureServer());
	f.Transmit(0xA6); AT_PORTABLE_TEST_ASSERT(context,ReadByte(peer,0xA6,true)); return true;
}
