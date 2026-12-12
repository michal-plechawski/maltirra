// Production MIO behind the real memory map, CPU, IRQs and file-backed VHDs.
#ifndef f_ATTEST_MIOPORTABLEFIXTURE_H
#define f_ATTEST_MIOPORTABLEFIXTURE_H
#include <deque>
#include <vd2/system/zip.h>
#include <mio.h>
#include <firmwaremanager.h>
#include <idevhdimage.h>
#include <irqcontroller.h>
#include "devicemanagerportablefixture.h"
#include "hostdeviceportablefixture.h"
#include "maincpuportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefMIO;
namespace MIOPortable {
using Bytes = std::vector<uint8>;
constexpr uint16 kData=0xD1E1, kStatus=0xD1E2, kControl=0xD1FE, kModem=0xD1E3, kACIA=0xD1C0;
struct Serial final : ATDeviceT<IATDeviceSerial> {
	void GetDeviceInfo(ATDeviceInfo& info) override { info={}; }
	void SetOnStatusChange(const vdfunction<void(const ATDeviceSerialStatus&)>& fn) override { onStatus=fn; }
	void SetTerminalState(const ATDeviceSerialTerminalState& s) override { controls.push_back(s); }
	ATDeviceSerialStatus GetStatus() override { return status; }
	void SetOnReadReady(vdfunction<void()> fn) override { onRead=std::move(fn); }
	bool Read(uint32 baud,uint8& c,bool& fe) override { uint32 actual=0; fe=false; return Read(actual,c) && actual==baud; }
	bool Read(uint32& baud,uint8& c) override {
		if(receive.empty()) return false;
		baud=receive.front().first; c=receive.front().second; receive.pop_front(); ++reads; return true;
	}
	void Write(uint32 baud,uint8 c) override { sent.emplace_back(baud,c); }
	void FlushBuffers() override { receive.clear(); }
	void Status(const ATDeviceSerialStatus& s) { status=s; if(onStatus) onStatus(s); }
	void Queue(uint8 c,uint32 baud=19200) { receive.emplace_back(baud,c); if(onRead) onRead(); }
	ATDeviceSerialStatus status {};
	std::deque<std::pair<uint32,uint8>> receive;
	std::vector<std::pair<uint32,uint8>> sent;
	std::vector<ATDeviceSerialTerminalState> controls;
	vdfunction<void(const ATDeviceSerialStatus&)> onStatus;
	vdfunction<void()> onRead;
	unsigned reads=0;
};
struct Printer final : ATDeviceT<IATPrinterOutput> {
	void GetDeviceInfo(ATDeviceInfo& info) override { info={}; }
	bool WantUnicode() const override { return false; }
	void WriteRaw(const uint8 *p,size_t n) override { bytes.insert(bytes.end(),p,p+n); }
	Bytes bytes;
};
struct Printing final : vdrefcounted<IATPrinterOutputManager> {
	vdrefptr<IATPrinterOutput> CreatePrinterOutput(const wchar_t *s) override { ++creates; name=s; return output; }
	vdrefptr<IATPrinterGraphicalOutput> CreatePrinterGraphicalOutput(const wchar_t *,const ATPrinterGraphicsSpec&) override { return {}; }
	vdrefptr<Printer> output {new Printer}; VDStringW name; unsigned creates=0;
};
struct IRQTarget {
	void AssertIRQ(int) { active=true; }
	void NegateIRQ() { active=false; }
	bool active=false;
};
struct Result { bool valid=false; Bytes data,status; };
struct Machine {
	explicit Machine(unsigned romSize=8192) : core(std::make_unique<MainCPUPortableFixture>()) {
		rom.resize(romSize); for(unsigned i=0;i<rom.size();++i) rom[i]=Pattern(i);
		if(!rom.empty()) {
			SaveROM(); ATFirmwareInfo info {}; info.mPath=files.File(L"MIO.ROM");
			info.mName=L"Portable MIO test ROM"; info.mType=kATFirmwareType_MIO;
			firmware.AddFirmware(info); firmware.SetDefaultFirmware(info.mType,ATGetFirmwareIdFromPath(info.mPath.c_str()));
		}
		irq.Init(&irqTarget); manager.Init(); manager.RegisterService<IATPrinterOutputManager>(&printing);
		manager.AddInitCallback([this](IATDevice& d) {
			static_cast<IATDeviceMemMap *>(d.AsInterface(IATDeviceMemMap::kTypeID))->InitMemMap(&core->mMemory);
			static_cast<IATDeviceIRQSource *>(d.AsInterface(IATDeviceIRQSource::kTypeID))->InitIRQSource(&irq);
			static_cast<IATDeviceScheduling *>(d.AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(&core->mFastScheduler,&core->mSlowScheduler);
			static_cast<IATDeviceFirmware *>(d.AsInterface(IATDeviceFirmware::kTypeID))->InitFirmware(&firmware);
		});
		device=static_cast<ATMIOEmulator *>(manager.AddDevice(&g_ATDeviceDefMIO,{})); device->ColdReset();
	}
	~Machine() { Stop(); }
	static uint8 Pattern(unsigned i) { return uint8((i>>11)*7+(i&255)*13+(i>>8)*3+0x37); }
	void Stop() { if(device && !closed) { manager.RemoveAllDevices(true); closed=true; } }
	void Advance(uint32 cycles) { while(cycles--) { ATSCHEDULER_ADVANCE(&core->mFastScheduler); if(++slowPhase==114) { slowPhase=0; ATSCHEDULER_ADVANCE(&core->mSlowScheduler); } } }
	void Write(uint16 a,uint8 v) { core->mMemory.WriteByte(a,v); }
	uint8 Read(uint16 a) { return core->mMemory.ReadByte(a); }
	uint8 Debug(uint16 a) { return core->mMemory.DebugReadByte(a); }
	void Control(uint8 c) { control=c; Write(kControl,c); }
	void Page(unsigned page,bool enabled=true) { Control(uint8((control&0xD0)|(enabled?0x20:0)|((page>>8)&15))); Write(0xD1E0,uint8(page)); }
	void Bank(int bank) { Write(0xD1FF,bank<0?0:uint8(4U<<bank)); }
	void SerialMode(uint8 command=9,uint8 format=0x1F) { Write(kACIA+2,command); Write(kACIA+3,format); }
	vdrefptr<Serial> AttachSerial(ATDeviceSerialStatus status={}) { vdrefptr<Serial> p {new Serial}; p->status=status; device->GetDeviceBus(0)->AddChildDevice(p); return p; }
	vdrefptr<Printer> AttachPrinter() { vdrefptr<Printer> p {new Printer}; device->GetDeviceBus(2)->AddChildDevice(p); return p; }
	void Print(uint8 c) { Write(kData,c); Control(uint8(control&~0x40)); Control(uint8(control|0x40)); }
	void SaveROM() { files.Write(L"MIO.ROM",rom); }
	bool Reload() { SaveROM(); return device->ReloadFirmware(); }
	vdrefptr<IATObjectState> Save() {
		ATSnapshotContext ctx; auto state=device->SaveState(ctx); VDMemoryBufferStream stream;
		std::unique_ptr<IVDZipArchiveWriter> zip(VDCreateZipArchiveWriter(stream));
		std::unique_ptr<IATSaveStateSerializer> w(ATCreateSaveStateSerializer(L"state.json"));
		w->Serialize(*zip,*state); zip->Finalize(); zip.reset(); stream.Seek(0);
		VDZipArchive archive; archive.Init(&stream);
		std::unique_ptr<IATSaveStateDeserializer> r(ATCreateSaveStateDeserializer(L"state.json"));
		vdrefptr<IATSerializable> result; r->Deserialize(archive,~result);
		return vdrefptr<IATObjectState>(static_cast<IATObjectState *>(result.get()));
	}
	void Load(const IATObjectState *s) { ATSnapshotContext ctx; device->LoadState(s,ctx); }
	vdrefptr<IATDevice> Disk(uint8 seed=0x37,bool readOnly=false) {
		VDStringW name; name.sprintf(L"Disk%u.vhd",unsigned(disks.size())); const auto path=files.File(name.c_str());
		ATIDEVHDImage image; image.InitNew(path.c_str(),4,8,32,false,nullptr);
		Bytes bytes(32*512); for(unsigned i=0;i<bytes.size();++i) bytes[i]=uint8(seed+i*13+i/512);
		image.WriteSectors(bytes.data(),0,32); image.Flush(); image.Shutdown();
		ATPropertySet props; props.SetString("path",path.c_str()); props.SetBool("write_enabled",!readOnly); props.SetBool("solid_state",true);
		vdrefptr<IATDevice> d; ATCreateDeviceHardDiskVHDImage(props,~d); disks.push_back(d); device->GetDeviceBus(1)->AddChildDevice(d); return d;
	}
	Bytes Stored(IATDevice& disk,unsigned sector) { Bytes b(512); vdpoly_cast<IATBlockDevice *>(&disk)->ReadSectors(b.data(),sector,1); return b; }
	void SCSIData(uint8 c) { Write(kData,uint8(~c)); }
	bool SCSISelect(unsigned id=0) { Read(kStatus); SCSIData(uint8(1U<<id)); Control(uint8(control|0x10)); const bool busy=!(Debug(kStatus)&0x20); Control(uint8(control&~0x10)); return busy; }
	void SCSIReset() { Read(0xD1E0); Read(kStatus); Advance(2); }
	Result Execute(const Bytes& command,const Bytes& output={},unsigned id=0) {
		Result result; if(!SCSISelect(id)) return result; size_t ci=0,oi=0;
		for(unsigned steps=0;steps<200000;++steps) {
			const uint8 pins=Debug(kStatus);
			if(pins&0x20) { result.valid=ci==command.size() && oi==output.size(); return result; }
			if(pins&0x80) { Advance(2); continue; }
			const bool input=!(pins&4),controlPhase=!(pins&1);
			if(input) { const uint8 c=uint8(~Read(kData)); (controlPhase?result.status:result.data).push_back(c); }
			else if(controlPhase) { if(ci==command.size()) return result; SCSIData(command[ci++]); }
			else { if(oi==output.size()) return result; SCSIData(output[oi++]); }
			Advance(2); // production MIO's deferred REQ-to-ACK release and direction change
		}
		return result;
	}
	DeviceManagerPortable::Registry registry; HostDevicePortable::Sandbox files; ATFirmwareManager firmware;
	std::unique_ptr<MainCPUPortableFixture> core; IRQTarget irqTarget; ATIRQController irq; Printing printing; ATDeviceManager manager;
	vdrefptr<ATMIOEmulator> device; Bytes rom; std::vector<vdrefptr<IATDevice>> disks; unsigned slowPhase=0; uint8 control=0x40; bool closed=false;
};
inline bool Good(const Result& r,uint8 status=0x80) { return r.valid && r.status.size()==2 && r.status[0]==status && r.status[1]==0; }
}
#endif
