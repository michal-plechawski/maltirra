#include <at/attest/portabletest.h>
#include "rs232portablefixture.h"
#include "modemtcptestpeer.h"
using namespace RS232Portable;
using namespace ModemTCPPortable;
namespace {
	ATPropertySet Network(uint16 port,uint32 baud=300) { ATPropertySet p; p.SetUint32("port",port); p.SetUint32("connect_rate",baud); p.SetBool("telnet",false); p.SetBool("ipv6",false); p.SetString("netmode",L"none"); return p; }
	bool Setup(Machine& f,bool raw,uint32 baud) { const uint8 index=baud==300 ? 0 : 14; if (raw) { if (!f.Accel(0x42,0,0x50,index) || !f.Accel(0x41,0,0x50,0xF0) || !f.Accel(0x58,9,0x50,12)) return false; f.ReceiveClock(baud==300 ? 5966 : 186); return true; } return f.Open()==1 && f.XIO(36,index)==1 && f.XIO(38,0x20)==1 && f.XIO(34,0xF0)==1 && f.XIO(40)==1; }
	Bytes Drain(Machine& f,bool raw,uint32 cycles=1000000) { if (raw) return f.Collect(cycles); f.Run(cycles); return f.Get(256).second; }
	bool Write(Machine& f,const Bytes& bytes,bool raw,uint32 baud) { if (raw) { const uint32 cpb=baud==300 ? 5966 : 186; for (uint8 c:bytes) { f.Raw(c,cpb); f.Collect(cpb*10+500); } return true; } const auto r=f.Put(bytes); return r.first==1 && r.second==bytes.size(); }
	bool Incoming(Machine& f,NativePeer& peer,uint16 port,bool raw=false,uint32 baud=300) {
		const uint64 start=f.Time(); auto failed=[&](const char *stage) { std::fprintf(stderr,"FAILED: 850 %s on port %u: %s; model cycles %llu\n",stage,unsigned(port),f.indicators.value.c_str(),(unsigned long long)(f.Time()-start)); return false; };
		if (!Setup(f,raw,baud) || !Write(f,{'A','T','E','0','Q','1','&','D','2',13},raw,baud)) return failed("setup"); Drain(f,raw);
		if (!f.Wait([&] { return peer.Connect(ATSocketAddressType::IPv4,port,100); })) return failed("TCP connect");
		if (!f.Wait([&] { return f.indicators.value.find("Incoming connection")!=std::string::npos; })) return failed("ring indication");
		Drain(f,raw); if (!Write(f,{'A','T','A',13},raw,baud)) return failed("answer command");
		if (!f.Wait([&] { return f.indicators.value.find("Connected")!=std::string::npos; })) return failed("carrier"); Drain(f,raw); return true;
	}
	Bytes Receive(Machine& f,unsigned n,bool raw=false) { Bytes received; f.Wait([&] { auto b=raw ? f.Collect(10000) : f.Get(uint32(n-received.size())).second; received.insert(received.end(),b.begin(),b.end()); return received.size()>=n; },3000,raw ? 1 : 10000); return received; }
	bool ReadBytes(NativePeer& p,const Bytes& expected,bool server=false) { Bytes b(expected.size()); const bool complete=ReadNativeExact(p,server,b.data(),uint32(b.size())); if (!complete || b!=expected) { std::fprintf(stderr,"FAILED: 850 TCP payload; complete=%u, received:",unsigned(complete)); for (uint8 c:b) std::fprintf(stderr," %02X",unsigned(c)); std::fprintf(stderr,"\n"); return false; } return true; }
}
bool ATTestAltirraRS232NetworkCIOReceive(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); for (uint32 baud:{300U,9600U}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f; auto modem=f.Modem(Network(port,baud)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port,false,baud)); const uint8 bytes[]={0,0xA6,0xFF}; AT_PORTABLE_TEST_ASSERT(context,peer.SendClient(bytes,3) && Receive(f,3)==Bytes({0,0xA6,0xFF})); } return true;
}
bool ATTestAltirraRS232NetworkCIOTransmit(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); for (uint32 baud:{300U,9600U}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f; auto modem=f.Modem(Network(port,baud)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port,false,baud) && f.Put({0,0xA6,0xFF}).second==3); f.Run(200000); AT_PORTABLE_TEST_ASSERT(context,ReadBytes(peer,{0,0xA6,0xFF})); } return true;
}
bool ATTestAltirraRS232NetworkSIOReceive(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); for (uint32 baud:{300U,9600U}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(2)); auto modem=f.Modem(Network(port,baud)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port,true,baud)); const uint8 bytes[]={0,0xA6,0xFF}; AT_PORTABLE_TEST_ASSERT(context,peer.SendClient(bytes,3) && Receive(f,3,true)==Bytes({0,0xA6,0xFF})); } return true;
}
bool ATTestAltirraRS232NetworkSIOTransmit(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); for (uint32 baud:{300U,9600U}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(2)); auto modem=f.Modem(Network(port,baud)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port,true,baud) && Write(f,{0,0xA6,0xFF},true,baud) && ReadBytes(peer,{0,0xA6,0xFF})); } return true;
}
bool ATTestAltirraRS232NetworkDTR(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f; auto modem=f.Modem(Network(port)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port) && modem->GetStatus().mbCarrierDetect); f.XIO(34,0x80); AT_PORTABLE_TEST_ASSERT(context,!modem->GetStatus().mbCarrierDetect && modem->GetParent()!=nullptr); return true;
}
bool ATTestAltirraRS232NetworkReset(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f; auto modem=f.Modem(Network(port)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port) && f.Put(Bytes(20,'a')).second==20); f.device->ColdReset(); f.Run(100000); AT_PORTABLE_TEST_ASSERT(context,modem->GetStatus().mbCarrierDetect && !peer.WaitForClientRead(50) && Setup(f,false,300) && f.Put({0xA6}).second==1); f.Run(100000); AT_PORTABLE_TEST_ASSERT(context,ReadBytes(peer,{0xA6})); return true;
}
bool ATTestAltirraRS232NetworkQueuedShutdown(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(Settings(2)); auto modem=f.Modem(Network(port)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port,true) && peer.SendClient("queued",6) && f.wake.tryWait(3000)); f.Stop(); f.device=nullptr; f.Run(1000000); AT_PORTABLE_TEST_ASSERT(context,!modem->GetParent() && f.indicators.cleared && !f.indicators.wrongThread); return true;
}
bool ATTestAltirraRS232NetworkOutgoing(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); for (bool raw:{false,true}) { NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,peer.MakeListener()); auto p=Network(0); p.SetString("dialaddr",L"127.0.0.1"); const auto service=std::to_wstring(peer.mpListener->GetLocalAddress().mPort); p.SetString("dialsvc",service.c_str()); Machine f(Settings(raw ? 2 : 0)); auto modem=f.Modem(p); AT_PORTABLE_TEST_ASSERT(context,Setup(f,raw,300) && Write(f,{'A','T','E','0','Q','1',13},raw,300)); Drain(f,raw); AT_PORTABLE_TEST_ASSERT(context,Write(f,{'A','T','D','1','2','3',13},raw,300) && f.Wait([&] { return modem->GetStatus().mbCarrierDetect && peer.EnsureServer(); })); Drain(f,raw); AT_PORTABLE_TEST_ASSERT(context,Write(f,{0xA6},raw,300)); f.Run(100000); AT_PORTABLE_TEST_ASSERT(context,ReadBytes(peer,{0xA6},true) && peer.SendServer("z",1) && Receive(f,1,raw)==Bytes{'z'}); } return true;
}
bool ATTestAltirraRS232NetworkModeSwitch(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f; auto modem=f.Modem(Network(port)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.device->SetSettings(Settings(2)); AT_PORTABLE_TEST_ASSERT(context,f.FindR()<0 && Setup(f,true,300) && peer.SendClient("a",1) && Receive(f,1,true)==Bytes{'a'}); f.device->SetSettings(Settings()); AT_PORTABLE_TEST_ASSERT(context,f.FindR()>=0 && (f.Status()[1]&8) && Setup(f,false,300) && peer.SendClient("b",1) && Receive(f,1)==Bytes{'b'} && modem->GetStatus().mbCarrierDetect); return true;
}
