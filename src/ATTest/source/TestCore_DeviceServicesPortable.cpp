#include <at/attest/portabletest.h>
#include <at/atcore/bussignal.h>
#include <at/atcore/devicestorageimpl.h>
#include "devicemanagerportablefixture.h"
bool ATTestCoreBusSignalAggregation(ATPortableTestContext& context) {
	ATBusSignal s; AT_PORTABLE_TEST_ASSERT(context,!s.AndDefaultFalse() && s.AndDefaultTrue() && !s.OrDefaultFalse() && s.OrDefaultTrue());
	ATBusSignalOutput a,b; a.Connect(s); b.Connect(s);
	for(bool x:{false,true}) for(bool y:{false,true}) { a.SetValue(x); b.SetValue(y);
		AT_PORTABLE_TEST_ASSERT(context,s.AndDefaultFalse()==(x&&y) && s.AndDefaultTrue()==(x&&y) && s.OrDefaultFalse()==(x||y) && s.OrDefaultTrue()==(x||y));
	}
	return true;
}
bool ATTestCoreBusSignalReconnect(ATPortableTestContext& context) {
	ATBusSignal a,b; ATBusSignalOutput out; out.SetValue(true); unsigned events=0; a.SetOnUpdated([&]{++events;}); out.Connect(a);
	AT_PORTABLE_TEST_ASSERT(context,events==1 && a.OrDefaultFalse()); out.SetValue(true); AT_PORTABLE_TEST_ASSERT(context,events==1);
	out.Connect(b); AT_PORTABLE_TEST_ASSERT(context,events==2 && !a.OrDefaultFalse() && a.AndDefaultTrue() && b.AndDefaultFalse());
	out.SetValue(false); AT_PORTABLE_TEST_ASSERT(context,!b.OrDefaultFalse() && !b.AndDefaultTrue()); out.Disconnect(); out.Disconnect(); AT_PORTABLE_TEST_ASSERT(context,b.AndDefaultTrue()); return true;
}
bool ATTestCoreBusSignalLifetime(ATPortableTestContext& context) {
	ATBusSignalOutput out; out.SetValue(true); { ATBusSignal s; out.Connect(s); } out.SetValue(false); AT_PORTABLE_TEST_ASSERT(context,!out.GetValue());
	ATBusSignal s; { ATBusSignalOutput a; a.Connect(s); AT_PORTABLE_TEST_ASSERT(context,!s.AndDefaultTrue()); }
	AT_PORTABLE_TEST_ASSERT(context,s.AndDefaultTrue() && !s.OrDefaultFalse()); return true;
}
bool ATTestCoreBusSignalShutdown(ATPortableTestContext& context) {
	ATBusSignal s; ATBusSignalOutput a,b; a.SetValue(true); a.Connect(s); b.Connect(s); s.Shutdown(); s.Shutdown();
	AT_PORTABLE_TEST_ASSERT(context,a.GetValue() && !b.GetValue() && s.AndDefaultTrue() && !s.OrDefaultFalse());
	a.Connect(s); AT_PORTABLE_TEST_ASSERT(context,s.AndDefaultFalse()); return true;
}
bool ATTestCoreVirtualStorageLoadSave(ATPortableTestContext& context) {
	DeviceManagerPortable::Registry registry; ATDeviceManager manager; manager.Init(); uint8 value=0; unsigned loads=0,saves=0; const uint8 seed=0xA6;
	manager.SaveNVRAM("Portable blob",&seed,1); ATDeviceVirtualStorage storage;
	storage.Init(manager,[&](IATDeviceStorageManager& m){++loads; m.LoadNVRAM("Portable blob",&value,1);},[&](IATDeviceStorageManager& m){++saves; m.SaveNVRAM("Portable blob",&value,1);});
	AT_PORTABLE_TEST_ASSERT(context,loads==1 && !saves && value==seed); value=0x59; VDRegistryAppKey settings("VirtualStorage"); manager.SaveSettings(settings);
	uint8 stored=0; AT_PORTABLE_TEST_ASSERT(context,saves==1 && settings.getBinary("Portable blob",reinterpret_cast<char *>(&stored),1) && stored==0x59);
	value=0; manager.LoadSettings(settings); AT_PORTABLE_TEST_ASSERT(context,loads==2 && value==0x59); storage.Shutdown(); return true;
}
bool ATTestCoreVirtualStorageShutdown(ATPortableTestContext& context) {
	DeviceManagerPortable::Registry registry; ATDeviceManager manager; manager.Init(); unsigned calls=0; ATDeviceVirtualStorage storage;
	storage.Init(manager,[&](IATDeviceStorageManager&){++calls;},[&](IATDeviceStorageManager&){++calls;}); storage.Shutdown(); storage.Shutdown();
	VDRegistryAppKey settings("VirtualStorageShutdown"); manager.SaveSettings(settings); manager.LoadSettings(settings); AT_PORTABLE_TEST_ASSERT(context,calls==1); return true;
}
bool ATTestCoreVirtualStorageReinitialize(ATPortableTestContext& context) {
	DeviceManagerPortable::Registry registry; ATDeviceManager a,b; a.Init(); b.Init(); IATDeviceStorageManager *loaded=nullptr,*saved=nullptr; ATDeviceVirtualStorage storage;
	const auto load=[&](IATDeviceStorageManager& m){loaded=&m;}; const auto save=[&](IATDeviceStorageManager& m){saved=&m;};
	storage.Init(a,load,save); AT_PORTABLE_TEST_ASSERT(context,loaded==&a); storage.Shutdown(); storage.Init(b,load,save); AT_PORTABLE_TEST_ASSERT(context,loaded==&b);
	VDRegistryAppKey settings("VirtualStorageReinitialize"); a.SaveSettings(settings); AT_PORTABLE_TEST_ASSERT(context,!saved); b.SaveSettings(settings); AT_PORTABLE_TEST_ASSERT(context,saved==&b); storage.Shutdown(); return true;
}
