#include <at/attest/portabletest.h>
#include "myideportablefixture.h"
using namespace MyIDEPortable;
bool ATTestAltirraMyIDEROMBanks(ATPortableTestContext& context) {
	for(unsigned model:{2U,3U}) { Machine f(model); f.Control(0); for(unsigned bank=0;bank<64;++bank) { f.Page(false,uint8(bank)); f.Page(true,uint8(63-bank)); for(unsigned off:{0U,0x123U,0x1FFFU}) AT_PORTABLE_TEST_ASSERT(context,f.Read(uint16(0xA000+off))==Machine::Pattern(bank*8192+off) && f.Read(uint16(0x8000+off))==Machine::Pattern((63-bank)*8192+off)); } } return true;
}
bool ATTestAltirraMyIDERAMBanks(ATPortableTestContext& context) {
	Machine f; f.Control(0x50); for(unsigned bank=0;bank<64;++bank) { f.Page(false,uint8(bank)); f.Page(true,uint8(bank)); f.Write(0xA123,uint8(bank*3)); f.Write(0x8124,uint8(bank*7)); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x8123)==uint8(bank*3) && f.Read(0xA124)==uint8(bank*7)); }
	for(unsigned bank=0;bank<64;++bank) { f.Page(false,uint8(bank)); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA123)==uint8(bank*3) && f.Read(0xA124)==uint8(bank*7)); } return true;
}
bool ATTestAltirraMyIDERAMReadOnly(ATPortableTestContext& context) {
	Machine f; f.Control(0x50); f.Write(0xA100,0xA6); f.Control(0xA0); f.Write(0xA100,0x37); f.Write(0x8100,0x59); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA100)==0xA6 && f.Read(0x8100)==0xA6); f.Control(0x50); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA100)==0xA6); return true;
}
bool ATTestAltirraMyIDEWindowDisable(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.port.IsLeftMapped()); f.Control(0xF0); AT_PORTABLE_TEST_ASSERT(context,!f.port.IsLeftMapped() && f.Read(0xA123)==0xEA && f.Read(0x8123)==0xEA); f.Control(0); AT_PORTABLE_TEST_ASSERT(context,f.port.IsLeftMapped() && f.Read(0xA123)==Machine::Pattern(0x123)); return true;
}
bool ATTestAltirraMyIDEKeyholeRAM(ATPortableTestContext& context) {
	Machine f; f.Control(0x70); for(unsigned page=0;page<4096;++page) { f.Key(page); f.Write(0xD580,uint8(page)); f.Write(0xD5FF,uint8(page>>8)); }
	for(unsigned page=0;page<4096;++page) { f.Key(page); f.Page(false,uint8(page>>6)); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD580)==uint8(page) && f.Read(0xD5FF)==uint8(page>>8) && f.Read(uint16(0xA000+(page&63)*128))==uint8(page)); } return true;
}
bool ATTestAltirraMyIDEKeyholeModes(ATPortableTestContext& context) {
	Machine f; f.Key(0xABC); f.Write(0xD581,0xA6); f.Control(0x34); f.Write(0xD581,0x37); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD581)==0xA6); f.Control(0x3C); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD581)==0xEA); f.Write(0xD581,0x59); f.Control(0x30); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD581)==0xA6); f.Control(0x38); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD581)==Machine::Pattern(0xABC*128+1)); return true;
}
bool ATTestAltirraMyIDECartridgeGates(ATPortableTestContext& context) {
	Machine f; f.Control(0); f.port.EnableCarts(false,true,true); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==0xEA && f.Read(0x8000)==Machine::Pattern(0)); f.Unlock(0x90,1); f.Page(true,0);
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==0xEA && f.Read(0x8000)==1); f.port.EnableCarts(true,false,true); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==1 && f.Read(0x8000)==0xEA); f.port.EnableCarts(true,true,false); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD508)==0xEA); f.port.EnableCarts(true,true,true); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD508)==0x1F); return true;
}
bool ATTestAltirraMyIDEFlashID(ATPortableTestContext& context) {
	for(unsigned route:{0U,1U,2U}) { Machine f; f.Control(8); f.Unlock(0x90,route); f.Page(false,0); f.Page(true,0); f.Key(0); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==1 && f.Read(0x8000)==1 && f.Read(0xD580)==1 && f.Read(0xA001)==0xA4); f.FlashWrite(0,0xF0,route); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==Machine::Pattern(0) && f.Read(0x8000)==Machine::Pattern(0)); } return true;
}
bool ATTestAltirraMyIDEFlashProgram(ATPortableTestContext& context) {
	for(unsigned route:{0U,1U,2U}) { Machine f; f.Control(8); const unsigned a=0x18456; f.Program(a,0x37,route); f.Page(false,uint8(a>>13)); f.Page(true,uint8(a>>13)); f.Key(a>>7); const uint8 expected=Machine::Pattern(a)&0x37;
		AT_PORTABLE_TEST_ASSERT(context,f.Read(uint16(0xA000+(a&8191)))==expected && f.Read(uint16(0x8000+(a&8191)))==expected && f.Read(uint16(0xD580+(a&127)))==expected && f.device->IsWritableFirmwareDirty(0) && f.indicators.mWrites>0);
	} return true;
}
bool ATTestAltirraMyIDEFlashDebugPoll(ATPortableTestContext& context) {
	Machine f; f.Control(8); f.Unlock(0x80,2); f.Unlock(0x30,2); f.Key(0); const auto a=f.Debug(0xD580); AT_PORTABLE_TEST_ASSERT(context,f.Debug(0xD580)==a && f.Debug(0xD580)==a); const auto b=f.Read(0xD580),c=f.Read(0xD580); AT_PORTABLE_TEST_ASSERT(context,(b^c)==0x44); f.Tick(144); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD580)==0xFF); return true;
}
bool ATTestAltirraMyIDEFlashReset(ATPortableTestContext& context) {
	Machine f; f.Control(0); f.Unlock(0x90); f.Page(false,0); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==1); f.device->ColdReset(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==Machine::Pattern(0) && f.Read(0x8000)==0xEA); return true;
}
bool ATTestAltirraMyIDEFirmware(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::OK && !f.device->ReloadFirmware()); f.rom[0x123]^=0xA6; f.InstallROM(); AT_PORTABLE_TEST_ASSERT(context,f.device->ReloadFirmware() && f.Read(0xA123)==f.rom[0x123] && !f.device->ReloadFirmware());
	Machine missing(3,true,true,false); AT_PORTABLE_TEST_ASSERT(context,missing.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::Missing); missing.Control(0x30); missing.Program(0x123,0xA6); AT_PORTABLE_TEST_ASSERT(context,missing.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::OK && missing.Read(0xA123)==0xA6); return true;
}
bool ATTestAltirraMyIDEFirmwareSave(ATPortableTestContext& context) {
	Machine f; f.Program(0x123,0x37); VDMemoryBufferStream invalid; f.device->SaveWritableFirmware(1,invalid); AT_PORTABLE_TEST_ASSERT(context,invalid.GetBuffer().empty() && f.device->IsWritableFirmwareDirty(0) && !f.device->GetWritableFirmwareDesc(1));
	VDMemoryBufferStream output; f.device->SaveWritableFirmware(0,output); AT_PORTABLE_TEST_ASSERT(context,output.GetBuffer().size()==0x80000 && output.GetBuffer()[0x123]==(Machine::Pattern(0x123)&0x37) && !f.device->IsWritableFirmwareDirty(0));
	Machine old(0); VDMemoryBufferStream none; old.device->SaveWritableFirmware(0,none); AT_PORTABLE_TEST_ASSERT(context,none.GetBuffer().empty() && !old.device->GetWritableFirmwareDesc(0)); return true;
}
bool ATTestAltirraMyIDENoIndicators(ATPortableTestContext& context) {
	Machine f(3,true,false); f.Disk(); f.Power(); f.Format8(); f.LBA(1); f.Command(0x20); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(0x37,1)); f.Program(0x123,0x37); AT_PORTABLE_TEST_ASSERT(context,f.device->IsWritableFirmwareDirty(0)); return true;
}
