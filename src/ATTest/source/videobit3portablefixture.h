// Full Bit 3 card behind the production CPU, memory, schedulers and video manager.
#ifndef f_ATTEST_VIDEOBIT3PORTABLEFIXTURE_H
#define f_ATTEST_VIDEOBIT3PORTABLEFIXTURE_H

#include <cmath>
#include <bit3.h>
#include <firmwaremanager.h>
#include <videomanager.h>
#include "devicemanagerportablefixture.h"
#include "hostdeviceportablefixture.h"
#include "maincpuportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefBit3FullView;
namespace VideoBit3Portable {
using Bytes = std::vector<uint8>;
inline bool Near(float a, float b, float tolerance = 0.01f) { return std::fabs(a-b) < tolerance; }
inline uint8 Reverse(uint8 value) {
	uint8 result = 0;
	for(unsigned bit = 0; bit < 8; ++bit) result |= ((value >> bit) & 1) << (7-bit);
	return result;
}
inline uint8 Glyph(uint8 code, unsigned row) { return uint8((code*29U+row*37U)^(0x81U >> (row&7))); }

struct Machine {
	explicit Machine(bool zeroCharset = false) : core(std::make_unique<MainCPUPortableFixture>()) {
		rom.resize(4096); charset.resize(2048);
		for(unsigned i = 0; i < rom.size(); ++i) rom[i] = uint8((i>>8)*19 + i*13 + 0x37);
		for(unsigned c = 0; c < 128; ++c) for(unsigned y = 0; y < 16; ++y) charset[c*16+y] = zeroCharset ? 0 : Glyph(uint8(c), y);
		SaveROMs(); AddFirmware(L"Bit3.ROM", kATFirmwareType_Bit3Firmware); AddFirmware(L"Bit3Charset.ROM", kATFirmwareType_Bit3Charset);
		manager.Init(); manager.RegisterService<IATDeviceVideoManager>(&video);
		manager.AddInitCallback([this](IATDevice& d) {
			static_cast<IATDeviceMemMap *>(d.AsInterface(IATDeviceMemMap::kTypeID))->InitMemMap(&core->mMemory);
			static_cast<IATDeviceFirmware *>(d.AsInterface(IATDeviceFirmware::kTypeID))->InitFirmware(&firmware);
			static_cast<IATDeviceScheduling *>(d.AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(&core->mFastScheduler, &core->mSlowScheduler);
		});
		device = static_cast<ATDeviceBit3FullView *>(manager.AddDevice(&g_ATDeviceDefBit3FullView, ATPropertySet()));
	}
	~Machine() { Stop(); }
	void Stop() { if(device && !closed) { manager.RemoveAllDevices(true); closed = true; } }
	void SaveROMs() { files.Write(L"Bit3.ROM", rom); files.Write(L"Bit3Charset.ROM", charset); }
	void AddFirmware(const wchar_t *path, ATFirmwareType type) {
		ATFirmwareInfo info {}; info.mPath = files.File(path); info.mName = L"Portable Bit 3 test ROM"; info.mType = type;
		firmware.AddFirmware(info); firmware.SetDefaultFirmware(type, ATGetFirmwareIdFromPath(info.mPath.c_str()));
	}
	bool Reload() { SaveROMs(); return device->ReloadFirmware(); }
	void Write(uint16 a, uint8 v) { core->mMemory.WriteByte(a,v); }
	uint8 Read(uint16 a) { return core->mMemory.ReadByte(a); }
	uint8 DebugRead(uint16 a) { return core->mMemory.DebugReadByte(a); }
	void Control(uint8 v = 0x18) { Write(0xD508, v); }
	void Reg(uint8 index, uint8 value) { Write(0xD580, index); Write(0xD581, value); }
	void Address(uint16 address) { Reg(18, uint8(address>>8)); Reg(19, uint8(address)); }
	void VRAM(uint16 address, uint8 value) { Address(address); Write(0xD585, value); }
	void Base(uint16 address) { Reg(12, uint8(address>>8)); Reg(13, uint8(address)); }
	void Cursor(uint16 address, uint8 first, uint8 last) { Reg(14, uint8(address>>8)); Reg(15, uint8(address)); Reg(10, first); Reg(11, last); device->Tick(0); }
	void Configure(bool pal = false, uint8 columns = 80, uint8 rows = 24, uint8 height = 10) {
		Reg(0,113); Reg(1,columns); Reg(2,96); Reg(3,8); Reg(4,pal ? 30 : 25); Reg(5,2); Reg(6,rows); Reg(7,pal ? 28 : 24); Reg(8,0x80); Reg(9,height-1); Reg(10,0x20); Base(0); Control(); device->Tick(0);
	}
	void Advance(uint32 cycles) { while(cycles--) ATSCHEDULER_ADVANCE(&core->mFastScheduler); }
	void Reset() { device->ColdReset(); }
	const VDPixmap& Frame() { device->UpdateFrame(); return device->GetFrameBuffer(); }
	uint8 FrameByte(unsigned col, unsigned line) { return Frame().GetPixelRow<uint8>(int(line))[col]; }
	uint8 Expected(uint8 code, unsigned row) const {
		const uint8 glyph = Reverse(charset[(code&0x7F)*16+(row&15)]);
		return code&0x80 ? uint8(~glyph) : glyph;
	}
	DeviceManagerPortable::Registry registry;
	HostDevicePortable::Sandbox files;
	ATFirmwareManager firmware;
	std::unique_ptr<MainCPUPortableFixture> core;
	ATVideoManager video;
	ATDeviceManager manager;
	vdrefptr<ATDeviceBit3FullView> device;
	Bytes rom, charset;
	bool closed = false;
};
}
#endif
