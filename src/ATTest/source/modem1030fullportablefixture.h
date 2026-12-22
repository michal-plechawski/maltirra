// Production 835/1030 board, 8048, SIO/POKEY, serial modem, clocks and PCM player.
#ifndef f_ATTEST_MODEM1030FULLPORTABLEFIXTURE_H
#define f_ATTEST_MODEM1030FULLPORTABLEFIXTURE_H
#include <map>
#include <1030full.h>
#include <firmwaremanager.h>
#include <at/atcpu/execstate.h>
#include <at/atcpu/history.h>
#include "siomanagerportablefixture.h"
#include "devicemanagerportablefixture.h"
#include "hostdeviceportablefixture.h"
#include "modemportablefixture.h"
extern const ATDeviceDefinition g_ATDeviceDef835Full;
extern const ATDeviceDefinition g_ATDeviceDef1030Full;
namespace Modem1030FullPortable {
using Bytes=std::vector<uint8>;
struct Code {
	void Emit(std::initializer_list<uint8> bytes) { data.insert(data.end(),bytes); }
	void A(uint8 value) { Emit({0x23,value}); }
	void Port(unsigned index,uint8 value) { A(value); Emit({uint8(index ? 0x3A : 0x39)}); }
	void Label(const std::string& name) { labels[name]=data.size(); }
	void Jump(uint8 opcode,const std::string& name) { Emit({opcode,0}); references.push_back({data.size()-2,name,opcode==4}); }
	void Halt() { Label("halt"); Jump(4,"halt"); }
	void Align() { while (data.size()&255) Emit({0}); }
	void Delay(unsigned cycles) {
		while (cycles>=4) {
			const unsigned low=unsigned(data.size())&255, padding=low>250 ? 256-low : 0;
			if (cycles<4+padding) break;
			for (unsigned n=0;n<padding;++n) Emit({0}); cycles-=padding;
			const unsigned count=std::min(255U,(cycles-2)/2);
			Emit({0xBF,uint8(count)}); const auto loop="delay"+std::to_string(data.size()); Label(loop); Jump(0xEF,loop);
			cycles-=2+2*count;
		}
		while (cycles--) Emit({0});
	}
	Bytes Finish() {
		for (const auto& reference:references) {
			const unsigned address=unsigned(labels.at(reference.name));
			if (reference.absolute) data[reference.offset]=uint8(4|((address>>8)&7)<<5);
			else if ((reference.offset+1)>>8 != address>>8) std::abort();
			data[reference.offset+1]=uint8(address);
		}
		return data;
	}
	struct Reference { size_t offset; std::string name; bool absolute; };
	Bytes data; std::map<std::string,size_t> labels; std::vector<Reference> references;
};
struct Scheduling final : IATDeviceSchedulingService {
	explicit Scheduling(SIOPortableFixture& machine) : host(machine) {}
	ATScheduler *GetMachineScheduler() const override { return &host.mMachine.mChips.mVideo.mScheduler; }
	ATScheduler *GetSlowScheduler() const override { return &host.mMachine.mSlowScheduler; }
	SIOPortableFixture& host;
};
struct Machine {
	explicit Machine(bool mode835=false,bool command=false,const ATPropertySet& settings={})
		: is835(mode835),host(std::make_unique<SIOPortableFixture>()),scheduling(*host),samples(*scheduling.GetMachineScheduler()),audio(samples),
		  internal(mode835 ? 1024 : 4096),external(8192) {
		Code idle; idle.Port(0,IdleP1()); idle.Port(1,IdleP2()); idle.Halt(); const auto bytes=idle.Finish(); std::copy(bytes.begin(),bytes.end(),internal.begin());
		for (unsigned i=0;i<external.size();++i) external[i]=uint8(i*13+(i>>8)*19+0x37);
		SaveROMs(); AddFirmware(L"ModemInternal.ROM",is835 ? kATFirmwareType_835 : kATFirmwareType_1030InternalROM);
		if (!is835) AddFirmware(L"ModemExternal.ROM",kATFirmwareType_1030ExternalROM);
		host->mManager.SetReadyState(true); host->mMachine.mChips.mPOKEY.SetCommandLine(command);
		dispatcher.SetWakeCallback([this] { wake.signal(); }); manager.Init();
		manager.RegisterService<IATDeviceSchedulingService>(&scheduling); manager.RegisterService<IATAudioMixer>(&audio);
		manager.RegisterService<IATDeviceIndicatorManager>(&indicators); manager.RegisterService<IATAsyncDispatcher>(&dispatcher);
		manager.AddInitCallback([this](IATDevice& device) { Bind(device); });
		device=static_cast<ATDevice1030Full *>(manager.AddDevice(is835 ? &g_ATDeviceDef835Full : &g_ATDeviceDef1030Full,settings));
		Run(1000);
	}
	~Machine() { Stop(); }
	void Bind(IATDevice& device) {
		static_cast<IATDeviceScheduling *>(device.AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(scheduling.GetMachineScheduler(),scheduling.GetSlowScheduler());
		static_cast<IATDeviceFirmware *>(device.AsInterface(IATDeviceFirmware::kTypeID))->InitFirmware(&firmware);
		static_cast<IATDeviceSIO *>(device.AsInterface(IATDeviceSIO::kTypeID))->InitSIO(&host->mManager);
	}
	void Stop() { if (!stopped) { manager.RemoveAllDevices(true); stopped=true; dispatcher.RunCallbacks(); } }
	void Restart() { manager.AddDevice(device); stopped=false; device->PeripheralColdReset(); Run(1000); }
	void AddFirmware(const wchar_t *path,ATFirmwareType type) {
		ATFirmwareInfo info {}; info.mPath=files.File(path); info.mName=L"Portable modem MCU test ROM"; info.mType=type;
		firmware.AddFirmware(info); firmware.SetDefaultFirmware(type,ATGetFirmwareIdFromPath(info.mPath.c_str()));
	}
	void SaveROMs() { files.Write(L"ModemInternal.ROM",internal); files.Write(L"ModemExternal.ROM",external); }
	bool Reload() { SaveROMs(); return device->ReloadFirmware(); }
	void Install(Code code) { const auto bytes=code.Finish(); if (bytes.size()>(is835 ? 1024U : 2048U)) std::abort(); internal.assign(internal.size(),0); std::copy(bytes.begin(),bytes.end(),internal.begin()); Reload(); }
	void Program(Code code) { Install(code); device->PeripheralColdReset(); }
	void Execute(Code code) { Install(code); auto state=State(); state.m8048.mPC=0; state.m8048.mbDBF=false; device->SetExecState(state); }
	ATCPUExecState State() { ATCPUExecState state {}; device->GetExecState(state); return state; }
	uint8 RAM(uint8 address) { return device->DebugReadByte(0x1000+address); }
	void Ports(uint8 p1,uint8 p2) { auto state=State(); state.m8048.mP1=p1; state.m8048.mP2=p2; device->SetExecState(state); }
	uint8 IdleP1() const { return is835 ? 0xFF : 0x7E; }
	uint8 IdleP2() const { return is835 ? 0xF3 : 0xFF; }
	void Hook(bool off) { Ports(uint8(IdleP1()|(off && !is835 ? 0x80 : 0)),uint8(IdleP2()|(off && is835 ? 8 : 0))); }
	void Run(uint32 cycles) { host->Tick(cycles); if (device && !stopped) device->StepUpdate(); dispatcher.RunCallbacks(); }
	uint64 Time() const { return scheduling.GetMachineScheduler()->GetTick64(); }
	void Until(uint64 target) { if (target>Time()) Run(uint32(target-Time())); }
	bool T(unsigned pin) {
		Code code; code.A(0); code.Jump(pin ? 0x46 : 0x26,"store"); code.A(1); code.Label("store"); code.Emit({0xAA}); code.Halt(); Execute(code); Run(100); return (State().m8048.mReg[0][2]&1)!=0;
	}
	uint8 PinPort(unsigned port) { Code code; code.Emit({uint8(port ? 0x0A : 0x09),0xAA}); code.Halt(); Execute(code); Run(100); return State().m8048.mReg[0][2]; }
	void WatchPort() { Code code; code.Label("read"); code.Emit({0x09,0xAA}); code.Jump(4,"read"); Execute(code); Run(100); }
	void Begin(uint8 byte,uint32 rate=5966) { host->mManager.PokeyBeginWriteSIO(byte,false,rate); }
	void Command(bool value) { host->mMachine.mChips.mPOKEY.SetCommandLine(value); }
	void ReceiveClock() {
		auto& pokey=host->mMachine.mChips.mPOKEY; pokey.WriteByte(8,0x28); pokey.WriteByte(4,0xA0); pokey.WriteByte(6,0x0B); pokey.WriteByte(15,0x13); pokey.WriteByte(14,0x20); Run(114);
	}
	template<class Predicate> bool Wait(Predicate predicate,uint32 timeout=3000,uint32 quantum=10000) {
		const uint32 deadline=VDGetCurrentTick()+timeout;
		// Advance model time independently of the OS timer's sleep resolution.
		// Yield to the socket worker without delaying every 300-baud sample.
		for (;;) { dispatcher.RunCallbacks(); if (predicate()) return true; if ((sint32)(deadline-VDGetCurrentTick())<=0) return false; Run(quantum); std::this_thread::yield(); }
	}
	DeviceManagerPortable::Registry registry; HostDevicePortable::Sandbox files; ATFirmwareManager firmware; bool is835;
	std::unique_ptr<SIOPortableFixture> host; Scheduling scheduling; ModemSoundPortable::Mixer samples; ModemPortable::AudioHost audio;
	ModemPortable::Indicators indicators; VDSignal wake; ATAsyncDispatcher dispatcher; ATDeviceManager manager;
	vdrefptr<ATDevice1030Full> device; Bytes internal,external; bool stopped=false;
};
inline Code Transmit(bool is835,bool sio,uint8 byte,bool stop=true) {
	Code code; const unsigned port=sio && !is835 ? 0 : 1;
	const uint8 idle=uint8((port ? (is835 ? 0xFB : 0xFF) : 0x7E)&(sio ? 0xFF : 0xDF)), mask=sio ? (is835 ? 1 : 8) : 0x80;
	code.Port(port,idle); code.Delay(896);
	for (unsigned bit=0;bit<10;++bit) { const bool high=bit==0 ? false : bit==9 ? stop : ((byte>>(bit-1))&1)!=0;
		code.Port(port,uint8(high ? idle|mask : idle&~mask)); code.Delay(896-4);
	}
	code.Port(port,uint8(idle|mask)); code.Halt(); return code;
}
inline Code ReceiveModem(unsigned count=1) {
	Code code; code.Emit({0xBB,0});
	for (unsigned n=0;n<count;++n) {
		if (n) code.Align(); const auto prefix="rx"+std::to_string(n);
		code.Emit({0xBA,0}); code.Label(prefix); code.Jump(0x36,prefix); code.Delay(1342);
		for (unsigned bit=0;bit<8;++bit) { const auto label=prefix+"bit"+std::to_string(bit); code.Emit({0xFA}); code.Jump(0x26,label); code.Emit({0x43,uint8(1U<<bit)}); code.Label(label); code.Emit({0xAA}); code.Delay(890); }
		code.Emit({0xFA,0xB8,uint8(0x30+n),0xA0});
	}
	code.Emit({0xBB,0xA6}); code.Halt(); return code;
}
}
#endif
