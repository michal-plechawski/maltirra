#include <at/attest/portabletest.h>
#include "pocketmodemportablefixture.h"
using namespace PocketModemPortable;
bool ATTestAltirraPocketModemInterfaces(ATPortableTestContext& context) {
	Machine f; ATDeviceInfo info {}; f.device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context,info.mpDef==&g_ATDeviceDefPocketModem);
	for (uint32 id:{uint32(IATDeviceScheduling::kTypeID),uint32(IATDeviceIndicators::kTypeID),uint32(IATDeviceSIO::kTypeID),uint32(IATDeviceRawSIO::kTypeID)}) AT_PORTABLE_TEST_ASSERT(context,f.device->AsInterface(id));
	AT_PORTABLE_TEST_ASSERT(context,!f.device->AsInterface(0x12345678)); return true;
}
bool ATTestAltirraPocketModemFactorySettings(ATPortableTestContext& context) {
	auto settings=Settings(); settings.SetString("dialaddr",L"127.0.0.1"); settings.SetString("dialsvc",L"12345"); settings.SetBool("outbound",false);
	Machine f(settings,false); ATPropertySet actual; f.device->GetSettings(actual);
	AT_PORTABLE_TEST_ASSERT(context,std::wstring(actual.GetString("dialaddr",L""))==L"127.0.0.1" && !actual.GetBool("outbound",true)); return true;
}
bool ATTestAltirraPocketModemSettings(ATPortableTestContext& context) {
	Machine f; auto settings=Settings(); settings.SetString("dialaddr",L"127.0.0.1"); settings.SetString("dialsvc",L"12345"); f.device->SetSettings(settings);
	ATPropertySet actual; f.device->GetSettings(actual); AT_PORTABLE_TEST_ASSERT(context,std::wstring(actual.GetString("dialsvc",L""))==L"12345" && !actual.GetBool("telnet",true)); return true;
}
bool ATTestAltirraPocketModemInitialLines(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,!f.Carrier() && !f.LineHigh(false)); return true;
}
bool ATTestAltirraPocketModemUninitialized(ATPortableTestContext& context) {
	Machine f(Settings(),false); f.device->ColdReset(); f.device->Shutdown(); f.device->Shutdown(); ATPropertySet settings; f.device->GetSettings(settings); AT_PORTABLE_TEST_ASSERT(context,settings.GetBool("outbound")); return true;
}
bool ATTestAltirraPocketModemMissingServices(ATPortableTestContext& context) {
	for (unsigned missing=0;missing<4;++missing) {
		Machine f(Settings(),false); f.device->SetManager(&f.manager); f.Bind(*f.device);
		static_cast<IATDeviceScheduling *>(f.device->AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(missing==0 ? nullptr : &f.Fast(),missing==1 ? nullptr : &f.Slow());
		if (missing==2) static_cast<IATDeviceSIO *>(f.device->AsInterface(IATDeviceSIO::kTypeID))->InitSIO(nullptr);
		if (missing==3) f.device->SetManager(nullptr);
		bool rejected=false; try { f.device->Init(); } catch (const MyError&) { rejected=true; } AT_PORTABLE_TEST_ASSERT(context,rejected);
	} return true;
}
bool ATTestAltirraPocketModemReinitialize(ATPortableTestContext& context) {
	Machine f; auto settings=Settings(); settings.SetString("dialaddr",L"127.0.0.1"); f.device->SetSettings(settings); f.Shift(0x0B); f.Pulse(); f.Stop(); f.Restart();
	ATPropertySet actual; f.device->GetSettings(actual); AT_PORTABLE_TEST_ASSERT(context,std::wstring(actual.GetString("dialaddr",L""))==L"127.0.0.1"); f.Shift(0); AT_PORTABLE_TEST_ASSERT(context,!f.Carrier()); return true;
}
bool ATTestAltirraPocketModemDirectDestruction(ATPortableTestContext& context) {
	Machine f; f.Stop(); g_ATDeviceDefPocketModem.mpFactoryFn(Settings(),~f.device); f.device->SetManager(&f.manager); f.Bind(*f.device); f.device->Init(); f.device->ColdReset();
	f.Shift(0x0B); f.Pulse(); f.device=nullptr; f.Run(4000000); f.Command(false); f.Motor(true);
	AT_PORTABLE_TEST_ASSERT(context,f.LineHigh(true) && f.LineHigh(false) && f.indicators.cleared); return true;
}
bool ATTestAltirraPocketModemSchedulerOwnership(ATPortableTestContext& context) {
	for (bool reset:{false,true}) {
		Machine f; f.Stop(); auto slow=std::make_unique<ATScheduler>(); slow->SetRate(VDFraction(17897725,1140));
		g_ATDeviceDefPocketModem.mpFactoryFn(Settings(),~f.device); f.device->SetManager(&f.manager); f.Bind(*f.device,slow.get()); f.device->Init(); f.device->ColdReset();
		f.Shift(0x0B); f.Pulse(); if (reset) f.device->ColdReset(); f.device->Shutdown(); f.device=nullptr; slow.reset();
		Counter counter; f.Fast().AddEvent(10,&counter,1); f.Run(11); AT_PORTABLE_TEST_ASSERT(context,counter.calls==1);
	} return true;
}
