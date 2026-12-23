// Complete SX212 with production CPU memory, CIO/SIO, POKEY, PIA and TCP modem.
#ifndef f_ATTEST_SX212PORTABLEFIXTURE_H
#define f_ATTEST_SX212PORTABLEFIXTURE_H
#include <array>
#include <at/atcore/cio.h>
#include <at/atcore/devicecio.h>
#include <hleciohook.h>
#include "siomanagerportablefixture.h"
#include "devicemanagerportablefixture.h"
#include "modemportablefixture.h"
extern const ATDeviceDefinition g_ATDeviceDefSX212;
namespace SX212Portable {
using Bytes=std::vector<uint8>;
inline ATPropertySet Settings(uint16 port=0,uint32 level=0) {
	ATPropertySet settings; settings.SetUint32("port",port); settings.SetUint32("emulevel",level);
	settings.SetBool("telnet",false); settings.SetBool("ipv6",false); settings.SetString("netmode",L"none"); return settings;
}
struct Machine {
	explicit Machine(const ATPropertySet& settings=Settings(),bool attach=true)
		: host(std::make_unique<SIOPortableFixture>()),samples(Fast()),audio(samples),hook(nullptr,ATDestroyHLECIOHook) {
		for (unsigned i=0;i<36;++i) Mem(uint16(ATKernelSymbols::HATABS+i),0);
		for (unsigned i=0;i<8;++i) Mem(uint16(ATKernelSymbols::ICHID+(i<<4)),0xFF);
		Mem(ATKernelSymbols::HATABS,'E'); Word(ATKernelSymbols::HATABS+1,0xE400);
		ATHLECIOConnections connections; connections.mpGetVirtualScreenHandler=[] { return nullptr; }; connections.mpIsCassetteSIOPatchEnabled=[] { return false; };
		hook.reset(ATCreateHLECIOHook(&host->mCPU,std::move(connections),&host->mMachine.mMemory)); hook->ReinitHooks(0xD5);
		dispatcher.SetWakeCallback([this] { wake.signal(); }); manager.Init(); manager.RegisterService<IATAsyncDispatcher>(&dispatcher);
		manager.AddInitCallback([this](IATDevice& d) { Bind(d); }); host->mManager.AddRawDevice(&probe);
		if (attach) device=manager.AddDevice(&g_ATDeviceDefSX212,settings); else g_ATDeviceDefSX212.mpFactoryFn(settings,~device);
	}
	~Machine() { Stop(); host->mManager.RemoveRawDevice(&probe); }
	void Bind(IATDevice& d) {
		static_cast<IATDeviceScheduling *>(d.AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(&Fast(),&host->mMachine.mSlowScheduler);
		static_cast<IATDeviceIndicators *>(d.AsInterface(IATDeviceIndicators::kTypeID))->InitIndicators(&indicators);
		static_cast<IATDeviceAudioOutput *>(d.AsInterface(IATDeviceAudioOutput::kTypeID))->InitAudioOutput(&audio);
		static_cast<IATDeviceCIO *>(d.AsInterface(IATDeviceCIO::kTypeID))->InitCIO(hook->AsDeviceCIOManager());
		static_cast<IATDeviceSIO *>(d.AsInterface(IATDeviceSIO::kTypeID))->InitSIO(&host->mManager);
	}
	void Stop() { if (!stopped) { manager.RemoveAllDevices(true); stopped=true; dispatcher.RunCallbacks(); } }
	void Restart() { manager.AddDevice(device); stopped=false; }
	ATScheduler& Fast() { return host->mMachine.mChips.mVideo.mScheduler; }
	IATDeviceCIO& CIO() { return *static_cast<IATDeviceCIO *>(device->AsInterface(IATDeviceCIO::kTypeID)); }
	void Mem(uint16 a,uint8 v) { host->Mem(a,v); }
	uint8 Mem(uint16 a) { return host->Mem(a); }
	void Word(uint16 a,uint16 v) { Mem(a,uint8(v)); Mem(uint16(a+1),uint8(v>>8)); }
	void Run(uint32 cycles) { host->Tick(cycles); dispatcher.RunCallbacks(); }
	uint64 Time() { return Fast().GetTick64(); }
	sint32 Open(uint8 perms=0x1C,uint8 unit=1) { return CIO().OnCIOOpen(1,unit,perms,0,(const uint8 *)"R:"); }
	sint32 XIO(uint8 command,uint8 a=0,uint8 b=0) { uint8 aux[6]={a,b,0,0,0,0}; return CIO().OnCIOSpecial(1,1,command,0,0,aux); }
	bool Concurrent(uint8 translation=0x20,uint8 speed=10) { return Open()==1 && XIO(36,speed)==1 && XIO(38,translation,'?')==1 && XIO(40)==1; }
	std::pair<sint32,uint32> Put(const Bytes& data) { uint32 actual=0; const auto status=CIO().OnCIOPutBytes(1,1,data.data(),uint32(data.size()),actual); return {status,actual}; }
	std::pair<sint32,Bytes> Get(uint32 count=1) { Bytes bytes(count); uint32 actual=0; const auto status=CIO().OnCIOGetBytes(1,1,bytes.data(),count,actual); bytes.resize(actual); return {status,bytes}; }
	std::array<uint8,4> Status() { std::array<uint8,4> status {}; CIO().OnCIOGetStatus(1,1,status.data()); return status; }
	void Motor(bool asserted) { host->mMachine.Motor(asserted); }
	void Raw(uint8 value,uint32 cyclesPerBit=1491,bool command=false) { host->mManager.PokeyWriteSIO(value,command,cyclesPerBit,Time(),false,false); }
	void RawText(const std::string& text,uint32 cyclesPerBit=1491) { for (uint8 c:text) { Raw(c,cyclesPerBit); Run(cyclesPerBit*10); } }
	void ReceiveClock(uint32 cyclesPerBit=1491) { auto& p=host->mMachine.mChips.mPOKEY; const auto divisor=cyclesPerBit/2-7; p.WriteByte(8,0x28); p.WriteByte(4,uint8(divisor)); p.WriteByte(6,uint8(divisor>>8)); p.WriteByte(15,0x13); p.WriteByte(14,0); p.ReadByte(13); p.WriteByte(14,0x20); Run(114); }
	Bytes Collect(uint32 cycles) { auto data=host->Collect(cycles); dispatcher.RunCallbacks(); return data; }
	// Query the real wired-AND line using PIA's rising-edge latch and a second owner.
	bool LineHigh(bool proceed) { auto& p=host->mMachine.mChips.mPIA; const uint8 control=proceed ? 2 : 3,port=proceed ? 0 : 1;
		p.WriteByte(control,0x3E); if (proceed) host->mManager.SetSIOProceed(&probe,true); else host->mManager.SetSIOInterrupt(&probe,true); p.ReadByte(port);
		if (proceed) host->mManager.SetSIOProceed(&probe,false); else host->mManager.SetSIOInterrupt(&probe,false); return (p.ReadByte(control)&0x80)!=0;
	}
	template<class Predicate> bool Wait(Predicate predicate,uint32 timeout=3000,uint32 quantum=10000) { const uint32 deadline=VDGetCurrentTick()+timeout;
		for (;;) { dispatcher.RunCallbacks(); if (predicate()) return true; if ((sint32)(deadline-VDGetCurrentTick())<=0) return false; Run(quantum); std::this_thread::yield(); }
	}
	int FindR() { host->mCPU.SetX(0x10); host->mHooks.OnHookHit(ATKernelSymbols::CIOV); for (int i=0;i<36;i+=3) if (Mem(uint16(ATKernelSymbols::HATABS+i))=='R') return i; return -1; }
	uint8 OpenHLE() { Mem(0x5000,'R'); Mem(0x5001,':'); Mem(0x5002,0x9B); Word(ATKernelSymbols::ICBALZ,0x5000); Mem(ATKernelSymbols::ICDNOZ,1); Mem(ATKernelSymbols::ICAX1Z,0x1C); Mem(ATKernelSymbols::ICAX2Z,0); host->mCPU.SetX(0x10); return host->mHooks.OnHookHit(0xD571); }
	DeviceManagerPortable::Registry registry; std::unique_ptr<SIOPortableFixture> host;
	ModemSoundPortable::Mixer samples; ModemPortable::AudioHost audio; ModemPortable::Indicators indicators; VDSignal wake;
	ATAsyncDispatcher dispatcher; std::unique_ptr<IATHLECIOHook,void(*)(IATHLECIOHook *)> hook; SIORawProbe probe;
	ATDeviceManager manager; vdrefptr<IATDevice> device; bool stopped=false;
};
}
#endif
