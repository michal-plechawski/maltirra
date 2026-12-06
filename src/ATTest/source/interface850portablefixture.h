// Full 850 with real 6507/RIOT/SIO and observable serial/parallel endpoints.
#ifndef f_ATTEST_INTERFACE850PORTABLEFIXTURE_H
#define f_ATTEST_INTERFACE850PORTABLEFIXTURE_H
#include <deque>
#include <850full.h>
#include "printer820portablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDef850Full;
namespace Interface850Portable {
using Printer820Portable::Bytes;
using Printer820Portable::Code;
using Printer820Portable::Scheduling;

struct Serial final : ATDeviceT<IATDeviceSerial> {
	void GetDeviceInfo(ATDeviceInfo& info) override { info = {}; }
	void SetOnStatusChange(const vdfunction<void(const ATDeviceSerialStatus&)>& fn) override { onStatus = fn; }
	void SetTerminalState(const ATDeviceSerialTerminalState& state) override { controls.push_back(state); }
	ATDeviceSerialStatus GetStatus() override { return status; }
	void SetOnReadReady(vdfunction<void()> fn) override { onRead = std::move(fn); }
	bool Read(uint32 baud, uint8& c, bool& fe) override { uint32 actual = 0; fe = false; return Read(actual,c) && baud == actual; }
	bool Read(uint32& baud, uint8& c) override { if(receive.empty()) return false; baud = receive.front().first; c = receive.front().second; receive.pop_front(); ++reads; return true; }
	void Write(uint32 baud, uint8 c) override { sent.emplace_back(baud,c); }
	void FlushBuffers() override { receive.clear(); }
	void Status(const ATDeviceSerialStatus& s) { status = s; if(onStatus) onStatus(status); }
	void Queue(uint32 baud, uint8 c) { receive.emplace_back(baud,c); if(onRead) onRead(); }
	std::deque<std::pair<uint32,uint8>> receive;
	std::vector<std::pair<uint32,uint8>> sent;
	std::vector<ATDeviceSerialTerminalState> controls;
	ATDeviceSerialStatus status {};
	vdfunction<void(const ATDeviceSerialStatus&)> onStatus;
	vdfunction<void()> onRead;
	unsigned reads = 0;
};
struct Printer final : ATDeviceT<IATPrinterOutput> {
	void GetDeviceInfo(ATDeviceInfo& info) override { info = {}; }
	bool WantUnicode() const override { return false; }
	void WriteRaw(const uint8 *p, size_t n) override { printed.insert(printed.end(),p,p+n); }
	Bytes printed;
};

struct Machine {
	explicit Machine(bool command = false) : host(std::make_unique<SIOPortableFixture>()), scheduling(*host) {
		Code c; c.Halt(); MakeROM(c.Finish(0x1000)); SaveROM();
		ATFirmwareInfo info {}; info.mPath = files.File(L"850.ROM"); info.mName = L"Portable 850 test firmware"; info.mType = kATFirmwareType_850;
		firmware.AddFirmware(info); firmware.SetDefaultFirmware(info.mType,ATGetFirmwareIdFromPath(info.mPath.c_str()));
		host->mMachine.mChips.mPOKEY.SetCommandLine(command); manager.Init();
		manager.RegisterService<IATDeviceSchedulingService>(&scheduling);
		manager.AddInitCallback([this](IATDevice& d) {
			static_cast<IATDeviceScheduling *>(d.AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(scheduling.GetMachineScheduler(),scheduling.GetSlowScheduler());
			static_cast<IATDeviceFirmware *>(d.AsInterface(IATDeviceFirmware::kTypeID))->InitFirmware(&firmware);
			static_cast<IATDeviceSIO *>(d.AsInterface(IATDeviceSIO::kTypeID))->InitSIO(&host->mManager);
		});
		device = static_cast<ATDevice850Full *>(manager.AddDevice(&g_ATDeviceDef850Full,ATPropertySet()));
		device->PeripheralColdReset();
	}
	~Machine() { Stop(); }
	void Stop() { if(device && !closed) { manager.RemoveAllDevices(true); closed = true; } }
	void MakeROM(const Bytes& b, uint16 entry = 0x1000) { if(b.size()>0xFFA) std::abort(); rom.assign(4096,0xEA); std::copy(b.begin(),b.end(),rom.begin()); for(unsigned v : {0xFFA,0xFFC,0xFFE}) { rom[v] = uint8(entry); rom[v+1] = uint8(entry>>8); } }
	void SaveROM() { files.Write(L"850.ROM",rom); }
	void Program(Code c, uint16 entry = 0x1000) { MakeROM(c.Finish(entry),entry); SaveROM(); device->ReloadFirmware(); device->PeripheralColdReset(); }
	void Execute(Code c, uint16 entry = 0x1000) { MakeROM(c.Finish(entry),entry); SaveROM(); device->ReloadFirmware(); auto s = State(); if(s.m6502.mPC==entry) { s.m6502.mPC = entry+1; device->SetExecState(s); } s.m6502.mPC = entry; device->SetExecState(s); }
	void Run(uint32 n) { host->Tick(n); device->RunUntilSynced(); }
	void DriveCycles(uint32 cycles) {
		device->WriteByte(0x194,0xFF); uint8 previous = device->DebugReadByte(0x184);
		while(cycles) { Run(cycles>128 ? 114 : 1); const uint8 next = device->DebugReadByte(0x184), delta = uint8(previous-next); if(delta>cycles) std::abort(); cycles -= delta; previous = next; }
	}
	uint64 Time() const { return scheduling.GetMachineScheduler()->GetTick64(); }
	void Until(uint64 t) { if(t>Time()) Run(uint32(t-Time())); }
	void RunStep(const std::vector<bool>& done, size_t expected) { for(uint32 i=0; i<2000 && done.size()<expected; ++i) { host->Tick(1); if(done.size()<expected) device->StepUpdate(); } }
	ATCPUExecState State() { ATCPUExecState s {}; device->GetExecState(s); return s; }
	uint8 RAM(uint8 a = 0x80) { return device->ReadByte(a); }
	void Begin(uint8 value, uint32 rate = 93) { host->mManager.PokeyBeginWriteSIO(value,false,rate); }
	void Command(bool value) { host->mMachine.mChips.mPOKEY.SetCommandLine(value); }
	void Settings(unsigned port, unsigned setting) { ATPropertySet p; device->GetSettings(p); VDStringA key; key.sprintf("serbaud%u",port+1); p.SetUint32(key.c_str(),setting); device->SetSettings(p); }
	vdrefptr<Serial> Attach(unsigned port) { vdrefptr<Serial> s {new Serial}; device->GetDeviceBus(port)->AddChildDevice(s); Run(100); return s; }
	vdrefptr<Printer> AttachPrinter() { vdrefptr<Printer> p {new Printer}; device->GetDeviceBus(4)->AddChildDevice(p); Run(100); return p; }
	uint8 Sample(uint16 address) { Code c; c.Read(address); c.Halt(); Execute(c); Run(100); return RAM(); }
	AMDCPortable::RegistryScope registry; HostDevicePortable::Sandbox files; ATFirmwareManager firmware;
	std::unique_ptr<SIOPortableFixture> host; Scheduling scheduling; ATDeviceManager manager;
	vdrefptr<ATDevice850Full> device; Bytes rom; bool closed = false;
};
inline void TX(Code& c, unsigned port, uint8 byte, unsigned cyclesPerBit, bool stop = true) {
	const uint8 mask = uint8(2U<<port);
	c.Write(0x00,0xFF); c.Write(0x01,uint8(mask|0x20));
	for(unsigned bit=0; bit<10; ++bit) {
		const bool high = bit==0 ? false : bit==9 ? stop : ((byte>>(bit-1))&1)!=0;
		c.Write(0x00,high ? 0xFF : uint8(0xFF&~mask)); c.DelayCycles(cyclesPerBit-6);
	}
}
inline void SIOTransmit(Code& c, uint8 byte, unsigned cyclesPerBit = 58) {
	c.Write(0x00,0xFF); c.Write(0x01,0x20);
	for(unsigned bit=0; bit<10; ++bit) {
		const bool high = bit==0 ? false : bit==9 ? true : ((byte>>(bit-1))&1)!=0;
		c.Write(0x00,high ? 0xFF : 0xDF); c.DelayCycles(cyclesPerBit-6);
	}
}
}
#endif
