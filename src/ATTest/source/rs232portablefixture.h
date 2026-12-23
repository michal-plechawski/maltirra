// Complete high-level 850 with real CIO/SIO, CPU memory, schedulers and firmware.
#ifndef f_ATTEST_RS232PORTABLEFIXTURE_H
#define f_ATTEST_RS232PORTABLEFIXTURE_H
#include <array>
#include <deque>
#include <vd2/system/function.h>
#include <at/atcore/cio.h>
#include <at/atcore/devicecio.h>
#include <at/atcore/deviceparent.h>
#include <at/atcore/deviceprinter.h>
#include <firmwaremanager.h>
#include <hleciohook.h>
#include <printeroutput.h>
#include "siomanagerportablefixture.h"
#include "devicemanagerportablefixture.h"
#include "modemportablefixture.h"
extern const ATDeviceDefinition g_ATDeviceDef850;
namespace RS232Portable {
using Bytes=std::vector<uint8>;
inline ATPropertySet Settings(uint32 level=0,bool extended=false,bool unthrottled=false) { ATPropertySet p; p.SetUint32("emulevel",level); p.SetBool("baudex",extended); p.SetBool("unthrottled",unthrottled); return p; }
struct Serial final : ATDeviceT<IATDeviceSerial> {
	Serial() { status.mbCarrierDetect=status.mbClearToSend=status.mbDataSetReady=false; }
	void GetDeviceInfo(ATDeviceInfo& info) override { info={}; }
	void SetOnStatusChange(const vdfunction<void(const ATDeviceSerialStatus&)>& fn) override { onStatus=fn; }
	void SetOnReadReady(vdfunction<void()> fn) override { onRead=std::move(fn); }
	void SetTerminalState(const ATDeviceSerialTerminalState& s) override { controls.push_back(s); }
	ATDeviceSerialStatus GetStatus() override { return status; }
	bool Read(uint32 baud,uint8& c,bool& fe) override { if (input.empty()) return false; const auto v=input.front(); input.pop_front(); c=v.byte; fe=v.framing || baud!=v.baud; return true; }
	bool Read(uint32& baud,uint8& c) override { if (input.empty()) return false; const auto v=input.front(); input.pop_front(); c=v.byte; baud=v.baud; return true; }
	void Write(uint32 baud,uint8 c) override { sent.emplace_back(baud,c); times.push_back(clock ? clock->GetTick64() : 0); }
	void FlushBuffers() override { input.clear(); ++flushes; }
	void Queue(uint8 c,uint32 baud=300,bool framing=false) { input.push_back({baud,c,framing}); if (onRead) onRead(); }
	void Lines(bool cd,bool cts,bool dsr) { status.mbCarrierDetect=cd; status.mbClearToSend=cts; status.mbDataSetReady=dsr; if (onStatus) onStatus(status); }
	struct Byte { uint32 baud; uint8 byte; bool framing; }; std::deque<Byte> input;
	std::vector<std::pair<uint32,uint8>> sent; std::vector<uint64> times; std::vector<ATDeviceSerialTerminalState> controls;
	ATDeviceSerialStatus status {}; vdfunction<void(const ATDeviceSerialStatus&)> onStatus; vdfunction<void()> onRead;
	ATScheduler *clock=nullptr; unsigned flushes=0;
};
struct Printer final : ATDeviceT<IATPrinterOutput> {
	void GetDeviceInfo(ATDeviceInfo& info) override { info={}; }
	bool WantUnicode() const override { return false; }
	void WriteRaw(const uint8 *p,size_t n) override { bytes.insert(bytes.end(),p,p+n); }
	Bytes bytes;
};
struct Machine {
	explicit Machine(const ATPropertySet& settings=Settings(),bool attach=true) : host(std::make_unique<SIOPortableFixture>()),samples(Fast()),audio(samples),hook(nullptr,ATDestroyHLECIOHook) {
		for (unsigned i=0;i<36;++i) Mem(uint16(ATKernelSymbols::HATABS+i),0);
		for (unsigned i=0;i<8;++i) Mem(uint16(ATKernelSymbols::ICHID+(i<<4)),0xFF);
		Mem(ATKernelSymbols::HATABS,'E'); Word(ATKernelSymbols::HATABS+1,0xE400);
		ATHLECIOConnections c; c.mpGetVirtualScreenHandler=[] { return nullptr; }; c.mpIsCassetteSIOPatchEnabled=[] { return false; };
		hook.reset(ATCreateHLECIOHook(&host->mCPU,std::move(c),&host->mMachine.mMemory)); hook->ReinitHooks(0xD5);
		dispatcher.SetWakeCallback([this] { wake.signal(); }); manager.Init(); manager.RegisterService<IATAsyncDispatcher>(&dispatcher); manager.RegisterService<IATPrinterOutputManager>(&output);
		manager.AddInitCallback([this](IATDevice& d) { Bind(d); });
		if (attach) device=manager.AddDevice(&g_ATDeviceDef850,settings); else g_ATDeviceDef850.mpFactoryFn(settings,~device);
	}
	~Machine() { Stop(); }
	void Bind(IATDevice& d) {
		if (auto *p=static_cast<IATDeviceScheduling *>(d.AsInterface(IATDeviceScheduling::kTypeID))) p->InitScheduling(&Fast(),&host->mMachine.mSlowScheduler);
		if (auto *p=static_cast<IATDeviceFirmware *>(d.AsInterface(IATDeviceFirmware::kTypeID))) p->InitFirmware(&firmware);
		if (auto *p=static_cast<IATDeviceIndicators *>(d.AsInterface(IATDeviceIndicators::kTypeID))) p->InitIndicators(&indicators);
		if (auto *p=static_cast<IATDeviceAudioOutput *>(d.AsInterface(IATDeviceAudioOutput::kTypeID))) p->InitAudioOutput(&audio);
		if (auto *p=static_cast<IATDeviceCIO *>(d.AsInterface(IATDeviceCIO::kTypeID))) p->InitCIO(hook->AsDeviceCIOManager());
		if (auto *p=static_cast<IATDeviceSIO *>(d.AsInterface(IATDeviceSIO::kTypeID))) p->InitSIO(&host->mManager);
	}
	void Stop() { if (!stopped) { manager.RemoveAllDevices(true); stopped=true; dispatcher.RunCallbacks(); } }
	void Restart() { manager.AddDevice(device); stopped=false; }
	ATScheduler& Fast() { return host->mMachine.mChips.mVideo.mScheduler; }
	IATDeviceCIO& CIO() { return *static_cast<IATDeviceCIO *>(device->AsInterface(IATDeviceCIO::kTypeID)); }
	IATDeviceFirmware& Firmware() { return *static_cast<IATDeviceFirmware *>(device->AsInterface(IATDeviceFirmware::kTypeID)); }
	IATDeviceBus& Bus(unsigned index=0) { return *static_cast<IATDeviceParent *>(device->AsInterface(IATDeviceParent::kTypeID))->GetDeviceBus(index); }
	vdrefptr<Serial> Attach() { vdrefptr<Serial> s(new Serial); s->clock=&Fast(); Bus().AddChildDevice(s); return s; }
	vdrefptr<Printer> AttachPrinter() { vdrefptr<Printer> p(new Printer); Bus(1).AddChildDevice(p); return p; }
	vdrefptr<ATModemEmulator> Modem(const ATPropertySet& p) { auto *d=manager.AddDevice(&g_ATDeviceDefModem,p); vdrefptr<ATModemEmulator> modem(static_cast<ATModemEmulator *>(d)); Bus().AddChildDevice(d); return modem; }
	void Mem(uint16 a,uint8 v) { host->Mem(a,v); }
	uint8 Mem(uint16 a) { return host->Mem(a); }
	void Word(uint16 a,uint16 v) { Mem(a,uint8(v)); Mem(uint16(a+1),uint8(v>>8)); }
	void Run(uint32 n) { host->Tick(n); dispatcher.RunCallbacks(); }
	uint64 Time() { return Fast().GetTick64(); }
	sint32 Open(uint8 unit=1,uint8 perms=0x0D) { return CIO().OnCIOOpen(1,unit,perms,0,(const uint8 *)"R:"); }
	sint32 XIO(uint8 command,uint8 a=0,uint8 b=0,uint8 unit=1,uint8 *restored=nullptr) { uint8 aux[6]={a,b,0,0,0,0}; const auto result=CIO().OnCIOSpecial(1,unit,command,0,0,aux); if (restored) *restored=aux[0]; return result; }
	std::pair<sint32,uint32> Put(const Bytes& data,uint8 unit=1) { uint32 n=0; const auto r=CIO().OnCIOPutBytes(1,unit,data.data(),uint32(data.size()),n); return {r,n}; }
	std::pair<sint32,Bytes> Get(uint32 count=1,uint8 unit=1) { Bytes b(count); uint32 n=0; const auto r=CIO().OnCIOGetBytes(1,unit,b.data(),count,n); b.resize(n); return {r,b}; }
	std::array<uint8,4> Status(uint8 unit=1) { std::array<uint8,4> s {}; CIO().OnCIOGetStatus(1,unit,s.data()); return s; }
	bool Accel(uint8 command,uint16 length=0,uint8 dev=0x50,uint16 aux=0,uint8 mode=0x40) { host->mManager.SetOtherSIOAccelEnabled(true); host->mManager.SetDiskSIOAccelEnabled(true); auto r=host->Request(dev,mode,length); r.mCommand=command; r.mAUX[0]=uint8(aux); r.mAUX[1]=uint8(aux>>8); return host->mManager.TryAccelRequest(r,false); }
	Bytes Transfer(unsigned n) { Bytes b(n); for (unsigned i=0;i<n;++i) b[i]=Mem(uint16(0x4000+i)); return b; }
	Bytes FirmwareBytes(uint64 id) { vdfastvector<uint8> b; firmware.LoadFirmware(id,nullptr,0,0,nullptr,nullptr,&b); return Bytes(b.begin(),b.end()); }
	void Raw(uint8 c,uint32 cpb=5966) { host->mManager.PokeyWriteSIO(c,false,cpb,Time(),false,false); }
	void ReceiveClock(uint32 cpb=5966) { const auto div=cpb/2-7; auto& p=host->mMachine.mChips.mPOKEY; p.WriteByte(8,0x28); p.WriteByte(4,uint8(div)); p.WriteByte(6,uint8(div>>8)); p.WriteByte(15,0x13); p.WriteByte(14,0); p.ReadByte(13); p.WriteByte(14,0x20); Run(114); }
	Bytes Collect(uint32 n) { auto b=host->Collect(n); dispatcher.RunCallbacks(); return b; }
	Bytes Block(uint8 dev,uint8 cmd,const Bytes& data,uint8 aux=0x4E,bool good=true,uint32 wait=300000) { host->ReceiveClock(); host->Command(dev,cmd,aux); Bytes reply=Collect(4000); for (uint8 c:data) Raw(c,93); Raw(ATComputeSIOChecksum(data.data(),uint32(data.size()))^(good ? 0 : 1),93); auto rest=Collect(wait); reply.insert(reply.end(),rest.begin(),rest.end()); return reply; }
	int FindR() { host->mCPU.SetX(0x10); host->mHooks.OnHookHit(ATKernelSymbols::CIOV); for (int i=0;i<36;i+=3) if (Mem(uint16(ATKernelSymbols::HATABS+i))=='R') return i; return -1; }
	uint8 OpenHLE() { Mem(0x5000,'R'); Mem(0x5001,':'); Mem(0x5002,0x9B); Word(ATKernelSymbols::ICBALZ,0x5000); Mem(ATKernelSymbols::ICDNOZ,1); Mem(ATKernelSymbols::ICAX1Z,0x0D); Mem(ATKernelSymbols::ICAX2Z,0); host->mCPU.SetX(0x10); return host->mHooks.OnHookHit(0xD571); }
	template<class Predicate> bool Wait(Predicate predicate,uint32 timeout=3000,uint32 quantum=10000) { const uint32 deadline=VDGetCurrentTick()+timeout; for (;;) { dispatcher.RunCallbacks(); if (predicate()) return true; if ((sint32)(deadline-VDGetCurrentTick())<=0) return false; Run(quantum); std::this_thread::yield(); } }
	DeviceManagerPortable::Registry registry; ATFirmwareManager firmware; std::unique_ptr<SIOPortableFixture> host;
	ModemSoundPortable::Mixer samples; ModemPortable::AudioHost audio; ModemPortable::Indicators indicators; ATPrinterOutputManager output;
	VDSignal wake; ATAsyncDispatcher dispatcher; std::unique_ptr<IATHLECIOHook,void(*)(IATHLECIOHook *)> hook; ATDeviceManager manager; vdrefptr<IATDevice> device; bool stopped=false;
};
inline Bytes Sent(const Serial& s) { Bytes b; for (const auto& v:s.sent) b.push_back(v.second); return b; }
}
#endif
