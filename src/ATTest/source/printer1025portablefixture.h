// Native-file test ROMs exercise the complete 1025 through the real 8051 and output services.
#ifndef f_ATTEST_PRINTER1025PORTABLEFIXTURE_H
#define f_ATTEST_PRINTER1025PORTABLEFIXTURE_H
#include <map>
#include <1025full.h>
#include <printeroutput.h>
#include "amdcportablefixture.h"
#include "devicemanagerportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefPrinter1025Full;
namespace Printer1025Portable {
	using Bytes=std::vector<uint8>;
	inline bool Near(float a,float b,float tolerance=0.001f) { return std::fabs(a-b)<tolerance; }
	struct Code {
		void Emit(std::initializer_list<uint8> bytes) { data.insert(data.end(),bytes); }
		void Direct(uint8 addr,uint8 v) { Emit({0x75,addr,v}); }
		void ReadDirect(uint8 addr,uint8 dest) { Emit({0xE5,addr,0xF5,dest}); }
		void WriteXRAM(uint16 addr,uint8 v) { Emit({0x90,uint8(addr>>8),uint8(addr),0x74,v,0xF0}); }
		void ReadXRAM(uint16 addr,uint8 dest) { Emit({0x90,uint8(addr>>8),uint8(addr),0xE0,0xF5,dest}); }
		void Halt() { Emit({0x80,0xFE}); }
		void Delay(uint8 outer=20,uint8 inner=250) { Emit({0x7E,outer,0x7F,inner,0xDF,0xFE,0xDE,0xFA}); }
		void Label(const std::string& name) { labels[name]=data.size(); }
		void Jump(const std::string& name) { Emit({0x02,0,0}); refs.push_back({data.size()-2,name,false}); }
		void BranchBit(uint8 op,uint8 bit,const std::string& name) { Emit({op,bit,0}); refs.push_back({data.size()-1,name,true}); }
		Bytes Finish(uint16 base=0x100) {
			for(const auto& r:refs) { const auto dest=labels.at(r.name); if(r.relative) { const auto offset=ptrdiff_t(dest)-ptrdiff_t(r.pos)-1; if(offset<-128 || offset>127) std::abort(); data[r.pos]=uint8(offset); } else { data[r.pos]=uint8((base+dest)>>8); data[r.pos+1]=uint8(base+dest); } }
			return data;
		}
		struct Ref { size_t pos; std::string name; bool relative; };
		Bytes data; std::map<std::string,size_t> labels; std::vector<Ref> refs;
	};
	struct Mixer final : IATAudioMixer {
		explicit Mixer(ATScheduler& sch) : scheduler(sch),player(pool,sch) { ATAudioRegisterStockSamples(pool); player.Init(); player.SetRates(63920.8f,1,1.0/28); }
		~Mixer() { player.Shutdown(); }
		void AddSyncAudioSource(IATSyncAudioSource *p) override { if(source) std::abort(); source=p; ++adds; }
		void RemoveSyncAudioSource(IATSyncAudioSource *p) override { if(source!=p) std::abort(); source=nullptr; ++removes; }
		void AddAsyncAudioSource(IATAudioAsyncSource&) override { std::abort(); }
		void RemoveAsyncAudioSource(IATAudioAsyncSource&) override { std::abort(); }
		IATSyncAudioSamplePlayer& GetSamplePlayer() override { return player; }
		IATSyncAudioSamplePlayer& GetEdgeSamplePlayer() override { std::abort(); }
		IATSyncAudioSamplePlayer& GetAsyncSamplePlayer() override { std::abort(); }
		IATSyncAudioEdgePlayer& GetEdgePlayer() override { std::abort(); }
		void AddInternalAudioTap(IATInternalAudioTap *) override { std::abort(); }
		void RemoveInternalAudioTap(IATInternalAudioTap *) override { std::abort(); }
		void BlockInternalAudio() override { std::abort(); }
		void UnblockInternalAudio() override { std::abort(); }
		bool Audible(uint64 start) { std::array<float,256> out {}; std::array<float,kATAudioMixCount> levels; levels.fill(1); ATSyncAudioMixInfo m {}; m.mStartTime=start; m.mCount=out.size(); m.mNumCycles=28*out.size(); m.mMixingRate=63920.8f; m.mpLeft=out.data(); m.mpMixLevels=levels.data(); player.WriteAudio(m); return DriveBasePortable::Audible(out); }
		ATScheduler& scheduler; ATAudioSamplePool pool; ATAudioSamplePlayer player; IATSyncAudioSource *source=nullptr; uint32 adds=0,removes=0;
	};
	struct Scheduling final : IATDeviceSchedulingService {
		explicit Scheduling(SIOPortableFixture& f) : host(f) {}
		ATScheduler *GetMachineScheduler() const override { return &host.mMachine.mChips.mVideo.mScheduler; }
		ATScheduler *GetSlowScheduler() const override { return &host.mMachine.mSlowScheduler; }
		SIOPortableFixture& host;
	};
	struct Column { float x,y; uint32 pins; };
	struct Machine {
		explicit Machine(bool command=false) : host(std::make_unique<SIOPortableFixture>()),scheduling(*host),mixer(*scheduling.GetMachineScheduler()) {
			Code code; code.Halt(); MakeROM(code.data); SaveROM(); ATFirmwareInfo info {}; info.mPath=files.File(L"1025.ROM"); info.mName=L"Portable 1025 test firmware"; info.mType=kATFirmwareType_1025; firmware.AddFirmware(info); firmware.SetDefaultFirmware(info.mType,ATGetFirmwareIdFromPath(info.mPath.c_str()));
			host->mMachine.mChips.mPOKEY.SetCommandLine(command); manager.Init(); manager.RegisterService<IATDeviceSchedulingService>(&scheduling); manager.RegisterService<IATAudioMixer>(&mixer); manager.RegisterService<IATPrinterOutputManager>(&output);
			manager.AddInitCallback([this](IATDevice& d) { static_cast<IATDeviceScheduling *>(d.AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(scheduling.GetMachineScheduler(),scheduling.GetSlowScheduler()); static_cast<IATDeviceFirmware *>(d.AsInterface(IATDeviceFirmware::kTypeID))->InitFirmware(&firmware); static_cast<IATDeviceSIO *>(d.AsInterface(IATDeviceSIO::kTypeID))->InitSIO(&host->mManager); });
			device=static_cast<ATDevice1025Full *>(manager.AddDevice(&g_ATDeviceDefPrinter1025Full,ATPropertySet()));
		}
		~Machine() { Stop(); }
		void Stop() { if(device && !closed) { manager.RemoveAllDevices(true); closed=true; } }
		void Run(uint32 n) { host->Tick(n); device->RunUntilSynced(); }
		void RunStep(const std::vector<bool>& done,size_t expected) { for(uint32 i=0;i<1000 && done.size()<expected;++i) { host->Tick(1); if(done.size()<expected) device->StepUpdate(); } }
		void MakeROM(const Bytes& bytes) { rom.assign(4096,0); rom[0]=2; rom[1]=1; rom[2]=0; if(bytes.size()>0xF00) std::abort(); std::copy(bytes.begin(),bytes.end(),rom.begin()+0x100); }
		void SaveROM() { files.Write(L"1025.ROM",rom); }
		void Program(Code c) { MakeROM(c.Finish()); SaveROM(); device->ReloadFirmware(); device->PeripheralColdReset(); }
		void Execute(Code c) { MakeROM(c.Finish()); SaveROM(); device->ReloadFirmware(); auto s=State(); s.m8051.mPC=0x100; device->SetExecState(s); }
		void Vector(uint16 addr,const Bytes& bytes) { std::copy(bytes.begin(),bytes.end(),rom.begin()+addr); SaveROM(); device->ReloadFirmware(); }
		ATCPUExecState State() { ATCPUExecState s {}; device->GetExecState(s); return s; }
		uint8 RAM(uint8 addr) { return device->ReadByte(0x1000+addr); }
		void Receive(uint8 v,uint32 rate=93,bool truncated=false) { host->mManager.PokeyWriteSIO(v,false,rate,scheduling.GetMachineScheduler()->GetTick64(),false,truncated); }
		void Command(bool v) { host->mMachine.mChips.mPOKEY.SetCommandLine(v); }
		std::vector<Column> Columns() { std::vector<Column> result; auto& out=output.GetGraphicalOutput(0); ATPrinterGraphicalOutput::CullInfo info {}; const vdrect32f rect(-100,-100,1000,1000); if(out.PreCull(info,rect)) { vdfastvector<ATPrinterGraphicalOutput::RenderColumn> columns; float y=0; while(out.ExtractNextLine(columns,y,info,rect)) for(const auto& c:columns) result.push_back({c.mX,y,c.mPins}); } return result; }
		AMDCPortable::RegistryScope registry; HostDevicePortable::Sandbox files; ATFirmwareManager firmware; std::unique_ptr<SIOPortableFixture> host; Scheduling scheduling; Mixer mixer; ATPrinterOutputManager output; ATDeviceManager manager; vdrefptr<ATDevice1025Full> device; Bytes rom; bool closed=false;
	};
	inline Code Receiver() { Code c; c.Direct(0x98,0x50); c.Label("poll"); c.BranchBit(0x30,0x98,"poll"); c.ReadDirect(0x99,0x30); c.Emit({0xC2,0x98,0x05,0x31}); c.Jump("poll"); return c; }
}
#endif
