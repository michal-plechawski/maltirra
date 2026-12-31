#include <array>
#include <cstdlib>
#include <at/attest/portabletest.h>
#include <at/atcore/media.h>
#include <at/atio/blobimage.h>
#include <bootstorage.h>
#include <settingssession.h>
#include <cartridge.h>
#include <cassette.h>
#include <disk.h>
#include <diskinterface.h>
#include "simulatorportablefixture.h"

namespace {
using ATSimulatorTest::Machine;

void LoadProgram(ATSimulator& simulator) {
	const uint8 bytes[]={0xff,0xff,0,0x20,7,0x20,0xa9,0x5a,0x8d,0,0x70,0x4c,5,0x20,0xe0,2,0xe1,2,0,0x20};
	vdrefptr<IATBlobImage> image;
	ATCreateBlobImage(kATImageType_Program,bytes,sizeof bytes,~image);
	if (!simulator.Load(L"boot-storage-fixture.xex",L"boot-storage-fixture.xex",image,kATMediaWriteMode_RO,nullptr))
		std::abort();
}

void LoadDisk(ATSimulator& simulator, int unit, uint8 value, bool dirty) {
	ATDiskInterface& disk=simulator.GetDiskInterface(unit);
	disk.CreateDisk(720,3,128);
	simulator.GetDiskDrive(unit).SetEnabled(true);
	if (dirty) {
		std::array<uint8,128> sector;
		sector.fill(value);
		if (!disk.GetDiskImage()->WriteVirtualSector(3,sector.data(),sector.size()))
			std::abort();
	}
}

void LoadCartridge(ATSimulator& simulator, bool dirty) {
	vdrefptr<IATCartridgeImage> image;
	ATCreateCartridgeImage(kATCartridgeMode_TelelinkII,~image);
	image->SetClean();
	simulator.LoadCartridge(0,L"boot-storage-fixture.car",image);
	if (dirty) {
		simulator.DebugGlobalWriteByte(0x8005,0x27);
		simulator.DebugGlobalWriteByte(0xD500,0);
	}
}

void LoadTape(ATSimulator& simulator, bool dirty) {
	ATCassetteEmulator& cassette=simulator.GetCassette();
	cassette.LoadNew();
	if (dirty) cassette.SetImageDirty();
	else cassette.SetImageClean();
}

void LoadMixedStorage(Machine& machine, bool dirty) {
	machine.Boot();
	LoadDisk(*machine.sim,0,0x41,dirty);
	LoadCartridge(*machine.sim,dirty);
	LoadTape(*machine.sim,dirty);
	LoadProgram(*machine.sim);
	machine.sim->Pause();
}

bool Contains(const VDStringW& text,const wchar_t *part) {
	return text.find(part)!=VDStringW::npos;
}
}

bool ATTestAltirraBootStorageDefaultMatchesSettingsSession(ATPortableTestContext& context) {
	Machine machine;
	VDRegistryKey key("BootStorageDefaultOracle",false,true);
	uint32 mask=0;
	ATSettingsBootSessionHost host;
	host.mpGetBootUnloadStorageMask=[&] { return mask; };
	host.mpSetBootUnloadStorageMask=[&](uint32 value) { mask=value; };
	ATSettingsExchangeBootSession(*machine.sim,false,key,host);
	AT_PORTABLE_TEST_ASSERT(context,mask==kATBootUnloadDefaultMask && mask==kATStorageTypeMask_All);
	return true;
}

bool ATTestAltirraBootStorageDirtyMaskSelectionAndFormatting(ATPortableTestContext& context) {
	Machine machine;
	LoadMixedStorage(machine,true);
	ATSimulator& simulator=*machine.sim;
	AT_PORTABLE_TEST_ASSERT(context,simulator.IsStorageDirty(kATStorageId_Disk));
	AT_PORTABLE_TEST_ASSERT(context,simulator.IsStorageDirty(kATStorageId_Cartridge));
	AT_PORTABLE_TEST_ASSERT(context,simulator.IsStorageDirty(kATStorageId_Tape));

	vdfastvector<ATStorageId> ids;
	simulator.GetDirtyStorage(ids,kATStorageTypeMask_Disk);
	AT_PORTABLE_TEST_ASSERT(context,ids.size()==1 && ids[0]==kATStorageId_Disk);
	ids.clear(); simulator.GetDirtyStorage(ids,kATStorageTypeMask_Cartridge);
	AT_PORTABLE_TEST_ASSERT(context,ids.size()==1 && ids[0]==kATStorageId_Cartridge);
	ids.clear(); simulator.GetDirtyStorage(ids,kATStorageTypeMask_Tape);
	AT_PORTABLE_TEST_ASSERT(context,ids.size()==1 && ids[0]==kATStorageId_Tape);

	const VDStringW message=ATBuildStorageDiscardMessage(simulator,nullptr,L"OK to discard?",false,kATStorageTypeMask_All);
	const VDStringW expected(L"The following modified items have not been saved:\n\n\tDisk (D1:)\n\tCartridge\n\tTape\n\nOK to discard?");
	AT_PORTABLE_TEST_ASSERT(context,message==expected);
	const VDStringW memoryMessage=ATBuildStorageDiscardMessage(simulator,nullptr,L"OK?",false,kATStorageTypeMask_All,true);
	AT_PORTABLE_TEST_ASSERT(context,Contains(memoryMessage,L"\tContents of emulation memory\n"));
	return true;
}

bool ATTestAltirraBootStorageReplacementPromptIgnoresUnselectedDirtySlots(ATPortableTestContext& context) {
	Machine machine;
	machine.Boot();
	LoadDisk(*machine.sim,0,0x11,true);
	LoadDisk(*machine.sim,1,0x22,true);
	const VDStringW replacement=ATBuildStorageDiscardMessage(*machine.sim,nullptr,L"Replace?",false,0,false,kATStorageId_Disk);
	AT_PORTABLE_TEST_ASSERT(context,Contains(replacement,L"Disk (D1:)"));
	AT_PORTABLE_TEST_ASSERT(context,!Contains(replacement,L"D2:"));
	const VDStringW selected=ATBuildStorageDiscardMessage(*machine.sim,nullptr,L"Replace?",false,kATStorageTypeMask_Disk,false,kATStorageId_Disk);
	AT_PORTABLE_TEST_ASSERT(context,Contains(selected,L"Disk (D1:)"));
	AT_PORTABLE_TEST_ASSERT(context,Contains(selected,L"Disk (D2:)"));
	const size_t first=selected.find(L"Disk (D1:)");
	AT_PORTABLE_TEST_ASSERT(context,first!=VDStringW::npos && selected.find(L"Disk (D1:)",first+1)==VDStringW::npos);
	return true;
}

bool ATTestAltirraBootStoragePromptPreservesMachine(ATPortableTestContext& context) {
	Machine machine;
	LoadMixedStorage(machine,true);
	ATSimulator& simulator=*machine.sim;
	const uint64 tick=simulator.GetScheduler()->GetTick64();
	const uint16 pc=simulator.GetCPU().GetInsnPC();
	const uint32 coldStart=simulator.GetColdStartId();
	const VDStringW prompt=ATBuildStorageDiscardMessage(simulator,nullptr,L"OK to discard?",false,kATBootUnloadDefaultMask);
	AT_PORTABLE_TEST_ASSERT(context,!prompt.empty());
	// Building a prompt only reads the machine; actual cancellation is tested in each host.
	AT_PORTABLE_TEST_ASSERT(context,simulator.GetDiskInterface(0).IsDiskLoaded() && simulator.IsCartridgeAttached(0) && simulator.GetCassette().IsLoaded());
	AT_PORTABLE_TEST_ASSERT(context,simulator.GetProgramLoader() && simulator.GetScheduler()->GetTick64()==tick && simulator.GetCPU().GetInsnPC()==pc && simulator.GetColdStartId()==coldStart);
	return true;
}

bool ATTestAltirraBootStorageUnloadMaskPreservesOtherMedia(ATPortableTestContext& context) {
	for(const uint32 mask:{kATStorageTypeMask_Disk,kATStorageTypeMask_Cartridge,kATStorageTypeMask_Tape}) {
		Machine machine;
		LoadMixedStorage(machine,false);
		ATSimulator& simulator=*machine.sim;
		AT_PORTABLE_TEST_ASSERT(context,simulator.GetDiskInterface(0).IsDiskLoaded() && simulator.IsCartridgeAttached(0) && simulator.GetCassette().IsLoaded() && simulator.GetProgramLoader());
		ATUnloadStorageForBoot(simulator,mask);
		AT_PORTABLE_TEST_ASSERT(context,simulator.GetDiskInterface(0).IsDiskLoaded()==!(mask&kATStorageTypeMask_Disk));
		AT_PORTABLE_TEST_ASSERT(context,simulator.IsCartridgeAttached(0)==!(mask&kATStorageTypeMask_Cartridge));
		AT_PORTABLE_TEST_ASSERT(context,simulator.GetCassette().IsLoaded()==!(mask&kATStorageTypeMask_Tape));
		AT_PORTABLE_TEST_ASSERT(context,!simulator.GetProgramLoader());
	}
	return true;
}

bool ATTestAltirraBootStorageZeroMaskStillUnloadsProgramOnly(ATPortableTestContext& context) {
	Machine machine;
	LoadMixedStorage(machine,false);
	ATSimulator& simulator=*machine.sim;
	ATUnloadStorageForBoot(simulator,0);
	AT_PORTABLE_TEST_ASSERT(context,simulator.GetDiskInterface(0).IsDiskLoaded() && simulator.IsCartridgeAttached(0) && simulator.GetCassette().IsLoaded());
	AT_PORTABLE_TEST_ASSERT(context,!simulator.GetProgramLoader());
	return true;
}
