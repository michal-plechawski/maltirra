#include <at/attest/portabletest.h>
#include "rs232portablefixture.h"
using namespace RS232Portable;
bool ATTestAltirraRS232Interfaces(ATPortableTestContext& context) {
	Machine f; ATDeviceInfo info {}; f.device->GetDeviceInfo(info); AT_PORTABLE_TEST_ASSERT(context,info.mpDef==&g_ATDeviceDef850);
	for (uint32 id:{uint32(IATDeviceScheduling::kTypeID),uint32(IATDeviceIndicators::kTypeID),uint32(IATDeviceFirmware::kTypeID),uint32(IATDeviceCIO::kTypeID),uint32(IATDeviceSIO::kTypeID),uint32(IATDeviceRawSIO::kTypeID),uint32(IATDeviceParent::kTypeID)}) AT_PORTABLE_TEST_ASSERT(context,f.device->AsInterface(id));
	auto *p=static_cast<IATDeviceParent *>(f.device->AsInterface(IATDeviceParent::kTypeID)); AT_PORTABLE_TEST_ASSERT(context,!p->GetDeviceBus(2) && !f.device->AsInterface(0x12345678) && std::string(f.Bus().GetBusTag())=="serial" && std::string(f.Bus(1).GetBusTag())=="parallel"); return true;
}
bool ATTestAltirraRS232FactorySettings(ATPortableTestContext& context) {
	Machine f(Settings(1,true,true),false); ATPropertySet p; f.device->GetSettings(p); AT_PORTABLE_TEST_ASSERT(context,p.GetBool("baudex") && p.GetBool("unthrottled") && p.GetUint32("emulevel")==1); return true;
}
bool ATTestAltirraRS232Firmware(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.Firmware().GetFirmwareStatus()==ATDeviceFirmwareStatus::OK && !f.Firmware().ReloadFirmware() && !f.FirmwareBytes(kATFirmwareId_850Relocator).empty() && !f.FirmwareBytes(kATFirmwareId_850Handler).empty()); return true;
}
bool ATTestAltirraRS232CIORegistration(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.FindR()>=0 && f.OpenHLE()==0x60 && f.host->mCPU.GetY()==1);
	for (uint8 unit:{uint8(0),uint8(5),uint8(255)}) { uint8 bytes[4] {},aux[6] {}; uint32 actual=0; AT_PORTABLE_TEST_ASSERT(context,f.Open(unit)==kATCIOStat_UnkDevice && f.CIO().OnCIOClose(1,unit)==kATCIOStat_UnkDevice && f.CIO().OnCIOGetBytes(1,unit,bytes,1,actual)==kATCIOStat_UnkDevice && f.CIO().OnCIOPutBytes(1,unit,bytes,1,actual)==kATCIOStat_UnkDevice && actual==0 && f.CIO().OnCIOGetStatus(1,unit,bytes)==kATCIOStat_UnkDevice && f.CIO().OnCIOSpecial(1,unit,40,0,0,aux)==kATCIOStat_UnkDevice); } return true;
}
bool ATTestAltirraRS232ChannelIsolation(ATPortableTestContext& context) {
	Machine f; for (uint8 unit=1;unit<=4;++unit) { AT_PORTABLE_TEST_ASSERT(context,f.Open(unit)==1 && f.Put(Bytes(unit,'a'),unit).second==unit && f.Status(unit)[3]==unit); } for (uint8 unit=1;unit<=4;++unit) AT_PORTABLE_TEST_ASSERT(context,f.Status(unit)[3]==unit); f.Run(300000); for (uint8 unit=1;unit<=4;++unit) AT_PORTABLE_TEST_ASSERT(context,f.Status(unit)[3]==0 && f.CIO().OnCIOClose(1,unit)==1); return true;
}
bool ATTestAltirraRS232CIOBackpressure(ATPortableTestContext& context) {
	Machine f; auto s=f.Attach(); f.Open(); f.XIO(38,0x20); const auto r=f.Put(Bytes(33,'a')); AT_PORTABLE_TEST_ASSERT(context,r.first<0 && r.second==32 && f.Status()[3]==32 && f.CIO().OnCIOClose(1,1)<0); f.Run(2000000); AT_PORTABLE_TEST_ASSERT(context,Sent(*s)==Bytes(32,'a') && f.CIO().OnCIOClose(1,1)==1); return true;
}
bool ATTestAltirraRS232CIOLFBackpressure(ATPortableTestContext& context) {
	Machine f; auto s=f.Attach(); f.Open(); f.XIO(38,0x40); f.Put(Bytes(31,'a')); const auto r=f.Put({0x9B}); AT_PORTABLE_TEST_ASSERT(context,r.first<0 && r.second==0); f.Run(60000); AT_PORTABLE_TEST_ASSERT(context,f.Put({0x9B}).second==1); f.Run(2100000); Bytes expected(31,'a'); expected.insert(expected.end(),{13,10}); AT_PORTABLE_TEST_ASSERT(context,Sent(*s)==expected); return true;
}
bool ATTestAltirraRS232CIOInputTranslation(ATPortableTestContext& context) {
	for (uint8 mode:{uint8(0),uint8(0x10),uint8(0x20)}) { Machine f; auto s=f.Attach(); f.Open(); f.XIO(38,mode,'?'); f.XIO(40); for (uint8 c:{uint8(13),uint8(0xC1),uint8(0x1F),uint8('a')}) s->Queue(c); f.Run(250000); const Bytes expected=mode==0 ? Bytes({0x9B,'A',0x1F,'a'}) : mode==0x10 ? Bytes({0x9B,'A','?','a'}) : Bytes({13,0xC1,0x1F,'a'}); AT_PORTABLE_TEST_ASSERT(context,f.Get(4).second==expected); } return true;
}
bool ATTestAltirraRS232CIOOutputTranslation(ATPortableTestContext& context) {
	for (uint8 mode:{uint8(0),uint8(0x10),uint8(0x20)}) { Machine f; auto s=f.Attach(); f.Open(); f.XIO(38,mode); f.Put({0x1F,'a',0xC1,0x9B}); f.Run(300000); const Bytes expected=mode==0 ? Bytes({0x1F,'a','A',13}) : mode==0x10 ? Bytes({'a',13}) : Bytes({0x1F,'a',0xC1,0x9B}); AT_PORTABLE_TEST_ASSERT(context,Sent(*s)==expected); } return true;
}
bool ATTestAltirraRS232CIOParity(ATPortableTestContext& context) {
	for (uint8 parity=0;parity<4;++parity) { Machine f; auto s=f.Attach(); f.Open(); f.XIO(38,uint8(0x20|parity)); f.Put({1,3}); f.Run(130000); const Bytes expected=parity==0 ? Bytes({1,3}) : parity==1 ? Bytes({1,0x83}) : parity==2 ? Bytes({0x81,3}) : Bytes({0x81,0x83}); AT_PORTABLE_TEST_ASSERT(context,Sent(*s)==expected); } return true;
}
bool ATTestAltirraRS232CIOInputParity(ATPortableTestContext& context) {
	for (uint8 parity=0;parity<4;++parity) { Machine f; auto s=f.Attach(); f.Open(); f.XIO(38,uint8(0x20|(parity<<2))); s->Queue(0x81); s->Queue(0xFF); f.Run(130000); AT_PORTABLE_TEST_ASSERT(context,f.Get(2).second==(parity ? Bytes({1,0x7F}) : Bytes({0x81,0xFF}))); } return true;
}
bool ATTestAltirraRS232CIOBaudRates(ATPortableTestContext& context) {
	const uint32 baud[]={300,45,50,57,75,110,135,150,300,600,1200,1800,2400,4800,9600,19200},period[]={59659,393357,357955,314685,238636,162707,133069,119318,59659,29830,14915,9943,7457,3729,1864,932};
	for (uint8 index=0;index<16;++index) { Machine f; auto s=f.Attach(); f.XIO(36,index); f.Open(); f.XIO(38,0x20); f.Put({1,2}); f.Run(period[index]*2+1); AT_PORTABLE_TEST_ASSERT(context,s->sent==(std::vector<std::pair<uint32,uint8>>{{baud[index],1},{baud[index],2}}) && s->times[1]-s->times[0]==period[index]); } return true;
}
bool ATTestAltirraRS232ExtendedBaud(ATPortableTestContext& context) {
	for (const auto& rate:std::array<std::array<uint32,3>,3>{{{{1,57600,311}},{{3,115200,155}},{{0x40,230400,78}}}}) { Machine f(Settings(0,true)); auto s=f.Attach(); f.XIO(36,uint8(rate[0])); f.Open(); f.XIO(38,0x20); f.Put({1,2}); f.Run(rate[2]*2+1); AT_PORTABLE_TEST_ASSERT(context,s->sent==(std::vector<std::pair<uint32,uint8>>{{rate[1],1},{rate[1],2}}) && s->times[1]-s->times[0]==rate[2]); } return true;
}
bool ATTestAltirraRS232CIOUnthrottled(ATPortableTestContext& context) {
	Machine f(Settings(0,false,true)); auto s=f.Attach(); f.Open(); f.XIO(38,0x20); Bytes bytes(100); for (unsigned i=0;i<bytes.size();++i) bytes[i]=uint8(i); AT_PORTABLE_TEST_ASSERT(context,f.Put(bytes).second==bytes.size() && Sent(*s)==bytes); return true;
}
bool ATTestAltirraRS232CIOInputBuffer(ATPortableTestContext& context) {
	Machine f; auto s=f.Attach(); f.Open(); f.XIO(38,0x20); f.XIO(40); for (unsigned i=0;i<100;++i) s->Queue(uint8(i)); f.Run(2500000); AT_PORTABLE_TEST_ASSERT(context,f.Status()[1]==32 && s->input.size()==68); Bytes received=f.Get(16).second; f.Run(1100000); AT_PORTABLE_TEST_ASSERT(context,f.Status()[1]==32); auto next=f.Get(32).second; received.insert(received.end(),next.begin(),next.end()); for (unsigned i=0;i<52;++i) { f.Run(60000); const auto b=f.Get().second; received.insert(received.end(),b.begin(),b.end()); } AT_PORTABLE_TEST_ASSERT(context,received.size()==100); for (unsigned i=0;i<100;++i) AT_PORTABLE_TEST_ASSERT(context,received[i]==i); return true;
}
bool ATTestAltirraRS232CIOStatus(ATPortableTestContext& context) {
	Machine f; auto s=f.Attach(); f.Open(); AT_PORTABLE_TEST_ASSERT(context,f.Status()[1]==0); s->Lines(true,true,true); AT_PORTABLE_TEST_ASSERT(context,f.Status()[1]==0xA8 && f.Status()[1]==0xFC); s->Lines(false,false,false); AT_PORTABLE_TEST_ASSERT(context,f.Status()[1]==0x54 && f.Status()[1]==0); return true;
}
bool ATTestAltirraRS232CIOFraming(ATPortableTestContext& context) {
	Machine f; auto s=f.Attach(); f.Open(); f.XIO(38,0x20); s->Queue(0xA6,300,true); f.Run(60000); AT_PORTABLE_TEST_ASSERT(context,f.Get().second==Bytes{0xA6} && f.Status()[0]==0x80 && f.Status()[0]==0); return true;
}
bool ATTestAltirraRS232CIOControl(ATPortableTestContext& context) {
	Machine f; auto s=f.Attach(); AT_PORTABLE_TEST_ASSERT(context,!s->controls.back().mbDataTerminalReady && !s->controls.back().mbRequestToSend); f.Open(); f.XIO(34,0xC0); AT_PORTABLE_TEST_ASSERT(context,s->controls.back().mbDataTerminalReady && !s->controls.back().mbRequestToSend); f.XIO(34,0x30); AT_PORTABLE_TEST_ASSERT(context,s->controls.back().mbDataTerminalReady && s->controls.back().mbRequestToSend); f.device->ColdReset(); AT_PORTABLE_TEST_ASSERT(context,s->controls.back().mbDataTerminalReady && s->controls.back().mbRequestToSend); return true;
}
bool ATTestAltirraRS232CIOMonitoredLines(ATPortableTestContext& context) {
	Machine f; auto s=f.Attach(); f.Open(); f.XIO(36,0,7); f.XIO(40); AT_PORTABLE_TEST_ASSERT(context,f.Status()[0]&4); s->Lines(true,true,true); f.XIO(40); AT_PORTABLE_TEST_ASSERT(context,f.Status()[0]==0 && f.Status()[1]==0); return true;
}
bool ATTestAltirraRS232CIOAuxRestore(ATPortableTestContext& context) {
	Machine f; f.Open(1,0x0D); for (uint8 command:{uint8(32),uint8(34),uint8(36),uint8(38),uint8(40)}) { uint8 aux=0; AT_PORTABLE_TEST_ASSERT(context,f.XIO(command,0,0,1,&aux)==1 && aux==0x0D); } AT_PORTABLE_TEST_ASSERT(context,f.XIO(99)==kATCIOStat_NotSupported); return true;
}
bool ATTestAltirraRS232CIOBreak(ATPortableTestContext& context) {
	Machine f; f.Open(); f.Mem(ATKernelSymbols::BRKKEY,0); AT_PORTABLE_TEST_ASSERT(context,f.Get().first==kATCIOStat_Break && f.Put({'A'}).first==kATCIOStat_Break && f.Status()[3]==0); return true;
}
bool ATTestAltirraRS232CIOReset(ATPortableTestContext& context) {
	Machine f; auto s=f.Attach(); f.Open(); f.Put({'A','B'}); f.device->ColdReset(); f.Run(200000); AT_PORTABLE_TEST_ASSERT(context,s->sent.empty() && f.Status()[2]==0 && f.Status()[3]==0); return true;
}
bool ATTestAltirraRS232InitIdempotent(ATPortableTestContext& context) {
	Machine f; auto s=f.Attach(); f.Open(); f.XIO(38,0x20); f.Put({'A'}); f.device->Init(); f.Bind(*f.device); f.Run(60000); AT_PORTABLE_TEST_ASSERT(context,Sent(*s)==Bytes{'A'} && s->GetParent() && f.FindR()>=0); f.Stop(); AT_PORTABLE_TEST_ASSERT(context,!s->onStatus && !s->GetParent()); return true;
}
bool ATTestAltirraRS232Reinitialize(ATPortableTestContext& context) {
	Machine f(Settings(0,false,true)); auto old=f.Attach(); f.Stop(); AT_PORTABLE_TEST_ASSERT(context,!old->onStatus && !old->GetParent()); f.Restart(); auto s=f.Attach(); f.Open(); f.XIO(38,0x20); AT_PORTABLE_TEST_ASSERT(context,f.Put(Bytes(100,'a')).second==100 && Sent(*s)==Bytes(100,'a')); return true;
}
bool ATTestAltirraRS232Detach(ATPortableTestContext& context) {
	Machine f; auto s=f.Attach(); f.Bus().RemoveChildDevice(s); AT_PORTABLE_TEST_ASSERT(context,!s->onStatus && !s->GetParent()); s->Lines(true,true,true); AT_PORTABLE_TEST_ASSERT(context,f.Status()[1]==0); auto replacement=f.Attach(); replacement->Lines(true,false,true); AT_PORTABLE_TEST_ASSERT(context,f.Status()[1]==0x88); return true;
}
bool ATTestAltirraRS232Uninitialized(ATPortableTestContext& context) {
	Machine f(Settings(),false); f.device->ColdReset(); f.device->Shutdown(); f.device->Shutdown(); ATPropertySet p; f.device->GetSettings(p); AT_PORTABLE_TEST_ASSERT(context,!p.GetBool("baudex")); return true;
}
bool ATTestAltirraRS232MissingServices(ATPortableTestContext& context) {
	Machine f(Settings(),false); bool rejected=false; try { f.device->Init(); } catch (const MyError&) { rejected=true; } AT_PORTABLE_TEST_ASSERT(context,rejected); return true;
}
bool ATTestAltirraRS232ServiceRebind(ATPortableTestContext& context) {
	Machine other(Settings(),false); Machine f; AT_PORTABLE_TEST_ASSERT(context,f.FindR()>=0); f.CIO().InitCIO(other.hook->AsDeviceCIOManager()); AT_PORTABLE_TEST_ASSERT(context,f.FindR()<0 && other.FindR()>=0); other.Mem(ATKernelSymbols::BRKKEY,0); f.Open(); AT_PORTABLE_TEST_ASSERT(context,f.Put({'A'}).first==kATCIOStat_Break); other.Mem(ATKernelSymbols::BRKKEY,0xFF); static_cast<IATDeviceSIO *>(f.device->AsInterface(IATDeviceSIO::kTypeID))->InitSIO(&other.host->mManager); AT_PORTABLE_TEST_ASSERT(context,!f.Accel(0x53,4,0x40) && other.Accel(0x53,4,0x40)); return true;
}
bool ATTestAltirraRS232DirectDestruction(ATPortableTestContext& context) {
	Machine f; f.Stop(); g_ATDeviceDef850.mpFactoryFn(Settings(),~f.device); f.device->SetManager(&f.manager); f.Bind(*f.device); f.device->Init(); f.device->ColdReset(); auto s=f.Attach(); f.Open(); f.Put({'A'}); f.device=nullptr; f.Run(200000); s->Lines(true,true,true); AT_PORTABLE_TEST_ASSERT(context,s->sent.empty() && !s->onStatus && !s->GetParent()); return true;
}
