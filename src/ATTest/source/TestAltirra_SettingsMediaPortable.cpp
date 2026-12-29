// Real simulator mounted-media profile exchange tests using generated local images.
#include <settingsmedia.h>
#include <simulator.h>
#include <disk.h>
#include <cartridge.h>
#include <cassette.h>
#include <firmwaremanager.h>
#include <at/atio/cassetteimage.h>
#include <at/atio/cartridgeimage.h>
#include <at/attest/portabletest.h>
#include <at/atcore/media.h>
#include <vd2/system/file.h>
#include <vd2/system/filesys.h>
#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include "simulatorportablefixture.h"
#include "diskinterfaceportablefixture.h"

namespace {
VDRegistryKey MountedKey(VDRegistryKey& root,bool write) {
	return VDRegistryKey(root,"Mounted Images",write);
}

VDStringA DiskName(unsigned unit) {
	return VDStringA().sprintf("Disk %u",unit);
}

VDStringW DiskSetting(wchar_t mode,const wchar_t *path=nullptr) {
	VDStringW value;
	if(path && *path) value.sprintf(L"%lc%ls",mode,path);
	else value.sprintf(L"%lc",mode);
	return value;
}

void WriteATR(ATDiskInterface& disk,const wchar_t *path,uint8 fill) {
	disk.CreateDisk(720,3,128);
	std::array<uint8,128> sector;
	sector.fill(fill);
	if(!disk.GetDiskImage()->WriteVirtualSector(3,sector.data(),sector.size())) std::abort();
	disk.SaveDiskAs(path,kATDiskImageFormat_ATR);
}

VDStringW WriteCartridgeFile(DiskInterfaceSandbox& sandbox,const wchar_t *name,ATCartridgeMode mode,uint8 fill) {
	const VDStringW path=sandbox.File(name);
	vdrefptr<IATCartridgeImage> image;
	ATCreateCartridgeImage(mode,~image);
	std::memset(image->GetBuffer(),fill,image->GetImageSize());
	image->SetClean();
	ATSaveCartridgeImage(image,path.c_str(),true);
	return path;
}

VDStringW WriteTapeFile(DiskInterfaceSandbox& sandbox,const wchar_t *name,uint32 samples) {
	const VDStringW path=sandbox.File(name);
	vdrefptr<IATCassetteImage> image;
	ATCreateNewCassetteImage(~image);
	ATCassetteWriteCursor cursor {};
	image->WriteBlankData(cursor,samples,false);
	image->WriteStdData(cursor,0x55,600,false);
	image->WriteStdData(cursor,0x42,600,false);
	VDFileStream output(path.c_str(),nsVDFile::kWrite|nsVDFile::kCreateAlways);
	ATSaveCassetteImageCAS(output,image);
	return path;
}
}

bool ATTestAltirraSettingsMediaDiskWriteFormatAndSlots(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	ATSimulator& sim=*machine.sim;
	VDRegistryKey root("SettingsMediaDiskWrite",false,true);
	VDRegistryKey media=MountedKey(root,true);
	const ATMediaWriteMode modes[]={kATMediaWriteMode_RO,kATMediaWriteMode_VRWSafe,kATMediaWriteMode_VRW,kATMediaWriteMode_RW};
	const wchar_t encoded[]={L'R',L'V',L'V',L'W'};
	for(unsigned unit=0;unit<15;++unit) {
		ATDiskInterface& disk=sim.GetDiskInterface(unit);
		disk.CreateDisk(720,3,128);
		disk.SetWriteMode(modes[unit%4]);
		sim.GetDiskDrive(unit).SetEnabled(true);
	}
	for(const char *oldName:{"IDE: Hardware mode","IDE: Hardware mode 2","IDE: Image path","IDE: Write enabled","IDE: Image cylinders","IDE: Image heads","IDE: Image sectors per track"}) media.setString(oldName,"old legacy value");
	media.setString("Unrelated media value","preserve me");
	ATSettingsExchangeMountedMedia(sim,true,root);
	AT_PORTABLE_TEST_ASSERT(context,media.isReady());
	for(unsigned unit=0;unit<15;++unit) {
		VDStringW value;
		AT_PORTABLE_TEST_ASSERT(context,media.getString(DiskName(unit).c_str(),value) && value.size()==1 && value[0]==encoded[unit%4]);
	}
	VDStringW unrelated;
	AT_PORTABLE_TEST_ASSERT(context,media.getString("Unrelated media value",unrelated) && unrelated==L"preserve me");
	for(const char *oldName:{"IDE: Hardware mode","IDE: Hardware mode 2","IDE: Image path","IDE: Write enabled","IDE: Image cylinders","IDE: Image heads","IDE: Image sectors per track"})
		AT_PORTABLE_TEST_ASSERT(context,media.getValueType(oldName)==VDRegistryKey::kTypeUnknown);
	return true;
}

bool ATTestAltirraSettingsMediaDiskModeLoadAndDisable(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	ATSimulator& sim=*machine.sim;
	VDRegistryKey root("SettingsMediaDiskModeLoad",false,true);
	VDRegistryKey media=MountedKey(root,true);
	media.setString("Disk 0","R"); media.setString("Disk 1","V"); media.setString("Disk 2","W"); media.setString("Disk 3","S");
	media.setString("Disk 5","");
	for(unsigned unit:{0U,1U,2U,3U}) sim.GetDiskDrive(unit).SetEnabled(false);
	for(unsigned unit:{5U,6U}) sim.GetDiskDrive(unit).SetEnabled(true);
	bool modeOnlyEnables[4] {};
	for(unsigned unit=0;unit<4;++unit) modeOnlyEnables[unit]=sim.GetDiskInterface(unit).GetClientCount()<2;
	ATSettingsExchangeMountedMedia(sim,false,root);
	AT_PORTABLE_TEST_ASSERT(context,sim.GetDiskDrive(0).IsEnabled()==modeOnlyEnables[0] && sim.GetDiskInterface(0).GetWriteMode()==kATMediaWriteMode_RO);
	AT_PORTABLE_TEST_ASSERT(context,sim.GetDiskDrive(1).IsEnabled()==modeOnlyEnables[1] && sim.GetDiskInterface(1).GetWriteMode()==kATMediaWriteMode_VRW);
	AT_PORTABLE_TEST_ASSERT(context,sim.GetDiskDrive(2).IsEnabled()==modeOnlyEnables[2] && sim.GetDiskInterface(2).GetWriteMode()==kATMediaWriteMode_RW);
	AT_PORTABLE_TEST_ASSERT(context,sim.GetDiskDrive(3).IsEnabled()==modeOnlyEnables[3] && sim.GetDiskInterface(3).GetWriteMode()==kATMediaWriteMode_VRWSafe);
	AT_PORTABLE_TEST_ASSERT(context,!sim.GetDiskDrive(5).IsEnabled() && !sim.GetDiskInterface(5).IsDiskLoaded());
	AT_PORTABLE_TEST_ASSERT(context,!sim.GetDiskDrive(6).IsEnabled() && !sim.GetDiskInterface(6).IsDiskLoaded());
	return true;
}

bool ATTestAltirraSettingsMediaDiskInvalidModePreservesMounted(ATPortableTestContext& context) {
	DiskInterfaceSandbox files;
	ATSimulatorTest::Machine machine;
	const VDStringW path=files.File(L"preserved.atr");
	WriteATR(machine.sim->GetDiskInterface(0),path.c_str(),0x6D);
	machine.sim->GetDiskInterface(0).SetWriteMode(kATMediaWriteMode_VRW);
	machine.sim->GetDiskDrive(0).SetEnabled(true);
	VDRegistryKey root("SettingsMediaDiskInvalid",false,true);
	VDRegistryKey media=MountedKey(root,true);
	media.setString("Disk 0",L"Xnonexistent.atr");
	ATSettingsExchangeMountedMedia(*machine.sim,false,root);
	std::array<uint8,128> sector {};
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetDiskDrive(0).IsEnabled() && machine.sim->GetDiskInterface(0).IsDiskLoaded());
	AT_PORTABLE_TEST_ASSERT(context,VDStringW(machine.sim->GetDiskInterface(0).GetPath())==path && machine.sim->GetDiskInterface(0).GetWriteMode()==kATMediaWriteMode_VRW);
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetDiskInterface(0).GetDiskImage()->ReadVirtualSector(3,sector.data(),sector.size())==sector.size() && std::all_of(sector.begin(),sector.end(),[](uint8 b) { return b==0x6D; }));
	return true;
}

bool ATTestAltirraSettingsMediaDiskATRRoundTrip(ATPortableTestContext& context) {
	DiskInterfaceSandbox files;
	ATSimulatorTest::Machine machine;
	const VDStringW path=files.File(L"profile.atr");
	WriteATR(machine.sim->GetDiskInterface(0),path.c_str(),0x37);
	machine.sim->GetDiskDrive(0).SetEnabled(true);
	VDRegistryKey root("SettingsMediaDiskATR",false,true);
	VDRegistryKey media=MountedKey(root,true);
	machine.sim->GetDiskInterface(0).SetWriteMode(kATMediaWriteMode_RW);
	ATSettingsExchangeMountedMedia(*machine.sim,true,root);
	VDStringW encoded;
	AT_PORTABLE_TEST_ASSERT(context,media.getString("Disk 0",encoded) && encoded==DiskSetting(L'W',path.c_str()));
	machine.sim->GetDiskInterface(0).UnloadDisk(); machine.sim->GetDiskDrive(0).SetEnabled(false);
	media.setString("Disk 0",DiskSetting(L'R',path.c_str()).c_str());
	ATSettingsExchangeMountedMedia(*machine.sim,false,root);
	std::array<uint8,128> sector {};
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetDiskDrive(0).IsEnabled() && machine.sim->GetDiskInterface(0).GetWriteMode()==kATMediaWriteMode_RO);
	AT_PORTABLE_TEST_ASSERT(context,VDStringW(machine.sim->GetDiskInterface(0).GetPath())==path && machine.sim->GetDiskInterface(0).GetDiskImage()->ReadVirtualSector(3,sector.data(),sector.size())==sector.size() && std::all_of(sector.begin(),sector.end(),[](uint8 b) { return b==0x37; }));
	media.setString("Disk 0",DiskSetting(L'V',path.c_str()).c_str());
	ATSettingsExchangeMountedMedia(*machine.sim,false,root);
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetDiskInterface(0).GetWriteMode()==kATMediaWriteMode_VRW);
	return true;
}

bool ATTestAltirraSettingsMediaWildcardAndClientGate(ATPortableTestContext& context) {
	DiskInterfaceSandbox files;
	ATSimulatorTest::Machine machine;
	const VDStringW folder=VDMakePath(files.mPath.c_str(),L"folder");
	VDCreateDirectory(folder.c_str());
	const VDStringW dataPath=VDMakePath(folder.c_str(),L"ENTRY.TXT");
	{ VDFileStream out(dataPath.c_str(),nsVDFile::kWrite|nsVDFile::kCreateAlways); out.Write("X",1); }
	const VDStringW wildcard=VDMakePath(folder.c_str(),L"*");
	VDRegistryKey root("SettingsMediaWildcard",false,true);
	VDRegistryKey media=MountedKey(root,true);
	media.setString("Disk 0",DiskSetting(L'R',wildcard.c_str()).c_str());
	DiskInterfaceClientProbe extra;
	extra.Attach(machine.sim->GetDiskInterface(0));
	ATSettingsExchangeMountedMedia(*machine.sim,false,root);
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetDiskInterface(0).IsDiskLoaded() && machine.sim->GetDiskInterface(0).IsDiskBacked());
	AT_PORTABLE_TEST_ASSERT(context,VDStringW(machine.sim->GetDiskInterface(0).GetPath())==wildcard && !machine.sim->GetDiskDrive(0).IsEnabled());
	ATSettingsExchangeMountedMedia(*machine.sim,true,root);
	VDStringW saved;
	AT_PORTABLE_TEST_ASSERT(context,media.getString("Disk 0",saved) && saved==DiskSetting(L'R',wildcard.c_str()));
	extra.mpInterface->RemoveClient(&extra); extra.mpInterface=nullptr;
	ATSettingsExchangeMountedMedia(*machine.sim,true,root);
	AT_PORTABLE_TEST_ASSERT(context,media.getValueType("Disk 0")==VDRegistryKey::kTypeUnknown);
	machine.sim->GetDiskInterface(0).UnloadDisk();
	VDRemoveFile(dataPath.c_str()); VDRemoveDirectory(folder.c_str());
	return true;
}

bool ATTestAltirraSettingsMediaClientOnlySave(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	ATDiskInterface& disk=machine.sim->GetDiskInterface(0);
	disk.CreateDisk(720,3,128);
	disk.SetWriteMode(kATMediaWriteMode_RO);
	machine.sim->GetDiskDrive(0).SetEnabled(false);
	DiskInterfaceClientProbe extra;
	extra.Attach(disk);
	VDRegistryKey root("SettingsMediaClientOnly",false,true);
	ATSettingsExchangeMountedMedia(*machine.sim,true,root);
	VDRegistryKey media=MountedKey(root,false);
	VDStringW saved;
	AT_PORTABLE_TEST_ASSERT(context,disk.GetClientCount()>1 && media.getString("Disk 0",saved) && saved==L"R");
	AT_PORTABLE_TEST_ASSERT(context,!machine.sim->GetDiskDrive(0).IsEnabled());
	return true;
}

bool ATTestAltirraSettingsMediaSDFSWildcard(ATPortableTestContext& context) {
	DiskInterfaceSandbox files;
	ATSimulatorTest::Machine machine;
	const VDStringW folder=VDMakePath(files.mPath.c_str(),L"sdfs");
	VDCreateDirectory(folder.c_str());
	const VDStringW dataPath=VDMakePath(folder.c_str(),L"ENTRY.TXT");
	{ VDFileStream out(dataPath.c_str(),nsVDFile::kWrite|nsVDFile::kCreateAlways); out.Write("SDFS",4); }
	const VDStringW wildcard=VDMakePath(folder.c_str(),L"**");
	VDRegistryKey root("SettingsMediaSDFSFolder",false,true);
	VDRegistryKey media=MountedKey(root,true);
	media.setString("Disk 0",DiskSetting(L'W',wildcard.c_str()).c_str());
	const bool shouldEnable=machine.sim->GetDiskInterface(0).GetClientCount()<2;
	ATSettingsExchangeMountedMedia(*machine.sim,false,root);
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetDiskInterface(0).IsDiskLoaded() && machine.sim->GetDiskInterface(0).GetDiskImage()->IsDynamic());
	AT_PORTABLE_TEST_ASSERT(context,VDStringW(machine.sim->GetDiskInterface(0).GetPath())==wildcard && machine.sim->GetDiskDrive(0).IsEnabled()==shouldEnable);
	// The old wildcard branch does not propagate V/W/S; MountFolder keeps its read-only mode.
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetDiskInterface(0).GetWriteMode()==kATMediaWriteMode_RO);
	machine.sim->GetDiskInterface(0).UnloadDisk();
	VDRemoveFile(dataPath.c_str()); VDRemoveDirectory(folder.c_str());
	return true;
}

bool ATTestAltirraSettingsMediaCartridgePathsAndModes(ATPortableTestContext& context) {
	DiskInterfaceSandbox files;
	ATSimulatorTest::Machine machine;
	const VDStringW cart0=WriteCartridgeFile(files,L"profile-cart0.car",kATCartridgeMode_8K,0x24);
	const VDStringW cart1=WriteCartridgeFile(files,L"profile-cart1.car",kATCartridgeMode_16K,0x91);
	VDRegistryKey root("SettingsMediaCartridgePaths",false,true);
	VDRegistryKey media=MountedKey(root,true);
	media.setString("Cartridge 0",cart0.c_str()); media.setInt("Cartridge 0 Mode",kATCartridgeMode_8K);
	media.setString("Cartridge 1",cart1.c_str()); media.setInt("Cartridge 1 Mode",kATCartridgeMode_16K);
	ATSettingsExchangeMountedMedia(*machine.sim,false,root);
	ATCartridgeEmulator *first=machine.sim->GetCartridge(0),*second=machine.sim->GetCartridge(1);
	AT_PORTABLE_TEST_ASSERT(context,first && second && first->GetMode()==kATCartridgeMode_8K && second->GetMode()==kATCartridgeMode_16K);
	AT_PORTABLE_TEST_ASSERT(context,VDStringW(first->GetPath())==cart0 && VDStringW(second->GetPath())==cart1);
	const auto *firstData=static_cast<const uint8 *>(first->GetImage()->GetBuffer());
	const auto *secondData=static_cast<const uint8 *>(second->GetImage()->GetBuffer());
	AT_PORTABLE_TEST_ASSERT(context,std::all_of(firstData,firstData+first->GetImage()->GetImageSize(),[](uint8 b) { return b==0x24; }));
	AT_PORTABLE_TEST_ASSERT(context,std::all_of(secondData,secondData+second->GetImage()->GetImageSize(),[](uint8 b) { return b==0x91; }));
	ATSettingsExchangeMountedMedia(*machine.sim,true,root);
	VDStringW saved0,saved1;
	AT_PORTABLE_TEST_ASSERT(context,media.getString("Cartridge 0",saved0) && media.getString("Cartridge 1",saved1) && saved0==cart0 && saved1==cart1);
	AT_PORTABLE_TEST_ASSERT(context,media.getInt("Cartridge 0 Mode")==kATCartridgeMode_8K && media.getInt("Cartridge 1 Mode")==kATCartridgeMode_16K);
	return true;
}

bool ATTestAltirraSettingsMediaSpecialCartridges(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	VDRegistryKey root("SettingsMediaSpecialCartridges",false,true);
	VDRegistryKey media=MountedKey(root,true);
	machine.sim->LoadNewCartridge(kATCartridgeMode_SuperCharger3D);
	ATSettingsExchangeMountedMedia(*machine.sim,true,root);
	VDStringW special;
	AT_PORTABLE_TEST_ASSERT(context,media.getString("Cartridge 0",special) && special==L"special:sc3d" && media.getValueType("Cartridge 0 Mode")==VDRegistryKey::kTypeUnknown);
	media.setString("Cartridge 0",L"special:basic");
	ATSettingsExchangeMountedMedia(*machine.sim,false,root);
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetCartridge(0) && machine.sim->GetCartridge(0)->GetMode()==kATCartridgeMode_8K && VDStringW(machine.sim->GetCartridge(0)->GetPath())==L"special:basic");
	media.removeValue("Cartridge 0");
	ATSettingsExchangeMountedMedia(*machine.sim,false,root);
	AT_PORTABLE_TEST_ASSERT(context,!machine.sim->GetCartridge(0) && !machine.sim->GetCartridge(1));
	return true;
}

bool ATTestAltirraSettingsMedia5200DefaultFallback(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	machine.sim->SetHardwareMode(kATHardwareMode_5200);
	VDRegistryKey root("SettingsMedia5200Fallback",false,true);
	ATSettingsExchangeMountedMedia(*machine.sim,false,root);
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetCartridge(0) && machine.sim->GetCartridge(0)->GetMode()==kATCartridgeMode_5200_4K);
	const VDStringW missing(L"missing-5200-cartridge.car");
	VDRegistryKey media=MountedKey(root,true);
	media.setString("Cartridge 0",missing.c_str());
	ATSettingsExchangeMountedMedia(*machine.sim,false,root);
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetCartridge(0) && machine.sim->GetCartridge(0)->GetMode()==kATCartridgeMode_5200_4K);
	return true;
}

bool ATTestAltirraSettingsMediaCassettePersistence(ATPortableTestContext& context) {
	DiskInterfaceSandbox files;
	ATSimulatorTest::Machine machine;
	const VDStringW path=WriteTapeFile(files,L"profile.cas",1800);
	// CAS rounds pulse lengths and expands short leaders; compare the saved file.
	const auto expected=ATLoadCassetteImage(path.c_str(),nullptr,ATCassetteLoadContext {});
	AT_PORTABLE_TEST_ASSERT(context,expected && expected->GetDataLength()>1800);
	VDRegistryKey root("SettingsMediaCassettePersistence",false,true);
	VDRegistryKey media=MountedKey(root,true);
	media.setString("Cassette",path.c_str());
	ATSettingsExchangeMountedMedia(*machine.sim,false,root);
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetCassette().IsLoaded() && machine.sim->GetCassette().IsImagePersistent());
	AT_PORTABLE_TEST_ASSERT(context,VDStringW(machine.sim->GetCassette().GetPath())==path && machine.sim->GetCassette().GetSampleLen()==expected->GetDataLength());
	ATSettingsExchangeMountedMedia(*machine.sim,true,root);
	VDStringW saved;
	AT_PORTABLE_TEST_ASSERT(context,media.getString("Cassette",saved) && saved==path);
	vdrefptr<IATCassetteImage> temporary;
	ATCreateNewCassetteImage(~temporary);
	ATCassetteWriteCursor cursor {}; temporary->WriteBlankData(cursor,77,false);
	machine.sim->GetCassette().Load(temporary,nullptr,false);
	ATSettingsExchangeMountedMedia(*machine.sim,true,root);
	AT_PORTABLE_TEST_ASSERT(context,media.getValueType("Cassette")==VDRegistryKey::kTypeUnknown);
	media.setString("Cassette",path.c_str());
	ATSettingsExchangeMountedMedia(*machine.sim,false,root);
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetCassette().IsImagePersistent() && machine.sim->GetCassette().GetSampleLen()==expected->GetDataLength());
	media.removeValue("Cassette");
	ATSettingsExchangeMountedMedia(*machine.sim,false,root);
	AT_PORTABLE_TEST_ASSERT(context,!machine.sim->GetCassette().IsLoaded());
	return true;
}

bool ATTestAltirraSettingsMediaReadFailureAndNoReset(ATPortableTestContext& context) {
	DiskInterfaceSandbox files;
	ATSimulatorTest::Machine machine;
	const VDStringW path=files.File(L"good.atr");
	WriteATR(machine.sim->GetDiskInterface(0),path.c_str(),0x5C);
	machine.sim->GetDiskDrive(0).SetEnabled(true);
	const uint64 coldStartId=machine.sim->GetColdStartId();
	const uint64 tick=machine.sim->GetScheduler()->GetTick64();
	VDRegistryKey root("SettingsMediaReadFailure",false,true);
	VDRegistryKey media=MountedKey(root,true);
	media.setString("Disk 0",DiskSetting(L'W',L"missing/host-media.atr").c_str());
	ATSettingsExchangeMountedMedia(*machine.sim,false,root);
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetDiskInterface(0).IsDiskLoaded() && machine.sim->GetDiskDrive(0).IsEnabled());
	AT_PORTABLE_TEST_ASSERT(context,VDStringW(machine.sim->GetDiskInterface(0).GetPath())==path);
	ATSettingsExchangeMountedMedia(*machine.sim,true,root);
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetColdStartId()==coldStartId);
	AT_PORTABLE_TEST_ASSERT(context,machine.sim->GetScheduler()->GetTick64()==tick && !machine.sim->IsPowered() && !machine.sim->IsRunning());
	return true;
}
