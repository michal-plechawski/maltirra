#include <at/attest/portabletest.h>
#include "mpp1000eportablefixture.h"
using namespace MPP1000EPortable;
bool ATTestAltirraMPP1000EInterfaces(ATPortableTestContext& context) {
	Machine f; ATDeviceInfo info {}; f.device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context,info.mpDef==&g_ATDeviceDefMPP1000E && !f.device->AsInterface(IATDeviceSIO::kTypeID) && !f.device->AsInterface(0x12345678)); return true;
}
bool ATTestAltirraMPP1000EFactorySettings(ATPortableTestContext& context) {
	auto settings=Settings(); settings.SetBool("outbound",false); settings.SetString("dialaddr",L"127.0.0.1"); Machine f(settings,false); ATPropertySet actual; f.device->GetSettings(actual);
	AT_PORTABLE_TEST_ASSERT(context,!actual.GetBool("outbound",true) && std::wstring(actual.GetString("dialaddr",L""))==L"127.0.0.1"); return true;
}
bool ATTestAltirraMPP1000ESettings(ATPortableTestContext& context) {
	Machine f; auto settings=Settings(); settings.SetString("dialsvc",L"12345"); f.device->SetSettings(settings); ATPropertySet actual; f.device->GetSettings(actual);
	AT_PORTABLE_TEST_ASSERT(context,std::wstring(actual.GetString("dialsvc",L""))==L"12345" && !actual.GetBool("telnet",true)); return true;
}
bool ATTestAltirraMPP1000EIdlePins(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.Mem(0xD300)==0x4F && f.RX() && !f.Carrier() && !f.Ring() && f.host->mMachine.mChips.Trigger(0)==1); return true;
}
bool ATTestAltirraMPP1000EUninitialized(ATPortableTestContext& context) {
	Machine f(Settings(),false); f.device->ColdReset(); f.device->Shutdown(); f.device->Shutdown(); ATPropertySet settings; f.device->GetSettings(settings); AT_PORTABLE_TEST_ASSERT(context,settings.GetBool("outbound")); return true;
}
bool ATTestAltirraMPP1000EMissingServices(ATPortableTestContext& context) {
	for (unsigned missing=0;missing<5;++missing) { Machine f(Settings(),false); f.device->SetManager(&f.manager);
		if (missing==0) f.manager.RegisterService<IATDeviceSchedulingService>(nullptr);
		if (missing==1) f.scheduling.fast=nullptr;
		if (missing==2) f.scheduling.slow=nullptr;
		if (missing==3) f.manager.RegisterService<IATDevicePortManager>(nullptr);
		if (missing==4) f.manager.RegisterService<IATAsyncDispatcher>(nullptr);
		bool rejected=false; try { f.device->Init(); } catch (const MyError&) { rejected=true; } AT_PORTABLE_TEST_ASSERT(context,rejected);
	} return true;
}
bool ATTestAltirraMPP1000EPortRelease(ATPortableTestContext& context) {
	Machine f; vdrefptr<IATDeviceControllerPort> other; f.host->mMachine.mChips.mPorts.AllocControllerPort(1,~other); other->SetDirInput(13);
	f.Stop(); f.device=nullptr; AT_PORTABLE_TEST_ASSERT(context,(f.Mem(0xD300)&0xA0)==0x80 && !f.Ring()); other=nullptr; AT_PORTABLE_TEST_ASSERT(context,(f.Mem(0xD300)&0xA0)==0xA0); return true;
}
bool ATTestAltirraMPP1000EDirectDestruction(ATPortableTestContext& context) {
	Machine f; f.Stop(); g_ATDeviceDefMPP1000E.mpFactoryFn(Settings(),~f.device); f.device->SetManager(&f.manager); f.device->Init(); f.device->ColdReset(); f.Hook(true); f.TX(false); f.Run(1000); f.device=nullptr;
	f.Run(100000); f.Hook(false); f.TX(true); AT_PORTABLE_TEST_ASSERT(context,(f.Mem(0xD300)&0xA0)==0xA0 && !f.Ring() && f.indicators.cleared && !f.audio.tap); return true;
}
