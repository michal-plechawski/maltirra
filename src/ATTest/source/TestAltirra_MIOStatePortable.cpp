#include <at/attest/portabletest.h>
#include "mioportablefixture.h"
using namespace MIOPortable;

bool ATTestAltirraMIOSnapshotMemory(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Page(0xABC); f->Write(0xD600,0xA6); f->Write(0xD6FF,0x37);
	auto saved=f->Save(); f->Page(0xABC); f->Write(0xD600,0x69); f->Page(0); f->Load(saved); f->Load(saved);
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==0xA6 && f->Read(0xD6FF)==0x37);
	f->Page(0); AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==0); return true;
}
bool ATTestAltirraMIOSnapshotROM(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();
	for(int bank=-1;bank<4;++bank) { f->Bank(bank); const auto c=f->Read(0xD800); auto saved=f->Save();
		f->Bank(bank==0?1:0); f->Load(saved); f->Load(saved); AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD800)==c);
	}
	return true;
}
bool ATTestAltirraMIOSnapshotRAMEnable(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Page(0xFED); f->Write(0xD600,0xA6); f->Page(0xFED,false); auto saved=f->Save();
	f->Page(0); f->Load(saved); AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==0xEA);
	f->Control(0x6F); AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==0xA6); return true;
}
bool ATTestAltirraMIOSnapshotTX(ATPortableTestContext& context) {
	auto a=std::make_unique<Machine>(),b=std::make_unique<Machine>(); auto sa=a->AttachSerial(),sb=b->AttachSerial();
	a->SerialMode(); a->Write(kACIA,0xA6); a->Write(kACIA,0x69); a->Advance(400); auto saved=a->Save();
	b->Advance(1234); b->SerialMode(); b->Write(kACIA,0x37); b->Load(saved); b->Load(saved);
	for(unsigned i=0;i<1600;++i) { AT_PORTABLE_TEST_ASSERT(context,sa->sent==sb->sent && a->Debug(kACIA+1)==b->Debug(kACIA+1)); a->Advance(1); b->Advance(1); }
	AT_PORTABLE_TEST_ASSERT(context,sa->sent.size()==2); return true;
}
bool ATTestAltirraMIOSnapshotRX(ATPortableTestContext& context) {
	auto a=std::make_unique<Machine>(),b=std::make_unique<Machine>(); auto sa=a->AttachSerial(),sb=b->AttachSerial();
	sa->Queue(0xA6); a->SerialMode(); a->Advance(400); auto saved=a->Save(); sb->Queue(0x69); b->Advance(1234); b->Load(saved);
	AT_PORTABLE_TEST_ASSERT(context,sb->reads==0); b->Advance(532);
	AT_PORTABLE_TEST_ASSERT(context,b->irqTarget.active && b->Read(kACIA)==0xA6); b->Read(kACIA+1); b->Advance(932);
	AT_PORTABLE_TEST_ASSERT(context,b->Read(kACIA)==0x69 && sb->reads==1); return true;
}
bool ATTestAltirraMIOSnapshotPrinterIRQ(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Control(0xC0); auto saved=f->Save(); f->Control(0x40);
	f->Load(saved); f->Load(saved); AT_PORTABLE_TEST_ASSERT(context,f->irqTarget.active && (f->Read(kModem)&0x18)==0x18);
	f->Control(0x40); AT_PORTABLE_TEST_ASSERT(context,!f->irqTarget.active); return true;
}
bool ATTestAltirraMIOSnapshotPrinterLatch(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto p=f->AttachPrinter(); f->Write(kData,0xA6); f->Control(0); auto saved=f->Save();
	f->Control(0x40); f->Write(kData,0x69); f->Load(saved); f->Load(saved);
	AT_PORTABLE_TEST_ASSERT(context,p->bytes==(Bytes{0xA6})); f->Control(0x40);
	AT_PORTABLE_TEST_ASSERT(context,p->bytes==(Bytes{0xA6,0xA6})); return true;
}
bool ATTestAltirraMIOSnapshotSerialInputs(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto serial=f->AttachSerial(); auto saved=f->Save();
	ATDeviceSerialStatus s {}; s.mbCarrierDetect=s.mbClearToSend=true; serial->Status(s); f->Load(saved);
	AT_PORTABLE_TEST_ASSERT(context,(f->Read(kModem)&7)==5 && !f->irqTarget.active); return true;
}
bool ATTestAltirraMIOSnapshotSCSIRecovery(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Disk(); auto saved=f->Save(); AT_PORTABLE_TEST_ASSERT(context,f->SCSISelect()); f->Load(saved);
	ATSnapshotStatus status {}; f->device->GetSnapshotStatus(status);
	AT_PORTABLE_TEST_ASSERT(context,!status.mbInDiskTransfer && !status.mbPartialAccuracy && (f->Debug(kStatus)&0x20));
	f->Advance(10000); auto r=f->Execute({0x25,0,0,0,0,0,0,0,0,0}); AT_PORTABLE_TEST_ASSERT(context,Good(r)); return true;
}
bool ATTestAltirraMIOSnapshotNull(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Page(7); f->Write(0xD600,0xA6); f->Control(0xC0); f->SerialMode(); f->Write(kACIA,0x37);
	f->Load(nullptr); f->Advance(10000);
	AT_PORTABLE_TEST_ASSERT(context,!f->irqTarget.active && f->Read(0xD800)==0xEA && !f->Debug(kACIA+2));
	f->Control(0x40); f->Page(7); AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==0); return true;
}
