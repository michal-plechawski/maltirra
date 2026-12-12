#include <at/attest/portabletest.h>
#include "pbidiskportablefixture.h"
using namespace PBIDiskPortable;
bool ATTestAltirraPBIDiskCIOEntries(ATPortableTestContext& context) {
	auto f=std::make_unique<CioMachine>(); auto& d=f->Add(); f->OpenArgs(); f->Command(0);
	AT_PORTABLE_TEST_ASSERT(context,d.opens==1 && d.filename=="H:TEST" && d.channel==1 && d.deviceNo==1 && f->cio.h.mCPU.GetY()==1);
	d.input={0xA6}; f->Command(2); AT_PORTABLE_TEST_ASSERT(context,d.gets==1 && f->cio.h.mCPU.GetA()==0xA6);
	f->cio.h.mCPU.SetA(0x69); f->Command(3); AT_PORTABLE_TEST_ASSERT(context,d.puts==1 && d.output==std::vector<uint8>{0x69});
	f->Command(4); AT_PORTABLE_TEST_ASSERT(context,d.statuses==1 && f->cio.Mem(ATKernelSymbols::DVSTAT)==0x41);
	f->cio.Mem(ATKernelSymbols::ICCOMZ,0x20); f->cio.Word(ATKernelSymbols::ICBALZ,0x4000); f->cio.Word(ATKernelSymbols::ICBLLZ,3); f->Command(5);
	AT_PORTABLE_TEST_ASSERT(context,d.specials==1 && d.command==0x20 && d.address==0x4000 && d.length==3);
	f->Command(1); AT_PORTABLE_TEST_ASSERT(context,d.closes==1 && (f->cio.h.mCPU.GetP()&0x41)==1); return true;
}
bool ATTestAltirraPBIDiskCIOMissing(ATPortableTestContext& context) {
	auto f=std::make_unique<CioMachine>(); auto& d=f->Add(); f->OpenArgs("Q:MISSING"); f->cio.h.mCPU.SetP(0x60); f->Command(0);
	AT_PORTABLE_TEST_ASSERT(context,d.opens==0 && (f->cio.h.mCPU.GetP()&0x41)==1 && f->cio.h.mCPU.GetY()==kATCIOStat_UnkDevice);
	auto& printer=f->cio.Add('P'); f->cio.Establish(); f->OpenArgs("P:"); f->cio.h.mCPU.SetP(0x60); f->Command(0);
	AT_PORTABLE_TEST_ASSERT(context,printer.opens==0 && !(f->cio.h.mCPU.GetP()&0x41)); return true;
}
bool ATTestAltirraPBIDiskCIOPoll(ATPortableTestContext& context) {
	auto f=std::make_unique<CioMachine>(); auto& d=f->Add(); f->OpenArgs(); f->Command(0); unsigned calls=0;
	d.onGet=[&](void *p,uint32,uint32& actual) -> sint32 { actual=0; if(++calls<3) return -1; *static_cast<uint8 *>(p)=0xA6; actual=1; return 1; };
	f->Command(2); AT_PORTABLE_TEST_ASSERT(context,f->cio.h.mCPU.GetP()&0x40); f->Command(6); f->Command(6);
	AT_PORTABLE_TEST_ASSERT(context,calls==3 && f->cio.h.mCPU.GetA()==0xA6 && (f->cio.h.mCPU.GetP()&0x41)==1 && f->cio.h.mCPU.GetS()==0xFD); return true;
}
bool ATTestAltirraPBIDiskFirmwareCIO(ATPortableTestContext& context) {
	auto f=std::make_unique<CioMachine>(); auto& d=f->Add(); f->OpenArgs();
	AT_PORTABLE_TEST_ASSERT(context,f->Run(f->Entry(0)) && d.opens==1); d.input={0xA6};
	AT_PORTABLE_TEST_ASSERT(context,f->Run(f->Entry(2)) && f->cio.h.mCPU.GetA()==0xA6 && d.gets==1);
	f->cio.h.mCPU.SetA(0x69); AT_PORTABLE_TEST_ASSERT(context,f->Run(f->Entry(3)) && d.output==std::vector<uint8>{0x69});
	AT_PORTABLE_TEST_ASSERT(context,f->Run(f->Entry(4)) && d.statuses==1);
	f->cio.Mem(ATKernelSymbols::ICCOMZ,0x20); AT_PORTABLE_TEST_ASSERT(context,f->Run(f->Entry(5)) && d.specials==1);
	AT_PORTABLE_TEST_ASSERT(context,f->Run(f->Entry(1)) && d.closes==1); return true;
}
bool ATTestAltirraPBIDiskFirmwarePoll(ATPortableTestContext& context) {
	auto f=std::make_unique<CioMachine>(); auto& d=f->Add(); f->OpenArgs(); f->Command(0); unsigned calls=0;
	d.onGet=[&](void *p,uint32,uint32& actual) -> sint32 { actual=0; if(++calls<4) return -1; *static_cast<uint8 *>(p)=0x6B; actual=1; return 1; };
	AT_PORTABLE_TEST_ASSERT(context,f->Run(f->Entry(2)) && calls==4 && f->cio.h.mCPU.GetA()==0x6B && !(f->cio.h.mCPU.GetP()&0x40)); return true;
}
bool ATTestAltirraPBIDiskFirmwareInit(ATPortableTestContext& context) {
	auto f=std::make_unique<CioMachine>(); f->cio.Mem(ATKernelSymbols::SHPDVS,0x80); f->cio.Mem(ATKernelSymbols::PDVMSK,1);
	AT_PORTABLE_TEST_ASSERT(context,f->Run(0xD819) && f->cio.Mem(ATKernelSymbols::PDVMSK)==0x81); return true;
}
bool ATTestAltirraPBIDiskFirmwareIRQ(ATPortableTestContext& context) {
	auto f=std::make_unique<CioMachine>(); f->cio.h.mCPU.SetA(0xA6); f->cio.h.mCPU.SetX(0x10); f->cio.h.mCPU.SetY(0x69);
	AT_PORTABLE_TEST_ASSERT(context,f->Run(0xD808) && f->cio.h.mCPU.GetA()==0xA6 && f->cio.h.mCPU.GetX()==0x10 && f->cio.h.mCPU.GetY()==0x69); return true;
}
bool ATTestAltirraPBIDiskSIOEnable(ATPortableTestContext& context) {
	auto f=std::make_unique<SioMachine>(); f->endpoint.mpAccel=[](const ATDeviceSIORequest&) { return IATDeviceSIO::kCmdResponse_Send_ACK_Complete; };
	f->Request(); f->sio.mCPU.SetP(0x21); f->sio.Mem(0xDCEF,0); AT_PORTABLE_TEST_ASSERT(context,f->endpoint.mRequests.empty() && !(f->sio.mCPU.GetP()&1));
	f->mount->device->SetSIOHookEnabled(true); f->sio.Mem(0xDCEF,0);
	AT_PORTABLE_TEST_ASSERT(context,f->endpoint.mRequests.size()==1 && (f->sio.mCPU.GetP()&1));
	f->mount->device->SetSIOHookEnabled(false); f->sio.Mem(0xDCEF,0); AT_PORTABLE_TEST_ASSERT(context,f->endpoint.mRequests.size()==1 && !(f->sio.mCPU.GetP()&1)); return true;
}
bool ATTestAltirraPBIDiskSIORead(ATPortableTestContext& context) {
	auto f=std::make_unique<SioMachine>(); const uint8 bytes[]={0x11,0xA6,0xFF,0x80};
	f->endpoint.mpAccel=[&](const ATDeviceSIORequest&) { f->endpoint.mInterface->HandleCommand(bytes,4,true); return IATDeviceSIO::kCmdResponse_Start; };
	f->mount->device->SetSIOHookEnabled(true); f->Request(); f->sio.Mem(ATKernelSymbols::CRITIC,7); f->sio.Mem(0xDCEF,0);
	for(unsigned i=0;i<4;++i) AT_PORTABLE_TEST_ASSERT(context,f->sio.Mem(uint16(0x4000+i))==bytes[i]);
	AT_PORTABLE_TEST_ASSERT(context,(f->sio.mCPU.GetP()&1) && f->sio.Mem(ATKernelSymbols::DSTATS)==1 && f->sio.Mem(ATKernelSymbols::CRITIC)==7); return true;
}
bool ATTestAltirraPBIDiskSIOWrite(ATPortableTestContext& context) {
	auto f=std::make_unique<SioMachine>(); f->endpoint.mpAccel=[&](const ATDeviceSIORequest&) { auto& i=*f->endpoint.mInterface; i.BeginCommand(); i.ReceiveData(7,4,true); i.EndCommand(); return IATDeviceSIO::kCmdResponse_Start; };
	f->mount->device->SetSIOHookEnabled(true); f->Request(true); for(unsigned i=0;i<4;++i) f->sio.Mem(uint16(0x4000+i),uint8(0xA6+i)); f->sio.Mem(0xDCEF,0);
	AT_PORTABLE_TEST_ASSERT(context,f->endpoint.mReceived==std::vector<std::vector<uint8>>({{0xA6,0xA7,0xA8,0xA9}}) && f->endpoint.mChecksums.back() && f->endpoint.mReceiveIds.back()==7); return true;
}
bool ATTestAltirraPBIDiskSIOFirmware(ATPortableTestContext& context) {
	auto f=std::make_unique<SioMachine>(); const uint8 bytes[]={0x11,0xA6,0xFF,0x80};
	f->endpoint.mpAccel=[&](const ATDeviceSIORequest&) { f->endpoint.mInterface->HandleCommand(bytes,4,true); return IATDeviceSIO::kCmdResponse_Start; };
	f->mount->device->SetSIOHookEnabled(true); f->Request(); AT_PORTABLE_TEST_ASSERT(context,f->Run(0xD805) && (f->sio.mCPU.GetP()&1));
	for(unsigned i=0;i<4;++i) AT_PORTABLE_TEST_ASSERT(context,f->sio.Mem(uint16(0x4000+i))==bytes[i]); return true;
}
bool ATTestAltirraPBIDiskSIOGuard(ATPortableTestContext& context) {
	auto f=std::make_unique<SioMachine>(); f->endpoint.mpAccel=[](const ATDeviceSIORequest&) { return IATDeviceSIO::kCmdResponse_Send_ACK_Complete; };
	f->mount->device->SetSIOHookEnabled(true); f->Request(); f->sio.mCPU.SetP(0x24); f->sio.Mem(0xDCEF,0);
	AT_PORTABLE_TEST_ASSERT(context,!(f->sio.mCPU.GetP()&1) && f->endpoint.mRequests.empty()); return true;
}
