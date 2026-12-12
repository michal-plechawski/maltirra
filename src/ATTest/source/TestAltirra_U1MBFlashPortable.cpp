#include <at/attest/portabletest.h>
#include "u1mbportablefixture.h"
using namespace U1MBPortable;
bool ATTestAltirraU1MBFirmwareLoad(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,!f.device->LoadFirmware(f.rom.data(),uint32(f.rom.size()))); const auto path=f.files.File(L"U1MB.rom"); f.device->SaveFirmware(path.c_str()); AT_PORTABLE_TEST_ASSERT(context,f.files.Read(L"U1MB.rom")==f.rom);
	const Bytes small={0xA6,0x59,0x37}; AT_PORTABLE_TEST_ASSERT(context,f.device->LoadFirmware(small.data(),uint32(small.size()))); f.device->SaveFirmware(path.c_str()); const auto saved=f.files.Read(L"U1MB.rom");
	AT_PORTABLE_TEST_ASSERT(context,saved.size()==0x80000 && std::equal(small.begin(),small.end(),saved.begin()) && std::all_of(saved.begin()+3,saved.end(),[](uint8 x){return x==0xFF;}));
	f.device->LoadFirmware(nullptr,0); f.device->SaveFirmware(path.c_str()); const auto cleared=f.files.Read(L"U1MB.rom"); AT_PORTABLE_TEST_ASSERT(context,std::all_of(cleared.begin(),cleared.end(),[](uint8 x){return x==0xFF;})); return true;
}
bool ATTestAltirraU1MBFirmwareManager(ATPortableTestContext& context) {
	Machine f; f.files.Write(L"Custom.rom",f.rom); ATFirmwareInfo info {}; info.mPath=f.files.File(L"Custom.rom"); info.mName=L"Generated U1MB test firmware"; info.mType=kATFirmwareType_U1MB; f.firmware.AddFirmware(info);
	const auto id=ATGetFirmwareIdFromPath(info.mPath.c_str()); AT_PORTABLE_TEST_ASSERT(context,!f.device->LoadFirmware(f.firmware,id)); f.rom[0]^=0xFF; f.files.Write(L"Custom.rom",f.rom);
	AT_PORTABLE_TEST_ASSERT(context,f.device->LoadFirmware(f.firmware,id) && f.Read(0xA000)==f.rom[0]); return true;
}
bool ATTestAltirraU1MBFlashIdentification(ATPortableTestContext& context) {
	struct Chip { ATFlashType type; uint8 manufacturer,device; }; const Chip chips[]={{kATFlashType_A29040,0x37,0x86},{kATFlashType_Am29F040B,1,0xA4},{kATFlashType_SST39SF040,0xBF,0xB7},{kATFlashType_BM29F040,0xAD,0x40}};
	for(const auto& chip:chips) { Machine f(chip.type); f.Unlock(0x90); f.SDX(0);
		AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==chip.manufacturer && f.Debug(0xA001)==chip.device && f.core->mMemory.AnticReadByte(0xA000)==chip.manufacturer);
		f.Write(0xA000,0xF0); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==f.rom[0] && !f.device->IsFirmwareDirty());
	}
	return true;
}
bool ATTestAltirraU1MBFlashProgram(ATPortableTestContext& context) {
	for(auto type:{kATFlashType_A29040,kATFlashType_Am29F040B,kATFlashType_SST39SF040,kATFlashType_BM29F040}) { Machine f(type);
		for(unsigned a:{0U,0x1234U,0x7FFFFU}) { f.Program(a,0xA6); AT_PORTABLE_TEST_ASSERT(context,f.Read(uint16(0xA000+(a&0x1FFF)))==uint8(f.rom[a]&0xA6)); }
		AT_PORTABLE_TEST_ASSERT(context,f.device->IsFirmwareDirty() && f.indicators.mWrites==3);
	}
	return true;
}
bool ATTestAltirraU1MBFlashProtect(ATPortableTestContext& context) {
	Machine f; f.UAUX(0x80); f.Program(0x1234,0); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xB234)==f.rom[0x1234] && !f.device->IsFirmwareDirty() && !f.indicators.mWrites);
	f.UAUX(0); f.Program(0x1234,0); AT_PORTABLE_TEST_ASSERT(context,!f.Read(0xB234) && f.device->IsFirmwareDirty()); return true;
}
bool ATTestAltirraU1MBFlashSave(ATPortableTestContext& context) {
	Machine f; f.Program(0x1234,0); const auto path=f.files.File(L"Written.rom"); f.device->SaveFirmware(path.c_str()); const auto saved=f.files.Read(L"Written.rom");
	AT_PORTABLE_TEST_ASSERT(context,!f.device->IsFirmwareDirty() && saved.size()==0x80000 && !saved[0x1234] && saved[0x1235]==f.rom[0x1235]); return true;
}
bool ATTestAltirraU1MBFlashErase(ATPortableTestContext& context) {
	Machine f; f.Unlock(0x80); f.FlashWrite(0x555,0xAA); f.FlashWrite(0x2AA,0x55); f.FlashWrite(0x12345,0x30); f.Tick(10000); f.SDX(8);
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==0xFF && f.Read(0xBFFF)==0xFF); f.SDX(7); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==f.rom[0xE000]);
	f.Unlock(0x80); f.FlashWrite(0x555,0xAA); f.FlashWrite(0x2AA,0x55); f.FlashWrite(0x555,0x10); f.Tick(10000);
	for(unsigned b=0;b<64;++b) { f.SDX(uint8(b)); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==0xFF && f.Read(0xBFFF)==0xFF); } return true;
}
bool ATTestAltirraU1MBFlashKernelWindows(ATPortableTestContext& context) {
	Machine f; f.UCTL(0x83); f.Unlock(0xA0); f.Write(0xC010,0); AT_PORTABLE_TEST_ASSERT(context,!f.Read(0xC010));
	f.Unlock(0xA0); f.Write(0xFFF0,0); AT_PORTABLE_TEST_ASSERT(context,!f.Read(0xFFF0)); f.PortB(0x7F); f.Unlock(0xA0); f.Write(0x5010,0); AT_PORTABLE_TEST_ASSERT(context,!f.Read(0x5010)); return true;
}
bool ATTestAltirraU1MBFlashBasicGame(ATPortableTestContext& context) {
	for(auto hardware:{kATHardwareMode_130XE,kATHardwareMode_XEGS}) { Machine f(kATFlashType_A29040,true,hardware); f.UPBI(0x50); f.UCTL(0x83); f.PortB(hardware==kATHardwareMode_XEGS?0xBF:0xFD); f.Unlock(0xA0); f.SDX(0x80); f.Write(0xA010,0); AT_PORTABLE_TEST_ASSERT(context,!f.Read(0xA010)); }
	return true;
}
bool ATTestAltirraU1MBFlashPreLockKernel(ATPortableTestContext& context) {
	Machine f; f.Unlock(0xA0); f.Write(0xC010,0); AT_PORTABLE_TEST_ASSERT(context,!f.Read(0xC010)); const auto path=f.files.File(L"PreLock.rom"); f.device->SaveFirmware(path.c_str()); const auto saved=f.files.Read(L"PreLock.rom");
	AT_PORTABLE_TEST_ASSERT(context,!saved[0x50010] && saved[0x70010]==f.rom[0x70010]); return true;
}
bool ATTestAltirraU1MBFlashPreLockBasicGame(ATPortableTestContext& context) {
	for(auto hardware:{kATHardwareMode_130XE,kATHardwareMode_XEGS}) { Machine f(kATFlashType_A29040,true,hardware); f.PortB(hardware==kATHardwareMode_XEGS?0xBF:0xFD); f.Unlock(0xA0); f.SDX(0x83); f.Write(0xA010,0); AT_PORTABLE_TEST_ASSERT(context,!f.Read(0xA010)); }
	return true;
}
bool ATTestAltirraU1MBFlashControlShadows(ATPortableTestContext& context) {
	Machine f; f.UCTL(0x83); f.PortB(0x7D); f.Unlock(0x90); f.SDX(0x80);
	for(uint16 a:{uint16(0xC000),uint16(0xD800),uint16(0x5000),uint16(0xA000)}) AT_PORTABLE_TEST_ASSERT(context,f.Read(a)==0x37 && f.Debug(a)==0x37);
	f.Write(0xC000,0xF0); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xC000)==f.rom[0x70000] && f.Read(0x5000)==f.rom[0x71000] && f.Read(0xA000)==f.rom[0x64000]); return true;
}
bool ATTestAltirraU1MBFlashDebugPeek(ATPortableTestContext& context) {
	Machine f; f.UCTL(0x83); f.Unlock(0x80); f.FlashWrite(0x555,0xAA); f.FlashWrite(0x2AA,0x55); f.FlashWrite(0x70000,0x30);
	const auto v=f.Debug(0xC000); for(unsigned i=0;i<8;++i) AT_PORTABLE_TEST_ASSERT(context,f.Debug(0xC000)==v); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xC000)==v && f.Debug(0xC000)!=v); return true;
}
bool ATTestAltirraU1MBFlashColdReset(ATPortableTestContext& context) {
	Machine f; f.Program(0x1234,0); f.Unlock(0x90); f.device->ColdReset(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==f.rom[0] && f.device->IsFirmwareDirty()); f.SDX(0); AT_PORTABLE_TEST_ASSERT(context,!f.Read(0xB234)); return true;
}
bool ATTestAltirraU1MBNoIndicators(ATPortableTestContext& context) {
	Machine f(kATFlashType_A29040,false); f.Program(0x1234,0); AT_PORTABLE_TEST_ASSERT(context,!f.Read(0xB234)); return true;
}
