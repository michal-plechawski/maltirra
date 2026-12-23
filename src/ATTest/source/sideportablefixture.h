// Full SIDE/SIDE2 on real cartridge arbitration, CPU memory, VHDs and NVRAM.
#ifndef f_ATTEST_SIDEPORTABLEFIXTURE_H
#define f_ATTEST_SIDEPORTABLEFIXTURE_H
#include <side.h>
#include <firmwaremanager.h>
#include <at/atcore/consoleoutput.h>
#include "ideportablefixture.h"
#include "maincpuportablefixture.h"
#include "cartridgeportablefixture.h"
extern const ATDeviceDefinition g_ATDeviceDefSIDE,g_ATDeviceDefSIDE2;
namespace SIDEPortable {
using IDEPortable::Bytes;
using IDEPortable::Output;
struct Text final : ATConsoleOutput { void WriteLine(const char *s) override { value+=s; value+='\n'; } std::string value; };
struct Machine {
	explicit Machine(bool version2=true,bool attach=true,bool showIndicators=true,bool romPresent=true,const Bytes& nvram={}) : core(std::make_unique<MainCPUPortableFixture>()),v2(version2),indicate(showIndicators),rom(0x80000) {
		for(unsigned i=0;i<rom.size();++i) rom[i]=Pattern(i); if(romPresent) InstallROM(); manager.Init();
		if(!nvram.empty()) manager.SaveNVRAM("SIDE clock",nvram.data(),nvram.size());
		manager.AddInitCallback([this](IATDevice& d) { Bind(d); });
		if(attach) { device=static_cast<ATSIDEEmulator *>(manager.AddDevice(v2 ? &g_ATDeviceDefSIDE2 : &g_ATDeviceDefSIDE,{})); device->ColdReset(); }
		else { vdrefptr<IATDevice> d; (v2 ? g_ATDeviceDefSIDE2 : g_ATDeviceDefSIDE).mpFactoryFn({},~d); device=static_cast<ATSIDEEmulator *>(d.get()); }
	}
	~Machine() { Stop(); device=nullptr; }
	void Bind(IATDevice& d) {
		static_cast<IATDeviceMemMap *>(d.AsInterface(IATDeviceMemMap::kTypeID))->InitMemMap(&core->mMemory);
		static_cast<IATDeviceScheduling *>(d.AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(&core->mFastScheduler,&core->mSlowScheduler);
		static_cast<IATDeviceIndicators *>(d.AsInterface(IATDeviceIndicators::kTypeID))->InitIndicators(indicate ? &indicators : nullptr);
		static_cast<IATDeviceFirmware *>(d.AsInterface(IATDeviceFirmware::kTypeID))->InitFirmware(&firmware);
		static_cast<IATDeviceCartridge *>(d.AsInterface(IATDeviceCartridge::kTypeID))->InitCartridge(&port);
	}
	void Stop() { if(!closed) { manager.RemoveAllDevices(true); closed=true; } }
	void Restart() { manager.AddDevice(device); closed=false; device->ColdReset(); }
	void InstallROM() { files.Write(L"SIDE.rom",rom); ATFirmwareInfo info {}; info.mPath=files.File(L"SIDE.rom"); info.mName=L"Generated portable SIDE firmware"; info.mType=v2 ? kATFirmwareType_SIDE2 : kATFirmwareType_SIDE; firmware.AddFirmware(info); firmware.SetDefaultFirmware(info.mType,ATGetFirmwareIdFromPath(info.mPath.c_str())); }
	static uint8 Pattern(unsigned a) { return uint8(0x37+(a>>13)*11+(a&255)*13+(a>>8)*3); }
	void Tick(unsigned n) { while(n--) ATSCHEDULER_ADVANCE(&core->mFastScheduler); }
	uint8 Read(uint16 a) { return core->mMemory.ReadByte(a); }
	uint8 Debug(uint16 a) { return core->mMemory.DebugReadByte(a); }
	void Write(uint16 a,uint8 v) { core->mMemory.WriteByte(a,v); }
	uint8 Reg(uint8 r) { return Read(uint16(0xD5F0+r)); }
	void Reg(uint8 r,uint8 v) { Write(uint16(0xD5F0+r),v); }
	void Ready() { Write(0xD5F8,1); }
	uint8 Wait(uint32 max=200001) { while(max--) { const auto s=Reg(7); if(!(s&0x80)) return s; Tick(1); } return Reg(7); }
	uint8 Command(uint8 c) { Reg(7,c); return Wait(); }
	void Format8() { Reg(6,0xE0); Reg(1,1); Reg(2,0); Command(0xEF); }
	void LBA(uint32 lba,uint8 count=1) { Reg(6,uint8(0xE0|((lba>>24)&15))); Reg(2,count); Reg(3,uint8(lba)); Reg(4,uint8(lba>>8)); Reg(5,uint8(lba>>16)); }
	Bytes Data(size_t n) { Bytes b(n); for(auto& c:b) c=Reg(0); return b; }
	void Data(const Bytes& b) { for(auto c:b) Reg(0,c); }
	vdrefptr<ATIDEVHDImage> Disk(uint8 seed=0x37,bool readOnly=false) {
		VDStringW name; name.sprintf(L"Disk%u.vhd",unsigned(disks.size())); const auto path=files.File(name.c_str()); vdrefptr<ATIDEVHDImage> d {new ATIDEVHDImage}; d->InitNew(path.c_str(),4,8,1024,false,nullptr);
		Bytes bytes(1024*512); for(size_t i=0;i<bytes.size();++i) bytes[i]=DiskPattern(seed,i); d->WriteSectors(bytes.data(),0,1024); d->Flush(); d->Shutdown(); d->Init(path.c_str(),!readOnly,true);
		disks.push_back(d); device->AddChildDevice(d); return d;
	}
	static uint8 DiskPattern(uint8 seed,size_t i) { return uint8(seed+i*13+i/512); }
	static Bytes Expected(uint8 seed,uint32 lba,unsigned count=1) { Bytes b(count*512); for(size_t i=0;i<b.size();++i) b[i]=DiskPattern(seed,lba*size_t(512)+i); return b; }
	Bytes Stored(ATIDEVHDImage& d,uint32 lba,unsigned count=1) { Bytes b(count*512); d.ReadSectors(b.data(),lba,count); return b; }
	void SDX(uint8 v) { Write(v2 ? 0xD5E1 : 0xD5E0,v); }
	void Top(uint8 v) { Write(0xD5E4,v); }
	void FlashWrite(unsigned a,uint8 v,bool right=false) {
		if(right) { device->SetSDXEnabled(false); Top(uint8(((a>>13)^0x20)|0x40)); Write(uint16(0x8000+(a&0x3FFF)),v); }
		else { device->SetSDXEnabled(true); SDX(uint8(a>>13)); Write(uint16(0xA000+(a&0x1FFF)),v); }
	}
	void Unlock(uint8 c,bool right=false) { FlashWrite(0x555,0xAA,right); FlashWrite(0x2AA,0x55,right); FlashWrite(0x555,c,right); }
	void Program(unsigned a,uint8 v,bool right=false) { Unlock(0xA0,right); FlashWrite(a,v,right); }
	void RTCLine(bool ce,bool clock,bool data) { Write(0xD5E2,uint8((ce?1:0)|(clock?0:2)|(data?4:0))); }
	void RTCSend(uint8 v,bool idle=false) { for(unsigned b=0;b<8;++b) { const bool bit=(v&(0x80>>b))!=0; RTCLine(true,!idle,bit); RTCLine(true,idle,bit); } }
	void RTCBegin(uint8 address,bool idle=false) { RTCLine(false,idle,false); RTCLine(true,idle,false); RTCSend(address,idle); }
	uint8 RTCReceive(bool idle=false) { uint8 v=0; for(unsigned b=0;b<8;++b) { RTCLine(true,!idle,false); v=uint8((v<<1)|((Read(0xD5E2)&8)?1:0)); RTCLine(true,idle,false); } return v; }
	void RTCWrite(uint8 address,const Bytes& bytes,bool idle=false) { RTCBegin(uint8(address|0x80),idle); for(auto v:bytes) RTCSend(v,idle); RTCLine(false,idle,false); }
	Bytes RTCRead(uint8 address,unsigned n,bool idle=false) { RTCBegin(address,idle); Bytes v(n); for(auto& c:v) c=RTCReceive(idle); RTCLine(false,idle,false); return v; }
	vdrefptr<IATObjectState> Save() { ATSnapshotContext ctx; auto s=device->SaveState(ctx); return CartridgeStateRoundTrip(*s); }
	void Load(const IATObjectState *s) { ATSnapshotContext ctx; device->LoadState(s,ctx); }
	DeviceManagerPortable::Registry registry; HostDevicePortable::Sandbox files; std::unique_ptr<MainCPUPortableFixture> core;
	ATFirmwareManager firmware; ATCartridgePort port; CartridgeIndicatorProbe indicators; ATDeviceManager manager; vdrefptr<ATSIDEEmulator> device;
	bool v2,indicate; Bytes rom; std::vector<vdrefptr<ATIDEVHDImage>> disks; bool closed=false;
};
}
#endif
