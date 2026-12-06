#include <at/attest/portabletest.h>
#include "blackboxportablefixture.h"
using namespace BlackBoxPortable;
namespace { void PrintLow(Machine& f,uint8 c) { f.VIA(12,0xEE); f.VIA(1,uint8(~c)); f.VIA(3,0xFF); f.VIA(12,0xCE); } }
bool ATTestAltirraBlackBoxSnapshotMemory(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Page(7,true,true); f->Write(0xD600,0xA6); f->Write(0xD1C0,3);
	const auto rom=f->Read(0xD800); auto saved=f->Save(); f->Page(0); f->Write(0xD600,0x69); f->Write(0xD1C0,0);
	f->Load(saved); f->Load(saved);
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==0xA6 && f->Read(0xD800)==rom);
	f->Page(0); AT_PORTABLE_TEST_ASSERT(context,f->Read(0xD600)==0); return true;
}
bool ATTestAltirraBlackBoxSnapshotTimer(ATPortableTestContext& context) {
	for(unsigned phase:{0,1,7,9}) {
		auto a=std::make_unique<Machine>(),b=std::make_unique<Machine>(); a->VIA(14,0xC0); a->VIA(4,7); a->VIA(5,0); a->Advance(phase);
		auto saved=a->Save(); b->Advance(1234); b->VIA(4,1); b->VIA(5,0); b->Load(saved); b->Load(saved);
		for(unsigned i=0;i<30;++i) {
			AT_PORTABLE_TEST_ASSERT(context,a->irqTarget.active==b->irqTarget.active && a->DebugVIA(4)==b->DebugVIA(4) && a->DebugVIA(5)==b->DebugVIA(5) && a->DebugVIA(13)==b->DebugVIA(13) && a->Read(0xD1C0)==b->Read(0xD1C0));
			if(a->irqTarget.active) { a->VIA(4); b->VIA(4); } a->Advance(1); b->Advance(1);
		}
	}
	return true;
}
bool ATTestAltirraBlackBoxSnapshotTX(ATPortableTestContext& context) {
	auto a=std::make_unique<Machine>(),b=std::make_unique<Machine>(); auto sa=a->AttachSerial(),sb=b->AttachSerial();
	a->SerialMode(); a->Write(0xD120,0xA6); a->Write(0xD120,0x69); a->Advance(400); auto saved=a->Save();
	b->Advance(1234); b->SerialMode(); b->Write(0xD120,0x37); b->Load(saved); b->Load(saved);
	for(unsigned i=0;i<1600;++i) { AT_PORTABLE_TEST_ASSERT(context,sa->sent==sb->sent && a->Debug(0xD121)==b->Debug(0xD121)); a->Advance(1); b->Advance(1); }
	AT_PORTABLE_TEST_ASSERT(context,sa->sent.size()==2); return true;
}
bool ATTestAltirraBlackBoxSnapshotRX(ATPortableTestContext& context) {
	auto a=std::make_unique<Machine>(),b=std::make_unique<Machine>(); auto sa=a->AttachSerial(),sb=b->AttachSerial();
	sa->Queue(0xA6); a->SerialMode(); a->Advance(400); auto saved=a->Save(); sb->Queue(0x69); b->Advance(1234); b->Load(saved);
	AT_PORTABLE_TEST_ASSERT(context,sb->reads==0);
	b->Advance(532); AT_PORTABLE_TEST_ASSERT(context,b->irqTarget.active && b->Read(0xD120)==0xA6);
	b->Read(0xD121); b->Advance(932);
	AT_PORTABLE_TEST_ASSERT(context,b->Read(0xD120)==0x69 && sb->reads==1); return true;
}
bool ATTestAltirraBlackBoxSnapshotButtons(ATPortableTestContext& context) {
	auto a=std::make_unique<Machine>(),b=std::make_unique<Machine>(); a->VIA(14,0x90);
	a->device->ActivateButton(kATDeviceButton_BlackBoxMenu,true); a->VIA(0); a->Advance(10000); auto saved=a->Save();
	b->Advance(1234); b->Load(saved);
	AT_PORTABLE_TEST_ASSERT(context,b->device->IsButtonDepressed(kATDeviceButton_BlackBoxMenu) && !(b->Read(0xD1C0)&8));
	b->Advance(159999); AT_PORTABLE_TEST_ASSERT(context,b->device->IsButtonDepressed(kATDeviceButton_BlackBoxMenu));
	b->Advance(1); AT_PORTABLE_TEST_ASSERT(context,!b->device->IsButtonDepressed(kATDeviceButton_BlackBoxMenu) && (b->Read(0xD1C0)&8)); return true;
}
bool ATTestAltirraBlackBoxSnapshotPrinter(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto p=f->AttachPrinter(); PrintLow(*f,0xA6); auto saved=f->Save();
	f->VIA(12,0xEE); f->VIA(1,0x37); f->Load(saved); f->Load(saved);
	AT_PORTABLE_TEST_ASSERT(context,p->bytes==(Bytes{0xA6}) && f->DebugVIA(12)==0xCE);
	f->VIA(12,0xEE); f->VIA(12,0xCE);
	AT_PORTABLE_TEST_ASSERT(context,p->bytes==(Bytes{0xA6,0xA6})); return true;
}
bool ATTestAltirraBlackBoxSnapshotSCSIRecovery(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Disk(); auto saved=f->Save();
	AT_PORTABLE_TEST_ASSERT(context,f->SCSISelect()); f->Load(saved);
	ATSnapshotStatus status {}; f->device->GetSnapshotStatus(status);
	AT_PORTABLE_TEST_ASSERT(context,!status.mbInDiskTransfer && !status.mbPartialAccuracy && (f->DebugVIA(0)&0x40));
	auto r=f->Execute({0x25,0,0,0,0,0,0,0,0,0}); AT_PORTABLE_TEST_ASSERT(context,Good(r)); return true;
}
bool ATTestAltirraBlackBoxSnapshotNull(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Page(7); f->Write(0xD600,0xA6); f->VIA(14,0xC0); f->VIA(4,0); f->VIA(5,0); f->Advance(2);
	f->Load(nullptr); f->Page(7); f->Advance(200000);
	AT_PORTABLE_TEST_ASSERT(context,!f->irqTarget.active && !f->DebugVIA(13) && f->Read(0xD600)==0); return true;
}
