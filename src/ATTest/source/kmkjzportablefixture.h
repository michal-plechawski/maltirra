// Production KMK/JZ IDE, real PBI, CPU IRQ, cartridge arbitration and VHDs.
#ifndef f_ATTEST_KMKJZPORTABLEFIXTURE_H
#define f_ATTEST_KMKJZPORTABLEFIXTURE_H
#include <kmkjzide.h>
#include <firmwaremanager.h>
#include <irqcontroller.h>
#include <at/atcore/consoleoutput.h>
#include "ideportablefixture.h"
#include "maincpuportablefixture.h"
#include "cartridgeportablefixture.h"
#include "covoxportablefixture.h"
extern const ATDeviceDefinition g_ATDeviceDefKMKJZIDE,g_ATDeviceDefKMKJZIDE2;
namespace KMKJZPortable {
using IDEPortable::Bytes;
using IDEPortable::Output;
struct Text final : ATConsoleOutput { std::string value; void WriteLine(const char *s) override { value+=s; value+='\n'; } };
struct IRQTarget { void AssertIRQ(int offset) { level=true; ++assertions; cpu->AssertIRQ(offset); } void NegateIRQ() { level=false; cpu->NegateIRQ(); } ATCPUEmulator *cpu=nullptr; bool level=false; unsigned assertions=0; };
inline ATPropertySet Settings(bool v2=true,const wchar_t *revision=L"d",unsigned id=0,bool sdx=true,bool protect=false,bool guard=true) { ATPropertySet p; p.SetString("revision",revision); p.SetUint32("id",id); p.SetBool("enablesdx",sdx); p.SetBool("writeprotect",protect); p.SetBool("nvramguard",guard); return p; }
struct Machine {
	explicit Machine(bool version2=true,const wchar_t *rev=L"d",unsigned initialId=0,bool attach=true,bool showIndicators=true,unsigned firmwareMask=3,const Bytes& nvram={}) : core(std::make_unique<MainCPUPortableFixture>()),v2(version2),revision(rev),id(initialId),indicate(showIndicators),flash(v2 ? 0x20000 : 0xC00),sdx(0x80000) {
		for(unsigned i=0;i<flash.size();++i) flash[i]=Pattern(i); for(unsigned i=0;i<sdx.size();++i) sdx[i]=SDXPattern(i);
		const auto mainType=v2 ? kATFirmwareType_KMKJZIDE2 : kATFirmwareType_KMKJZIDE;
		if(firmwareMask&1) Install(L"IDE.rom",flash,mainType); else Missing(L"MissingIDE.rom",mainType);
		if(v2) { if(firmwareMask&2) Install(L"SDX.rom",sdx,kATFirmwareType_KMKJZIDE2_SDX); else Missing(L"MissingSDX.rom",kATFirmwareType_KMKJZIDE2_SDX); }
		target.cpu=&core->mCPU; irq.Init(&target); pbi.Init(&core->mMemory,&irq); manager.Init(); if(!nvram.empty()) manager.SaveNVRAM("IDEPlus clock",nvram.data(),nvram.size()); manager.AddInitCallback([this](IATDevice& d) { Bind(d); });
		if(attach) { device=static_cast<ATKMKJZIDE *>(manager.AddDevice(v2 ? &g_ATDeviceDefKMKJZIDE2 : &g_ATDeviceDefKMKJZIDE,Settings(v2,rev,id))); device->ColdReset(); }
		else { vdrefptr<IATDevice> d; (v2 ? g_ATDeviceDefKMKJZIDE2 : g_ATDeviceDefKMKJZIDE).mpFactoryFn(Settings(v2,rev,id),~d); device=static_cast<ATKMKJZIDE *>(d.get()); device->SetManager(&manager); }
	}
	~Machine() { Stop(); device=nullptr; if(external) { external->Shutdown(); external.reset(); } pbi.Shutdown(); }
	void Bind(IATDevice& d) {
		static_cast<IATDeviceScheduling *>(d.AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(&core->mFastScheduler,&core->mSlowScheduler);
		static_cast<IATDeviceMemMap *>(d.AsInterface(IATDeviceMemMap::kTypeID))->InitMemMap(&core->mMemory);
		static_cast<IATDeviceFirmware *>(d.AsInterface(IATDeviceFirmware::kTypeID))->InitFirmware(&firmware);
		static_cast<IATDeviceIndicators *>(d.AsInterface(IATDeviceIndicators::kTypeID))->InitIndicators(indicate ? &indicators : nullptr);
		static_cast<IATDevicePBIConnection *>(d.AsInterface(IATDevicePBIConnection::kTypeID))->InitPBI(&pbi);
		static_cast<IATDeviceCartridge *>(d.AsInterface(IATDeviceCartridge::kTypeID))->InitCartridge(&port);
		static_cast<IATDeviceIRQSource *>(d.AsInterface(IATDeviceIRQSource::kTypeID))->InitIRQSource(&irq);
		static_cast<IATDeviceAudioOutput *>(d.AsInterface(IATDeviceAudioOutput::kTypeID))->InitAudioOutput(&audio);
	}
	void Stop() { if(!closed) { manager.RemoveAllDevices(true); closed=true; } }
	void Restart() { manager.AddDevice(device); closed=false; device->ColdReset(); }
	void Install(const wchar_t *name,const Bytes& bytes,ATFirmwareType type) { files.Write(name,bytes); ATFirmwareInfo info {}; info.mPath=files.File(name); info.mName=L"Generated portable IDE+ firmware"; info.mType=type; firmware.AddFirmware(info); firmware.SetDefaultFirmware(type,ATGetFirmwareIdFromPath(info.mPath.c_str())); }
	// Select an absent custom image explicitly: v1 has an embedded NoBIOS fallback.
	void Missing(const wchar_t *name,ATFirmwareType type) { ATFirmwareInfo info {}; info.mPath=files.File(name); info.mName=L"Missing test firmware"; info.mType=type; firmware.AddFirmware(info); firmware.SetDefaultFirmware(type,ATGetFirmwareIdFromPath(info.mPath.c_str())); }
	static uint8 Pattern(unsigned a) { return uint8(0x37+(a>>11)*11+(a&255)*13+(a>>8)*3); }
	static uint8 SDXPattern(unsigned a) { return uint8(0x59+(a>>13)*7+(a&255)*17+(a>>8)*3); }
	uint8 Read(uint16 a) { return core->mMemory.ReadByte(a); }
	uint8 Debug(uint16 a) { return core->mMemory.DebugReadByte(a); }
	void Write(uint16 a,uint8 v) { core->mMemory.WriteByte(a,v); }
	void Select(uint8 mask=0) { Write(0xD1FF,mask ? mask : uint8(1U<<id)); }
	void Deselect() { Write(0xD1FF,0); }
	void Tick(unsigned n) { while(n--) ATSCHEDULER_ADVANCE(&core->mFastScheduler); }
	uint8 Reg(uint8 r) { return Read(uint16(0xD110+r)); }
	void Reg(uint8 r,uint8 v) { Write(uint16(0xD110+r),v); }
	uint8 Wait(uint32 max=200001) { while(max--) { const auto s=Reg(7); if(!(s&0x80)) return s; Tick(1); } return Reg(7); }
	uint8 Command(uint8 c) { Reg(7,c); return Wait(); }
	void Drive(unsigned slot) { Reg(6,uint8(0xE0|(slot ? 0x10 : 0))); }
	void Format8(unsigned slot=0) { Drive(slot); Reg(1,1); Reg(2,0); Command(0xEF); }
	void LBA(uint32 lba,uint8 count=1,unsigned slot=0) { Reg(6,uint8(0xE0|(slot ? 0x10 : 0)|((lba>>24)&15))); Reg(2,count); Reg(3,uint8(lba)); Reg(4,uint8(lba>>8)); Reg(5,uint8(lba>>16)); }
	Bytes Data(size_t n,bool eight=false) { Bytes b; b.reserve(n); while(b.size()<n) { b.push_back(Reg(0)); if(!eight && b.size()<n) b.push_back(Read(0xD100)); } return b; }
	void Data(const Bytes& b,bool eight=false) { for(size_t i=0;i<b.size();i+=eight ? 1 : 2) { if(!eight) Write(0xD100,i+1<b.size() ? b[i+1] : 0xFF); Reg(0,b[i]); } }
	vdrefptr<ATIDEVHDImage> Disk(uint8 seed=0x37,bool readOnly=false) {
		VDStringW name; name.sprintf(L"Disk%u.vhd",unsigned(disks.size())); const auto path=files.File(name.c_str()); vdrefptr<ATIDEVHDImage> d {new ATIDEVHDImage}; d->InitNew(path.c_str(),4,8,1024,false,nullptr);
		Bytes bytes(1024*512); for(size_t i=0;i<bytes.size();++i) bytes[i]=DiskPattern(seed,i); d->WriteSectors(bytes.data(),0,1024); d->Flush(); d->Shutdown(); d->Init(path.c_str(),!readOnly,true); disks.push_back(d); device->AddChildDevice(d); return d;
	}
	static uint8 DiskPattern(uint8 seed,size_t i) { return uint8(seed+i*13+i/512); }
	static Bytes Expected(uint8 seed,uint32 lba,unsigned count=1) { Bytes b(count*512); for(size_t i=0;i<b.size();++i) b[i]=DiskPattern(seed,lba*size_t(512)+i); return b; }
	Bytes Stored(ATIDEVHDImage& d,uint32 lba,unsigned n=1) { Bytes b(n*512); d.ReadSectors(b.data(),lba,n); return b; }
	void FlashWrite(unsigned a,uint8 v,bool sparta=false) { if(sparta) { Write(0xD1FE,uint8(a>>13)); Write(uint16(0xA000+(a&0x1FFF)),v); } else { Write(0xD1FC,uint8(a>>11)); Write(uint16(0xD800+(a&0x7FF)),v); } }
	void Unlock(uint8 c,bool sparta=false) { FlashWrite(sparta ? 0x555 : 0x5555,0xAA,sparta); FlashWrite(sparta ? 0x2AA : 0x2AAA,0x55,sparta); FlashWrite(sparta ? 0x555 : 0x5555,c,sparta); }
	void Program(unsigned a,uint8 v,bool sparta=false) { Unlock(0xA0,sparta); FlashWrite(a,v,sparta); }
	void RTCAddress(uint8 a) { for(unsigned b=0;b<4;++b) Write(0xD120,(a&(1U<<b)) ? 0x80 : 0); }
	void RTCWrite(uint8 a,uint8 v) { RTCAddress(a); for(unsigned b=0;b<8;++b) Write(0xD120,(v&(1U<<b)) ? 0x80 : 0); }
	uint8 RTCRead(uint8 a) { RTCAddress(a); uint8 v=0; for(unsigned b=0;b<8;++b) if(Read(0xD120)&0x80) v|=uint8(1U<<b); return v; }
	Bytes RTCData() { Bytes b; for(unsigned a=0;a<10;++a) b.push_back(RTCRead(uint8(a))); return b; }
	void RTCData(const Bytes& b) { for(unsigned a=0;a<10;++a) RTCWrite(uint8(a),b[a]); }
	void AttachCart() { external=std::make_unique<ATCartridgeEmulator>(kATMemoryPri_Cartridge1,kATCartridgePriority_Default,false); external->InitCartridge(&port); external->Init(core->mMemory,core->mFastScheduler,&indicators); vdrefptr<IATCartridgeImage> image; ATCreateCartridgeImage(kATCartridgeMode_8K,~image); std::fill_n(static_cast<uint8 *>(image->GetBuffer()),image->GetImageSize(),0xA6); image->SetClean(); external->Load(image); external->ColdReset(); }
	ATPropertySet Properties(bool guard=true,bool protect=false,bool enableSDX=true) { return Settings(v2,revision.c_str(),id,enableSDX,protect,guard); }
	DeviceManagerPortable::Registry registry; HostDevicePortable::Sandbox files; std::unique_ptr<MainCPUPortableFixture> core; ATFirmwareManager firmware;
	IRQTarget target; ATIRQController irq; ATPBIManager pbi; ATCartridgePort port; CartridgeIndicatorProbe indicators; CovoxAudioHost audio; ATDeviceManager manager; vdrefptr<ATKMKJZIDE> device; std::unique_ptr<ATCartridgeEmulator> external;
	bool v2; std::wstring revision; unsigned id; bool indicate; Bytes flash,sdx; std::vector<vdrefptr<ATIDEVHDImage>> disks; bool closed=false;
};
}
#endif
