// Complete PBI disk board with real images, clocks, 8048/FDC and sample player.
#ifndef f_ATTEST_DISK1450PORTABLEFIXTURE_H
#define f_ATTEST_DISK1450PORTABLEFIXTURE_H
#include <map>
#include <1450xld.h>
#include <firmwaremanager.h>
#include <fdc.h>
#include <pbi.h>
#include <at/atcore/sioutils.h>
#include <at/atcpu/execstate.h>
#include <at/atcpu/history.h>
#include "mmuportablefixture.h"
#include "devicemanagerportablefixture.h"
#include "hostdeviceportablefixture.h"
#include "diskinterfaceportablefixture.h"
#include "modemsoundportablefixture.h"
extern const ATDeviceDefinition g_ATDeviceDef1450XLDiskController;
extern const ATDeviceDefinition g_ATDeviceDef1450XLDiskControllerFull;
extern const ATDeviceDefinition g_ATDeviceDef1450XLTONGDiskControllerFull;
namespace Disk1450Portable {
using Bytes = std::vector<uint8>;
enum class Model { HighLevel, Full, TONG };
struct Config {
	Model model = Model::HighLevel;
	uint32 size = 128, tracks = 40, sides = 1, sectors = 18;
	bool loaded = true, mfm = false, accurate = false, sounds = false;
};
struct Scheduling final : IATDeviceSchedulingService {
	Scheduling(ATScheduler& machine, ATScheduler& slow) : fast(machine), slowClock(slow) {}
	ATScheduler *GetMachineScheduler() const override { return &fast; }
	ATScheduler *GetSlowScheduler() const override { return &slowClock; }
	ATScheduler& fast; ATScheduler& slowClock;
};
struct Disks final : IATDiskDriveManager {
	explicit Disks(const Config& config = {}) {
		if (config.loaded) {
			ATDiskGeometryInfo geometry {}; geometry.mSectorSize = uint16(config.size); geometry.mBootSectorCount = 3;
			geometry.mTrackCount = config.tracks; geometry.mSideCount = uint8(config.sides); geometry.mSectorsPerTrack = config.sectors;
			geometry.mTotalSectorCount = config.tracks * config.sides * config.sectors; geometry.mbMFM = config.mfm;
			slot.mDisk.CreateDisk(geometry); slot.mDisk.SetWriteMode(kATMediaWriteMode_VRW);
		}
		slot.mDisk.SetAccurateSectorTimingEnabled(config.accurate); slot.mDisk.SetDriveSoundsEnabled(config.sounds);
	}
	ATDiskInterface *GetDiskInterface(uint32 index) override { requested.push_back(index); return index ? nullptr : &slot.mDisk; }
	DiskInterfaceProbe slot; std::vector<uint32> requested;
};
struct Code {
	void Emit(std::initializer_list<uint8> bytes) { data.insert(data.end(), bytes); }
	void A(uint8 value) { Emit({0x23,value}); }
	void P1(uint8 value) { A(value); Emit({0x39}); }
	void P2(uint8 value) { A(value); Emit({0x3A}); }
	void R0(uint8 value) { Emit({0xB8,value}); }
	void Label(const std::string& label) { labels[label] = data.size(); }
	void Jump(uint8 opcode, const std::string& label) { Emit({opcode,0}); references.emplace_back(data.size()-1,label); }
	void Halt() { Label("halt"); Jump(0x04,"halt"); }
	Bytes Finish() {
		if (data.size() > 256) std::abort();
		for (const auto& reference : references) data[reference.first] = uint8(labels.at(reference.second));
		return data;
	}
	Bytes data; std::map<std::string,size_t> labels; std::vector<std::pair<size_t,std::string>> references;
};
struct Machine {
	explicit Machine(Model model = Model::HighLevel) : Machine(WithModel(model)) {}
	static Config WithModel(Model model) { Config config; config.model = model; return config; }
	explicit Machine(const Config& settings) : config(settings), core(std::make_unique<MMUPortableFixture>()),
		samples(core->mScheduler), scheduling(core->mScheduler,slow), disks(config), handler(4096), controller(4096) {
		slow.SetRate(VDFraction(17897725,1140));
		for (unsigned i=0;i<handler.size();++i) handler[i]=uint8(0x37+i*13+(i>>8)*19);
		handler[3]=0x80; handler[11]=0x91; controller[0]=4; // JMP 0, real 8048 idle firmware.
		SaveROMs(); AddFirmware(L"1450Handler.ROM",kATFirmwareType_1450XLDiskHandler);
		AddFirmware(L"1450Controller.ROM",config.model==Model::TONG ? kATFirmwareType_1450XLTONGDiskController : kATFirmwareType_1450XLDiskController);
		pbi.Init(&core->mMemory,&core->mIRQ); manager.Init();
		manager.RegisterService<IATDeviceSchedulingService>(&scheduling); manager.RegisterService<IATDevicePBIManager>(&pbi);
		manager.RegisterService<IATDiskDriveManager>(&disks); manager.RegisterService<IATAudioMixer>(&samples);
		manager.AddInitCallback([this](IATDevice& d) {
			static_cast<IATDeviceMemMap *>(d.AsInterface(IATDeviceMemMap::kTypeID))->InitMemMap(&core->mMemory);
			static_cast<IATDeviceFirmware *>(d.AsInterface(IATDeviceFirmware::kTypeID))->InitFirmware(&firmware);
			if (auto *s=static_cast<IATDeviceScheduling *>(d.AsInterface(IATDeviceScheduling::kTypeID))) s->InitScheduling(&core->mScheduler,&slow);
			static_cast<IATDeviceAudioOutput *>(d.AsInterface(IATDeviceAudioOutput::kTypeID))->InitAudioOutput(&samples);
		});
		const auto& definition=config.model==Model::HighLevel ? g_ATDeviceDef1450XLDiskController : config.model==Model::Full ? g_ATDeviceDef1450XLDiskControllerFull : g_ATDeviceDef1450XLTONGDiskControllerFull;
		device=static_cast<AT1450XLDiskDevice *>(manager.AddDevice(&definition,{}));
	}
	~Machine() { Stop(); pbi.Shutdown(); }
	void Stop() { if (!stopped) { manager.RemoveAllDevices(true); stopped=true; } }
	void AddFirmware(const wchar_t *path,ATFirmwareType type) {
		ATFirmwareInfo info {}; info.mPath=files.File(path); info.mName=L"Portable 1450XLD test ROM"; info.mType=type;
		firmware.AddFirmware(info); firmware.SetDefaultFirmware(type,ATGetFirmwareIdFromPath(info.mPath.c_str()));
	}
	void SaveROMs() { files.Write(L"1450Handler.ROM",handler); files.Write(L"1450Controller.ROM",controller); }
	bool Reload() { SaveROMs(); return device->ReloadFirmware(); }
	void Program(Code code) { const auto bytes=code.Finish(); controller.assign(4096,0); std::copy(bytes.begin(),bytes.end(),controller.begin()); Reload(); device->ColdReset(); }
	IATDebugTarget& Target() { return *static_cast<IATDeviceDebugTarget *>(device->AsInterface(IATDeviceDebugTarget::kTypeID))->GetDebugTarget(0); }
	IATDebugTargetExecutionControl& Execution() { return *static_cast<IATDebugTargetExecutionControl *>(device->AsInterface(IATDebugTargetExecutionControl::kTypeID)); }
	IATDebugTargetHistory& History() { return *static_cast<IATDebugTargetHistory *>(device->AsInterface(IATDebugTargetHistory::kTypeID)); }
	ATFDCEmulator& FDC() { return *static_cast<ATFDCEmulator *>(device->AsInterface(ATFDCEmulator::kTypeID)); }
	ATCPUExecState State() { ATCPUExecState state {}; Target().GetExecState(state); return state; }
	void Run(uint32 ticks) {
		auto& fast=core->mScheduler;
		while (ticks) {
			const uint32 step=std::min({ticks,uint32(114-phase),fast.GetTicksToNextEvent()}); if (!step) std::abort();
			ATSCHEDULER_ADVANCE_N(&fast,step); fast.UpdateTick64(); phase+=step; ticks-=step;
			if (phase==114) { phase=0; ATSCHEDULER_ADVANCE(&slow); slow.UpdateTick64(); }
		}
	}
	void Post() { Run(4116477+114); Select(); }
	uint8 Read(uint16 address) { return core->mMemory.ReadByte(address); }
	uint8 Debug(uint16 address) { return core->mMemory.DebugReadByte(address); }
	void Write(uint16 address,uint8 value) { core->mMemory.WriteByte(address,value); }
	void Select(uint8 selection=1) { Write(0xD1FF,selection); }
	bool Busy() { return (device->ReadPBIStatus(0,false)&1)!=0; }
	bool Wait(uint32 limit=16000000) { while (Busy() && limit) { const auto ticks=std::min(limit,114U); Run(ticks); limit-=ticks; } return !Busy(); }
	uint8 Request() { Write(0xD110,0); if (!Wait()) std::abort(); return Read(0xD114); }
	Bytes Frame(uint8 command,uint16 sector=1,uint8 unit=0x31) {
		Bytes bytes={unit,command,uint8(sector),uint8(sector>>8)}; bytes.push_back(ATComputeSIOChecksum(bytes.data(),4)); return bytes;
	}
	uint8 Command(uint8 command,uint16 sector=1,uint8 unit=0x31,bool corrupt=false) {
		device->SetDiskAttn(true); auto bytes=Frame(command,sector,unit); if (corrupt) bytes.back()^=1;
		for (auto byte:bytes) { Write(0xD110,byte); if (!Wait()) std::abort(); }
		return Read(0xD114);
	}
	Bytes Receive(unsigned count) { Bytes bytes; while (count--) bytes.push_back(Request()); return bytes; }
	bool SendData(const Bytes& data,bool corrupt=false) {
		Bytes frame=data; frame.push_back(ATComputeSIOChecksum(data.data(),uint32(data.size()))); if (corrupt) frame.back()^=1;
		for (auto byte:frame) { Write(0xD110,byte); if (!Wait()) return false; } return true;
	}
	IATDiskImage& Image() { return *disks.slot.mDisk.GetDiskImage(); }
	void Fill(uint32 sector,const Bytes& data) { if (!Image().WriteVirtualSector(sector-1,data.data(),uint32(data.size()))) std::abort(); }
	Bytes Stored(uint32 sector) { Bytes data(Image().GetSectorSize(sector-1)); Image().ReadVirtualSector(sector-1,data.data(),uint32(data.size())); return data; }
	std::vector<float> Audio(uint32 count=512) {
		const uint64 start=core->mScheduler.GetTick64(); Run(count*28);
		std::vector<float> output(count); std::array<float,kATAudioMixCount> levels; levels.fill(1);
		ATSyncAudioMixInfo mix {}; mix.mStartTime=start; mix.mNumCycles=count*28; mix.mCount=count;
		mix.mMixingRate=ModemSoundPortable::Mixer::kRate; mix.mpLeft=output.data(); mix.mpMixLevels=levels.data(); samples.player.WriteAudio(mix);
		return output;
	}
	DeviceManagerPortable::Registry registry; HostDevicePortable::Sandbox files; ATFirmwareManager firmware; Config config;
	std::unique_ptr<MMUPortableFixture> core; ATScheduler slow; ModemSoundPortable::Mixer samples; Scheduling scheduling;
	Disks disks; ATPBIManager pbi; ATDeviceManager manager; vdrefptr<AT1450XLDiskDevice> device;
	Bytes handler,controller; uint32 phase=0; bool stopped=false;
};
inline Bytes Pattern(unsigned size=128,uint8 seed=7) { Bytes bytes(size); for (unsigned i=0;i<size;++i) bytes[i]=uint8(i*37+seed); return bytes; }
inline bool Checked(const Bytes& bytes) { return !bytes.empty() && ATComputeSIOChecksum(bytes.data(),uint32(bytes.size()-1))==bytes.back(); }
inline uint8 FDCSelect(Model model,uint8 reg=0,bool mfm=false) { return uint8((model==Model::TONG ? 0xA0 : 0x88) | (mfm ? 0 : 0x10) | reg); }
inline uint8 RAMSelect(Model model) { return model==Model::TONG ? 0xF0 : 0xB8; }
inline void FDCWrite(Code& code,Model model,uint8 reg,uint8 value) { code.P1(FDCSelect(model,reg)); code.R0(0); code.A(value); code.Emit({0x90}); }
inline void FDCRead(Code& code,Model model,uint8 reg) { code.P1(FDCSelect(model,reg)); code.R0(0); code.Emit({0x80}); }
}
#endif
