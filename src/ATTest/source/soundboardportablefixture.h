// Production SoundBoard, CPU, mapped memory, IRQ controller and audio renderer.
#ifndef f_ATTEST_SOUNDBOARDPORTABLEFIXTURE_H
#define f_ATTEST_SOUNDBOARDPORTABLEFIXTURE_H
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <at/atcore/propertyset.h>
#include <at/atcpu/history.h>
#include <cpu.h>
#include <cpuhookmanager.h>
#include <irqcontroller.h>
#include <soundboard.h>
#include "covoxportablefixture.h"
#include "devicemanagerportablefixture.h"
extern const ATDeviceDefinition g_ATDeviceDefSoundBoard;
namespace SoundBoardPortable {
using Bytes=std::vector<uint8>;
inline ATPropertySet Settings(uint32 version=120,uint32 base=0xD2C0) { ATPropertySet p; p.SetUint32("version",version); p.SetUint32("base",base); return p; }
inline bool Near(float a,float b,float tolerance=0.000002f) { return std::fabs(a-b)<tolerance; }
struct IRQTarget {
	void AssertIRQ(int offset) { level=true; ++assertions; cpu->AssertIRQ(offset); }
	void NegateIRQ() { level=false; ++negations; cpu->NegateIRQ(); }
	ATCPUEmulator *cpu=nullptr; bool level=false; unsigned assertions=0,negations=0;
};
struct Frame { std::vector<float> left,right; bool guards=true; };
struct Machine final : ATCPUEmulatorCallbacks {
	explicit Machine(uint32 version=120,uint32 base=0xD2C0,bool attach=true) : core(version),address(base) {
		// Use a zero 32-bit origin; keep the production scheduler's 64-bit epoch.
		Run(uint32(0-host.mScheduler.GetTick()));
		hooks.Init(&cpu,&rom,&rom); cpu.Init(&host.mMemory,&hooks,this); cpu.SetCPUMode(kATCPUMode_65C816,1); cpu.SetCPUMode(kATCPUMode_6502,1); cpu.SetP(0x24); cpu.SetS(0xFD); cpu.SetPC(0x2000); cpu.GetUnusedCycle();
		target.cpu=&cpu; irq.Init(&target); manager.Init(); manager.RegisterService<ATIRQController>(&irq); manager.AddInitCallback([this](IATDevice& d) { Bind(d); });
		if (attach) device=static_cast<ATSoundBoardEmulator *>(manager.AddDevice(&g_ATDeviceDefSoundBoard,Settings(version,base))); else { vdrefptr<IATDevice> d; g_ATDeviceDefSoundBoard.mpFactoryFn(Settings(version,base),~d); device=static_cast<ATSoundBoardEmulator *>(d.get()); }
	}
	~Machine() { Stop(); device=nullptr; hooks.Shutdown(); }
	void Bind(IATDevice& d) {
		static_cast<IATDeviceScheduling *>(d.AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(&host.mScheduler,nullptr);
		static_cast<IATDeviceMemMap *>(d.AsInterface(IATDeviceMemMap::kTypeID))->InitMemMap(&host.mMemory);
		static_cast<IATDeviceAudioOutput *>(d.AsInterface(IATDeviceAudioOutput::kTypeID))->InitAudioOutput(&host.mAudio);
	}
	void Stop() { if (!stopped) { manager.RemoveAllDevices(true); stopped=true; } }
	void Restart() { manager.AddDevice(device); stopped=false; }
	void Run(uint64 cycles) { while(cycles) { const uint32 step=uint32(std::min({cycles,uint64(1000000),uint64(host.mScheduler.GetTicksToNextEvent())})); if (!step) std::abort(); ATSCHEDULER_ADVANCE_N(&host.mScheduler,step); host.mScheduler.UpdateTick64(); cycles-=step; } }
	void CPUCycles(unsigned count) { while(count--) { cpu.GetUnusedCycle(); if (cpu.Advance()) std::abort(); Run(1); } }
	uint64 Time() { return host.mScheduler.GetTick64(); }
	void Write(uint8 r,uint8 v) { host.mMemory.WriteByte(address+r,v); }
	uint8 Read(uint8 r) { return host.mMemory.ReadByte(address+r); }
	uint8 Debug(uint8 r) { return host.mMemory.DebugReadByte(address+r); }
	void Mem(uint32 a,uint8 v) { host.mMemory.WriteByte(a,v); }
	uint8 Mem(uint32 a) { return host.mMemory.ReadByte(a); }
	void Version(uint32 v,uint32 base=0xD2C0) { device->SetSettings(Settings(v,base)); core=v; address=base; }
	void Select(uint8 ch) { Write(0x14,ch); }
	void Word(uint8 r,uint16 v) { Write(r,uint8(v)); Write(r+1,uint8(v>>8)); }
	void LoadAddress(uint32 a) { Write(0x10,uint8(a)); Write(0x11,uint8(a>>8)); Write(0x12,uint8(a>>16)); }
	void Load(uint32 a,const Bytes& bytes) { LoadAddress(a); for (uint8 c:bytes) Write(0x13,c); }
	Bytes Dump(uint32 a,unsigned count) { LoadAddress(a); Bytes b; while(count--) b.push_back(Read(0x13)); return b; }
	void Voice(uint8 channel,uint32 start=0,uint16 length=3,uint16 repeat=0,uint16 frequency=0x8000,uint8 volume=255,uint8 pan=0,uint8 control=1) { Select(channel); Write(0,uint8(start)); Write(1,uint8(start>>8)); Write(2,uint8(start>>16)); Word(3,length); Word(5,repeat); Word(7,frequency); Write(9,volume); Write(10,pan); Write(15,control); }
	void Count(uint8 n) { Write(0x16,uint8(n-1)); }
	uint32 Multiply(uint8 mode,uint16 a,uint16 b) { Write(0x15,mode); Word(0x16,a); Word(0x18,b); uint32 result=0; for (unsigned i=0;i<4;++i) result|=uint32(Read(uint8(0x1A+i)))<<(8*i); return result; }
	Frame Render(uint32 count=8,uint32 start=0,float scale=1) {
		std::array<float,kATAudioMixCount> levels {}; levels.fill(1); levels[kATAudioMix_Other]=scale;
		ATSyncAudioMixInfo m {}; m.mStartTime=start; m.mCount=count; m.mNumCycles=count*28; m.mpMixLevels=levels.data(); device->WriteAudio(m);
		for (const auto& p:host.mAudio.mPending) host.mAudio.mSubmissions.push_back({{p->mEdges.begin(),p->mEdges.end()},p->mLeftVolume,p->mRightVolume,p->mpDebugLabel ? p->mpDebugLabel : ""}); host.mAudio.mPending.clear();
		const unsigned n=count+ATSyncAudioEdgePlayer::kTailLength; std::vector<float> l(n+2,0),r(n+2,0); l.front()=l.back()=r.front()=r.back()=12345;
		host.mAudio.mPlayer.RenderEdges(l.data()+1,r.data()+1,count,start);
		Frame f; f.guards=l.front()==12345 && l.back()==12345 && r.front()==12345 && r.back()==12345; f.left.assign(l.begin()+1,l.end()-1); f.right.assign(r.begin()+1,r.end()-1); return f;
	}
	uint32 CPUGetCycle() override { return host.mScheduler.GetTick(); }
	uint32 CPUGetUnhaltedCycle() override { return CPUGetCycle(); }
	uint32 CPUGetUnhaltedAndRDYCycle() override { return CPUGetCycle(); }
	void CPUGetHistoryTimes(ATCPUHistoryEntry *he) const override { he->mCycle=he->mUnhaltedCycle=host.mScheduler.GetTick(); }
	struct ROMMapping { bool IsKernelROMEnabled() const { return false; } bool IsROMOverlayActive() const { return false; } } rom;
	// The CPU and memory maps exceed the Windows test thread's stack budget.
	struct Storage { CovoxPortableHost host; ATCPUHookManager hooks; ATCPUEmulator cpu; };
	DeviceManagerPortable::Registry registry; std::unique_ptr<Storage> storage=std::make_unique<Storage>();
	CovoxPortableHost& host=storage->host; ATCPUHookManager& hooks=storage->hooks; ATCPUEmulator& cpu=storage->cpu;
	IRQTarget target; ATIRQController irq; ATDeviceManager manager;
	vdrefptr<ATSoundBoardEmulator> device; uint32 core,address; bool stopped=false;
};
inline const CovoxAudioHost::Submission *Left(const Machine& f) { for (const auto& s:f.host.mAudio.mSubmissions) if (s.mLeft!=0 && s.mRight==0) return &s; return nullptr; }
inline bool Edge(const ATSyncAudioEdge& e,uint32 t,float value) { return e.mTime==t && Near(e.mDeltaValue,value,0.5f); }
}
#endif
