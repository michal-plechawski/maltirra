// Production SIO/POKEY transport and raw disk files behind the original SD devices.
#ifndef f_ATTEST_SDDEVICESPORTABLEFIXTURE_H
#define f_ATTEST_SDDEVICESPORTABLEFIXTURE_H
#include <sdrive.h>
#include <sio2sd.h>
#include <iderawimage.h>
#include <devicemanager.h>
#include <at/atcore/deviceparent.h>
#include <vd2/system/file.h>
#include <vd2/system/binary.h>
#include <type_traits>
#include "siomanagerportablefixture.h"
#include "ideportablefixture.h"
#include "simulatorportablefixture.h"

namespace ATSDDeviceTest {
using Bytes=std::vector<uint8>;
struct Media {
	HostDevicePortable::Sandbox files;
	vdrefptr<ATIDERawImage> disk {new ATIDERawImage};
	explicit Media(bool writable=true) {
		const auto path=files.File(L"card.raw"); Bytes bytes(8*512); for(size_t i=0;i<bytes.size();++i) bytes[i]=uint8(i*13+i/512+0x37);
		{ VDFile file(path.c_str(),nsVDFile::kWrite|nsVDFile::kCreateAlways); file.write(bytes.data(),uint32(bytes.size())); }
		disk->Init(path.c_str(),writable,true,0,0,0,0);
	}
	~Media() { disk->Shutdown(); }
	Bytes Read(uint32 lba,uint32 n=1) { Bytes bytes(n*512); disk->ReadSectors(bytes.data(),lba,n); return bytes; }
};
template<class T> struct Fixture {
	std::unique_ptr<SIOPortableFixture> bus=std::make_unique<SIOPortableFixture>();
	IDEPortable::Indicators indicators;
	vdrefptr<T> device {new T};
	Fixture() { device->Init(); device->InitIndicators(&indicators); device->InitSIO(&bus->mManager); device->ColdReset(); bus->mManager.SetOtherSIOAccelEnabled(true); }
	~Fixture() { device->Shutdown(); }
	IATDeviceBus *ChildBus() { auto *parent=static_cast<IATDeviceParent *>(device->AsInterface(IATDeviceParent::kTypeID)); return parent ? parent->GetDeviceBus(0) : nullptr; }
	void Attach(Media& media) { ChildBus()->AddChildDevice(media.disk); }
	bool Request(uint8 command,uint8 mode,uint16 length,uint8 aux1=0,uint8 aux2=0,uint8 address=0) {
		auto request=bus->Request(address ? address : DeviceId(),mode,length); request.mCommand=command; request.mAUX[0]=aux1; request.mAUX[1]=aux2;
		return bus->mManager.TryAccelRequest(request,false);
	}
	static uint8 DeviceId() { return std::is_same_v<T,ATSDriveEmulator> ? 0x71 : 0x72; }
	uint8 Status() { return bus->Mem(ATKernelSymbols::DSTATS); }
	Bytes Data(uint16 size) { Bytes bytes; for(unsigned i=0;i<size;++i) bytes.push_back(bus->Mem(uint16(0x4000+i))); return bytes; }
	void Data(const Bytes& data) { for(size_t i=0;i<data.size();++i) bus->Mem(uint16(0x4000+i),data[i]); }
	bool Sector(uint32 lba) { Bytes data(4); VDWriteUnalignedLEU32(data.data(),lba); Data(data); return Request(0xdd,0x80,4) && Status()==1; }
	void ReceiveClock(uint8 divisor=40) {
		auto& p=bus->mMachine.mChips.mPOKEY; p.WriteByte(8,0x28); p.WriteByte(4,divisor); p.WriteByte(6,0); p.WriteByte(0x0f,0x13); p.WriteByte(0x0e,0x20); bus->Tick(114);
	}
	void WireCommand(uint8 command,uint8 aux1=0,uint8 aux2=0,uint32 cycles=93,uint8 address=0) {
		auto& p=bus->mMachine.mChips.mPOKEY; std::array<uint8,5> frame {address ? address : DeviceId(),command,aux1,aux2,0}; frame[4]=ATComputeSIOChecksum(frame.data(),4); p.SetCommandLine(true);
		for(auto byte:frame) { bus->Tick(1); bus->mManager.PokeyWriteSIO(byte,true,cycles,bus->mMachine.mChips.mVideo.mScheduler.GetTick64(),false,false); }
		p.SetCommandLine(false);
	}
	void WireData(const Bytes& bytes,bool good=true) {
		for(auto byte:bytes) bus->mManager.PokeyWriteSIO(byte,false,93,0,false,false);
		bus->mManager.PokeyWriteSIO(ATComputeSIOChecksum(bytes.data(),uint32(bytes.size()))^(good ? 0 : 1),false,93,0,false,false);
	}
};
using SDrive=Fixture<ATSDriveEmulator>;
using SIO2SD=Fixture<ATSIO2SDEmulator>;
inline Bytes Pattern() { Bytes data(512); for(size_t i=0;i<data.size();++i) data[i]=uint8(i*17+i/7+0xa5); return data; }
inline bool GuestSIO(ATSimulatorTest::Machine& machine,uint8 device,uint8 command,uint8 mode,uint16 length) {
	auto& sim=*machine.sim; sim.Suspend(); sim.SetSIOPatchEnabled(false);
	const std::array<uint8,12> dcb {device,1,command,mode,0,0x40,2,0,uint8(length),uint8(length>>8),0,0};
	for(size_t i=0;i<dcb.size();++i) sim.DebugGlobalWriteByte(ATKernelSymbols::DDEVIC+uint32(i),dcb[i]);
	const uint16 entry=ATKernelSymbols::SIOV;
	const uint8 code[] {0x20,uint8(entry),uint8(entry>>8),0x98,0x8d,0x01,0x70,0xa9,0xa5,0x8d,0x00,0x70,0x4c,0x0c,0x20};
	for(size_t i=0;i<sizeof code;++i) sim.DebugGlobalWriteByte(0x2000+uint32(i),code[i]);
	sim.DebugGlobalWriteByte(0x7000,0); sim.DebugGlobalWriteByte(0x7001,0); sim.DebugGlobalWriteByte(ATKernelSymbols::BRKKEY,0xff);
	sim.GetCPU().SetS(0xfd); sim.GetCPU().SetP(0x20); sim.GetCPU().SetPC(0x2000); sim.Resume();
	for(unsigned i=0;i<240 && sim.DebugReadByte(0x7000)!=0xa5;++i) if(!machine.Frames(1)) { sim.Suspend(); return false; }
	sim.Suspend(); return sim.DebugReadByte(0x7000)==0xa5 && sim.DebugReadByte(0x7001)==1;
}
}
#endif
