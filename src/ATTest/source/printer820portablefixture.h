// Full 6507/RIOT printer, native test ROMs, real SIO/POKEY, audio and paper output.
#ifndef f_ATTEST_PRINTER820PORTABLEFIXTURE_H
#define f_ATTEST_PRINTER820PORTABLEFIXTURE_H
#include <820full.h>
#include "printer1029portablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefPrinter820Full;
namespace Printer820Portable {
using Printer1029Portable::Bytes;
using Printer1029Portable::Column;
using Printer1029Portable::Near;
using Printer1029Portable::Scheduling;
using Printer1029Portable::Mixer;

struct Code {
	void Emit(std::initializer_list<uint8> b) { bytes.insert(bytes.end(),b); }
	void Write(uint16 a,uint8 v) { Emit({0xA9,v,0x8D,uint8(a),uint8(a>>8)}); }
	void Read(uint16 a,uint8 dest=0x80) { Emit({0xAD,uint8(a),uint8(a>>8),0x85,dest}); }
	void Nops(unsigned count) { bytes.insert(bytes.end(),count,0xEA); }
	void Label(const std::string& name) { labels[name]=bytes.size(); }
	void Ref(uint8 op,const std::string& name,bool relative=false) { Emit({op,0}); refs.push_back({bytes.size()-1,name,relative}); if(!relative) Emit({0}); }
	void Branch(uint8 op,const std::string& name) { Ref(op,name,true); }
	void Jump(const std::string& name) { Ref(0x4C,name); }
	void Halt() { Label("halt"); Jump("halt"); }
	// Each delay is a real 6502 loop. Keep both taken branches in one page.
	unsigned Padding() const { const unsigned low=(0x800+unsigned(bytes.size()))&255; return low>245 ? 256-low : 0; }
	unsigned Delay(uint8 outer,uint8 inner) {
		if(!outer || !inner) std::abort(); const unsigned padding=Padding(); Nops(padding);
		Emit({0xA2,outer,0xA0,inner,0x88,0xD0,0xFD,0xCA,0xD0,0xF8});
		return padding*2+unsigned(outer)*(5*unsigned(inner)+6)+1;
	}
	void DelayCycles(unsigned cycles) {
		while(cycles>=1282+Padding()*2) {
			const unsigned padding=Padding()*2; unsigned outer=std::min(255U,(cycles-padding-1)/1281),inner=255;
			if(cycles-padding-outer*1281-1==1) { if(outer>1) --outer; else --inner; }
			cycles-=Delay(uint8(outer),uint8(inner));
		}
		if(cycles>=17+Padding()*2) {
			const unsigned padding=Padding()*2; unsigned inner=std::min(255U,(cycles-padding-7)/5);
			if(cycles-padding-inner*5-7==1) --inner;
			cycles-=Delay(1,uint8(inner));
		}
		if(cycles==1) std::abort();
		if(cycles&1) { Emit({0x24,0xFF}); cycles-=3; }
		Nops(cycles/2);
	}
	Bytes Finish(uint16 base=0x800) {
		for(const auto& r:refs) {
			const auto target=labels.at(r.name); const uint16 address=uint16(base+target);
			if(r.relative) { const auto distance=ptrdiff_t(target)-ptrdiff_t(r.pos)-1; if(distance<-128 || distance>127) std::abort(); bytes[r.pos]=uint8(distance); }
			else { bytes[r.pos]=uint8(address); bytes[r.pos+1]=uint8(address>>8); }
		}
		return bytes;
	}
	struct RefInfo { size_t pos; std::string name; bool relative; };
	Bytes bytes; std::map<std::string,size_t> labels; std::vector<RefInfo> refs;
};

struct Machine {
	explicit Machine(bool command=false) : host(std::make_unique<SIOPortableFixture>()),scheduling(*host),mixer(*scheduling.GetMachineScheduler()) {
		Code c; c.Halt(); MakeROM(c.Finish()); SaveROM();
		ATFirmwareInfo info {}; info.mPath=files.File(L"820.ROM"); info.mName=L"Portable 820 test firmware"; info.mType=kATFirmwareType_820;
		firmware.AddFirmware(info); firmware.SetDefaultFirmware(info.mType,ATGetFirmwareIdFromPath(info.mPath.c_str()));
		host->mMachine.mChips.mPOKEY.SetCommandLine(command); manager.Init();
		manager.RegisterService<IATDeviceSchedulingService>(&scheduling); manager.RegisterService<IATAudioMixer>(&mixer); manager.RegisterService<IATPrinterOutputManager>(&output);
		manager.AddInitCallback([this](IATDevice& d) {
			static_cast<IATDeviceScheduling *>(d.AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(scheduling.GetMachineScheduler(),scheduling.GetSlowScheduler());
			static_cast<IATDeviceFirmware *>(d.AsInterface(IATDeviceFirmware::kTypeID))->InitFirmware(&firmware);
			static_cast<IATDeviceSIO *>(d.AsInterface(IATDeviceSIO::kTypeID))->InitSIO(&host->mManager);
		});
		device=static_cast<ATDevice820Full *>(manager.AddDevice(&g_ATDeviceDefPrinter820Full,ATPropertySet()));
	}
	~Machine() { Stop(); }
	void Stop() { if(device && !closed) { manager.RemoveAllDevices(true); closed=true; } }
	void MakeROM(const Bytes& b,uint16 entry=0x800) { if(b.size()>0x7FA) std::abort(); rom.assign(2048,0xEA); std::copy(b.begin(),b.end(),rom.begin()); for(unsigned v:{0x7FA,0x7FC,0x7FE}) { rom[v]=uint8(entry); rom[v+1]=uint8(entry>>8); } }
	void SaveROM() { files.Write(L"820.ROM",rom); }
	void Program(Code c,uint16 entry=0x800) { MakeROM(c.Finish(entry),entry); SaveROM(); device->ReloadFirmware(); device->PeripheralColdReset(); }
	void Execute(Code c,uint16 entry=0x800) { MakeROM(c.Finish(entry),entry); SaveROM(); device->ReloadFirmware(); auto s=State(); if(s.m6502.mPC==entry) { s.m6502.mPC=entry+1; device->SetExecState(s); } s.m6502.mPC=entry; device->SetExecState(s); }
	void Run(uint32 n) { host->Tick(n); device->RunUntilSynced(); }
	void DriveCycles(uint32 cycles) {
		// Measure the device clock through its real free-running /1 RIOT timer.
		device->WriteByte(0x214,0xFF); uint8 previous=device->DebugReadByte(0x204);
		while(cycles) {
			Run(cycles>128 ? 114 : 1); const uint8 next=device->DebugReadByte(0x204),delta=uint8(previous-next);
			if(delta>cycles) std::abort(); cycles-=delta; previous=next;
		}
	}
	void SetupPins() { device->WriteByte(0x200,0xFF); device->WriteByte(0x201,0xFF); }
	void Motor(bool enabled) { device->WriteByte(0x200,enabled ? 0xFE : 0xFF); }
	void Pin(uint8 pins=1,bool motor=false) { const uint8 released=motor ? 0xFE : 0xFF; device->WriteByte(0x200,uint8(released&~(pins<<1))); device->WriteByte(0x200,released); }
	uint64 Time() const { return scheduling.GetMachineScheduler()->GetTick64(); }
	void Until(uint64 t) { if(t>Time()) Run(uint32(t-Time())); }
	void RunStep(const std::vector<bool>& done,size_t expected) { for(uint32 i=0;i<2000 && done.size()<expected;++i) { host->Tick(1); if(done.size()<expected) device->StepUpdate(); } }
	ATCPUExecState State() { ATCPUExecState s {}; device->GetExecState(s); return s; }
	uint8 RAM(uint8 a) { return device->ReadByte(a); }
	void Begin(uint8 value,uint32 rate=93) { host->mManager.PokeyBeginWriteSIO(value,false,rate); }
	void Command(bool value) { host->mMachine.mChips.mPOKEY.SetCommandLine(value); }
	std::vector<Column> Columns() { std::vector<Column> result; auto& out=output.GetGraphicalOutput(0); ATPrinterGraphicalOutput::CullInfo info {}; const vdrect32f rect(-100,-100,1000,1000); if(out.PreCull(info,rect)) { vdfastvector<ATPrinterGraphicalOutput::RenderColumn> columns; float y=0; while(out.ExtractNextLine(columns,y,info,rect)) for(const auto& c:columns) result.push_back({c.mX,y,c.mPins}); } return result; }
	AMDCPortable::RegistryScope registry; HostDevicePortable::Sandbox files; ATFirmwareManager firmware;
	std::unique_ptr<SIOPortableFixture> host; Scheduling scheduling; Mixer mixer; ATPrinterOutputManager output; ATDeviceManager manager;
	vdrefptr<ATDevice820Full> device; Bytes rom; bool closed=false;
};

inline void Pins(Code& c,uint8 mask=1,bool motor=false) { const uint8 released=motor ? 0xFE : 0xFF; c.Write(0x200,uint8(released&~(mask<<1))); c.Write(0x200,released); }
inline void SetupPins(Code& c,bool motor=false) { c.Write(0x200,0xFF); c.Write(0x201,0xFF); if(motor) c.Write(0x200,0xFE); }
inline void Transmit(Code& c,uint8 value) { c.Write(0x202,0xFF); c.Write(0x203,0x10); for(unsigned i=0;i<10;++i) { const bool bit=i==0 ? false : i==9 ? true : ((value>>(i-1))&1)!=0; c.Write(0x202,bit ? 0xFF : 0xEF); c.Nops(23); } }
inline Code SampleB(uint8 dest=0x80) { Code c; c.Read(0x202,dest); c.Halt(); return c; }
}
#endif
