#include "settingsportablefixture.h"
using namespace SettingsPortable;

bool ATTestAltirraSettingsTags(ATPortableTestContext& context) {
	const wchar_t *tags[]={L"hardware",L"firmware",L"acceleration",L"debugging",L"devices",L"startupconfig",L"environment",L"color",L"view",L"inputMaps",L"input",L"speed",L"mountedimages",L"fullscreen",L"sound",L"boot",L"devicenvram"};
	for(unsigned i=0;i<17;++i) AT_PORTABLE_TEST_ASSERT(context,ATSettingsCategoryMaskToTagString(Mask(1U<<i))==tags[i] && ATSettingsCategoryMaskFromTagString(tags[i])==Mask(1U<<i));
	AT_PORTABLE_TEST_ASSERT(context,ATSettingsCategoryMaskToTagString(kATSettingsCategory_All)==L"all" && ATSettingsCategoryMaskFromTagString(L"all")==kATSettingsCategory_All && ATSettingsCategoryMaskToTagString(kATSettingsCategory_None).empty());
	AT_PORTABLE_TEST_ASSERT(context,ATSettingsCategoryMaskToTagString(Mask(0x10105))==L"hardware,acceleration,view,devicenvram" && ATSettingsCategoryMaskFromTagString(L"firmware,hardware,firmware,unknown")==Mask(3) && ATSettingsCategoryMaskFromTagString(L"Hardware, input,inputMaps")==kATSettingsCategory_InputMaps);
	AT_PORTABLE_TEST_ASSERT(context,ATSettingsCategoryMaskFromTagString(ATSettingsCategoryMaskToTagString(kATSettingsCategory_AllCategories).c_str())==kATSettingsCategory_All); return true;
}
bool ATTestAltirraSettingsMetadata(ATPortableTestContext& context) {
	Fixture f; f.Profile(17,Mask(0x10105),23,Mask(0x10101)); ATSettingsProfileSetName(17,L"Za\u017c\u00f3\u0142\u0107 \U0001F3AE"); ATSettingsProfileSetVisible(17,true);
	AT_PORTABLE_TEST_ASSERT(context,ATSettingsIsValidProfile(17) && !ATSettingsIsValidProfile(18) && ATSettingsProfileGetName(17)==L"Za\u017c\u00f3\u0142\u0107 \U0001F3AE" && ATSettingsProfileGetVisible(17) && ATSettingsProfileGetParent(17)==23 && ATSettingsProfileGetCategoryMask(17)==Mask(0x10105) && ATSettingsProfileGetSavedCategoryMask(17)==Mask(0x10101));
	ATSettingsProfileSetVisible(17,false); ATSettingsProfileSetCategoryMask(17,Mask(5));
	AT_PORTABLE_TEST_ASSERT(context,!ATSettingsProfileGetVisible(17) && ATSettingsProfileGetSavedCategoryMask(17)==Mask(1));
	AT_PORTABLE_TEST_ASSERT(context,ATSettingsProfileGetName(0)==L"Default" && !ATSettingsProfileGetParent(0) && ATSettingsProfileGetCategoryMask(0)==kATSettingsCategory_All && ATSettingsProfileGetSavedCategoryMask(0)==kATSettingsCategory_All); return true;
}
bool ATTestAltirraSettingsEnumeration(ATPortableTestContext& context) {
	Fixture f; for(uint32 id:{0xA6593775U,7U,0x100U}) f.Profile(id,kATSettingsCategory_Hardware);
	VDRegistryAppKey profiles("Profiles"); for(auto name:{"nothex00","0000000","000000000","00000000","Defaults"}) { VDRegistryKey key(profiles,name,true); key.setInt("value",1); }
	vdfastvector<uint32> ids; ids.push_back(7); ATSettingsProfileEnum(ids);
	AT_PORTABLE_TEST_ASSERT(context,(std::vector<uint32>(ids.begin(),ids.end())==std::vector<uint32>{7,0x100,0xA6593775})); return true;
}
bool ATTestAltirraSettingsFindName(ATPortableTestContext& context) {
	Fixture f; f.Profile(7,kATSettingsCategory_Hardware); ATSettingsProfileSetName(7,L"Atari XL");
	AT_PORTABLE_TEST_ASSERT(context,ATSettingsFindProfileByName(L"atari xl")==7 && ATSettingsFindProfileByName(L"missing")==kATProfileId_Invalid && ATSettingsFindProfileByName(nullptr)==0 && ATSettingsFindProfileByName(L"")==0); return true;
}
bool ATTestAltirraSettingsIdGeneration(ATPortableTestContext& context) {
	Fixture f; std::vector<uint32> generated;
	for(unsigned i=0;i<64;++i) { const auto id=ATSettingsGenerateProfileId(); AT_PORTABLE_TEST_ASSERT(context,id && id!=kATProfileId_Invalid && std::find(generated.begin(),generated.end(),id)==generated.end()); f.Profile(id,kATSettingsCategory_Hardware); generated.push_back(id); }
	return true;
}
bool ATTestAltirraSettingsStockProfiles(ATPortableTestContext& context) {
	Fixture f; AT_PORTABLE_TEST_ASSERT(context,ATLoadDefaultProfiles());
	const wchar_t *names[]={L"400/800 Computer",L"1200XL Computer",L"XL/XE Computer",L"XEGS Console",L"5200 Console"};
	const ATHardwareMode modes[]={kATHardwareMode_800,kATHardwareMode_1200XL,kATHardwareMode_800XL,kATHardwareMode_XEGS,kATHardwareMode_5200};
	std::vector<uint32> ids;
	for(unsigned i=0;i<5;++i) { const uint32 id=ATGetDefaultProfileId(ATDefaultProfile(i)); auto key=Key(id,false); AT_PORTABLE_TEST_ASSERT(context,id && std::find(ids.begin(),ids.end(),id)==ids.end() && ATSettingsProfileGetName(id)==names[i] && key.getInt("Hardware mode")==modes[i] && ATSettingsProfileGetVisible(id) && ATSettingsProfileGetCategoryMask(id)==Mask(i==4 ? 0x1637 : 3) && ATSettingsProfileGetSavedCategoryMask(id)==Mask(i==4 ? 0x1637 : 3)); ids.push_back(id); }
	VDRegistryAppKey key("Profiles",false); AT_PORTABLE_TEST_ASSERT(context,uint32(key.getInt("Current profile"))==ids[2] && !ATLoadDefaultProfiles()); return true;
}
bool ATTestAltirraSettingsDefaultMapping(ATPortableTestContext& context) {
	Fixture f; f.Profile(17,kATSettingsCategory_Hardware); ATSetDefaultProfileId(kATDefaultProfile_XL,17); ATSettingsLoadProfile(17,kATSettingsCategory_None);
	AT_PORTABLE_TEST_ASSERT(context,ATSettingsIsCurrentProfileADefault()); ATSetDefaultProfileId(kATDefaultProfile_XL,0);
	AT_PORTABLE_TEST_ASSERT(context,!ATSettingsIsCurrentProfileADefault()); ATSettingsSetInPortableMode(true); AT_PORTABLE_TEST_ASSERT(context,ATSettingsIsInPortableMode()); return true;
}
bool ATTestAltirraSettingsDeleteDefault(ATPortableTestContext& context) {
	Fixture f; f.Profile(7,kATSettingsCategory_Hardware); f.Profile(17,kATSettingsCategory_Hardware,7);
	ATSetDefaultProfileId(kATDefaultProfile_XL,17); ATSetDefaultProfileId(kATDefaultProfile_800,17);
	ATSettingsProfileDelete(17); VDRegistryAppKey defaults("Profiles\\Defaults",false);
	AT_PORTABLE_TEST_ASSERT(context,!ATSettingsIsValidProfile(17) && ATGetDefaultProfileId(kATDefaultProfile_XL)==7 && ATGetDefaultProfileId(kATDefaultProfile_800)==7 && defaults.getInt("XL")==7 && defaults.getInt("800")==7); return true;
}
bool ATTestAltirraSettingsSavedFallback(ATPortableTestContext& context) {
	Fixture f; f.Profile(17,Mask(3),7,kATSettingsCategory_Hardware); f.Profile(7,Mask(3),0,Mask(3));
	f.Value(17,kATSettingsCategory_Hardware,17); f.Value(17,kATSettingsCategory_Firmware,99); f.Value(7,kATSettingsCategory_Firmware,7);
	ATSettingsLoadProfile(17,Mask(3));
	AT_PORTABLE_TEST_ASSERT(context,f.values[0]==17 && f.values[1]==7 && (f.exchanges==std::vector<Exchange>{{false,17,1},{false,7,2}}) && f.afterLoads==1); return true;
}
bool ATTestAltirraSettingsInheritance(ATPortableTestContext& context) {
	Fixture f; f.Profile(17,kATSettingsCategory_Hardware,7,kATSettingsCategory_Hardware); f.Profile(7,kATSettingsCategory_Firmware,0,kATSettingsCategory_Firmware);
	Observer observer; observer.Add(); ATSettingsLoadProfile(17,Mask(7));
	AT_PORTABLE_TEST_ASSERT(context,(observer.calls==std::vector<Exchange>{{false,17,1},{false,7,2},{false,0,4}}) && (f.exchanges==std::vector<Exchange>{{false,17,1},{false,7,2},{false,0,4}})); return true;
}
bool ATTestAltirraSettingsCycleFallback(ATPortableTestContext& context) {
	for(bool self:{false,true}) { Fixture f; f.Profile(17,kATSettingsCategory_Hardware,self ? 17 : 7,kATSettingsCategory_Hardware); if(!self) f.Profile(7,kATSettingsCategory_Firmware,17,kATSettingsCategory_Firmware); ATSettingsLoadProfile(17,Mask(7));
		AT_PORTABLE_TEST_ASSERT(context,f.exchanges.size()==3 && f.exchanges.back().profile==0 && f.exchanges.back().category==4); }
	return true;
}
bool ATTestAltirraSettingsCategoryOrder(ATPortableTestContext& context) {
	Fixture f; Observer observer; observer.action=[&](uint32,ATSettingsCategory,VDRegistryKey&) { f.order.push_back("callback"); }; observer.Add();
	ATSettingsLoadProfile(0,kATSettingsCategory_AllCategories); std::vector<uint32> order; for(const auto& e:f.exchanges) order.push_back(e.category);
	AT_PORTABLE_TEST_ASSERT(context,(order==std::vector<uint32>{1,2,4,8,16,32,64,128,256,512,1024,2048,4096,8192,16384,32768}) && f.order.front()=="callback" && f.order.back()=="after"); return true;
}
bool ATTestAltirraSettingsSaveRouting(ATPortableTestContext& context) {
	Fixture f; f.Profile(17,kATSettingsCategory_Hardware,7); f.Profile(7,kATSettingsCategory_Firmware); ATSettingsLoadProfile(17,kATSettingsCategory_None); f.Clear(); f.values[0]=17; f.values[1]=7; f.values[2]=3;
	ATSaveSettings(Mask(7)); AT_PORTABLE_TEST_ASSERT(context,(f.exchanges==std::vector<Exchange>{{true,17,1},{true,7,2},{true,0,4}}) && ATSettingsProfileGetSavedCategoryMask(17)==Mask(1) && ATSettingsProfileGetSavedCategoryMask(7)==Mask(2));
	f.values.fill(0); ATLoadSettings(Mask(7)); AT_PORTABLE_TEST_ASSERT(context,f.values[0]==17 && f.values[1]==7 && f.values[2]==3); return true;
}
bool ATTestAltirraSettingsSavedMaskMerge(ATPortableTestContext& context) {
	Fixture f; f.Profile(17,Mask(3),0,kATSettingsCategory_Firmware); ATSettingsLoadProfile(17,kATSettingsCategory_None); ATSaveSettings(kATSettingsCategory_Hardware);
	AT_PORTABLE_TEST_ASSERT(context,ATSettingsProfileGetSavedCategoryMask(17)==Mask(3)); ATSettingsProfileSetCategoryMask(17,kATSettingsCategory_Hardware); AT_PORTABLE_TEST_ASSERT(context,ATSettingsProfileGetSavedCategoryMask(17)==Mask(1)); return true;
}
bool ATTestAltirraSettingsFailedSaveMask(ATPortableTestContext& context) {
	Fixture f; f.Profile(17,kATSettingsCategory_Hardware); ATSettingsLoadProfile(17,kATSettingsCategory_None);
	f.onExchange=[](bool,ATSettingsCategory,VDRegistryKey&) { throw MyError("Intentional settings failure"); }; bool caught=false; try { ATSaveSettings(kATSettingsCategory_Hardware); } catch(const MyError&) { caught=true; }
	AT_PORTABLE_TEST_ASSERT(context,caught && ATSettingsProfileGetSavedCategoryMask(17)==kATSettingsCategory_None);
	f.onExchange={}; ATSaveSettings(kATSettingsCategory_Hardware); AT_PORTABLE_TEST_ASSERT(context,ATSettingsProfileGetSavedCategoryMask(17)==kATSettingsCategory_Hardware); return true;
}
bool ATTestAltirraSettingsSaveSuppression(ATPortableTestContext& context) {
	Fixture f; for(bool bootstrap:{false,true}) { ATSettingsSetTemporaryProfileMode(!bootstrap); ATSettingsSetBootstrapProfileMode(bootstrap); ATSaveSettings(kATSettingsCategory_All); AT_PORTABLE_TEST_ASSERT(context,f.exchanges.empty()); }
	ATSettingsLoadProfile(0,kATSettingsCategory_None); AT_PORTABLE_TEST_ASSERT(context,!ATSettingsGetTemporaryProfileMode() && !ATSettingsGetBootstrapProfileMode()); ATSaveSettings(kATSettingsCategory_Hardware); AT_PORTABLE_TEST_ASSERT(context,f.exchanges.size()==1); return true;
}
bool ATTestAltirraSettingsSwitchSequence(ATPortableTestContext& context) {
	Fixture f; f.Profile(17,kATSettingsCategory_All); ATSettingsSwitchProfile(17);
	AT_PORTABLE_TEST_ASSERT(context,ATSettingsGetCurrentProfileId()==17 && f.resets==1 && f.afterLoads==1 && f.exchanges.size()==32 && f.exchanges.front().write && !f.exchanges.back().write && f.order[f.order.size()-2]=="after" && f.order.back()=="reset");
	VDRegistryAppKey key("Profiles",false); AT_PORTABLE_TEST_ASSERT(context,key.getInt("Current profile")==17); f.Clear(); ATSettingsSwitchProfile(17); AT_PORTABLE_TEST_ASSERT(context,f.exchanges.empty() && !f.resets); return true;
}
bool ATTestAltirraSettingsLoadLast(ATPortableTestContext& context) {
	Fixture f; f.Profile(17,kATSettingsCategory_Hardware,0,kATSettingsCategory_Hardware); VDRegistryAppKey key("Profiles"); key.setInt("Current profile",17);
	ATSettingsSetTemporaryProfileMode(true); ATSettingsSetBootstrapProfileMode(true); ATSettingsLoadLastProfile(kATSettingsCategory_Hardware);
	AT_PORTABLE_TEST_ASSERT(context,ATSettingsGetCurrentProfileId()==17 && !ATSettingsGetTemporaryProfileMode() && !ATSettingsGetBootstrapProfileMode() && !f.resets && f.exchanges.size()==1 && f.exchanges.front().profile==17); return true;
}
bool ATTestAltirraSettingsResetFlag(ATPortableTestContext& context) {
	Fixture f; AT_PORTABLE_TEST_ASSERT(context,!ATSettingsIsResetPending()); ATSettingsScheduleReset(); VDRegistryAppKey key("",false); AT_PORTABLE_TEST_ASSERT(context,ATSettingsIsResetPending() && key.getBool("Reset all pending")); return true;
}
