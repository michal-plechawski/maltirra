// Full 1090 card behind the production CPU, memory, PBI and video managers.
#ifndef f_ATTEST_VIDEO1090PORTABLEFIXTURE_H
#define f_ATTEST_VIDEO1090PORTABLEFIXTURE_H
#include <cmath>
#include <1090.h>
#include <firmwaremanager.h>
#include <irqcontroller.h>
#include <pbi.h>
#include <videomanager.h>
#include "devicemanagerportablefixture.h"
#include "hostdeviceportablefixture.h"
#include "maincpuportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDef1090;
namespace Video1090Portable {

using Bytes=std::vector<uint8>;
inline bool Near(float a,float b,float tolerance=0.01f) { return std::fabs(a-b)<tolerance; }
inline uint8 Glyph(uint8 code,unsigned row) { return uint8((code*29U+row*37U)^(0x81U>>row)); }
inline uint8 ATASCII(uint8 code) {
	const unsigned character=code&0x7F;
	const unsigned translated=character<64 ? character+32 : character<96 ? character-64 : character;
	return uint8((code&0x80)|translated);
}

struct Machine {
	explicit Machine(bool zeroCharset=false) : core(std::make_unique<MainCPUPortableFixture>()) {
		rom.resize(2048); charset.resize(2048);
		for(unsigned i=0;i<2048;++i) rom[i]=uint8(i*13+0x37);
		for(unsigned c=0;c<256;++c) for(unsigned y=0;y<8;++y) charset[c*8+y]=zeroCharset ? 0 : Glyph(uint8(c),y);
		SaveROMs(); AddFirmware(L"1090.ROM",kATFirmwareType_1090Firmware); AddFirmware(L"1090Charset.ROM",kATFirmwareType_1090Charset);
		irq.Init(&core->mCPU); pbi.Init(&core->mMemory,&irq);
		manager.Init(); manager.RegisterService<IATDeviceVideoManager>(&video);
		manager.AddInitCallback([this](IATDevice& d) {
			static_cast<IATDeviceMemMap *>(d.AsInterface(IATDeviceMemMap::kTypeID))->InitMemMap(&core->mMemory);
			static_cast<IATDeviceFirmware *>(d.AsInterface(IATDeviceFirmware::kTypeID))->InitFirmware(&firmware);
			static_cast<IATDevicePBIConnection *>(d.AsInterface(IATDevicePBIConnection::kTypeID))->InitPBI(&pbi);
		});
		device=static_cast<ATDevice1090 *>(manager.AddDevice(&g_ATDeviceDef1090,ATPropertySet()));
	}
	~Machine() { Stop(); pbi.Shutdown(); }
	void Stop() { if(device && !closed) { manager.RemoveAllDevices(true); closed=true; } }
	void SaveROMs() { files.Write(L"1090.ROM",rom); files.Write(L"1090Charset.ROM",charset); }
	void AddFirmware(const wchar_t *path,ATFirmwareType type) {
		ATFirmwareInfo info {}; info.mPath=files.File(path); info.mName=L"Portable 1090 test ROM"; info.mType=type;
		firmware.AddFirmware(info); firmware.SetDefaultFirmware(type,ATGetFirmwareIdFromPath(info.mPath.c_str()));
	}
	bool Reload() { SaveROMs(); return device->ReloadFirmware(); }
	void Write(uint16 a,uint8 v) { core->mMemory.WriteByte(a,v); }
	uint8 Read(uint16 a) { return core->mMemory.ReadByte(a); }
	uint8 DebugRead(uint16 a) { return core->mMemory.DebugReadByte(a); }
	void Select(bool enable=true) { Write(0xD1FF,enable ? 2 : 0); }
	void Reg(uint8 index,uint8 value) { Write(0xD1FA,index); Write(0xD1FB,value); }
	void Bank(uint16 address) { aperture=address&0xF800; Write(0xD1FC,uint8(address>>8)); }
	void VRAM(uint16 offset,uint8 value) { Write(uint16(aperture+(offset&0x7FF)),value); }
	void Base(uint16 address) { Reg(12,uint8(address>>8)); Reg(13,uint8(address)); }
	void Cursor(uint16 address,uint8 first,uint8 last) { Reg(14,uint8(address>>8)); Reg(15,uint8(address)); Reg(10,first); Reg(11,last); device->Tick(0); }
	void Configure(bool pal=false) {
		Reg(0,113); Reg(1,80); Reg(2,96); Reg(3,8); Reg(4,pal ? 38 : 31); Reg(5,pal ? 0 : 6); Reg(6,24); Reg(7,pal ? 36 : 29); Reg(8,0); Reg(9,7); Reg(10,0x20); Base(0); device->Tick(0);
	}
	void Reset() { pbi.ColdReset(); device->ColdReset(); aperture=0; }
	const VDPixmap& Frame() { device->UpdateFrame(); return device->GetFrameBuffer(); }
	uint8 FrameByte(unsigned col,unsigned line) { return Frame().GetPixelRow<uint8>(int(line))[col]; }
	DeviceManagerPortable::Registry registry;
	HostDevicePortable::Sandbox files;
	ATFirmwareManager firmware;
	std::unique_ptr<MainCPUPortableFixture> core;
	ATIRQController irq;
	ATPBIManager pbi;
	ATVideoManager video;
	ATDeviceManager manager;
	vdrefptr<ATDevice1090> device;
	Bytes rom,charset;
	uint16 aperture=0;
	bool closed=false;
};
}
#endif
