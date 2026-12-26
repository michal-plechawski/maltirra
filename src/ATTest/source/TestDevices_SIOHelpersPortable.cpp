#include <at/attest/portabletest.h>
#include <cstdio>
#include <at/atcore/devicesio.h>
#include <at/atcore/sioutils.h>
#include <at/atcore/propertyset.h>
#include <devicemanager.h>
#include "siomanagerportablefixture.h"
#include "simulatorportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefTestSIOPoll3;
extern const ATDeviceDefinition g_ATDeviceDefTestSIOPoll4;
extern const ATDeviceDefinition g_ATDeviceDefTestSIOHighSpeed;

namespace {
struct ShutdownOnExit { IATDevice *device; ~ShutdownOnExit() { if(device) device->Shutdown(); } };
vdrefptr<IATDevice> CreateSIODevice(const ATDeviceDefinition& definition, SIOPortableFixture& host) {
	vdrefptr<IATDevice> device;
	definition.mpFactoryFn(ATPropertySet(), ~device);
	if (device) {
		if (auto *sio = static_cast<IATDeviceSIO *>(device->AsInterface(IATDeviceSIO::kTypeID)))
			sio->InitSIO(&host.mManager);
	}
	return device;
}
void InitHighSpeed(const ATDeviceDefinition& definition, SIOPortableFixture& host, vdrefptr<IATDevice>& device) {
	definition.mpFactoryFn(ATPropertySet(), ~device);
	if (device) {
		static_cast<IATDeviceScheduling *>(device->AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(&host.mMachine.mChips.mVideo.mScheduler, nullptr);
		static_cast<IATDeviceSIO *>(device->AsInterface(IATDeviceSIO::kTypeID))->InitSIO(&host.mManager);
	}
}
std::vector<uint8> Wire(SIOPortableFixture& host, uint8 device, uint8 command, uint8 aux1 = 0, uint8 aux2 = 0, uint32 cycles = 300000) {
	host.ReceiveClock();
	host.Command(device, command, aux1, aux2);
	return host.Collect(cycles);
}
std::vector<uint8> HighSpeedBegin(SIOPortableFixture& host,uint8 command,uint8 aux1,uint8 aux2) {
	host.ReceiveClock(); host.Command(0x31,command,aux1,aux2); std::vector<uint8> reply;
	for(unsigned i=0;i<10000 && reply.empty();++i) reply=host.Collect(1);
	if(reply!=std::vector<uint8>{'A'}) return reply;
	// Receive ACK on the internal standard-rate clock, then switch to the
	// actual external clock before the device's delayed high-speed response.
	host.mMachine.mChips.mPOKEY.WriteByte(0x0F,0x03);
	return reply;
}
std::vector<uint8> HighSpeedWire(SIOPortableFixture& host,uint8 command,uint8 aux1,uint8 aux2,uint32 cycles) {
	auto reply=HighSpeedBegin(host,command,aux1,aux2); const auto tail=host.Collect(cycles);
	reply.insert(reply.end(),tail.begin(),tail.end()); return reply;
}
ATDeviceSIOCommand Command(uint8 device, uint8 command, uint8 aux1 = 0, uint8 aux2 = 0, uint8 pollCount = 0, bool standard = true) {
	ATDeviceSIOCommand c {};
	c.mDevice = device; c.mCommand = command; c.mAUX[0] = aux1; c.mAUX[1] = aux2; c.mPollCount = pollCount; c.mbStandardRate = standard;
	return c;
}
}

bool ATTestAltirraTestSIOPollDiscoveryAndHandlerBlocks(ATPortableTestContext& context) {
	auto host = std::make_unique<SIOPortableFixture>();
	auto device = CreateSIODevice(g_ATDeviceDefTestSIOPoll3, *host);
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	ShutdownOnExit cleanup {device.get()};
	std::vector<uint8> pollReply;
	for (uint32 i = 0; i < 10; ++i)
		AT_PORTABLE_TEST_ASSERT(context, Wire(*host, 0x4F, 0x40, 0, 0, 10000).empty());
	pollReply = Wire(*host, 0x4F, 0x40, 0, 0);
	AT_PORTABLE_TEST_ASSERT(context, pollReply.size() == 7 && pollReply[0] == 'A' && pollReply[1] == 'C');
	AT_PORTABLE_TEST_ASSERT(context, pollReply[4] == 0xFE && pollReply[5] == 0 && pollReply[6] == ATComputeSIOChecksum(pollReply.data() + 2, 4));
	const auto block0 = Wire(*host, 0xFE, 0x26, 0);
	AT_PORTABLE_TEST_ASSERT(context, block0.size() == 131 && block0[0] == 'A' && block0[1] == 'C');
	AT_PORTABLE_TEST_ASSERT(context, block0[2] == 0 && block0[3] == 0x2C && block0[block0.size() - 1] == ATComputeSIOChecksum(block0.data() + 2, 128));
	const uint32 handlerSize=pollReply[2]+256U*pollReply[3];
	AT_PORTABLE_TEST_ASSERT(context,handlerSize>0 && handlerSize<=128 && std::all_of(block0.begin()+2+handlerSize,block0.begin()+130,[](uint8 c) { return c==0; }));
	auto *sio = static_cast<IATDeviceSIO *>(device->AsInterface(IATDeviceSIO::kTypeID));
	AT_PORTABLE_TEST_ASSERT(context, sio->OnSerialBeginCommand(Command(0xFE, 0x26, 1)) == IATDeviceSIO::kCmdResponse_Fail_NAK);
	return true;
}

bool ATTestAltirraTestSIOPollResetAndType4(ATPortableTestContext& context) {
	auto host = std::make_unique<SIOPortableFixture>();
	auto type3 = CreateSIODevice(g_ATDeviceDefTestSIOPoll3, *host);
	AT_PORTABLE_TEST_ASSERT(context, type3 != nullptr);
	ShutdownOnExit cleanup3 {type3.get()};
	for (uint32 i = 0; i < 11; ++i)
		Wire(*host, 0x4F, 0x40, 0, 0, 12000);
	AT_PORTABLE_TEST_ASSERT(context, Wire(*host, 0x4F, 0x40, 0, 0, 10000).empty());
	Wire(*host, 0x4F, 0x40, 0x4F, 0x4F, 10000);
	for (uint32 i = 0; i < 10; ++i)
		AT_PORTABLE_TEST_ASSERT(context, Wire(*host, 0x4F, 0x40, 0, 0, 10000).empty());
	AT_PORTABLE_TEST_ASSERT(context, Wire(*host, 0x4F, 0x40, 0, 0).size() == 7);
	// Type 4 answers the name-specific poll without depending on the type 3 counter.
	auto type4 = CreateSIODevice(g_ATDeviceDefTestSIOPoll4, *host);
	AT_PORTABLE_TEST_ASSERT(context, type4 != nullptr);
	ShutdownOnExit cleanup4 {type4.get()};
	auto reply = Wire(*host, 0x4F, 0x40, 'T', 0xA6);
	AT_PORTABLE_TEST_ASSERT(context, reply.size() == 7 && reply[0] == 'A' && reply[1] == 'C' && reply[4] == 0xFE && reply[5] == 0);
	return true;
}

bool ATTestAltirraTestSIOPollShutdownUnregisters(ATPortableTestContext& context) {
	auto host = std::make_unique<SIOPortableFixture>();
	auto device = CreateSIODevice(g_ATDeviceDefTestSIOPoll4, *host);
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	ShutdownOnExit cleanup {device.get()};
	device->Shutdown();
	AT_PORTABLE_TEST_ASSERT(context, Wire(*host, 0x4F, 0x40, 'T', 'T', 10000).empty());
	static_cast<IATDeviceSIO *>(device->AsInterface(IATDeviceSIO::kTypeID))->InitSIO(&host->mManager);
	AT_PORTABLE_TEST_ASSERT(context,Wire(*host,0x4F,0x40,'T','T').size()==7);
	return true;
}

bool ATTestAltirraTestSIOHighSpeedGetChecksum(ATPortableTestContext& context) {
	auto host = std::make_unique<SIOPortableFixture>();
	vdrefptr<IATDevice> device;
	InitHighSpeed(g_ATDeviceDefTestSIOHighSpeed, *host, device);
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	ShutdownOnExit cleanup {device.get()};
	auto reply = HighSpeedWire(*host, 0x47, 4, 0, 18000);
	const std::array<uint8, 4> payload {1, 2, 3, 4};
	AT_PORTABLE_TEST_ASSERT(context, reply.size() == 7 && reply[0] == 'A' && reply[1] == 'C');
	AT_PORTABLE_TEST_ASSERT(context, std::equal(payload.begin(), payload.end(), reply.begin() + 2));
	AT_PORTABLE_TEST_ASSERT(context, reply.back() == ATComputeSIOChecksum(payload.data(), payload.size()));
	return true;
}

bool ATTestAltirraTestSIOHighSpeedSectorWrapChecksum(ATPortableTestContext& context) {
	auto host = std::make_unique<SIOPortableFixture>();
	vdrefptr<IATDevice> device;
	InitHighSpeed(g_ATDeviceDefTestSIOHighSpeed, *host, device);
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	ShutdownOnExit cleanup {device.get()};
	auto reply = HighSpeedWire(*host, 0x52, 1, 1, 30000); // sector 257
	AT_PORTABLE_TEST_ASSERT(context, reply.size() == 131 && reply[0] == 'A' && reply[1] == 'C');
	std::array<uint8, 128> actual {};
	for (uint32 i = 0; i < actual.size(); ++i) {
		actual[i] = uint8(i + 1);
		AT_PORTABLE_TEST_ASSERT(context, reply[2 + i] == actual[i]);
	}
	AT_PORTABLE_TEST_ASSERT(context, reply.back() == ATComputeSIOChecksum(actual.data(), actual.size()));
	return true;
}

bool ATTestAltirraTestSIOHighSpeedRejectsAndStops(ATPortableTestContext& context) {
	auto host = std::make_unique<SIOPortableFixture>();
	vdrefptr<IATDevice> device;
	InitHighSpeed(g_ATDeviceDefTestSIOHighSpeed, *host, device);
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	ShutdownOnExit cleanup {device.get()};
	auto *sio = static_cast<IATDeviceSIO *>(device->AsInterface(IATDeviceSIO::kTypeID));
	AT_PORTABLE_TEST_ASSERT(context, sio->OnSerialBeginCommand(Command(0x30, 0x52, 1, 0)) == IATDeviceSIO::kCmdResponse_NotHandled);
	AT_PORTABLE_TEST_ASSERT(context, sio->OnSerialBeginCommand(Command(0x31, 0x52, 1, 0, 0, false)) == IATDeviceSIO::kCmdResponse_NotHandled);
	AT_PORTABLE_TEST_ASSERT(context, sio->OnSerialBeginCommand(Command(0x31, 0x52, 0, 0)) == IATDeviceSIO::kCmdResponse_Fail_NAK);
	AT_PORTABLE_TEST_ASSERT(context, sio->OnSerialBeginCommand(Command(0x31, 0x52, 209, 2)) == IATDeviceSIO::kCmdResponse_Fail_NAK);
	AT_PORTABLE_TEST_ASSERT(context, sio->OnSerialBeginCommand(Command(0x31, 0x47, 0, 0)) == IATDeviceSIO::kCmdResponse_Fail_NAK);
	AT_PORTABLE_TEST_ASSERT(context, sio->OnSerialBeginCommand(Command(0x31, 0x99)) == IATDeviceSIO::kCmdResponse_Fail_NAK);
	device->Shutdown();
	host->Tick(10000);
	return true;
}

bool ATTestAltirraTestSIOHighSpeedAbortStopsRawTransfer(ATPortableTestContext& context) {
	auto host = std::make_unique<SIOPortableFixture>();
	vdrefptr<IATDevice> device;
	InitHighSpeed(g_ATDeviceDefTestSIOHighSpeed, *host, device);
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	ShutdownOnExit cleanup {device.get()};
	auto partial = HighSpeedBegin(*host,0x47,64,0);
	const auto data=host->Collect(4000); partial.insert(partial.end(),data.begin(),data.end());
	AT_PORTABLE_TEST_ASSERT(context, partial.size() >= 3 && partial[0] == 'A' && partial[1] == 'C');
	AT_PORTABLE_TEST_ASSERT(context,host->mMachine.mChips.mPOKEY.GetSerialCyclesPerBitRecv()==6);
	host->mManager.Shutdown();
	AT_PORTABLE_TEST_ASSERT(context, host->Collect(10000).empty());
	device->Shutdown();
	return true;
}

bool ATTestAltirraTestSIOHighSpeedLongGet(ATPortableTestContext& context) {
	auto host=std::make_unique<SIOPortableFixture>(); vdrefptr<IATDevice> device;
	InitHighSpeed(g_ATDeviceDefTestSIOHighSpeed,*host,device); ShutdownOnExit cleanup {device.get()};
	for(uint32 length:{259U,1024U,65535U}) {
		const auto reply=HighSpeedWire(*host,0x47,uint8(length),uint8(length>>8),length*60+10000);
		if(reply.size()!=length+3 || reply[0]!='A' || reply[1]!='C')
			std::fprintf(stderr,"High-speed GET: length=%u received=%zu first=%02X second=%02X\n",unsigned(length),reply.size(),reply.empty() ? 0 : unsigned(reply[0]),reply.size()<2 ? 0 : unsigned(reply[1]));
		AT_PORTABLE_TEST_ASSERT(context,reply.size()==length+3 && reply[0]=='A' && reply[1]=='C');
		for(uint32 i=0;i<length;++i) AT_PORTABLE_TEST_ASSERT(context,reply[i+2]==uint8(i+1));
		AT_PORTABLE_TEST_ASSERT(context,reply.back()==ATComputeSIOChecksum(reply.data()+2,length) && host->mMachine.mChips.mPOKEY.GetSerialCyclesPerBitRecv()==0);
	}
	return true;
}

bool ATTestAltirraTestSIOPollFullMachineHandler(ATPortableTestContext& context) {
	for(const auto *definition:{&g_ATDeviceDefTestSIOPoll3,&g_ATDeviceDefTestSIOPoll4}) {
		auto machine=std::make_unique<ATSimulatorTest::Machine>(); auto& sim=*machine->sim;
		sim.GetDeviceManager()->AddDevice(definition,{}); machine->Boot();
		for(unsigned i=0;i<200 && !machine->Ready();++i) AT_PORTABLE_TEST_ASSERT(context,machine->Frames(10));
		AT_PORTABLE_TEST_ASSERT(context,machine->Ready()); sim.Suspend();
		const uint8 code[] {0xA2,0x10,0x20,0x56,0xE4,0x8C,0x01,0x70,0xA9,0xA5,0x8D,0x00,0x70,0x4C,0x0D,0x20};
		for(size_t i=0;i<sizeof code;++i) sim.DebugGlobalWriteByte(0x2000+uint32(i),code[i]);
		const uint8 filename[] {'T',':',0x9B}; for(unsigned i=0;i<3;++i) sim.DebugGlobalWriteByte(0x3000+i,filename[i]);
		sim.DebugGlobalWriteByte(0x0352,3); sim.DebugGlobalWriteByte(0x0354,0); sim.DebugGlobalWriteByte(0x0355,0x30); sim.DebugGlobalWriteByte(0x035A,12); sim.DebugGlobalWriteByte(0x035B,0);
		auto run=[&] {
			sim.DebugGlobalWriteByte(0x7000,0); sim.GetCPU().SetS(0xFD); sim.GetCPU().SetP(0x24); sim.GetCPU().SetPC(0x2000); sim.Resume();
			for(unsigned i=0;i<1000 && sim.DebugReadByte(0x7000)!=0xA5;++i) if(!machine->Frames(1)) return false;
			sim.Suspend(); return sim.DebugReadByte(0x7000)==0xA5 && sim.DebugReadByte(0x7001)==1;
		};
		AT_PORTABLE_TEST_ASSERT(context,run());
		const bool provisional=sim.DebugReadByte(0x0350)==0x7F;
		AT_PORTABLE_TEST_ASSERT(context,provisional==(definition==&g_ATDeviceDefTestSIOPoll4));
		if(provisional) {
			// Type 4 OPEN reserves an IOCB. The following I/O loads its handler
			// when HNDLOD is set and DVSTAT+2/3 specify the relocation address.
			sim.DebugGlobalWriteByte(0x02E9,1); sim.DebugGlobalWriteByte(0x02EC,0); sim.DebugGlobalWriteByte(0x02ED,7);
		}
		sim.DebugGlobalWriteByte(0x0352,7); sim.DebugGlobalWriteByte(0x0354,0); sim.DebugGlobalWriteByte(0x0355,0x40); sim.DebugGlobalWriteByte(0x0358,1); sim.DebugGlobalWriteByte(0x0359,0); sim.DebugGlobalWriteByte(0x4000,0xA6);
		AT_PORTABLE_TEST_ASSERT(context,run() && sim.DebugReadByte(0x4000)==0);
		bool installed=false; for(unsigned i=0;i<12;++i) installed|=sim.DebugReadByte(ATKernelSymbols::HATABS+3*i)=='T';
		AT_PORTABLE_TEST_ASSERT(context,installed);
		sim.DebugGlobalWriteByte(0x0352,12); AT_PORTABLE_TEST_ASSERT(context,run() && sim.DebugReadByte(0x0350)==0xFF);
	}
	return true;
}
