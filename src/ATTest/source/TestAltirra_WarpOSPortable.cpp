// Full Warp+ OS firmware, serial signaling, persistence and host-side effects.
#include <at/attest/portabletest.h>
#include <cstdio>
#include "warposportablefixture.h"
#include "simulatorportablefixture.h"
using namespace ATWarpOSTest;

bool ATTestAltirraWarpOSBinding(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(3); ATDeviceInfo info {}; f->device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context,info.mpDef==&g_ATDeviceDefWarpOS && f->device->AsInterface(IATDeviceFirmware::kTypeID) && f->device->AsInterface(IATDeviceSystemControl::kTypeID) && f->device->AsInterface(IATDeviceScheduling::kTypeID));
	AT_PORTABLE_TEST_ASSERT(context,f->device->GetFirmwareStatus()==ATDeviceFirmwareStatus::OK && f->control.owner==static_cast<IATDeviceSystemControl *>(f->device.get()) && !f->control.highPriority && !f->control.highSpeed && f->Read(0xc100)==3 && f->Read(0xd900)==3);
	return true;
}
bool ATTestAltirraWarpOSMissingFirmware(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(0,false);
	AT_PORTABLE_TEST_ASSERT(context,f->device->GetFirmwareStatus()==ATDeviceFirmwareStatus::Missing);
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0xc100)==0xff && f->Read(0xd900)==0xff);
	AT_PORTABLE_TEST_ASSERT(context,!f->device->GetWritableFirmwareDesc(0) && !f->device->IsWritableFirmwareDirty(0));
	AT_PORTABLE_TEST_ASSERT(context,!f->device->ReloadFirmware());
	return true;
}
bool ATTestAltirraWarpOSFirmwareValidation(ATPortableTestContext& context) {
	for(uint16 vector:{0xc000,0xcfff,0xd800,0xffff,0xd000,0xd7ff,0x2000}) { auto f=std::make_unique<Fixture>(0,true,vector);
		const bool valid=(vector>=0xc000 && vector<0xd000) || vector>=0xd800;
		AT_PORTABLE_TEST_ASSERT(context,f->device->GetFirmwareStatus()==(valid ? ATDeviceFirmwareStatus::OK : ATDeviceFirmwareStatus::Invalid));
	}
	return true;
}
bool ATTestAltirraWarpOSNVRAM(ATPortableTestContext& context) {
	for(sint32 setting:{0,7,30,31,-1,32,255,261}) { auto f=std::make_unique<Fixture>(setting);
		AT_PORTABLE_TEST_ASSERT(context,f->Read(0xc100)==(setting>=0 && setting<=31 ? setting : 0));
	}
	return true;
}
bool ATTestAltirraWarpOSMenuOverride(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(4); f->control.buttons=5; f->device->WarmReset();
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0xc100)==31 && f->Stored()==4); f->control.buttons=7; f->device->ColdReset();
	AT_PORTABLE_TEST_ASSERT(context,f->Read(0xc100)==4 && f->Stored()==4); return true;
}
bool ATTestAltirraWarpOSWriteSelection(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Command(5);
	AT_PORTABLE_TEST_ASSERT(context,f->control.resets==1 && f->Stored()==5 && f->Read(0xc100)==5 && f->Read(0xd900)==5); return true;
}
bool ATTestAltirraWarpOSKeepCurrent(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(9); f->Command(0x1f); AT_PORTABLE_TEST_ASSERT(context,f->control.resets==1 && f->Stored()==9 && f->Read(0xc100)==9); return true;
}
bool ATTestAltirraWarpOSReadback(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(13); AT_PORTABLE_TEST_ASSERT(context,f->ReadSetting()==Bytes({0xaa,13,13}) && f->control.resets==0 && f->Stored()==13); return true;
}
bool ATTestAltirraWarpOSInvalidCommands(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(2); f->Byte(0x54); f->Byte(5); f->Byte(5);
	f->Byte(0x55); f->Byte(0x21); f->Byte(0x21);
	f->Byte(0x55); f->Byte(5); f->Byte(6);
	f->Byte(0x55,false); f->Byte(5); f->Byte(5);
	AT_PORTABLE_TEST_ASSERT(context,f->control.resets==0 && f->Stored()==2 && f->Read(0xc100)==2); f->Command(7);
	AT_PORTABLE_TEST_ASSERT(context,f->control.resets==1 && f->Stored()==7 && f->Read(0xc100)==7); return true;
}
bool ATTestAltirraWarpOSGlitchAndReset(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(2); f->Port(false); f->Tick(400); f->Port(true); f->Tick(20000);
	AT_PORTABLE_TEST_ASSERT(context,f->control.resets==0 && f->Stored()==2);
	f->Port(false); f->Tick(400); f->device->WarmReset(); f->Port(true); f->Tick(20000); f->Command(8);
	AT_PORTABLE_TEST_ASSERT(context,f->control.resets==1 && f->Stored()==8); return true;
}
bool ATTestAltirraWarpOSReinitialize(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(6); f->Port(false); f->Tick(100); f->Stop(); f->Tick(100000); AT_PORTABLE_TEST_ASSERT(context,f->control.resets==0 && f->control.kernel==nullptr);
	f->Start(); f->Command(10); AT_PORTABLE_TEST_ASSERT(context,f->control.resets==1 && f->Stored()==10 && f->Read(0xc100)==10); return true;
}
bool ATTestAltirraWarpOSCPUExecution(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(1); auto& cpu=f->core->mCPU; cpu.SetP(0x24); cpu.SetPC(0xc000);
	AT_PORTABLE_TEST_ASSERT(context,f->core->RunCycles(12) && f->core->mRAM[0x7002]==1);
	f->Command(28); cpu.SetP(0x24); cpu.SetPC(0xc000); AT_PORTABLE_TEST_ASSERT(context,f->core->RunCycles(12) && f->core->mRAM[0x7002]==28); return true;
}

bool ATTestAltirraWarpOSFirmwareReload(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(3);
	f->flash[3*0x4000+0x100]=0xA6; f->files.Write(L"WarpOS.rom",f->flash);
	AT_PORTABLE_TEST_ASSERT(context,f->device->ReloadFirmware() && f->Read(0xc100)==0xA6);
	VDRemoveFileEx(f->firmwarePath.c_str());
	AT_PORTABLE_TEST_ASSERT(context,f->device->ReloadFirmware() && f->device->GetFirmwareStatus()==ATDeviceFirmwareStatus::Missing && f->Read(0xc100)==0xFF);
	AT_PORTABLE_TEST_ASSERT(context,!f->device->ReloadFirmware());
	f->files.Write(L"WarpOS.rom",f->flash);
	AT_PORTABLE_TEST_ASSERT(context,f->device->ReloadFirmware() && f->device->GetFirmwareStatus()==ATDeviceFirmwareStatus::OK && f->Read(0xc100)==0xA6);
	return true;
}

bool ATTestAltirraWarpOSFullMachine(ATPortableTestContext& context) {
	HostDevicePortable::Sandbox files;
	auto machine=std::make_unique<ATSimulatorTest::Machine>();
	AT_PORTABLE_TEST_ASSERT(context,machine->BootReady());
	auto& sim=*machine->sim; sim.Suspend();
	const uint8 original=sim.DebugReadByte(0xc100);
	files.Write(L"WarpOS.rom",MakeFlash());
	ATFirmwareInfo firmware {}; firmware.mPath=files.File(L"WarpOS.rom"); firmware.mName=L"Generated Warp OS test banks"; firmware.mType=kATFirmwareType_WarpOS;
	sim.GetFirmwareManager()->AddFirmware(firmware);
	sim.GetFirmwareManager()->SetDefaultFirmware(kATFirmwareType_WarpOS,ATGetFirmwareIdFromPath(firmware.mPath.c_str()));
	auto& manager=*sim.GetDeviceManager(); manager.SaveNVRAMInt("Warp+ OS Selection",3);
	auto *device=static_cast<ATWarpOSDevice *>(manager.AddDevice(&g_ATDeviceDefWarpOS,{}));
	AT_PORTABLE_TEST_ASSERT(context,sim.DebugReadByte(0xc100)==3);
	// The guest transmits 55,1C,1C through PORTB. Fourteen real WSYNC lines
	// per bit give 1596 machine cycles, within the device's 1600-cycle timing.
	Bytes code {0x78,0xA9,0,0x8D,0x00,0xD4,0x8D,0x0E,0xD4};
	for(uint8 byte:{0x55,0x1C,0x1C}) {
		for(unsigned bit=0;bit<11;++bit) {
			const bool high=bit==0 ? false : bit<=8 ? (byte&(1U<<(bit-1)))!=0 : true;
			const uint8 instruction[] {0xA9,uint8(high ? 0xFF : 0x7F),0x8D,0x01,0xD3,0x20,0x00,0x30};
			code.insert(code.end(),std::begin(instruction),std::end(instruction));
		}
	}
	const uint8 loop[] {0x4C,0x00,0x20}; code.insert(code.end(),std::begin(loop),std::end(loop));
	const uint8 delay[] {0xA2,14,0x8D,0x0A,0xD4,0xCA,0xD0,0xFA,0x60};
	for(size_t i=0;i<code.size();++i) sim.DebugGlobalWriteByte(0x2000+uint32(i),code[i]);
	for(size_t i=0;i<sizeof delay;++i) sim.DebugGlobalWriteByte(0x3000+uint32(i),delay[i]);
	auto& pia=sim.GetPIA(); pia.WriteByte(3,0); pia.WriteByte(1,0x80); pia.WriteByte(3,4); pia.WriteByte(1,0xFF); device->WarmReset();
	// Drop any pending OS display interrupt before replacing its execution.
	sim.DebugGlobalWriteByte(0xD40E,0); sim.GetCPU().WarmReset();
	sim.DebugGlobalWriteByte(0x7002,0xEE); sim.GetCPU().SetP(0x24); sim.GetCPU().SetS(0xFF); sim.GetCPU().SetPC(0x2000); sim.Resume();
	for(unsigned frame=0;frame<10 && sim.DebugReadByte(0x7002)!=28;++frame) AT_PORTABLE_TEST_ASSERT(context,machine->Frames(1));
	sim.Suspend(); sint32 setting=0;
	const bool stored=manager.LoadNVRAMInt("Warp+ OS Selection",setting);
	if(!stored || setting!=28 || sim.DebugReadByte(0xc100)!=28 || sim.DebugReadByte(0x7002)!=28)
		std::fprintf(stderr,"Warp OS guest: stored=%d setting=%d ROM=%u marker=%u PC=%04X PORTB=%02X\n",int(stored),int(setting),unsigned(sim.DebugReadByte(0xc100)),unsigned(sim.DebugReadByte(0x7002)),unsigned(sim.GetCPU().GetPC()),unsigned(pia.ReadByte(1)));
	AT_PORTABLE_TEST_ASSERT(context,stored && setting==28);
	AT_PORTABLE_TEST_ASSERT(context,sim.DebugReadByte(0xc100)==28 && sim.DebugReadByte(0x7002)==28);
	sim.GetGTIA().SetConsoleSwitch(2,true); sim.WarmReset();
	AT_PORTABLE_TEST_ASSERT(context,sim.DebugReadByte(0xc100)==31);
	sim.GetGTIA().SetConsoleSwitch(2,false); sim.WarmReset();
	AT_PORTABLE_TEST_ASSERT(context,sim.DebugReadByte(0xc100)==28);
	manager.RemoveDevice(device);
	AT_PORTABLE_TEST_ASSERT(context,sim.DebugReadByte(0xc100)==original);
	return true;
}
