// Production Pocket Modem with the actual SIO/POKEY/PIA and both host clocks.
#ifndef f_ATTEST_POCKETMODEMPORTABLEFIXTURE_H
#define f_ATTEST_POCKETMODEMPORTABLEFIXTURE_H
#include "siomanagerportablefixture.h"
#include "devicemanagerportablefixture.h"
#include "modemportablefixture.h"
extern const ATDeviceDefinition g_ATDeviceDefPocketModem;
namespace PocketModemPortable {
using Bytes=std::vector<uint8>;
inline ATPropertySet Settings(uint16 port=0) {
	ATPropertySet settings; settings.SetUint32("port",port); settings.SetBool("telnet",false);
	settings.SetBool("ipv6",false); settings.SetString("netmode",L"none"); return settings;
}
struct Machine {
	explicit Machine(const ATPropertySet& settings=Settings(),bool attach=true)
		: host(std::make_unique<SIOPortableFixture>()) {
		dispatcher.SetWakeCallback([this] { wake.signal(); }); manager.Init();
		manager.RegisterService<IATAsyncDispatcher>(&dispatcher);
		manager.AddInitCallback([this](IATDevice& d) { Bind(d); });
		host->mManager.AddRawDevice(&probe);
		if (attach) device=manager.AddDevice(&g_ATDeviceDefPocketModem,settings);
		else g_ATDeviceDefPocketModem.mpFactoryFn(settings,~device);
	}
	~Machine() { Stop(); host->mManager.RemoveRawDevice(&probe); }
	void Bind(IATDevice& d,ATScheduler *slow=nullptr) {
		static_cast<IATDeviceScheduling *>(d.AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(&Fast(),slow ? slow : &Slow());
		static_cast<IATDeviceIndicators *>(d.AsInterface(IATDeviceIndicators::kTypeID))->InitIndicators(&indicators);
		static_cast<IATDeviceSIO *>(d.AsInterface(IATDeviceSIO::kTypeID))->InitSIO(&host->mManager);
	}
	ATScheduler& Fast() { return host->mMachine.mChips.mVideo.mScheduler; }
	ATScheduler& Slow() { return host->mMachine.mSlowScheduler; }
	ATPIAEmulator& PIA() { return host->mMachine.mChips.mPIA; }
	IATDeviceRawSIO& Raw() { return *static_cast<IATDeviceRawSIO *>(device->AsInterface(IATDeviceRawSIO::kTypeID)); }
	void Stop() { if (!stopped) { manager.RemoveAllDevices(true); stopped=true; dispatcher.RunCallbacks(); } }
	void Restart() { manager.AddDevice(device); stopped=false; }
	void Run(uint32 cycles) { host->Tick(cycles); dispatcher.RunCallbacks(); }
	uint64 Time() { return Fast().GetTick64(); }
	void Command(bool asserted) { host->mMachine.mChips.mPOKEY.SetCommandLine(asserted); }
	void Motor(bool asserted) { host->mMachine.Motor(asserted); }
	void Shift(uint8 word,unsigned count=4,uint32 delay=89604) {
		Motor(false);
		for (unsigned bit=0;bit<count;++bit) {
			Command(!(word&(1U<<bit))); Run(delay); Motor(true); Run(delay); Motor(false);
		}
		Command(false);
	}
	void Pulse(uint32 delay=178977) { Command(false); Run(delay); Command(true); }
	void Send(uint8 value,uint32 cyclesPerBit=5966,bool command=false) { host->mManager.PokeyWriteSIO(value,command,cyclesPerBit,Time(),false,false); }
	void ReceiveClock(uint32 cyclesPerBit=5966) {
		auto& p=host->mMachine.mChips.mPOKEY; const auto divisor=cyclesPerBit/2-7;
		p.WriteByte(8,0x28); p.WriteByte(4,uint8(divisor)); p.WriteByte(6,uint8(divisor>>8)); p.WriteByte(15,0x13);
		p.WriteByte(14,0); p.ReadByte(13); p.WriteByte(14,0x20); Run(114);
	}
	Bytes Collect(uint32 cycles) { auto bytes=host->Collect(cycles); dispatcher.RunCallbacks(); return bytes; }
	// Probe the real wired-AND line through PIA's rising-edge latch. Our second
	// SIO owner briefly pulls low, then releases; a held-low device prevents a rise.
	bool LineHigh(bool proceed) {
		const uint8 control=proceed ? 2 : 3,port=proceed ? 0 : 1;
		PIA().WriteByte(control,0x3E);
		if (proceed) host->mManager.SetSIOProceed(&probe,true); else host->mManager.SetSIOInterrupt(&probe,true);
		PIA().ReadByte(port);
		if (proceed) host->mManager.SetSIOProceed(&probe,false); else host->mManager.SetSIOInterrupt(&probe,false);
		return (PIA().ReadByte(control)&0x80)!=0;
	}
	bool Carrier() { return LineHigh(true); }
	template<class Predicate> bool Wait(Predicate predicate,uint32 timeout=3000,uint32 quantum=10000) {
		const uint32 deadline=VDGetCurrentTick()+timeout;
		for (;;) { dispatcher.RunCallbacks(); if (predicate()) return true; if ((sint32)(deadline-VDGetCurrentTick())<=0) return false; Run(quantum); std::this_thread::yield(); }
	}
	DeviceManagerPortable::Registry registry; std::unique_ptr<SIOPortableFixture> host;
	ModemPortable::Indicators indicators; VDSignal wake; ATAsyncDispatcher dispatcher;
	SIORawProbe probe; ATDeviceManager manager; vdrefptr<IATDevice> device; bool stopped=false;
};
struct Counter final : IATSchedulerCallback {
	void OnScheduledEvent(uint32) override { ++calls; }
	unsigned calls=0;
};
}
#endif
