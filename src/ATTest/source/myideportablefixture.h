// Production MyIDE/II, real cartridge arbitration, CPU bus, firmware and VHDs.
#ifndef f_ATTEST_MYIDEPORTABLEFIXTURE_H
#define f_ATTEST_MYIDEPORTABLEFIXTURE_H
#include <myide.h>
#include <firmwaremanager.h>
#include "ideportablefixture.h"
#include "maincpuportablefixture.h"
#include "cartridgeportablefixture.h"
extern const ATDeviceDefinition g_ATDeviceDefMyIDED1xx,g_ATDeviceDefMyIDED5xx,g_ATDeviceDefMyIDE2;
namespace MyIDEPortable {
using IDEPortable::Bytes;
using IDEPortable::Output;
inline const ATDeviceDefinition *Definition(unsigned model) { return model<2 ? (model ? &g_ATDeviceDefMyIDED5xx : &g_ATDeviceDefMyIDED1xx) : &g_ATDeviceDefMyIDE2; }
inline ATPropertySet Settings(unsigned model) { ATPropertySet p; p.SetUint32("cpldver",model==3 ? 2 : 1); return p; }
struct Machine {
	explicit Machine(unsigned variant=3,bool attach=true,bool showIndicators=true,bool romPresent=true) : core(std::make_unique<MainCPUPortableFixture>()),model(variant),indicate(showIndicators),rom(0x80000) {
		for(unsigned i=0;i<rom.size();++i) rom[i]=Pattern(i); if(romPresent) InstallROM();
		manager.Init(); manager.AddInitCallback([this](IATDevice& d) { Bind(d); });
		if(attach) device=static_cast<ATMyIDEEmulator *>(manager.AddDevice(Definition(model),Settings(model)));
		else { vdrefptr<IATDevice> d; Definition(model)->mpFactoryFn(Settings(model),~d); device=static_cast<ATMyIDEEmulator *>(d.get()); }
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
	void Restart() { manager.AddDevice(device); closed=false; }
	void InstallROM() { files.Write(L"MyIDE.rom",rom); ATFirmwareInfo info {}; info.mPath=files.File(L"MyIDE.rom"); info.mName=L"Generated portable MyIDE firmware"; info.mType=kATFirmwareType_MyIDE2; firmware.AddFirmware(info); firmware.SetDefaultFirmware(kATFirmwareType_MyIDE2,ATGetFirmwareIdFromPath(info.mPath.c_str())); }
	static uint8 Pattern(unsigned a) { return uint8(0x37+(a>>13)*11+(a&255)*13+(a>>8)*3); }
	void Tick(unsigned n) { while(n--) ATSCHEDULER_ADVANCE(&core->mFastScheduler); }
	uint8 Read(uint16 a) { return core->mMemory.ReadByte(a); }
	uint8 Debug(uint16 a) { return core->mMemory.DebugReadByte(a); }
	void Write(uint16 a,uint8 v) { core->mMemory.WriteByte(a,v); }
	uint16 Base() const { return model ? 0xD500 : 0xD100; }
	uint8 Reg(uint8 r) { return Read(uint16(Base()+r)); }
	void Reg(uint8 r,uint8 v) { Write(uint16(Base()+r),v); }
	uint8 Wait(uint32 max=200001) { while(max--) { const auto s=Reg(7); if(!(s&0x80)) return s; Tick(1); } return Reg(7); }
	uint8 Command(uint8 c) { Reg(7,c); return Wait(); }
	void Power() { if(model>=2) { Write(0xD50E,0); Write(0xD50E,2); Write(0xD50E,3); } }
	void Select(unsigned slot=0) { Reg(6,uint8(0xE0|(slot?0x10:0))); }
	void Format8(unsigned slot=0) { Select(slot); Reg(1,1); Reg(2,0); Command(0xEF); }
	void LBA(uint32 lba,uint8 count=1,unsigned slot=0) { Reg(6,uint8(0xE0|(slot?0x10:0)|((lba>>24)&15))); Reg(2,count); Reg(3,uint8(lba)); Reg(4,uint8(lba>>8)); Reg(5,uint8(lba>>16)); }
	Bytes Data(size_t n,uint16 alias=0) { Bytes b(n); for(auto& c:b) c=Read(alias ? alias : Base()); return b; }
	void Data(const Bytes& b,uint16 alias=0) { for(auto c:b) Write(alias ? alias : Base(),c); }
	vdrefptr<ATIDEVHDImage> Disk(uint8 seed=0x37,bool readOnly=false) {
		VDStringW name; name.sprintf(L"Disk%u.vhd",unsigned(disks.size())); const auto path=files.File(name.c_str()); vdrefptr<ATIDEVHDImage> d {new ATIDEVHDImage}; d->InitNew(path.c_str(),4,8,1024,false,nullptr);
		Bytes bytes(1024*512); for(size_t i=0;i<bytes.size();++i) bytes[i]=DiskPattern(seed,i); d->WriteSectors(bytes.data(),0,1024); d->Flush(); d->Shutdown(); d->Init(path.c_str(),!readOnly,true);
		disks.push_back(d); device->AddChildDevice(d); return d;
	}
	static uint8 DiskPattern(uint8 seed,size_t i) { return uint8(seed+i*13+i/512); }
	static Bytes Expected(uint8 seed,uint32 lba,unsigned count=1) { Bytes b(count*512); for(size_t i=0;i<b.size();++i) b[i]=DiskPattern(seed,lba*size_t(512)+i); return b; }
	Bytes Stored(ATIDEVHDImage& d,uint32 lba,unsigned count=1) { Bytes b(count*512); d.ReadSectors(b.data(),lba,count); return b; }
	void Control(uint8 v) { Write(0xD50F,v); }
	void Page(bool right,uint8 page) { Write(right ? 0xD50A : 0xD508,page); }
	void Key(unsigned page) { Write(0xD50C,uint8(page)); Write(0xD50D,uint8(page>>8)); }
	void FlashWrite(unsigned a,uint8 v,unsigned route=0) {
		if(route==2) { Key(a>>7); Write(uint16(0xD580+(a&127)),v); }
		else { Page(route!=0,uint8(a>>13)); Write(uint16((route ? 0x8000 : 0xA000)+(a&0x1FFF)),v); }
	}
	void Unlock(uint8 c,unsigned route=0) { FlashWrite(0x555,0xAA,route); FlashWrite(0x2AA,0x55,route); FlashWrite(0x555,c,route); }
	void Program(unsigned a,uint8 v,unsigned route=0) { Unlock(0xA0,route); FlashWrite(a,v,route); }
	vdrefptr<IATObjectState> Save(const vdfunction<void(std::string&)>& mutate={}) {
		ATSnapshotContext ctx; auto s=device->SaveState(ctx); VDMemoryBufferStream package;
		std::unique_ptr<IVDZipArchiveWriter> w(VDCreateZipArchiveWriter(package)); std::unique_ptr<IATSaveStateSerializer> serializer(ATCreateSaveStateSerializer(L"state.json"));
		serializer->Serialize(*w,*s); w->Finalize(); w.reset(); package.Seek(0); VDZipArchive archive; archive.Init(&package); VDMemoryBufferStream edited;
		if(mutate) {
			std::unique_ptr<IVDZipArchiveWriter> replacement(VDCreateZipArchiveWriter(edited));
			for(sint32 i=0;i<archive.GetFileCount();++i) {
				const auto& info=archive.GetFileInfo(i); Bytes bytes(info.mUncompressedSize); std::unique_ptr<IVDInflateStream> input(archive.OpenDecodedStream(i)); input->Read(bytes.data(),uint32(bytes.size())); input.reset();
				if(info.mDecodedFileName==L"state.json") { std::string json(bytes.begin(),bytes.end()); mutate(json); bytes.assign(json.begin(),json.end()); }
				auto& output=replacement->BeginFile(info.mDecodedFileName.c_str()); output.Write(bytes.data(),uint32(bytes.size())); replacement->EndFile();
			}
			replacement->Finalize(); replacement.reset(); edited.Seek(0); archive.Init(&edited);
		}
		std::unique_ptr<IATSaveStateDeserializer> reader(ATCreateSaveStateDeserializer(L"state.json")); vdrefptr<IATSerializable> result; reader->Deserialize(archive,~result);
		return vdrefptr<IATObjectState>(static_cast<IATObjectState *>(result.get()));
	}
	void Load(const IATObjectState *s) { ATSnapshotContext ctx; device->LoadState(s,ctx); }
	DeviceManagerPortable::Registry registry; HostDevicePortable::Sandbox files; std::unique_ptr<MainCPUPortableFixture> core;
	ATFirmwareManager firmware; ATCartridgePort port; CartridgeIndicatorProbe indicators; ATDeviceManager manager; vdrefptr<ATMyIDEEmulator> device;
	unsigned model; bool indicate; Bytes rom; std::vector<vdrefptr<ATIDEVHDImage>> disks; bool closed=false;
};
}
#endif
