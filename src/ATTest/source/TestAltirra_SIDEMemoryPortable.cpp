#include <at/attest/portabletest.h>
#include "sideportablefixture.h"
using namespace SIDEPortable;
bool ATTestAltirraSIDESDXBanks(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2); f.device->SetSDXEnabled(true); for(unsigned bank=0;bank<64;++bank) { f.SDX(uint8(bank)); for(unsigned off:{0U,0x123U,0x1FFFU}) AT_PORTABLE_TEST_ASSERT(context,f.Read(uint16(0xA000+off))==Machine::Pattern(bank*8192+off)); if(v2) AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD5E1)==bank); } } return true;
}
bool ATTestAltirraSIDETopBanks(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2); for(unsigned bank=0;bank<64;++bank) { f.Top(uint8(bank^0x20)); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA123)==Machine::Pattern(bank*8192+0x123) && f.Read(0x8123)==0xEA); if(v2) AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD5E4)==uint8(bank^0x20)); } } return true;
}
bool ATTestAltirraSIDE16KBanks(ATPortableTestContext& context) {
	Machine f; for(unsigned pair=0;pair<32;++pair) for(unsigned lsb:{0U,1U}) { f.Top(uint8(((pair*2+lsb)^0x20)|0x40)); for(unsigned off:{0U,0x123U,0x1FFFU}) AT_PORTABLE_TEST_ASSERT(context,f.Read(uint16(0x8000+off))==Machine::Pattern(pair*16384+off) && f.Read(uint16(0xA000+off))==Machine::Pattern(pair*16384+8192+off)); } return true;
}
bool ATTestAltirraSIDEBankPriority(ATPortableTestContext& context) {
	struct Case { bool sdx; uint8 sb,tb; int left,right; }; const Case cases[]={{true,0,0,0,-1},{true,0x80,0,32,-1},{true,0xC0,0,-1,-1},{false,0xC0,0,32,-1},{true,0x40,0,0,-1},{false,0,0x80,-1,-1},{true,0x80,0xC0,-1,32},{true,0,0x40,0,-1},{true,0x80,0x40,33,32}};
	for(const auto& c:cases) { Machine f; f.device->SetSDXEnabled(c.sdx); f.SDX(c.sb); f.Top(c.tb); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==(c.left<0 ? 0xEA : Machine::Pattern(unsigned(c.left)*8192)) && f.Read(0x8000)==(c.right<0 ? 0xEA : Machine::Pattern(unsigned(c.right)*8192)) && f.port.IsLeftMapped()==(c.left>=0)); } return true;
}
bool ATTestAltirraSIDESwitchSense(ATPortableTestContext& context) {
	Machine f; f.Top(0x80); AT_PORTABLE_TEST_ASSERT(context,!f.port.IsLeftMapped()); f.device->SetSDXEnabled(true); AT_PORTABLE_TEST_ASSERT(context,f.port.IsLeftMapped() && f.Read(0xA000)==Machine::Pattern(0)); f.device->SetSDXEnabled(false); AT_PORTABLE_TEST_ASSERT(context,!f.port.IsLeftMapped() && f.Read(0xA000)==0xEA); return true;
}
bool ATTestAltirraSIDEButtons(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.device->GetSupportedButtons()==((1U<<kATDeviceButton_CartridgeResetBank)|(1U<<kATDeviceButton_CartridgeSwitch))); f.device->ActivateButton(kATDeviceButton_CartridgeSwitch,true); AT_PORTABLE_TEST_ASSERT(context,f.device->IsButtonDepressed(kATDeviceButton_CartridgeSwitch)); f.SDX(17); f.device->ActivateButton(kATDeviceButton_CartridgeResetBank,true); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==Machine::Pattern(0)); f.SDX(19); f.device->ActivateButton(kATDeviceButton_CartridgeResetBank,false); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==Machine::Pattern(19*8192)); f.device->ActivateButton(kATDeviceButton_CartridgeSwitch,false); AT_PORTABLE_TEST_ASSERT(context,!f.device->IsButtonDepressed(kATDeviceButton_CartridgeSwitch)); return true;
}
bool ATTestAltirraSIDECartridgeGates(ATPortableTestContext& context) {
	Machine f; f.Top(0x40); f.port.EnableCarts(false,true,true); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==0xEA && f.Read(0x8000)==Machine::Pattern(32*8192)); f.Unlock(0x90,true); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==0xEA && f.Read(0x8000)==1); f.port.EnableCarts(true,false,true); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==1 && f.Read(0x8000)==0xEA); f.port.EnableCarts(true,true,false); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD5FC)==0xEA); return true;
}
bool ATTestAltirraSIDEFlashID(ATPortableTestContext& context) {
	for(bool v2:{false,true}) for(bool right:{false,true}) { if(!v2 && right) continue; Machine f(v2); f.Unlock(0x90,right); AT_PORTABLE_TEST_ASSERT(context,f.Read(right ? 0x8000 : 0xA000)==1 && f.Read(right ? 0x8001 : 0xA001)==0xA4); f.FlashWrite(0,0xF0,right); AT_PORTABLE_TEST_ASSERT(context,f.Read(right ? 0x8000 : 0xA000)==Machine::Pattern(0)); } return true;
}
bool ATTestAltirraSIDEFlashProgram(ATPortableTestContext& context) {
	for(bool v2:{false,true}) for(bool right:{false,true}) { if(!v2 && right) continue; Machine f(v2); const unsigned a=0x18456; f.Program(a,0x37,right); AT_PORTABLE_TEST_ASSERT(context,f.Read(uint16((right ? 0x8000 : 0xA000)+(a&8191)))==(Machine::Pattern(a)&0x37) && f.device->IsWritableFirmwareDirty(0) && f.indicators.mWrites>0); } return true;
}
bool ATTestAltirraSIDEFlashEraseDebug(ATPortableTestContext& context) {
	for(bool right:{false,true}) { Machine f; f.Unlock(0x80,right); f.FlashWrite(0x555,0xAA,right); f.FlashWrite(0x2AA,0x55,right); f.FlashWrite(0x10456,0x30,right); const uint16 base=right ? 0x8000 : 0xA000; const auto debug=f.Debug(base); AT_PORTABLE_TEST_ASSERT(context,f.Debug(base)==debug && f.Debug(base)==debug); const auto a=f.Read(base),b=f.Read(base); AT_PORTABLE_TEST_ASSERT(context,(a^b)==0x44); f.Tick(144); AT_PORTABLE_TEST_ASSERT(context,f.Read(base)==0xFF); f.FlashWrite(0,0xF0,right); AT_PORTABLE_TEST_ASSERT(context,f.Read(base)==Machine::Pattern(0)); } return true;
}
bool ATTestAltirraSIDEFlashReset(ATPortableTestContext& context) {
	Machine f; f.Unlock(0x90); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==1); f.device->ColdReset(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==Machine::Pattern(0)); return true;
}
bool ATTestAltirraSIDEFirmware(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2); AT_PORTABLE_TEST_ASSERT(context,f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::OK && !f.device->ReloadFirmware()); f.rom[32*8192+0x123]^=0xA6; f.InstallROM(); AT_PORTABLE_TEST_ASSERT(context,f.device->ReloadFirmware() && f.Read(0xA123)==f.rom[32*8192+0x123] && !f.device->ReloadFirmware()); } return true;
}
bool ATTestAltirraSIDEFirmwareSave(ATPortableTestContext& context) {
	Machine f; f.Program(0x123,0x37); VDMemoryBufferStream invalid; f.device->SaveWritableFirmware(1,invalid); AT_PORTABLE_TEST_ASSERT(context,invalid.GetBuffer().empty() && f.device->IsWritableFirmwareDirty(0) && !f.device->GetWritableFirmwareDesc(1)); VDMemoryBufferStream output; f.device->SaveWritableFirmware(0,output); AT_PORTABLE_TEST_ASSERT(context,output.GetBuffer().size()==0x80000 && output.GetBuffer()[0x123]==(Machine::Pattern(0x123)&0x37) && !f.device->IsWritableFirmwareDirty(0)); return true;
}
bool ATTestAltirraSIDENoIndicators(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2,true,false,false); AT_PORTABLE_TEST_ASSERT(context,f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::Missing); f.Disk(); f.Ready(); f.Format8(); f.LBA(1); f.Command(0x20); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(0x37,1)); f.Program(0x123,0x37); AT_PORTABLE_TEST_ASSERT(context,f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::OK && f.Read(0xA123)==0x37); } return true;
}
bool ATTestAltirraSIDERegisterDecode(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2); f.Write(0xD5DF,0xA6); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD5DF)==0xA6); f.SDX(0x2A); AT_PORTABLE_TEST_ASSERT(context,f.Read(v2 ? 0xD5E0 : 0xD5E1)==0xEA); f.Write(v2 ? 0xD5E0 : 0xD5E1,0x11); f.device->SetSDXEnabled(true); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==Machine::Pattern(0x2A*8192)); } return true;
}
