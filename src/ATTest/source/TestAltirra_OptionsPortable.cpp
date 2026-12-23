#include <at/attest/portabletest.h>
#include <at/atcore/media.h>
#include <oshelper.h>
#include <options.h>
#include "devicemanagerportablefixture.h"
#include "cartridgeportablefixture.h"

namespace {
	struct Fixture {
		Fixture() : previous(g_ATOptions) { g_ATOptions=ATOptions(); }
		~Fixture() { while (holds) Resume(); g_ATOptions=previous; }
		void Suspend() { ATOptionsSuspendSave(); ++holds; }
		void Resume() { ATOptionsResumeSave(); --holds; }
		DeviceManagerPortable::Registry registry;
		ATOptions previous;
		unsigned holds=0;
	};
	struct Observer {
		~Observer() { ATOptionsRemoveUpdateCallback(Call,this); }
		void Add(bool now=false) { ATOptionsAddUpdateCallback(now,Call,this); }
		static void Call(ATOptions& opts,const ATOptions *prev,void *data) {
			auto& self=*static_cast<Observer *>(data); ++self.calls;
			if (self.fn) self.fn(opts,prev);
		}
		std::function<void(ATOptions&,const ATOptions *)> fn;
		unsigned calls=0;
	};
}
bool ATTestAltirraOptionsDefaults(ATPortableTestContext& context) {
	alignas(ATOptions) unsigned char memory[sizeof(ATOptions)];
	std::fill_n(memory,sizeof memory,0xA6);
	auto *p=new(memory) ATOptions;
	const bool valid=p->mEfficiencyMode==ATProcessEfficiencyMode::Default && p->mbDisplayD3D9 && p->mbDisplay3D && !p->mbDisplay16Bit && p->mbDisplayAccelScreenFX && !p->mbDisplayCustomRefresh && !p->mbSingleInstance && !p->mbPauseDuringMenu && p->mbLaunchAutoProfile && p->mThemeScale==100 && !p->mbDarkTheme && p->mErrorMode==kATErrorMode_Dialog && p->mbFullScreenBorderless && !p->mFullScreenWidth && !p->mFullScreenHeight && !p->mFullScreenRefreshRate && p->mDefaultWriteMode==kATMediaWriteMode_VRWSafe && p->mbCompatEnable && p->mbCompatEnableInternalDB && !p->mbCompatEnableExternalDB && p->mCompatExternalDBPath.empty() && !p->mbPollDirectories && !p->mbAccEnabled && !p->mbDirty && p->mSICFlashChip.empty() && p->mU1MBFlashChip.empty() && p->mMaxflash1MbFlashChip.empty() && p->mMaxflash8MbFlashChip.empty();
	p->~ATOptions();
	AT_PORTABLE_TEST_ASSERT(context,valid);
	return true;
}
bool ATTestAltirraOptionsLegacyLoad(ATPortableTestContext& context) {
	Fixture f; VDRegistryAppKey key("Settings");
	key.setBool("Startup: Reuse program instance",true);
	key.setBool("Display: Direct3D9",false); key.setBool("Display: 3D",false);
	key.setBool("Display: Use 16-bit surfaces",true); key.setBool("Display: Accelerate screen FX",false);
	key.setBool("Display: Use seamless custom refresh rate",true); key.setInt("Simulator: Error mode",kATErrorMode_ColdReset);
	key.setInt("Display: Full screen mode width",3840); key.setInt("Display: Full screen mode height",2160); key.setInt("Display: Full screen mode refresh rate",120); key.setBool("Display: Borderless mode",false);
	key.setString("Flash: SIC! cartridge flash mode","MX29F040"); key.setString("Flash: Ultimate1MB flash mode","SST39SF040"); key.setString("Flash: Maxflash 1Mb flash mode","M29F010B"); key.setString("Flash: Maxflash 8Mb flash mode","HY29F040A");
	key.setInt("UI: Theme scale factor",175); key.setBool("UI: Use dark theme",true); key.setBool("UI: Pause during menus",true); key.setBool("UI: Launch with automatic profile",false); key.setInt("Media: Default write mode",kATMediaWriteMode_RO);
	key.setBool("CompatDB: Enable",false); key.setBool("CompatDB: Enable internal DB",false); key.setBool("CompatDB: Enable external DB",true); key.setString("CompatDB: External DB path",L"/tmp/Za\u017c\u00f3\u0142\u0107/\U0001F3AE.atcompat");
	key.setBool("System: Force directory change polling",true); key.setString("System: Efficiency mode","efficiency"); key.setBool("Accessibility: Enable",true);
	g_ATOptions.mbDirty=true; ATOptionsLoad(); const auto& p=g_ATOptions;
	AT_PORTABLE_TEST_ASSERT(context,p.mbSingleInstance && !p.mbDisplayD3D9 && !p.mbDisplay3D && p.mbDisplay16Bit && !p.mbDisplayAccelScreenFX && p.mbDisplayCustomRefresh && p.mErrorMode==kATErrorMode_ColdReset && p.mFullScreenWidth==3840 && p.mFullScreenHeight==2160 && p.mFullScreenRefreshRate==120 && !p.mbFullScreenBorderless);
	AT_PORTABLE_TEST_ASSERT(context,p.mSICFlashChip=="MX29F040" && p.mU1MBFlashChip=="SST39SF040" && p.mMaxflash1MbFlashChip=="M29F010B" && p.mMaxflash8MbFlashChip=="HY29F040A" && p.mThemeScale==175 && p.mbDarkTheme && p.mbPauseDuringMenu && !p.mbLaunchAutoProfile && p.mDefaultWriteMode==kATMediaWriteMode_RO);
	AT_PORTABLE_TEST_ASSERT(context,!p.mbCompatEnable && !p.mbCompatEnableInternalDB && p.mbCompatEnableExternalDB && p.mCompatExternalDBPath==L"/tmp/Za\u017c\u00f3\u0142\u0107/\U0001F3AE.atcompat" && p.mbPollDirectories && p.mEfficiencyMode==ATProcessEfficiencyMode::Efficiency && p.mbAccEnabled && !p.mbDirty);
	return true;
}
bool ATTestAltirraOptionsSaveSchema(ATPortableTestContext& context) {
	Fixture f; auto& p=g_ATOptions;
	p.mbSingleInstance=true; p.mbDisplayD3D9=false; p.mbDisplay3D=false; p.mbDisplay16Bit=true; p.mbDisplayAccelScreenFX=false; p.mbDisplayCustomRefresh=true; p.mErrorMode=kATErrorMode_Pause; p.mbFullScreenBorderless=false;
	p.mFullScreenWidth=0x80000001U; p.mFullScreenHeight=1440; p.mFullScreenRefreshRate=144; p.mThemeScale=-123; p.mbDarkTheme=true; p.mbPauseDuringMenu=true; p.mbLaunchAutoProfile=false;
	p.mSICFlashChip="MX29F040"; p.mU1MBFlashChip="BM29F040"; p.mMaxflash1MbFlashChip="SST39SF010"; p.mMaxflash8MbFlashChip="SST39SF040";
	p.mDefaultWriteMode=kATMediaWriteMode_RW; p.mEfficiencyMode=ATProcessEfficiencyMode::Performance;
	p.mbCompatEnable=false; p.mbCompatEnableInternalDB=false; p.mbCompatEnableExternalDB=true; p.mCompatExternalDBPath=L"/tmp/\u03A9\U0001F3AE.atcompat"; p.mbPollDirectories=true; p.mbAccEnabled=true;
	const ATOptionsData expected=p; p.mbDirty=true; ATOptionsSave();
	VDRegistryAppKey key("Settings",false); VDStringA text; VDStringW path;
	key.getString("System: Efficiency mode",text); key.getString("CompatDB: External DB path",path);
	AT_PORTABLE_TEST_ASSERT(context,!p.mbDirty && text=="performance" && path==expected.mCompatExternalDBPath && key.getInt("UI: Theme scale factor")==-123 && uint32(key.getInt("Display: Full screen mode width"))==0x80000001U && key.getBool("Accessibility: Enable"));
	ATOptionsLoad();
	AT_PORTABLE_TEST_ASSERT(context,static_cast<const ATOptionsData&>(g_ATOptions)==expected && !g_ATOptions.mbDirty);
	return true;
}
bool ATTestAltirraOptionsEmptyLoad(ATPortableTestContext& context) {
	Fixture f; g_ATOptions.mFullScreenWidth=999; g_ATOptions.mbDirty=true; ATOptionsLoad();
	AT_PORTABLE_TEST_ASSERT(context,static_cast<const ATOptionsData&>(g_ATOptions)==ATOptionsData() && !g_ATOptions.mbDirty);
	return true;
}
bool ATTestAltirraOptionsEnums(ATPortableTestContext& context) {
	Fixture f; VDRegistryAppKey key("Settings");
	for (int value : {-1,int(kATErrorModeCount),0x7FFFFFFF}) {
		key.setInt("Simulator: Error mode",value); key.setInt("Media: Default write mode",value<0 ? value : 99); key.setString("System: Efficiency mode","future-mode"); ATOptionsLoad();
		AT_PORTABLE_TEST_ASSERT(context,g_ATOptions.mErrorMode==kATErrorMode_Dialog && g_ATOptions.mDefaultWriteMode==kATMediaWriteMode_VRWSafe && g_ATOptions.mEfficiencyMode==ATProcessEfficiencyMode::Default);
	}
	for (int mode=0; mode<kATErrorModeCount; ++mode) { key.setInt("Simulator: Error mode",mode); ATOptionsLoad(); AT_PORTABLE_TEST_ASSERT(context,g_ATOptions.mErrorMode==mode); }
	for (unsigned mode=0; mode<=kATMediaWriteMode_All; ++mode) { key.setInt("Media: Default write mode",int(mode)); ATOptionsLoad(); AT_PORTABLE_TEST_ASSERT(context,g_ATOptions.mDefaultWriteMode==mode); }
	for (const auto& mode : {std::pair{"default",ATProcessEfficiencyMode::Default},std::pair{"performance",ATProcessEfficiencyMode::Performance},std::pair{"efficiency",ATProcessEfficiencyMode::Efficiency}}) { key.setString("System: Efficiency mode",mode.first); ATOptionsLoad(); AT_PORTABLE_TEST_ASSERT(context,g_ATOptions.mEfficiencyMode==mode.second); }
	return true;
}
bool ATTestAltirraOptionsDirtyGate(ATPortableTestContext& context) {
	Fixture f; VDRegistryAppKey key("Settings"); key.setInt("UI: Theme scale factor",135);
	g_ATOptions.mThemeScale=175; ATOptionsSave();
	AT_PORTABLE_TEST_ASSERT(context,key.getInt("UI: Theme scale factor")==135);
	g_ATOptions.mbDirty=true; ATOptionsSave();
	AT_PORTABLE_TEST_ASSERT(context,key.getInt("UI: Theme scale factor")==175 && !g_ATOptions.mbDirty);
	key.setInt("UI: Theme scale factor",150); ATOptionsSave();
	AT_PORTABLE_TEST_ASSERT(context,key.getInt("UI: Theme scale factor")==150);
	return true;
}
bool ATTestAltirraOptionsNestedSave(ATPortableTestContext& context) {
	Fixture f; VDRegistryAppKey key("Settings"); key.setInt("UI: Theme scale factor",135);
	f.Suspend(); f.Suspend(); g_ATOptions.mThemeScale=175; g_ATOptions.mbDirty=true; ATOptionsSave();
	AT_PORTABLE_TEST_ASSERT(context,key.getInt("UI: Theme scale factor")==135 && g_ATOptions.mbDirty);
	f.Resume(); ATOptionsSave();
	AT_PORTABLE_TEST_ASSERT(context,key.getInt("UI: Theme scale factor")==135 && g_ATOptions.mbDirty);
	f.Resume();
	AT_PORTABLE_TEST_ASSERT(context,key.getInt("UI: Theme scale factor")==175 && !g_ATOptions.mbDirty);
	return true;
}
bool ATTestAltirraOptionsFlashDefaults(ATPortableTestContext& context) {
	Fixture f; g_ATOptions.mMaxflash1MbFlashChip="M29F010B"; g_ATOptions.mMaxflash8MbFlashChip="HY29F040A"; g_ATOptions.mSICFlashChip="MX29F040";
	const auto defaults=ATGetDefaultCartridgeFlashOptions();
	AT_PORTABLE_TEST_ASSERT(context,defaults.mMaxflash1MbFlashChip=="M29F010B" && defaults.mMaxflash8MbFlashChip=="HY29F040A" && defaults.mSICFlashChip=="MX29F040");
	for (const auto& chip : {std::pair{"",uint8(0x01)},std::pair{"M29F010B",uint8(0x20)},std::pair{"SST39SF010",uint8(0xBF)}}) {
		g_ATOptions.mMaxflash1MbFlashChip=chip.first;
		auto cart=std::make_unique<CartridgePortableFixture>(); cart->Load(kATCartridgeMode_MaxFlash_128K,false);
		cart->FlashUnlock(0x90); cart->Write(0xD500,0);
		AT_PORTABLE_TEST_ASSERT(context,cart->Read(0xA000)==chip.second);
	}
	return true;
}
bool ATTestAltirraOptionsResumeWithoutHold(ATPortableTestContext& context) {
	Fixture f; VDRegistryAppKey key("Settings"); key.setInt("UI: Theme scale factor",135);
	g_ATOptions.mThemeScale=175; g_ATOptions.mbDirty=true;
	ATOptionsResumeSave(); ATOptionsResumeSave();
	AT_PORTABLE_TEST_ASSERT(context,key.getInt("UI: Theme scale factor")==135 && g_ATOptions.mbDirty);
	f.Suspend(); ATOptionsSave();
	AT_PORTABLE_TEST_ASSERT(context,key.getInt("UI: Theme scale factor")==135 && g_ATOptions.mbDirty);
	f.Resume();
	AT_PORTABLE_TEST_ASSERT(context,key.getInt("UI: Theme scale factor")==175 && !g_ATOptions.mbDirty);
	return true;
}
bool ATTestAltirraOptionsCallbacks(ATPortableTestContext& context) {
	Fixture f; Observer deferred,immediate; bool initialNull=false,previousValid=false; std::string order;
	deferred.fn=[&](ATOptions& opts,const ATOptions *prev) { order+='A'; opts.mThemeScale+=25; previousValid=prev && prev->mThemeScale==125; };
	immediate.fn=[&](ATOptions&,const ATOptions *prev) { order+='B'; if (immediate.calls==1) initialNull=prev==nullptr; };
	deferred.Add(); immediate.Add(true);
	AT_PORTABLE_TEST_ASSERT(context,!deferred.calls && immediate.calls==1 && initialNull && order=="B");
	ATOptions prev=g_ATOptions; prev.mThemeScale=125; g_ATOptions.mThemeScale=150; order.clear();
	ATOptionsRunUpdateCallbacks(&prev);
	AT_PORTABLE_TEST_ASSERT(context,order=="AB" && deferred.calls==1 && immediate.calls==2 && previousValid && prev.mThemeScale==125 && g_ATOptions.mThemeScale==175);
	return true;
}
bool ATTestAltirraOptionsCallbackRemoval(ATPortableTestContext& context) {
	Fixture f; Observer a,b,c; a.Add(); b.Add(); c.Add();
	a.fn=[&](ATOptions&,const ATOptions *) { ATOptionsRemoveUpdateCallback(Observer::Call,&a); ATOptionsRemoveUpdateCallback(Observer::Call,&b); };
	ATOptionsRunUpdateCallbacks(nullptr);
	AT_PORTABLE_TEST_ASSERT(context,a.calls==1 && !b.calls && c.calls==1);
	ATOptionsRunUpdateCallbacks(nullptr);
	AT_PORTABLE_TEST_ASSERT(context,a.calls==1 && !b.calls && c.calls==2);
	return true;
}
bool ATTestAltirraOptionsCallbackReallocation(ATPortableTestContext& context) {
	Fixture f; Observer a,b; std::vector<std::unique_ptr<Observer>> added;
	a.fn=[&](ATOptions&,const ATOptions *) { if (a.calls==1) for (unsigned i=0;i<128;++i) { added.push_back(std::make_unique<Observer>()); added.back()->Add(); } };
	a.Add(); b.Add(); ATOptionsRunUpdateCallbacks(nullptr);
	AT_PORTABLE_TEST_ASSERT(context,a.calls==1 && b.calls==1 && added.size()==128);
	for (const auto& p:added) AT_PORTABLE_TEST_ASSERT(context,p->calls==0);
	ATOptionsRunUpdateCallbacks(nullptr);
	for (const auto& p:added) AT_PORTABLE_TEST_ASSERT(context,p->calls==1);
	return true;
}
bool ATTestAltirraOptionsCallbackReplacement(ATPortableTestContext& context) {
	Fixture f; Observer a,b; a.Add(); b.Add();
	a.fn=[&](ATOptions&,const ATOptions *) { if (a.calls==1) { ATOptionsRemoveUpdateCallback(Observer::Call,&b); b.Add(); } };
	ATOptionsRunUpdateCallbacks(nullptr);
	AT_PORTABLE_TEST_ASSERT(context,a.calls==1 && b.calls==0);
	ATOptionsRunUpdateCallbacks(nullptr);
	AT_PORTABLE_TEST_ASSERT(context,a.calls==2 && b.calls==1);
	return true;
}
bool ATTestAltirraOptionsCallbackOwnerLifetime(ATPortableTestContext& context) {
	Fixture f; Observer a; auto view=std::make_unique<Observer>(); unsigned called=0;
	a.fn=[&](ATOptions&,const ATOptions *) { view.reset(); };
	view->fn=[&](ATOptions&,const ATOptions *) { ++called; };
	a.Add(); view->Add(); ATOptionsRunUpdateCallbacks(nullptr);
	AT_PORTABLE_TEST_ASSERT(context,!view && !called && a.calls==1);
	return true;
}
bool ATTestAltirraOptionsCallbackReentry(ATPortableTestContext& context) {
	Fixture f; Observer a,b; std::string order;
	a.fn=[&](ATOptions&,const ATOptions *) { order+='A'; if (a.calls==1) ATOptionsRunUpdateCallbacks(nullptr); };
	b.fn=[&](ATOptions&,const ATOptions *) { order+='B'; };
	a.Add(); b.Add(); ATOptionsRunUpdateCallbacks(nullptr);
	AT_PORTABLE_TEST_ASSERT(context,order=="AABB" && a.calls==2 && b.calls==2);
	return true;
}
bool ATTestAltirraOptionsCallbackImmediateRegistration(ATPortableTestContext& context) {
	Fixture f; Observer a,b;
	a.fn=[&](ATOptions&,const ATOptions *) { if (a.calls==1) b.Add(true); };
	a.Add(); ATOptionsRunUpdateCallbacks(nullptr);
	AT_PORTABLE_TEST_ASSERT(context,a.calls==1 && b.calls==1);
	ATOptionsRunUpdateCallbacks(nullptr);
	AT_PORTABLE_TEST_ASSERT(context,a.calls==2 && b.calls==2);
	return true;
}
bool ATTestAltirraOptionsDuplicateCallbacks(ATPortableTestContext& context) {
	Fixture f; Observer a; a.Add(); a.Add(); ATOptionsRunUpdateCallbacks(nullptr);
	AT_PORTABLE_TEST_ASSERT(context,a.calls==2);
	ATOptionsRemoveUpdateCallback(Observer::Call,&a); ATOptionsRunUpdateCallbacks(nullptr);
	AT_PORTABLE_TEST_ASSERT(context,a.calls==2);
	ATOptionsAddUpdateCallback(false,nullptr); ATOptionsAddUpdateCallback(true,nullptr); ATOptionsRemoveUpdateCallback(nullptr);
	ATOptionsRunUpdateCallbacks(nullptr);
	return true;
}
