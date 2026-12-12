#include <at/attest/portabletest.h>
#include "u1mbportablefixture.h"
using namespace U1MBPortable;
bool ATTestAltirraU1MBStateRegisters(ATPortableTestContext& context) {
	Machine f; f.SDX(0x87); f.UAUX(0x53); f.UPBI(0x30); f.UCTL(0x8B); f.PortB(0xFD); auto state=f.Save(); f.device->ColdReset(); f.Load(state);
	AT_PORTABLE_TEST_ASSERT(context,!f.control.preLocked && f.Read(0xC000)==f.rom[0x78000] && f.Read(0xA000)==f.rom[0x66000] && f.device->IsSoundBoardEnabled() && f.device->GetVBXEPage()==0xD7 && f.control.stereo.OrDefaultFalse() && f.control.covox.OrDefaultFalse()); return true;
}
bool ATTestAltirraU1MBStatePBIEnable(ATPortableTestContext& context) {
	Machine f; f.UPBI(4); f.UCTL(0x83); auto state=f.Save(); f.device->ColdReset(); f.pbi.ColdReset(); f.Load(state); f.Select();
	AT_PORTABLE_TEST_ASSERT(context,f.device->IsPBIOverlayActive() && f.Read(0xD800)==f.rom[0x59800]); return true;
}
bool ATTestAltirraU1MBStatePBIBank(ATPortableTestContext& context) {
	Machine f; f.UPBI(4); f.UCTL(0x83); f.Select(); f.Write(0xD1BF,3); auto state=f.Save(); f.Write(0xD1BF,1); f.Load(state);
	AT_PORTABLE_TEST_ASSERT(context,f.device->IsPBIOverlayActive() && f.Read(0xD800)==f.rom[0x5F800]); return true;
}
bool ATTestAltirraU1MBStateSDXModule(ATPortableTestContext& context) {
	Machine f; f.SDX(0x80); auto enabled=f.Save(); f.UCTL(0x13); f.Load(enabled); f.SDX(2); AT_PORTABLE_TEST_ASSERT(context,f.device->IsLeftCartActive() && f.Read(0xA000)==f.rom[0x4000]);
	f.UCTL(0x13); auto disabled=f.Save(); f.device->ColdReset(); f.Load(disabled); f.SDX(2); AT_PORTABLE_TEST_ASSERT(context,!f.device->IsLeftCartActive()); return true;
}
bool ATTestAltirraU1MBStateHooks(ATPortableTestContext& context) {
	Machine f; for(unsigned b=0;b<2;++b) { const unsigned a=0x70010+(b<<14); f.rom[a]=0x4C; f.rom[a+1]=0x10; f.rom[a+2]=0xC0; } f.ValidKernel(0);
	f.UCTL(0x83); auto valid=f.Save(); f.device->ColdReset(); f.UCTL(0x87); auto invalid=f.Save(); unsigned hits=0;
	auto *hook=f.core->mHooks.AddHook(kATCPUHookMode_KernelROMOnly,0xC010,0,[&](uint16)->uint8{++hits;return 0;});
	f.Load(valid); f.core->mCPU.SetPC(0xC010); AT_PORTABLE_TEST_ASSERT(context,f.core->RunCycles(30) && hits); const auto before=hits;
	f.Load(invalid); f.core->mCPU.SetPC(0xC010); AT_PORTABLE_TEST_ASSERT(context,f.core->RunCycles(30) && hits==before); f.core->mHooks.RemoveHook(hook); return true;
}
bool ATTestAltirraU1MBStateMissing(ATPortableTestContext& context) {
	Machine f; f.UCTL(0x93); f.Load(nullptr); AT_PORTABLE_TEST_ASSERT(context,f.control.preLocked && f.device->IsLeftCartActive() && f.Read(0xD383)==0x80 && f.Read(0xA000)==f.rom[0]); return true;
}
bool ATTestAltirraU1MBStateColdFlag(ATPortableTestContext& context) {
	Machine f; f.Write(0xD383,0); auto state=f.Save(); f.device->ColdReset(); f.Load(state); AT_PORTABLE_TEST_ASSERT(context,!f.Read(0xD383)); return true;
}
bool ATTestAltirraU1MBStateExternalCart(ATPortableTestContext& context) {
	Machine f; f.AttachCart(true); f.SDX(0x80); auto enabled=f.Save(); f.SDX(0xC0); f.Load(enabled);
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0x8000)==0xA6 && f.Read(0xA000)==0x59); return true;
}
bool ATTestAltirraU1MBStateLegacy(ATPortableTestContext& context) {
	Machine f; f.AttachCart(true); f.UPBI(5); f.SDX(0x80); f.UCTL(0x83); auto text=f.StateJSON();
	AT_PORTABLE_TEST_ASSERT(context,Machine::RemoveNumber(text,"version") && Machine::RemoveNumber(text,"pbi_bank") && Machine::SetNumber(text,"uctl",0x93) && Machine::SetNumber(text,"upbi",1) && Machine::SetNumber(text,"sdxctl",0xC0));
	f.device->ColdReset(); f.pbi.ColdReset(); f.LoadJSON(text); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x8000)==0xA6 && f.Read(0xA000)==0x59); f.Select(4);
	AT_PORTABLE_TEST_ASSERT(context,f.device->IsPBIOverlayActive()); f.SDX(2); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==f.rom[0x4000]); return true;
}
bool ATTestAltirraU1MBStateVersion(ATPortableTestContext& context) {
	Machine f; auto text=f.StateJSON(); AT_PORTABLE_TEST_ASSERT(context,Machine::SetNumber(text,"version",2)); bool rejected=false;
	try { f.LoadJSON(text); } catch(const ATInvalidSaveStateException&) { rejected=true; }
	AT_PORTABLE_TEST_ASSERT(context,rejected && f.control.preLocked && f.Read(0xA000)==f.rom[0] && f.Read(0xC000)==f.rom[0x50000]); return true;
}
bool ATTestAltirraU1MBStateAccuracy(ATPortableTestContext& context) {
	Machine f; ATSnapshotStatus status; status.mbInDiskTransfer=true; f.device->GetSnapshotStatus(status); AT_PORTABLE_TEST_ASSERT(context,status.mbPartialAccuracy && status.mbInDiskTransfer); return true;
}
