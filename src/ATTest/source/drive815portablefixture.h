// Native test ROMs drive the complete 815 through public RIOT/SSDA registers.
#ifndef f_ATTEST_DRIVE815PORTABLEFIXTURE_H
#define f_ATTEST_DRIVE815PORTABLEFIXTURE_H
#include <map>
#include <diskdrive815.h>
#include <at/atcore/crc.h>
#include "amdcportablefixture.h"
namespace Drive815Portable {
	using AMDCPortable::Bytes;
	struct Config : AMDCPortable::Config { Config() { size=256; } uint32 id=0; bool invert=false,command=false; };
	struct Code {
		void Emit(std::initializer_list<uint8> b) { bytes.insert(bytes.end(),b); }
		void Write(uint16 a,uint8 v) { Emit({0xA9,v,0x8D,uint8(a),uint8(a>>8)}); }
		void Label(const std::string& name) { labels[name]=bytes.size(); }
		void Ref(uint8 op,const std::string& name,bool relative=false) { Emit({op,0}); refs.push_back({bytes.size()-1,name,relative}); if(!relative) Emit({0}); }
		void Halt() { const uint16 pc=uint16(0x1C00+bytes.size()); Emit({0x4C,uint8(pc),uint8(pc>>8)}); }
		Bytes Finish() { for(const auto& r:refs) { const uint16 a=uint16(0x1C00+labels.at(r.name)); bytes[r.pos]=r.relative ? uint8(labels.at(r.name)-r.pos-1) : uint8(a); if(!r.relative) bytes[r.pos+1]=uint8(a>>8); } return bytes; }
		struct RefInfo { size_t pos; std::string name; bool relative; }; Bytes bytes; std::map<std::string,size_t> labels; std::vector<RefInfo> refs;
	};
	struct Machine {
		explicit Machine(const Config& c=Config{}) : config(c),host(std::make_unique<SIOPortableFixture>()),disks(c) {
			Code code; code.Halt(); MakeROM(code.bytes); files.Write(L"815.ROM",rom); ATFirmwareInfo info {}; info.mPath=files.File(L"815.ROM"); info.mName=L"Portable 815 test firmware"; info.mType=kATFirmwareType_815; firmware.AddFirmware(info); firmware.SetDefaultFirmware(info.mType,ATGetFirmwareIdFromPath(info.mPath.c_str()));
			host->mMachine.mChips.mPOKEY.SetCommandLine(c.command); device=new ATDeviceDiskDrive815; ATPropertySet p; p.SetUint32("id",c.id); p.SetBool("accurate_invert",c.invert); device->SetSettings(p);
			device->InitScheduling(&host->mMachine.mChips.mVideo.mScheduler,&host->mMachine.mSlowScheduler); device->InitDiskDrive(&disks); device->InitSIO(&host->mManager); device->InitFirmware(&firmware); device->Init(); device->PeripheralColdReset(); for(uint32 i=0;i<2;++i) Slot(i).mDisk.SetShowSectorCounter(true);
		}
		~Machine() { Stop(); }
		void Stop() { if(device && !closed) { device->Shutdown(); closed=true; } }
		void Run(uint32 n) { host->Tick(n); device->RunUntilSynced(); }
		void MakeROM(const Bytes& code) { rom.assign(4096,0xEA); std::copy(code.begin(),code.end(),rom.begin()+0xC00); rom[0xFFC]=0; rom[0xFFD]=0x1C; }
		void Reload() { files.Write(L"815.ROM",rom); device->ReloadFirmware(); }
		void Program(const Bytes& code) { MakeROM(code); Reload(); device->PeripheralColdReset(); }
		void Execute(const Bytes& code) {
			MakeROM(code); Reload(); auto s=State();
			// Force a new instruction even if the old ROM was already spinning at the entry point.
			if(s.m6502.mPC==0x1C00) { s.m6502.mPC=0x1C01; device->SetExecState(s); }
			s.m6502.mPC=0x1C00; device->SetExecState(s);
		}
		ATCPUExecState State() { ATCPUExecState s {}; device->GetExecState(s); return s; }
		DiskInterfaceProbe& Slot(uint32 d=0) { return disks.Slot((config.id&6)+d); }
		IATDiskImage& Image(uint32 d=0) { return *Slot(d).mDisk.GetDiskImage(); }
		void Fill(uint32 sector,const Bytes& b,uint32 d=0) { if(!Image(d).WriteVirtualSector(sector,b.data(),uint32(b.size()))) std::abort(); }
		Bytes Stored(uint32 sector,uint32 d=0) { Bytes b(Image(d).GetSectorSize(sector)); Image(d).ReadVirtualSector(sector,b.data(),uint32(b.size())); return b; }
		void Motor(uint32 d,bool on) { const uint16 a=d ? 0x200 : 0x380; device->WriteByte(a,on ? 2 : 0); device->WriteByte(a+1,0x42); }
		void StepTo(uint32 d,uint32 target) { const uint16 a=d ? 0x202 : 0x382; static const uint8 phases[]={0x24,0x0C,0x18,0x30}; device->WriteByte(a,phases[tracks[d]&3]); device->WriteByte(a+1,0x3C); while(tracks[d]!=target) { tracks[d]+=tracks[d]<target ? 1 : uint32(-1); device->WriteByte(a,phases[tracks[d]&3]); } }
		void Head(uint32 d) { device->WriteByte(0x280,0xFF); device->WriteByte(0x281,0x12); device->WriteByte(0x280,d ? 0xEF : 0xFD); }
		bool Lock(uint32 d) {
			// Locate raw $44/$89. Allow software register-write time after $44 so the second hunt
			// skips the overlapping $89 pattern one bit later and finds the byte eight bits later.
			Head(d); device->WriteByte(0x380,2); device->WriteByte(0x381,0x42); device->WriteByte(0x380,0x42);
			device->WriteByte(0x100,0x80); device->WriteByte(0x101,0xA0); device->WriteByte(0x100,0x81); device->WriteByte(0x101,0x44); device->WriteByte(0x100,0);
			for(uint32 stage=0;stage<2;++stage) { bool found=false; for(uint32 i=0;i<400000;++i) { Run(1); const bool pulse=(device->ReadByte(0x380)&0x80)!=0; if(pulse==(stage==0)) { found=true; break; } } if(!found) return false; if(!stage) { Run(12); device->WriteByte(0x100,0x81); device->WriteByte(0x101,0x89); device->WriteByte(0x100,0); } }
			return true;
		}
		void WriteRaw(const Bytes& raw,uint32 d=0,bool materialize=true) {
			if(materialize) Head(d); device->WriteByte(0x100,3);
			device->WriteByte(0x282,0xFF); device->WriteByte(0x283,0xCC); device->WriteByte(0x282,d ? 0x3F : 0xF3);
			for(uint8 v:raw) { device->WriteByte(0x101,v); Run(29); }
			device->WriteByte(0x282,0xFF);
		}
		Bytes ReadRAM() { Bytes b(256); device->ReadMemory(0,b.data(),256); return b; }
		void Align(uint32 bitPos) {
			// A free-running RIOT timer measures real drive cycles from the initial index.
			device->WriteByte(0x214,0xFF); uint8 previous=device->DebugReadByte(0x204); uint32 elapsed=0;
			while(elapsed<bitPos*4) { Run(1); const uint8 v=device->DebugReadByte(0x204); elapsed+=uint8(previous-v); previous=v; }
		}
		uint32 SectorStart(uint32 sector,uint32 d=0) { Bytes raw((104167+7+32)/8); vdfastvector<ATDiskRenderedSectorInfo> info; ATDiskRenderRawTrack(raw.data(),104167,&info,Image(d),tracks[d],true,false,config.invert); for(const auto& s:info) if(s.mVirtualSector==sector) return (s.mStartDataFieldBitPos+104167-48)%104167; std::abort(); }
		AMDCPortable::RegistryScope registry; HostDevicePortable::Sandbox files; ATFirmwareManager firmware; Config config;
		std::unique_ptr<SIOPortableFixture> host; AMDCPortable::Disks disks; DriveBasePortable::Mixer mixer; vdrefptr<ATDeviceDiskDrive815> device; Bytes rom; uint32 tracks[2]={20,20}; bool closed=false;
	};
	inline Bytes ReadSectorROM(uint8 track=20,uint8 sector=4) {
		Code c; c.Emit({0xA2,0xFF,0x9A}); c.Write(0x184,0); c.Label("seek"); c.Ref(0x20,"get"); c.Emit({0xC9,0xA1}); c.Ref(0xD0,"seek",true); c.Label("sync"); c.Ref(0x20,"get"); c.Emit({0xC9,0xA1}); c.Ref(0xF0,"sync",true); c.Emit({0xC9,0xFE}); c.Ref(0xF0,"header",true); c.Emit({0xC9,0xFB}); c.Ref(0xD0,"seek",true); c.Emit({0xAD,0x84,1}); c.Ref(0xF0,"seek",true); c.Emit({0xA2,0});
		c.Label("copy"); c.Ref(0x20,"get"); c.Emit({0x95,0,0xE8}); c.Ref(0xD0,"copy",true); c.Ref(0x20,"get"); c.Emit({0x8D,0x85,1}); c.Ref(0x20,"get"); c.Emit({0x8D,0x86,1}); c.Halt();
		c.Label("header"); c.Emit({0xA2,0}); c.Label("hdrbyte"); c.Ref(0x20,"get"); c.Emit({0x9D,0x80,1,0xE8,0xE0,4}); c.Ref(0xD0,"hdrbyte",true); c.Write(0x184,0); c.Emit({0xAD,0x80,1,0xC9,track}); c.Ref(0xD0,"seek",true); c.Emit({0xAD,0x82,1,0xC9,sector}); c.Ref(0xD0,"seek",true); c.Write(0x184,1); c.Ref(0x4C,"seek");
		c.Label("get"); c.Emit({0xAD,0,1}); c.Ref(0x10,"get",true); c.Emit({0xAD,1,1,0x60}); return c.Finish();
	}
	struct MFM {
		void Byte(uint8 v) { uint16 word=0; for(int bit=7;bit>=0;--bit) { const bool b=(v>>bit)&1; word=uint16((word<<2)|(!previous&&!b ? 2 : 0)|(b ? 1 : 0)); previous=b; } bytes.push_back(uint8(word>>8)); bytes.push_back(uint8(word)); }
		void Sync(uint8 mark) { bytes.insert(bytes.end(),{0x44,0x89,0x44,0x89,0x44,0x89}); previous=true; Byte(mark); }
		void Field(const Bytes& payload,uint8 mark=0xFB,bool good=true) { Sync(mark); for(uint8 b:payload) Byte(b); uint16 crc=ATComputeCRC16(ATAdvanceCRC16(0xCDB4,mark),payload.data(),uint32(payload.size())); if(!good) crc^=1; Byte(uint8(crc>>8)); Byte(uint8(crc)); }
		void Sector(uint8 track,uint8 sector,const Bytes& payload,bool good=true) { Sync(0xFE); const uint8 h[]={track,0,sector,1}; for(uint8 b:h) Byte(b); const uint16 crc=ATComputeCRC16(0xB230,h,4); Byte(uint8(crc>>8)); Byte(uint8(crc)); for(uint32 i=0;i<22;++i) Byte(0x4E); Field(payload,0xFB,good); for(uint32 i=0;i<8;++i) Byte(0x4E); }
		Bytes bytes; bool previous=false;
	};
}
#endif
