// Functional settings exchange checks against real simulator input state.
#include "simulatorportablefixture.h"
#include <settingsinput.h>
#include <at/attest/portabletest.h>
#include <at/atcore/ksyms.h>
#include <at/ataudio/pokey.h>
#include <inputmap.h>
#include <joysticksource.h>
#include <lightpen.h>
#include <vd2/system/Error.h>
#include <vd2/system/bitmath.h>
#include <vd2/system/registry.h>
#include <memory>
#include <iterator>
#include <limits>
#include <vector>

namespace {
using ATSimulatorTest::Machine;

class EmptyJoystickSource final : public IATJoystickSource {
public:
	bool Init() override { return true; }
	void Shutdown() override {}
	void RescanForDevices() override {}
	bool Poll(std::vector<ATJoystickDeviceState>& devices) override { devices.clear(); return true; }
};

struct InputFixture {
	std::unique_ptr<Machine> mMachine = std::make_unique<Machine>();
	ATUIKeyboardOptions mOptions {};
	bool mAutoCapture = true;
	bool mRawInput = false;
	std::vector<uint32> mCustomKeyMap { 11, 22, 33 };
	uint32 mGetKeyMapCount = 0;
	uint32 mSetKeyMapCount = 0;
	uint32 mRebuildCount = 0;
	ATUIKeyboardOptions mLastRebuiltOptions {};

	InputFixture() {
		mOptions.mbRawKeys = false;
		mOptions.mbFullRawKeys = false;
		mOptions.mbEnableFunctionKeys = true;
		mOptions.mbAllowShiftOnColdReset = false;
		mOptions.mbAllowInputMapOverlap = false;
		mOptions.mbAllowInputMapModifierOverlap = false;
		mOptions.mArrowKeyMode = ATUIKeyboardOptions::kAKM_DefaultCtrl;
		mOptions.mLayoutMode = ATUIKeyboardOptions::kLM_Natural;

		std::unique_ptr<IATJoystickManager> manager(ATCreateJoystickManagerWithSource(std::make_unique<EmptyJoystickSource>()));
		if (!manager || !manager->Init(nullptr, mMachine->sim->GetInputManager()))
			throw MyError("Cannot initialize portable input settings joystick manager.");
		mMachine->sim->SetJoystickManager(manager.release());
	}

	ATSettingsInputHostServices Host() {
		ATSettingsInputHostServices host;
		host.mpGetMouseAutoCapture = [this] { return mAutoCapture; };
		host.mpSetMouseAutoCapture = [this](bool value) { mAutoCapture = value; };
		host.mpGetRawInputEnabled = [this] { return mRawInput; };
		host.mpSetRawInputEnabled = [this](bool value) { mRawInput = value; };
		host.mpGetCustomKeyMap = [this](vdfastvector<uint32>& output) { ++mGetKeyMapCount; output.assign(mCustomKeyMap.begin(), mCustomKeyMap.end()); };
		host.mpSetCustomKeyMap = [this](const uint32 *values, size_t count) {
			++mSetKeyMapCount;
			if (count) mCustomKeyMap.assign(values, values + count); else mCustomKeyMap.clear();
		};
		host.mpRebuildKeyboardMap = [this](const ATUIKeyboardOptions& options) { ++mRebuildCount; mLastRebuiltOptions = options; };
		return host;
	}

	ATSimulator& Sim() { return *mMachine->sim; }
	ATInputManager& Input() { return *Sim().GetInputManager(); }
};

vdrefptr<ATInputMap> MakeInputMap(const wchar_t *name, ATInputControllerType type, uint32 port, uint32 keyCode, uint32 target) {
	vdrefptr<ATInputMap> map(new ATInputMap);
	map->SetName(name);
	const uint32 controller = map->AddController(type, port);
	map->AddMapping(keyCode, controller, target);
	return map;
}

bool HasActiveControllerType(ATInputManager& input, ATInputControllerType type) {
	for (uint32 i = 0; i < input.GetInputMapCount(); ++i) {
		vdrefptr<ATInputMap> map;
		if (!input.GetInputMapByIndex(i, ~map))
			return false;
		if (input.IsInputMapEnabled(map) && map->HasControllerType(type))
			return true;
	}
	return false;
}
}

bool ATTestAltirraSettingsInputDefaultsPreserveLiveValues(ATPortableTestContext& context) {
	InputFixture f;
	auto& sim = f.Sim();
	auto *lightPen = sim.GetLightPenPort();
	lightPen->SetAdjust(false, vdint2(9, -4));
	lightPen->SetAdjust(true, vdint2(-3, 12));
	lightPen->SetNoiseMode(ATLightPenNoiseMode::High);
	lightPen->SetImmediateUpdateEnabled(true);
	sim.GetPokey().SetImmediatePotUpdateEnabled(true);
	sim.SetPotNoiseEnabled(true);
	const ATJoystickTransforms transforms = sim.GetJoystickManager()->GetTransforms();
	VDRegistryKey key("SettingsInputDefaults", false, true);
	auto host = f.Host();
	ATSettingsExchangeInput(sim, f.mOptions, host, false, key);
	AT_PORTABLE_TEST_ASSERT(context, f.mAutoCapture && !f.mRawInput);
	AT_PORTABLE_TEST_ASSERT(context, lightPen->GetAdjust(false) == vdint2(9, -4) && lightPen->GetAdjust(true) == vdint2(-3, 12));
	// The string enum uses its declared default when the key is absent.
	AT_PORTABLE_TEST_ASSERT(context, lightPen->GetNoiseMode() == ATLightPenNoiseMode::None);
	AT_PORTABLE_TEST_ASSERT(context, sim.GetPokey().IsImmediatePotUpdateEnabled() && lightPen->GetImmediateUpdateEnabled() && sim.GetPotNoiseEnabled());
	const auto after = sim.GetJoystickManager()->GetTransforms();
	AT_PORTABLE_TEST_ASSERT(context, after.mStickAnalogDeadZone == transforms.mStickAnalogDeadZone && after.mStickAnalogPower == transforms.mStickAnalogPower);
	AT_PORTABLE_TEST_ASSERT(context, !f.mOptions.mbRawKeys && f.mOptions.mbEnableFunctionKeys && f.mOptions.mLayoutMode == ATUIKeyboardOptions::kLM_Natural);
	AT_PORTABLE_TEST_ASSERT(context, f.mRebuildCount == 1 && f.mSetKeyMapCount == 0);
	return true;
}

bool ATTestAltirraSettingsInputWriteRegistryFormat(ATPortableTestContext& context) {
	InputFixture f;
	auto& sim = f.Sim();
	f.mAutoCapture = false;
	f.mRawInput = true;
	f.mCustomKeyMap = { 0x11223344, 0x55667788, 0xAABBCCDD };
	f.mOptions.mbRawKeys = true;
	f.mOptions.mbFullRawKeys = true;
	f.mOptions.mbEnableFunctionKeys = false;
	f.mOptions.mbAllowShiftOnColdReset = true;
	f.mOptions.mbAllowInputMapOverlap = true;
	f.mOptions.mbAllowInputMapModifierOverlap = true;
	f.mOptions.mArrowKeyMode = ATUIKeyboardOptions::kAKM_AutoCtrl;
	f.mOptions.mLayoutMode = ATUIKeyboardOptions::kLM_Custom;
	auto *lightPen = sim.GetLightPenPort();
	lightPen->SetAdjust(false, vdint2(-21, 33));
	lightPen->SetAdjust(true, vdint2(12, -9));
	lightPen->SetNoiseMode(ATLightPenNoiseMode::Low);
	lightPen->SetImmediateUpdateEnabled(true);
	sim.GetPokey().SetImmediatePotUpdateEnabled(true);
	sim.SetPotNoiseEnabled(false);
	ATJoystickTransforms transforms = sim.GetJoystickManager()->GetTransforms();
	transforms.mStickAnalogDeadZone = 1234;
	transforms.mStickDigitalDeadZone = 2345;
	transforms.mStickAnalogPower = 1.375f;
	transforms.mTriggerAnalogDeadZone = 3456;
	transforms.mTriggerDigitalDeadZone = 4567;
	transforms.mTriggerAnalogPower = 0.625f;
	sim.GetJoystickManager()->SetTransforms(transforms);
	auto activeMap = MakeInputMap(L"Selected keyboard-free map", kATInputControllerType_Joystick, 0, kATInputCode_KeyA, kATInputTrigger_Up);
	activeMap->SetQuickMap(true);
	f.Input().AddInputMap(activeMap);
	f.Input().ActivateInputMap(activeMap, true);
	VDRegistryKey key("SettingsInputWrite", false, true);
	key.setString("Unrelated", L"keep");
	auto host = f.Host();
	ATSettingsExchangeInput(sim, f.mOptions, host, true, key);
	AT_PORTABLE_TEST_ASSERT(context, !key.getBool("Mouse: Auto-capture", true) && key.getBool("Mouse: Use raw input API", false));
	AT_PORTABLE_TEST_ASSERT(context, key.getInt("Light Gun: Adjust X 2") == -21 && key.getInt("Light Gun: Adjust Y 2") == 33);
	AT_PORTABLE_TEST_ASSERT(context, key.getInt("Light Pen: Adjust X 2") == 12 && key.getInt("Light Pen: Adjust Y 2") == -9);
	VDStringA noise;
	AT_PORTABLE_TEST_ASSERT(context, key.getString("Light Pen: Noise Mode", noise) && noise == "low");
	AT_PORTABLE_TEST_ASSERT(context, key.getBinaryLength("Keyboard: Custom Layout") == 3 * sint32(sizeof(uint32)));
	std::array<uint32, 3> savedKeyMap {};
	const std::array<uint32, 3> expectedKeyMap { 0x11223344, 0x55667788, 0xAABBCCDD };
	AT_PORTABLE_TEST_ASSERT(context, key.getBinary("Keyboard: Custom Layout", reinterpret_cast<char *>(savedKeyMap.data()), sizeof savedKeyMap));
	AT_PORTABLE_TEST_ASSERT(context, savedKeyMap == expectedKeyMap && f.mGetKeyMapCount == 1);
	AT_PORTABLE_TEST_ASSERT(context, key.getBool("Keyboard: Raw mode", false) && key.getBool("Keyboard: Full raw mode", false));
	AT_PORTABLE_TEST_ASSERT(context, key.getInt("Keyboard: Arrow key mode") == ATUIKeyboardOptions::kAKM_AutoCtrl && key.getInt("Keyboard: Layout mode") == ATUIKeyboardOptions::kLM_Custom);
	AT_PORTABLE_TEST_ASSERT(context, key.getBool("Keyboard: Allow shift on cold reset", false) && !key.getBool("Keyboard: Enable function keys", true));
	AT_PORTABLE_TEST_ASSERT(context, key.getBool("Keyboard: Allow input map overlap", false) && key.getBool("Keyboard: Allow input map modifier overlap", false));
	AT_PORTABLE_TEST_ASSERT(context, key.getInt("Input: Stick analog dead zone") == 1234 && key.getInt("Input: Stick digital dead zone") == 2345);
	AT_PORTABLE_TEST_ASSERT(context, uint32(key.getInt("Input: Stick analog power")) == VDGetFloatAsInt(1.375f));
	AT_PORTABLE_TEST_ASSERT(context, key.getInt("Input: Trigger analog dead zone") == 3456 && key.getInt("Input: Trigger digital dead zone") == 4567);
	AT_PORTABLE_TEST_ASSERT(context, uint32(key.getInt("Input: Trigger analog power")) == VDGetFloatAsInt(0.625f));
	AT_PORTABLE_TEST_ASSERT(context, key.getBool("Input: Allow immediate pot updates", false) && key.getBool("Input: Allow immediate light pen updates", false));
	VDStringW unrelated;
	AT_PORTABLE_TEST_ASSERT(context, !key.getBool("Input: Pot noise enabled", true) && key.getString("Unrelated", unrelated) && unrelated == L"keep");
	VDStringW activeNames, quickNames;
	AT_PORTABLE_TEST_ASSERT(context, key.getString("Input: Active map names", activeNames) && activeNames == L"Selected keyboard-free map");
	AT_PORTABLE_TEST_ASSERT(context, key.getString("Input: Quick map names", quickNames) && quickNames == L"Selected keyboard-free map");
	return true;
}

bool ATTestAltirraSettingsInputReadValuesAndRebuildOrder(ATPortableTestContext& context) {
	InputFixture f;
	auto& sim = f.Sim();
	VDRegistryKey key("SettingsInputRead", false, true);
	key.setBool("Mouse: Auto-capture", false);
	key.setBool("Mouse: Use raw input API", true);
	key.setInt("Light Gun: Adjust X 2", -17); key.setInt("Light Gun: Adjust Y 2", 29);
	key.setInt("Light Pen: Adjust X 2", 42); key.setInt("Light Pen: Adjust Y 2", -31);
	key.setString("Light Pen: Noise Mode", L"high");
	const uint32 mapValues[] = { 0x1234, 0x5678, 0x9ABC, 0xDEF0 };
	key.setBinary("Keyboard: Custom Layout", reinterpret_cast<const char *>(mapValues), sizeof mapValues);
	key.setBool("Keyboard: Raw mode", true); key.setBool("Keyboard: Full raw mode", true);
	key.setInt("Keyboard: Arrow key mode", ATUIKeyboardOptions::kAKM_AutoCtrl);
	key.setInt("Keyboard: Layout mode", ATUIKeyboardOptions::kLM_Custom);
	key.setBool("Keyboard: Allow shift on cold reset", true); key.setBool("Keyboard: Enable function keys", false);
	key.setBool("Keyboard: Allow input map overlap", true); key.setBool("Keyboard: Allow input map modifier overlap", true);
	key.setInt("Input: Stick analog dead zone", 777); key.setInt("Input: Stick digital dead zone", 888);
	key.setInt("Input: Stick analog power", VDGetFloatAsInt(1.5f));
	key.setInt("Input: Trigger analog dead zone", 999); key.setInt("Input: Trigger digital dead zone", 1111);
	key.setInt("Input: Trigger analog power", VDGetFloatAsInt(0.75f));
	key.setBool("Input: Allow immediate pot updates", true); key.setBool("Input: Allow immediate light pen updates", true); key.setBool("Input: Pot noise enabled", false);
	auto host = f.Host();
	host.mpRebuildKeyboardMap = [&f](const ATUIKeyboardOptions& rebuilt) {
		++f.mRebuildCount;
		f.mLastRebuiltOptions = rebuilt;
	};
	ATSettingsExchangeInput(sim, f.mOptions, host, false, key);
	AT_PORTABLE_TEST_ASSERT(context, !f.mAutoCapture && f.mRawInput);
	AT_PORTABLE_TEST_ASSERT(context, sim.GetLightPenPort()->GetAdjust(false) == vdint2(-17, 29) && sim.GetLightPenPort()->GetAdjust(true) == vdint2(42, -31));
	AT_PORTABLE_TEST_ASSERT(context, sim.GetLightPenPort()->GetNoiseMode() == ATLightPenNoiseMode::High);
	AT_PORTABLE_TEST_ASSERT(context, f.mSetKeyMapCount == 1 && f.mCustomKeyMap == std::vector<uint32>(std::begin(mapValues), std::end(mapValues)));
	AT_PORTABLE_TEST_ASSERT(context, f.mOptions.mbRawKeys && f.mOptions.mbFullRawKeys && !f.mOptions.mbEnableFunctionKeys && f.mOptions.mbAllowShiftOnColdReset);
	AT_PORTABLE_TEST_ASSERT(context, f.mOptions.mbAllowInputMapOverlap && f.mOptions.mbAllowInputMapModifierOverlap);
	AT_PORTABLE_TEST_ASSERT(context, f.mOptions.mArrowKeyMode == ATUIKeyboardOptions::kAKM_AutoCtrl && f.mOptions.mLayoutMode == ATUIKeyboardOptions::kLM_Custom);
	AT_PORTABLE_TEST_ASSERT(context, f.mRebuildCount == 1 && f.mLastRebuiltOptions.mLayoutMode == ATUIKeyboardOptions::kLM_Custom && f.mLastRebuiltOptions.mbFullRawKeys);
	const auto transforms = sim.GetJoystickManager()->GetTransforms();
	AT_PORTABLE_TEST_ASSERT(context, transforms.mStickAnalogDeadZone == 777 && transforms.mStickDigitalDeadZone == 888 && transforms.mStickAnalogPower == 1.5f);
	AT_PORTABLE_TEST_ASSERT(context, transforms.mTriggerAnalogDeadZone == 999 && transforms.mTriggerDigitalDeadZone == 1111 && transforms.mTriggerAnalogPower == 0.75f);
	AT_PORTABLE_TEST_ASSERT(context, sim.GetPokey().IsImmediatePotUpdateEnabled() && sim.GetLightPenPort()->GetImmediateUpdateEnabled() && !sim.GetPotNoiseEnabled());
	return true;
}

bool ATTestAltirraSettingsInputInvalidKeyboardMapIsIgnored(ATPortableTestContext& context) {
	InputFixture f;
	VDRegistryKey key("SettingsInputInvalidMaps", false, true);
	const uint8 badSize[] = { 1, 2, 3, 4, 5 };
	key.setBinary("Keyboard: Custom Layout", reinterpret_cast<const char *>(badSize), sizeof badSize);
	auto host = f.Host();
	ATSettingsExchangeInput(*f.mMachine->sim, f.mOptions, host, false, key);
	AT_PORTABLE_TEST_ASSERT(context, f.mSetKeyMapCount == 0 && f.mCustomKeyMap == std::vector<uint32>({11, 22, 33}));
	AT_PORTABLE_TEST_ASSERT(context, f.mRebuildCount == 1);
	std::vector<uint8> tooLarge(0x10000, 0x5A);
	key.setBinary("Keyboard: Custom Layout", reinterpret_cast<const char *>(tooLarge.data()), static_cast<int>(tooLarge.size()));
	ATSettingsExchangeInput(*f.mMachine->sim, f.mOptions, host, false, key);
	AT_PORTABLE_TEST_ASSERT(context, f.mSetKeyMapCount == 0 && f.mCustomKeyMap == std::vector<uint32>({11, 22, 33}));
	return true;
}

bool ATTestAltirraSettingsInputInvalidEnumsUseOriginalFallbacks(ATPortableTestContext& context) {
	InputFixture f;
	f.mOptions.mArrowKeyMode = ATUIKeyboardOptions::kAKM_InvertCtrl;
	f.mOptions.mLayoutMode = ATUIKeyboardOptions::kLM_Raw;
	auto *lightPen = f.Sim().GetLightPenPort();
	lightPen->SetNoiseMode(ATLightPenNoiseMode::High);
	VDRegistryKey key("SettingsInputInvalidEnums", false, true);
	key.setInt("Keyboard: Arrow key mode", 200);
	key.setInt("Keyboard: Layout mode", -1);
	key.setString("Light Pen: Noise Mode", L"not-a-noise-mode");
	auto host = f.Host();
	ATSettingsExchangeInput(f.Sim(), f.mOptions, host, false, key);
	AT_PORTABLE_TEST_ASSERT(context, f.mOptions.mArrowKeyMode == ATUIKeyboardOptions::kAKM_InvertCtrl && f.mOptions.mLayoutMode == ATUIKeyboardOptions::kLM_Raw);
	AT_PORTABLE_TEST_ASSERT(context, lightPen->GetNoiseMode() == ATLightPenNoiseMode::None);
	return true;
}

bool ATTestAltirraSettingsInputNonfiniteTransformPowersUseManagerNormalization(ATPortableTestContext& context) {
	InputFixture f;
	ATJoystickTransforms transforms = f.Sim().GetJoystickManager()->GetTransforms();
	transforms.mStickAnalogPower = 1.25f;
	transforms.mTriggerAnalogPower = 0.75f;
	f.Sim().GetJoystickManager()->SetTransforms(transforms);
	VDRegistryKey key("SettingsInputTransformFinite", false, true);
	key.setInt("Input: Stick analog power", VDGetFloatAsInt(std::numeric_limits<float>::quiet_NaN()));
	key.setInt("Input: Trigger analog power", VDGetFloatAsInt(std::numeric_limits<float>::infinity()));
	key.setInt("Input: Stick analog dead zone", 100000);
	key.setInt("Input: Trigger digital dead zone", -5);
	auto host = f.Host();
	ATSettingsExchangeInput(f.Sim(), f.mOptions, host, false, key);
	transforms = f.Sim().GetJoystickManager()->GetTransforms();
	AT_PORTABLE_TEST_ASSERT(context, transforms.mStickAnalogPower == 1.0f && transforms.mTriggerAnalogPower == 1.0f);
	AT_PORTABLE_TEST_ASSERT(context, transforms.mStickAnalogDeadZone == 65536 && transforms.mTriggerDigitalDeadZone == 0);
	return true;
}

bool ATTestAltirraSettingsInputSelectionsUseHardwareDefault(ATPortableTestContext& context) {
	InputFixture f;
	VDRegistryKey key5200("SettingsInput5200Default", false, true);
	f.Sim().SetHardwareMode(kATHardwareMode_5200);
	f.Input().Set5200Mode(true);
	f.Input().ResetToDefaults();
	auto host = f.Host();
	ATSettingsExchangeInput(f.Sim(), f.mOptions, host, false, key5200);
	AT_PORTABLE_TEST_ASSERT(context, HasActiveControllerType(f.Input(), kATInputControllerType_5200Controller));
	AT_PORTABLE_TEST_ASSERT(context, !HasActiveControllerType(f.Input(), kATInputControllerType_Joystick));

	VDRegistryKey key800("SettingsInput800Default", false, true);
	f.Sim().SetHardwareMode(kATHardwareMode_800XL);
	f.Input().Set5200Mode(false);
	f.Input().ResetToDefaults();
	ATSettingsExchangeInput(f.Sim(), f.mOptions, host, false, key800);
	AT_PORTABLE_TEST_ASSERT(context, !HasActiveControllerType(f.Input(), kATInputControllerType_5200Controller));
	return true;
}

bool ATTestAltirraSettingsInputHostPreflightIsTransactional(ATPortableTestContext& context) {
	InputFixture f;
	VDRegistryKey key("SettingsInputMissingCallback", false, true);
	key.setBool("Mouse: Auto-capture", false);
	key.setInt("Light Gun: Adjust X 2", 999);
	auto host = f.Host();
	host.mpRebuildKeyboardMap = nullptr;
	const vdint2 before = f.Sim().GetLightPenPort()->GetAdjust(false);
	bool rejected = false;
	try { ATSettingsExchangeInput(f.Sim(), f.mOptions, host, false, key); }
	catch (const MyError&) { rejected = true; }
	AT_PORTABLE_TEST_ASSERT(context, rejected && f.mAutoCapture && f.Sim().GetLightPenPort()->GetAdjust(false) == before);
	for (bool missingMouseGetter : {true, false}) {
		host = f.Host();
		if (missingMouseGetter) host.mpGetMouseAutoCapture = nullptr;
		else host.mpGetRawInputEnabled = nullptr;
		rejected = false;
		try { ATSettingsExchangeInput(f.Sim(), f.mOptions, host, false, key); }
		catch (const MyError&) { rejected = true; }
		AT_PORTABLE_TEST_ASSERT(context, rejected && f.mAutoCapture && !f.mRawInput
			&& !f.mRebuildCount && f.Sim().GetLightPenPort()->GetAdjust(false) == before);
	}
	host = f.Host();
	host.mpGetCustomKeyMap = nullptr;
	rejected = false;
	try { ATSettingsExchangeInput(f.Sim(), f.mOptions, host, true, key); }
	catch (const MyError&) { rejected = true; }
	AT_PORTABLE_TEST_ASSERT(context, rejected && !key.getBool("Mouse: Auto-capture", true)
		&& key.getInt("Light Gun: Adjust X 2") == 999);
	return true;
}
