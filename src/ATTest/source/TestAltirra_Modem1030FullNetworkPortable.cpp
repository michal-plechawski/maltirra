#include <cstdio>
#include <at/attest/portabletest.h>
#include "modem1030fullportablefixture.h"
#include "modemtcptestpeer.h"
using namespace Modem1030FullPortable;
using namespace ModemTCPPortable;
namespace {
	ATPropertySet Settings(uint16 port=0) {
		ATPropertySet settings; settings.SetUint32("port",port); settings.SetBool("ipv6",false); settings.SetBool("telnet",false); settings.SetString("netmode",L"none"); return settings;
	}
	bool Incoming(Machine& machine,NativePeer& peer,uint16 port) {
		const uint64 start=machine.Time();
		machine.Hook(false); machine.WatchPort();
		if (!machine.Wait([&] { return peer.Connect(ATSocketAddressType::IPv4,port,100); })) {
			std::fprintf(stderr,"FAILED: full modem %u incoming connect on port %u: %s\n",machine.is835 ? 835U : 1030U,unsigned(port),machine.indicators.value.c_str());
			return false;
		}
		machine.Run(100000); machine.Hook(true);
		if (!machine.Wait([&] { return !(machine.State().m8048.mReg[0][2]&0x40); })) {
			const auto state=machine.State().m8048;
			std::fprintf(stderr,"FAILED: full modem %u incoming carrier on port %u: %s; P1 $%02X P2 $%02X R2 $%02X PC $%03X; model cycles %llu\n",machine.is835 ? 835U : 1030U,unsigned(port),machine.indicators.value.c_str(),unsigned(state.mP1),unsigned(state.mP2),unsigned(state.mReg[0][2]),unsigned(state.mPC),(unsigned long long)(machine.Time()-start));
			return false;
		}
		machine.Ports(uint8(machine.IdleP1()|(machine.is835 ? 0 : 0x80)),uint8((machine.IdleP2()|(machine.is835 ? 8 : 0))&0xDF));
		return true;
	}
}
bool ATTestAltirraModem1030FullNetworkReceive(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized);
	for (bool is835:{false,true}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(is835,false,Settings(port)); NativePeer peer;
		AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.Execute(ReceiveModem(3)); f.Run(2000);
		const uint8 bytes[]={0,0xA6,0xFF}; AT_PORTABLE_TEST_ASSERT(context,peer.SendClient(bytes,sizeof bytes));
		AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { return f.State().m8048.mReg[0][3]==0xA6; }));
		for (unsigned i=0;i<3;++i) AT_PORTABLE_TEST_ASSERT(context,f.RAM(uint8(0x30+i))==bytes[i]);
		AT_PORTABLE_TEST_ASSERT(context,!f.indicators.wrongThread);
	}
	return true;
}
bool ATTestAltirraModem1030FullNetworkTransmit(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized);
	for (bool is835:{false,true}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(is835,false,Settings(port)); NativePeer peer;
		AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port));
		for (uint8 byte:{uint8(0),uint8(0xA6),uint8(0xFF)}) { f.Execute(Transmit(is835,false,byte)); f.Run(90000); uint8 received=0;
			AT_PORTABLE_TEST_ASSERT(context,ReadNativeExact(peer,false,&received,1) && received==byte);
		}
	}
	return true;
}
bool ATTestAltirraModem1030FullNetworkBadStop(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized);
	for (bool is835:{false,true}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(is835,false,Settings(port)); NativePeer peer;
		AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.Execute(Transmit(is835,false,0xA6,false)); f.Run(90000);
		AT_PORTABLE_TEST_ASSERT(context,!peer.WaitForClientRead(100)); f.Execute(Transmit(is835,false,0x37)); f.Run(90000); uint8 received=0;
		AT_PORTABLE_TEST_ASSERT(context,ReadNativeExact(peer,false,&received,1) && received==0x37);
	}
	return true;
}
bool ATTestAltirraModem1030FullNetworkShortStart(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized);
	for (bool is835:{false,true}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(is835,false,Settings(port)); NativePeer peer;
		AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); const auto state=f.State();
		f.Ports(state.m8048.mP1,uint8(state.m8048.mP2&0x7F)); f.Run(1000); f.Ports(state.m8048.mP1,state.m8048.mP2); f.Run(90000);
		AT_PORTABLE_TEST_ASSERT(context,!peer.WaitForClientRead(100)); f.Execute(Transmit(is835,false,0x5A)); f.Run(90000); uint8 received=0;
		AT_PORTABLE_TEST_ASSERT(context,ReadNativeExact(peer,false,&received,1) && received==0x5A);
	}
	return true;
}
bool ATTestAltirraModem1030FullNetworkHangup(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized);
	for (bool is835:{false,true}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(is835,false,Settings(port)); NativePeer peer;
		AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.Hook(false);
		AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { return (f.State().m8048.mReg[0][2]&0x40)!=0; }));
	}
	return true;
}
bool ATTestAltirraModem1030FullNetworkQueuedShutdown(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized);
	for (bool is835:{false,true}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(is835,false,Settings(port)); NativePeer peer;
		AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port) && peer.SendClient("queued",6) && f.wake.tryWait(3000));
		f.Stop(); f.device=nullptr; f.dispatcher.RunCallbacks(); f.Run(100000); f.Command(true); f.Command(false); AT_PORTABLE_TEST_ASSERT(context,!f.audio.tap && f.indicators.cleared);
	}
	return true;
}
bool ATTestAltirraModem1030FullNetworkPulseDial(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized);
	for (bool is835:{false,true}) { NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,peer.MakeListener()); auto settings=Settings(); const auto service=std::to_wstring(peer.mpListener->GetLocalAddress().mPort);
		settings.SetString("dialaddr",L"127.0.0.1"); settings.SetString("dialsvc",service.c_str()); Machine f(is835,false,settings); f.WatchPort(); f.Hook(true);
		for (unsigned pulse=0;pulse<2;++pulse) { f.Hook(false); f.Run(107386); f.Hook(true); f.Run(71591); } f.Run(7159090);
		AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { return !(f.State().m8048.mReg[0][2]&0x40); }) && peer.EnsureServer());
		f.Execute(Transmit(is835,false,0xA6)); f.Run(90000); uint8 received=0; AT_PORTABLE_TEST_ASSERT(context,ReadNativeExact(peer,true,&received,1) && received==0xA6);
	}
	return true;
}
bool ATTestAltirraModem1030FullNetworkColdReset(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized);
	for (bool is835:{false,true}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(is835,false,Settings(port)); NativePeer peer;
		f.device->PeripheralColdReset(); f.Run(1000);
		AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port));
		f.Execute(ReceiveModem()); f.Run(2000); const uint8 byte=0xA6; AT_PORTABLE_TEST_ASSERT(context,peer.SendClient(&byte,1));
		AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { return f.State().m8048.mReg[0][3]==0xA6; }) && f.RAM(0x30)==byte);
	}
	return true;
}
