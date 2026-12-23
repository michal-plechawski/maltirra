#include <at/attest/portabletest.h>
#include "kmkjzportablefixture.h"
using namespace KMKJZPortable;
namespace { const wchar_t *kRevisions[]={L"d",L"c",L"d",L"s",L"e"}; }
bool ATTestAltirraKMKJZInterfaces(ATPortableTestContext& context) {
	for(unsigned model=0;model<5;++model) { Machine f(model!=0,kRevisions[model]); ATDeviceInfo info {}; f.device->GetDeviceInfo(info); AT_PORTABLE_TEST_ASSERT(context,info.mpDef==(model ? &g_ATDeviceDefKMKJZIDE2 : &g_ATDeviceDefKMKJZIDE) && f.device->IsVersion2()==bool(model));
		for(uint32 id:{uint32(IATDeviceScheduling::kTypeID),uint32(IATDeviceMemMap::kTypeID),uint32(IATDeviceFirmware::kTypeID),uint32(IATDevicePBIConnection::kTypeID),uint32(IATDeviceCartridge::kTypeID),uint32(IATDeviceParent::kTypeID),uint32(IATDeviceIndicators::kTypeID),uint32(IATDeviceDiagnostics::kTypeID),uint32(IATDeviceIRQSource::kTypeID),uint32(IATDeviceAudioOutput::kTypeID),uint32(IATDeviceButtons::kTypeID),uint32(ATIDEEmulator::kTypeID)}) AT_PORTABLE_TEST_ASSERT(context,f.device->AsInterface(id));
		AT_PORTABLE_TEST_ASSERT(context,!f.device->AsInterface(0x12345678) && f.device->GetDeviceBus(0) && !f.device->GetDeviceBus(1));
	} return true;
}
bool ATTestAltirraKMKJZFactorySettings(ATPortableTestContext& context) {
	for(unsigned id:{0U,3U,7U}) for(const wchar_t *rev:{L"c",L"d",L"s",L"e"}) { Machine f(true,rev,id,false); ATPropertySet p; f.device->GetSettings(p); AT_PORTABLE_TEST_ASSERT(context,p.GetUint32("id")==id && std::wstring(p.GetString("revision",L""))==rev && p.GetBool("enablesdx") && p.GetBool("nvramguard")); } return true;
}
bool ATTestAltirraKMKJZSettings(ATPortableTestContext& context) {
	Machine f; auto p=Settings(true,L"e",7,false,true,false); f.device->SetSettings(p); ATPropertySet out; f.device->GetSettings(out); VDStringW text; f.device->GetSettingsBlurb(text); AT_PORTABLE_TEST_ASSERT(context,out.GetUint32("id")==7 && !out.GetBool("enablesdx") && out.GetBool("writeprotect") && !out.GetBool("nvramguard") && std::wstring(text.c_str()).find(L"ID 7 (rev E)")!=std::wstring::npos); p.SetUint32("id",8); f.device->SetSettings(p); f.device->GetSettings(out); AT_PORTABLE_TEST_ASSERT(context,out.GetUint32("id")==7); return true;
}
bool ATTestAltirraKMKJZPBISelection(ATPortableTestContext& context) {
	for(unsigned id=0;id<8;++id) { Machine f(true,L"d",id); uint32 lo=0,hi=0; AT_PORTABLE_TEST_ASSERT(context,f.device->GetMappedRange(0,lo,hi) && lo==0xD100 && hi==0xD1FF && !f.device->GetMappedRange(1,lo,hi) && !f.device->IsPBIOverlayActive()); f.Select(); AT_PORTABLE_TEST_ASSERT(context,f.pbi.IsROMOverlayActive() && f.device->IsPBIOverlayActive() && f.Read(0xD800)==Machine::Pattern(0)); f.Deselect(); AT_PORTABLE_TEST_ASSERT(context,!f.pbi.IsROMOverlayActive() && f.Read(0xD800)==0xEA); f.Write(0xD1FF,0xFF); AT_PORTABLE_TEST_ASSERT(context,f.device->IsPBIOverlayActive()==(id==7)); } return true;
}
bool ATTestAltirraKMKJZPBIIDChange(ATPortableTestContext& context) {
	Machine f; f.Select(); f.device->SetSettings(Settings(true,L"d",5)); AT_PORTABLE_TEST_ASSERT(context,!f.pbi.IsROMOverlayActive()); f.Write(0xD1FF,1); AT_PORTABLE_TEST_ASSERT(context,!f.device->IsPBIOverlayActive()); f.Write(0xD1FF,32); AT_PORTABLE_TEST_ASSERT(context,f.device->IsPBIOverlayActive()); return true;
}
bool ATTestAltirraKMKJZUnselectedControl(ATPortableTestContext& context) {
	Machine f; f.Write(0xD100,0xA6); f.Write(0xD110,0x59); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD100)==0xA6 && f.Read(0xD110)==0x59); f.Select(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD100)==0); f.Deselect(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD100)==0xA6); return true;
}
bool ATTestAltirraKMKJZEmptyBus(ATPortableTestContext& context) {
	Machine f; f.Select(); vdfastvector<IATDevice *> children; f.device->GetChildDevices(children); AT_PORTABLE_TEST_ASSERT(context,children.empty() && f.Reg(7)==0xD0 && f.Reg(0)==0xFF && f.Read(0xD100)==0xFF && f.Debug(0xD110)==0xFF); return true;
}
bool ATTestAltirraKMKJZChildren(ATPortableTestContext& context) {
	Machine f; auto a=f.Disk(),b=f.Disk(0x40),c=f.Disk(0x70); vdfastvector<IATDevice *> children; f.device->GetChildDevices(children); AT_PORTABLE_TEST_ASSERT(context,children.size()==2 && children[0]==static_cast<IATDevice *>(a.get()) && children[1]==static_cast<IATDevice *>(b.get()) && !c->GetParent()); f.device->RemoveChildDevice(a); f.device->AddChildDevice(c); AT_PORTABLE_TEST_ASSERT(context,!a->GetParent() && c->GetParent()==f.device.get()); return true;
}
bool ATTestAltirraKMKJZOwnership(ATPortableTestContext& context) {
	Machine a,b; auto d=a.Disk(); a.device->AddChildDevice(d); b.device->AddChildDevice(d); a.device->AddChildDevice(nullptr); a.device->RemoveChildDevice(nullptr); vdfastvector<IATDevice *> own,foreign; a.device->GetChildDevices(own); b.device->GetChildDevices(foreign); AT_PORTABLE_TEST_ASSERT(context,own.size()==1 && foreign.empty() && d->GetParent()==a.device.get()); return true;
}
bool ATTestAltirraKMKJZWordPIO(ATPortableTestContext& context) {
	for(unsigned model=0;model<5;++model) { Machine f(model!=0,kRevisions[model]); auto d=f.Disk(); f.Select(); f.LBA(1); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&8); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(0x37,1)); f.LBA(3); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x30)&8); const auto out=Output(); f.Data(out); f.Wait(); AT_PORTABLE_TEST_ASSERT(context,f.Stored(*d,3)==out && !(f.Reg(7)&0x89)); } return true;
}
bool ATTestAltirraKMKJZBytePIO(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2); auto d=f.Disk(); f.Select(); f.Format8(); f.LBA(1); f.Command(0x20); AT_PORTABLE_TEST_ASSERT(context,f.Data(512,true)==Machine::Expected(0x37,1)); f.LBA(3); f.Command(0x30); const auto out=Output(); f.Data(out,true); f.Wait(); AT_PORTABLE_TEST_ASSERT(context,f.Stored(*d,3)==out); } return true;
}
bool ATTestAltirraKMKJZHighLatch(ATPortableTestContext& context) {
	Machine f; auto d=f.Disk(); auto sector=Machine::Expected(0x37,1); sector[0]=0x3C; sector[1]=0xA5; d->WriteSectors(sector.data(),1,1); f.Select(); f.LBA(1); f.Command(0x20); f.Write(0xD10F,0x17); AT_PORTABLE_TEST_ASSERT(context,f.Debug(0xD110)==0x3C && f.Read(0xD100)==0x17 && f.Reg(0)==0x3C); for(unsigned i=0;i<16;++i) AT_PORTABLE_TEST_ASSERT(context,f.Read(uint16(0xD100+i))==0xA5); AT_PORTABLE_TEST_ASSERT(context,f.Data(510)==Bytes(sector.begin()+2,sector.end())); return true;
}
bool ATTestAltirraKMKJZMultiSector(ATPortableTestContext& context) {
	Machine f; auto d=f.Disk(); f.Select(); f.LBA(1,3); f.Command(0x30); const auto out=Output(3); f.Data(out); f.Wait(); f.LBA(1,3); f.Command(0x20); AT_PORTABLE_TEST_ASSERT(context,f.Data(1536)==out && f.Stored(*d,1,3)==out); return true;
}
bool ATTestAltirraKMKJZMasterSlave(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2); f.Disk(0x10); f.Disk(0x40); f.Select(); for(unsigned slot=0;slot<2;++slot) { f.LBA(1,1,slot); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&8); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(slot ? 0x40 : 0x10,1)); } } return true;
}
bool ATTestAltirraKMKJZSlaveOnly(ATPortableTestContext& context) {
	Machine f; auto a=f.Disk(0x10); f.Disk(0x40); f.device->RemoveChildDevice(a); f.Select(); f.LBA(1,1,1); f.Command(0x20); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(0x40,1)); return true;
}
bool ATTestAltirraKMKJZReadOnly(ATPortableTestContext& context) {
	Machine f; auto d=f.Disk(0x37,true); f.Select(); f.LBA(1); AT_PORTABLE_TEST_ASSERT(context,(f.Command(0x30)&0x89)==1); f.Data(Output()); AT_PORTABLE_TEST_ASSERT(context,f.Stored(*d,1)==Machine::Expected(0x37,1)); return true;
}
bool ATTestAltirraKMKJZResetPIO(ATPortableTestContext& context) {
	Machine f; f.Disk(); f.Select(); f.LBA(1); f.Command(0x20); const auto expected=Machine::Expected(0x37,1),prefix=f.Data(18); f.device->WarmReset(); AT_PORTABLE_TEST_ASSERT(context,prefix==Bytes(expected.begin(),expected.begin()+18) && f.Data(494)==Bytes(expected.begin()+18,expected.end())); return true;
}
bool ATTestAltirraKMKJZColdResetPIO(ATPortableTestContext& context) {
	Machine f; f.Disk(); f.Select(); f.Format8(); f.LBA(1); f.Command(0x20); f.Data(19,true); f.device->ColdReset(); AT_PORTABLE_TEST_ASSERT(context,!(f.Reg(7)&8)); f.LBA(1); f.Command(0x20); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(0x37,1)); return true;
}
bool ATTestAltirraKMKJZRTC(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2); f.Select(); const Bytes data={0xA6,0x59,0x37,0xE2,0x75,0xC3,0x18,0x90,1,0x80}; f.RTCData(data); AT_PORTABLE_TEST_ASSERT(context,f.RTCData()==data); f.RTCAddress(5); for(unsigned bit=0;bit<8;++bit) { const auto expected=(data[5]&(1U<<bit)) ? 0xFF : 0x7F; AT_PORTABLE_TEST_ASSERT(context,f.Debug(0xD120)==expected && f.Debug(0xD120)==expected && f.Read(0xD120)==expected); } } return true;
}
bool ATTestAltirraKMKJZNVRAMGuard(ATPortableTestContext& context) {
	for(bool guard:{false,true}) { Machine f; f.device->SetSettings(f.Properties(guard)); f.Select(); const Bytes data(10,0xA6); f.RTCData(data); f.RTCAddress(15); AT_PORTABLE_TEST_ASSERT(context,f.RTCData()!=data); VDRegistryAppKey profile("IDE+ NVRAM guard"); f.manager.SaveSettings(profile); Bytes saved(10); AT_PORTABLE_TEST_ASSERT(context,profile.getBinaryLength("IDEPlus clock")==10 && profile.getBinary("IDEPlus clock",reinterpret_cast<char *>(saved.data()),10)); AT_PORTABLE_TEST_ASSERT(context,(saved==data)==guard); f.device->ColdReset(); AT_PORTABLE_TEST_ASSERT(context,(f.RTCData()==data)==guard); } return true;
}
bool ATTestAltirraKMKJZNVRAMProfile(ATPortableTestContext& context) {
	Machine f; f.Select(); const Bytes data={0xA6,0x59,0x37,0xE2,0x75,0xC3,0x18,0x90,1,0x80}; f.RTCData(data); VDRegistryAppKey profile("IDE+ profile"); f.manager.SaveSettings(profile); f.RTCData(Bytes(10,0)); f.manager.LoadSettings(profile); AT_PORTABLE_TEST_ASSERT(context,f.RTCData()==data); return true;
}
bool ATTestAltirraKMKJZNVRAMInitial(ATPortableTestContext& context) {
	const Bytes data={0xA6,0x59,0x37,0xE2,0x75,0xC3,0x18,0x90,1,0x80}; Machine f(true,L"d",0,true,true,3,data); f.Select(); AT_PORTABLE_TEST_ASSERT(context,f.RTCData()==data); return true;
}
bool ATTestAltirraKMKJZNVRAMManager(ATPortableTestContext& context) {
	Machine f; f.Select(); f.RTCData(Bytes(10,0xA6)); f.manager.RegisterService<IATDeviceStorageManager>(nullptr); VDRegistryAppKey profile("IDE+ callback manager"); f.manager.SaveSettings(profile); f.RTCData(Bytes(10,0)); f.manager.LoadSettings(profile); AT_PORTABLE_TEST_ASSERT(context,f.RTCData()==Bytes(10,0xA6)); return true;
}
bool ATTestAltirraKMKJZDiagnostics(ATPortableTestContext& context) {
	Machine f; f.Select(); f.RTCData(Bytes(10,0xA6)); Text out; f.device->DumpStatus(out); AT_PORTABLE_TEST_ASSERT(context,out.value.find("KMK/JZ IDE v2 status:")!=std::string::npos && out.value.find("NVRAM (current):         A6 A6")!=std::string::npos && out.value.find("IRQ status:")!=std::string::npos); return true;
}
bool ATTestAltirraKMKJZInitIdempotent(ATPortableTestContext& context) {
	Machine f(true,L"d",0,true,true,3,Bytes(10,0x11)); f.Select(); f.RTCWrite(5,0xA6); f.Write(0xD1FD,7); f.Write(0xDE00,0x59); f.device->Init(); AT_PORTABLE_TEST_ASSERT(context,f.RTCRead(5)==0xA6 && f.Read(0xDE00)==0x59); return true;
}
bool ATTestAltirraKMKJZUninitialized(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2,L"d",0,false); f.device->ColdReset(); f.device->WarmReset(); f.device->Shutdown(); f.device->Shutdown(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD800)==0xEA && !f.target.level); } return true;
}
bool ATTestAltirraKMKJZMissingServices(ATPortableTestContext& context) {
	for(unsigned missing=0;missing<8;++missing) { Machine f(true,L"s",0,false); f.Bind(*f.device); if(missing==0) f.device->InitScheduling(nullptr,nullptr); if(missing==1) f.device->InitMemMap(nullptr); if(missing==2) f.device->InitFirmware(nullptr); if(missing==3) f.device->InitPBI(nullptr); if(missing==4) f.device->InitIRQSource(nullptr); if(missing==5) f.device->InitAudioOutput(nullptr); if(missing==6) f.manager.RegisterService<IATDeviceStorageManager>(nullptr); if(missing==7) f.device->InitCartridge(nullptr); bool rejected=false; try { f.device->Init(); } catch(const MyError&) { rejected=true; } AT_PORTABLE_TEST_ASSERT(context,rejected); } return true;
}
bool ATTestAltirraKMKJZRestart(ATPortableTestContext& context) {
	for(const wchar_t *rev:{L"c",L"d",L"s",L"e"}) { Machine f(true,rev,4); auto d=f.Disk(); f.Stop(); AT_PORTABLE_TEST_ASSERT(context,!d->GetParent() && f.Read(0xD800)==0xEA); f.Restart(); f.device->AddChildDevice(d); f.Select(); f.LBA(1); f.Command(0x20); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(0x37,1)); } return true;
}
bool ATTestAltirraKMKJZShutdownDisk(ATPortableTestContext& context) {
	Machine f; auto d=f.Disk(); const int before=d->AddRef(); d->Release(); f.Stop(); const int after=d->AddRef(); d->Release(); AT_PORTABLE_TEST_ASSERT(context,before-after==2 && !d->GetParent()); return true;
}
bool ATTestAltirraKMKJZServicesIdempotent(ATPortableTestContext& context) {
	Machine f; f.Bind(*f.device); f.Stop(); f.device=nullptr; f.Write(0xD1FF,1); AT_PORTABLE_TEST_ASSERT(context,!f.pbi.IsROMOverlayActive() && !f.port.IsLeftMapped()); const auto bit=f.irq.AllocateIRQ(); f.irq.FreeIRQ(bit); AT_PORTABLE_TEST_ASSERT(context,bit==(1U<<17)); return true;
}
bool ATTestAltirraKMKJZButtons(ATPortableTestContext& context) {
	for(const wchar_t *rev:{L"d",L"s",L"e"}) {
		Machine f(true,rev);
		// Windows menu commands send a click (true) for both toggle switches.
		f.device->ActivateButton(kATDeviceButton_IDEPlus2WriteProtect,true);
		AT_PORTABLE_TEST_ASSERT(context,f.device->IsButtonDepressed(kATDeviceButton_IDEPlus2WriteProtect));
		f.device->ActivateButton(kATDeviceButton_IDEPlus2WriteProtect,false);
		AT_PORTABLE_TEST_ASSERT(context,f.device->IsButtonDepressed(kATDeviceButton_IDEPlus2WriteProtect));
		f.device->ActivateButton(kATDeviceButton_IDEPlus2WriteProtect,true);
		AT_PORTABLE_TEST_ASSERT(context,!f.device->IsButtonDepressed(kATDeviceButton_IDEPlus2WriteProtect));
		f.device->ActivateButton(kATDeviceButton_IDEPlus2SDX,true);
		f.device->ActivateButton(kATDeviceButton_IDEPlus2SDX,false);
		AT_PORTABLE_TEST_ASSERT(context,!f.device->IsButtonDepressed(kATDeviceButton_IDEPlus2SDX) && f.Read(0xA000)==Machine::SDXPattern(0));
		f.device->ColdReset();
		AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==0xEA);
	} return true;
}
bool ATTestAltirraKMKJZLiveCoreServices(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Write(0xD1FD,3); f.Write(0xDE00,0xA6);
	for (unsigned service=0; service<3; ++service) {
		bool rejected=false;
		try {
			if (service==0) f.device->InitScheduling(nullptr,nullptr);
			if (service==1) f.device->InitMemMap(nullptr);
			if (service==2) f.device->InitIRQSource(nullptr);
		} catch (const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && f.Read(0xDE00)==0xA6);
	}
	f.Bind(*f.device);
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0xDE00)==0xA6);
	return true;
}
bool ATTestAltirraKMKJZCartridgeRebind(ATPortableTestContext& context) {
	Machine f; ATCartridgePort replacement;
	AT_PORTABLE_TEST_ASSERT(context,f.port.IsLeftMapped());
	f.device->InitCartridge(&replacement);
	AT_PORTABLE_TEST_ASSERT(context,!f.port.IsLeftMapped() && replacement.IsLeftMapped() && f.Read(0xA000)==Machine::SDXPattern(0));
	f.device->InitCartridge(nullptr);
	AT_PORTABLE_TEST_ASSERT(context,!replacement.IsLeftMapped() && f.Read(0xA000)==0xEA);
	f.device->InitCartridge(&f.port);
	AT_PORTABLE_TEST_ASSERT(context,f.port.IsLeftMapped() && f.Read(0xA000)==Machine::SDXPattern(0));
	return true;
}
bool ATTestAltirraKMKJZDirectDestruction(ATPortableTestContext& context) {
	Machine f(true,L"s",0,false); f.Bind(*f.device); f.device->Init(); f.Select();
	AT_PORTABLE_TEST_ASSERT(context,f.audio.mpSource && f.Read(0xD800)==Machine::Pattern(0));
	f.device=nullptr;
	f.Write(0xD1FF,1);
	AT_PORTABLE_TEST_ASSERT(context,!f.audio.mpSource && !f.port.IsLeftMapped() && !f.pbi.IsROMOverlayActive() && f.Read(0xD800)==0xEA);
	return true;
}
