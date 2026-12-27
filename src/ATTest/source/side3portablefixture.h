// Production SIDE3 on the real memory manager, cartridge bus and schedulers.
#ifndef f_ATTEST_SIDE3PORTABLEFIXTURE_H
#define f_ATTEST_SIDE3PORTABLEFIXTURE_H
#include <side3.h>
#include <firmwaremanager.h>
#include <at/atcore/crc.h>
#include "ideportablefixture.h"
#include "maincpuportablefixture.h"
#include "cartridgeportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefSIDE3;

namespace SIDE3Portable {
using Bytes = std::vector<uint8>;
struct Machine {
	explicit Machine(const ATPropertySet& settings = {}) : core(std::make_unique<MainCPUPortableFixture>()) {
		manager.Init();
		manager.AddInitCallback([this](IATDevice& d) {
			static_cast<IATDeviceMemMap *>(d.AsInterface(IATDeviceMemMap::kTypeID))->InitMemMap(&core->mMemory);
			static_cast<IATDeviceScheduling *>(d.AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(&core->mFastScheduler, &core->mSlowScheduler);
			static_cast<IATDeviceFirmware *>(d.AsInterface(IATDeviceFirmware::kTypeID))->InitFirmware(&firmware);
			static_cast<IATDeviceIndicators *>(d.AsInterface(IATDeviceIndicators::kTypeID))->InitIndicators(&indicators);
			static_cast<IATDeviceCartridge *>(d.AsInterface(IATDeviceCartridge::kTypeID))->InitCartridge(&port);
		});
		device = static_cast<ATSIDE3Emulator *>(manager.AddDevice(&g_ATDeviceDefSIDE3, settings));
	}
	~Machine() { manager.RemoveAllDevices(true); device = nullptr; }
	void Tick(uint32 count) { while (count--) ATSCHEDULER_ADVANCE(&core->mFastScheduler); }
	uint8 Read(uint16 address) { return core->mMemory.ReadByte(address); }
	void Write(uint16 address, uint8 value) { core->mMemory.WriteByte(address, value); }
	uint8 Reg(uint8 index) { return Read(uint16(0xD5F0 + index)); }
	void Reg(uint8 index, uint8 value) { Write(uint16(0xD5F0 + index), value); }
	void Mode(uint8 mode) { Reg(12, mode); }
	void RAM() { Mode(0); Reg(11, 0); Reg(10, 3); }
	uint8 SPI(uint8 byte) { Reg(4, byte); Tick(32); return Reg(4); }
	uint8 SDCommand(uint8 command, uint32 argument = 0) {
		const uint8 frame[5] {uint8(0x40 | command), uint8(argument >> 24), uint8(argument >> 16), uint8(argument >> 8), uint8(argument)};
		uint8 crc = 0;
		for (uint8 byte : frame) { SPI(byte); crc = ATAdvanceCRC7(crc, byte); }
		SPI(crc | 1);
		for (unsigned count = 0; count < 16; ++count) {
			const uint8 reply = SPI(0xFF);
			if (reply != 0xFF) return reply;
		}
		return 0xFF;
	}
	bool StartSD() { Mode(0); Reg(3, 0xB1); return SDCommand(0) == 1 && SDCommand(55) == 0 && SDCommand(41, 0x40000000) == 0; }
	void RTCSelect() { Mode(0); Reg(3, 0x10); Reg(3, 0x14); }
	vdrefptr<ATIDEVHDImage> Disk(bool readOnly = false) {
		vdrefptr<ATIDEVHDImage> disk {new ATIDEVHDImage};
		disk->InitNew(files.File(L"side3.vhd").c_str(), 4, 8, 1024, false, nullptr);
		Bytes bytes(512);
		for (uint32 sector : {3U, 4U, 1022U, 1023U}) {
			for (size_t i = 0; i < bytes.size(); ++i) bytes[i] = Pattern(sector, i);
			disk->WriteSectors(bytes.data(), sector, 1);
		}
		disk->Flush(); disk->Shutdown();
		disk->Init(files.File(L"side3.vhd").c_str(), !readOnly, true);
		device->AddChildDevice(disk);
		return disk;
	}
	static uint8 Pattern(uint32 sector, size_t byte) { return uint8(byte * 13 + 0x37 + (sector - 3)); }
	void DMA(uint32 source, uint32 destination, uint16 count, uint8 andMask = 0xFF, uint8 xorMask = 0, uint8 mode = 0x20) {
		Mode(1);
		Reg(1, uint8(source >> 8)); Reg(2, uint8(source));
		Reg(3, uint8(destination >> 16)); Reg(4, uint8(destination >> 8)); Reg(5, uint8(destination));
		Reg(6, uint8((count - 1) >> 8)); Reg(7, uint8(count - 1));
		Reg(8, 1); Reg(9, 1); Reg(10, andMask); Reg(11, xorMask);
		Reg(0, uint8(0x80 | mode | (source >> 16)));
	}
	DeviceManagerPortable::Registry registry;
	HostDevicePortable::Sandbox files;
	std::unique_ptr<MainCPUPortableFixture> core;
	ATFirmwareManager firmware;
	ATCartridgePort port;
	CartridgeIndicatorProbe indicators;
	ATDeviceManager manager;
	vdrefptr<ATSIDE3Emulator> device;
};
}
#endif
