// Real input-manager map definitions exchanged through a profile registry key.
#include <at/attest/portabletest.h>
#include <vd2/system/registry.h>
#include <vd2/system/registrymemory.h>
#include <inputmanager.h>
#include <inputmap.h>
#include "portmanagerportablefixture.h"
#include <settingsinputmaps.h>
#include <cstring>
#include <memory>

namespace {
struct RegistryScope {
	IVDRegistryProvider *mpPrevious=VDGetRegistryProvider();
	VDRegistryProviderMemory mProvider;
	RegistryScope() { VDSetRegistryProvider(&mProvider); }
	~RegistryScope() { VDSetRegistryProvider(mpPrevious); }
};
struct InputFixture {
	// Keep the full hardware fixture off the smaller default Windows stack.
	std::unique_ptr<PortManagerPortableFixture> mHardware=std::make_unique<PortManagerPortableFixture>();
	ATInputManager mInput;
	InputFixture() { mHardware->mPIA.WriteByte(2,4); mInput.Init(&mHardware->mVideo.mScheduler,&mHardware->mVideo.mScheduler,mHardware->mPOKEY,mHardware->mPorts,&mHardware->mLightPen); }
	~InputFixture() { mInput.Shutdown(); }
};
vdrefptr<ATInputMap> MakeMap(const wchar_t *name,uint32 port,uint32 inputCode,uint32 target,bool quick=false) {
	vdrefptr<ATInputMap> map(new ATInputMap);
	map->SetName(name); map->SetQuickMap(quick);
	const uint32 controller=map->AddController(kATInputControllerType_Joystick,port);
	map->AddMapping(inputCode,controller,target);
	return map;
}
bool FindMap(ATInputManager& input,const wchar_t *name,vdrefptr<ATInputMap>& result) {
	for(uint32 i=0;i<input.GetInputMapCount();++i) {
		vdrefptr<ATInputMap> map;
		if(!input.GetInputMapByIndex(i,~map)) return false;
		if(!wcscmp(map->GetName(),name)) { result=map; return true; }
	}
	return false;
}
}

bool ATTestAltirraSettingsInputMapsNestedSortedAndTail(ATPortableTestContext& context) {
	RegistryScope registry; InputFixture f;
	VDRegistryKey profile("SettingsInputMapsNested",false,true);
	{
		VDRegistryKey maps(profile,"Input maps",true);
		const uint8 stale[]={1,2,3,4}; maps.setBinary("Input map 2",(const char *)stale,sizeof stale);
	}
	f.mInput.AddInputMap(MakeMap(L"Zulu",1,kATInputCode_KeyZ,kATInputTrigger_Up));
	f.mInput.AddInputMap(MakeMap(L"Alpha",0,kATInputCode_KeyA,kATInputTrigger_Left));
	ATSettingsExchangeInputMapDefinitions(f.mInput,true,profile);
	VDRegistryKey maps(profile,"Input maps",false);
	ATInputMap first,second;
	AT_PORTABLE_TEST_ASSERT(context,maps.getBinaryLength("Input map 0")>=16 && maps.getBinaryLength("Input map 1")>=16 && maps.getBinaryLength("Input map 2")<0);
	AT_PORTABLE_TEST_ASSERT(context,first.Load(maps,"Input map 0") && second.Load(maps,"Input map 1"));
	AT_PORTABLE_TEST_ASSERT(context,!wcscmp(first.GetName(),L"Alpha") && !wcscmp(second.GetName(),L"Zulu"));
	AT_PORTABLE_TEST_ASSERT(context,profile.getBinaryLength("Input map 0")<0);
	return true;
}

bool ATTestAltirraSettingsInputMapsRoundTrip(ATPortableTestContext& context) {
	RegistryScope registry; VDRegistryKey profile("SettingsInputMapsRoundTrip",false,true);
	{
		InputFixture source;
		auto alpha=MakeMap(L"Alpha quick",0,kATInputCode_KeyA,kATInputTrigger_Up,true);
		auto zulu=MakeMap(L"Zulu",1,kATInputCode_KeyZ,kATInputTrigger_Left);
		source.mInput.AddInputMap(alpha); source.mInput.AddInputMap(zulu); source.mInput.ActivateInputMap(zulu,true);
		ATSettingsExchangeInputMapDefinitions(source.mInput,true,profile);
	}
	InputFixture restored;
	ATSettingsExchangeInputMapDefinitions(restored.mInput,false,profile);
	vdrefptr<ATInputMap> alpha,zulu;
	AT_PORTABLE_TEST_ASSERT(context,restored.mInput.GetInputMapCount()==2 && FindMap(restored.mInput,L"Alpha quick",alpha) && FindMap(restored.mInput,L"Zulu",zulu));
	AT_PORTABLE_TEST_ASSERT(context,!alpha->IsQuickMap() && !restored.mInput.IsInputMapEnabled(alpha) && !restored.mInput.IsInputMapEnabled(zulu));
	AT_PORTABLE_TEST_ASSERT(context,alpha->GetControllerCount()==1 && alpha->GetMappingCount()==1);
	return true;
}

bool ATTestAltirraSettingsInputMapsStopsAtFirstGap(ATPortableTestContext& context) {
	RegistryScope registry; VDRegistryKey profile("SettingsInputMapsContiguous",false,true);
	{
		InputFixture source;
		source.mInput.AddInputMap(MakeMap(L"Alpha",0,kATInputCode_KeyA,kATInputTrigger_Up));
		source.mInput.AddInputMap(MakeMap(L"Bravo",1,kATInputCode_KeyB,kATInputTrigger_Up));
		source.mInput.AddInputMap(MakeMap(L"Charlie",2,kATInputCode_KeyC,kATInputTrigger_Up));
		ATSettingsExchangeInputMapDefinitions(source.mInput,true,profile);
	}
	{
		VDRegistryKey maps(profile,"Input maps",true); const uint32 invalid=1;
		maps.setBinary("Input map 1",(const char *)&invalid,sizeof invalid);
	}
	InputFixture restored; ATSettingsExchangeInputMapDefinitions(restored.mInput,false,profile);
	vdrefptr<ATInputMap> first;
	AT_PORTABLE_TEST_ASSERT(context,restored.mInput.GetInputMapCount()==1 && FindMap(restored.mInput,L"Alpha",first));
	AT_PORTABLE_TEST_ASSERT(context,!FindMap(restored.mInput,L"Charlie",first));
	return true;
}

bool ATTestAltirraSettingsInputMapsEmptyAndMalformedDefaults(ATPortableTestContext& context) {
	RegistryScope registry; InputFixture f;
	f.mInput.Set5200Mode(true);
	f.mInput.AddInputMap(MakeMap(L"Discard me",0,kATInputCode_KeyA,kATInputTrigger_Up));
	VDRegistryKey emptyProfile("SettingsInputMapsEmpty",false,true);
	ATSettingsExchangeInputMapDefinitions(f.mInput,false,emptyProfile);
	const auto has5200Defaults=[&]() {
		if(!f.mInput.GetInputMapCount()) return false;
		vdrefptr<ATInputMap> discarded;
		if(FindMap(f.mInput,L"Discard me",discarded)) return false;
		for(uint32 i=0;i<f.mInput.GetInputMapCount();++i) {
			vdrefptr<ATInputMap> map;
			if(!f.mInput.GetInputMapByIndex(i,~map) || !map->HasControllerType(kATInputControllerType_5200Controller) || !map->GetMappingCount()) return false;
			for(uint32 j=0;j<map->GetControllerCount();++j)
				if(!ATInputIs5200ControllerType(map->GetController(j).mType)) return false;
		}
		return true;
	};
	AT_PORTABLE_TEST_ASSERT(context,has5200Defaults());
	VDRegistryKey malformedProfile("SettingsInputMapsMalformed",false,true);
	{ VDRegistryKey maps(malformedProfile,"Input maps",true); const uint32 bad=0; maps.setBinary("Input map 0",(const char *)&bad,sizeof bad); }
	ATSettingsExchangeInputMapDefinitions(f.mInput,false,malformedProfile);
	AT_PORTABLE_TEST_ASSERT(context,has5200Defaults());
	return true;
}

bool ATTestAltirraSettingsInputMapsReloadReleasesOldActivity(ATPortableTestContext& context) {
	RegistryScope registry; InputFixture f;
	auto active=MakeMap(L"Held key",0,kATInputCode_KeyA,kATInputTrigger_Up);
	f.mInput.AddInputMap(active); f.mInput.ActivateInputMap(active,true);
	f.mInput.OnButtonDown(0,kATInputCode_KeyA);
	AT_PORTABLE_TEST_ASSERT(context,(f.mHardware->mPIA.ReadByte(0)&1)==0 && f.mInput.IsInputMapped(0,kATInputCode_KeyA));
	VDRegistryKey profile("SettingsInputMapsReloadRelease",false,true);
	ATSettingsExchangeInputMapDefinitions(f.mInput,false,profile);
	AT_PORTABLE_TEST_ASSERT(context,!f.mInput.IsInputMapped(0,kATInputCode_KeyA) && (f.mHardware->mPIA.ReadByte(0)&1)!=0);
	return true;
}

bool ATTestAltirraSettingsInputMapsDefinitionsBeforeSelections(ATPortableTestContext& context) {
	RegistryScope registry; VDRegistryKey profile("SettingsInputMapsSelectionOrder",false,true);
	{
		InputFixture source;
		auto alpha=MakeMap(L"Alpha",0,kATInputCode_KeyA,kATInputTrigger_Up,true);
		auto zulu=MakeMap(L"Zulu",1,kATInputCode_KeyZ,kATInputTrigger_Left,true);
		source.mInput.AddInputMap(alpha); source.mInput.AddInputMap(zulu); source.mInput.ActivateInputMap(zulu,true);
		ATSettingsExchangeInputMapDefinitions(source.mInput,true,profile);
		source.mInput.SaveSelections(profile);
	}
	InputFixture restored;
	ATSettingsExchangeInputMapDefinitions(restored.mInput,false,profile);
	restored.mInput.LoadSelections(profile,kATInputControllerType_Joystick);
	vdrefptr<ATInputMap> alpha,zulu;
	AT_PORTABLE_TEST_ASSERT(context,FindMap(restored.mInput,L"Alpha",alpha) && FindMap(restored.mInput,L"Zulu",zulu));
	AT_PORTABLE_TEST_ASSERT(context,!restored.mInput.IsInputMapEnabled(alpha) && restored.mInput.IsInputMapEnabled(zulu) && alpha->IsQuickMap() && zulu->IsQuickMap());
	return true;
}
