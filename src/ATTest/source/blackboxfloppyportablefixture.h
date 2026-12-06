// Production 6504, VIA, FDC, native disk images, host IRQ controller and audio.
#ifndef f_ATTEST_BLACKBOXFLOPPYPORTABLEFIXTURE_H
#define f_ATTEST_BLACKBOXFLOPPYPORTABLEFIXTURE_H
#include <blackboxfloppy.h>
#include <irqcontroller.h>
#include "printer820portablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefBlackBoxFloppy;
namespace BlackBoxFloppyPortable {
using Printer820Portable::Bytes;
using Printer820Portable::Code;
using Printer820Portable::Scheduling;
using Printer820Portable::Mixer;
struct Config : AMDCPortable::Config {
	std::array<int,4> slots {1,2,3,4};
	std::array<ATBlackBoxFloppyType,4> types {};
	std::array<ATBlackBoxFloppyMappingType,4> mappings {};
};
struct IRQTarget {
	void AssertIRQ(int) { asserted=true; ++assertions; }
	void NegateIRQ() { asserted=false; ++negations; }
	bool asserted=false; unsigned assertions=0,negations=0;
};
struct Machine {
	explicit Machine(const Config& c=Config{}) : config(c),host(std::make_unique<SIOPortableFixture>()),scheduling(*host),mixer(*scheduling.GetMachineScheduler()),disks(c) {
		Code code; code.Halt(); MakeROM(code.Finish(0x1000)); SaveROM();
		ATFirmwareInfo info {}; info.mPath=files.File(L"BlackBoxFloppy.ROM"); info.mName=L"Portable BlackBox Floppy test firmware"; info.mType=kATFirmwareType_BlackBoxFloppy;
		firmware.AddFirmware(info); firmware.SetDefaultFirmware(info.mType,ATGetFirmwareIdFromPath(info.mPath.c_str()));
		irq.Init(&irqTarget); manager.Init(); manager.RegisterService<IATDeviceSchedulingService>(&scheduling); manager.RegisterService<IATAudioMixer>(&mixer); manager.RegisterService<IATDiskDriveManager>(&disks); manager.RegisterService<ATIRQController>(&irq);
		manager.AddInitCallback([this](IATDevice& d) {
			static_cast<IATDeviceScheduling *>(d.AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(scheduling.GetMachineScheduler(),scheduling.GetSlowScheduler());
			static_cast<IATDeviceFirmware *>(d.AsInterface(IATDeviceFirmware::kTypeID))->InitFirmware(&firmware);
			static_cast<IATDeviceDiskDrive *>(d.AsInterface(IATDeviceDiskDrive::kTypeID))->InitDiskDrive(&disks);
		});
		device=static_cast<ATBlackBoxFloppyEmulator *>(manager.AddDevice(&g_ATDeviceDefBlackBoxFloppy,Settings(c))); device->ColdReset();
	}
	~Machine() { Stop(); }
	static ATPropertySet Settings(const Config& c) {
		ATPropertySet p; for(unsigned i=0;i<4;++i) { VDStringA key; key.sprintf("driveslot%u",i); p.SetInt32(key.c_str(),c.slots[i]); key.sprintf("drivetype%u",i); p.SetEnum(key.c_str(),c.types[i]); key.sprintf("drivemapping%u",i); p.SetEnum(key.c_str(),c.mappings[i]); } return p;
	}
	void Stop() { if(device && !closed) { manager.RemoveAllDevices(true); closed=true; } }
	void Run(uint32 n) { while(n) { const auto count=std::min(n,32U); host->Tick(count); device->RunUntilSynced(); n-=count; } }
	void MakeROM(const Bytes& b,uint16 entry=0x1000) { if(b.size()>0xFFA) std::abort(); rom.assign(4096,0xEA); std::copy(b.begin(),b.end(),rom.begin()); for(unsigned v:{0xFFA,0xFFC,0xFFE}) { rom[v]=uint8(entry); rom[v+1]=uint8(entry>>8); } }
	void SaveROM() { files.Write(L"BlackBoxFloppy.ROM",rom); }
	void Program(Code c,uint16 entry=0x1000) { MakeROM(c.Finish(entry),entry); SaveROM(); device->ReloadFirmware(); device->ColdReset(); }
	ATCPUExecState State() { ATCPUExecState s {}; device->GetExecState(s); return s; }
	void RunStep(const std::vector<bool>& done,size_t expected) { for(unsigned i=0;i<2000 && done.size()<expected;++i) { host->Tick(1); if(done.size()<expected) device->StepUpdate(); } }
	ATFDCEmulator& FDC() { return *static_cast<ATFDCEmulator *>(device->AsInterface(ATFDCEmulator::kTypeID)); }
	ATVIA6522Emulator& VIA() { return *static_cast<ATVIA6522Emulator *>(device->AsInterface(ATVIA6522Emulator::kTypeID)); }
	DiskInterfaceProbe& Slot(unsigned drive=0) { return disks.Slot(unsigned(config.slots[drive]-1)); }
	IATDiskImage& Image(unsigned drive=0) { return *Slot(drive).mDisk.GetDiskImage(); }
	// Public helpers use the disk's one-based sector number; image APIs use indices.
	void Fill(unsigned sector,const Bytes& b,unsigned drive=0) { if(!sector || !Image(drive).WriteVirtualSector(sector-1,b.data(),uint32(b.size()))) std::abort(); }
	Bytes Stored(unsigned sector,unsigned drive=0) { if(!sector) std::abort(); Bytes b(Image(drive).GetSectorSize(sector-1)); Image(drive).ReadVirtualSector(sector-1,b.data(),uint32(b.size())); return b; }
	void Select(int drive=0,bool mfm=false,bool side=false,bool fast=false) { control=uint8(((drive<0 ? 0 : 1U<<drive)^8)|(side ? 0 : 0x10)|(mfm ? 0 : 0x20)|(fast ? 0 : 0x40)|0x80); device->WriteByteVIA(0,control); device->WriteByteVIA(2,0xFF); }
	void Reg(uint8 index,uint8 value) { device->WriteByte(0xC00+index,value); }
	uint8 Reg(uint8 index) { return device->ReadByte(0xC00+index); }
	bool WaitIRQ(uint32 limit=2000000) { while(limit && !FDC().GetIrqStatus()) { const auto n=std::min(limit,114U); Run(n); limit-=n; } return FDC().GetIrqStatus(); }
	bool WaitDRQ(uint32 limit=2000000) { while(limit && !FDC().GetDrqStatus() && !FDC().GetIrqStatus()) { const auto n=std::min(limit,8U); Run(n); limit-=n; } return FDC().GetDrqStatus(); }
	AMDCPortable::RegistryScope registry; HostDevicePortable::Sandbox files; ATFirmwareManager firmware; Config config;
	std::unique_ptr<SIOPortableFixture> host; Scheduling scheduling; Mixer mixer; AMDCPortable::Disks disks; IRQTarget irqTarget; ATIRQController irq; ATDeviceManager manager;
	vdrefptr<ATBlackBoxFloppyEmulator> device; Bytes rom; uint8 control=0xF9; bool closed=false;
};
inline Code Transfer(bool write,unsigned count) {
	Code c; c.Write(0xC01,0); c.Write(0xC02,4); c.Write(0xC00,write ? 0xA8 : 0x88); c.Emit({0xA2,0}); c.Label("wait"); c.Emit({0xAD,0,0x0A,0x29,0x80}); c.Branch(0xF0,"wait");
	if(write) c.Emit({0xBD,0,2,0x8D,3,0x0C}); else c.Emit({0xAD,3,0x0C,0x9D,0,2});
	c.Emit({0xE8}); if(count!=256) c.Emit({0xE0,uint8(count)}); c.Branch(0xD0,"wait"); c.Halt(); return c;
}
}
#endif
