// Production XEL-CF registers on the real CPU/memory bus and two real VHDs.
#ifndef f_ATTEST_XELCFPORTABLEFIXTURE_H
#define f_ATTEST_XELCFPORTABLEFIXTURE_H
#include <xelcf.h>
#include "ideportablefixture.h"
#include "maincpuportablefixture.h"
extern const ATDeviceDefinition g_ATDeviceDefXELCF,g_ATDeviceDefXELCF3;
namespace XELCFPortable {
using IDEPortable::Bytes;
using IDEPortable::Output;
struct Machine {
	explicit Machine(bool v3=true,bool showIndicators=true) : core(std::make_unique<MainCPUPortableFixture>()) {
		manager.Init(); manager.AddInitCallback([this,showIndicators](IATDevice& d) {
			static_cast<IATDeviceMemMap *>(d.AsInterface(IATDeviceMemMap::kTypeID))->InitMemMap(&core->mMemory);
			static_cast<IATDeviceScheduling *>(d.AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(&core->mFastScheduler,&core->mSlowScheduler);
			static_cast<IATDeviceIndicators *>(d.AsInterface(IATDeviceIndicators::kTypeID))->InitIndicators(showIndicators?&indicators:nullptr);
		});
		device=static_cast<ATXELCFEmulator *>(manager.AddDevice(v3?&g_ATDeviceDefXELCF3:&g_ATDeviceDefXELCF,{})); device->ColdReset();
	}
	~Machine() { Stop(); }
	void Stop() { if(!closed) { manager.RemoveAllDevices(true); closed=true; } }
	void Tick(uint32 n) { while(n--) { ATSCHEDULER_ADVANCE(&core->mFastScheduler); if(++slowPhase==114) { slowPhase=0; ATSCHEDULER_ADVANCE(&core->mSlowScheduler); } } }
	uint8 Read(uint16 a) { return core->mMemory.ReadByte(a); }
	uint8 Debug(uint16 a) { return core->mMemory.DebugReadByte(a); }
	void Write(uint16 a,uint8 c) { core->mMemory.WriteByte(a,c); }
	void Reg(uint8 r,uint8 c) { Write(uint16(0xD1E0+r),c); }
	uint8 Reg(uint8 r) { return Read(uint16(0xD1E0+r)); }
	uint8 Wait(uint32 max=200001) { while(max--) { const auto s=Reg(7); if(!(s&0x80)) return s; Tick(1); } return Reg(7); }
	uint8 Command(uint8 c) { Reg(7,c); return Wait(); }
	void Select(unsigned slot) { Reg(6,uint8(0xE0|(slot?0x10:0))); }
	void Format8(unsigned slot=0) { Select(slot); Reg(1,1); Reg(2,0); Command(0xEF); }
	void LBA(uint32 lba,uint8 count=1,unsigned slot=0) { Reg(6,uint8(0xE0|(slot?0x10:0)|((lba>>24)&15))); Reg(2,count); Reg(3,uint8(lba)); Reg(4,uint8(lba>>8)); Reg(5,uint8(lba>>16)); }
	Bytes Data(size_t n) { Bytes b(n); for(auto& c:b) c=Reg(0); return b; }
	void Data(const Bytes& b) { for(auto c:b) Reg(0,c); }
	vdrefptr<ATIDEVHDImage> Disk(uint8 seed=0x37,bool readOnly=false) {
		VDStringW name; name.sprintf(L"Disk%u.vhd",unsigned(disks.size())); const auto path=files.File(name.c_str());
		vdrefptr<ATIDEVHDImage> d {new ATIDEVHDImage}; d->InitNew(path.c_str(),4,8,1024,false,nullptr);
		Bytes bytes(1024*512); for(size_t i=0;i<bytes.size();++i) bytes[i]=Pattern(seed,i);
		d->WriteSectors(bytes.data(),0,1024); d->Flush(); d->Shutdown(); d->Init(path.c_str(),!readOnly,true);
		disks.push_back(d); device->AddChildDevice(d); return d;
	}
	static uint8 Pattern(uint8 seed,size_t i) { return uint8(seed+i*13+i/512); }
	static Bytes Expected(uint8 seed,uint32 lba,unsigned count=1) { Bytes b(count*512); for(size_t i=0;i<b.size();++i) b[i]=Pattern(seed,lba*size_t(512)+i); return b; }
	Bytes Stored(ATIDEVHDImage& disk,uint32 lba,unsigned n=1) { Bytes b(n*512); disk.ReadSectors(b.data(),lba,n); return b; }
	vdrefptr<IATObjectState> Save() {
		ATSnapshotContext ctx; auto state=device->SaveState(ctx); VDMemoryBufferStream stream;
		std::unique_ptr<IVDZipArchiveWriter> zip(VDCreateZipArchiveWriter(stream)); std::unique_ptr<IATSaveStateSerializer> w(ATCreateSaveStateSerializer(L"state.json"));
		w->Serialize(*zip,*state); zip->Finalize(); zip.reset(); stream.Seek(0); VDZipArchive archive; archive.Init(&stream);
		std::unique_ptr<IATSaveStateDeserializer> r(ATCreateSaveStateDeserializer(L"state.json")); vdrefptr<IATSerializable> result; r->Deserialize(archive,~result);
		return vdrefptr<IATObjectState>(static_cast<IATObjectState *>(result.get()));
	}
	void Load(const IATObjectState *s) { ATSnapshotContext ctx; device->LoadState(s,ctx); }
	DeviceManagerPortable::Registry registry; HostDevicePortable::Sandbox files; std::unique_ptr<MainCPUPortableFixture> core;
	IDEPortable::Indicators indicators; ATDeviceManager manager; vdrefptr<ATXELCFEmulator> device;
	std::vector<vdrefptr<ATIDEVHDImage>> disks; unsigned slowPhase=0; bool closed=false;
};
}
#endif
