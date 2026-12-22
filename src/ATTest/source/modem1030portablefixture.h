// Complete 835/1030/XM301 with real CIO, SIO, CPU/POKEY/PIA, modem and audio.
#ifndef f_ATTEST_MODEM1030PORTABLEFIXTURE_H
#define f_ATTEST_MODEM1030PORTABLEFIXTURE_H
#include <array>
#include <hleciohook.h>
#include <firmwaremanager.h>
#include "siomanagerportablefixture.h"
#include "devicemanagerportablefixture.h"
#include "hostdeviceportablefixture.h"
#include "modemportablefixture.h"
extern const ATDeviceDefinition g_ATDeviceDef835Modem;
extern const ATDeviceDefinition g_ATDeviceDef1030Modem;
extern const ATDeviceDefinition g_ATDeviceDefXM301Modem;
namespace Modem1030Portable {
using Bytes=std::vector<uint8>;
inline const ATDeviceDefinition *Definition(unsigned type) {
	const ATDeviceDefinition *definitions[]={&g_ATDeviceDef835Modem,&g_ATDeviceDef1030Modem,&g_ATDeviceDefXM301Modem};
	return definitions[type];
}
inline ATPropertySet Settings(uint16 port=0,uint32 level=0) {
	ATPropertySet settings; settings.SetUint32("port",port); settings.SetUint32("emulevel",level);
	settings.SetBool("telnet",false); settings.SetBool("ipv6",false); settings.SetString("netmode",L"none"); return settings;
}
struct Machine {
	explicit Machine(unsigned type=1,const ATPropertySet& settings=Settings(),bool attach=true)
		: host(std::make_unique<SIOPortableFixture>()),samples(host->mMachine.mChips.mVideo.mScheduler),audio(samples),
		  hook(nullptr,ATDestroyHLECIOHook),rom(0x2880) {
		for (unsigned i=0;i<rom.size();++i) rom[i]=uint8(i*13+(i>>8)*19+0x37);
		SaveROM(); ATFirmwareInfo info {}; info.mPath=files.File(L"Modem.ROM"); info.mName=L"Portable ModemLink test image"; info.mType=kATFirmwareType_1030Firmware;
		firmware.AddFirmware(info); firmware.SetDefaultFirmware(info.mType,ATGetFirmwareIdFromPath(info.mPath.c_str()));
		for (unsigned i=0;i<36;++i) Mem(uint16(ATKernelSymbols::HATABS+i),0);
		for (unsigned i=0;i<8;++i) Mem(uint16(ATKernelSymbols::ICHID+(i<<4)),0xFF);
		Mem(ATKernelSymbols::HATABS,'E'); Word(ATKernelSymbols::HATABS+1,0xE400);
		ATHLECIOConnections connections;
		connections.mpGetVirtualScreenHandler=[] { return nullptr; };
		connections.mpIsCassetteSIOPatchEnabled=[] { return false; };
		hook.reset(ATCreateHLECIOHook(&host->mCPU,std::move(connections),&host->mMachine.mMemory)); hook->ReinitHooks(0xD5);
		dispatcher.SetWakeCallback([this] { wake.signal(); }); manager.Init(); manager.RegisterService<IATAsyncDispatcher>(&dispatcher);
		manager.AddInitCallback([this](IATDevice& d) { Bind(d); });
		if (attach) device=manager.AddDevice(Definition(type),settings);
		else Definition(type)->mpFactoryFn(settings,~device);
	}
	~Machine() { Stop(); }
	void Bind(IATDevice& d) {
		static_cast<IATDeviceScheduling *>(d.AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(&host->mMachine.mChips.mVideo.mScheduler,&host->mMachine.mSlowScheduler);
		static_cast<IATDeviceFirmware *>(d.AsInterface(IATDeviceFirmware::kTypeID))->InitFirmware(&firmware);
		static_cast<IATDeviceIndicators *>(d.AsInterface(IATDeviceIndicators::kTypeID))->InitIndicators(&indicators);
		static_cast<IATDeviceAudioOutput *>(d.AsInterface(IATDeviceAudioOutput::kTypeID))->InitAudioOutput(&audio);
		static_cast<IATDeviceCIO *>(d.AsInterface(IATDeviceCIO::kTypeID))->InitCIO(hook->AsDeviceCIOManager());
		static_cast<IATDeviceSIO *>(d.AsInterface(IATDeviceSIO::kTypeID))->InitSIO(&host->mManager);
	}
	void Stop() { if (!stopped) { manager.RemoveAllDevices(true); stopped=true; dispatcher.RunCallbacks(); } }
	void Restart() { manager.AddDevice(device); stopped=false; }
	IATDeviceCIO& CIO() { return *static_cast<IATDeviceCIO *>(device->AsInterface(IATDeviceCIO::kTypeID)); }
	IATDeviceFirmware& Firmware() { return *static_cast<IATDeviceFirmware *>(device->AsInterface(IATDeviceFirmware::kTypeID)); }
	void SaveROM() { files.Write(L"Modem.ROM",rom); }
	bool Reload() { SaveROM(); return Firmware().ReloadFirmware(); }
	void Mem(uint16 a,uint8 v) { host->Mem(a,v); }
	uint8 Mem(uint16 a) { return host->Mem(a); }
	void Word(uint16 a,uint16 v) { Mem(a,uint8(v)); Mem(uint16(a+1),uint8(v>>8)); }
	sint32 Open(uint8 unit=1) { return CIO().OnCIOOpen(1,unit,12,0,(const uint8 *)"T:"); }
	std::pair<sint32,uint32> Put(const Bytes& data) { uint32 actual=0; const auto status=CIO().OnCIOPutBytes(1,1,data.data(),uint32(data.size()),actual); return {status,actual}; }
	std::pair<sint32,Bytes> Get(uint32 count=1) { Bytes bytes(count); uint32 actual=0; const auto status=CIO().OnCIOGetBytes(1,1,bytes.data(),count,actual); bytes.resize(actual); return {status,bytes}; }
	std::array<uint8,4> Status() { std::array<uint8,4> status {}; CIO().OnCIOGetStatus(1,1,status.data()); return status; }
	bool Cmd(uint8 command,const Bytes& params={}) { Mem(7,1); Bytes data {0x1B,command}; data.insert(data.end(),params.begin(),params.end()); if (command!='E') data.insert(data.end(),{0x1B,'E'}); const auto result=Put(data); return result.first==1 && result.second==data.size(); }
	bool Accel(uint8 command,uint32 length,uint8 dev=0x58,uint16 sector=0) { host->mManager.SetOtherSIOAccelEnabled(true); host->mManager.SetDiskSIOAccelEnabled(true); auto request=host->Request(dev,0x40,uint16(length)); request.mCommand=command; request.mAUX[0]=uint8(sector); request.mAUX[1]=uint8(sector>>8); return host->mManager.TryAccelRequest(request,false); }
	Bytes Transfer(uint32 length) { Bytes bytes(length); for (uint32 i=0;i<length;++i) bytes[i]=Mem(uint16(0x4000+i)); return bytes; }
	void Raw(uint8 byte,bool command=true,uint32 rate=5966) { host->mManager.PokeyWriteSIO(byte,command,rate,Time(),false,false); }
	void Loopback() { Raw('Y'); Raw('W'); }
	void Run(uint32 cycles) { host->Tick(cycles); dispatcher.RunCallbacks(); }
	uint64 Time() const { return host->mMachine.mChips.mVideo.mScheduler.GetTick64(); }
	template<class Predicate> bool Wait(Predicate predicate,uint32 timeout=3000,uint32 quantum=10000) {
		const uint32 deadline=VDGetCurrentTick()+timeout;
		for (;;) { dispatcher.RunCallbacks(); if (predicate()) return true; if ((sint32)(deadline-VDGetCurrentTick())<=0) return false; Run(quantum); std::this_thread::yield(); }
	}
	void ReceiveClock() { auto& p=host->mMachine.mChips.mPOKEY; p.WriteByte(8,0x28); p.WriteByte(4,0xA0); p.WriteByte(6,0x0B); p.WriteByte(15,0x13); p.WriteByte(14,0x20); Run(114); }
	void ClearProceed() { auto& p=host->mMachine.mChips.mPIA; p.WriteByte(2,0x3C); p.ReadByte(0); }
	bool Proceed() { return (host->mMachine.mChips.mPIA.ReadByte(2)&0x80)!=0; }
	void ClearInterrupt() { auto& p=host->mMachine.mChips.mPIA; p.WriteByte(3,0x3C); p.ReadByte(1); }
	bool Interrupt() { return (host->mMachine.mChips.mPIA.ReadByte(3)&0x80)!=0; }
	int FindT() { host->mCPU.SetX(0x10); host->mHooks.OnHookHit(ATKernelSymbols::CIOV); for (int i=0;i<36;i+=3) if (Mem(uint16(ATKernelSymbols::HATABS+i))=='T') return i; return -1; }
	uint8 OpenHLE() { Mem(0x5000,'T'); Mem(0x5001,':'); Mem(0x5002,0x9B); Word(ATKernelSymbols::ICBALZ,0x5000); Mem(ATKernelSymbols::ICDNOZ,1); Mem(ATKernelSymbols::ICAX1Z,12); Mem(ATKernelSymbols::ICAX2Z,0); host->mCPU.SetX(0x10); return host->mHooks.OnHookHit(0xD571); }
	DeviceManagerPortable::Registry registry; HostDevicePortable::Sandbox files; ATFirmwareManager firmware;
	std::unique_ptr<SIOPortableFixture> host; ModemSoundPortable::Mixer samples; ModemPortable::AudioHost audio; ModemPortable::Indicators indicators;
	VDSignal wake; ATAsyncDispatcher dispatcher; std::unique_ptr<IATHLECIOHook,void(*)(IATHLECIOHook *)> hook; ATDeviceManager manager;
	vdrefptr<IATDevice> device; Bytes rom; bool stopped=false;
};
}
#endif
