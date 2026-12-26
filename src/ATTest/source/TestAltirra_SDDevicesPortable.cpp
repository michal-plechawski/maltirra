// Exercise the complete original SD device implementations through real SIO.
#include <at/attest/portabletest.h>
#include "sddevicesportablefixture.h"
using namespace ATSDDeviceTest;
extern const ATDeviceDefinition g_ATDeviceDefSDrive,g_ATDeviceDefSIO2SD;

bool ATTestAltirraSDriveRead(ATPortableTestContext& context) {
	Media media; auto f=std::make_unique<SDrive>(); f->Attach(media); const auto expected=media.Read(3);
	AT_PORTABLE_TEST_ASSERT(context,f->Sector(3) && f->Request(0xde,0x40,512) && f->Status()==1 && f->Data(512)==expected);
	AT_PORTABLE_TEST_ASSERT(context,(f->indicators.activity==std::vector<std::pair<bool,uint32>>({{false,3}}))); return true;
}
bool ATTestAltirraSDriveWrite(ATPortableTestContext& context) {
	Media media; auto f=std::make_unique<SDrive>(); f->Attach(media); const auto before=media.Read(1,3),data=Pattern();
	AT_PORTABLE_TEST_ASSERT(context,f->Sector(2)); f->Data(data); AT_PORTABLE_TEST_ASSERT(context,f->Request(0xdf,0x80,512) && f->Status()==1 && media.Read(2)==data);
	const auto after=media.Read(1,3); AT_PORTABLE_TEST_ASSERT(context,std::equal(before.begin(),before.begin()+512,after.begin()) && std::equal(before.begin()+1024,before.end(),after.begin()+1024)); return true;
}
bool ATTestAltirraSDriveBounds(ATPortableTestContext& context) {
	Media media; auto f=std::make_unique<SDrive>(); f->Attach(media);
	AT_PORTABLE_TEST_ASSERT(context,f->Sector(7) && f->Request(0xde,0x40,512) && f->Status()==1 && f->Data(512)==media.Read(7));
	for(uint32 lba:{8U,0xffffffffU}) { AT_PORTABLE_TEST_ASSERT(context,f->Sector(lba)); const Bytes sentinel(512,0xee); f->Data(sentinel);
		AT_PORTABLE_TEST_ASSERT(context,f->Request(0xde,0x40,512) && f->Status()!=1 && f->Data(512)==sentinel);
		const auto before=media.Read(0,8); f->Data(Pattern()); AT_PORTABLE_TEST_ASSERT(context,f->Request(0xdf,0x80,512) && f->Status()!=1 && media.Read(0,8)==before);
	}
	return true;
}
bool ATTestAltirraSDriveMissingAndReadOnly(ATPortableTestContext& context) {
	auto f=std::make_unique<SDrive>(); const Bytes sentinel(512,0xee); f->Data(sentinel);
	AT_PORTABLE_TEST_ASSERT(context,f->Request(0xde,0x40,512) && f->Status()!=1 && f->Data(512)==sentinel);
	f->Data(Pattern()); AT_PORTABLE_TEST_ASSERT(context,f->Request(0xdf,0x80,512) && f->Status()!=1);
	Media media(false); f->Attach(media); const auto before=media.Read(0); AT_PORTABLE_TEST_ASSERT(context,f->Request(0xdf,0x80,512) && f->Status()!=1 && media.Read(0)==before); return true;
}
bool ATTestAltirraSDriveShortTransfers(ATPortableTestContext& context) {
	Media media; auto f=std::make_unique<SDrive>(); f->Attach(media); AT_PORTABLE_TEST_ASSERT(context,f->Sector(1)); const auto before=media.Read(0,8);
	f->Data(Bytes(511,0xa5)); const bool write=f->Request(0xdf,0x80,511); AT_PORTABLE_TEST_ASSERT(context,(!write || f->Status()!=1) && media.Read(0,8)==before);
	f->Data({7,0,0}); const bool address=f->Request(0xdd,0x80,3); AT_PORTABLE_TEST_ASSERT(context,!address || f->Status()!=1);
	AT_PORTABLE_TEST_ASSERT(context,f->Request(0xde,0x40,512) && f->Status()==1 && f->Data(512)==media.Read(1));
	for(uint16 length:{511,513}) { const Bytes sentinel(512,0xee); f->Data(sentinel); AT_PORTABLE_TEST_ASSERT(context,!f->Request(0xde,0x40,length) && f->Data(512)==sentinel); }
	AT_PORTABLE_TEST_ASSERT(context,!f->Request(0xde,0x80,512)); return true;
}
bool ATTestAltirraSDriveAddressing(ATPortableTestContext& context) {
	auto f=std::make_unique<SDrive>(); f->Data({0,0,0,0});
	for(uint8 address:{0x71,0x72,0x73,0x74}) AT_PORTABLE_TEST_ASSERT(context,f->Request(0xdd,0x80,4,0,0,address) && f->Status()==1);
	for(uint8 address:{0x70,0x75,0x31}) AT_PORTABLE_TEST_ASSERT(context,!f->Request(0xdd,0x80,4,0,0,address));
	AT_PORTABLE_TEST_ASSERT(context,!f->Request(0x53,0x40,4)); return true;
}
bool ATTestAltirraSDriveWireRead(ATPortableTestContext& context) {
	Media media; auto f=std::make_unique<SDrive>(); f->Attach(media); AT_PORTABLE_TEST_ASSERT(context,f->Sector(4)); f->ReceiveClock(); f->WireCommand(0xde);
	auto expected=media.Read(4); expected.push_back(ATComputeSIOChecksum(expected.data(),uint32(expected.size()))); expected.insert(expected.begin(),{'A','C'});
	AT_PORTABLE_TEST_ASSERT(context,f->bus->Collect(1050000)==expected); return true;
}
bool ATTestAltirraSDriveWireWrite(ATPortableTestContext& context) {
	Media media; auto f=std::make_unique<SDrive>(); f->Attach(media); AT_PORTABLE_TEST_ASSERT(context,f->Sector(5)); f->ReceiveClock(); f->WireCommand(0xdf);
	AT_PORTABLE_TEST_ASSERT(context,f->bus->Collect(6000)==Bytes({'A'})); const auto data=Pattern(); f->WireData(data);
	AT_PORTABLE_TEST_ASSERT(context,f->bus->Collect(8000)==Bytes({'A','C'}) && media.Read(5)==data); return true;
}
bool ATTestAltirraSDriveChecksumAbort(ATPortableTestContext& context) {
	Media media; auto f=std::make_unique<SDrive>(); f->Attach(media); AT_PORTABLE_TEST_ASSERT(context,f->Sector(2)); const auto before=media.Read(0,8); f->ReceiveClock(); f->WireCommand(0xdf);
	AT_PORTABLE_TEST_ASSERT(context,f->bus->Collect(6000)==Bytes({'A'})); f->WireData(Pattern(),false);
	AT_PORTABLE_TEST_ASSERT(context,f->bus->Collect(8000)==Bytes({'N'}) && media.Read(0,8)==before);
	f->WireCommand(0xdf); AT_PORTABLE_TEST_ASSERT(context,f->bus->Collect(6000)==Bytes({'A'}));
	for(unsigned i=0;i<50;++i) f->bus->mManager.PokeyWriteSIO(0xa5,false,93,0,false,false);
	f->bus->mManager.WarmReset(); AT_PORTABLE_TEST_ASSERT(context,media.Read(0,8)==before); return true;
}
bool ATTestAltirraSDriveResetAndMedia(ATPortableTestContext& context) {
	Media media; auto f=std::make_unique<SDrive>(); f->Attach(media); AT_PORTABLE_TEST_ASSERT(context,f->Sector(7)); f->device->ColdReset();
	AT_PORTABLE_TEST_ASSERT(context,f->Request(0xde,0x40,512) && f->Status()==1 && f->Data(512)==media.Read(0));
	f->ChildBus()->RemoveChildDevice(media.disk); f->Data(Bytes(512,0xee)); AT_PORTABLE_TEST_ASSERT(context,f->Request(0xde,0x40,512) && f->Status()!=1 && f->Data(512)==Bytes(512,0xee));
	f->Attach(media); AT_PORTABLE_TEST_ASSERT(context,f->Request(0xde,0x40,512) && f->Status()==1 && f->Data(512)==media.Read(0)); return true;
}
bool ATTestAltirraSDriveLifecycle(ATPortableTestContext& context) {
	auto f=std::make_unique<SDrive>(); f->device->Shutdown(); f->ReceiveClock(); f->WireCommand(0xdd); AT_PORTABLE_TEST_ASSERT(context,f->bus->Collect(6000).empty());
	f->device->Init(); f->device->InitIndicators(&f->indicators); f->device->InitSIO(&f->bus->mManager); f->device->ColdReset(); AT_PORTABLE_TEST_ASSERT(context,f->Sector(0)); return true;
}
bool ATTestAltirraSDriveHighSpeed(ATPortableTestContext& context) {
	Media media; auto f=std::make_unique<SDrive>(); f->Attach(media); f->ReceiveClock(); f->WireCommand(0xc1,6); AT_PORTABLE_TEST_ASSERT(context,f->bus->Collect(6000).empty());
	f->ReceiveClock(6); f->WireCommand(0xde,0,0,26); AT_PORTABLE_TEST_ASSERT(context,f->bus->Collect(6000).empty()); f->WireCommand(0xde,0,0,26);
	auto expected=media.Read(0); expected.push_back(ATComputeSIOChecksum(expected.data(),uint32(expected.size()))); expected.insert(expected.begin(),{'A','C'});
	AT_PORTABLE_TEST_ASSERT(context,f->bus->Collect(160000)==expected); f->device->ColdReset(); f->WireCommand(0xde,0,0,26); AT_PORTABLE_TEST_ASSERT(context,f->bus->Collect(6000).empty()); return true;
}
bool ATTestAltirraSIO2SDStatus(ATPortableTestContext& context) {
	auto f=std::make_unique<SIO2SD>(); AT_PORTABLE_TEST_ASSERT(context,f->Request(0x00,0x40,1) && f->Status()==1 && f->Data(1)==Bytes({1}));
	AT_PORTABLE_TEST_ASSERT(context,f->Request(0x11,0x40,1) && f->Status()==1 && f->Data(1)==Bytes({0x31})); return true;
}
bool ATTestAltirraSIO2SDMappings(ATPortableTestContext& context) {
	auto f=std::make_unique<SIO2SD>(); for(uint8 count=0;count<=4;++count) { const unsigned entries=count ? count : 1; Bytes expected(entries*54);
		for(unsigned i=0;i<entries;++i) std::fill_n(expected.begin()+i*54,39,' ');
		AT_PORTABLE_TEST_ASSERT(context,f->Request(0x01,0x40,uint16(expected.size()),0,count) && f->Status()==1 && f->Data(uint16(expected.size()))==expected);
	}
	AT_PORTABLE_TEST_ASSERT(context,f->Request(0x01,0x40,54,0,5) && f->Status()==0x8b); return true;
}
bool ATTestAltirraSIO2SDDirectory(ATPortableTestContext& context) {
	auto f=std::make_unique<SIO2SD>(); for(uint8 count=0;count<=4;++count) { const uint16 size=(count ? count : 1)*54;
		AT_PORTABLE_TEST_ASSERT(context,f->Request(0x04,0x40,size,0,count) && f->Status()==1 && f->Data(size)==Bytes(size,0));
	}
	AT_PORTABLE_TEST_ASSERT(context,f->Request(0x04,0x40,54,0,5) && f->Status()==0x8b);
	Bytes directory(54,' '); directory[0]='\\'; AT_PORTABLE_TEST_ASSERT(context,f->Request(0x08,0x40,54) && f->Status()==1 && f->Data(54)==directory);
	AT_PORTABLE_TEST_ASSERT(context,f->Request(0x0a,0x40,2) && f->Status()==1 && f->Data(2)==Bytes(2,0)); return true;
}
bool ATTestAltirraSIO2SDWrites(ATPortableTestContext& context) {
	auto f=std::make_unique<SIO2SD>(); f->Data(Bytes(39,'X')); AT_PORTABLE_TEST_ASSERT(context,f->Request(0x09,0x80,16) && f->Status()==1 && f->Request(0x20,0x80,39) && f->Status()==1);
	AT_PORTABLE_TEST_ASSERT(context,f->Request(0x07,0,0) && f->Status()==1 && f->Request(0x14,0x40,15) && f->Status()==1 && f->Data(15)==Bytes(15,0)); return true;
}
bool ATTestAltirraSIO2SDUnhandled(ATPortableTestContext& context) {
	auto f=std::make_unique<SIO2SD>(); for(uint8 address:{0x71,0x73,0x31}) AT_PORTABLE_TEST_ASSERT(context,!f->Request(0x00,0x40,1,0,0,address));
	AT_PORTABLE_TEST_ASSERT(context,!f->Request(0x55,0x40,1)); return true;
}
bool ATTestAltirraSIO2SDWire(ATPortableTestContext& context) {
	auto f=std::make_unique<SIO2SD>(); f->ReceiveClock(); f->WireCommand(0x11);
	AT_PORTABLE_TEST_ASSERT(context,f->bus->Collect(12000)==Bytes({'A','C',0x31,0x31})); f->WireCommand(0x01,0,5);
	AT_PORTABLE_TEST_ASSERT(context,f->bus->Collect(6000)==Bytes({'N'})); return true;
}
bool ATTestAltirraSIO2SDHighSpeed(ATPortableTestContext& context) {
	for(uint32 cycles:{25U,26U,27U}) { auto f=std::make_unique<SIO2SD>(); f->ReceiveClock(6); f->WireCommand(0x11,0,0,cycles); AT_PORTABLE_TEST_ASSERT(context,f->bus->Collect(12000)==Bytes({'A','C',0x31,0x31})); }
	for(uint32 cycles:{24U,28U}) { auto f=std::make_unique<SIO2SD>(); f->ReceiveClock(6); f->WireCommand(0x11,0,0,cycles); AT_PORTABLE_TEST_ASSERT(context,f->bus->Collect(12000).empty()); }
	return true;
}
bool ATTestAltirraSIO2SDForcedHighSpeed(ATPortableTestContext& context) {
	auto f=std::make_unique<SIO2SD>(); f->ReceiveClock(6); f->WireCommand(0x11,0,0x80); AT_PORTABLE_TEST_ASSERT(context,f->bus->Collect(12000)==Bytes({'A','C',0x31,0x31})); return true;
}
bool ATTestAltirraSIO2SDLifecycle(ATPortableTestContext& context) {
	auto f=std::make_unique<SIO2SD>(); f->device->Shutdown(); f->ReceiveClock(); f->WireCommand(0x11); AT_PORTABLE_TEST_ASSERT(context,f->bus->Collect(6000).empty());
	f->device->Init(); f->device->InitSIO(&f->bus->mManager); f->device->ColdReset(); AT_PORTABLE_TEST_ASSERT(context,f->Request(0x11,0x40,1) && f->Status()==1 && f->Data(1)==Bytes({0x31})); return true;
}
bool ATTestAltirraSDriveFullMachine(ATPortableTestContext& context) {
	Media media; auto machine=std::make_unique<ATSimulatorTest::Machine>(); AT_PORTABLE_TEST_ASSERT(context,machine->BootReady()); ATPropertySet settings;
	auto *device=machine->sim->GetDeviceManager()->AddDevice(&g_ATDeviceDefSDrive,settings); auto *parent=static_cast<IATDeviceParent *>(device->AsInterface(IATDeviceParent::kTypeID));
	AT_PORTABLE_TEST_ASSERT(context,parent && parent->GetDeviceBus(0)); parent->GetDeviceBus(0)->AddChildDevice(media.disk);
	const auto data=Pattern(); const uint8 sector[] {3,0,0,0}; for(unsigned i=0;i<4;++i) machine->sim->DebugGlobalWriteByte(0x4000+i,sector[i]);
	AT_PORTABLE_TEST_ASSERT(context,GuestSIO(*machine,0x71,0xdd,0x80,4));
	for(unsigned i=0;i<512;++i) machine->sim->DebugGlobalWriteByte(0x4000+i,data[i]);
	AT_PORTABLE_TEST_ASSERT(context,GuestSIO(*machine,0x71,0xdf,0x80,512) && media.Read(3)==data);
	for(unsigned i=0;i<512;++i) machine->sim->DebugGlobalWriteByte(0x4000+i,0);
	AT_PORTABLE_TEST_ASSERT(context,GuestSIO(*machine,0x71,0xde,0x40,512));
	for(unsigned i=0;i<512;++i) AT_PORTABLE_TEST_ASSERT(context,machine->sim->DebugReadByte(0x4000+i)==data[i]);
	return true;
}
bool ATTestAltirraSIO2SDFullMachine(ATPortableTestContext& context) {
	auto machine=std::make_unique<ATSimulatorTest::Machine>(); AT_PORTABLE_TEST_ASSERT(context,machine->BootReady()); ATPropertySet settings;
	auto *device=machine->sim->GetDeviceManager()->AddDevice(&g_ATDeviceDefSIO2SD,settings); AT_PORTABLE_TEST_ASSERT(context,device->AsInterface(IATDeviceSIO::kTypeID));
	machine->sim->DebugGlobalWriteByte(0x4000,0);
	AT_PORTABLE_TEST_ASSERT(context,GuestSIO(*machine,0x72,0x11,0x40,1) && machine->sim->DebugReadByte(0x4000)==0x31);
	return true;
}
