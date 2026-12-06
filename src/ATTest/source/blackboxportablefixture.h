// Production BlackBox behind the real memory map, CPU, IRQs and file-backed VHDs.
#ifndef f_ATTEST_BLACKBOXPORTABLEFIXTURE_H
#define f_ATTEST_BLACKBOXPORTABLEFIXTURE_H
#include <deque>
#include <vd2/system/zip.h>
#include <blackbox.h>
#include <firmwaremanager.h>
#include <idevhdimage.h>
#include <irqcontroller.h>
#include <at/atcore/deviceprinter.h>
#include <at/atcore/deviceserial.h>
#include "devicemanagerportablefixture.h"
#include "hostdeviceportablefixture.h"
#include "maincpuportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefBlackBox;
namespace BlackBoxPortable {
using Bytes = std::vector<uint8>;
struct Serial final : ATDeviceT<IATDeviceSerial> {
	void GetDeviceInfo(ATDeviceInfo& info) override { info = {}; }
	void SetOnStatusChange(const vdfunction<void(const ATDeviceSerialStatus&)>& fn) override { onStatus = fn; }
	void SetTerminalState(const ATDeviceSerialTerminalState& s) override { controls.push_back(s); }
	ATDeviceSerialStatus GetStatus() override { return status; }
	void SetOnReadReady(vdfunction<void()> fn) override { onRead = std::move(fn); }
	bool Read(uint32 baud, uint8& c, bool& fe) override { uint32 actual=0; fe=false; return Read(actual,c) && actual==baud; }
	bool Read(uint32& baud, uint8& c) override {
		if (receive.empty()) return false;
		baud=receive.front().first; c=receive.front().second; receive.pop_front(); ++reads; return true;
	}
	void Write(uint32 baud, uint8 c) override { sent.emplace_back(baud,c); }
	void FlushBuffers() override { receive.clear(); }
	void Status(const ATDeviceSerialStatus& s) { status=s; if(onStatus) onStatus(s); }
	void Queue(uint8 c, uint32 baud=19200) { receive.emplace_back(baud,c); if(onRead) onRead(); }
	ATDeviceSerialStatus status {};
	std::deque<std::pair<uint32,uint8>> receive;
	std::vector<std::pair<uint32,uint8>> sent;
	std::vector<ATDeviceSerialTerminalState> controls;
	vdfunction<void(const ATDeviceSerialStatus&)> onStatus;
	vdfunction<void()> onRead;
	unsigned reads=0;
};
struct Printer final : ATDeviceT<IATPrinterOutput> {
	void GetDeviceInfo(ATDeviceInfo& info) override { info = {}; }
	bool WantUnicode() const override { return false; }
	void WriteRaw(const uint8 *p, size_t n) override { bytes.insert(bytes.end(),p,p+n); }
	Bytes bytes;
};
struct Printing final : vdrefcounted<IATPrinterOutputManager> {
	vdrefptr<IATPrinterOutput> CreatePrinterOutput(const wchar_t *s) override { ++creates; name=s; return output; }
	vdrefptr<IATPrinterGraphicalOutput> CreatePrinterGraphicalOutput(const wchar_t *, const ATPrinterGraphicsSpec&) override { return {}; }
	vdrefptr<Printer> output {new Printer}; VDStringW name; unsigned creates=0;
};
struct IRQTarget {
	void AssertIRQ(int) { active=true; }
	void NegateIRQ() { active=false; }
	bool active=false;
};
struct Config { unsigned romSize=65536, ramSize=64, dips=0, blockSize=512; };
struct Result { bool valid=false; Bytes data, status; };
struct Machine {
	explicit Machine(const Config& c=Config{}) : config(c),core(std::make_unique<MainCPUPortableFixture>()) {
		rom.resize(c.romSize);
		for (unsigned i=0;i<rom.size();++i) rom[i]=Pattern(i);
		if (!rom.empty()) {
			SaveROM(); ATFirmwareInfo info {}; info.mPath=files.File(L"BlackBox.ROM");
			info.mName=L"Portable BlackBox test ROM"; info.mType=kATFirmwareType_BlackBox;
			firmware.AddFirmware(info); firmware.SetDefaultFirmware(info.mType,ATGetFirmwareIdFromPath(info.mPath.c_str()));
		}
		irq.Init(&irqTarget); manager.Init(); manager.RegisterService<IATPrinterOutputManager>(&printing);
		manager.AddInitCallback([this](IATDevice& d) {
			static_cast<IATDeviceMemMap *>(d.AsInterface(IATDeviceMemMap::kTypeID))->InitMemMap(&core->mMemory);
			static_cast<IATDeviceIRQSource *>(d.AsInterface(IATDeviceIRQSource::kTypeID))->InitIRQSource(&irq);
			static_cast<IATDeviceScheduling *>(d.AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(&core->mFastScheduler,&core->mSlowScheduler);
			static_cast<IATDeviceFirmware *>(d.AsInterface(IATDeviceFirmware::kTypeID))->InitFirmware(&firmware);
		});
		device=static_cast<ATBlackBoxEmulator *>(manager.AddDevice(&g_ATDeviceDefBlackBox,Settings(c)));
		device->ColdReset();
	}
	~Machine() { Stop(); }
	static ATPropertySet Settings(const Config& c) { ATPropertySet p; p.SetUint32("ramsize",c.ramSize); p.SetUint32("dipsw",c.dips); p.SetUint32("blksize",c.blockSize); return p; }
	static uint8 Pattern(unsigned i) { return uint8((i>>11)*7 + (i&255)*13 + (i>>8)*3 + 0x37); }
	void Stop() { if(device && !closed) { manager.RemoveAllDevices(true); closed=true; } }
	void Advance(uint32 cycles) { while(cycles--) { ATSCHEDULER_ADVANCE(&core->mFastScheduler); if(++slowPhase==114) { slowPhase=0; ATSCHEDULER_ADVANCE(&core->mSlowScheduler); } } }
	void Write(uint16 a,uint8 v) { core->mMemory.WriteByte(a,v); }
	uint8 Read(uint16 a) { return core->mMemory.ReadByte(a); }
	uint8 Debug(uint16 a) { return core->mMemory.DebugReadByte(a); }
	void VIA(uint8 r,uint8 v) { Write(uint16(0xD150+r),v); }
	uint8 VIA(uint8 r) { return Read(uint16(0xD150+r)); }
	uint8 DebugVIA(uint8 r) { return Debug(uint16(0xD150+r)); }
	void PIA(uint8 r,uint8 v) { static const uint8 swap[]={0,2,1,3}; Write(uint16(0xD180+swap[r]),v); }
	void Page(uint8 page,bool high=false,bool romHigh=false) {
		PIA(2,0x38); PIA(0,0xFF); PIA(2,0x3C); PIA(0,page);
		PIA(3,0x38); PIA(1,6); PIA(3,0x3C); PIA(1,uint8((high?2:0)|(romHigh?4:0)));
	}
	void Bank(uint8 bank,bool high=false) { Page(0,false,high); Write(0xD1C0,bank); }
	void SerialMode(uint8 command=9,uint8 control=0x1F) { Write(0xD122,command); Write(0xD123,control); }
	vdrefptr<Serial> AttachSerial(ATDeviceSerialStatus state={}) { vdrefptr<Serial> p {new Serial}; p->status=state; device->GetDeviceBus(0)->AddChildDevice(p); return p; }
	vdrefptr<Printer> AttachPrinter() { vdrefptr<Printer> p {new Printer}; device->GetDeviceBus(2)->AddChildDevice(p); return p; }
	void SaveROM() { files.Write(L"BlackBox.ROM",rom); }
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
	void SCSISetup() { VIA(12,0xEE); VIA(0,0xFF); VIA(2,0x0C); VIA(3,0); }
	void SCSIData(uint8 value) { VIA(1,value); VIA(3,0xFF); }
	bool SCSISelect(unsigned id=0) { SCSISetup(); SCSIData(uint8(1U<<id)); VIA(0,0xFB); const bool busy=!(DebugVIA(0)&0x40); VIA(0,0xFF); return busy; }
	void SCSIReset() { VIA(0,0xF7); VIA(0,0xFF); }
	void ACK() { VIA(12,0xEC); VIA(12,0xEE); }
	Result Execute(const Bytes& command,const Bytes& output={},unsigned id=0) {
		Result result; if(!SCSISelect(id)) return result; size_t ci=0,oi=0;
		for(unsigned steps=0;steps<200000;++steps) {
			const uint8 pins=DebugVIA(0);
			if(pins&0x40) { result.valid=ci==command.size() && oi==output.size(); return result; }
			if(pins&0x80) { Advance(2); continue; }
			const bool input=!(pins&1),control=!(pins&2);
			if(input) { VIA(3,0); const uint8 value=VIA(1); (control?result.status:result.data).push_back(value); }
			else if(control) { if(ci==command.size()) return result; SCSIData(command[ci++]); }
			else { if(oi==output.size()) return result; SCSIData(output[oi++]); }
			ACK();
		}
		return result;
	}
	DeviceManagerPortable::Registry registry; HostDevicePortable::Sandbox files; ATFirmwareManager firmware; Config config;
	std::unique_ptr<MainCPUPortableFixture> core; IRQTarget irqTarget; ATIRQController irq; Printing printing; ATDeviceManager manager;
	vdrefptr<ATBlackBoxEmulator> device; Bytes rom; std::vector<vdrefptr<IATDevice>> disks; unsigned slowPhase=0; bool closed=false;
};
inline bool Good(const Result& r,uint8 status=0x80) { return r.valid && r.status.size()==2 && r.status[0]==status && r.status[1]==0; }
}
#endif
