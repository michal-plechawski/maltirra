#include <vd2/system/binary.h>
#include <at/attest/portabletest.h>
#include "blackboxportablefixture.h"
#include "blackboxfloppyportablefixture.h"
using namespace BlackBoxPortable;
namespace {
	void Print(Machine& f,uint8 c) { f.VIA(12,0xEE); f.VIA(1,uint8(~c)); f.VIA(3,0xFF); f.VIA(12,0xCE); f.VIA(12,0xEE); }
}
bool ATTestAltirraBlackBoxSerialStatus(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); ATDeviceSerialStatus status {}; status.mbCarrierDetect=status.mbClearToSend=status.mbDataSetReady=true;
	auto serial=f->AttachSerial(status);
	AT_PORTABLE_TEST_ASSERT(context,(f->Read(0xD1C0)&0xE0)==0xE0);
	status.mbClearToSend=false; serial->Status(status);
	AT_PORTABLE_TEST_ASSERT(context,(f->Read(0xD1C0)&0xE0)==0xA0);
	f->device->GetDeviceBus(0)->RemoveChildDevice(serial);
	AT_PORTABLE_TEST_ASSERT(context,!serial->GetParent() && !serial->onStatus && !serial->onRead && !(f->Read(0xD1C0)&0xE0)); return true;
}
bool ATTestAltirraBlackBoxSerialControls(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto serial=f->AttachSerial();
	for(bool rts:{false,true}) for(bool dtr:{false,true}) {
		f->PIA(2,rts?0x3C:0x34); f->PIA(3,dtr?0x3C:0x34);
		AT_PORTABLE_TEST_ASSERT(context,!serial->controls.empty() && serial->controls.back().mbRequestToSend==rts && serial->controls.back().mbDataTerminalReady==dtr);
	}
	return true;
}
bool ATTestAltirraBlackBoxSerialTX(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto serial=f->AttachSerial(); f->SerialMode();
	for(unsigned value=0;value<256;++value) { f->Write(0xD120,uint8(value)); f->Advance(932);
		AT_PORTABLE_TEST_ASSERT(context,serial->sent.size()==value+1 && serial->sent.back()==std::make_pair(19200U,uint8(value)));
	}
	return true;
}
bool ATTestAltirraBlackBoxSerialRX(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto serial=f->AttachSerial(); serial->Queue(0xA6); f->SerialMode(); f->Advance(932);
	AT_PORTABLE_TEST_ASSERT(context,f->irqTarget.active && (f->Read(0xD1C0)&1) && f->Debug(0xD120)==0xA6);
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD120)==0xA6 && f->irqTarget.active);
	f->Read(0xD121); AT_PORTABLE_TEST_ASSERT(context,!f->irqTarget.active && !(f->Read(0xD1C0)&1)); return true;
}
bool ATTestAltirraBlackBoxSerialReadReady(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto serial=f->AttachSerial(); f->SerialMode(); serial->Queue(0x69); f->Advance(932);
	AT_PORTABLE_TEST_ASSERT(context,serial->reads==1 && f->Read(0xD120)==0x69); return true;
}
bool ATTestAltirraBlackBoxSerialFrame(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto serial=f->AttachSerial(); f->SerialMode(0x29); f->Write(0xD120,0xA6); f->Advance(1024);
	AT_PORTABLE_TEST_ASSERT(context,serial->sent.empty()); f->Advance(1);
	AT_PORTABLE_TEST_ASSERT(context,serial->sent.size()==1 && serial->sent.back()==std::make_pair(19200U,uint8(0xA6)));
	f->SerialMode(9,0x7F); f->Write(0xD120,0xE3); f->Advance(653);
	AT_PORTABLE_TEST_ASSERT(context,serial->sent.size()==2 && serial->sent.back().second==3); return true;
}
bool ATTestAltirraBlackBoxIRQOverlap(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto serial=f->AttachSerial(); f->SerialMode();
	for(unsigned order=0;order<2;++order) {
		serial->Queue(0x69); f->VIA(14,0xC0); f->VIA(4,0); f->VIA(5,0); f->Advance(932);
		AT_PORTABLE_TEST_ASSERT(context,f->irqTarget.active && (f->Read(0xD1C0)&3)==3);
		if(order) f->VIA(4); else f->Read(0xD121);
		AT_PORTABLE_TEST_ASSERT(context,f->irqTarget.active && (f->Read(0xD1C0)&3)==(order?1:2));
		if(order) f->Read(0xD121); else f->VIA(4);
		AT_PORTABLE_TEST_ASSERT(context,!f->irqTarget.active); f->Read(0xD120);
	}
	return true;
}
bool ATTestAltirraBlackBoxPrinter(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto p=f->AttachPrinter();
	for(unsigned c=0;c<256;++c) Print(*f,uint8(c));
	AT_PORTABLE_TEST_ASSERT(context,p->bytes.size()==256 && !f->printing.creates);
	for(unsigned c=0;c<256;++c) AT_PORTABLE_TEST_ASSERT(context,p->bytes[c]==c);
	f->VIA(12,0xCE); const auto count=p->bytes.size(); f->VIA(1,0xA6); f->Advance(10);
	AT_PORTABLE_TEST_ASSERT(context,p->bytes.size()==count); return true;
}
bool ATTestAltirraBlackBoxPrinterFallback(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); AT_PORTABLE_TEST_ASSERT(context,!f->printing.creates);
	Print(*f,0xA6); Print(*f,0x69);
	AT_PORTABLE_TEST_ASSERT(context,f->printing.creates==1 && f->printing.output->bytes==(Bytes{0xA6,0x69}));
	auto p=f->AttachPrinter(); Print(*f,0x37);
	AT_PORTABLE_TEST_ASSERT(context,p->bytes==(Bytes{0x37}) && f->printing.output->bytes.size()==2);
	f->device->GetDeviceBus(2)->RemoveChildDevice(p); Print(*f,0xE3);
	AT_PORTABLE_TEST_ASSERT(context,f->printing.creates==2 && f->printing.output->bytes.back()==0xE3); return true;
}
bool ATTestAltirraBlackBoxSCSICapacity(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Disk(); auto r=f->Execute({0x25,0,0,0,0,0,0,0,0,0});
	AT_PORTABLE_TEST_ASSERT(context,Good(r) && r.data.size()==8 && VDReadUnalignedBEU32(r.data.data())==31 && VDReadUnalignedBEU32(r.data.data()+4)==512); return true;
}
bool ATTestAltirraBlackBoxSCSIReadWrite(ATPortableTestContext& context) {
	for(unsigned size:{256,512}) { Config c; c.blockSize=size; auto f=std::make_unique<Machine>(c); auto disk=f->Disk();
		auto r=f->Execute({0x08,0,0,1,1,0}); auto expected=f->Stored(*disk,size/512);
		AT_PORTABLE_TEST_ASSERT(context,Good(r) && r.data==Bytes(expected.begin()+size%512,expected.begin()+size%512+size));
		Bytes bytes(size); for(unsigned i=0;i<size;++i) bytes[i]=uint8(0xA6^i);
		const auto before=f->Stored(*disk,(3*size)/512); r=f->Execute({0x0A,0,0,3,1,0},bytes);
		AT_PORTABLE_TEST_ASSERT(context,Good(r)); auto after=f->Stored(*disk,(3*size)/512);
		AT_PORTABLE_TEST_ASSERT(context,std::equal(bytes.begin(),bytes.end(),after.begin()+(3*size)%512));
		if(size==256) AT_PORTABLE_TEST_ASSERT(context,std::equal(before.begin(),before.begin()+256,after.begin()));
	}
	return true;
}
bool ATTestAltirraBlackBoxSCSIReadOnly(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto disk=f->Disk(0x37,true); auto before=f->Stored(*disk,0);
	auto r=f->Execute({0x0A,0,0,0,1,0}); AT_PORTABLE_TEST_ASSERT(context,Good(r,0x82));
	r=f->Execute({0x03,0,0,0,4,0}); AT_PORTABLE_TEST_ASSERT(context,Good(r,0x82) && r.data.size()==4 && r.data[0]==0x17 && f->Stored(*disk,0)==before); return true;
}
bool ATTestAltirraBlackBoxSCSIRemove(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto a=f->Disk(0x10),b=f->Disk(0x20),c=f->Disk(0x30);
	f->device->GetDeviceBus(1)->RemoveChildDevice(b); AT_PORTABLE_TEST_ASSERT(context,!b->GetParent());
	auto r=f->Execute({0x08,0,0,0,1,0},{},1); AT_PORTABLE_TEST_ASSERT(context,Good(r) && r.data[0]==0x30);
	auto d=f->Disk(0x40); r=f->Execute({0x08,0,0,0,1,0},{},2); AT_PORTABLE_TEST_ASSERT(context,Good(r) && r.data[0]==0x40);
	VDStringW prefix; f->device->GetDeviceBus(1)->GetChildDevicePrefix(2,prefix);
	AT_PORTABLE_TEST_ASSERT(context,prefix==L"SCSI ID 2: "); return true;
}
bool ATTestAltirraBlackBoxSCSIOwnership(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto a=f->Disk(); f->device->GetDeviceBus(1)->AddChildDevice(a);
	vdfastvector<IATDevice *> children; f->device->GetDeviceBus(1)->GetChildDevices(children);
	AT_PORTABLE_TEST_ASSERT(context,children.size()==1 && children[0]==a.get()); return true;
}
bool ATTestAltirraBlackBoxSCSIReset(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Disk(); AT_PORTABLE_TEST_ASSERT(context,f->SCSISelect());
	ATSnapshotStatus status {}; f->device->GetSnapshotStatus(status);
	AT_PORTABLE_TEST_ASSERT(context,status.mbPartialAccuracy && status.mbInDiskTransfer);
	f->SCSIReset(); AT_PORTABLE_TEST_ASSERT(context,f->DebugVIA(0)&0x40);
	auto r=f->Execute({0x25,0,0,0,0,0,0,0,0,0}); AT_PORTABLE_TEST_ASSERT(context,Good(r)); return true;
}
bool ATTestAltirraBlackBoxSCSIHotDetach(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto disk=f->Disk(); AT_PORTABLE_TEST_ASSERT(context,f->SCSISelect());
	f->device->GetDeviceBus(1)->RemoveChildDevice(disk); f->Advance(100000);
	AT_PORTABLE_TEST_ASSERT(context,(f->DebugVIA(0)&0x40) && !f->SCSISelect()); return true;
}
bool ATTestAltirraBlackBoxSCSIBlockSettings(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Disk(); ATPropertySet p; f->device->GetSettings(p); p.SetUint32("blksize",256); f->device->SetSettings(p);
	auto r=f->Execute({0x25,0,0,0,0,0,0,0,0,0});
	AT_PORTABLE_TEST_ASSERT(context,Good(r) && VDReadUnalignedBEU32(r.data.data())==63 && VDReadUnalignedBEU32(r.data.data()+4)==256); return true;
}
bool ATTestAltirraBlackBoxFloppyBridge(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto child=std::make_unique<BlackBoxFloppyPortable::Machine>();
	f->device->GetDeviceBus(3)->AddChildDevice(child->device); f->Write(0xD142,0xA6);
	AT_PORTABLE_TEST_ASSERT(context,child->device->DebugReadByteVIA(2)==0xA6 && f->Debug(0xD162)==0xA6);
	f->device->GetDeviceBus(3)->RemoveChildDevice(child->device);
	AT_PORTABLE_TEST_ASSERT(context,!child->device->GetParent()); return true;
}
bool ATTestAltirraBlackBoxSCSILifecycle(ATPortableTestContext& context) {
	ATSCSIBusEmulator bus; bus.Shutdown(); ATScheduler scheduler; bus.Init(&scheduler);
	bus.SetControl(0,0x55|kATSCSICtrlState_SEL|kATSCSICtrlState_RST,0xFF|kATSCSICtrlState_All);
	bus.Shutdown(); bus.Shutdown(); AT_PORTABLE_TEST_ASSERT(context,bus.GetBusState()==0xFF); return true;
}
