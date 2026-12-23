#include <at/attest/portabletest.h>
#include "sx212portablefixture.h"
#include "modemtcptestpeer.h"
using namespace SX212Portable;
using namespace ModemTCPPortable;
namespace {
	ATPropertySet Network(uint16 port,uint32 baud=1200,bool raw=false) { auto settings=Settings(port,raw ? 2 : 0); settings.SetUint32("connect_rate",baud); return settings; }
	Bytes Drain(Machine& f,bool raw,uint32 cycles=1000000) { if (raw) return f.Collect(cycles); f.Run(cycles); return f.Get(256).second; }
	bool Write(Machine& f,const Bytes& bytes,bool raw,uint32 baud) {
		if (raw) { for (uint8 c:bytes) { f.Raw(c,baud==300 ? 5966 : 1491); f.Collect(baud==300 ? 60000 : 15000); } return true; }
		const auto result=f.Put(bytes); return result.first==1 && result.second==bytes.size();
	}
	bool Incoming(Machine& f,NativePeer& peer,uint16 port,bool raw=false,uint32 baud=1200) {
		const uint64 start=f.Time();
		auto failed=[&](const char *stage) { std::fprintf(stderr,"FAILED: SX212 %s on port %u: %s; model cycles %llu\n",stage,unsigned(port),f.indicators.value.c_str(),(unsigned long long)(f.Time()-start)); return false; };
		if (raw) { f.Motor(true); f.ReceiveClock(baud==300 ? 5966 : 1491); } else if (!f.Concurrent(0x20,baud==300 ? 9 : 10)) return failed("CIO initialization");
		if (!Write(f,{'A','T','E','0','Q','1',13},raw,baud)) return failed("quiet command"); Drain(f,raw);
		if (!f.Wait([&] { return peer.Connect(ATSocketAddressType::IPv4,port,100); })) return failed("TCP connect");
		if (!f.Wait([&] { return f.indicators.value.find("Incoming connection")!=std::string::npos; })) return failed("ring indication");
		Drain(f,raw); if (!Write(f,{'A','T','A',13},raw,baud)) return failed("answer command");
		if (!f.Wait([&] { return f.indicators.value.find("Connected")!=std::string::npos; })) return failed("carrier"); Drain(f,raw); return true;
	}
	Bytes Receive(Machine& f,unsigned count,bool raw=false) { Bytes received; f.Wait([&] { auto bytes=raw ? f.Collect(10000) : f.Get(uint32(count-received.size())).second; received.insert(received.end(),bytes.begin(),bytes.end()); return received.size()>=count; },3000,raw ? 1 : 10000); return received; }
	bool ReadBytes(NativePeer& peer,const Bytes& expected) { Bytes bytes(expected.size()); const bool complete=ReadNativeExact(peer,false,bytes.data(),uint32(bytes.size())); if (!complete || bytes!=expected) { std::fprintf(stderr,"FAILED: SX212 TCP payload; complete=%u, received:",unsigned(complete)); for (uint8 c:bytes) std::fprintf(stderr," %02X",unsigned(c)); std::fprintf(stderr,"; expected:"); for (uint8 c:expected) std::fprintf(stderr," %02X",unsigned(c)); std::fprintf(stderr,"\n"); return false; } return true; }
}
bool ATTestAltirraSX212NetworkCIOReceive(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); for (uint32 baud:{300U,1200U}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Network(port,baud)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port,false,baud)); const uint8 bytes[]={0,0xA6,0xFF}; AT_PORTABLE_TEST_ASSERT(context,peer.SendClient(bytes,3) && Receive(f,3)==Bytes({0,0xA6,0xFF})); } return true;
}
bool ATTestAltirraSX212NetworkCIOTransmit(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); for (uint32 baud:{300U,1200U}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Network(port,baud)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port,false,baud) && f.Put({0,0xA6,0xFF}).second==3); f.Run(300000); AT_PORTABLE_TEST_ASSERT(context,ReadBytes(peer,{0,0xA6,0xFF})); } return true;
}
bool ATTestAltirraSX212NetworkSIOReceive(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); for (uint32 baud:{300U,1200U}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Network(port,baud,true)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port,true,baud)); const uint8 bytes[]={0,0xA6,0xFF}; AT_PORTABLE_TEST_ASSERT(context,peer.SendClient(bytes,3) && Receive(f,3,true)==Bytes({0,0xA6,0xFF}) && !f.LineHigh(true)); } return true;
}
bool ATTestAltirraSX212NetworkSIOTransmit(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); for (uint32 baud:{300U,1200U}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Network(port,baud,true)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port,true,baud) && Write(f,{0,0xA6,0xFF},true,baud) && ReadBytes(peer,{0,0xA6,0xFF})); } return true;
}
bool ATTestAltirraSX212NetworkInputTranslation(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); for (uint8 mode:{uint8(0),uint8(0x10),uint8(0x20)}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Network(port)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port) && f.XIO(38,mode,'?')==1); const uint8 bytes[]={13,0xC1,0x1F,'a'}; const Bytes expected=mode==0 ? Bytes({0x9B,'A',0x1F,'a'}) : mode==0x10 ? Bytes({0x9B,'?','?','a'}) : Bytes(std::begin(bytes),std::end(bytes)); AT_PORTABLE_TEST_ASSERT(context,peer.SendClient(bytes,4) && Receive(f,4)==expected); } return true;
}
bool ATTestAltirraSX212NetworkOutputTranslation(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); for (uint8 mode:{uint8(0),uint8(0x10),uint8(0x20)}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Network(port)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port) && f.XIO(38,mode)==1 && f.Put({0x1F,'a',0xC1,0x9B}).second==4); f.Run(300000); const Bytes expected=mode==0 ? Bytes({0x1F,'a','A',13}) : mode==0x10 ? Bytes({'a',13}) : Bytes({0x1F,'a',0xC1,0x9B}); AT_PORTABLE_TEST_ASSERT(context,ReadBytes(peer,expected)); } return true;
}
bool ATTestAltirraSX212NetworkOutputParity(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); for (uint8 mode:{uint8(0),uint8(1),uint8(2),uint8(3)}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Network(port)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port) && f.XIO(38,uint8(0x20|mode))==1 && f.Put({1,3}).second==2); f.Run(200000); const Bytes expected=mode==0 ? Bytes({1,3}) : mode==1 ? Bytes({1,0x83}) : mode==2 ? Bytes({0x81,3}) : Bytes({0x81,0x83}); AT_PORTABLE_TEST_ASSERT(context,ReadBytes(peer,expected)); } return true;
}
bool ATTestAltirraSX212NetworkLFBackpressure(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Network(port)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port) && f.XIO(38,0x40)==1 && f.Put(Bytes(31,'a')).second==31); const auto result=f.Put({0x9B}); AT_PORTABLE_TEST_ASSERT(context,result.first<0 && result.second==0 && f.Status()[3]==32); f.Run(60000); AT_PORTABLE_TEST_ASSERT(context,f.Put({0x9B}).second==1); f.Run(2000000); Bytes expected(31,'a'); expected.insert(expected.end(),{13,10}); AT_PORTABLE_TEST_ASSERT(context,ReadBytes(peer,expected)); return true;
}
bool ATTestAltirraSX212NetworkCarrierStatus(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Network(port)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port) && f.CIO().OnCIOClose(1,1)==1); AT_PORTABLE_TEST_ASSERT(context,(f.Status()[1]&0x0C)==8 && (f.Status()[1]&0x0C)==12); peer.Close(); AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { return f.indicators.value.find("Connected")==std::string::npos; })); AT_PORTABLE_TEST_ASSERT(context,(f.Status()[1]&0x0C)==4 && (f.Status()[1]&0x0C)==0); return true;
}
bool ATTestAltirraSX212NetworkSpeedStatus(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); for (uint32 baud:{300U,1200U}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Network(port,baud)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port,false,baud) && f.CIO().OnCIOClose(1,1)==1); AT_PORTABLE_TEST_ASSERT(context,bool(f.Status()[1]&2)==(baud==1200)); } return true;
}
bool ATTestAltirraSX212NetworkHangup(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Network(port)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port) && f.CIO().OnCIOClose(1,1)==1 && f.XIO(34,0x81)==1); f.Run(100000); AT_PORTABLE_TEST_ASSERT(context,f.indicators.value.find("Connected")!=std::string::npos && f.XIO(34,0x80)==1 && f.indicators.value.find("Connected")==std::string::npos); return true;
}
bool ATTestAltirraSX212NetworkReinitialize(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Network(port)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.Stop(); peer.Close(); f.Restart(); AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port) && peer.SendClient("a",1) && Receive(f,1)==Bytes{'a'}); return true;
}
bool ATTestAltirraSX212NetworkReset(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Network(port)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port) && f.Put(Bytes(20,'a')).second==20); f.device->ColdReset(); peer.Close(); AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port) && peer.SendClient("b",1) && Receive(f,1)==Bytes{'b'} && !peer.WaitForClientRead(50)); return true;
}
bool ATTestAltirraSX212NetworkQueuedShutdown(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Network(port,1200,true)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port,true) && peer.SendClient("queued",6) && f.wake.tryWait(3000)); f.Stop(); f.device=nullptr; f.Run(1000000); f.Motor(false); AT_PORTABLE_TEST_ASSERT(context,f.LineHigh(true) && f.LineHigh(false) && f.indicators.cleared && !f.indicators.wrongThread); return true;
}
bool ATTestAltirraSX212NetworkCIOUnthrottled(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); auto settings=Network(port); settings.SetBool("unthrottled",true); Machine f(settings); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); Bytes sent(100); for (unsigned i=0;i<sent.size();++i) sent[i]=uint8(i); AT_PORTABLE_TEST_ASSERT(context,f.Put(sent).second==sent.size() && ReadBytes(peer,sent)); return true;
}
bool ATTestAltirraSX212NetworkInputBackpressure(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Network(port)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); Bytes sent(300); for (unsigned i=0;i<sent.size();++i) sent[i]=uint8(i);
	AT_PORTABLE_TEST_ASSERT(context,peer.SendClient(sent.data(),uint32(sent.size())) && f.Wait([&] { return f.Status()[1]==255; })); f.Run(2000000); const auto status=f.Status(); AT_PORTABLE_TEST_ASSERT(context,status[1]==255 && status[2]==0 && Receive(f,300)==sent); return true;
}
bool ATTestAltirraSX212NetworkModeSwitch(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Network(port)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.Motor(true); f.device->SetSettings(Network(port,1200,true)); f.ReceiveClock(); AT_PORTABLE_TEST_ASSERT(context,f.FindR()<0 && !f.LineHigh(true) && !f.LineHigh(false) && peer.SendClient("a",1) && Receive(f,1,true)==Bytes{'a'});
	f.device->SetSettings(Network(port)); AT_PORTABLE_TEST_ASSERT(context,f.FindR()>=0 && f.LineHigh(true) && f.LineHigh(false) && f.Concurrent() && peer.SendClient("b",1) && Receive(f,1)==Bytes{'b'} && f.Put({'c'}).second==1); f.Run(100000); AT_PORTABLE_TEST_ASSERT(context,ReadBytes(peer,{'c'})); return true;
}
bool ATTestAltirraSX212NetworkOutgoing(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized);
	for (bool raw:{false,true}) { NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,peer.MakeListener()); auto settings=Network(0,1200,raw); settings.SetString("dialaddr",L"127.0.0.1"); const auto service=std::to_wstring(peer.mpListener->GetLocalAddress().mPort); settings.SetString("dialsvc",service.c_str()); Machine f(settings);
		if (raw) { f.Motor(true); f.ReceiveClock(); } else AT_PORTABLE_TEST_ASSERT(context,f.Concurrent());
		AT_PORTABLE_TEST_ASSERT(context,Write(f,{'A','T','E','0','Q','1',13},raw,1200)); Drain(f,raw); AT_PORTABLE_TEST_ASSERT(context,Write(f,{'A','T','D','1','2','3',13},raw,1200) && f.Wait([&] { return f.indicators.value.find("Connected")!=std::string::npos && peer.EnsureServer(); })); Drain(f,raw);
		AT_PORTABLE_TEST_ASSERT(context,Write(f,{0,0xA6,0xFF},raw,1200)); if (!raw) f.Run(200000); uint8 received[3] {}; AT_PORTABLE_TEST_ASSERT(context,ReadNativeExact(peer,true,received,3) && Bytes(std::begin(received),std::end(received))==Bytes({0,0xA6,0xFF}) && peer.SendServer("z",1) && Receive(f,1,raw)==Bytes{'z'});
	} return true;
}
