#include <at/attest/portabletest.h>
#include <vd2/system/error.h>
#include <cstring>
#include <cstdio>
#include <new>
#include <chrono>
#include <thread>
#include <at/atcore/devicesnapshot.h>
#include <at/atio/blobimage.h>
#include <autosavemanager.h>
#include <diskinterface.h>
#include <mediamanager.h>
#include <trace.h>
#include <uiaudio.h>
#include "simulatorportablefixture.h"

bool ATTestAltirraSimulatorConstruction(ATPortableTestContext& context) {
	struct alignas(ATSimulator) Storage { unsigned char bytes[sizeof(ATSimulator)]; };
	auto storage=std::make_unique<Storage>();
	std::memset(storage->bytes,0xa5,sizeof(ATSimulator));
	ATSimulator *sim=new(storage->bytes) ATSimulator;
	const bool clean=!sim->IsPowered() && !sim->IsRunning() && !sim->IsPaused() && !sim->GetDebugger();
	sim->Shutdown(); sim->Shutdown(); sim->~ATSimulator();
	AT_PORTABLE_TEST_ASSERT(context,clean);
	return true;
}
bool ATTestAltirraSimulatorHostValidation(ATPortableTestContext& context) {
	auto sim=std::make_unique<ATSimulator>(); ATSimulatorHostServices host;
	bool missing=false,empty=false,threw=false;
	try { sim->Init(host); } catch(const MyError&) { missing=true; }
	host.mpCreateUIRenderer=[] { return vdrefptr<IATUIRenderer>(); };
	try { sim->Init(host); } catch(const MyError&) { empty=true; }
	host.mpCreateUIRenderer=[]() -> vdrefptr<IATUIRenderer> { throw MyError("factory failure"); };
	try { sim->Init(host); } catch(const MyError&) { threw=true; }
	AT_PORTABLE_TEST_ASSERT(context,missing && empty && threw && !sim->GetMemoryManager());
	return true;
}
bool ATTestAltirraSimulatorServices(ATPortableTestContext& context) {
	ATSimulatorTest::Machine f;
	AT_PORTABLE_TEST_ASSERT(context,f.sim->GetUIRenderer()==f.ui.get() && f.sim->GetEventManager() && f.sim->GetMemoryManager() && f.sim->GetDebugTarget());
	AT_PORTABLE_TEST_ASSERT(context,!f.sim->GetDebugger() && f.ui->cyclesPerSecond>1789700 && f.ui->cyclesPerSecond<1789800);
	return true;
}
bool ATTestAltirraSimulatorBootXL(ATPortableTestContext& context) {
	ATSimulatorTest::Machine f; f.Boot();
	AT_PORTABLE_TEST_ASSERT(context,!f.Ready());
	for(unsigned batch=0;batch<30 && !f.Ready();++batch) AT_PORTABLE_TEST_ASSERT(context,f.Frames(10));
	if(!f.Ready()) {
		auto text=f.Screen(); for(char& c:text) if(c<32 || c>126) c='.';
		std::fprintf(stderr,"Boot frames=%u pc=$%04X SAVMSC=$%04X ANTIC DL=$%04X\nScreen: %s\n",unsigned(f.ui->frames),unsigned(f.sim->GetCPU().GetInsnPC()),unsigned(f.sim->DebugReadByte(0x58)+256*f.sim->DebugReadByte(0x59)),unsigned(f.sim->GetAntic().GetDisplayListPtr()),text.c_str());
	}
	AT_PORTABLE_TEST_ASSERT(context,f.Ready() && f.sim->IsPowered() && f.sim->IsRunning());
	AT_PORTABLE_TEST_ASSERT(context,f.Screen().find("Altirra 8K BASIC")!=std::string::npos);
	AT_PORTABLE_TEST_ASSERT(context,f.sim->GetActualKernelId()==kATFirmwareId_Kernel_LLEXL && f.sim->GetActualBasicId()==kATFirmwareId_Basic_ATBasic);
	AT_PORTABLE_TEST_ASSERT(context,f.sim->GetScheduler()->GetTick64()>29868 && f.ui->frames>1);
	return true;
}

bool ATTestAltirraSimulatorBootPAL(ATPortableTestContext& context) {
	ATSimulatorTest::Machine f;
	AT_PORTABLE_TEST_ASSERT(context,f.BootReady(true) && f.sim->IsVideo50Hz());
	AT_PORTABLE_TEST_ASSERT(context,f.sim->GetAntic().GetScanlineCount()==312 && f.ui->cyclesPerSecond>1773400 && f.ui->cyclesPerSecond<1773500);
	return true;
}
bool ATTestAltirraSimulatorKeyboardBASIC(ATPortableTestContext& context) {
	ATSimulatorTest::Machine f; AT_PORTABLE_TEST_ASSERT(context,f.BootReady());
	// Production POKEY keyboard scancodes for PRINT 2+2 followed by Return.
	// The CPU/OS keyboard IRQ and BASIC parser process every character.
	for(uint8 key : {0x4a,0x68,0x4d,0x63,0x6d,0x21,0x1e,0x06,0x1e,0x0c}) {
		f.sim->GetPokey().PushKey(key,false,false,true,false);
		AT_PORTABLE_TEST_ASSERT(context,f.Frames(3));
	}
	AT_PORTABLE_TEST_ASSERT(context,f.Frames(5)); const auto screen=f.Screen();
	const auto command=screen.find("PRINT 2+2");
	AT_PORTABLE_TEST_ASSERT(context,command!=std::string::npos);
	const auto result=screen.find('4',command+9);
	AT_PORTABLE_TEST_ASSERT(context,result!=std::string::npos && result<command+100 && screen.find("Ready",result)!=std::string::npos);
	return true;
}
bool ATTestAltirraSimulatorPauseResume(ATPortableTestContext& context) {
	ATSimulatorTest::Machine f; AT_PORTABLE_TEST_ASSERT(context,f.BootReady());
	f.sim->Pause(); const auto tick=f.sim->GetScheduler()->GetTick64();
	AT_PORTABLE_TEST_ASSERT(context,f.sim->IsPaused() && !f.sim->IsRunning() && f.ui->paused);
	AT_PORTABLE_TEST_ASSERT(context,f.sim->Advance(false)==ATSimulator::kAdvanceResult_Stopped && f.sim->GetScheduler()->GetTick64()==tick);
	f.sim->Resume(); AT_PORTABLE_TEST_ASSERT(context,!f.ui->paused && f.Frames(1) && f.sim->GetScheduler()->GetTick64()>tick);
	return true;
}
bool ATTestAltirraSimulatorPowerOnDelay(ATPortableTestContext& context) {
	ATSimulatorTest::Machine f; f.Boot(); f.sim->SetPowerOnDelay(1); f.sim->ColdReset(); f.sim->Resume();
	AT_PORTABLE_TEST_ASSERT(context,!f.sim->IsPowered() && f.Frames(5) && !f.sim->IsPowered());
	AT_PORTABLE_TEST_ASSERT(context,f.Frames(2) && f.sim->IsPowered());
	return true;
}
bool ATTestAltirraSimulatorROMMapping(ATPortableTestContext& context) {
	ATSimulatorTest::Machine f; AT_PORTABLE_TEST_ASSERT(context,f.BootReady());
	const uint8 basic=f.sim->DebugReadByte(0xa123),kernel=f.sim->DebugReadByte(0xf123);
	f.sim->GetMemoryManager()->WriteByte(0xa123,uint8(basic^0xff));
	f.sim->GetMemoryManager()->WriteByte(0xf123,uint8(kernel^0xff));
	AT_PORTABLE_TEST_ASSERT(context,f.sim->DebugReadByte(0xa123)==basic && f.sim->DebugReadByte(0xf123)==kernel);
	f.sim->GetMemoryManager()->WriteByte(0x7000,0x5a);
	AT_PORTABLE_TEST_ASSERT(context,f.sim->DebugReadByte(0x7000)==0x5a && f.sim->DebugReadWord(0xfffc)>=0xc000);
	return true;
}
bool ATTestAltirraSimulatorSnapshot(ATPortableTestContext& context) {
	ATSimulatorTest::Machine f; AT_PORTABLE_TEST_ASSERT(context,f.BootReady());
	f.sim->DebugGlobalWriteByte(0x7000,0x5a);
	vdrefptr<IATSerializable> snapshot,info; f.sim->CreateSnapshot(~snapshot,~info);
	const auto pc=f.sim->GetCPU().GetPC();
	AT_PORTABLE_TEST_ASSERT(context,snapshot && info);
	f.sim->DebugGlobalWriteByte(0x7000,0xa5); AT_PORTABLE_TEST_ASSERT(context,f.Frames(3));
	AT_PORTABLE_TEST_ASSERT(context,f.sim->ApplySnapshot(*snapshot,nullptr));
	AT_PORTABLE_TEST_ASSERT(context,f.sim->DebugReadByte(0x7000)==0x5a && f.sim->GetCPU().GetPC()==pc && f.Ready() && f.Frames(3));
	return true;
}
bool ATTestAltirraSimulatorDiskOwner(ATPortableTestContext& context) {
	ATSimulatorTest::Machine first,second;
	AT_PORTABLE_TEST_ASSERT(context,first.BootReady() && second.BootReady());
	first.sim->GetDiskInterface(0).SetSectorBreakpoint(7);
	first.sim->GetDiskInterface(0).CheckSectorBreakpoint(7);
	for(unsigned i=0;i<10 && first.sim->IsRunning();++i) first.sim->Advance(false);
	AT_PORTABLE_TEST_ASSERT(context,!first.sim->IsRunning() && second.sim->IsRunning() && second.Frames(1));
	return true;
}
bool ATTestAltirraSimulatorProgramLoad(ATPortableTestContext& context) {
	ATSimulatorTest::Machine f; AT_PORTABLE_TEST_ASSERT(context,f.BootReady());
	// XEX: LDA #$5A; STA $7000; JMP $2005, with a real RUNAD segment.
	const uint8 bytes[]={0xff,0xff,0,0x20,7,0x20,0xa9,0x5a,0x8d,0,0x70,0x4c,5,0x20,0xe0,2,0xe1,2,0,0x20};
	vdrefptr<IATBlobImage> image; ATCreateBlobImage(kATImageType_Program,bytes,sizeof bytes,~image);
	AT_PORTABLE_TEST_ASSERT(context,f.sim->Load(L"fixture.xex",L"fixture.xex",image,kATMediaWriteMode_RO,nullptr));
	f.sim->ColdReset(); f.sim->Resume();
	for(unsigned i=0;i<30 && f.sim->DebugReadByte(0x7000)!=0x5a;++i) AT_PORTABLE_TEST_ASSERT(context,f.Frames(10));
	AT_PORTABLE_TEST_ASSERT(context,f.sim->DebugReadByte(0x7000)==0x5a && f.sim->GetCPU().GetInsnPC()==0x2005);
	return true;
}
bool ATTestAltirraSimulatorProgramConflict(ATPortableTestContext& context) {
	ATSimulatorTest::Machine f; AT_PORTABLE_TEST_ASSERT(context,f.BootReady());
	const uint8 bytes[]={0xff,0xff,0,0xa0,0,0xa0,0x60};
	vdrefptr<IATBlobImage> image; ATCreateBlobImage(kATImageType_Program,bytes,sizeof bytes,~image);
	ATMediaLoadContext load; load.mpImage=image; load.mbStopOnMemoryConflictBasic=true;
	AT_PORTABLE_TEST_ASSERT(context,!f.sim->Load(load) && load.mbMemoryConflictBasic && f.Ready());
	return true;
}
bool ATTestAltirraSimulatorTracing(ATPortableTestContext& context) {
	ATSimulatorTest::Machine f; AT_PORTABLE_TEST_ASSERT(context,f.BootReady());
	ATTraceSettings settings {}; settings.mbTraceCpuInsns=true; f.sim->StartTracing(settings);
	auto *trace=f.sim->GetTraceCollection(); AT_PORTABLE_TEST_ASSERT(context,trace && f.Frames(3));
	bool missing=false; try { f.sim->StartNativeTracing(ATNativeTraceSettings {}); } catch(const MyError&) { missing=true; }
	AT_PORTABLE_TEST_ASSERT(context,missing && f.sim->GetTraceCollection()==trace);
	f.sim->StopTracing(); AT_PORTABLE_TEST_ASSERT(context,!f.sim->GetTraceCollection() && f.ui->tracingSize==-1);
	return true;
}
bool ATTestAltirraSimulatorVerifier(ATPortableTestContext& context) {
	ATSimulatorTest::Machine f; AT_PORTABLE_TEST_ASSERT(context,f.BootReady());
	f.sim->SetVerifierEnabled(true); AT_PORTABLE_TEST_ASSERT(context,f.sim->GetVerifier() && f.Frames(3));
	f.sim->SetVerifierEnabled(false); AT_PORTABLE_TEST_ASSERT(context,!f.sim->GetVerifier() && f.Frames(1));
	return true;
}
bool ATTestAltirraSimulatorAudioMonitors(ATPortableTestContext& context) {
	ATSimulatorTest::Machine f; AT_PORTABLE_TEST_ASSERT(context,f.BootReady());
	auto scope=std::make_shared<ATUIAudioScopeModel>();
	f.ui->onMonitor=[scope](bool secondary,ATAudioMonitor *monitor) { scope->SetAudioMonitor(secondary,monitor); };
	f.sim->SetDualPokeysEnabled(true); f.sim->SetAudioMonitorEnabled(true); f.sim->SetAudioScopeEnabled(true);
	AT_PORTABLE_TEST_ASSERT(context,f.ui->monitors[0] && f.ui->monitors[1] && f.ui->audioDisplays[0] && f.ui->audioDisplays[1]);
	AT_PORTABLE_TEST_ASSERT(context,f.Frames(2) && scope->Update() && !scope->GetWaveforms()[0].empty() && !scope->GetWaveforms()[1].empty());
	f.sim->SetDualPokeysEnabled(false); AT_PORTABLE_TEST_ASSERT(context,!f.ui->monitors[1] && f.ui->monitors[0]);
	f.sim->SetAudioMonitorEnabled(false); f.sim->SetAudioScopeEnabled(false);
	AT_PORTABLE_TEST_ASSERT(context,!f.ui->monitors[0]); f.ui->onMonitor={};
	return true;
}
bool ATTestAltirraSimulatorRewind(ATPortableTestContext& context) {
	ATSimulatorTest::Machine f; AT_PORTABLE_TEST_ASSERT(context,f.BootReady());
	auto& rewind=f.sim->GetAutoSaveManager(); rewind.SetRewindEnabled(true);
	f.sim->DebugGlobalWriteByte(0x7000,0x5a);
	std::this_thread::sleep_for(std::chrono::milliseconds(1100));
	AT_PORTABLE_TEST_ASSERT(context,f.Frames(65));
	vdvector<vdrefptr<IATAutoSaveView>> views; rewind.GetRewindStates(views);
	AT_PORTABLE_TEST_ASSERT(context,!views.empty() && views.front()->GetColdStartId()==f.sim->GetColdStartId());
	f.sim->DebugGlobalWriteByte(0x7000,0xa5); views.front()->ApplyState();
	AT_PORTABLE_TEST_ASSERT(context,f.sim->DebugReadByte(0x7000)==0x5a && f.Ready() && f.Frames(2));
	return true;
}
