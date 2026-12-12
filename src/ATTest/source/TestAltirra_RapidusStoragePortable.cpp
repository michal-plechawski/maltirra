#include <at/attest/portabletest.h>
#include "rapidusportablefixture.h"
using namespace RapidusPortable;
bool ATTestAltirraRapidusFlashHighRead(ATPortableTestContext& context) {
	Machine f; for(unsigned a=0;a<512*1024;a+=257) AT_PORTABLE_TEST_ASSERT(context,f.Read(0xF00000+a)==f.flash[a] && f.Debug(0xF00000+a)==f.flash[a]); return true;
}
bool ATTestAltirraRapidusFlashID(ATPortableTestContext& context) {
	Machine f; f.Unlock(0x90); for(unsigned i=0;i<3;++i) AT_PORTABLE_TEST_ASSERT(context,f.Read(0xF00000)==0xBF && f.Debug(0xF00001)==0xB7 && f.Read(0xF70001)==0xB7);
	f.FlashWrite(0,0xF0); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xF00000)==f.flash[0] && f.Read(0xF00001)==f.flash[1] && !f.device->IsWritableFirmwareDirty(3)); return true;
}
bool ATTestAltirraRapidusFlashLowID(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Unlock(0x90,true); f.Write(0xD190,0x10);
	for(unsigned i=0;i<3;++i) AT_PORTABLE_TEST_ASSERT(context,f.Read(0x4000)==0xBF && f.Debug(0x4001)==0xB7 && f.core->mMemory.AnticReadByte(0x4000)==0xBF);
	f.FlashWrite(0,0xF0,true); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x4000)==f.flash[0x40000]); return true;
}
bool ATTestAltirraRapidusFlashCrossWindow(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Write(0xD190,0x10); f.Unlock(0x90);
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0x4000)==0xBF && f.Read(0xF00001)==0xB7); f.FlashWrite(0,0xF0,true);
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0xF00000)==f.flash[0] && f.Read(0x4000)==f.flash[0x40000]);
	f.Unlock(0x90,true); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xF00000)==0xBF); f.FlashWrite(0,0xF0); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x4000)==f.flash[0x44000]); return true;
}
bool ATTestAltirraRapidusFlashHighProgram(ATPortableTestContext& context) {
	Machine f; for(unsigned a:{0U,0xC000U,0x1D800U,0x7FFFFU}) { const auto v=uint8(f.flash[a]&0xA6); f.Program(a,0xA6); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xF00000+a)==v); }
	f.Select(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD800)==uint8(f.flash[0x1D800]&0xA6) && f.indicators.mWrites==4 && f.device->IsWritableFirmwareDirty(3)); return true;
}
bool ATTestAltirraRapidusFlashLowProgram(ATPortableTestContext& context) {
	Machine f; f.Select(); for(unsigned a:{0U,0x3FFFU,0x3FFFFU}) { f.Program(a,0x59,true); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x4000+(a&0x3FFF))==uint8(f.flash[0x40000+a]&0x59) && f.Read(0xF40000+a)==uint8(f.flash[0x40000+a]&0x59)); }
	AT_PORTABLE_TEST_ASSERT(context,f.device->IsWritableFirmwareDirty(3) && f.indicators.mWrites==3); return true;
}
bool ATTestAltirraRapidusFlashErase(ATPortableTestContext& context) {
	Machine f; f.Unlock(0x80); f.FlashWrite(0x5555,0xAA); f.FlashWrite(0x2AAA,0x55); f.FlashWrite(0x12001,0x30);
	for(unsigned i=0;i<0x1000;++i) AT_PORTABLE_TEST_ASSERT(context,f.Read(0xF12000+i)==0xFF);
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0xF11000)==f.flash[0x11000] && f.Read(0xF13000)==f.flash[0x13000]);
	f.Unlock(0x80); f.FlashWrite(0x5555,0xAA); f.FlashWrite(0x2AAA,0x55); f.FlashWrite(0x5555,0x10);
	for(unsigned a=0;a<512*1024;a+=257) AT_PORTABLE_TEST_ASSERT(context,f.Read(0xF00000+a)==0xFF); return true;
}
bool ATTestAltirraRapidusFirmwareDirty(ATPortableTestContext& context) {
	Machine f; f.Write(0xF01234,0); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xF01234)==f.flash[0x1234] && !f.device->IsWritableFirmwareDirty(3));
	f.Program(0x1234,0); AT_PORTABLE_TEST_ASSERT(context,f.device->IsWritableFirmwareDirty(3) && !f.device->IsWritableFirmwareDirty(4));
	f.SavedFirmware(4); AT_PORTABLE_TEST_ASSERT(context,f.device->IsWritableFirmwareDirty(3)); const auto saved=f.SavedFirmware(3); AT_PORTABLE_TEST_ASSERT(context,saved[0x1234]==0 && !f.device->IsWritableFirmwareDirty(3));
	f.Program(0x1235,0); AT_PORTABLE_TEST_ASSERT(context,f.device->ReloadFirmware() && !f.device->IsWritableFirmwareDirty(3) && f.Read(0xF01234)==f.flash[0x1234]); return true;
}
bool ATTestAltirraRapidusNoIndicators(ATPortableTestContext& context) {
	Machine f(0,0,false); f.Program(0x7FFFF,0xA6); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xF7FFFF)==0xA6 && f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::OK); return true;
}
bool ATTestAltirraRapidusEEPROMReadWrite(ATPortableTestContext& context) {
	Machine f; f.EEPROMAddress(0x12); for(uint8 v:{uint8(0xA6),uint8(0x59),uint8(0x37)}) f.EEPROMWrite(v);
	f.EEPROMAddress(0x12); for(uint8 v:{uint8(0xA6),uint8(0x59),uint8(0x37)}) { AT_PORTABLE_TEST_ASSERT(context,f.EEPROMRead()==v && f.Debug(0xFF008C)==v && f.Reg(0x8E)==0); }
	f.Reg(0x83,0xFF); AT_PORTABLE_TEST_ASSERT(context,f.Reg(0x83)==3); return true;
}
bool ATTestAltirraRapidusEEPROMWrap(ATPortableTestContext& context) {
	Machine f; f.EEPROMAddress(0); for(unsigned i=0;i<256;++i) f.EEPROMWrite(uint8(i^0xA6));
	f.EEPROMAddress(0xFE); for(unsigned i=0;i<260;++i) AT_PORTABLE_TEST_ASSERT(context,f.EEPROMRead()==uint8(uint8(i+0xFE)^0xA6));
	f.EEPROMAddress(0xFF); f.EEPROMWrite(0x37); f.EEPROMWrite(0x59); f.EEPROMAddress(0xFF); AT_PORTABLE_TEST_ASSERT(context,f.EEPROMRead()==0x37 && f.EEPROMRead()==0x59); return true;
}
bool ATTestAltirraRapidusEEPROMIgnore(ATPortableTestContext& context) {
	Machine f; f.Reg(0x8C,0xA2); f.Reg(0x8D,0x14); f.EEPROMWrite(0); f.EEPROMWrite(0xA6); f.EEPROMAddress(0); AT_PORTABLE_TEST_ASSERT(context,f.EEPROMRead()==0);
	f.EEPROMAddress(3); f.EEPROMWrite(0x59); f.EEPROMAddress(3); AT_PORTABLE_TEST_ASSERT(context,f.EEPROMRead()==0x59); return true;
}
bool ATTestAltirraRapidusEEPROMPersistence(ATPortableTestContext& context) {
	Bytes original(256); for(unsigned i=0;i<256;++i) original[i]=uint8(i^0xA6); Machine f(512*1024,0x800,true,original);
	f.EEPROMAddress(0); for(auto v:original) AT_PORTABLE_TEST_ASSERT(context,f.EEPROMRead()==v);
	f.EEPROMAddress(0x13); f.EEPROMWrite(0x59); VDRegistryAppKey settings("RapidusPortableNVRAM"); f.manager.SaveSettings(settings);
	Bytes stored(256); AT_PORTABLE_TEST_ASSERT(context,settings.getBinaryLength("Rapidus EEPROM")==256 && settings.getBinary("Rapidus EEPROM",reinterpret_cast<char *>(stored.data()),256) && stored[0x13]==0x59 && stored[0x14]==original[0x14]);
	f.EEPROMAddress(0x13); f.EEPROMWrite(0x37); f.manager.LoadSettings(settings); f.EEPROMAddress(0x13); AT_PORTABLE_TEST_ASSERT(context,f.EEPROMRead()==0x59);
	f.Stop(); f.Start(); f.EEPROMAddress(0x13); AT_PORTABLE_TEST_ASSERT(context,f.EEPROMRead()==0x59); return true;
}
bool ATTestAltirraRapidusEEPROMReset(ATPortableTestContext& context) {
	Machine f; f.EEPROMAddress(0); f.EEPROMWrite(0xA6); f.device->WarmReset(); f.EEPROMWrite(0x59);
	f.EEPROMAddress(0); AT_PORTABLE_TEST_ASSERT(context,f.EEPROMRead()==0xA6); f.device->ColdReset(); f.EEPROMAddress(0); AT_PORTABLE_TEST_ASSERT(context,f.EEPROMRead()==0xA6); return true;
}
bool ATTestAltirraRapidusFlashColdReset(ATPortableTestContext& context) {
	Machine f; f.Program(0x1234,0); f.Unlock(0x90); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xF00000)==0xBF); f.device->ColdReset();
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0xF00000)==f.flash[0] && f.Read(0xF01234)==0 && f.device->IsWritableFirmwareDirty(3));
	f.Unlock(0xA0); f.device->ColdReset(); f.FlashWrite(0x1235,0); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xF01235)==f.flash[0x1235]); return true;
}
bool ATTestAltirraRapidusFirmwareEEPROM(ATPortableTestContext& context) {
	Machine f; f.UseBootstrap(); AT_PORTABLE_TEST_ASSERT(context,f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::OK && f.Read(0xF00000)=='R' && f.Read(0xF00001)=='A');
	f.Accelerate(); AT_PORTABLE_TEST_ASSERT(context,f.CallFirmware(0xF00024) && f.CallFirmware(0xF00028));
	const uint8 defaults[]={0xA5,0,0,0xEF,0x81,0x80,0,0}; f.EEPROMAddress(0); for(auto v:defaults) AT_PORTABLE_TEST_ASSERT(context,f.EEPROMRead()==v);
	for(unsigned i=0;i<8;++i) AT_PORTABLE_TEST_ASSERT(context,f.CallFirmware(0xF00030,0,uint8(i)) && f.core->mCPU.GetA()==defaults[i]);
	AT_PORTABLE_TEST_ASSERT(context,f.CallFirmware(0xF00038,1,7) && f.core->mCPU.GetA()==0xA5); return true;
}
bool ATTestAltirraRapidusFirmwareConfig(ATPortableTestContext& context) {
	Machine f; f.UseBootstrap(); f.Accelerate(); AT_PORTABLE_TEST_ASSERT(context,f.CallFirmware(0xF00028));
	f.Reg(0x80,0xFF); f.Reg(0x81,0x20); f.Reg(0x82,7); f.Reg(0x83,3); AT_PORTABLE_TEST_ASSERT(context,f.CallFirmware(0xF0002C));
	AT_PORTABLE_TEST_ASSERT(context,f.Reg(0x80)==0xEF && f.Reg(0x81)==0x81 && f.Reg(0x82)==0x80 && !f.Reg(0x83)); return true;
}
