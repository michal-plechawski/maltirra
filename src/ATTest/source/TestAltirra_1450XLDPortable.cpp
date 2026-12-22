#include <at/attest/portabletest.h>
#include "disk1450portablefixture.h"
using namespace Disk1450Portable;
bool ATTestAltirra1450Interfaces(ATPortableTestContext& context) {
	for (auto model:{Model::HighLevel,Model::Full,Model::TONG}) {
		Machine f(model); ATDeviceInfo info {}; f.device->GetDeviceInfo(info);
		const uint32 ids[]={IATDeviceMemMap::kTypeID,IATDeviceFirmware::kTypeID,IATDeviceAudioOutput::kTypeID,AT1450XLDiskDevice::kTypeID};
		for (uint32 id:ids) AT_PORTABLE_TEST_ASSERT(context,f.device->AsInterface(id));
		AT_PORTABLE_TEST_ASSERT(context,!f.device->AsInterface(0x12345678) && f.disks.requested==std::vector<uint32>{0} && f.disks.slot.mDisk.GetClientCount()==1);
		AT_PORTABLE_TEST_ASSERT(context,bool(f.device->AsInterface(IATDeviceDebugTarget::kTypeID))==(model!=Model::HighLevel));
		AT_PORTABLE_TEST_ASSERT(context,info.mpDef==(model==Model::HighLevel ? &g_ATDeviceDef1450XLDiskController : model==Model::Full ? &g_ATDeviceDef1450XLDiskControllerFull : &g_ATDeviceDef1450XLTONGDiskControllerFull));
	}
	return true;
}
bool ATTestAltirra1450PBI(ATPortableTestContext& context) {
	Machine f; ATPBIDeviceInfo info {}; f.device->GetPBIDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context,info.mDeviceId==1 && !info.mbHasIrq);
	for (unsigned value=0;value<256;++value) { f.Select(uint8(value)); const bool selected=value==1; AT_PORTABLE_TEST_ASSERT(context,f.pbi.IsROMOverlayActive()==selected && f.Read(0xD803)==(selected ? f.handler[3] : 0xE2)); }
	uint32 lo=0,hi=0; AT_PORTABLE_TEST_ASSERT(context,f.device->GetMappedRange(0,lo,hi) && lo==0xD110 && hi==0xD11F && !f.device->GetMappedRange(1,lo,hi)); return true;
}
bool ATTestAltirra1450Firmware(ATPortableTestContext& context) {
	for (auto model:{Model::HighLevel,Model::Full,Model::TONG}) {
		Machine f(model); f.Select(); AT_PORTABLE_TEST_ASSERT(context,f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::OK && !f.Reload());
		for (unsigned i=0;i<2048;++i) AT_PORTABLE_TEST_ASSERT(context,f.Read(uint16(0xD800+i))==f.handler[i] && f.Debug(uint16(0xD800+i))==f.handler[i] && f.core->mMemory.AnticReadByte(0xD800+i)==f.handler[i]);
		f.Write(0xD803,0xFF); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD803)==0x80 && !f.device->GetWritableFirmwareDesc(0) && !f.device->IsWritableFirmwareDirty(0));
		f.handler[17]^=0x5A; AT_PORTABLE_TEST_ASSERT(context,f.Reload() && f.Read(0xD811)==f.handler[17]);
	}
	return true;
}
bool ATTestAltirra1450HandlerMissing(ATPortableTestContext& context) {
	Machine f; f.firmware.RemoveFirmware(ATGetFirmwareIdFromPath(f.files.File(L"1450Handler.ROM").c_str())); f.device->ReloadFirmware();
	AT_PORTABLE_TEST_ASSERT(context,f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::Missing); return true;
}
bool ATTestAltirra1450HandlerUnavailable(ATPortableTestContext& context) {
	Machine f; VDRemoveFileEx(f.files.File(L"1450Handler.ROM").c_str()); f.device->ReloadFirmware();
	AT_PORTABLE_TEST_ASSERT(context,f.device->GetFirmwareStatus()!=ATDeviceFirmwareStatus::OK); return true;
}
bool ATTestAltirra1450HandlerTruncated(ATPortableTestContext& context) {
	Machine f; f.handler.resize(8); f.Reload(); AT_PORTABLE_TEST_ASSERT(context,f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::Invalid); return true;
}
bool ATTestAltirra1450HandlerSignature(ATPortableTestContext& context) {
	Machine f; for (unsigned i:{3U,11U}) { f.handler[i]^=1; f.Reload(); AT_PORTABLE_TEST_ASSERT(context,f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::Invalid); f.handler[i]^=1; f.Reload(); AT_PORTABLE_TEST_ASSERT(context,f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::OK); } return true;
}
bool ATTestAltirra1450ControllerMissing(ATPortableTestContext& context) {
	for (auto model:{Model::Full,Model::TONG}) { Machine f(model); f.firmware.RemoveFirmware(ATGetFirmwareIdFromPath(f.files.File(L"1450Controller.ROM").c_str())); f.device->ReloadFirmware(); AT_PORTABLE_TEST_ASSERT(context,f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::Missing); } return true;
}
bool ATTestAltirra1450ControllerInvalid(ATPortableTestContext& context) {
	for (auto model:{Model::Full,Model::TONG}) { Machine f(model); f.controller.assign(4096,0xFF); f.Reload(); AT_PORTABLE_TEST_ASSERT(context,f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::Invalid); } return true;
}
bool ATTestAltirra1450ControllerTruncated(ATPortableTestContext& context) {
	Machine f(Model::Full); f.controller.resize(2); f.Reload(); AT_PORTABLE_TEST_ASSERT(context,f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::Invalid); return true;
}
bool ATTestAltirra1450Post(ATPortableTestContext& context) {
	Machine f; f.Select(); f.device->SetDiskAttn(true); f.Write(0xD110,0x31); AT_PORTABLE_TEST_ASSERT(context,f.Busy());
	const uint32 deadline=((4116477+57)/114)*114;
	f.Run(deadline-1); AT_PORTABLE_TEST_ASSERT(context,f.Busy()); f.Run(1); AT_PORTABLE_TEST_ASSERT(context,!f.Busy()); return true;
}
bool ATTestAltirra1450Status(ATPortableTestContext& context) {
	Machine f; f.Post(); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x53)==0x41 && f.Request()==0x43);
	const auto data=f.Receive(5); AT_PORTABLE_TEST_ASSERT(context,Checked(data) && data[0]==0 && data[1]==0xFF && data[2]==0xE0 && data[3]==0 && !f.Busy()); return true;
}
bool ATTestAltirra1450ReadSector(ATPortableTestContext& context) {
	for (bool mfm:{false,true}) { Config c; c.mfm=mfm; c.sectors=mfm ? 26 : 18; Machine f(c); const auto expected=Pattern(); f.Fill(4,expected); f.Post();
		AT_PORTABLE_TEST_ASSERT(context,f.Command(0x52,4)==0x41 && f.Request()==0x43); auto data=f.Receive(129);
		AT_PORTABLE_TEST_ASSERT(context,Checked(data) && std::equal(expected.begin(),expected.end(),data.begin()));
		AT_PORTABLE_TEST_ASSERT(context,f.disks.slot.mbMotor && (f.disks.slot.mResetFlags&1));
	}
	return true;
}
bool ATTestAltirra1450ReadAbsent(ATPortableTestContext& context) {
	Config c; c.loaded=false; Machine f(c); f.Post(); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x52,4)==0x41 && f.Request()==0x45);
	AT_PORTABLE_TEST_ASSERT(context,Checked(f.Receive(129))); return true;
}
bool ATTestAltirra1450ReadOutOfRange(ATPortableTestContext& context) {
	Machine f; f.Post(); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x52,721)==0x41 && f.Request()==0x45 && Checked(f.Receive(129))); return true;
}
bool ATTestAltirra1450ReadZero(ATPortableTestContext& context) {
	Machine f; f.Post(); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x52,0)==0x41 && f.Request()==0x45 && Checked(f.Receive(129))); return true;
}
bool ATTestAltirra1450WriteSector(ATPortableTestContext& context) {
	for (uint8 command:{uint8(0x50),uint8(0x57)}) { Machine f; f.Post(); const auto expected=Pattern(128,0xA6);
		AT_PORTABLE_TEST_ASSERT(context,f.Command(command,4)==0x41 && f.SendData(expected) && f.Request()==0x41 && f.Request()==0x43 && f.Stored(4)==expected);
	}
	return true;
}
bool ATTestAltirra1450WriteProtected(ATPortableTestContext& context) {
	Machine f; const auto before=f.Stored(4); f.disks.slot.mDisk.SetWriteMode(kATMediaWriteMode_RO); f.Post();
	AT_PORTABLE_TEST_ASSERT(context,f.Command(0x57,4)==0x41 && f.SendData(Pattern()) && f.Request()==0x41 && f.Request()==0x45 && f.Stored(4)==before); return true;
}
bool ATTestAltirra1450DataChecksum(ATPortableTestContext& context) {
	Machine f; const auto before=f.Stored(4); f.Post();
	AT_PORTABLE_TEST_ASSERT(context,f.Command(0x50,4)==0x41 && f.SendData(Pattern(),true) && f.Request()==0x4E && f.Stored(4)==before);
	AT_PORTABLE_TEST_ASSERT(context,f.Command(0x53)==0x41 && f.Request()==0x43); const auto status=f.Receive(5);
	AT_PORTABLE_TEST_ASSERT(context,Checked(status) && (status[0]&2)); return true;
}
bool ATTestAltirra1450CommandChecksum(ATPortableTestContext& context) {
	Machine f; f.Post(); f.Command(0x52,4,0x31,true); AT_PORTABLE_TEST_ASSERT(context,!f.Busy());
	AT_PORTABLE_TEST_ASSERT(context,f.Command(0x53)==0x41 && f.Request()==0x43); const auto status=f.Receive(5); AT_PORTABLE_TEST_ASSERT(context,Checked(status) && (status[0]&1)); return true;
}
bool ATTestAltirra1450UnsupportedCommand(ATPortableTestContext& context) {
	Machine f; f.Post(); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x7F)==0x4E && !f.Busy());
	AT_PORTABLE_TEST_ASSERT(context,f.Command(0x53)==0x41 && f.Request()==0x43); const auto status=f.Receive(5); AT_PORTABLE_TEST_ASSERT(context,Checked(status) && (status[0]&1)); return true;
}
bool ATTestAltirra1450UnitSelection(ATPortableTestContext& context) {
	Machine f; f.Post(); for (uint8 unit:{uint8(0x31),uint8(0x32)}) AT_PORTABLE_TEST_ASSERT(context,f.Command(0x53,1,unit)==0x41 && f.Request()==0x43 && Checked(f.Receive(5)));
	const uint8 latch=f.Read(0xD114); f.Command(0x53,1,0x33); f.Run(228); AT_PORTABLE_TEST_ASSERT(context,!f.Busy() && f.Read(0xD114)==latch); return true;
}
bool ATTestAltirra1450Attention(ATPortableTestContext& context) {
	Machine f; f.Post(); f.Command(0x52,4); f.Request(); f.Receive(129); f.device->SetDiskAttn(false);
	f.Write(0xD110,0); AT_PORTABLE_TEST_ASSERT(context,f.Busy()); f.device->SetDiskAttn(true); AT_PORTABLE_TEST_ASSERT(context,!f.Busy());
	for (auto byte:f.Frame(0x53)) f.Write(0xD110,byte);
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD114)==0x41 && f.Request()==0x43 && Checked(f.Receive(5))); return true;
}
bool ATTestAltirra1450ReceiveTimeout(ATPortableTestContext& context) {
	Machine f; f.Post(); f.Command(0x52,4); f.Request(); f.Receive(129); f.device->SetDiskAttn(false); f.Write(0xD110,0);
	AT_PORTABLE_TEST_ASSERT(context,f.Busy()); f.Run(178977+114); AT_PORTABLE_TEST_ASSERT(context,!f.Busy());
	AT_PORTABLE_TEST_ASSERT(context,f.Command(0x53)==0x41 && f.Request()==0x43 && Checked(f.Receive(5))); return true;
}
bool ATTestAltirra1450TransmitTiming(ATPortableTestContext& context) {
	Machine f; f.Post(); f.Command(0x53); f.Write(0xD110,0); f.Run(39); AT_PORTABLE_TEST_ASSERT(context,f.Busy());
	f.Run(1); AT_PORTABLE_TEST_ASSERT(context,!f.Busy() && f.Read(0xD114)==0x43);
	f.Write(0xD110,0); f.Run(101); AT_PORTABLE_TEST_ASSERT(context,f.Busy()); f.Run(1); AT_PORTABLE_TEST_ASSERT(context,!f.Busy()); return true;
}
bool ATTestAltirra1450ReceiveTiming(ATPortableTestContext& context) {
	Machine f; f.Post(); f.Command(0x50,4); f.Write(0xD110,7); f.Run(59); AT_PORTABLE_TEST_ASSERT(context,f.Busy());
	f.Run(1); AT_PORTABLE_TEST_ASSERT(context,!f.Busy()); f.Write(0xD110,8); f.Run(102); AT_PORTABLE_TEST_ASSERT(context,f.Busy()); f.Run(1); AT_PORTABLE_TEST_ASSERT(context,!f.Busy()); return true;
}
bool ATTestAltirra1450MotorTimeout(ATPortableTestContext& context) {
	Machine f; f.Post(); f.Command(0x52,4); f.Request(); f.Receive(129); AT_PORTABLE_TEST_ASSERT(context,f.disks.slot.mbMotor);
	f.Run(80069*114); AT_PORTABLE_TEST_ASSERT(context,!f.disks.slot.mbMotor); return true;
}
bool ATTestAltirra1450Format(ATPortableTestContext& context) {
	for (uint8 command:{uint8(0x21),uint8(0x22)}) { Machine f; f.Fill(4,Pattern()); f.Post(); AT_PORTABLE_TEST_ASSERT(context,f.Command(command)==0x41 && f.Request()==0x43);
		const auto result=f.Receive(129); AT_PORTABLE_TEST_ASSERT(context,Checked(result) && std::all_of(result.begin(),result.begin()+128,[](auto byte) { return byte==0xFF; }) && f.Image().GetVirtualSectorCount()==(command==0x22 ? 1040U : 720U));
	}
	return true;
}
bool ATTestAltirra1450ResetTransfer(ATPortableTestContext& context) {
	Machine f; f.Post(); f.Command(0x53); f.Write(0xD110,0); AT_PORTABLE_TEST_ASSERT(context,f.Busy());
	f.device->WarmReset(); f.Write(0xD110,0x31); f.Run(200); AT_PORTABLE_TEST_ASSERT(context,f.Busy());
	f.Run(4116477); AT_PORTABLE_TEST_ASSERT(context,!f.Busy()); return true;
}
bool ATTestAltirra1450Shutdown(ATPortableTestContext& context) {
	for (auto model:{Model::HighLevel,Model::Full,Model::TONG}) { Machine f(model); f.Select(); f.Run(1000); f.Stop(); f.Run(1000000); f.device->Shutdown(); AT_PORTABLE_TEST_ASSERT(context,!f.pbi.IsROMOverlayActive() && f.Read(0xD803)==0xE2 && f.disks.slot.mDisk.GetClientCount()==0 && !f.disks.slot.mbMotor); } return true;
}
