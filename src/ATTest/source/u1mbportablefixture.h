// Complete U1MB on the real CPU/MMU/PIA/PBI, cartridge port and storage manager.
#ifndef f_ATTEST_U1MBPORTABLEFIXTURE_H
#define f_ATTEST_U1MBPORTABLEFIXTURE_H
#include <ultimate1mb.h>
#include "rapidusportablefixture.h"
namespace U1MBPortable {
using Bytes = std::vector<uint8>;
using Text = RapidusPortable::Text;
struct Machine {
	explicit Machine(ATFlashType type=kATFlashType_A29040,bool showIndicators=true,ATHardwareMode hardware=kATHardwareMode_130XE,const Bytes& nvram={})
		: core(std::make_unique<MMUPortableFixture>(hardware)),control(*core),rom(0x80000),chipType(type) {
		for(unsigned i=0;i<rom.size();++i) rom[i]=Pattern(i);
		manager.Init(); if(!nvram.empty()) manager.SaveNVRAM("Ultimate1MB clock",nvram.data(),nvram.size()); pbi.Init(&core->mMemory,&core->mIRQ);
		device=std::make_unique<ATUltimate1MBEmulator>(); device->InitSystemControl(&control); device->InitCartridge(&port);
		device->SetROMLayers(core->mpLowerKernel,core->mpUpperKernel,core->mpBasic,core->mpSelfTest,core->mpGame,nullptr);
		device->SetVBXEPageCallback(ATBINDCALLBACK(this,&Machine::VBXEChanged)); device->SetSBPageCallback(ATBINDCALLBACK(this,&Machine::SBChanged));
		device->Init(core->mRAM.data(),&core->mMMU,&pbi,&core->mMemory,showIndicators?&indicators:nullptr,&core->mScheduler,&core->mHooks,&manager,type);
		device->LoadFirmware(rom.data(),uint32(rom.size())); device->ColdReset();
	}
	~Machine() { Stop(); pbi.Shutdown(); }
	void Stop() { if(stopped) return; if(external) { external->Shutdown(); external.reset(); } if(device) { control.OverrideKernelMapping(device.get(),nullptr,0,false); device->Shutdown(); core->mMemory.SetLayerMemory(core->mpBasic,core->mBasic.data()); if(core->mpGame) core->mMemory.SetLayerMemory(core->mpGame,core->mGame.data()); device.reset(); } stopped=true; }
	void VBXEChanged() { ++vbxeChanges; }
	void SBChanged() { ++sbChanges; }
	static uint8 Pattern(unsigned a) { return uint8(0x37+(a>>13)*7+(a>>8)*3+(a&255)*13); }
	uint8 Read(uint16 a) { return core->mMemory.ReadByte(a); }
	uint8 Debug(uint16 a) { return core->mMemory.DebugReadByte(a); }
	void Write(uint16 a,uint8 v) { core->mMemory.WriteByte(a,v); }
	void UCTL(uint8 v) { Write(0xD380,v); }
	void UAUX(uint8 v) { Write(0xD381,v); }
	void UPBI(uint8 v) { Write(0xD382,v); }
	void SDX(uint8 v) { Write(0xD5E0,v); }
	void Select(uint8 v=1) { Write(0xD1FF,v); }
	void PortB(uint8 v) { auto& pia=core->mPIA; pia.WriteByte(3,0); pia.WriteByte(1,0xFF); pia.WriteByte(3,4); pia.WriteByte(1,v); }
	void Tick(unsigned n) { while(n--) ATSCHEDULER_ADVANCE(&core->mScheduler); }
	void FlashWrite(unsigned a,uint8 v) { SDX(uint8(a>>13)); Write(uint16(0xA000+(a&0x1FFF)),v); }
	void Unlock(uint8 command,bool sst=false) { const bool longUnlock=sst || chipType==kATFlashType_SST39SF040 || chipType==kATFlashType_BM29F040; FlashWrite(longUnlock?0x5555:0x555,0xAA); FlashWrite(longUnlock?0x2AAA:0x2AA,0x55); FlashWrite(longUnlock?0x5555:0x555,command); }
	void Program(unsigned a,uint8 v,bool sst=false) { Unlock(0xA0,sst); FlashWrite(a,v); }
	void RTCLine(bool ce,bool clock,bool data) { Write(0xD3E2,uint8((ce?1:0)|(clock?0:2)|(data?4:0))); }
	void RTCSend(uint8 v,bool idle=false) { for(unsigned b=0;b<8;++b) { const bool bit=(v&(0x80>>b))!=0; RTCLine(true,!idle,bit); RTCLine(true,idle,bit); } }
	void RTCBegin(uint8 address,bool idle=false) { RTCLine(false,idle,false); RTCLine(true,idle,false); RTCSend(address,idle); }
	uint8 RTCReceive(bool idle=false) { uint8 v=0; for(unsigned b=0;b<8;++b) { RTCLine(true,!idle,false); v=uint8((v<<1)|((Read(0xD3E2)&8)?1:0)); RTCLine(true,idle,false); } return v; }
	void RTCWrite(uint8 address,const Bytes& bytes,bool idle=false) { RTCBegin(uint8(address|0x80),idle); for(auto v:bytes) RTCSend(v,idle); RTCLine(false,idle,false); }
	Bytes RTCRead(uint8 address,unsigned n,bool idle=false) { RTCBegin(address,idle); Bytes v(n); for(auto& c:v) c=RTCReceive(idle); RTCLine(false,idle,false); return v; }
	void AttachCart(bool large=false) {
		external=std::make_unique<ATCartridgeEmulator>(kATMemoryPri_Cartridge1,kATCartridgePriority_Default,false); external->InitCartridge(&port); external->Init(core->mMemory,core->mScheduler,&indicators);
		vdrefptr<IATCartridgeImage> image; ATCreateCartridgeImage(large?kATCartridgeMode_16K:kATCartridgeMode_8K,~image); auto *p=static_cast<uint8 *>(image->GetBuffer());
		for(unsigned i=0;i<image->GetImageSize();++i) p[i]=uint8(i<0x2000?0xA6:0x59); image->SetClean(); external->Load(image); external->ColdReset();
	}
	vdrefptr<IATObjectState> Save() { ATSnapshotContext ctx; auto state=device->SaveState(ctx); return DeviceManagerPortable::RoundTrip(*state); }
	void Load(const IATObjectState *s) { ATSnapshotContext ctx; device->LoadState(s,ctx); }
	std::string StateJSON() { ATSnapshotContext ctx; auto state=device->SaveState(ctx); VDMemoryBufferStream stream; std::unique_ptr<IATSaveStateSerializer> w(ATCreateSaveStateSerializer()); w->Serialize(stream,*state,L"U1MB state"); const auto b=stream.GetBuffer(); return std::string(reinterpret_cast<const char *>(b.data()),b.size()); }
	void LoadJSON(const std::string& text) { VDMemoryStream stream(text.data(),uint32(text.size())); vdrefptr<IATSerializable> state; std::unique_ptr<IATSaveStateDeserializer> r(ATCreateSaveStateDeserializer()); r->Deserialize(stream,~state); Load(static_cast<IATObjectState *>(state.get())); }
	static bool SetNumber(std::string& text,const char *name,unsigned value) {
		auto p=text.find(std::string("\"")+name+"\""); if(p==std::string::npos) return false; p=text.find(':',p); if(p==std::string::npos) return false; p=text.find_first_not_of(" \t\r\n",p+1); if(p==std::string::npos) return false;
		auto q=p; while(q<text.size() && text[q]>='0' && text[q]<='9') ++q; if(q==p) return false; text.replace(p,q-p,std::to_string(value)); return true;
	}
	static bool RemoveNumber(std::string& text,const char *name) {
		auto p=text.find(std::string("\"")+name+"\""); if(p==std::string::npos) return true; auto q=text.find(':',p); if(q==std::string::npos) return false; q=text.find_first_not_of(" \t\r\n",q+1); if(q==std::string::npos) return false;
		while(q<text.size() && text[q]>='0' && text[q]<='9') ++q; auto end=text.find_first_not_of(" \t\r\n",q); if(end!=std::string::npos && text[end]==',') text.erase(p,end+1-p);
		else { const auto prev=text.find_last_not_of(" \t\r\n",p-1); if(prev!=std::string::npos && text[prev]==',') p=prev; text.erase(p,q-p); } return true;
	}
	void ValidKernel(unsigned bank) {
		const unsigned base=0x70000+(bank<<14)-0xC000;
		for(unsigned a=0xE400;a<=0xE440;a+=16) for(unsigned j=0;j<=10;j+=2) { rom[base+a+j]=0xFF; rom[base+a+j+1]=0xBF; }
		for(unsigned a=0xE450;a<=0xE47D;a+=3) { rom[base+a]=0x4C; rom[base+a+1]=0; rom[base+a+2]=0xC0; }
		device->LoadFirmware(rom.data(),uint32(rom.size()));
	}
	DeviceManagerPortable::Registry registry; HostDevicePortable::Sandbox files; ATFirmwareManager firmware;
	std::unique_ptr<MMUPortableFixture> core; RapidusPortable::SystemControl control; CartridgeIndicatorProbe indicators;
	ATCartridgePort port; ATPBIManager pbi; ATDeviceManager manager; std::unique_ptr<ATUltimate1MBEmulator> device; std::unique_ptr<ATCartridgeEmulator> external;
	Bytes rom; ATFlashType chipType; unsigned vbxeChanges=0,sbChanges=0; bool stopped=false;
};
}
#endif
