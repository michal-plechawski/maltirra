#include <at/attest/portabletest.h>
#include "sx212portablefixture.h"
using namespace SX212Portable;
bool ATTestAltirraSX212Interfaces(ATPortableTestContext& context) {
	Machine f; ATDeviceInfo info {}; f.device->GetDeviceInfo(info); AT_PORTABLE_TEST_ASSERT(context,info.mpDef==&g_ATDeviceDefSX212);
	for (uint32 id:{uint32(IATDeviceScheduling::kTypeID),uint32(IATDeviceIndicators::kTypeID),uint32(IATDeviceAudioOutput::kTypeID),uint32(IATDeviceCIO::kTypeID),uint32(IATDeviceSIO::kTypeID),uint32(IATDeviceRawSIO::kTypeID)}) AT_PORTABLE_TEST_ASSERT(context,f.device->AsInterface(id));
	AT_PORTABLE_TEST_ASSERT(context,!f.device->AsInterface(0x12345678)); return true;
}
bool ATTestAltirraSX212FactorySettings(ATPortableTestContext& context) {
	auto settings=Settings(0,2); settings.SetBool("unthrottled",true); settings.SetString("dialaddr",L"127.0.0.1"); Machine f(settings,false); ATPropertySet actual; f.device->GetSettings(actual);
	AT_PORTABLE_TEST_ASSERT(context,actual.GetBool("unthrottled") && actual.GetUint32("emulevel")==2 && std::wstring(actual.GetString("dialaddr",L""))==L"127.0.0.1"); return true;
}
bool ATTestAltirraSX212EmulationLevels(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.FindR()>=0); for (uint32 level:{1U,2U,99U,0U}) { f.device->SetSettings(Settings(0,level)); ATPropertySet actual; f.device->GetSettings(actual); AT_PORTABLE_TEST_ASSERT(context,(f.FindR()>=0)==(level==0) && actual.GetUint32("emulevel",0)==(level ? 2U : 0U)); } return true;
}
bool ATTestAltirraSX212CIORegistration(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.FindR()>=0 && f.OpenHLE()==0x60 && f.host->mCPU.GetY()==1 && f.Open(0x1C,2)==kATCIOStat_UnkDevice && f.XIO(0xFF)==kATCIOStat_NotSupported); return true;
}
bool ATTestAltirraSX212CIOOpenPermissions(ATPortableTestContext& context) {
	Machine f; for (uint8 perms:{uint8(0),uint8(1),uint8(0x10)}) AT_PORTABLE_TEST_ASSERT(context,f.Open(perms)==kATCIOStat_InvalidCmd);
	for (uint8 perms:{uint8(4),uint8(8),uint8(12)}) AT_PORTABLE_TEST_ASSERT(context,f.Open(perms)==1 && f.XIO(40)==0x97); return true;
}
bool ATTestAltirraSX212CIOConcurrent(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.Open()==1 && f.Get().first==0x9A && f.Put({'A'}).first==0x9A && f.XIO(40)==1 && f.XIO(40)==0x99 && f.XIO(34,0x80)==0x99 && f.Get().first<0); return true;
}
bool ATTestAltirraSX212CIOBackpressure(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.Concurrent()); const auto result=f.Put(Bytes(33,'a')); AT_PORTABLE_TEST_ASSERT(context,result.first<0 && result.second==32 && f.Status()[3]==32 && f.CIO().OnCIOClose(1,1)<0); f.Run(2200000); AT_PORTABLE_TEST_ASSERT(context,f.Status()[3]==0 && f.CIO().OnCIOClose(1,1)==1 && f.Get().first==0x9A); return true;
}
bool ATTestAltirraSX212CIOBreak(ATPortableTestContext& context) {
	Machine f; f.Concurrent(); f.Mem(ATKernelSymbols::BRKKEY,0); AT_PORTABLE_TEST_ASSERT(context,f.Get().first==kATCIOStat_Break && f.Put({'A'}).first==kATCIOStat_Break && f.Status()[3]==0); return true;
}
bool ATTestAltirraSX212CIOReset(ATPortableTestContext& context) {
	Machine f; f.Concurrent(0x40); f.Put(Bytes(31,'a')); AT_PORTABLE_TEST_ASSERT(context,f.Put({0x9B}).first<0); f.device->ColdReset(); f.ReceiveClock(); AT_PORTABLE_TEST_ASSERT(context,f.Collect(2200000).empty()); AT_PORTABLE_TEST_ASSERT(context,f.Concurrent() && f.Status()[1]==0 && f.Status()[3]==0); f.Put({'A'}); f.Run(100000); AT_PORTABLE_TEST_ASSERT(context,f.Get().second==Bytes{'A'}); return true;
}
bool ATTestAltirraSX212CIOLFReopen(ATPortableTestContext& context) {
	Machine f; f.Concurrent(0x40); f.Put(Bytes(31,'a')); AT_PORTABLE_TEST_ASSERT(context,f.Put({0x9B}).first<0); f.Run(2200000); AT_PORTABLE_TEST_ASSERT(context,f.CIO().OnCIOClose(1,1)==1 && f.Concurrent()); f.Put({'A'}); f.Run(100000); AT_PORTABLE_TEST_ASSERT(context,f.Get().second==Bytes{'A'}); return true;
}
bool ATTestAltirraSX212Reinitialize(ATPortableTestContext& context) {
	auto settings=Settings(); settings.SetString("dialsvc",L"12345"); Machine f(settings); f.Stop(); f.Restart(); ATPropertySet actual; f.device->GetSettings(actual); AT_PORTABLE_TEST_ASSERT(context,std::wstring(actual.GetString("dialsvc",L""))==L"12345" && f.Concurrent()); f.Put({'A'}); f.Run(100000); AT_PORTABLE_TEST_ASSERT(context,f.Get().second==Bytes{'A'}); return true;
}
bool ATTestAltirraSX212InitIdempotent(ATPortableTestContext& context) {
	Machine f; f.Concurrent(); f.Put({'A'}); f.Run(100000); f.device->Init(); f.Bind(*f.device); AT_PORTABLE_TEST_ASSERT(context,f.Get().second==Bytes{'A'} && f.FindR()>=0); return true;
}
bool ATTestAltirraSX212Uninitialized(ATPortableTestContext& context) {
	Machine f(Settings(),false); f.device->ColdReset(); f.device->Shutdown(); f.device->Shutdown(); ATPropertySet settings; f.device->GetSettings(settings); AT_PORTABLE_TEST_ASSERT(context,settings.GetBool("outbound")); return true;
}
bool ATTestAltirraSX212MissingServices(ATPortableTestContext& context) {
	for (unsigned missing=0;missing<5;++missing) { Machine f(Settings(),false); f.device->SetManager(&f.manager); f.Bind(*f.device);
		if (missing==0) static_cast<IATDeviceScheduling *>(f.device->AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(nullptr,&f.host->mMachine.mSlowScheduler);
		if (missing==1) static_cast<IATDeviceScheduling *>(f.device->AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(&f.Fast(),nullptr);
		if (missing==2) f.CIO().InitCIO(nullptr);
		if (missing==3) static_cast<IATDeviceSIO *>(f.device->AsInterface(IATDeviceSIO::kTypeID))->InitSIO(nullptr);
		if (missing==4) f.manager.RegisterService<IATAsyncDispatcher>(nullptr);
		bool rejected=false; try { f.device->Init(); } catch (const MyError&) { rejected=true; } AT_PORTABLE_TEST_ASSERT(context,rejected);
	} return true;
}
bool ATTestAltirraSX212DirectDestruction(ATPortableTestContext& context) {
	Machine f; f.Stop(); g_ATDeviceDefSX212.mpFactoryFn(Settings(0,2),~f.device); f.device->SetManager(&f.manager); f.Bind(*f.device); f.device->Init(); f.device->ColdReset(); f.Motor(true); f.Raw('A'); f.device=nullptr; f.Run(1000000); f.Motor(false); AT_PORTABLE_TEST_ASSERT(context,f.LineHigh(true) && f.LineHigh(false) && f.indicators.cleared && !f.audio.tap); return true;
}
bool ATTestAltirraSX212CIORebind(ATPortableTestContext& context) {
	Machine other(Settings(),false); Machine f; AT_PORTABLE_TEST_ASSERT(context,f.FindR()>=0); f.CIO().InitCIO(other.hook->AsDeviceCIOManager()); AT_PORTABLE_TEST_ASSERT(context,f.FindR()<0 && other.FindR()>=0 && f.Concurrent()); other.Mem(ATKernelSymbols::BRKKEY,0); AT_PORTABLE_TEST_ASSERT(context,f.Put({'A'}).first==kATCIOStat_Break); return true;
}
