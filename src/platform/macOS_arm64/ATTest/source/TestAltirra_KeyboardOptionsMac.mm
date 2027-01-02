// Native keyboard options, commands, custom layout, reset policy, and persistence.
#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <commands_macos.h>
#include <keyboardlayout.h>
#include <at/ataudio/pokey.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>
#include <vd2/system/Error.h>
#include <algorithm>

namespace {
constexpr const char *kProfile="Profiles\\00000000";
struct RegistryScope {
	IVDRegistryProvider *mPrevious=VDGetRegistryProvider(); VDStringA mPreviousKey{VDRegistryAppKey::getDefaultKey()}; VDRegistryProviderMemory mRegistry;
	RegistryScope() { VDSetRegistryProvider(&mRegistry); VDRegistryAppKey::setDefaultKey("NativeKeyboardOptionsTests"); }
	~RegistryScope() { VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mPrevious); }
};
struct AppFixture {
	vdrefptr<ATMacApplication> mApp=ATCreateMacApplication();
	void Create(bool persist=false) { ATMacApplicationOptions o; o.observeApplicationActivity=false; o.visible=false; o.runTimer=false; o.persistPreferences=persist; o.muted=true; o.allowFilePanels=false; mApp->Create(o); }
	~AppFixture() { if(mApp) mApp->Destroy(); }
};
bool Same(const ATUIKeyboardOptions& a,const ATUIKeyboardOptions& b) {
	return a.mbRawKeys==b.mbRawKeys && a.mbFullRawKeys==b.mbFullRawKeys && a.mbEnableFunctionKeys==b.mbEnableFunctionKeys && a.mbAllowShiftOnColdReset==b.mbAllowShiftOnColdReset && a.mbAllowInputMapOverlap==b.mbAllowInputMapOverlap && a.mbAllowInputMapModifierOverlap==b.mbAllowInputMapModifierOverlap && a.mArrowKeyMode==b.mArrowKeyMode && a.mLayoutMode==b.mLayoutMode;
}
struct MachineState {
	ATSimulator& mSim; uint64 mTick; uint32 mCold; uint16 mPC; bool mRunning,mPaused;
	explicit MachineState(ATSimulator& sim):mSim(sim),mTick(sim.GetScheduler()->GetTick64()),mCold(sim.GetColdStartId()),mPC(sim.GetCPU().GetPC()),mRunning(sim.IsRunning()),mPaused(sim.IsPaused()) {}
	bool Unchanged() const { return mSim.GetScheduler()->GetTick64()==mTick && mSim.GetColdStartId()==mCold && mSim.GetCPU().GetPC()==mPC && mSim.IsRunning()==mRunning && mSim.IsPaused()==mPaused; }
};
}

bool ATTestAltirraKeyboardOptionsMacCommandsValidationAndNoReset(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; AppFixture f; f.Create(); auto& sim=f.mApp->GetSimulator(); f.mApp->Pause(true); MachineState machine(sim);
		const auto defaults=ATGetDefaultKeyboardOptions(); AT_PORTABLE_TEST_ASSERT(context,Same(f.mApp->GetKeyboardOptions(),defaults));
		const auto original=f.mApp->GetKeyboardOptions(); vdfastvector<uint32> originalMap; f.mApp->GetCustomKeyboardMap(originalMap);
		const char *commands[]={"Input.KeyboardLayoutDirect","Input.KeyboardModeCooked","Input.KeyboardModeRaw","Input.KeyboardModeFullScan","Input.KeyboardArrowModeAutoCtrl","Input.KeyboardArrowModeRaw","Input.ToggleAllowShiftOnReset","Input.Toggle1200XLFunctionKeys","Input.ToggleAllowInputMapKeyboardOverlap","Input.ToggleAllowInputMapKeyboardModifierOverlap"};
		for(const char *command:commands) ATExecuteMacUICommand(*f.mApp,command,true);
		const auto changed=f.mApp->GetKeyboardOptions();
		AT_PORTABLE_TEST_ASSERT(context,changed.mLayoutMode==ATUIKeyboardOptions::kLM_Raw && changed.mbRawKeys && changed.mbFullRawKeys && changed.mArrowKeyMode==ATUIKeyboardOptions::kAKM_DefaultCtrl && changed.mbAllowShiftOnColdReset && changed.mbEnableFunctionKeys && changed.mbAllowInputMapOverlap && !changed.mbAllowInputMapModifierOverlap && machine.Unchanged());
		ATExecuteMacUICommand(*f.mApp,"Input.KeyboardLayoutNatural",true);
		ATExecuteMacUICommand(*f.mApp,"Input.KeyboardLayoutCustom",true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetKeyboardOptions().mLayoutMode==ATUIKeyboardOptions::kLM_Custom);
		const auto beforeInvalid=f.mApp->GetKeyboardOptions();
		ATUIKeyboardOptions invalid=beforeInvalid; invalid.mLayoutMode=(ATUIKeyboardOptions::LayoutMode)-1;
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->SetKeyboardOptions(invalid) && Same(f.mApp->GetKeyboardOptions(),beforeInvalid) && machine.Unchanged());
		invalid=beforeInvalid; invalid.mArrowKeyMode=ATUIKeyboardOptions::kAKMCount;
		AT_PORTABLE_TEST_ASSERT(context,!f.mApp->SetKeyboardOptions(invalid) && Same(f.mApp->GetKeyboardOptions(),beforeInvalid) && machine.Unchanged());
		bool rejected=false; try { ATExecuteMacUICommand(*f.mApp,"Input.KeyboardModeRaw extra",true); } catch(const MyError&) { rejected=true; }
		bool editorRejected=false; try { ATExecuteMacUICommand(*f.mApp,"Input.KeyboardCustomizeLayoutDialog extra",true); } catch(const MyError&) { editorRejected=true; }
		ATExecuteMacUICommand(*f.mApp,"Input.KeyboardCustomizeLayoutDialog",true); // Panels-disabled embedding leaves the dialog closed.
		AT_PORTABLE_TEST_ASSERT(context,rejected && editorRejected && NSApp.modalWindow==nil && machine.Unchanged());
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetCustomKeyboardMap(originalMap.data(),originalMap.size()) && f.mApp->SetKeyboardOptions(original) && machine.Unchanged());
	}
	return true;
}

bool ATTestAltirraKeyboardOptionsMacMapCopyValidationAndIsolation(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; AppFixture first,second; first.Create(); second.Create();
		ATUIKeyboardOptions options=first.mApp->GetKeyboardOptions(); options.mLayoutMode=ATUIKeyboardOptions::kLM_Raw;
		AT_PORTABLE_TEST_ASSERT(context,first.mApp->SetKeyboardOptions(options));
		vdfastvector<uint32> expected; ATUIGetDefaultKeyMap(options,expected); std::reverse(expected.begin(),expected.end());
		AT_PORTABLE_TEST_ASSERT(context,first.mApp->SetCustomKeyboardMap(expected.data(),expected.size()));
		vdfastvector<uint32> sorted; first.mApp->GetCustomKeyboardMap(sorted);
		AT_PORTABLE_TEST_ASSERT(context,std::is_sorted(sorted.begin(),sorted.end()) && sorted.size()==expected.size());
		const auto before=sorted;
		AT_PORTABLE_TEST_ASSERT(context,!first.mApp->SetCustomKeyboardMap(nullptr,1));
		vdfastvector<uint32> after; first.mApp->GetCustomKeyboardMap(after);
		AT_PORTABLE_TEST_ASSERT(context,after.size()==before.size() && std::equal(after.begin(),after.end(),before.begin()));
		AT_PORTABLE_TEST_ASSERT(context,first.mApp->CopyKeyboardLayoutToCustom());
		ATUIKeyboardOptions customOptions=first.mApp->GetKeyboardOptions(); AT_PORTABLE_TEST_ASSERT(context,customOptions.mLayoutMode==ATUIKeyboardOptions::kLM_Custom);
		ATUIKeyboardOptions raw=customOptions; raw.mLayoutMode=ATUIKeyboardOptions::kLM_Raw; ATUIGetDefaultKeyMap(raw,expected); std::sort(expected.begin(),expected.end());
		first.mApp->GetCustomKeyboardMap(after);
		AT_PORTABLE_TEST_ASSERT(context,after.size()==expected.size() && std::equal(after.begin(),after.end(),expected.begin()) && !first.mApp->CopyKeyboardLayoutToCustom() && first.mApp->GetKeyboardOptions().mLayoutMode==ATUIKeyboardOptions::kLM_Custom);
		AT_PORTABLE_TEST_ASSERT(context,first.mApp->SetCustomKeyboardMap(nullptr,0)); first.mApp->GetCustomKeyboardMap(after);
		AT_PORTABLE_TEST_ASSERT(context,after.empty() && Same(second.mApp->GetKeyboardOptions(),ATGetDefaultKeyboardOptions()));
	}
	return true;
}

bool ATTestAltirraKeyboardOptionsMacProfileRoundTripMalformedAndEmbedding(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; AppFixture f; VDRegistryAppKey key(kProfile,true);
		ATUIKeyboardOptions saved=ATGetDefaultKeyboardOptions(); saved.mbFullRawKeys=true; saved.mbEnableFunctionKeys=true; saved.mbAllowShiftOnColdReset=true; saved.mbAllowInputMapOverlap=true; saved.mbAllowInputMapModifierOverlap=false; saved.mArrowKeyMode=ATUIKeyboardOptions::kAKM_AutoCtrl; saved.mLayoutMode=ATUIKeyboardOptions::kLM_Custom;
		vdfastvector<uint32> map; ATUIGetDefaultKeyMap(ATGetDefaultKeyboardOptions(),map);
		f.Create(true); AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetCustomKeyboardMap(map.data(),map.size()) && f.mApp->SetKeyboardOptions(saved)); f.mApp->Destroy();
		AT_PORTABLE_TEST_ASSERT(context,key.getBinaryLength("Keyboard: Custom Layout")==int(map.size()*sizeof(uint32)) && key.getBool("Keyboard: Raw mode",false) && key.getBool("Keyboard: Full raw mode",false) && key.getInt("Keyboard: Arrow key mode")==ATUIKeyboardOptions::kAKM_AutoCtrl && key.getInt("Keyboard: Layout mode")==ATUIKeyboardOptions::kLM_Custom && key.getBool("Keyboard: Allow shift on cold reset",false) && key.getBool("Keyboard: Enable function keys",false) && key.getBool("Keyboard: Allow input map overlap",false) && !key.getBool("Keyboard: Allow input map modifier overlap",true));
		f.Create(true); vdfastvector<uint32> loaded; f.mApp->GetCustomKeyboardMap(loaded); AT_PORTABLE_TEST_ASSERT(context,Same(f.mApp->GetKeyboardOptions(),saved) && loaded.size()==map.size() && std::equal(loaded.begin(),loaded.end(),map.begin())); f.mApp->Destroy();
		key.setString("Keyboard: Raw mode",L"invalid"); key.setBool("Keyboard: Full raw mode",true); key.setInt("Keyboard: Arrow key mode",ATUIKeyboardOptions::kAKMCount); key.setInt("Keyboard: Layout mode",ATUIKeyboardOptions::kLMCount); key.setString("Keyboard: Allow shift on cold reset",L"invalid"); const char malformed[3]={1,2,3}; key.setBinary("Keyboard: Custom Layout",malformed,3);
		f.Create(true); vdfastvector<uint32> badMap; f.mApp->GetCustomKeyboardMap(badMap); const auto badOptions=f.mApp->GetKeyboardOptions();
		AT_PORTABLE_TEST_ASSERT(context,badMap.empty() && badOptions.mbRawKeys==ATGetDefaultKeyboardOptions().mbRawKeys && badOptions.mbFullRawKeys && badOptions.mArrowKeyMode==ATUIKeyboardOptions::kAKM_InvertCtrl && badOptions.mLayoutMode==ATUIKeyboardOptions::kLM_Natural && !badOptions.mbAllowShiftOnColdReset); f.mApp->Destroy();
		key.setBool("Keyboard: Raw mode",false); key.setBool("Keyboard: Full raw mode",false); key.setInt("Keyboard: Layout mode",ATUIKeyboardOptions::kLM_Natural);
		f.Create(false); AT_PORTABLE_TEST_ASSERT(context,Same(f.mApp->GetKeyboardOptions(),ATGetDefaultKeyboardOptions()));
		ATUIKeyboardOptions embedded=saved; embedded.mLayoutMode=ATUIKeyboardOptions::kLM_Natural;
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetKeyboardOptions(embedded)); f.mApp->Destroy();
		AT_PORTABLE_TEST_ASSERT(context,key.getBool("Keyboard: Raw mode",false)==false && !key.getBool("Keyboard: Full raw mode",true) && key.getInt("Keyboard: Layout mode")==ATUIKeyboardOptions::kLM_Natural && key.getBinaryLength("Keyboard: Custom Layout")==3);
	}
	return true;
}

bool ATTestAltirraKeyboardOptionsMacColdResetShiftPolicy(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; AppFixture f; f.Create(); auto& sim=f.mApp->GetSimulator();
		ATUIKeyboardOptions options=f.mApp->GetKeyboardOptions(); options.mbAllowShiftOnColdReset=false;
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetKeyboardOptions(options));
		sim.GetPokey().SetShiftKeyState(true,true); ATExecuteMacUICommand(*f.mApp,"System.ColdResetComputerOnly",true);
		AT_PORTABLE_TEST_ASSERT(context,!sim.GetPokey().GetShiftKeyState());
		options=f.mApp->GetKeyboardOptions(); options.mbAllowShiftOnColdReset=true;
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetKeyboardOptions(options));
		sim.GetPokey().SetShiftKeyState(true,true); f.mApp->ResetComputerOnly();
		AT_PORTABLE_TEST_ASSERT(context,sim.GetPokey().GetShiftKeyState());
		const uint32 cold=sim.GetColdStartId(); bool rejected=false; try { ATExecuteMacUICommand(*f.mApp,"System.ColdResetComputerOnly invalid",true); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && sim.GetColdStartId()==cold && sim.GetPokey().GetShiftKeyState());
	}
	return true;
}
