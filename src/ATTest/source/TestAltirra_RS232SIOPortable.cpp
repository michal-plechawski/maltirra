#include <at/attest/portabletest.h>
#include "rs232portablefixture.h"
using namespace RS232Portable;
bool ATTestAltirraRS232EmulationLevels(ATPortableTestContext& context) {
	Machine f; for (uint32 level:{2U,1U,0U,99U}) { f.device->SetSettings(Settings(level)); ATPropertySet p; f.device->GetSettings(p); AT_PORTABLE_TEST_ASSERT(context,(f.FindR()>=0)==(level!=2) && p.GetUint32("emulevel",0)==(level<3 ? level : 0)); } return true;
}
bool ATTestAltirraRS232SIOPoll(ATPortableTestContext& context) {
	for (uint32 level:{1U,2U}) { Machine f(Settings(level)); for (unsigned i=0;i<25;++i) AT_PORTABLE_TEST_ASSERT(context,!f.Accel(0x3F,12)); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x3F,12)); const auto b=f.Transfer(12); const auto relocator=f.FirmwareBytes(kATFirmwareId_850Relocator); const unsigned n=level==1 ? 7 : unsigned(relocator.size()); AT_PORTABLE_TEST_ASSERT(context,b==Bytes({0x50,1,0x21,0x40,0,5,8,0,uint8(n),uint8(n>>8),0,0}) && !f.Accel(0x3F,12)); f.device->ColdReset(); for (unsigned i=0;i<25;++i) f.Accel(0x3F,12); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x3F,12)); } return true;
}
bool ATTestAltirraRS232SIOPollInterrupted(ATPortableTestContext& context) {
	Machine f(Settings(2)); for (unsigned i=0;i<20;++i) f.Accel(0x3F,12); f.Accel(0x53,2); for (unsigned i=0;i<25;++i) AT_PORTABLE_TEST_ASSERT(context,!f.Accel(0x3F,12)); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x3F,12)); return true;
}
bool ATTestAltirraRS232SIOFirmwareDownload(ATPortableTestContext& context) {
	Machine f(Settings(2)); const auto relocator=f.FirmwareBytes(kATFirmwareId_850Relocator),handler=f.FirmwareBytes(kATFirmwareId_850Handler); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x21,uint16(relocator.size())) && f.Transfer(unsigned(relocator.size()))==relocator && f.Accel(0x26,uint16(handler.size())) && f.Transfer(unsigned(handler.size()))==handler); return true;
}
bool ATTestAltirraRS232SIOStub(ATPortableTestContext& context) {
	Machine f(Settings(1)); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x21,7) && f.Transfer(7)==Bytes({0,1,0,5,6,5,0x60}) && !f.Accel(0x26,100) && !f.Accel(0x53,2)); return true;
}
bool ATTestAltirraRS232SIODiskBoot(ATPortableTestContext& context) {
	Machine f(Settings(2)); for (unsigned i=0;i<25;++i) AT_PORTABLE_TEST_ASSERT(context,!f.Accel(0x53,4,0x31)); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x53,4,0x31) && f.Transfer(4)==Bytes({0,0xFF,0xFE,0})); const auto bytes=f.FirmwareBytes(kATFirmwareId_850Relocator);
	for (uint16 sector=1;sector<=3;++sector) { AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x52,128,0x31,sector)); Bytes expected(128); const unsigned offset=(sector-1)*128; if (offset<bytes.size()) std::copy_n(bytes.begin()+offset,std::min<size_t>(128,bytes.size()-offset),expected.begin()); AT_PORTABLE_TEST_ASSERT(context,f.Transfer(128)==expected); }
	AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x52,128,0x31,0) && f.Mem(ATKernelSymbols::DSTATS)==0x8B && !f.Accel(0x53,4,0x31) && !f.Accel(0x52,128,0x31,1)); return true;
}
bool ATTestAltirraRS232SIOHandlerBus(ATPortableTestContext& context) {
	Machine f(Settings(2)); const auto handler=f.FirmwareBytes(kATFirmwareId_850Handler); f.host->ReceiveClock(); f.host->Command(0x50,0x26); Bytes expected {'A','C'}; expected.insert(expected.end(),handler.begin(),handler.end()); expected.push_back(ATComputeSIOChecksum(handler.data(),uint32(handler.size()))); AT_PORTABLE_TEST_ASSERT(context,f.Collect(uint32(handler.size()*1100+10000))==expected); return true;
}
bool ATTestAltirraRS232SIOStatusAndControl(ATPortableTestContext& context) {
	Machine f(Settings(2)); auto s=f.Attach(); s->Lines(true,true,true); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x53,2) && f.Transfer(2)==Bytes({0,0xA8}) && f.Accel(0x53,2) && f.Transfer(2)==Bytes({0,0xFC})); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x41,0,0x50,0xF0) && s->controls.back().mbDataTerminalReady && s->controls.back().mbRequestToSend); return true;
}
bool ATTestAltirraRS232SIOStreamMetadata(ATPortableTestContext& context) {
	Machine f(Settings(2)); auto s=f.Attach(); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x42,0,0x50,14) && f.Accel(0x58,9,0x50,12) && f.Transfer(9)==Bytes({86,0xA0,0,0xA0,86,0xA0,0,0xA0,0x78})); return true;
}
bool ATTestAltirraRS232SIOStreamTransmit(ATPortableTestContext& context) {
	Machine f(Settings(2)); auto s=f.Attach(); f.Accel(0x42,0,0x50,14); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x58,9,0x50,12)); for (uint8 c:{uint8(0),uint8(0xA6),uint8(0xFF)}) { f.Raw(c,186); f.Run(2000); } AT_PORTABLE_TEST_ASSERT(context,s->sent==(std::vector<std::pair<uint32,uint8>>{{9600,0},{9600,0xA6},{9600,0xFF}})); return true;
}
bool ATTestAltirraRS232SIOStreamReceive(ATPortableTestContext& context) {
	Machine f(Settings(2)); auto s=f.Attach(); f.Accel(0x42,0,0x50,14); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x58,9,0x50,12)); f.ReceiveClock(186); s->Queue(0xA6,9600); AT_PORTABLE_TEST_ASSERT(context,f.Collect(20000)==Bytes{0xA6}); return true;
}
bool ATTestAltirraRS232SIOStreamCancel(ATPortableTestContext& context) {
	for (bool accelerated:{false,true}) { Machine f(Settings(2)); auto s=f.Attach(); f.Accel(0x58,9,0x50,12); if (accelerated) AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x53,2)); else { f.host->mMachine.mChips.mPOKEY.SetCommandLine(true); f.host->mMachine.mChips.mPOKEY.SetCommandLine(false); } f.Raw(0xA6); f.Run(100000); AT_PORTABLE_TEST_ASSERT(context,s->sent.empty()); } return true;
}
bool ATTestAltirraRS232SIOZeroClock(ATPortableTestContext& context) {
	Machine f(Settings(2)); auto s=f.Attach(); f.Accel(0x58,9,0x50,12); f.Raw(0xA6,0); AT_PORTABLE_TEST_ASSERT(context,f.Status()[3]==0); f.Run(100000); AT_PORTABLE_TEST_ASSERT(context,s->sent.empty()); return true;
}
bool ATTestAltirraRS232SIOFormatLimits(ATPortableTestContext& context) {
	for (uint8 baud:{uint8(0x10),uint8(0x1A),uint8(0x20),uint8(0x30)}) for (uint8 direction:{uint8(4),uint8(8),uint8(12)}) { Machine f(Settings(2)); f.Accel(0x42,0,0x50,baud); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x58,9,0x50,direction) && (f.Mem(ATKernelSymbols::DSTATS)==1)==(baud!=0x1A && direction==4)); } return true;
}
bool ATTestAltirraRS232SIOBlockWrite(ATPortableTestContext& context) {
	for (uint8 n:{uint8(1),uint8(32),uint8(64)}) { Machine f(Settings(2)); auto s=f.Attach(); f.Accel(0x42,0,0x50,14); Bytes data(64); for (unsigned i=0;i<data.size();++i) data[i]=uint8(i); const auto reply=f.Block(0x50,0x57,data,n); AT_PORTABLE_TEST_ASSERT(context,reply==Bytes({'A','A','C'}) && Sent(*s)==Bytes(data.begin(),data.begin()+n)); } return true;
}
bool ATTestAltirraRS232SIOBlockChecksum(ATPortableTestContext& context) {
	Machine f(Settings(2)); auto s=f.Attach(); f.Accel(0x42,0,0x50,14); AT_PORTABLE_TEST_ASSERT(context,f.Block(0x50,0x57,Bytes(64,'a'),64,false)==Bytes({'A','N'}) && s->sent.empty()); return true;
}
bool ATTestAltirraRS232SIOBlockAccelerated(ATPortableTestContext& context) {
	Machine f(Settings(2)); auto s=f.Attach(); Bytes expected; for (unsigned block=0;block<2;++block) { for (unsigned i=0;i<64;++i) { const uint8 c=uint8(block*64+i); f.Mem(uint16(0x4000+i),c); expected.push_back(c); } AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x57,64,0x50,64,0x80) && f.Mem(ATKernelSymbols::DSTATS)==1 && Sent(*s)==expected); } return true;
}
bool ATTestAltirraRS232SIOBlockCompletion(ATPortableTestContext& context) {
	Machine f(Settings(2)); auto s=f.Attach(); f.Accel(0x42,0,0x50,14); f.host->ReceiveClock(); f.host->Command(0x50,0x57,64); AT_PORTABLE_TEST_ASSERT(context,f.Collect(4000)==Bytes{'A'}); Bytes data(64,'a'); for (uint8 c:data) f.Raw(c,93); f.Raw(ATComputeSIOChecksum(data.data(),uint32(data.size())),93); AT_PORTABLE_TEST_ASSERT(context,f.Collect(10000)==Bytes{'A'} && s->sent.size()<64); AT_PORTABLE_TEST_ASSERT(context,f.Collect(150000)==Bytes{'C'} && Sent(*s)==data); return true;
}
bool ATTestAltirraRS232SIOBlockReset(ATPortableTestContext& context) {
	Machine f(Settings(2)); auto s=f.Attach(); f.Accel(0x42,0,0x50,14); f.host->ReceiveClock(); f.host->Command(0x50,0x57,64); AT_PORTABLE_TEST_ASSERT(context,f.Collect(4000)==Bytes{'A'}); Bytes data(64,'a'); for (uint8 c:data) f.Raw(c,93); f.Raw(ATComputeSIOChecksum(data.data(),uint32(data.size())),93); AT_PORTABLE_TEST_ASSERT(context,f.Collect(5000)==Bytes{'A'}); f.device->ColdReset(); const auto n=s->sent.size(); AT_PORTABLE_TEST_ASSERT(context,f.Collect(200000).empty() && s->sent.size()==n && n<64); AT_PORTABLE_TEST_ASSERT(context,f.Block(0x50,0x57,data,64)==Bytes({'A','A','C'})); return true;
}
bool ATTestAltirraRS232SIOBlockLimits(ATPortableTestContext& context) {
	Machine f(Settings(2)); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x57,0,0x50,0,0x80) && f.Mem(ATKernelSymbols::DSTATS)==1 && f.Accel(0x57,64,0x50,65,0x80) && f.Mem(ATKernelSymbols::DSTATS)==0x8B); return true;
}
bool ATTestAltirraRS232SIOFramingStatus(ATPortableTestContext& context) {
	Machine f(Settings(2)); auto s=f.Attach(); f.Accel(0x58,9,0x50,12); s->Queue(0xA6,300,true); f.Run(60000); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x53,2) && f.Transfer(2)[0]==0x80 && f.Accel(0x53,2) && f.Transfer(2)[0]==0); return true;
}
bool ATTestAltirraRS232Printer(ATPortableTestContext& context) {
	Machine f; auto p=f.AttachPrinter(); Bytes line(40,0xCC); line[0]='H'; line[1]='i'; line[2]=0x9B; AT_PORTABLE_TEST_ASSERT(context,f.Block(0x40,0x57,line)==Bytes({'A','A','C'})); line[0]=0x9B; AT_PORTABLE_TEST_ASSERT(context,f.Block(0x41,0x57,line)==Bytes({'A','A','C'}) && p->bytes==Bytes({'H','i',13,32,13}) && f.output.GetOutputCount()==0); return true;
}
bool ATTestAltirraRS232PrinterStatus(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x53,4,0x40,0x4E) && f.Transfer(4)==Bytes({0x80,0,30,0})); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x53,4,0x41,0x53) && f.Transfer(4)==Bytes({0x80,0x4E,30,0})); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x57,40,0x40,0x53,0x80) && f.Mem(ATKernelSymbols::DSTATS)==0x8B && f.Accel(0x53,4,0x40) && f.Transfer(4)[0]==0x81); return true;
}
bool ATTestAltirraRS232PrinterChecksum(ATPortableTestContext& context) {
	Machine f; auto p=f.AttachPrinter(); AT_PORTABLE_TEST_ASSERT(context,f.Block(0x40,0x57,Bytes(40,'a'),0x4E,false)==Bytes({'A','N'}) && p->bytes.empty()); return true;
}
bool ATTestAltirraRS232PrinterFallback(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.output.GetOutputCount()==0 && f.Block(0x40,0x57,Bytes(40,'a'))==Bytes({'A','A','C'}) && f.output.GetOutputCount()==1); vdrefptr<ATPrinterOutput> document(&f.output.GetOutput(0)); const auto n=document->GetLength(); AT_PORTABLE_TEST_ASSERT(context,n>0); auto p=f.AttachPrinter(); f.Block(0x40,0x57,Bytes(40,'b')); AT_PORTABLE_TEST_ASSERT(context,p->bytes==Bytes(40,'b') && document->GetLength()==n); return true;
}
bool ATTestAltirraRS232PrinterAfterModeChange(ATPortableTestContext& context) {
	Machine f; f.device->SetSettings(Settings(2)); f.device->SetSettings(Settings()); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x53,4,0x40) && f.Transfer(4)[0]==0x80); return true;
}
bool ATTestAltirraRS232PrinterTruncated(ATPortableTestContext& context) {
	Machine f; auto p=f.AttachPrinter(); f.Mem(0x4000,'a'); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x57,1,0x40,0x4E,0x80) && f.Mem(ATKernelSymbols::DSTATS)==0x90 && p->bytes.empty()); return true;
}
bool ATTestAltirraRS232PrinterMissingService(ATPortableTestContext& context) {
	Machine f; f.manager.RegisterService<IATPrinterOutputManager>(nullptr); AT_PORTABLE_TEST_ASSERT(context,f.Block(0x40,0x57,Bytes(40,'a'))==Bytes({'A','A','E'}) && f.output.GetOutputCount()==0); return true;
}
