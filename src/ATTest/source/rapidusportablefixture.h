// Complete Rapidus on the production CPU, MMU, PIA, PBI and storage manager.
#ifndef f_ATTEST_RAPIDUSPORTABLEFIXTURE_H
#define f_ATTEST_RAPIDUSPORTABLEFIXTURE_H
#include <at/atcore/bussignal.h>
#include <at/atcore/configvar.h>
#include <at/atcore/consoleoutput.h>
#include <firmwaremanager.h>
#include <pbi.h>
#include <rapidus.h>
#include "cartridgeportablefixture.h"
#include "devicemanagerportablefixture.h"
#include "hostdeviceportablefixture.h"
#include "mmuportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefRapidus;
extern ATConfigVarBool g_ATCVDevicesRapidus40MHz;
namespace RapidusPortable {
using Bytes = std::vector<uint8>;
// Host policy adapter applies requests to the real CPU and ROM layers.
struct SystemControl final : IATSystemController {
	explicit SystemControl(MMUPortableFixture& c) : core(c) {}
	void ResetCPU() override { ++resets; core.mCPU.WarmReset(); }
	void ResetComputer() override { ResetCPU(); }
	void AssertABORT() override { ++aborts; core.mCPU.AssertABORT(); }
	void OverrideCPUMode(IATDeviceSystemControl *source, bool use816, uint32 multiplier) override {
		cpuSource=source; core.mCPU.SetCPUMode(use816?kATCPUMode_65C816:kATCPUMode_6502,multiplier); ResetCPU();
	}
	void OverrideKernelMapping(IATDeviceSystemControl *source, const void *rom, sint8 speed, bool priority) override {
		if(!rom && kernelSource && kernelSource!=source) return;
		kernelSource=rom?source:nullptr; kernel=static_cast<const uint8 *>(rom); highSpeed=speed; highPriority=priority;
		core.mMemory.SetLayerMemory(core.mpLowerKernel,kernel?kernel:core.mLowerKernel.data());
		core.mMemory.SetLayerMemory(core.mpUpperKernel,kernel?kernel+0x1800:core.mUpperKernel.data());
		core.mMemory.SetLayerMemory(core.mpSelfTest,kernel?kernel+0x1000:core.mSelfTest.data());
		for(auto *p:{core.mpLowerKernel,core.mpUpperKernel,core.mpSelfTest}) core.mMemory.SetLayerFastBus(p,speed>0);
	}
	bool IsU1MBConfigPreLocked() override { return preLocked; }
	void OnU1MBConfigPreLocked(bool v) override { preLocked=v; }
	uint8 ReadConsoleButtons() const override { return 7; }
	ATBusSignal& GetStereoEnableSignal() override { return stereo; }
	ATBusSignal& GetCovoxEnableSignal() override { return covox; }
	MMUPortableFixture& core; ATBusSignal stereo,covox;
	IATDeviceSystemControl *cpuSource=nullptr,*kernelSource=nullptr;
	const uint8 *kernel=nullptr; unsigned resets=0,aborts=0; sint8 highSpeed=0; bool highPriority=false,preLocked=false;
};
struct Text final : ATConsoleOutput { std::string value; void WriteLine(const char *s) override { value+=s; value+='\n'; } };
struct Machine {
	explicit Machine(unsigned flashSize=512*1024,unsigned pbiSize=0x800,bool showIndicators=true,const Bytes& nvram={})
		: core(std::make_unique<MMUPortableFixture>()),control(*core),flash(flashSize),pbiROM(pbiSize) {
		core->mMemory.SetFastBusEnabled(true);
		for(unsigned i=0;i<flash.size();++i) flash[i]=Pattern(i);
		for(unsigned i=0;i<pbiROM.size();++i) pbiROM[i]=uint8(0x75+i*7+(i>>8)*3);
		AddFirmware(L"RapidusFlash.rom",flash,kATFirmwareType_RapidusFlash);
		AddFirmware(L"RapidusPBI.rom",pbiROM,kATFirmwareType_RapidusCorePBI);
		pbi.Init(&core->mMemory,&core->mIRQ); manager.Init(); manager.RegisterService<IATDevicePIA>(&core->mPIA);
		if(!nvram.empty()) manager.SaveNVRAM("Rapidus EEPROM",nvram.data(),nvram.size());
		manager.AddInitCallback([this,showIndicators](IATDevice& d) {
			static_cast<IATDeviceScheduling *>(d.AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(&core->mScheduler,&core->mScheduler);
			static_cast<IATDeviceMemMap *>(d.AsInterface(IATDeviceMemMap::kTypeID))->InitMemMap(&core->mMemory);
			static_cast<IATDeviceFirmware *>(d.AsInterface(IATDeviceFirmware::kTypeID))->InitFirmware(&firmware);
			static_cast<IATDeviceIndicators *>(d.AsInterface(IATDeviceIndicators::kTypeID))->InitIndicators(showIndicators?&indicators:nullptr);
			static_cast<IATDevicePBIConnection *>(d.AsInterface(IATDevicePBIConnection::kTypeID))->InitPBI(&pbi);
			static_cast<IATDeviceSystemControl *>(d.AsInterface(IATDeviceSystemControl::kTypeID))->InitSystemControl(&control);
		});
		Start();
	}
	~Machine() { Stop(); pbi.Shutdown(); }
	void Start() { device=static_cast<ATRapidusDevice *>(manager.AddDevice(&g_ATDeviceDefRapidus,{})); closed=false; }
	void Stop() { if(!closed) { control.OverrideKernelMapping(device,nullptr,0,true); manager.RemoveAllDevices(true); closed=true; } }
	void AddFirmware(const wchar_t *name,const Bytes& bytes,ATFirmwareType type) {
		files.Write(name,bytes); ATFirmwareInfo info {}; info.mPath=files.File(name); info.mName=L"Generated portable Rapidus firmware"; info.mType=type;
		firmware.AddFirmware(info); firmware.SetDefaultFirmware(type,ATGetFirmwareIdFromPath(info.mPath.c_str()));
	}
	static uint8 Pattern(unsigned i) { return uint8(0x37+(i&255)*13+(i>>8)*3+(i>>14)*7); }
	uint8 Read(uint32 a) { return core->mMemory.ExtReadByte(uint16(a),uint8(a>>16)); }
	uint8 Debug(uint32 a) { return core->mMemory.DebugExtReadByte(uint16(a),uint8(a>>16)); }
	void Write(uint32 a,uint8 v) { core->mMemory.ExtWriteByte(uint16(a),uint8(a>>16),v); }
	uint8 Reg(uint8 r) { return Read(0xFF0000+r); }
	void Reg(uint8 r,uint8 v) { Write(0xFF0000+r,v); }
	void Select(uint8 mask=1) { Write(0xD1FF,mask); }
	void Accelerate() { Select(); Write(0xD191,0); }
	void PortB(uint8 v) { auto& pia=core->mPIA; pia.WriteByte(3,0); pia.WriteByte(1,0xFF); pia.WriteByte(3,4); pia.WriteByte(1,v); }
	void Tick(unsigned n) { while(n--) ATSCHEDULER_ADVANCE(&core->mScheduler); }
	void FlashWrite(unsigned a,uint8 v,bool low=false) {
		if(low) { Write(0xD190,uint8(0x10|((a>>14)&15))); Write(0x4000+(a&0x3FFF),v); }
		else Write(0xF00000+a,v);
	}
	void Unlock(uint8 command,bool low=false) { FlashWrite(0x5555,0xAA,low); FlashWrite(0x2AAA,0x55,low); FlashWrite(0x5555,command,low); }
	void Program(unsigned a,uint8 v,bool low=false) { Unlock(0xA0,low); FlashWrite(a,v,low); }
	void UseBootstrap() {
		firmware.RemoveFirmware(ATGetFirmwareIdFromPath(files.File(L"RapidusFlash.rom").c_str()));
		firmware.RemoveFirmware(ATGetFirmwareIdFromPath(files.File(L"RapidusPBI.rom").c_str()));
		firmware.SetDefaultFirmware(kATFirmwareType_RapidusFlash,0); firmware.SetDefaultFirmware(kATFirmwareType_RapidusCorePBI,0); device->ReloadFirmware();
	}
	bool CallFirmware(uint32 address,uint8 a=0,uint8 x=0) {
		const uint8 code[]={0x22,uint8(address),uint8(address>>8),uint8(address>>16),0x4C,4,0x20};
		std::copy(std::begin(code),std::end(code),core->mRAM.begin()+0x2000);
		auto& cpu=core->mCPU; cpu.SetEmulationFlag(false); cpu.SetP(0x34); cpu.SetA(a); cpu.SetAH(0); cpu.SetX(x); cpu.SetXH(0); cpu.SetY(0); cpu.SetYH(0);
		cpu.SetS(0xFD); cpu.SetSH(1); cpu.SetD(0); cpu.SetB(0); cpu.SetK(0); cpu.SetPC(0x2000);
		for(unsigned n=0;n<100000;++n) { if(!core->RunCycles(1)) return false; if(!cpu.GetK() && cpu.GetPC()>=0x2004 && cpu.GetPC()<=0x2007 && cpu.GetS16()==0x1FD) return true; }
		return false;
	}
	void EEPROMAddress(uint8 a) { Reg(0x8C,0xA0); Reg(0x8D,0x14); Reg(0x8C,a); Reg(0x8D,0x10); }
	void EEPROMWrite(uint8 v) { Reg(0x8C,v); Reg(0x8D,0x10); }
	uint8 EEPROMRead() { Reg(0x8D,0); return Reg(0x8C); }
	Bytes SavedFirmware(uint32 index) { VDMemoryBufferStream s; device->SaveWritableFirmware(index,s); const auto b=s.GetBuffer(); return Bytes(b.begin(),b.end()); }
	DeviceManagerPortable::Registry registry; HostDevicePortable::Sandbox files; ATFirmwareManager firmware;
	std::unique_ptr<MMUPortableFixture> core; SystemControl control; CartridgeIndicatorProbe indicators;
	ATPBIManager pbi; ATDeviceManager manager; vdrefptr<ATRapidusDevice> device; Bytes flash,pbiROM; bool closed=true;
};
}
#endif
