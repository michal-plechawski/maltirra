// The original complete DragonCart through its real mapped bus and network.
#include "dragoncartportablefixture.h"
#include "simulatorportablefixture.h"
#include <at/atcpu/execstate.h>
#include <at/atdebugger/target.h>
#include <at/atnetwork/udp.h>
#include <vd2/system/binary.h>
using namespace ATDragonCartTest;

bool ATTestAltirraDragonCartSettingsDefaults(ATPortableTestContext& context) {
	ATDragonCartSettings s; s.SetDefault();
	AT_PORTABLE_TEST_ASSERT(context,s.mNetAddr==0xc0a80000U && s.mNetMask==0xffffff00U && s.mAccessMode==s.kAccessMode_NAT && !s.mForwardingAddr && !s.mForwardingPort && !s.mTunnelAddr && !s.mTunnelSrcPort && !s.mTunnelTgtPort);
	ATPropertySet p; p.SetString("access",L"invalid"); s.LoadFromProps(p); AT_PORTABLE_TEST_ASSERT(context,s.mAccessMode==s.kAccessMode_NAT);
	return true;
}
bool ATTestAltirraDragonCartSettingsRoundTrip(ATPortableTestContext& context) {
	for(auto mode:{ATDragonCartSettings::kAccessMode_None,ATDragonCartSettings::kAccessMode_HostOnly,ATDragonCartSettings::kAccessMode_NAT}) {
		ATDragonCartSettings a,b; a.SetDefault(); a.mAccessMode=mode; a.mNetAddr=0x0a010200; a.mNetMask=0xffff0000; a.mForwardingAddr=0x7f000001; a.mForwardingPort=1234; a.mTunnelAddr=0x7f000001; a.mTunnelSrcPort=4321; a.mTunnelTgtPort=7654;
		ATPropertySet p; p.SetBool("stale",true); a.SaveToProps(p); b.LoadFromProps(p); AT_PORTABLE_TEST_ASSERT(context,a==b && !p.GetBool("stale"));
		++b.mTunnelTgtPort; AT_PORTABLE_TEST_ASSERT(context,a!=b);
	}
	return true;
}
bool ATTestAltirraDragonCartSettingsPorts(ATPortableTestContext& context) {
	ATPropertySet p; p.SetUint32("fwaddr",0x7f000001); p.SetUint32("fwport",65537); p.SetUint32("tunsrcport",65537); p.SetUint32("tuntgtport",0xffffffffU);
	ATDragonCartSettings s; s.LoadFromProps(p); AT_PORTABLE_TEST_ASSERT(context,!s.mForwardingPort && !s.mForwardingAddr && !s.mTunnelSrcPort && !s.mTunnelTgtPort);
	p.SetUint32("fwport",65535); p.SetUint32("tunsrcport",65535); p.SetUint32("tuntgtport",1); s.LoadFromProps(p);
	AT_PORTABLE_TEST_ASSERT(context,s.mForwardingPort==65535 && s.mTunnelSrcPort==65535 && s.mTunnelTgtPort==1);
	return true;
}
bool ATTestAltirraDragonCartMemoryMapping(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Select(0);
	AT_PORTABLE_TEST_ASSERT(context,f->R(12)==0x0e && f->R(13)==0x63 && f->ram[0xd50a]==0xea && f->ram[0xd50b]==0xea);
	for(uint32 address:{0xd4ffU,0xd510U,0xd5ffU,0xd600U}) { f->memory.WriteByte(address,0x75); AT_PORTABLE_TEST_ASSERT(context,f->memory.ReadByte(address)==0x75 && f->ram[address]==0x75); }
	f->Write(0x158,0x32); AT_PORTABLE_TEST_ASSERT(context,f->Peek(0x158)==0x32 && f->ram[0xd50c]==0xea);
	return true;
}
bool ATTestAltirraDragonCartDebugReads(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Write(0x150,0x11); f->Write(0x151,0x22); f->Select(0x8150);
	for(unsigned i=0;i<3;++i) AT_PORTABLE_TEST_ASSERT(context,f->D(12)==0x11 && f->D(13)==0x22 && f->D(10)==0x50 && f->D(11)==0xe1);
	AT_PORTABLE_TEST_ASSERT(context,f->R(13)==0x22 && f->R(12)==0x11 && f->D(10)==0x52);
	return true;
}
bool ATTestAltirraDragonCartColdReset(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Write(0x158,0x76); f->cart.WarmReset(); AT_PORTABLE_TEST_ASSERT(context,f->Peek(0x158)==0x76);
	f->cart.ColdReset(); AT_PORTABLE_TEST_ASSERT(context,f->D(10)==0 && f->Peek(0x158)==0 && f->Peek(0)==0x0e && !f->Pending());
	return true;
}
bool ATTestAltirraDragonCartShutdown(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>();
	for(unsigned i=0;i<3;++i) { Frame p; f->Send(p.Bytes()); f->cart.Shutdown(); f->cart.Shutdown(); AT_PORTABLE_TEST_ASSERT(context,f->Advance(4000)); f->memory.WriteByte(0xd50c,0x78); AT_PORTABLE_TEST_ASSERT(context,f->memory.ReadByte(0xd50c)==0x78); f->cart.Init(&f->memory,&f->scheduler,&f->dispatcher,f->settings); f->Select(0); AT_PORTABLE_TEST_ASSERT(context,f->R(12)==0x0e); }
	return true;
}
bool ATTestAltirraDragonCartDiagnosticsNone(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); Status s; f->cart.DumpConnectionInfo(s); AT_PORTABLE_TEST_ASSERT(context,s.text.find("Proto")!=std::string::npos); return true;
}
bool ATTestAltirraDragonCartDiagnosticsNAT(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(ATDragonCartSettings::kAccessMode_NAT); Status s; f->cart.DumpConnectionInfo(s); AT_PORTABLE_TEST_ASSERT(context,s.text.find("Proto")!=std::string::npos); return true;
}
bool ATTestAltirraDragonCartPCapHeader(ATPortableTestContext& context) {
	Sandbox files; auto path=files.File(L"header.pcap"); auto f=std::make_unique<Fixture>(); f->cart.OpenPacketTrace(path.c_str()); f->cart.ClosePacketTrace(); const auto bytes=files.Read(path);
	AT_PORTABLE_TEST_ASSERT(context,bytes.size()==24 && VDReadUnalignedLEU32(bytes.data())==0xa1b2c3d4U && VDReadUnalignedLEU16(bytes.data()+4)==2 && VDReadUnalignedLEU16(bytes.data()+6)==4 && VDReadUnalignedLEU32(bytes.data()+16)==65535 && VDReadUnalignedLEU32(bytes.data()+20)==1);
	return true;
}
bool ATTestAltirraDragonCartPCapFrames(ATPortableTestContext& context) {
	Sandbox files; auto path=files.File(L"frames.pcap"); auto f=std::make_unique<Fixture>(); Frame p; f->cart.OpenPacketTrace(path.c_str());
	f->Send(p.Bytes()); AT_PORTABLE_TEST_ASSERT(context,f->Advance(2000)); f->Send(p.Bytes()); AT_PORTABLE_TEST_ASSERT(context,f->Advance(2000)); f->cart.ClosePacketTrace(); auto bytes=files.Read(path);
	AT_PORTABLE_TEST_ASSERT(context,bytes.size()==24+2*(16+60));
	uint64 times[2] {}; for(unsigned i=0;i<2;++i) { const uint8 *record=bytes.data()+24+i*76; AT_PORTABLE_TEST_ASSERT(context,VDReadUnalignedLEU32(record+4)<1000000 && VDReadUnalignedLEU32(record+8)==60 && VDReadUnalignedLEU32(record+12)==60 && !std::memcmp(record+16,p.Bytes().data(),60)); times[i]=uint64(VDReadUnalignedLEU32(record))*1000000+VDReadUnalignedLEU32(record+4); }
	AT_PORTABLE_TEST_ASSERT(context,times[1]>times[0] && times[1]-times[0]>127000 && times[1]-times[0]<127800);
	return true;
}
bool ATTestAltirraDragonCartPCapClose(ATPortableTestContext& context) {
	Sandbox files; auto path=files.File(L"closed.pcap"); auto f=std::make_unique<Fixture>(); f->cart.OpenPacketTrace(path.c_str()); f->cart.ClosePacketTrace(); f->cart.ClosePacketTrace(); Frame p; f->Send(p.Bytes()); AT_PORTABLE_TEST_ASSERT(context,f->Advance(4000) && files.Read(path).size()==24); return true;
}
bool ATTestAltirraDragonCartPCapReset(ATPortableTestContext& context) {
	Sandbox files; auto path=files.File(L"reset.pcap"); auto f=std::make_unique<Fixture>(); f->cart.OpenPacketTrace(path.c_str()); Frame p; f->Send(p.Bytes()); f->cart.ColdReset(); AT_PORTABLE_TEST_ASSERT(context,f->Advance(4000)); f->cart.ClosePacketTrace(); AT_PORTABLE_TEST_ASSERT(context,files.Read(path).size()==24); return true;
}
bool ATTestAltirraDragonCartPCapReopen(ATPortableTestContext& context) {
	Sandbox files; auto a=files.File(L"old.pcap"),b=files.File(L"new.pcap"); auto f=std::make_unique<Fixture>(); Frame p;
	f->cart.OpenPacketTrace(a.c_str()); f->Send(p.Bytes()); AT_PORTABLE_TEST_ASSERT(context,f->Advance(2000)); f->cart.OpenPacketTrace(b.c_str()); f->Send(p.Bytes()); AT_PORTABLE_TEST_ASSERT(context,f->Advance(2000)); f->cart.ClosePacketTrace();
	AT_PORTABLE_TEST_ASSERT(context,files.Read(a).size()==100 && files.Read(b).size()==100); return true;
}
bool ATTestAltirraDragonCartPCapOpenError(ATPortableTestContext& context) {
	Sandbox files; auto a=files.File(L"old.pcap"),b=VDMakePath(files.path.c_str(),L"missing/failed.pcap"),c=files.File(L"retry.pcap"); auto f=std::make_unique<Fixture>();
	f->cart.OpenPacketTrace(a.c_str()); bool threw=false; try { f->cart.OpenPacketTrace(b.c_str()); } catch(const MyError&) { threw=true; }
	AT_PORTABLE_TEST_ASSERT(context,threw); Frame p; f->Send(p.Bytes()); AT_PORTABLE_TEST_ASSERT(context,f->Advance(2000) && files.Read(a).size()==24);
	f->cart.OpenPacketTrace(c.c_str()); f->Send(p.Bytes()); AT_PORTABLE_TEST_ASSERT(context,f->Advance(2000)); f->cart.ClosePacketTrace(); AT_PORTABLE_TEST_ASSERT(context,files.Read(c).size()==100); return true;
}
bool ATTestAltirraDragonCartGatewayARP(ATPortableTestContext& context) {
	for(auto mode:{ATDragonCartSettings::kAccessMode_HostOnly,ATDragonCartSettings::kAccessMode_NAT}) {
		auto f=std::make_unique<Fixture>(mode); Frame p(30); p.dst=ATEthernetGetBroadcastAddr(); f->MAC(p.src);
		ATEthernetArpFrameInfo request {}; request.mOp=ATEthernetArpFrameInfo::kOpRequest; request.mSenderHardwareAddr=p.src; request.mSenderProtocolAddr=VDToBE32(0xc0a8002aU); request.mTargetProtocolAddr=VDToBE32(0xc0a80001U);
		AT_PORTABLE_TEST_ASSERT(context,ATEthernetEncodeArpPacket(p.body.data(),uint32(p.body.size()),request)==30); f->Send(p.Bytes()); AT_PORTABLE_TEST_ASSERT(context,f->Advance(4000) && f->Pending()); const auto reply=f->TakeFrame();
		AT_PORTABLE_TEST_ASSERT(context,reply.size()==60 && reply[12]==8 && reply[13]==6); ATEthernetArpFrameInfo decoded {};
		AT_PORTABLE_TEST_ASSERT(context,ATEthernetDecodeArpPacket(decoded,reply.data()+14,uint32(reply.size()-14)) && decoded.mOp==ATEthernetArpFrameInfo::kOpReply && decoded.mSenderProtocolAddr==request.mTargetProtocolAddr && decoded.mTargetProtocolAddr==request.mSenderProtocolAddr && !std::memcmp(decoded.mTargetHardwareAddr.mAddr,p.src.mAddr,6));
	}
	return true;
}
bool ATTestAltirraDragonCartVXLAN(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); ATSocketStatus status {}; auto target=ATNetBind(ATSocketAddress::CreateLocalhostIPv4(0),false); AT_PORTABLE_TEST_ASSERT(context,target!=nullptr);
	target->SetOnEvent(&f->dispatcher,[&](const ATSocketStatus& s) { status=s; },true);
	AT_PORTABLE_TEST_ASSERT(context,f->Wait([&] { return target->GetLocalAddress().mPort!=0 || status.mError!=ATSocketError::None; }) && status.mError==ATSocketError::None);
	auto settings=f->settings; settings.mTunnelAddr=0x7f000001; settings.mTunnelTgtPort=target->GetLocalAddress().mPort; f->Reconfigure(settings);
	Frame p; f->MAC(p.dst); f->Send(p.Bytes()); AT_PORTABLE_TEST_ASSERT(context,f->Advance(2000) && f->Wait([&] { return status.mbCanRead || status.mError!=ATSocketError::None; }));
	uint8 data[128] {}; ATSocketAddress source; const auto length=target->RecvFrom(source,data,sizeof data);
	AT_PORTABLE_TEST_ASSERT(context,length==68 && data[0]==8 && !std::memcmp(data+8,p.Bytes().data(),60) && source.mPort!=0);
	AT_PORTABLE_TEST_ASSERT(context,target->SendTo(ATSocketAddress::CreateLocalhostIPv4(source.mPort),data,uint32(length)) && f->Wait([&] { return f->Pending(); }) && f->TakeFrame()==p.ReceiveBytes());
	f->cart.Shutdown(); target->SendTo(ATSocketAddress::CreateLocalhostIPv4(source.mPort),data,uint32(length)); f->dispatcher.RunCallbacks();
	target->SetOnEvent(nullptr,nullptr,false); target->CloseSocket(true); return true;
}
bool ATTestAltirraDragonCartNATUDP(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(ATDragonCartSettings::kAccessMode_NAT); ATSocketStatus status {}; auto target=ATNetBind(ATSocketAddress::CreateLocalhostIPv4(0),false);
	AT_PORTABLE_TEST_ASSERT(context,target!=nullptr); target->SetOnEvent(&f->dispatcher,[&](const ATSocketStatus& s) { status=s; },true);
	AT_PORTABLE_TEST_ASSERT(context,f->Wait([&] { return target->GetLocalAddress().mPort!=0 || status.mError!=ATSocketError::None; }) && status.mError==ATSocketError::None);
	Frame arp(30); arp.dst=ATEthernetGetBroadcastAddr(); f->MAC(arp.src);
	ATEthernetArpFrameInfo request {}; request.mOp=ATEthernetArpFrameInfo::kOpRequest; request.mSenderHardwareAddr=arp.src; request.mSenderProtocolAddr=VDToBE32(0xc0a8002aU); request.mTargetProtocolAddr=VDToBE32(0xc0a80001U);
	AT_PORTABLE_TEST_ASSERT(context,ATEthernetEncodeArpPacket(arp.body.data(),uint32(arp.body.size()),request)==30); f->Send(arp.Bytes()); AT_PORTABLE_TEST_ASSERT(context,f->Advance(4000) && f->Pending()); auto addressReply=f->TakeFrame();
	AT_PORTABLE_TEST_ASSERT(context,addressReply.size()>=6); Frame packet(35); std::copy(addressReply.begin(),addressReply.begin()+6,packet.dst.mAddr);
	packet.body[0]=8; packet.body[1]=0; ATIPv4HeaderInfo ip {}; ip.mSrcAddr=request.mSenderProtocolAddr; ip.mDstAddr=VDToBE32(0x7f000001); ip.mProtocol=17; ip.mTTL=64; ip.mDataLength=13;
	AT_PORTABLE_TEST_ASSERT(context,ATIPv4EncodeHeader(packet.body.data(),22,ip)==22);
	uint8 *udp=packet.body.data()+22; VDWriteUnalignedBEU16(udp,40000); VDWriteUnalignedBEU16(udp+2,target->GetLocalAddress().mPort); VDWriteUnalignedBEU16(udp+4,13); udp[6]=udp[7]=0;
	const uint8 payload[]{1,2,3,4,5},reply[]{6,7,8,9,10}; std::copy(payload,payload+5,udp+8); f->Send(packet.Bytes());
	AT_PORTABLE_TEST_ASSERT(context,f->Advance(2000) && f->Wait([&] { return status.mbCanRead || status.mError!=ATSocketError::None; })); uint8 data[64] {}; ATSocketAddress source;
	AT_PORTABLE_TEST_ASSERT(context,target->RecvFrom(source,data,sizeof data)==5 && !std::memcmp(data,payload,5));
	AT_PORTABLE_TEST_ASSERT(context,target->SendTo(source,reply,sizeof reply) && f->Wait([&] { return f->Pending(); })); const auto response=f->TakeFrame();
	AT_PORTABLE_TEST_ASSERT(context,response.size()>=47 && response[12]==8 && response[13]==0); ATIPv4HeaderInfo decodedIP {}; ATUdpHeaderInfo decodedUDP {};
	AT_PORTABLE_TEST_ASSERT(context,ATIPv4DecodeHeader(decodedIP,response.data()+14,uint32(response.size()-14)) && decodedIP.mSrcAddr==ip.mDstAddr && decodedIP.mDstAddr==ip.mSrcAddr && decodedIP.mProtocol==17);
	const uint8 *returnedUDP=response.data()+14+decodedIP.mDataOffset;
	AT_PORTABLE_TEST_ASSERT(context,ATUdpDecodeHeader(decodedUDP,decodedIP,returnedUDP,decodedIP.mDataLength) && decodedUDP.mSrcPort==target->GetLocalAddress().mPort && decodedUDP.mDstPort==40000 && decodedUDP.mDataLength==5 && !std::memcmp(returnedUDP+decodedUDP.mDataOffset,reply,5));
	target->SetOnEvent(nullptr,nullptr,false); target->CloseSocket(true); return true;
}
bool ATTestAltirraDragonCartDeviceFactory(ATPortableTestContext& context) {
	auto f=std::make_unique<DeviceFixture>(); auto *dev=f->Add(); AT_PORTABLE_TEST_ASSERT(context,dev!=nullptr && vdpoly_cast<ATDragonCartEmulator *>(dev)!=nullptr);
	auto *mapping=vdpoly_cast<IATDeviceMemMap *>(dev); uint32 lo=0,hi=0; AT_PORTABLE_TEST_ASSERT(context,mapping && mapping->GetMappedRange(0,lo,hi) && lo==0xd500 && hi==0xd600 && !mapping->GetMappedRange(1,lo,hi));
	ATPropertySet p; dev->GetSettings(p); AT_PORTABLE_TEST_ASSERT(context,VDStringW(p.GetString("access"))==L"none"); f->Select(0); AT_PORTABLE_TEST_ASSERT(context,f->R(12)==0x0e);
	f->manager.RemoveDevice(dev); f->memory.WriteByte(0xd50c,0x57); AT_PORTABLE_TEST_ASSERT(context,f->memory.ReadByte(0xd50c)==0x57); return true;
}
bool ATTestAltirraDragonCartDeviceReconfigure(ATPortableTestContext& context) {
	auto f=std::make_unique<DeviceFixture>(); auto *dev=f->Add(); AT_PORTABLE_TEST_ASSERT(context,dev!=nullptr);
	for(const wchar_t *mode:{L"nat",L"none",L"hostonly",L"none"}) { ATPropertySet p; p.SetString("access",mode); f->manager.ReconfigureDevice(*dev,p); Status out; vdpoly_cast<IATDeviceDiagnostics *>(dev)->DumpStatus(out); AT_PORTABLE_TEST_ASSERT(context,out.text.find("Proto")!=std::string::npos); f->Select(0); AT_PORTABLE_TEST_ASSERT(context,f->R(12)==0x0e && f->Advance(2000)); }
	return true;
}
bool ATTestAltirraDragonCartSimulator(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine; AT_PORTABLE_TEST_ASSERT(context,machine.BootReady()); auto& sim=*machine.sim; sim.Pause();
	auto& manager=*sim.GetDeviceManager(); manager.AddDeviceDefinition(&g_ATDeviceDefDragonCart); ATPropertySet p; p.SetString("access",L"none"); auto *dev=manager.AddDevice("dragoncart",p); AT_PORTABLE_TEST_ASSERT(context,dev!=nullptr);
	const uint8 code[] {0xa9,0x00,0x8d,0x0a,0xd5,0x8d,0x0b,0xd5,0xad,0x0c,0xd5,0x8d,0x00,0x70,0xad,0x0d,0xd5,0x8d,0x01,0x70,0x4c,0x00,0x20};
	for(size_t i=0;i<sizeof code;++i) sim.DebugGlobalWriteByte(uint32(0x2000+i),code[i]); ATCPUExecState state {}; auto *target=sim.GetDebugTarget(); target->GetExecState(state); state.m6502.mPC=0x2000; target->SetExecState(state); sim.Resume();
	AT_PORTABLE_TEST_ASSERT(context,machine.Frames(3) && sim.DebugReadByte(0x7000)==0x0e && sim.DebugReadByte(0x7001)==0x63);
	manager.RemoveDevice(dev); return true;
}
