// Test ROMs run in the full 8048 printer with real SIO, audio and graphical output.
#ifndef f_ATTEST_PRINTER1029PORTABLEFIXTURE_H
#define f_ATTEST_PRINTER1029PORTABLEFIXTURE_H
#include <1029full.h>
#include "printer1025portablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefPrinter1029Full;
namespace Printer1029Portable {

using Printer1025Portable::Bytes;
using Printer1025Portable::Near;
using Printer1025Portable::Column;
using Printer1025Portable::Scheduling;

struct Code {
	void Emit(std::initializer_list<uint8> bytes) { data.insert(data.end(),bytes); }
	void Nops(size_t n) { data.insert(data.end(),n,0); }
	void Port(uint8 port,uint8 value) { Emit({0x23,value,uint8(0x39+port)}); }
	void Store(uint8 addr) { Emit({0xB8,addr,0xA0}); }
	void Direct(uint8 addr,uint8 value) { Emit({0xB8,addr,0xB0,value}); }
	void ReadPort(uint8 port,uint8 dest) { Emit({uint8(0x09+port)}); Store(dest); }
	void Pin() { Port(0,0xBF); Port(0,0xFF); }
	void Label(const std::string& name) { labels[name]=data.size(); }
	void Jump(const std::string& name,bool call=false) { refs.push_back({data.size(),name,false}); Emit({uint8(call ? 0x14 : 0x04),0}); }
	void Branch(uint8 opcode,const std::string& name) { refs.push_back({data.size(),name,true}); Emit({opcode,0}); }
	void Halt() { Label("halt"); Jump("halt"); }
	void Delay(uint8 outer=255,uint8 inner=255) {
		const uint16 start=uint16(0x100+data.size());
		if((start&0xFF)>248) std::abort();
		Emit({0xBE,outer,0xBF,inner,0xEF,uint8(start+4),0xEE,uint8(start+2)});
	}
	Bytes Finish(uint16 base=0x100) {
		for(const auto& r:refs) {
			const uint16 dest=uint16(base+labels.at(r.name));
			if(r.conditional) { if(((base+r.pos+1)^dest)&0x700) std::abort(); }
			else data[r.pos]=uint8((data[r.pos]&0x1F)|((dest>>8)&7)<<5);
			data[r.pos+1]=uint8(dest);
		}
		return data;
	}
	struct Ref { size_t pos; std::string name; bool conditional; };
	Bytes data;
	std::map<std::string,size_t> labels;
	std::vector<Ref> refs;
};

// Delegate to the real player, recording mechanical samples even when their
// deadline lies outside the short audio window rendered by a test.
struct SampleProbe final : IATSyncAudioSamplePlayer {
	explicit SampleProbe(IATSyncAudioSamplePlayer& p) : player(p) {}
	IATSyncAudioSource& AsSource() override { return player.AsSource(); }
	vdrefptr<IATAudioSampleHandle> RegisterSample(vdspan<const sint16> s,const ATAudioSoundSamplingRate& r,float v) override { return player.RegisterSample(s,r,v); }
	ATSoundId AddSound(IATAudioSoundGroup& g,uint32 d,ATAudioSampleId s,float v) override { samples.push_back(s); return player.AddSound(g,d,s,v); }
	ATSoundId AddLoopingSound(IATAudioSoundGroup& g,uint32 d,ATAudioSampleId s,float v) override { samples.push_back(s); return player.AddLoopingSound(g,d,s,v); }
	ATSoundId AddSound(IATAudioSoundGroup& g,uint32 d,IATAudioSampleSource *s,IVDRefCount *o,uint32 n,float v) override { return player.AddSound(g,d,s,o,n,v); }
	ATSoundId AddLoopingSound(IATAudioSoundGroup& g,uint32 d,IATAudioSampleSource *s,IVDRefCount *o,float v) override { return player.AddLoopingSound(g,d,s,o,v); }
	ATSoundId AddSound(IATAudioSoundGroup& g,uint32 d,IATAudioSampleHandle& s,const ATSoundParams& p) override { return player.AddSound(g,d,s,p); }
	vdrefptr<IATAudioSoundGroup> CreateGroup(const ATAudioGroupDesc& d) override { return player.CreateGroup(d); }
	void ForceStopSound(ATSoundId id) override { player.ForceStopSound(id); }
	void StopSound(ATSoundId id) override { player.StopSound(id); }
	void StopSound(ATSoundId id,uint64 t) override { player.StopSound(id,t); }
	vdrefptr<IATSyncAudioConvolutionPlayer> CreateConvolutionPlayer(ATAudioSampleId s) override { return player.CreateConvolutionPlayer(s); }
	vdrefptr<IATSyncAudioConvolutionPlayer> CreateConvolutionPlayer(const sint16 *s,uint32 n) override { return player.CreateConvolutionPlayer(s,n); }
	size_t Count(ATAudioSampleId s) const { return std::count(samples.begin(),samples.end(),s); }
	IATSyncAudioSamplePlayer& player;
	std::vector<ATAudioSampleId> samples;
};

struct Mixer final : IATAudioMixer {
	explicit Mixer(ATScheduler& sch) : actual(sch),probe(actual.player) {}
	void AddSyncAudioSource(IATSyncAudioSource *p) override { actual.AddSyncAudioSource(p); }
	void RemoveSyncAudioSource(IATSyncAudioSource *p) override { actual.RemoveSyncAudioSource(p); }
	void AddAsyncAudioSource(IATAudioAsyncSource& p) override { actual.AddAsyncAudioSource(p); }
	void RemoveAsyncAudioSource(IATAudioAsyncSource& p) override { actual.RemoveAsyncAudioSource(p); }
	IATSyncAudioSamplePlayer& GetSamplePlayer() override { return probe; }
	IATSyncAudioSamplePlayer& GetEdgeSamplePlayer() override { return actual.GetEdgeSamplePlayer(); }
	IATSyncAudioSamplePlayer& GetAsyncSamplePlayer() override { return actual.GetAsyncSamplePlayer(); }
	IATSyncAudioEdgePlayer& GetEdgePlayer() override { return actual.GetEdgePlayer(); }
	void AddInternalAudioTap(IATInternalAudioTap *p) override { actual.AddInternalAudioTap(p); }
	void RemoveInternalAudioTap(IATInternalAudioTap *p) override { actual.RemoveInternalAudioTap(p); }
	void BlockInternalAudio() override { actual.BlockInternalAudio(); }
	void UnblockInternalAudio() override { actual.UnblockInternalAudio(); }
	Printer1025Portable::Mixer actual;
	SampleProbe probe;
};

struct Machine {
	explicit Machine(bool command=false) : host(std::make_unique<SIOPortableFixture>()),scheduling(*host),mixer(*scheduling.GetMachineScheduler()) {
		Code c; c.Halt(); MakeROM(c.Finish()); SaveROM();
		ATFirmwareInfo info {}; info.mPath=files.File(L"1029.ROM"); info.mName=L"Portable 1029 test firmware"; info.mType=kATFirmwareType_1029;
		firmware.AddFirmware(info); firmware.SetDefaultFirmware(info.mType,ATGetFirmwareIdFromPath(info.mPath.c_str()));
		host->mMachine.mChips.mPOKEY.SetCommandLine(command);
		manager.Init();
		manager.RegisterService<IATDeviceSchedulingService>(&scheduling);
		manager.RegisterService<IATAudioMixer>(&mixer);
		manager.RegisterService<IATPrinterOutputManager>(&output);
		manager.AddInitCallback([this](IATDevice& d) {
			static_cast<IATDeviceScheduling *>(d.AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(scheduling.GetMachineScheduler(),scheduling.GetSlowScheduler());
			static_cast<IATDeviceFirmware *>(d.AsInterface(IATDeviceFirmware::kTypeID))->InitFirmware(&firmware);
			static_cast<IATDeviceSIO *>(d.AsInterface(IATDeviceSIO::kTypeID))->InitSIO(&host->mManager);
		});
		device=static_cast<ATDevice1029Full *>(manager.AddDevice(&g_ATDeviceDefPrinter1029Full,ATPropertySet()));
	}
	~Machine() { Stop(); }
	void Stop() { if(device && !closed) { manager.RemoveAllDevices(true); closed=true; } }
	void Run(uint32 n) { host->Tick(n); device->RunUntilSynced(); }
	uint64 Time() const { return scheduling.GetMachineScheduler()->GetTick64(); }
	void Until(uint64 t) { if(t>Time()) Run(uint32(t-Time())); }
	void RunStep(const std::vector<bool>& done,size_t expected) { for(uint32 i=0;i<1000 && done.size()<expected;++i) { host->Tick(1); if(done.size()<expected) device->StepUpdate(); } }
	void MakeROM(const Bytes& bytes) { rom.assign(4096,0); rom[0]=0x24; rom[1]=0; if(bytes.size()>0x700) std::abort(); std::copy(bytes.begin(),bytes.end(),rom.begin()+0x100); }
	void SaveROM() { files.Write(L"1029.ROM",rom); }
	void Program(Code c) { MakeROM(c.Finish()); SaveROM(); device->ReloadFirmware(); device->PeripheralColdReset(); }
	void Execute(Code c) { MakeROM(c.Finish()); SaveROM(); device->ReloadFirmware(); auto s=State(); s.m8048.mPC=0x100; device->SetExecState(s); }
	void Vector(uint16 addr,const Bytes& bytes) { if(addr+bytes.size()>rom.size()) std::abort(); std::copy(bytes.begin(),bytes.end(),rom.begin()+addr); SaveROM(); device->ReloadFirmware(); }
	ATCPUExecState State() { ATCPUExecState s {}; device->GetExecState(s); return s; }
	uint8 RAM(uint8 addr) { return device->ReadByte(0x1000+addr); }
	void Begin(uint8 v,uint32 rate=93) { host->mManager.PokeyBeginWriteSIO(v,false,rate); }
	void Command(bool v) { host->mMachine.mChips.mPOKEY.SetCommandLine(v); }
	std::vector<Column> Columns() {
		std::vector<Column> result; auto& out=output.GetGraphicalOutput(0); ATPrinterGraphicalOutput::CullInfo info {}; const vdrect32f rect(-100,-100,1000,1000);
		if(out.PreCull(info,rect)) { vdfastvector<ATPrinterGraphicalOutput::RenderColumn> columns; float y=0; while(out.ExtractNextLine(columns,y,info,rect)) for(const auto& c:columns) result.push_back({c.mX,y,c.mPins}); }
		return result;
	}
	AMDCPortable::RegistryScope registry;
	HostDevicePortable::Sandbox files;
	ATFirmwareManager firmware;
	std::unique_ptr<SIOPortableFixture> host;
	Scheduling scheduling;
	Mixer mixer;
	ATPrinterOutputManager output;
	ATDeviceManager manager;
	vdrefptr<ATDevice1029Full> device;
	Bytes rom;
	bool closed=false;
};

inline Code SampleT0(uint8 dest=0x30) {
	Code c; c.Emit({0x23,0}); c.Branch(0x26,"store"); c.Emit({0x23,1}); c.Label("store"); c.Store(dest); c.Halt(); return c;
}
inline Code Counter(bool software=false) {
	Code c; c.Port(0,0x7F); c.Emit({0x23,0,0x62,0xB8,0x30});
	if(software) {
		c.Label("high"); c.Branch(0x46,"high"); c.Label("low"); c.Branch(0x56,"low"); c.Emit({0x10}); c.Jump("high");
	} else { c.Emit({0x45}); c.Label("count"); c.Emit({0x42,0xA0}); c.Jump("count"); }
	return c;
}
inline void Transmit(Code& c,uint8 value) {
	for(unsigned i=0;i<10;++i) { const uint8 bit=i==0 ? 0 : i==9 ? 1 : (value>>(i-1))&1; c.Port(0,0xFE|bit); c.Nops(30); }
}
}
#endif
