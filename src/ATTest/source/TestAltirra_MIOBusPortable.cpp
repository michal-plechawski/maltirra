#include <vd2/system/binary.h>
#include <at/attest/portabletest.h>
#include "mioportablefixture.h"
using namespace MIOPortable;

bool ATTestAltirraMIOSerialStatus(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); ATDeviceSerialStatus s {}; s.mbCarrierDetect=s.mbDataSetReady=s.mbClearToSend=true;
	auto serial=f->AttachSerial(s); AT_PORTABLE_TEST_ASSERT(context,(f->Read(kModem)&7)==7);
	for(unsigned bits=0;bits<8;++bits) { s.mbCarrierDetect=bool(bits&1); s.mbDataSetReady=bool(bits&2); s.mbClearToSend=bool(bits&4); serial->Status(s);
		AT_PORTABLE_TEST_ASSERT(context,(f->Read(kModem)&7)==bits);
	}
	f->device->GetDeviceBus(0)->RemoveChildDevice(serial);
	AT_PORTABLE_TEST_ASSERT(context,!serial->GetParent() && !serial->onStatus && !serial->onRead && !(f->Read(kModem)&7)); return true;
}
bool ATTestAltirraMIOSerialControls(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto serial=f->AttachSerial();
	for(uint8 command:{uint8(0),uint8(1),uint8(9),uint8(8)}) { f->Write(kACIA+2,command);
		AT_PORTABLE_TEST_ASSERT(context,!serial->controls.empty() && serial->controls.back().mbDataTerminalReady==bool(command&1) && serial->controls.back().mbRequestToSend==bool(command&0x1C));
	}
	return true;
}
bool ATTestAltirraMIOSerialTX(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto serial=f->AttachSerial(); f->SerialMode();
	for(unsigned c=0;c<256;++c) { f->Write(kACIA,uint8(c)); f->Advance(932);
		AT_PORTABLE_TEST_ASSERT(context,serial->sent.size()==c+1 && serial->sent.back()==std::make_pair(19200U,uint8(c)));
	}
	return true;
}
bool ATTestAltirraMIOSerialRX(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto serial=f->AttachSerial(); serial->Queue(0xA6); f->SerialMode(); f->Advance(932);
	AT_PORTABLE_TEST_ASSERT(context,f->irqTarget.active && (f->Read(kModem)&0x18)==0x10 && f->Debug(kACIA)==0xA6);
	AT_PORTABLE_TEST_ASSERT(context,f->Read(kACIA)==0xA6 && f->irqTarget.active);
	f->Read(kACIA+1); AT_PORTABLE_TEST_ASSERT(context,!f->irqTarget.active && !(f->Read(kModem)&0x18)); return true;
}
bool ATTestAltirraMIOSerialReadReady(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto serial=f->AttachSerial(); f->SerialMode(); serial->Queue(0x69); f->Advance(932);
	AT_PORTABLE_TEST_ASSERT(context,serial->reads==1 && f->Read(kACIA)==0x69); return true;
}
bool ATTestAltirraMIOSerialFrame(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto serial=f->AttachSerial(); f->SerialMode(0x29); f->Write(kACIA,0xA6); f->Advance(1024);
	AT_PORTABLE_TEST_ASSERT(context,serial->sent.empty()); f->Advance(1);
	AT_PORTABLE_TEST_ASSERT(context,serial->sent.size()==1 && serial->sent.back()==std::make_pair(19200U,uint8(0xA6)));
	f->SerialMode(9,0x7F); f->Write(kACIA,0xE3); f->Advance(653);
	AT_PORTABLE_TEST_ASSERT(context,serial->sent.size()==2 && serial->sent.back().second==3); return true;
}
bool ATTestAltirraMIOPrinter(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto p=f->AttachPrinter();
	for(unsigned c=0;c<256;++c) f->Print(uint8(c));
	AT_PORTABLE_TEST_ASSERT(context,p->bytes.size()==256 && !f->printing.creates);
	for(unsigned c=0;c<256;++c) AT_PORTABLE_TEST_ASSERT(context,p->bytes[c]==c);
	f->Control(0x40); f->Control(0x40); AT_PORTABLE_TEST_ASSERT(context,p->bytes.size()==256); return true;
}
bool ATTestAltirraMIOPrinterFallback(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); AT_PORTABLE_TEST_ASSERT(context,!f->printing.creates);
	f->Print(0xA6); f->Print(0x69);
	AT_PORTABLE_TEST_ASSERT(context,f->printing.creates==1 && f->printing.output->bytes==(Bytes{0xA6,0x69}));
	auto p=f->AttachPrinter(); f->Print(0x37);
	AT_PORTABLE_TEST_ASSERT(context,p->bytes==(Bytes{0x37}) && f->printing.output->bytes.size()==2);
	f->device->GetDeviceBus(2)->RemoveChildDevice(p); f->Print(0xE3);
	AT_PORTABLE_TEST_ASSERT(context,f->printing.creates==2 && f->printing.output->bytes.back()==0xE3); return true;
}
bool ATTestAltirraMIOPrinterIRQ(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Control(0xC0);
	AT_PORTABLE_TEST_ASSERT(context,f->irqTarget.active && (f->Read(kModem)&0x18)==0x18);
	f->Control(0x40); AT_PORTABLE_TEST_ASSERT(context,!f->irqTarget.active && !(f->Read(kModem)&0x18)); return true;
}
bool ATTestAltirraMIOIRQOverlap(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto serial=f->AttachSerial(); f->SerialMode();
	for(unsigned order=0;order<2;++order) { serial->Queue(0x69); f->Control(0xC0); f->Advance(932);
		AT_PORTABLE_TEST_ASSERT(context,f->irqTarget.active && (f->Read(kModem)&0x18)==0x18);
		if(order) f->Control(0x40); else f->Read(kACIA+1);
		AT_PORTABLE_TEST_ASSERT(context,f->irqTarget.active && (f->Read(kModem)&0x18)==(order?0x10:0x18));
		if(order) f->Read(kACIA+1); else f->Control(0x40);
		AT_PORTABLE_TEST_ASSERT(context,!f->irqTarget.active && !(f->Read(kModem)&0x18)); f->Read(kACIA);
	}
	return true;
}
bool ATTestAltirraMIOSCSICapacity(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Disk(); auto r=f->Execute({0x25,0,0,0,0,0,0,0,0,0});
	AT_PORTABLE_TEST_ASSERT(context,Good(r) && r.data.size()==8 && VDReadUnalignedBEU32(r.data.data())==63 && VDReadUnalignedBEU32(r.data.data()+4)==256); return true;
}
bool ATTestAltirraMIOSCSIReadWrite(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto disk=f->Disk(); auto expected=f->Stored(*disk,0); auto r=f->Execute({0x08,0,0,1,1,0});
	AT_PORTABLE_TEST_ASSERT(context,Good(r) && r.data==Bytes(expected.begin()+256,expected.end()));
	Bytes data(256); for(unsigned i=0;i<data.size();++i) data[i]=uint8(0xA6^i);
	const auto before=f->Stored(*disk,1); r=f->Execute({0x0A,0,0,3,1,0},data);
	AT_PORTABLE_TEST_ASSERT(context,Good(r)); auto after=f->Stored(*disk,1);
	AT_PORTABLE_TEST_ASSERT(context,std::equal(data.begin(),data.end(),after.begin()+256) && std::equal(before.begin(),before.begin()+256,after.begin())); return true;
}
bool ATTestAltirraMIOSCSIMultiBlock(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto disk=f->Disk(); Bytes data(3*256);
	for(unsigned i=0;i<data.size();++i) data[i]=uint8(i*17+i/256);
	auto r=f->Execute({0x0A,0,0,1,3,0},data); AT_PORTABLE_TEST_ASSERT(context,Good(r));
	r=f->Execute({0x08,0,0,1,3,0}); AT_PORTABLE_TEST_ASSERT(context,Good(r) && r.data==data); return true;
}
bool ATTestAltirraMIOSCSIReadOnly(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto disk=f->Disk(0x37,true); auto before=f->Stored(*disk,0);
	auto r=f->Execute({0x0A,0,0,0,1,0}); AT_PORTABLE_TEST_ASSERT(context,Good(r,0x82));
	r=f->Execute({0x03,0,0,0,4,0}); AT_PORTABLE_TEST_ASSERT(context,Good(r,0x82) && r.data.size()==4 && r.data[0]==0x17 && f->Stored(*disk,0)==before); return true;
}
bool ATTestAltirraMIOSCSIRemove(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto a=f->Disk(0x10),b=f->Disk(0x20),c=f->Disk(0x30);
	f->device->GetDeviceBus(1)->RemoveChildDevice(b); AT_PORTABLE_TEST_ASSERT(context,!b->GetParent());
	auto r=f->Execute({0x08,0,0,0,1,0},{},1); AT_PORTABLE_TEST_ASSERT(context,Good(r) && r.data[0]==0x30);
	f->device->GetDeviceBus(1)->RemoveChildDevice(a); r=f->Execute({0x08,0,0,0,1,0}); AT_PORTABLE_TEST_ASSERT(context,Good(r) && r.data[0]==0x30);
	auto d=f->Disk(0x40); r=f->Execute({0x08,0,0,0,1,0},{},1); AT_PORTABLE_TEST_ASSERT(context,Good(r) && r.data[0]==0x40); return true;
}
bool ATTestAltirraMIOSCSIOwnership(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto a=f->Disk(); f->device->GetDeviceBus(1)->AddChildDevice(a);
	vdfastvector<IATDevice *> children; f->device->GetDeviceBus(1)->GetChildDevices(children);
	AT_PORTABLE_TEST_ASSERT(context,children.size()==1 && children[0]==a.get());
	VDStringW prefix; f->device->GetDeviceBus(1)->GetChildDevicePrefix(0,prefix);
	AT_PORTABLE_TEST_ASSERT(context,prefix==L"SCSI ID 0: "); return true;
}
bool ATTestAltirraMIOSCSIReset(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Disk(); AT_PORTABLE_TEST_ASSERT(context,f->SCSISelect());
	ATSnapshotStatus status {}; f->device->GetSnapshotStatus(status); AT_PORTABLE_TEST_ASSERT(context,status.mbPartialAccuracy && status.mbInDiskTransfer);
	f->SCSIReset(); AT_PORTABLE_TEST_ASSERT(context,f->Debug(kStatus)&0x20);
	auto r=f->Execute({0x25,0,0,0,0,0,0,0,0,0}); AT_PORTABLE_TEST_ASSERT(context,Good(r)); return true;
}
bool ATTestAltirraMIOSCSIDebugReads(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Disk(); AT_PORTABLE_TEST_ASSERT(context,f->SCSISelect());
	const auto pins=f->Debug(kStatus); f->Debug(0xD1E0); f->Debug(kData); f->Advance(2);
	AT_PORTABLE_TEST_ASSERT(context,f->Debug(kStatus)==pins); f->Read(0xD1E0);
	AT_PORTABLE_TEST_ASSERT(context,f->Debug(kStatus)&0x20); f->Read(kStatus); return true;
}
bool ATTestAltirraMIOSCSIHotDetach(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto disk=f->Disk(); AT_PORTABLE_TEST_ASSERT(context,f->SCSISelect());
	f->device->GetDeviceBus(1)->RemoveChildDevice(disk); f->Advance(10000);
	AT_PORTABLE_TEST_ASSERT(context,(f->Debug(kStatus)&0x20) && !f->SCSISelect()); return true;
}
bool ATTestAltirraMIOSCSIDeferredHandshake(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Disk(); AT_PORTABLE_TEST_ASSERT(context,f->SCSISelect());
	AT_PORTABLE_TEST_ASSERT(context,!(f->Debug(kStatus)&0x80)); f->SCSIData(0x25);
	AT_PORTABLE_TEST_ASSERT(context,f->Debug(kStatus)&0x80); f->Advance(1);
	AT_PORTABLE_TEST_ASSERT(context,!(f->Debug(kStatus)&0x80)); f->SCSIReset();
	auto r=f->Execute({0x25,0,0,0,0,0,0,0,0,0}); AT_PORTABLE_TEST_ASSERT(context,Good(r)); return true;
}
