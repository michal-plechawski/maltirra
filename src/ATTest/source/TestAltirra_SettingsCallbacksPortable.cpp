#include "settingsportablefixture.h"
#include <devicemanager.h>
#include <at/atemulation/rtcv3021.h>
using namespace SettingsPortable;

bool ATTestAltirraSettingsMissingHost(ATPortableTestContext& context) {
	Fixture f; auto previous=ATSettingsSetHostServices({}); bool load=false,save=false,reset=false;
	try { ATLoadSettings(kATSettingsCategory_Hardware); } catch(const MyError&) { load=true; }
	try { ATSaveSettings(kATSettingsCategory_Hardware); } catch(const MyError&) { save=true; }
	try { ATSettingsSwitchProfile(17); } catch(const MyError&) { reset=true; }
	Observer observer; observer.Add(); ATLoadSettings(kATSettingsCategory_NVRAM);
	AT_PORTABLE_TEST_ASSERT(context,load && save && reset && ATSettingsGetCurrentProfileId()==0 && observer.calls.size()==1 && observer.calls[0].category==0x10000);
	ATSettingsSetHostServices(std::move(previous)); return true;
}
bool ATTestAltirraSettingsCallbackRemoval(ATPortableTestContext& context) {
	Fixture f; Observer a,b,c; a.Add(); b.Add(); c.Add(); a.action=[&](uint32,ATSettingsCategory,VDRegistryKey&) { a.Remove(); b.Remove(); };
	ATLoadSettings(kATSettingsCategory_NVRAM); AT_PORTABLE_TEST_ASSERT(context,a.calls.size()==1 && b.calls.empty() && c.calls.size()==1);
	ATLoadSettings(kATSettingsCategory_NVRAM); AT_PORTABLE_TEST_ASSERT(context,c.calls.size()==2); return true;
}
bool ATTestAltirraSettingsCallbackDuplicates(ATPortableTestContext& context) {
	Fixture f; Observer observer; observer.Add(); observer.Add(); ATLoadSettings(kATSettingsCategory_NVRAM);
	AT_PORTABLE_TEST_ASSERT(context,observer.calls.size()==2); observer.Remove(); ATLoadSettings(kATSettingsCategory_NVRAM); AT_PORTABLE_TEST_ASSERT(context,observer.calls.size()==3); return true;
}
bool ATTestAltirraSettingsCallbackGrowth(ATPortableTestContext& context) {
	Fixture f; Observer first; std::vector<std::unique_ptr<Observer>> added; first.Add();
	first.action=[&](uint32,ATSettingsCategory,VDRegistryKey&) { if(added.empty()) for(unsigned i=0;i<128;++i) { added.push_back(std::make_unique<Observer>()); added.back()->Add(); } };
	ATLoadSettings(kATSettingsCategory_NVRAM); AT_PORTABLE_TEST_ASSERT(context,first.calls.size()==1);
	for(const auto& item:added) AT_PORTABLE_TEST_ASSERT(context,item->calls.empty());
	ATLoadSettings(kATSettingsCategory_NVRAM); for(const auto& item:added) AT_PORTABLE_TEST_ASSERT(context,item->calls.size()==1); return true;
}
bool ATTestAltirraSettingsCallbackProfileNotifications(ATPortableTestContext& context) {
	Fixture f; f.Profile(17,kATSettingsCategory_Hardware,0,kATSettingsCategory_Hardware); Observer first,late; first.Add();
	first.action=[&](uint32 profile,ATSettingsCategory,VDRegistryKey&) { if(profile==17 && !late.registrations) late.Add(); };
	ATSettingsLoadProfile(17,Mask(3)); AT_PORTABLE_TEST_ASSERT(context,first.calls.size()==2 && late.calls.size()==1 && late.calls[0].profile==0); return true;
}
bool ATTestAltirraSettingsCallbackOwnerLifetime(ATPortableTestContext& context) {
	Fixture f; auto owner=std::make_unique<Observer>(); unsigned calls=0; owner->Add();
	owner->action=[&](uint32,ATSettingsCategory,VDRegistryKey&) { ++calls; owner.reset(); };
	ATLoadSettings(kATSettingsCategory_NVRAM); ATLoadSettings(kATSettingsCategory_NVRAM);
	AT_PORTABLE_TEST_ASSERT(context,!owner && calls==1); return true;
}
bool ATTestAltirraSettingsCallbackReentry(ATPortableTestContext& context) {
	Fixture f; Observer load,save(true); load.Add(); save.Add(); bool entered=false;
	load.action=[&](uint32,ATSettingsCategory,VDRegistryKey&) { if(!entered) { entered=true; ATSaveSettings(kATSettingsCategory_NVRAM); } };
	ATLoadSettings(kATSettingsCategory_NVRAM); AT_PORTABLE_TEST_ASSERT(context,entered && load.calls.size()==1 && save.calls.size()==1); return true;
}
bool ATTestAltirraSettingsCallbackException(ATPortableTestContext& context) {
	Fixture f; Observer first,second; first.Add(); second.Add(); first.action=[](uint32,ATSettingsCategory,VDRegistryKey&) { throw MyError("callback failure"); };
	bool caught=false; try { ATLoadSettings(kATSettingsCategory_NVRAM); } catch(const MyError&) { caught=true; }
	first.Remove(); ATLoadSettings(kATSettingsCategory_NVRAM); AT_PORTABLE_TEST_ASSERT(context,caught && second.calls.size()==1); return true;
}
bool ATTestAltirraSettingsHostDetach(ATPortableTestContext& context) {
	Fixture f; f.onExchange=[&](bool,ATSettingsCategory,VDRegistryKey&) { ATSettingsSetHostServices({}); };
	ATLoadSettings(kATSettingsCategory_AllCategories); AT_PORTABLE_TEST_ASSERT(context,f.exchanges.size()==1 && !f.afterLoads); return true;
}
bool ATTestAltirraSettingsHostDetachFromCallback(ATPortableTestContext& context) {
	Fixture f; Observer first,later; first.Add(); later.Add(); first.action=[](uint32,ATSettingsCategory,VDRegistryKey&) { ATSettingsSetHostServices({}); };
	ATLoadSettings(kATSettingsCategory_AllCategories); AT_PORTABLE_TEST_ASSERT(context,first.calls.size()==1 && later.calls.empty() && f.exchanges.empty() && !f.afterLoads); return true;
}
bool ATTestAltirraSettingsSwitchDetach(ATPortableTestContext& context) {
	Fixture f; Observer save(true); save.Add(); save.action=[](uint32,ATSettingsCategory,VDRegistryKey&) { ATSettingsSetHostServices({}); };
	ATSettingsSwitchProfile(17); AT_PORTABLE_TEST_ASSERT(context,ATSettingsGetCurrentProfileId()==0 && !f.resets && !f.afterLoads); return true;
}
bool ATTestAltirraSettingsNVRAMProfiles(ATPortableTestContext& context) {
	Fixture f; ATDeviceManager devices; devices.Init(); ATRTCV3021Emulator rtc;
	Observer load,save(true); load.action=[&](uint32 id,ATSettingsCategory mask,VDRegistryKey& key) { ATSettingsExchangeDeviceNVRAM(devices,false,id,mask,key); };
	save.action=[&](uint32 id,ATSettingsCategory mask,VDRegistryKey& key) { ATSettingsExchangeDeviceNVRAM(devices,true,id,mask,key); }; load.Add(); save.Add();
	for(uint32 id:{17U,23U}) { f.Profile(id,kATSettingsCategory_NVRAM); ATSettingsLoadProfile(id,kATSettingsCategory_None); ATRTCV3021Emulator::NVState state {}; std::fill_n(state.mData,10,uint8(id)); rtc.Load(state); rtc.Save(state,true); devices.SaveNVRAM("KMKJZ",&state,sizeof state); devices.SaveNVRAMInt("control",sint32(id)); ATSaveSettings(kATSettingsCategory_NVRAM); }
	for(uint32 id:{17U,23U}) { ATSettingsLoadProfile(id,kATSettingsCategory_NVRAM); ATRTCV3021Emulator::NVState state {}; sint32 control=0; AT_PORTABLE_TEST_ASSERT(context,devices.LoadNVRAM("KMKJZ",&state,sizeof state) && devices.LoadNVRAMInt("control",control)); rtc.Load(state); rtc.Save(state,false); AT_PORTABLE_TEST_ASSERT(context,std::all_of(std::begin(state.mData),std::end(state.mData),[&](uint8 b) { return b==id; }) && control==sint32(id)); }
	return true;
}
bool ATTestAltirraSettingsNVRAMLegacy(ATPortableTestContext& context) {
	Fixture f; ATDeviceManager devices; devices.Init(); devices.SaveNVRAMInt("legacy",0xA659);
	auto profile=Key(0); ATSettingsExchangeDeviceNVRAM(devices,true,0,kATSettingsCategory_NVRAM,profile);
	VDRegistryAppKey global("Nonvolatile RAM",false); VDRegistryKey wrong(profile,"Nonvolatile RAM",false);
	AT_PORTABLE_TEST_ASSERT(context,global.getInt("legacy")==0xA659 && !wrong.isReady());
	devices.SaveNVRAMInt("legacy",0); ATSettingsExchangeDeviceNVRAM(devices,false,0,kATSettingsCategory_NVRAM,profile); sint32 value=0;
	AT_PORTABLE_TEST_ASSERT(context,devices.LoadNVRAMInt("legacy",value) && value==0xA659); return true;
}
bool ATTestAltirraSettingsNVRAMCategoryGate(ATPortableTestContext& context) {
	Fixture f; ATDeviceManager devices; devices.Init(); devices.SaveNVRAMInt("value",17); auto profile=Key(17);
	ATSettingsExchangeDeviceNVRAM(devices,true,17,kATSettingsCategory_Hardware,profile); ATSettingsExchangeDeviceNVRAM(devices,false,17,kATSettingsCategory_Hardware,profile);
	VDRegistryKey missing(profile,"Nonvolatile RAM",false); sint32 value=0;
	AT_PORTABLE_TEST_ASSERT(context,!missing.isReady() && devices.LoadNVRAMInt("value",value) && value==17); return true;
}
