// Real PIA, ROM memory layers, scheduler and NVRAM behind the original Warp+ OS.
#ifndef f_ATTEST_WARPOSPORTABLEFIXTURE_H
#define f_ATTEST_WARPOSPORTABLEFIXTURE_H
#include <warpos.h>
#include <firmwaremanager.h>
#include <at/atcore/bussignal.h>
#include <vd2/system/binary.h>
#include "mmuportablefixture.h"
#include "devicemanagerportablefixture.h"
#include "hostdeviceportablefixture.h"
extern const ATDeviceDefinition g_ATDeviceDefWarpOS;

namespace ATWarpOSTest {
using Bytes=std::vector<uint8>;
inline Bytes MakeFlash(uint16 resetVector=0xc000) {
	Bytes flash(512*1024);
	for(unsigned slot=0;slot<32;++slot) {
		uint8 *rom=flash.data()+slot*0x4000; std::fill_n(rom,0x4000,uint8(slot));
		const uint8 code[] {0xa9,uint8(slot),0x8d,0x02,0x70,0x4c,0x00,0xc0}; std::copy(std::begin(code),std::end(code),rom);
		for(unsigned vector:{0x3ffa,0x3ffc,0x3ffe}) VDWriteUnalignedLEU16(rom+vector,resetVector);
	}
	return flash;
}
struct Control final : IATSystemController {
	explicit Control(MMUPortableFixture& c):core(c) {}
	void ResetCPU() override { ++resets; core.mCPU.WarmReset(); }
	void ResetComputer() override { ResetCPU(); if(onReset) onReset(); }
	void AssertABORT() override { core.mCPU.AssertABORT(); }
	void OverrideCPUMode(IATDeviceSystemControl *,bool wide,uint32 multiplier) override { core.mCPU.SetCPUMode(wide ? kATCPUMode_65C816 : kATCPUMode_6502,multiplier); }
	void OverrideKernelMapping(IATDeviceSystemControl *source,const void *rom,sint8 speed,bool priority) override {
		owner=rom ? source : nullptr; kernel=static_cast<const uint8 *>(rom); highSpeed=speed; highPriority=priority;
		core.mMemory.SetLayerMemory(core.mpLowerKernel,kernel ? kernel : core.mLowerKernel.data());
		core.mMemory.SetLayerMemory(core.mpUpperKernel,kernel ? kernel+0x1800 : core.mUpperKernel.data());
		core.mMemory.SetLayerMemory(core.mpSelfTest,kernel ? kernel+0x1000 : core.mSelfTest.data());
	}
	bool IsU1MBConfigPreLocked() override { return false; }
	void OnU1MBConfigPreLocked(bool) override {}
	uint8 ReadConsoleButtons() const override { return buttons; }
	ATBusSignal& GetStereoEnableSignal() override { return stereo; }
	ATBusSignal& GetCovoxEnableSignal() override { return covox; }
	MMUPortableFixture& core; ATBusSignal stereo,covox; vdfunction<void()> onReset;
	IATDeviceSystemControl *owner=nullptr; const uint8 *kernel=nullptr; uint32 resets=0; uint8 buttons=7; sint8 highSpeed=0; bool highPriority=false;
};
struct Fixture {
	DeviceManagerPortable::Registry registry; HostDevicePortable::Sandbox files; ATFirmwareManager firmware;
	std::unique_ptr<MMUPortableFixture> core=std::make_unique<MMUPortableFixture>(); Control control {*core};
	ATDeviceManager manager; vdrefptr<ATWarpOSDevice> device; Bytes flash; VDStringW firmwarePath; bool closed=true;
	explicit Fixture(sint32 selection=0,bool provideFirmware=true,uint16 resetVector=0xc000) {
		flash=MakeFlash(resetVector);
		firmwarePath=files.File(L"WarpOS.rom"); if(provideFirmware) InstallFirmware();
		manager.Init(); manager.RegisterService<IATDevicePIA>(&core->mPIA); manager.SaveNVRAMInt("Warp+ OS Selection",selection);
		manager.AddInitCallback([this](IATDevice& d) {
			static_cast<IATDeviceScheduling *>(d.AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(&core->mScheduler,&core->mScheduler);
			static_cast<IATDeviceFirmware *>(d.AsInterface(IATDeviceFirmware::kTypeID))->InitFirmware(&firmware);
			static_cast<IATDeviceSystemControl *>(d.AsInterface(IATDeviceSystemControl::kTypeID))->InitSystemControl(&control);
		});
		Start();
	}
	~Fixture() { Stop(); }
	void InstallFirmware() {
		files.Write(L"WarpOS.rom",flash); ATFirmwareInfo info {}; info.mPath=firmwarePath; info.mName=L"Generated Warp OS test banks"; info.mType=kATFirmwareType_WarpOS;
		firmware.AddFirmware(info); firmware.SetDefaultFirmware(kATFirmwareType_WarpOS,ATGetFirmwareIdFromPath(firmwarePath.c_str()));
	}
	void Start() {
		device=static_cast<ATWarpOSDevice *>(manager.AddDevice(&g_ATDeviceDefWarpOS,{})); closed=false;
		control.onReset=[this] { device->WarmReset(); }; Direction(true); Port(true); device->WarmReset();
	}
	void Stop() { if(!closed) { control.onReset={}; control.OverrideKernelMapping(device,nullptr,0,false); manager.RemoveAllDevices(true); closed=true; } }
	void Direction(bool output) { auto& pia=core->mPIA; pia.WriteByte(3,0); pia.WriteByte(1,output ? 0x80 : 0); pia.WriteByte(3,4); }
	void Port(bool high) { core->mPIA.WriteByte(1,high ? 0xff : 0x7f); }
	void Tick(uint32 count) { while(count--) ATSCHEDULER_ADVANCE(&core->mScheduler); }
	void Byte(uint8 value,bool goodStop=true,uint32 stopCycles=3200) {
		Port(false); Tick(1600); for(unsigned i=0;i<8;++i) { Port((value&(1U<<i))!=0); Tick(1600); }
		Port(goodStop); Tick(stopCycles); if(!goodStop) { Port(true); Tick(1600); }
	}
	void Command(uint8 command) { Byte(0x55); Byte(command); Byte(command); }
	Bytes ReadSetting() {
		Byte(0x55); Byte(0x20); Byte(0x20,true,800); Direction(false); Tick(1); const uint64 start=core->mScheduler.GetTick64(); Bytes bytes(3);
		for(unsigned byte=0;byte<3;++byte) for(unsigned bit=0;bit<8;++bit) {
			const uint64 target=start+1600+byte*17600+bit*1600; Tick(uint32(target-core->mScheduler.GetTick64()));
			if(core->mPIA.ReadByte(1)&0x80) bytes[byte]|=uint8(1U<<bit);
		}
		Tick(5000); Direction(true); Port(true); return bytes;
	}
	uint8 Read(uint16 address) { return core->mMemory.DebugExtReadByte(address,0); }
	sint32 Stored() { sint32 value=-999; manager.LoadNVRAMInt("Warp+ OS Selection",value); return value; }
};
}
#endif
