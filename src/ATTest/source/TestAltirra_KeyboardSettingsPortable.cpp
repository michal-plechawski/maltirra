#include <at/attest/portabletest.h>
#include <keyboardlayout.h>
#include <keyboardsettings.h>
#include <vd2/system/Error.h>
#include <vd2/system/registry.h>
#include "simulatorportablefixture.h"
#include <algorithm>
#include <array>
#include <vector>

namespace {
bool SameOptions(const ATUIKeyboardOptions& a,const ATUIKeyboardOptions& b) {
	return a.mbRawKeys==b.mbRawKeys && a.mbFullRawKeys==b.mbFullRawKeys
		&& a.mArrowKeyMode==b.mArrowKeyMode && a.mLayoutMode==b.mLayoutMode
		&& a.mbAllowShiftOnColdReset==b.mbAllowShiftOnColdReset
		&& a.mbEnableFunctionKeys==b.mbEnableFunctionKeys
		&& a.mbAllowInputMapOverlap==b.mbAllowInputMapOverlap
		&& a.mbAllowInputMapModifierOverlap==b.mbAllowInputMapModifierOverlap;
}
struct Fixture {
	ATSimulatorTest::RegistryScope registry;
	ATKeyboardLayout layout;
	ATUIKeyboardOptions options=ATGetDefaultKeyboardOptions(),rebuilt=options;
	unsigned getCount=0,setCount=0,rebuildCount=0;
	std::vector<char> order;
	Fixture() { layout.Rebuild(options); }
	ATSettingsKeyboardHostServices Host() {
		ATSettingsKeyboardHostServices host;
		host.mpGetCustomKeyMap=[this](vdfastvector<uint32>& map) { ++getCount; layout.GetCustomMap(map); };
		host.mpSetCustomKeyMap=[this](const uint32 *map,size_t count) { ++setCount; order.push_back('S'); layout.SetCustomMap(map,count); };
		host.mpRebuildKeyboardMap=[this](const ATUIKeyboardOptions& value) { ++rebuildCount; order.push_back('R'); rebuilt=value; layout.Rebuild(value); };
		return host;
	}
};
}

bool ATTestAltirraKeyboardSettingsExactEncodingAndRoundTrip(ATPortableTestContext& context) {
	Fixture f;
	VDRegistryKey key("KeyboardSettingsExact",false,true);
	const uint32 map[]={ATUIPackKeyboardMapping(0x21,'Z',0),ATUIPackKeyboardMapping(0x15,'A',kATUIKeyboardMappingModifier_Shift)};
	AT_PORTABLE_TEST_ASSERT(context,f.layout.SetCustomMap(map,std::size(map)));
	f.options.mbRawKeys=false; f.options.mbFullRawKeys=true;
	f.options.mArrowKeyMode=ATUIKeyboardOptions::kAKM_DefaultCtrl;
	f.options.mLayoutMode=ATUIKeyboardOptions::kLM_Custom;
	f.options.mbAllowShiftOnColdReset=true; f.options.mbEnableFunctionKeys=true;
	f.options.mbAllowInputMapOverlap=true; f.options.mbAllowInputMapModifierOverlap=false;
	const auto expected=f.options;
	auto host=f.Host(); ATSettingsExchangeKeyboard(f.options,host,true,key);
	AT_PORTABLE_TEST_ASSERT(context,f.getCount==1 && !f.setCount && !f.rebuildCount);
	AT_PORTABLE_TEST_ASSERT(context,key.getBinaryLength("Keyboard: Custom Layout")==sizeof(map));
	std::array<uint32,2> saved{};
	AT_PORTABLE_TEST_ASSERT(context,key.getBinary("Keyboard: Custom Layout",reinterpret_cast<char *>(saved.data()),sizeof(saved)));
	AT_PORTABLE_TEST_ASSERT(context,saved[0]==map[0] && saved[1]==map[1]);
	AT_PORTABLE_TEST_ASSERT(context,!key.getBool("Keyboard: Raw mode",true) && key.getBool("Keyboard: Full raw mode",false));
	AT_PORTABLE_TEST_ASSERT(context,key.getInt("Keyboard: Arrow key mode")==ATUIKeyboardOptions::kAKM_DefaultCtrl && key.getInt("Keyboard: Layout mode")==ATUIKeyboardOptions::kLM_Custom);
	AT_PORTABLE_TEST_ASSERT(context,key.getBool("Keyboard: Allow shift on cold reset",false) && key.getBool("Keyboard: Enable function keys",false));
	AT_PORTABLE_TEST_ASSERT(context,key.getBool("Keyboard: Allow input map overlap",false) && !key.getBool("Keyboard: Allow input map modifier overlap",true));
	f.options=ATGetDefaultKeyboardOptions(); f.layout.SetCustomMap(nullptr,0);
	ATSettingsExchangeKeyboard(f.options,host,false,key);
	AT_PORTABLE_TEST_ASSERT(context,SameOptions(f.options,expected) && SameOptions(f.rebuilt,expected));
	AT_PORTABLE_TEST_ASSERT(context,f.setCount==1 && f.rebuildCount==1 && f.order==std::vector<char>({'S','R'}));
	uint32 scan=0;
	AT_PORTABLE_TEST_ASSERT(context,f.layout.GetScanCodeForVirtualKey('A',false,false,true,false,scan) && scan==0x15);
	AT_PORTABLE_TEST_ASSERT(context,f.layout.GetScanCodeForVirtualKey('Z',false,false,false,false,scan) && scan==0x21);
	return true;
}

bool ATTestAltirraKeyboardSettingsDefaultsAndMalformedEnums(ATPortableTestContext& context) {
	Fixture f; VDRegistryKey key("KeyboardSettingsDefaults",false,true);
	f.options.mArrowKeyMode=ATUIKeyboardOptions::kAKM_AutoCtrl;
	f.options.mLayoutMode=ATUIKeyboardOptions::kLM_Raw;
	const auto expected=f.options;
	key.setInt("Keyboard: Arrow key mode",-1); key.setInt("Keyboard: Layout mode",999);
	auto host=f.Host(); ATSettingsExchangeKeyboard(f.options,host,false,key);
	AT_PORTABLE_TEST_ASSERT(context,SameOptions(f.options,expected) && SameOptions(f.rebuilt,expected));
	AT_PORTABLE_TEST_ASSERT(context,!f.getCount && !f.setCount && f.rebuildCount==1);
	key.setString("Keyboard: Arrow key mode",L"invalid"); key.setString("Keyboard: Layout mode",L"invalid");
	ATSettingsExchangeKeyboard(f.options,host,false,key);
	AT_PORTABLE_TEST_ASSERT(context,SameOptions(f.options,expected) && f.rebuildCount==2);
	return true;
}

bool ATTestAltirraKeyboardSettingsBinaryLimitsAndEmptyClear(ATPortableTestContext& context) {
	Fixture f; VDRegistryKey key("KeyboardSettingsBinaryLimits",false,true);
	const uint32 original[]={ATUIPackKeyboardMapping(0x3F,'A',0)};
	f.layout.SetCustomMap(original,1);
	auto host=f.Host();
	const char invalid[]={1,2,3}; key.setBinary("Keyboard: Custom Layout",invalid,sizeof(invalid));
	ATSettingsExchangeKeyboard(f.options,host,false,key);
	std::vector<char> large(0x10000,'x'); key.setBinary("Keyboard: Custom Layout",large.data(),int(large.size()));
	ATSettingsExchangeKeyboard(f.options,host,false,key);
	AT_PORTABLE_TEST_ASSERT(context,!f.setCount && f.rebuildCount==2);
	vdfastvector<uint32> saved; f.layout.GetCustomMap(saved);
	AT_PORTABLE_TEST_ASSERT(context,saved.size()==1 && saved[0]==original[0]);
	key.setBinary("Keyboard: Custom Layout","",0); ATSettingsExchangeKeyboard(f.options,host,false,key);
	f.layout.GetCustomMap(saved);
	AT_PORTABLE_TEST_ASSERT(context,f.setCount==1 && f.rebuildCount==3 && saved.empty());
	// The largest accepted blob is below 64KiB, and keeps duplicate entries.
	vdfastvector<uint32> maxMap(0x3FFF,original[0]);
	key.setBinary("Keyboard: Custom Layout",reinterpret_cast<const char *>(maxMap.data()),int(maxMap.size()*sizeof(uint32)));
	ATSettingsExchangeKeyboard(f.options,host,false,key); f.layout.GetCustomMap(saved);
	AT_PORTABLE_TEST_ASSERT(context,f.setCount==2 && saved.size()==maxMap.size() && saved.front()==original[0] && saved.back()==original[0]);
	return true;
}

bool ATTestAltirraKeyboardSettingsMissingHostIsRejectedBeforeMutation(ATPortableTestContext& context) {
	Fixture f; VDRegistryKey key("KeyboardSettingsMissingHost",false,true);
	key.setBool("Keyboard: Raw mode",false);
	const auto original=f.options;
	for(unsigned mode=0;mode<3;++mode) {
		auto host=f.Host(); const bool write=mode==0;
		if(write) host.mpGetCustomKeyMap={}; else if(mode==1) host.mpSetCustomKeyMap={}; else host.mpRebuildKeyboardMap={};
		bool rejected=false; try { ATSettingsExchangeKeyboard(f.options,host,write,key); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && SameOptions(f.options,original));
		AT_PORTABLE_TEST_ASSERT(context,!f.getCount && !f.setCount && !f.rebuildCount);
		AT_PORTABLE_TEST_ASSERT(context,!key.getBool("Keyboard: Raw mode",true) && key.getBinaryLength("Keyboard: Custom Layout")<0);
	}
	return true;
}
