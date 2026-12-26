// The original SIO clock factory, real SIO/POKEY transport and native wall clock.
#include <at/attest/portabletest.h>
#include <at/atcore/propertyset.h>
#include <vd2/system/date.h>
#include <devicemanager.h>
#include "siomanagerportablefixture.h"
#include "sioguestportablefixture.h"
extern const ATDeviceDefinition g_ATDeviceDefSIOClock;

namespace ATSIOClockTest {
using Bytes=std::vector<uint8>;
struct Fixture {
	std::unique_ptr<SIOPortableFixture> bus=std::make_unique<SIOPortableFixture>();
	vdrefptr<IATDevice> device; IATDeviceSIO *sio=nullptr;
	Fixture() { g_ATDeviceDefSIOClock.mpFactoryFn({},~device); device->Init(); sio=static_cast<IATDeviceSIO *>(device->AsInterface(IATDeviceSIO::kTypeID)); sio->InitSIO(&bus->mManager); bus->mManager.SetOtherSIOAccelEnabled(true); }
	~Fixture() { device->Shutdown(); }
	bool Request(uint8 address,uint8 command,uint16 size,uint8 aux1=0,uint8 aux2=0) {
		auto request=bus->Request(address,0x40,size); request.mCommand=command; request.mAUX[0]=aux1; request.mAUX[1]=aux2; return bus->mManager.TryAccelRequest(request,false);
	}
	Bytes Data(uint16 size) { Bytes bytes; for(unsigned i=0;i<size;++i) bytes.push_back(bus->Mem(uint16(0x4000+i))); return bytes; }
};
Bytes Payload(const VDExpandedDate& date,bool usb) {
	Bytes bytes(usb ? 128 : 6,0);
	if(usb) {
		bytes[0]=6; bytes[1]=date.mSecond; bytes[2]=date.mMinute; bytes[3]=date.mHour; bytes[4]=date.mDay; bytes[5]=date.mMonth; bytes[6]=uint8(date.mYear%100); bytes[7]=0xFF;
		for(unsigned i=1;i<=6;++i) bytes[i]=uint8((bytes[i]/10)*16+bytes[i]%10);
	} else { bytes={date.mDay,date.mMonth,uint8(date.mYear%100),date.mHour,date.mMinute,date.mSecond}; }
	return bytes;
}
bool MatchesDate(const Bytes& bytes,bool usb,VDDate begin,VDDate end) {
	constexpr uint64 second=10000000;
	const uint64 first=begin.mTicks/second-1,last=end.mTicks/second+1;
	if(last<first || last-first>120) return false;
	for(uint64 t=first;t<=last;++t) if(bytes==Payload(VDGetLocalDate(VDDate {t*second}),usb)) return true;
	return false;
}
bool WireProtocol(ATPortableTestContext& context,uint8 address,uint8 command,uint8 aux1=0,uint8 aux2=0) {
	auto f=std::make_unique<Fixture>(); f->bus->ReceiveClock();
	const auto before=VDGetCurrentDate(); f->bus->Command(address,command,aux1,aux2); const auto bytes=f->bus->Collect(300000); const auto after=VDGetCurrentDate();
	const size_t length=address==0x70 ? 128 : 6;
	AT_PORTABLE_TEST_ASSERT(context,bytes.size()==length+3 && bytes[0]=='A' && bytes[1]=='C');
	const Bytes payload(bytes.begin()+2,bytes.end()-1);
	AT_PORTABLE_TEST_ASSERT(context,bytes.back()==ATComputeSIOChecksum(payload.data(),uint32(payload.size())) && MatchesDate(payload,address==0x70,before,after));
	return true;
}
}
using namespace ATSIOClockTest;

bool ATTestDevicesSIOClockFactory(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); ATDeviceInfo info {}; f->device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context,info.mpDef==&g_ATDeviceDefSIOClock && f->sio && f->device->IsSaveStateAgnostic() && !f->device->AsInterface(0x12345678));
	return true;
}
bool ATTestDevicesSIOClockAPETime(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); const auto before=VDGetCurrentDate();
	AT_PORTABLE_TEST_ASSERT(context,f->Request(0x45,0x93,6,0xEE,0xA0) && f->bus->Mem(ATKernelSymbols::DSTATS)==1);
	AT_PORTABLE_TEST_ASSERT(context,MatchesDate(f->Data(6),false,before,VDGetCurrentDate())); return true;
}
bool ATTestDevicesSIOClockAspeQt(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); const auto before=VDGetCurrentDate();
	AT_PORTABLE_TEST_ASSERT(context,f->Request(0x46,0x93,6,0x12,0x34) && f->bus->Mem(ATKernelSymbols::DSTATS)==1);
	AT_PORTABLE_TEST_ASSERT(context,MatchesDate(f->Data(6),false,before,VDGetCurrentDate())); return true;
}
bool ATTestDevicesSIOClockSIO2USB(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); const auto before=VDGetCurrentDate();
	AT_PORTABLE_TEST_ASSERT(context,f->Request(0x70,2,128) && f->bus->Mem(ATKernelSymbols::DSTATS)==1);
	AT_PORTABLE_TEST_ASSERT(context,MatchesDate(f->Data(128),true,before,VDGetCurrentDate())); return true;
}
bool ATTestDevicesSIOClockUnhandled(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>();
	const uint8 requests[][4] {{0x45,0x93,0,0},{0x45,0x93,0xEE,0xA1},{0x45,0x92,0xEE,0xA0},{0x44,0x93,0xEE,0xA0},{0x70,3,0,0}};
	for(const auto& r:requests) {
		for(unsigned i=0;i<128;++i) f->bus->Mem(uint16(0x4000+i),0xA6);
		AT_PORTABLE_TEST_ASSERT(context,!f->Request(r[0],r[1],128,r[2],r[3]) && f->Data(128)==Bytes(128,0xA6));
	}
	return true;
}
bool ATTestDevicesSIOClockAPETimeWire(ATPortableTestContext& context) { return WireProtocol(context,0x45,0x93,0xEE,0xA0); }
bool ATTestDevicesSIOClockAspeQtWire(ATPortableTestContext& context) { return WireProtocol(context,0x46,0x93); }
bool ATTestDevicesSIOClockSIO2USBWire(ATPortableTestContext& context) { return WireProtocol(context,0x70,2); }
bool ATTestDevicesSIOClockChecksumAndLifecycle(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->bus->ReceiveClock(); f->bus->Command(0x46,0x93,0,0,false);
	AT_PORTABLE_TEST_ASSERT(context,f->bus->Collect(300000).empty());
	f->bus->Command(0x46,0x93); f->device->Shutdown();
	// An ACK already latched into POKEY can finish after the sender detaches.
	const auto pending=f->bus->Collect(300000);
	AT_PORTABLE_TEST_ASSERT(context,pending.empty() || pending==Bytes({'A'}));
	AT_PORTABLE_TEST_ASSERT(context,!f->Request(0x46,0x93,6));
	f->device->Shutdown(); f->device->Init(); f->sio->InitSIO(&f->bus->mManager);
	const auto before=VDGetCurrentDate();
	AT_PORTABLE_TEST_ASSERT(context,f->Request(0x46,0x93,6) && MatchesDate(f->Data(6),false,before,VDGetCurrentDate()));
	return true;
}
bool ATTestDevicesSIOClockFullMachine(ATPortableTestContext& context) {
	auto machine=std::make_unique<ATSimulatorTest::Machine>(); AT_PORTABLE_TEST_ASSERT(context,machine->BootReady());
	auto& sim=*machine->sim; sim.GetDeviceManager()->AddDevice(&g_ATDeviceDefSIOClock,{});
	const uint8 requests[][4] {{0x45,0x93,0xEE,0xA0},{0x46,0x93,0,0},{0x70,2,0,0}};
	for(const auto& r:requests) {
		const uint16 length=r[0]==0x70 ? 128 : 6; const auto before=VDGetCurrentDate();
		AT_PORTABLE_TEST_ASSERT(context,ATSIOGuestTest::GuestSIO(*machine,r[0],r[1],0x40,length,r[2],r[3]));
		Bytes bytes; for(uint32 i=0;i<length;++i) bytes.push_back(sim.DebugReadByte(0x4000+i));
		AT_PORTABLE_TEST_ASSERT(context,MatchesDate(bytes,r[0]==0x70,before,VDGetCurrentDate()));
	}
	return true;
}
