#include <cstdio>
#include <at/attest/portabletest.h>
#include "modem1030fullportablefixture.h"
using namespace Modem1030FullPortable;
bool ATTestAltirraModem1030FullInterfaces(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { Machine f(is835); ATDeviceInfo info {}; f.device->GetDeviceInfo(info);
		const uint32 ids[]={IATDeviceFirmware::kTypeID,IATDeviceSIO::kTypeID,IATDeviceScheduling::kTypeID,IATDeviceDebugTarget::kTypeID,IATDebugTargetHistory::kTypeID,IATDebugTargetExecutionControl::kTypeID};
		for (uint32 id:ids) AT_PORTABLE_TEST_ASSERT(context,f.device->AsInterface(id));
		AT_PORTABLE_TEST_ASSERT(context,!f.device->AsInterface(0x12345678) && info.mpDef==(is835 ? &g_ATDeviceDef835Full : &g_ATDeviceDef1030Full) && f.device->GetDisasmMode()==kATDebugDisasmMode_8048 && std::abs(f.device->GetDisplayCPUClock()-4032000)<1);
	}
	return true;
}
bool ATTestAltirraModem1030FullFirmwareMap(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { Machine f(is835);
		for (unsigned i=0;i<4096;++i) AT_PORTABLE_TEST_ASSERT(context,f.device->DebugReadByte(i)==f.internal[is835 ? i&1023 : i]);
		const uint8 before=f.device->DebugReadByte(0); f.device->WriteByte(0,0xA6); AT_PORTABLE_TEST_ASSERT(context,f.device->DebugReadByte(0)==before && f.device->GetFirmwareStatus()==ATDeviceFirmwareStatus::OK && !f.device->GetWritableFirmwareDesc(0) && !f.device->IsWritableFirmwareDirty(0));
	}
	return true;
}
bool ATTestAltirraModem1030FullFirmwareStable(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { Machine f(is835); AT_PORTABLE_TEST_ASSERT(context,!f.Reload()); f.internal[17]^=0x5A; AT_PORTABLE_TEST_ASSERT(context,f.Reload() && !f.Reload()); }
	return true;
}
bool ATTestAltirraModem1030FullFirmwareMissing(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { Machine f(is835); f.firmware.RemoveFirmware(ATGetFirmwareIdFromPath(f.files.File(L"ModemInternal.ROM").c_str())); f.device->ReloadFirmware(); AT_PORTABLE_TEST_ASSERT(context,f.device->GetFirmwareStatus()!=ATDeviceFirmwareStatus::OK); }
	return true;
}
bool ATTestAltirraModem1030FullFirmwareTruncated(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { Machine f(is835); f.internal.resize(2); f.Reload(); AT_PORTABLE_TEST_ASSERT(context,f.device->GetFirmwareStatus()!=ATDeviceFirmwareStatus::OK); }
	return true;
}
bool ATTestAltirraModem1030FullExternalFirmware(ATPortableTestContext& context) {
	Machine f; f.external.resize(2); f.Reload(); AT_PORTABLE_TEST_ASSERT(context,f.device->GetFirmwareStatus()!=ATDeviceFirmwareStatus::OK); return true;
}
bool ATTestAltirraModem1030FullCPU(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { Machine f(is835); Code code; code.A(0x5A); code.Emit({0xA8}); code.Halt(); f.Program(code); f.Run(1000);
		AT_PORTABLE_TEST_ASSERT(context,f.State().m8048.mReg[0][0]==0x5A && f.RAM(0)==0x5A); f.device->WriteByte(0x1007,0xA6); AT_PORTABLE_TEST_ASSERT(context,f.State().m8048.mReg[0][7]==0xA6);
	}
	return true;
}
bool ATTestAltirraModem1030FullProgramBanks(ATPortableTestContext& context) {
	Machine f; Code code; code.Emit({0xF5,0x04,0x20}); f.Install(code); f.internal[0x820]=0x23; f.internal[0x821]=0xA6; f.internal[0x822]=0xAA; f.internal[0x823]=4; f.internal[0x824]=0x23; f.Reload(); f.device->PeripheralColdReset(); f.Run(1000);
	AT_PORTABLE_TEST_ASSERT(context,f.State().m8048.mReg[0][2]==0xA6 && f.State().m8048.mPC>=0x800); return true;
}
bool ATTestAltirraModem1030FullExternalROMBanks(ATPortableTestContext& context) {
	Machine f; Code code; code.Emit({0xB8,0,0x80,0xAA}); code.Halt(); f.Install(code);
	for (unsigned bank=0;bank<32;++bank) { f.Ports(f.IdleP1(),uint8(0xE0|bank)); auto state=f.State(); state.m8048.mPC=0; f.device->SetExecState(state); f.Run(100);
		if (f.State().m8048.mReg[0][2]!=f.external[bank<<8]) std::fprintf(stderr,"1030 XROM bank %u: actual $%02X expected $%02X P2 $%02X PC $%03X\n",bank,unsigned(f.State().m8048.mReg[0][2]),unsigned(f.external[bank<<8]),unsigned(f.State().m8048.mP2),unsigned(f.State().m8048.mPC));
		AT_PORTABLE_TEST_ASSERT(context,f.State().m8048.mReg[0][2]==f.external[bank<<8]);
	}
	return true;
}
bool ATTestAltirraModem1030Full835ExternalBus(ATPortableTestContext& context) {
	Machine f(true); Code code; code.Emit({0xB8,0xA6,0x80,0xAA}); code.Halt(); f.Execute(code); f.Run(1000); AT_PORTABLE_TEST_ASSERT(context,f.State().m8048.mReg[0][2]==0xFF); return true;
}
bool ATTestAltirraModem1030FullLoopback(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { Machine f(is835); for (bool bit:{false,true}) {
		const uint8 p1=is835 ? f.IdleP1() : uint8(f.IdleP1()|1), p2=uint8((f.IdleP2()| (is835 ? 4 : 0)) & (bit ? 0xFF : 0x7F)); f.Ports(p1,p2);
		AT_PORTABLE_TEST_ASSERT(context,f.T(0)==bit && !(f.PinPort(0)&0x40));
	} }
	return true;
}
bool ATTestAltirraModem1030FullReadyPin(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { Machine f(is835); for (bool ready:{false,true}) { f.host->mManager.SetReadyState(ready); AT_PORTABLE_TEST_ASSERT(context,bool(f.PinPort(0)&2)==ready); } }
	return true;
}
bool ATTestAltirraModem1030FullAudioGate(ATPortableTestContext& context) {
	for (bool ate:{false,true}) for (bool squelch:{false,true}) for (bool reverse:{false,true}) for (bool romBit:{false,true}) {
		Machine f; uint8 p1=uint8((f.IdleP1()|0x80)&(ate ? 0xFF : 0xFB)), p2=uint8(f.IdleP2()&(squelch ? 0xFF : 0xDF)&(romBit ? 0xFF : 0xFB));
		f.Ports(f.IdleP1(),uint8(p2^0x20));
		if (reverse) { f.Ports(f.IdleP1(),p2); f.Ports(p1,p2); } else { f.Ports(p1,uint8(p2^0x20)); f.Ports(p1,p2); }
		AT_PORTABLE_TEST_ASSERT(context,bool(f.audio.tap)==(!ate && squelch));
	}
	return true;
}
bool ATTestAltirraModem1030FullSettings(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { Machine f(is835); ATPropertySet settings; f.device->GetSettings(settings); settings.SetBool("telnet",false); settings.SetBool("outbound",false); AT_PORTABLE_TEST_ASSERT(context,f.device->SetSettings(settings)); ATPropertySet actual; f.device->GetSettings(actual); AT_PORTABLE_TEST_ASSERT(context,!actual.GetBool("telnet") && !actual.GetBool("outbound")); }
	return true;
}
bool ATTestAltirraModem1030FullHostReset(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { Machine f(is835); Code code; code.Emit({0xBB,0xA6}); code.Halt(); f.Program(code); f.Run(1000);
		f.device->WarmReset(); f.device->ComputerColdReset(); AT_PORTABLE_TEST_ASSERT(context,f.State().m8048.mReg[0][3]==0xA6);
		f.device->PeripheralColdReset(); AT_PORTABLE_TEST_ASSERT(context,f.RAM(3)==0);
	}
	return true;
}
bool ATTestAltirraModem1030FullHistory(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { Machine f(is835); f.device->SetHistoryEnabled(true); f.Run(2000); const auto range=f.device->GetHistoryRange(); AT_PORTABLE_TEST_ASSERT(context,range.second-range.first>=16 && std::abs(f.device->GetTimestampFrequency()-268800)<1);
		const ATCPUHistoryEntry *entries[16] {}; AT_PORTABLE_TEST_ASSERT(context,f.device->ExtractHistory(entries,range.first,16)==16); for (auto *entry:entries) AT_PORTABLE_TEST_ASSERT(context,entry && entry->mPC<4096);
		f.device->SetHistoryEnabled(false);
	}
	return true;
}
bool ATTestAltirraModem1030FullStep(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { Machine f(is835); Code code; code.A(0x5A); code.Halt(); f.Program(code); bool done=false,success=false;
		AT_PORTABLE_TEST_ASSERT(context,f.device->StepInto([&](bool ok) { done=true; success=ok; })); for (unsigned i=0;i<2000 && !done;++i) { f.Run(1); if (!done) f.device->StepUpdate(); }
		AT_PORTABLE_TEST_ASSERT(context,done && success && f.State().m8048.mA==0x5A);
	}
	return true;
}
bool ATTestAltirraModem1030FullShutdown(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { Machine f(is835); f.Begin(0xA6); f.Run(100); f.Stop(); f.Run(100000); f.device->Shutdown(); AT_PORTABLE_TEST_ASSERT(context,!f.audio.tap && f.indicators.cleared); }
	return true;
}
bool ATTestAltirraModem1030FullRestart(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { Machine f(is835); f.Stop(); f.Restart(); Code code; code.A(0xA6); code.Emit({0xAA}); code.Halt(); f.Program(code); f.Run(1000); AT_PORTABLE_TEST_ASSERT(context,f.State().m8048.mReg[0][2]==0xA6); }
	return true;
}
bool ATTestAltirraModem1030FullUninitialized(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { vdrefptr<ATDevice1030Full> device {new ATDevice1030Full(is835)}; device->WarmReset(); device->ComputerColdReset(); device->PeripheralColdReset(); device->Shutdown(); device->Shutdown(); ATPropertySet settings; device->GetSettings(settings); AT_PORTABLE_TEST_ASSERT(context,settings.GetBool("outbound")); }
	return true;
}
bool ATTestAltirraModem1030FullMissingServices(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { vdrefptr<ATDevice1030Full> device {new ATDevice1030Full(is835)}; bool threw=false; try { device->Init(); } catch (const MyError&) { threw=true; } AT_PORTABLE_TEST_ASSERT(context,threw); }
	return true;
}
bool ATTestAltirraModem1030FullDestruction(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { Machine f(is835); f.Stop(); auto& pia=f.host->mMachine.mChips.mPIA; pia.WriteByte(3,0x3C);
		vdrefptr<ATDevice1030Full> direct {new ATDevice1030Full(is835)}; direct->SetManager(&f.manager); f.Bind(*direct); direct->Init(); direct->PeripheralColdReset();
		ATCPUExecState state {}; direct->GetExecState(state); state.m8048.mP1&=uint8(~0x20); direct->SetExecState(state); AT_PORTABLE_TEST_ASSERT(context,pia.ReadByte(3)&0x80); pia.ReadByte(1);
		direct->OnBeginReceiveByte(0,false,5966); direct=nullptr;
		f.host->mManager.SetSIOInterrupt(f.device,true); AT_PORTABLE_TEST_ASSERT(context,pia.ReadByte(3)&0x80); f.host->mManager.SetSIOInterrupt(f.device,false);
		f.Command(true); f.Run(100000); f.Command(false); f.Run(100000); AT_PORTABLE_TEST_ASSERT(context,!f.audio.tap);
	}
	return true;
}
