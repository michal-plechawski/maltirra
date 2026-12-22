#include <at/attest/portabletest.h>
#include "modem1030portablefixture.h"
#include "modemtcptestpeer.h"
using namespace Modem1030Portable;
using namespace ModemTCPPortable;
namespace {
	bool Incoming(Machine& f,NativePeer& peer,uint16 port) {
		f.Raw('Y');
		if (!f.Wait([&] { return peer.Connect(ATSocketAddressType::IPv4,port,100); })) return false;
		f.Run(200000); f.Raw('L'); return f.Wait([&] { return (f.Status()[1]&0x80)!=0; });
	}
}
bool ATTestAltirraModem1030NetworkIncoming(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized);
	for (unsigned type:{0U,1U,2U}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(type,Settings(port)); NativePeer peer; f.Raw('Y');
		AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { return peer.Connect(ATSocketAddressType::IPv4,port,100); })); f.Run(200000); f.Raw('L');
		AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { return f.indicators.value.find("Connected")!=std::string::npos; }));
		f.ReceiveClock(); AT_PORTABLE_TEST_ASSERT(context,peer.SendClient("a",1)); Bytes data; AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { auto bytes=f.host->Collect(10000); data.insert(data.end(),bytes.begin(),bytes.end()); return !data.empty(); }) && data==Bytes{'a'});
	} return true;
}
bool ATTestAltirraModem1030NetworkTransmit(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized);
	for (unsigned type:{0U,1U,2U}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(type,Settings(port)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port));
		const uint8 bytes[]={0,0xA6,0xFF}; for (uint8 c:bytes) { f.Raw(c,false); f.Run(60000); } uint8 received[3] {}; AT_PORTABLE_TEST_ASSERT(context,ReadNativeExact(peer,false,received,3) && std::equal(std::begin(bytes),std::end(bytes),std::begin(received)));
	} return true;
}
bool ATTestAltirraModem1030NetworkCIOReceive(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(1,Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,f.FindT()>=0 && f.OpenHLE()==0x60 && Incoming(f,peer,port) && f.Cmd('A',{0x20,0})); const uint8 bytes[]={0,0xA6,0xFF}; AT_PORTABLE_TEST_ASSERT(context,peer.SendClient(bytes,3)); Bytes received;
	AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { auto result=f.Get(uint32(3-received.size())); received.insert(received.end(),result.second.begin(),result.second.end()); return received.size()==3; }) && received==Bytes({0,0xA6,0xFF}) && f.Mem(0x400)==0); return true;
}
bool ATTestAltirraModem1030NetworkCIOTransmit(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(1,Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port) && f.Open()==1 && f.Cmd('A',{0x20,0}) && f.Put({0,0xA6,0xFF}).second==3); f.Run(300000); uint8 received[3] {};
	AT_PORTABLE_TEST_ASSERT(context,ReadNativeExact(peer,false,received,3) && Bytes(std::begin(received),std::end(received))==Bytes({0,0xA6,0xFF}) && f.Mem(0x401)==0); return true;
}
bool ATTestAltirraModem1030NetworkPulseDial(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized);
	for (unsigned type:{0U,1U,2U}) { NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,peer.MakeListener()); auto settings=Settings(); const auto service=std::to_wstring(peer.mpListener->GetLocalAddress().mPort); settings.SetString("dialaddr",L"127.0.0.1"); settings.SetString("dialsvc",service.c_str()); Machine f(type,settings);
		f.Raw('Y'); f.Raw('K'); f.ClearProceed(); f.Raw(2); f.Run(2500000); AT_PORTABLE_TEST_ASSERT(context,f.Proceed()); f.Raw(0x0B);
		AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { return (f.Status()[1]&0x80)!=0; }) && peer.EnsureServer()); f.Raw(0xA6,false); f.Run(60000); uint8 received=0; AT_PORTABLE_TEST_ASSERT(context,ReadNativeExact(peer,true,&received,1) && received==0xA6);
	} return true;
}
bool ATTestAltirraModem1030NetworkToneDial(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized);
	for (unsigned type:{1U,2U}) { NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,peer.MakeListener()); auto settings=Settings(); const auto service=std::to_wstring(peer.mpListener->GetLocalAddress().mPort); settings.SetString("dialaddr",L"127.0.0.1"); settings.SetString("dialsvc",service.c_str()); Machine f(type,settings); ModemSoundPortable::Rig generator;
		f.Raw('Y'); f.Raw('O'); AT_PORTABLE_TEST_ASSERT(context,f.audio.tap);
		for (unsigned key:{1U,2U,11U}) { generator.engine.PlayDTMFTone(key); for (unsigned segment=0;segment<2;++segment) { if (segment) generator.engine.Stop(); for (unsigned block=0;block<12;++block) { const auto samples=generator.mixer.Render(512); f.audio.tap->WriteInternalAudio(samples.data(),uint32(samples.size()),uint32(f.Time())); f.Run(uint32(samples.size()*28)); } } }
		f.Raw('P'); AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { return (f.Status()[1]&0x80)!=0; }) && peer.EnsureServer()); f.Raw(0xA6,false); f.Run(60000); uint8 received=0; AT_PORTABLE_TEST_ASSERT(context,ReadNativeExact(peer,true,&received,1) && received==0xA6);
	} return true;
}
bool ATTestAltirraModem1030NetworkAutoAnswer(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(2,Settings(port)); NativePeer peer; f.Raw('Y'); f.Raw('G');
	AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { return peer.Connect(ATSocketAddressType::IPv4,port,100); }) && f.Wait([&] { return (f.Status()[1]&0x80)!=0; })); return true;
}
bool ATTestAltirraModem1030NetworkShutdown(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized);
	for (unsigned type:{0U,1U,2U}) { const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(type,Settings(port)); NativePeer peer; AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); AT_PORTABLE_TEST_ASSERT(context,peer.SendClient("queued",6) && f.wake.tryWait(3000)); f.Stop(); f.device=nullptr; f.Run(100000); f.host->mMachine.mChips.mPOKEY.SetCommandLine(true); AT_PORTABLE_TEST_ASSERT(context,!f.audio.tap && f.indicators.cleared); } return true;
}
bool ATTestAltirraModem1030NetworkCloseCancelsWait(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); const auto port=ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context,port); Machine f(1,Settings(port)); NativePeer peer;
	f.Open(); f.Mem(7,1); AT_PORTABLE_TEST_ASSERT(context,f.Put({0x1B,'K',1,0x0B}).second==4 && f.CIO().OnCIOClose(1,1)==1);
	AT_PORTABLE_TEST_ASSERT(context,Incoming(f,peer,port)); f.Run(53500000); AT_PORTABLE_TEST_ASSERT(context,f.Status()[1]&0x80); f.ReceiveClock(); AT_PORTABLE_TEST_ASSERT(context,peer.SendClient("a",1)); Bytes data;
	AT_PORTABLE_TEST_ASSERT(context,f.Wait([&] { auto bytes=f.host->Collect(10000); data.insert(data.end(),bytes.begin(),bytes.end()); return !data.empty(); }) && data==Bytes{'a'}); return true;
}
