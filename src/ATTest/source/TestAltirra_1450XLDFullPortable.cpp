#include <cstdio>
#include <at/attest/portabletest.h>
#include "disk1450portablefixture.h"
#include "hardware1400portablefixture.h"
using namespace Disk1450Portable;
namespace {
	Code SectorProgram(Model model,bool write) {
		Code code; code.P2(0x10); FDCWrite(code,model,1,20); FDCWrite(code,model,2,4); FDCWrite(code,model,0,write ? 0xA8 : 0x88);
		code.Emit({0xB9,0,0xBB,128}); // R1=RAM pointer, R3=byte count.
		code.Label("wait"); FDCRead(code,model,0); code.Emit({0x53,2}); code.Jump(0xC6,"wait");
		if (write) {
			code.P1(RAMSelect(model)); code.Emit({0xF9,0xA8,0x80,0xAA});
			code.P1(FDCSelect(model,3)); code.Emit({0xFA,0x37,0x90}); // Image bytes are inverted at the FDC boundary.
		} else {
			FDCRead(code,model,3); code.Emit({0x37,0xAA});
			code.P1(RAMSelect(model)); code.Emit({0xF9,0xA8,0xFA,0x90});
		}
		code.Emit({0x19}); code.Jump(0xEB,"wait");
		code.P1(0x90); code.A(0xA6); code.Emit({0x90}); code.Halt(); return code;
	}
}
bool ATTestAltirra1450FullCPU(ATPortableTestContext& context) {
	for (auto model:{Model::Full,Model::TONG}) { Machine f(model); Code code; code.A(0x5A); code.Emit({0xA8}); code.Halt(); f.Program(code); f.Run(1000);
		AT_PORTABLE_TEST_ASSERT(context,f.State().m8048.mReg[0][0]==0x5A && f.Target().DebugReadByte(0x1000)==0x5A && f.Target().GetDisasmMode()==kATDebugDisasmMode_8048 && std::abs(f.Target().GetDisplayCPUClock()-10000000)<1);
	}
	return true;
}
bool ATTestAltirra1450FullPorts(ATPortableTestContext& context) {
	for (auto model:{Model::Full,Model::TONG}) { Machine f(model); Code code; code.P1(0x98); code.Emit({0x09,0xAA}); code.P2(0x10); code.Emit({0x0A,0xAB}); code.Halt(); f.Program(code); f.Run(1000);
		const auto state=f.State(); AT_PORTABLE_TEST_ASSERT(context,state.m8048.mReg[0][2]==0x98 && state.m8048.mReg[0][3]==0x10 && state.m8048.mP1==0x98 && state.m8048.mP2==0x10);
	}
	return true;
}
bool ATTestAltirra1450FullRAM(ATPortableTestContext& context) {
	for (auto model:{Model::Full,Model::TONG}) { Machine f(model); Code code; code.P1(RAMSelect(model)); code.R0(0); code.Emit({0xB9,0}); code.A(0x55);
		code.Label("write"); code.Emit({0x90,0x18,0x03,37}); code.Jump(0xE9,"write"); code.Halt(); f.Program(code); f.Run(20000);
		Bytes bytes(256); f.Target().DebugReadMemory(0x1100,bytes.data(),uint32(bytes.size())); AT_PORTABLE_TEST_ASSERT(context,bytes==Pattern(256,0x55));
		f.Target().WriteByte(0x117F,0xA6); Code read; read.P1(RAMSelect(model)); read.R0(0x7F); read.Emit({0x80,0xAA}); read.Halt(); f.Program(read); f.Run(1000);
		AT_PORTABLE_TEST_ASSERT(context,f.State().m8048.mReg[0][2]==0xA6);
	}
	return true;
}
bool ATTestAltirra1450FullLatchEcho(ATPortableTestContext& context) {
	for (auto model:{Model::Full,Model::TONG}) { Machine f(model); Code code; code.P1(0x90); code.P2(0x20); code.R0(0);
		code.Label("wait"); code.Jump(0x26,"wait"); code.Emit({0x08,0x90}); code.P1(0x10); code.P1(0x90); code.Jump(0x04,"wait");
		f.Program(code); f.Run(200); f.Select(); unsigned index=0;
		for (uint8 byte:{uint8(0),uint8(1),uint8(0x80),uint8(0x55),uint8(0xFF)}) {
			f.Write(uint16(0xD110+(index++&3)),byte); AT_PORTABLE_TEST_ASSERT(context,f.Busy()); f.Run(500);
			for (uint16 address:{uint16(0xD114),uint16(0xD115),uint16(0xD116),uint16(0xD117)}) AT_PORTABLE_TEST_ASSERT(context,!f.Busy() && f.Debug(address)==byte && f.Read(address)==byte);
		}
	}
	return true;
}
bool ATTestAltirra1450FullBusyGate(ATPortableTestContext& context) {
	for (auto model:{Model::Full,Model::TONG}) { Machine f(model); Code code; code.P1(0x10); code.P2(0x20); code.Halt(); f.Program(code); f.Run(1000); f.Select();
		f.Write(0xD110,0xA6); AT_PORTABLE_TEST_ASSERT(context,!f.Busy() && f.Read(0xD114)==0);
	}
	return true;
}
bool ATTestAltirra1450FullAttention(ATPortableTestContext& context) {
	for (auto model:{Model::Full,Model::TONG}) { Machine f(model); Code code; code.P1(0x90); code.R0(0); code.Label("wait"); code.Jump(0x46,"wait"); code.A(0xA6); code.Emit({0x90}); code.Halt(); f.Program(code); f.Run(200); f.Select();
		AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD114)==0); f.device->SetDiskAttn(true); f.Run(200); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD114)==0xA6);
	}
	return true;
}
bool ATTestAltirra1450FullBusCapacitance(ATPortableTestContext& context) {
	for (auto model:{Model::Full,Model::TONG}) { Machine f(model); Code code; code.P1(0x90); code.P2(0); code.R0(0); code.A(0x5A); code.Emit({0x90,0x08,0xAA,0x80,0xAB}); code.Halt(); f.Program(code); f.Run(1000); f.Select();
		const auto state=f.State(); const uint8 expected=model==Model::Full ? 0x5A : 0;
		AT_PORTABLE_TEST_ASSERT(context,state.m8048.mReg[0][2]==expected && state.m8048.mReg[0][3]==expected && f.Read(0xD114)==0x5A);
	}
	return true;
}
bool ATTestAltirra1450FullFDCRegisters(ATPortableTestContext& context) {
	for (auto model:{Model::Full,Model::TONG}) { Machine f(model); Code code; code.P2(0x10); FDCWrite(code,model,1,37); FDCWrite(code,model,2,18); FDCRead(code,model,1); code.Emit({0xAB}); FDCRead(code,model,2); code.Emit({0xAC}); code.Halt(); f.Program(code); f.Run(1000);
		AT_PORTABLE_TEST_ASSERT(context,f.FDC().DebugReadByte(1)==37 && f.FDC().DebugReadByte(2)==18 && f.State().m8048.mReg[0][3]==37 && f.State().m8048.mReg[0][4]==18);
	}
	return true;
}
bool ATTestAltirra1450FullWriteProtect(ATPortableTestContext& context) {
	for (auto model:{Model::Full,Model::TONG}) { Machine f(model); Code code; code.P2(0x10); code.Halt(); f.Program(code); f.Run(1000);
		f.disks.slot.mDisk.SetWriteMode(kATMediaWriteMode_RO); AT_PORTABLE_TEST_ASSERT(context,f.FDC().DebugReadByte(0)&0x40);
		f.disks.slot.mDisk.SetWriteMode(kATMediaWriteMode_VRW); AT_PORTABLE_TEST_ASSERT(context,!(f.FDC().DebugReadByte(0)&0x40));
	}
	return true;
}
bool ATTestAltirra1450FullDriveSelect(ATPortableTestContext& context) {
	for (auto model:{Model::Full,Model::TONG}) for (uint8 selection:{uint8(0),uint8(1),uint8(2),uint8(3)}) { Machine f(model); Code code; code.P2(uint8(0x10+(selection<<6))); code.Halt(); f.Program(code); f.Run(1000);
		const bool selected=model==Model::Full || !selection;
		AT_PORTABLE_TEST_ASSERT(context,bool(f.FDC().DebugReadByte(0)&0x80)==!selected && f.disks.slot.mbMotor==selected);
	}
	return true;
}
bool ATTestAltirra1450FullReadSector(ATPortableTestContext& context) {
	bool success=true;
	for (auto model:{Model::Full,Model::TONG}) { Machine f(model); const auto expected=Pattern(); f.Fill(20*18+4,expected); f.Program(SectorProgram(model,false)); f.Run(2000000); f.Select();
		Bytes bytes(128); f.Target().DebugReadMemory(0x1100,bytes.data(),uint32(bytes.size()));
		const bool ok=f.Read(0xD114)==0xA6 && bytes==expected && !(f.FDC().DebugReadByte(0)&0x1C) && f.FDC().GetIrqStatus(); success &= ok;
		if (!ok) std::fprintf(stderr,"1450 read model %u: latch $%02X, FDC $%02X, PC $%03X, first byte $%02X\n",unsigned(model),unsigned(f.Read(0xD114)),unsigned(f.FDC().DebugReadByte(0)),unsigned(f.State().m8048.mPC),unsigned(bytes[0]));
	}
	AT_PORTABLE_TEST_ASSERT(context,success);
	return true;
}
bool ATTestAltirra1450FullWriteSector(ATPortableTestContext& context) {
	bool success=true;
	for (auto model:{Model::Full,Model::TONG}) { Machine f(model); const auto expected=Pattern(128,0xA6); f.Program(SectorProgram(model,true)); f.Target().WriteMemory(0x1100,expected.data(),uint32(expected.size())); f.Run(2000000); f.Select();
		const bool ok=f.Read(0xD114)==0xA6 && f.Stored(20*18+4)==expected && !(f.FDC().DebugReadByte(0)&0x1C) && f.FDC().GetIrqStatus(); success &= ok;
		if (!ok) std::fprintf(stderr,"1450 write model %u: latch $%02X, FDC $%02X, PC $%03X, first byte $%02X\n",unsigned(model),unsigned(f.Read(0xD114)),unsigned(f.FDC().DebugReadByte(0)),unsigned(f.State().m8048.mPC),unsigned(f.Stored(20*18+4)[0]));
	}
	AT_PORTABLE_TEST_ASSERT(context,success);
	return true;
}
bool ATTestAltirra1450FullSeek(ATPortableTestContext& context) {
	for (auto model:{Model::Full,Model::TONG}) { Machine f(model); Code code; code.P2(0x10); FDCWrite(code,model,0,3); code.Halt(); f.Program(code); f.Run(2000000);
		AT_PORTABLE_TEST_ASSERT(context,f.FDC().GetIrqStatus() && f.FDC().DebugReadByte(1)==0 && (f.FDC().DebugReadByte(0)&4));
	}
	return true;
}
bool ATTestAltirra1450FullHeadReset(ATPortableTestContext& context) {
	for (auto model:{Model::Full,Model::TONG}) { Machine f(model); Code code; code.P2(0x10); code.Halt(); f.Program(code); f.Run(1000);
		AT_PORTABLE_TEST_ASSERT(context,!(f.FDC().DebugReadByte(0)&4));
		f.device->ColdReset(); f.Run(1000); AT_PORTABLE_TEST_ASSERT(context,!(f.FDC().DebugReadByte(0)&4));
	}
	return true;
}
bool ATTestAltirra1450FullMediaChange(ATPortableTestContext& context) {
	for (auto model:{Model::Full,Model::TONG}) { Machine f(model); Code code; code.P2(0x10); code.Halt(); f.Program(code); f.Run(1000); f.disks.slot.mDisk.UnloadDisk(); f.Run(114);
		AT_PORTABLE_TEST_ASSERT(context,(f.FDC().DebugReadByte(0)&0xC0)==0xC0); f.Run(20000); AT_PORTABLE_TEST_ASSERT(context,f.FDC().DebugReadByte(0)&0x40);
		f.Run(90000); AT_PORTABLE_TEST_ASSERT(context,(f.FDC().DebugReadByte(0)&0xC0)==0x80);
		f.disks.slot.mDisk.CreateDisk(720,3,128); f.disks.slot.mDisk.SetWriteMode(kATMediaWriteMode_VRW); f.Run(300000);
		AT_PORTABLE_TEST_ASSERT(context,!(f.FDC().DebugReadByte(0)&0xC0));
	}
	return true;
}
bool ATTestAltirra1450FullMediaRemoval(ATPortableTestContext& context) {
	for (auto model:{Model::Full,Model::TONG}) { Machine f(model); f.Program(SectorProgram(model,false)); f.Run(2000); f.disks.slot.mDisk.UnloadDisk(); f.Run(2000000); AT_PORTABLE_TEST_ASSERT(context,f.FDC().DebugReadByte(0)&0x80); }
	return true;
}
bool ATTestAltirra1450FullShutdownLive(ATPortableTestContext& context) {
	for (auto model:{Model::Full,Model::TONG}) { Machine f(model); f.Program(SectorProgram(model,false)); f.Run(2000); f.disks.slot.mDisk.UnloadDisk(); f.Stop(); f.device->SetDiskAttn(true); f.device->OnAudioModeChanged(); f.device->ReadByte(0xD114); f.Run(1000000); f.device->Shutdown();
		AT_PORTABLE_TEST_ASSERT(context,!f.Busy() && !f.pbi.IsROMOverlayActive() && f.disks.slot.mDisk.GetClientCount()==0 && !f.disks.slot.mbMotor);
	}
	return true;
}
bool ATTestAltirra1450FullHistory(ATPortableTestContext& context) {
	for (auto model:{Model::Full,Model::TONG}) { Machine f(model); f.History().SetHistoryEnabled(true); f.Run(2000);
		const auto range=f.History().GetHistoryRange(); AT_PORTABLE_TEST_ASSERT(context,range.second-range.first>=16 && std::abs(f.History().GetTimestampFrequency()-10000000.0/15)<1);
		const ATCPUHistoryEntry *entries[16] {}; AT_PORTABLE_TEST_ASSERT(context,f.History().ExtractHistory(entries,range.first,16)==16);
		for (auto *entry:entries) AT_PORTABLE_TEST_ASSERT(context,entry && entry->mPC<4096);
		f.History().SetHistoryEnabled(false); AT_PORTABLE_TEST_ASSERT(context,!f.History().GetHistoryEnabled());
	}
	return true;
}
bool ATTestAltirra1450FullDebugStep(ATPortableTestContext& context) {
	for (auto model:{Model::Full,Model::TONG}) { Machine f(model); Code code; code.A(0x5A); code.Halt(); f.Program(code); bool done=false,success=false;
		AT_PORTABLE_TEST_ASSERT(context,f.Execution().StepInto([&](bool ok) { done=true; success=ok; }));
		for (unsigned n=0;n<2000 && !done;++n) { f.Run(1); if (!done) f.Execution().StepUpdate(); }
		AT_PORTABLE_TEST_ASSERT(context,done && success && f.State().m8048.mA==0x5A);
	}
	return true;
}
bool ATTestAltirra1450ImageSupport(ATPortableTestContext& context) {
	struct Case { uint32 size,tracks,sides,sectors; bool mfm,standard,tong; };
	const Case cases[]={{128,40,1,18,false,true,true},{128,40,1,26,true,true,true},{256,40,1,18,true,false,true},{128,40,2,18,false,false,true},{128,80,1,18,false,false,false},{256,40,2,26,true,false,false},{128,40,1,26,false,false,true}};
	for (auto model:{Model::HighLevel,Model::Full,Model::TONG}) { Machine f(model); for (const auto& test:cases) { Config config; config.size=test.size; config.tracks=test.tracks; config.sides=test.sides; config.sectors=test.sectors; config.mfm=test.mfm; Disks disks(config);
		AT_PORTABLE_TEST_ASSERT(context,f.device->IsImageSupported(*disks.slot.mDisk.GetDiskImage())==(model==Model::TONG ? test.tong : test.standard));
	} }
	return true;
}
bool ATTestAltirra1450Audio(ATPortableTestContext& context) {
	for (auto model:{Model::HighLevel,Model::Full,Model::TONG}) { Config config; config.model=model; config.sounds=true; Machine f(config);
		if (model==Model::HighLevel) { f.Post(); f.Command(0x52,4); f.Request(); f.Receive(129); }
		else { Code code; code.P2(0x10); code.Halt(); f.Program(code); f.Run(1000); }
		AT_PORTABLE_TEST_ASSERT(context,ModemSoundPortable::Audible(f.Audio()));
		f.disks.slot.mDisk.SetDriveSoundsEnabled(false); AT_PORTABLE_TEST_ASSERT(context,!ModemSoundPortable::Audible(f.Audio()));
	}
	return true;
}
bool ATTestAltirra1450Uninitialized(ATPortableTestContext& context) {
	for (auto model:{Model::HighLevel,Model::Full,Model::TONG}) { vdrefptr<AT1450XLDiskDevice> device {new AT1450XLDiskDevice(model!=Model::HighLevel,model==Model::TONG)}; device->ColdReset(); device->WarmReset(); device->Shutdown(); device->Shutdown(); AT_PORTABLE_TEST_ASSERT(context,device->ReadPBIStatus(0,false)==0); }
	return true;
}
bool ATTestAltirra1450MissingServices(ATPortableTestContext& context) {
	for (auto model:{Model::HighLevel,Model::Full,Model::TONG}) { vdrefptr<AT1450XLDiskDevice> device {new AT1450XLDiskDevice(model!=Model::HighLevel,model==Model::TONG)}; bool threw=false; try { device->Init(); } catch (const MyError&) { threw=true; } AT_PORTABLE_TEST_ASSERT(context,threw); }
	return true;
}
bool ATTestAltirra1450VerifyDelay(ATPortableTestContext& context) {
	uint64 duration[2] {}; unsigned index=0;
	for (uint8 command:{uint8(0x50),uint8(0x57)}) { Machine f; f.Post(); AT_PORTABLE_TEST_ASSERT(context,f.Command(command,4)==0x41 && f.SendData(Pattern()) && f.Request()==0x41);
		const uint64 start=f.core->mScheduler.GetTick64(); AT_PORTABLE_TEST_ASSERT(context,f.Request()==0x43); duration[index++]=f.core->mScheduler.GetTick64()-start;
	}
	AT_PORTABLE_TEST_ASSERT(context,std::abs(sint64(duration[1])-sint64(duration[0])-372869)<=114); return true;
}
bool ATTestAltirra1450DirtyNotification(ATPortableTestContext& context) {
	Machine f; f.disks.slot.mDisk.SaveDiskAs(f.files.File(L"written.atr").c_str(),kATDiskImageFormat_ATR); f.disks.slot.mDisk.SetWriteMode(kATMediaWriteMode_VRW);
	AT_PORTABLE_TEST_ASSERT(context,!f.Image().IsDirty()); unsigned notifications=0; vdfunction<void()> changed=[&] { ++notifications; }; DiskStateBinding binding(f.disks.slot.mDisk,changed); f.Post();
	AT_PORTABLE_TEST_ASSERT(context,f.Command(0x50,4)==0x41 && f.SendData(Pattern()) && f.Request()==0x41 && f.Request()==0x43 && f.Image().IsDirty() && notifications>0); return true;
}
bool ATTestAltirra1450AttentionBridge(ATPortableTestContext& context) {
	Disks disks; Hardware1400Portable::Machine board; board.manager.RegisterService<IATDiskDriveManager>(&disks);
	vdrefptr<AT1450XLDiskDevice> controller {static_cast<AT1450XLDiskDevice *>(board.manager.AddDevice(&g_ATDeviceDef1450XLDiskController,{}))};
	board.device->SetOnDiskAttn([controller](bool state) { controller->SetDiskAttn(state); }); board.Advance(4116477+114);
	board.Select(1); const uint8 read[]={0x31,0x52,4,0}; uint8 checksum=ATComputeSIOChecksum(read,4);
	for (auto byte:read) board.Write(0xD110,byte); board.Write(0xD110,checksum); board.Write(0xD110,0); board.Advance(1000000);
	for (unsigned i=0;i<129;++i) { board.Write(0xD110,0); board.Advance(200); }
	board.Write(0xD110,0); AT_PORTABLE_TEST_ASSERT(context,controller->ReadPBIStatus(0,false)&1);
	board.Select(2); board.Write(0xD108,0x80); AT_PORTABLE_TEST_ASSERT(context,board.device->GetDiskAttnState() && !(controller->ReadPBIStatus(0,false)&1));
	board.Select(1); const uint8 status[]={0x31,0x53,1,0}; for (auto byte:status) board.Write(0xD110,byte); board.Write(0xD110,ATComputeSIOChecksum(status,4));
	AT_PORTABLE_TEST_ASSERT(context,board.Read(0xD114)==0x41); board.device->SetOnDiskAttn({}); return true;
}
