// Complete MPP-1000E on real CPU memory, PIA/GTIA, controller ports and modem.
#ifndef f_ATTEST_MPP1000EPORTABLEFIXTURE_H
#define f_ATTEST_MPP1000EPORTABLEFIXTURE_H
#include "siomanagerportablefixture.h"
#include "devicemanagerportablefixture.h"
#include "modemportablefixture.h"
extern const ATDeviceDefinition g_ATDeviceDefMPP1000E;
namespace MPP1000EPortable {
using Bytes=std::vector<uint8>;
inline ATPropertySet Settings(uint16 port=0) {
	ATPropertySet settings; settings.SetUint32("port",port); settings.SetBool("telnet",false);
	settings.SetBool("ipv6",false); settings.SetString("netmode",L"none"); return settings;
}
struct Scheduling final : IATDeviceSchedulingService {
	ATScheduler *GetMachineScheduler() const override { return fast; }
	ATScheduler *GetSlowScheduler() const override { return slow; }
	ATScheduler *fast=nullptr,*slow=nullptr;
};
struct Machine {
	explicit Machine(const ATPropertySet& settings=Settings(),bool attach=true,bool offHook=false,bool pal=false)
		: host(std::make_unique<SIOPortableFixture>()),samples(Fast()),audio(samples),output(offHook ? 0 : 0x40) {
		PAL(pal); scheduling.fast=&Fast(); scheduling.slow=&Slow();
		Mem(0xD302,0x38); Mem(0xD300,0x50); Mem(0xD302,0x3C); Mem(0xD300,output);
		dispatcher.SetWakeCallback([this] { wake.signal(); }); manager.Init();
		manager.RegisterService<IATDeviceSchedulingService>(&scheduling);
		manager.RegisterService<IATDevicePortManager>(&host->mMachine.mChips.mPorts);
		manager.RegisterService<IATDeviceIndicatorManager>(&indicators); manager.RegisterService<IATAudioMixer>(&audio);
		manager.RegisterService<IATAsyncDispatcher>(&dispatcher);
		if (attach) device=manager.AddDevice(&g_ATDeviceDefMPP1000E,settings);
		else g_ATDeviceDefMPP1000E.mpFactoryFn(settings,~device);
	}
	~Machine() { Stop(); }
	void Stop() { if (!stopped) { manager.RemoveAllDevices(true); stopped=true; dispatcher.RunCallbacks(); } }
	void Restart() { manager.AddDevice(device); stopped=false; }
	ATScheduler& Fast() { return host->mMachine.mChips.mVideo.mScheduler; }
	ATScheduler& Slow() { return host->mMachine.mSlowScheduler; }
	void PAL(bool enabled) { Fast().SetRate(enabled ? VDFraction(17734475,10) : VDFraction(17897725,10)); Slow().SetRate(enabled ? VDFraction(17734475,1140) : VDFraction(17897725,1140)); host->mMachine.mChips.mVideo.mAntic.SetPALMode(enabled); }
	void Mem(uint16 address,uint8 value) { host->Mem(address,value); }
	uint8 Mem(uint16 address) { return host->Mem(address); }
	uint64 Time() { return Fast().GetTick64(); }
	void Run(uint32 cycles) { host->Tick(cycles); dispatcher.RunCallbacks(); }
	void Hook(bool off) { output=uint8(off ? output&~0x40 : output|0x40); Mem(0xD300,output); }
	void TX(bool high) { output=uint8(high ? output&~0x10 : output|0x10); Mem(0xD300,output); }
	bool RX() { return !(Mem(0xD300)&0x20); }
	bool Carrier() { return (Mem(0xD300)&0x80)!=0; }
	bool Ring() { return host->mMachine.mChips.Trigger(1)==0; }
	template<class Predicate> bool Wait(Predicate predicate,uint32 timeout=3000,uint32 quantum=10000) {
		const uint32 deadline=VDGetCurrentTick()+timeout;
		for (;;) { dispatcher.RunCallbacks(); if (predicate()) return true; if ((sint32)(deadline-VDGetCurrentTick())<=0) return false; Run(quantum); std::this_thread::yield(); }
	}
	void Transmit(uint8 value,uint32 cyclesPerBit=5966,bool stop=true) {
		TX(true); Run(cyclesPerBit); TX(false); Run(cyclesPerBit);
		for (unsigned bit=0;bit<8;++bit) { TX((value&(1U<<bit))!=0); Run(cyclesPerBit); }
		TX(stop); Run(cyclesPerBit); TX(true);
	}
	Bytes Receive(unsigned count,uint32 cyclesPerBit=5966) {
		Bytes bytes;
		while (count--) {
			if (!Wait([&] { return !RX(); },3000,1)) return bytes;
			Run(cyclesPerBit+cyclesPerBit/2); uint8 value=0;
			for (unsigned bit=0;bit<8;++bit) { if (RX()) value|=uint8(1U<<bit); Run(cyclesPerBit); }
			validFrames &= RX(); bytes.push_back(value); Run(cyclesPerBit-cyclesPerBit/2);
		}
		return bytes;
	}
	DeviceManagerPortable::Registry registry; std::unique_ptr<SIOPortableFixture> host; Scheduling scheduling;
	ModemSoundPortable::Mixer samples; ModemPortable::AudioHost audio; ModemPortable::Indicators indicators;
	VDSignal wake; ATAsyncDispatcher dispatcher; ATDeviceManager manager; vdrefptr<IATDevice> device;
	uint8 output; bool stopped=false,validFrames=true;
};
}
#endif
