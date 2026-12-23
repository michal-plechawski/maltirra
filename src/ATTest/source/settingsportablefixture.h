// Profile engine and real registry provider; host exchanges record routing and
// persist independent category values. This fixture is not a simulator.
#ifndef f_ATTEST_SETTINGSPORTABLEFIXTURE_H
#define f_ATTEST_SETTINGSPORTABLEFIXTURE_H
#include <algorithm>
#include <array>
#include <bit>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <vd2/system/error.h>
#include <vd2/system/registrymemory.h>
#include <at/attest/portabletest.h>
#include <settings.h>
#include <constants.h>

namespace SettingsPortable {
inline ATSettingsCategory Mask(uint32 bits) { return ATSettingsCategory(bits); }
inline VDRegistryAppKey Key(uint32 id,bool write=true) {
	return VDRegistryAppKey(VDStringA().sprintf("Profiles\\%08X",id).c_str(),write);
}
struct Registry {
	Registry() : previous(VDGetRegistryProvider()),key(VDRegistryAppKey::getDefaultKey()) {
		VDSetRegistryProvider(&provider); VDRegistryAppKey::setDefaultKey("SettingsPortableTests");
	}
	~Registry() { VDRegistryAppKey::setDefaultKey(key.c_str()); VDSetRegistryProvider(previous); }
	IVDRegistryProvider *previous;
	VDStringA key;
	VDRegistryProviderMemory provider;
};
struct Exchange {
	bool write;
	uint32 profile,category;
	bool operator==(const Exchange&) const = default;
};
struct Fixture {
	Fixture() : oldId(ATSettingsGetCurrentProfileId()),oldTemporary(ATSettingsGetTemporaryProfileMode()),
		oldBootstrap(ATSettingsGetBootstrapProfileMode()),oldPortable(ATSettingsIsInPortableMode()) {
		ATSettingsHostServices services;
		services.mpExchangeCategory=[this](bool write,ATSettingsCategory category,VDRegistryKey& key) {
			const uint32 id=uint32(key.getInt("_ProbeProfile"));
			exchanges.push_back({write,id,uint32(category)}); order.push_back("exchange");
			if(onExchange) onExchange(write,category,key);
			const auto name=VDStringA().sprintf("value_%08X",uint32(category));
			const auto index=std::countr_zero(uint32(category));
			if(write) key.setInt(name.c_str(),values[index]); else values[index]=key.getInt(name.c_str(),values[index]);
		};
		services.mpAfterLoad=[this] { order.push_back("after"); ++afterLoads; };
		services.mpColdReset=[this] { order.push_back("reset"); ++resets; };
		previous=ATSettingsSetHostServices(std::move(services));
		for(unsigned i=0;i<kATDefaultProfileCount;++i) { defaults[i]=ATGetDefaultProfileId(ATDefaultProfile(i)); ATSetDefaultProfileId(ATDefaultProfile(i),0); }
		ATSettingsLoadProfile(0,kATSettingsCategory_None); ATSettingsSetInPortableMode(false); Clear();
	}
	~Fixture() {
		for(unsigned i=0;i<kATDefaultProfileCount;++i) ATSetDefaultProfileId(ATDefaultProfile(i),defaults[i]);
		ATSettingsLoadProfile(oldId,kATSettingsCategory_None);
		ATSettingsSetTemporaryProfileMode(oldTemporary); ATSettingsSetBootstrapProfileMode(oldBootstrap);
		ATSettingsSetInPortableMode(oldPortable); ATSettingsSetHostServices(std::move(previous));
	}
	void Clear() { exchanges.clear(); order.clear(); afterLoads=resets=0; }
	void Profile(uint32 id,ATSettingsCategory mask,uint32 parent=0,ATSettingsCategory saved=kATSettingsCategory_None) {
		ATSettingsProfileSetName(id,VDStringW().sprintf(L"Profile %u",id).c_str());
		ATSettingsProfileSetCategoryMask(id,mask); ATSettingsProfileSetParent(id,parent); ATSettingsProfileSetSavedCategoryMask(id,saved);
		auto key=Key(id); key.setInt("_ProbeProfile",sint32(id));
	}
	void Value(uint32 id,ATSettingsCategory category,sint32 value) { auto key=Key(id); key.setInt(VDStringA().sprintf("value_%08X",uint32(category)).c_str(),value); }
	Registry registry;
	uint32 oldId;
	bool oldTemporary,oldBootstrap,oldPortable;
	std::array<uint32,kATDefaultProfileCount> defaults {};
	ATSettingsHostServices previous;
	std::array<sint32,16> values {};
	std::vector<Exchange> exchanges;
	std::vector<std::string> order;
	unsigned afterLoads=0,resets=0;
	std::function<void(bool,ATSettingsCategory,VDRegistryKey&)> onExchange;
};
struct Observer {
	explicit Observer(bool save=false) : write(save) {
		callback=[this](uint32 profile,ATSettingsCategory mask,VDRegistryKey& key) {
			calls.push_back({write,profile,uint32(mask)}); if(action) action(profile,mask,key);
		};
	}
	~Observer() { while(registrations) Remove(); }
	void Add() { if(write) ATSettingsRegisterSaveCallback(&callback); else ATSettingsRegisterLoadCallback(&callback); ++registrations; }
	void Remove() { if(write) ATSettingsUnregisterSaveCallback(&callback); else ATSettingsUnregisterLoadCallback(&callback); if(registrations) --registrations; }
	bool write;
	unsigned registrations=0;
	ATSettingsLoadSaveCallback callback;
	std::vector<Exchange> calls;
	std::function<void(uint32,ATSettingsCategory,VDRegistryKey&)> action;
};
}
#endif
