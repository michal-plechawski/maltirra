// Portable joystick manager contract tests with a deterministic host source.
#include <array>
#include <algorithm>
#include <initializer_list>
#include <memory>
#include <utility>
#include <vector>
#include <at/attest/portabletest.h>
#include <joysticksource.h>
#include <joysticktransform.h>
#include <inputmap.h>
#include "portmanagerportablefixture.h"
#include "simulatorportablefixture.h"

namespace {
	class FakeJoystickSource final : public IATJoystickSource {
	public:
		bool Init() override { ++mInitCount; return mbInitResult; }
		void Shutdown() override { ++mShutdownCount; }
		void RescanForDevices() override { ++mRescanCount; }
		bool Poll(std::vector<ATJoystickDeviceState>& devices) override {
			++mPollCount;
			if (!mbPollResult) return false;
			devices = mDevices;
			return true;
		}
		std::vector<ATJoystickDeviceState> mDevices;
		bool mbInitResult = true;
		bool mbPollResult = true;
		uint32 mInitCount = 0;
		uint32 mShutdownCount = 0;
		uint32 mRescanCount = 0;
		uint32 mPollCount = 0;
	};

	ATInputUnitIdentifier MakeId(uint8 value) {
		ATInputUnitIdentifier id {};
		id.SetZero();
		id.buf[0] = (char)value;
		id.buf[1] = (char)(value ^ 0xA5);
		id.buf[15] = (char)(value ^ 0x5A);
		return id;
	}

	ATJoystickDeviceState MakeDevice(uint8 id, const wchar_t *name=nullptr) {
		ATJoystickDeviceState state;
		state.mId = MakeId(id);
		state.mName = name ? name : L"Portable joystick";
		return state;
	}

	class JoystickFixture {
	public:
		ATSimulatorTest::Machine mMachine;
		FakeJoystickSource *mpSource = nullptr;
		IATJoystickManager *mpManager = nullptr;

		bool Start(std::vector<ATJoystickDeviceState> devices={}) {
			auto source = std::make_unique<FakeJoystickSource>();
			source->mDevices = std::move(devices);
			mpSource = source.get();
			mpManager = ATCreateJoystickManagerWithSource(std::move(source));
			if (!mpManager->Init(nullptr, mMachine.sim->GetInputManager())) {
				delete mpManager;
				mpManager = nullptr;
				return false;
			}
			mMachine.sim->SetJoystickManager(mpManager);
			mMachine.sim->GetPIA().WriteByte(2, 4);
			return true;
		}

		ATInputManager& Input() { return *mMachine.sim->GetInputManager(); }
		ATPIAEmulator& PIA() { return mMachine.sim->GetPIA(); }
		ATGTIAEmulator& GTIA() { return mMachine.sim->GetGTIA(); }
	};

	vdrefptr<ATInputMap> AddMap(ATInputManager& input, int unit, ATInputControllerType type,
		uint32 port, std::initializer_list<std::pair<uint32,uint32>> mappings, bool specific=true) {
		vdrefptr<ATInputMap> map(new ATInputMap);
		const uint32 controller = map->AddController(type, port);
		for(const auto& [code, trigger] : mappings)
			map->AddMapping(code, controller, trigger);
		if (specific)
			map->SetSpecificInputUnit(unit);
		input.AddInputMap(map);
		input.ActivateInputMap(map, true);
		return map;
	}

	int UnitIndex(ATInputManager& input, uint8 id) {
		return input.GetInputUnitIndexById(MakeId(id));
	}

	const ATJoystickState *CaptureStates(IATJoystickManager& manager, uint32& count) {
		return manager.PollForCapture(count);
	}
}

bool ATTestAltirraJoystickManagerInitAndStableSlots(ATPortableTestContext& context) {
	JoystickFixture f;
	std::vector<ATJoystickDeviceState> devices;
	for(uint8 i=1; i<=33; ++i)
		devices.push_back(MakeDevice(i));
	AT_PORTABLE_TEST_ASSERT(context, f.Start(std::move(devices)));
	AT_PORTABLE_TEST_ASSERT(context, f.mpSource->mInitCount == 1 && f.mpSource->mPollCount > 0);
	AT_PORTABLE_TEST_ASSERT(context, f.Input().GetInputUnitCount() == 32);
	for(uint8 i=1; i<=32; ++i)
		AT_PORTABLE_TEST_ASSERT(context, UnitIndex(f.Input(), i) >= 0);
	AT_PORTABLE_TEST_ASSERT(context, UnitIndex(f.Input(), 33) < 0);

	const int firstSlot = UnitIndex(f.Input(), 1);
	const int lastSlot = UnitIndex(f.Input(), 32);
	std::reverse(f.mpSource->mDevices.begin(), f.mpSource->mDevices.end());
	f.mpManager->RescanForDevices();
	AT_PORTABLE_TEST_ASSERT(context, f.mpSource->mRescanCount == 1);
	AT_PORTABLE_TEST_ASSERT(context, UnitIndex(f.Input(), 1) == firstSlot && UnitIndex(f.Input(), 32) == lastSlot);

	f.mpSource->mDevices.erase(std::remove_if(f.mpSource->mDevices.begin(), f.mpSource->mDevices.end(),
		[](const auto& device) { return device.mId == MakeId(1); }), f.mpSource->mDevices.end());
	f.mpManager->RescanForDevices();
	AT_PORTABLE_TEST_ASSERT(context, UnitIndex(f.Input(), 1) < 0);
	AT_PORTABLE_TEST_ASSERT(context, UnitIndex(f.Input(), 33) >= 0 && f.Input().GetInputUnitCount() == 32);
	return true;
}

bool ATTestAltirraJoystickManagerRouteAndUnplug(ATPortableTestContext& context) {
	JoystickFixture f;
	AT_PORTABLE_TEST_ASSERT(context, f.Start({MakeDevice(1, L"Primary"), MakeDevice(2, L"Secondary")}));
	const int first = UnitIndex(f.Input(), 1);
	const int second = UnitIndex(f.Input(), 2);
	AT_PORTABLE_TEST_ASSERT(context, first >= 0 && second >= 0 && first != second);

	AddMap(f.Input(), first, kATInputControllerType_Joystick, 0, {
		{kATInputCode_JoyButton0, kATInputTrigger_Button0},
		{kATInputCode_JoyStick1Right, kATInputTrigger_Right},
		{kATInputCode_JoyPOVRight, kATInputTrigger_Up}
	});
	AddMap(f.Input(), second, kATInputControllerType_Joystick, 0, {
		{kATInputCode_JoyButton0, kATInputTrigger_Button0}
	});

	f.mpSource->mDevices[0].mButtons = 1;
	f.mpSource->mDevices[0].mAxes[0] = 65536;
	f.mpSource->mDevices[0].mPOVButtons = 1U << 13;
	f.mpSource->mDevices[1].mButtons = 1;
	AT_PORTABLE_TEST_ASSERT(context, f.mpManager->Poll() == IATJoystickManager::kPollResult_OK);
	AT_PORTABLE_TEST_ASSERT(context, f.GTIA().ReadByte(0x10) == 0);
	AT_PORTABLE_TEST_ASSERT(context, (f.PIA().ReadByte(0) & 0x09) == 0);

	f.mpSource->mDevices.erase(f.mpSource->mDevices.begin());
	f.mpManager->RescanForDevices();
	AT_PORTABLE_TEST_ASSERT(context, UnitIndex(f.Input(), 1) < 0 && UnitIndex(f.Input(), 2) >= 0);
	AT_PORTABLE_TEST_ASSERT(context, f.GTIA().ReadByte(0x10) == 0);
	AT_PORTABLE_TEST_ASSERT(context, (f.PIA().ReadByte(0) & 0x09) == 0x09);

	f.mpSource->mDevices.clear();
	f.mpManager->RescanForDevices();
	AT_PORTABLE_TEST_ASSERT(context, f.GTIA().ReadByte(0x10) != 0);
	return true;
}

bool ATTestAltirraJoystickManagerAnalogSurvivesUnplug(ATPortableTestContext& context) {
	PortManagerPortableFixture hardware;
	ATInputManager input;
	input.Init(&hardware.mVideo.mScheduler, &hardware.mVideo.mScheduler, hardware.mPOKEY, hardware.mPorts, &hardware.mLightPen);
	hardware.mPIA.WriteByte(2, 4);
	auto source = std::make_unique<FakeJoystickSource>();
	FakeJoystickSource *const sourceState = source.get();
	source->mDevices = {MakeDevice(1, L"First"), MakeDevice(2, L"Second")};
	std::unique_ptr<IATJoystickManager> manager(ATCreateJoystickManagerWithSource(std::move(source)));
	AT_PORTABLE_TEST_ASSERT(context, manager->Init(nullptr, &input));
	AddMap(input, -1, kATInputControllerType_Paddle, 0,
		{{kATInputCode_JoyHoriz1, kATInputTrigger_Axis0}}, false);
	AT_PORTABLE_TEST_ASSERT(context, manager->Poll() == IATJoystickManager::kPollResult_OK);
	const uint8 neutralPot = hardware.Pot(0);
	AT_PORTABLE_TEST_ASSERT(context, neutralPot == 114);

	sourceState->mDevices[0].mAxes[0] = -65536;
	sourceState->mDevices[1].mAxes[0] = 65536;
	AT_PORTABLE_TEST_ASSERT(context, manager->Poll() == IATJoystickManager::kPollResult_OK);
	const uint8 initialPot = hardware.Pot(0);
	AT_PORTABLE_TEST_ASSERT(context, initialPot == 1 && initialPot != neutralPot);

	// Unregistering the first device resets the generic mapping. The raw
	// capture read must remain observational; the following normal Poll must
	// resend the still-connected second device's unchanged axis value.
	sourceState->mDevices.erase(sourceState->mDevices.begin());
	manager->RescanForDevices();
	uint32 count = 0;
	const ATJoystickState *states = CaptureStates(*manager, count);
	AT_PORTABLE_TEST_ASSERT(context, states && count == 1 && states[0].mAxisVals[0] == 65536);
	AT_PORTABLE_TEST_ASSERT(context, manager->Poll() == IATJoystickManager::kPollResult_OK);
	const uint8 resentPot = hardware.Pot(0);
	AT_PORTABLE_TEST_ASSERT(context, resentPot == initialPot);
	manager->Shutdown();
	input.Shutdown();
	return true;
}

bool ATTestAltirraJoystickManagerPreservesOtherInputs(ATPortableTestContext& context) {
	JoystickFixture f;
	AT_PORTABLE_TEST_ASSERT(context, f.Start({MakeDevice(1)}));
	const int unit = UnitIndex(f.Input(), 1);
	AT_PORTABLE_TEST_ASSERT(context, unit >= 0);
	AddMap(f.Input(), unit, kATInputControllerType_Joystick, 0,
		{{kATInputCode_JoyButton0, kATInputTrigger_Button0}});
	AddMap(f.Input(), 0, kATInputControllerType_Joystick, 0,
		{{kATInputCode_MouseLMB, kATInputTrigger_Button0}}, false);
	f.mpSource->mDevices[0].mButtons = 1;
	AT_PORTABLE_TEST_ASSERT(context, f.mpManager->Poll() == IATJoystickManager::kPollResult_OK);
	f.Input().OnButtonDown(0, kATInputCode_MouseLMB);
	AT_PORTABLE_TEST_ASSERT(context, f.GTIA().ReadByte(0x10) == 0);
	f.mpSource->mDevices.clear();
	f.mpManager->RescanForDevices();
	AT_PORTABLE_TEST_ASSERT(context, f.GTIA().ReadByte(0x10) == 0);
	f.Input().OnButtonUp(0, kATInputCode_MouseLMB);
	AT_PORTABLE_TEST_ASSERT(context, f.GTIA().ReadByte(0x10) != 0);
	return true;
}

bool ATTestAltirraJoystickManagerTransformsAndActivity(ATPortableTestContext& context) {
	JoystickFixture f;
	AT_PORTABLE_TEST_ASSERT(context, f.Start({MakeDevice(1), MakeDevice(2)}));
	ATJoystickTransforms transforms = f.mpManager->GetTransforms();
	const ATJoystickTransforms defaults = ATJoystickGetDefaultTransforms();
	AT_PORTABLE_TEST_ASSERT(context, transforms.mStickAnalogDeadZone == defaults.mStickAnalogDeadZone
		&& transforms.mStickDigitalDeadZone == defaults.mStickDigitalDeadZone
		&& transforms.mStickAnalogPower == defaults.mStickAnalogPower
		&& transforms.mTriggerAnalogDeadZone == defaults.mTriggerAnalogDeadZone
		&& transforms.mTriggerDigitalDeadZone == defaults.mTriggerDigitalDeadZone
		&& transforms.mTriggerAnalogPower == defaults.mTriggerAnalogPower);
	AT_PORTABLE_TEST_ASSERT(context, f.mpManager->Poll() == IATJoystickManager::kPollResult_OK); // first neutral axis delivery
	f.mpSource->mDevices[0].mAxes[0] = 16000;
	uint32 count = 0;
	const ATJoystickState *states = CaptureStates(*f.mpManager, count);
	AT_PORTABLE_TEST_ASSERT(context, states && count == 2);
	const int slot = UnitIndex(f.Input(), 1);
	const ATJoystickState *first = nullptr;
	for(uint32 i=0; i<count; ++i) if ((int)states[i].mUnit == slot) first = &states[i];
	AT_PORTABLE_TEST_ASSERT(context, first && first->mDeadifiedAxisVals[0] != 0);
	const sint32 initialDeadified = first->mDeadifiedAxisVals[0];

	transforms.mStickAnalogDeadZone = 0;
	f.mpManager->SetTransforms(transforms);
	states = CaptureStates(*f.mpManager, count);
	first = nullptr;
	for(uint32 i=0; i<count; ++i) if ((int)states[i].mUnit == slot) first = &states[i];
	AT_PORTABLE_TEST_ASSERT(context, first && first->mAxisVals[0] == 16000);
	AT_PORTABLE_TEST_ASSERT(context, first->mDeadifiedAxisVals[0] != initialDeadified);

	uint32 activityCount = 0;
	f.mpManager->SetOnActivity([&] { ++activityCount; });
	AT_PORTABLE_TEST_ASSERT(context, f.mpManager->Poll() == IATJoystickManager::kPollResult_OK); // transform change forces axis delivery
	AT_PORTABLE_TEST_ASSERT(context, activityCount == 0);
	f.mpSource->mDevices[0].mButtons = 1;
	f.mpSource->mDevices[1].mButtons = 1;
	AT_PORTABLE_TEST_ASSERT(context, f.mpManager->Poll() == IATJoystickManager::kPollResult_OK);
	AT_PORTABLE_TEST_ASSERT(context, activityCount == 1);
	AT_PORTABLE_TEST_ASSERT(context, f.mpManager->Poll() == IATJoystickManager::kPollResult_NoActivity);
	AT_PORTABLE_TEST_ASSERT(context, activityCount == 1);
	return true;
}

bool ATTestAltirraJoystickManagerCaptureAndTransientPoll(ATPortableTestContext& context) {
	JoystickFixture f;
	AT_PORTABLE_TEST_ASSERT(context, f.Start({MakeDevice(1)}));
	const int unit = UnitIndex(f.Input(), 1);
	AT_PORTABLE_TEST_ASSERT(context, unit >= 0);
	AddMap(f.Input(), unit, kATInputControllerType_Joystick, 0,
		{{kATInputCode_JoyButton0, kATInputTrigger_Button0}});

	uint32 count = 0;
	const ATJoystickState *states = CaptureStates(*f.mpManager, count);
	AT_PORTABLE_TEST_ASSERT(context, states && count == 1 && states[0].mButtons == 0);
	f.mpSource->mDevices[0].mButtons = 1;
	states = CaptureStates(*f.mpManager, count);
	AT_PORTABLE_TEST_ASSERT(context, states && count == 1 && states[0].mButtons == 1);
	AT_PORTABLE_TEST_ASSERT(context, f.GTIA().ReadByte(0x10) != 0);
	int captureUnit = -1;
	uint32 code = 0, code2 = 99;
	AT_PORTABLE_TEST_ASSERT(context, f.mpManager->PollForCapture(captureUnit, code, code2));
	AT_PORTABLE_TEST_ASSERT(context, captureUnit == unit && code == kATInputCode_JoyButton0 && code2 == 0);
	AT_PORTABLE_TEST_ASSERT(context, f.mpManager->Poll() == IATJoystickManager::kPollResult_OK);
	AT_PORTABLE_TEST_ASSERT(context, f.GTIA().ReadByte(0x10) == 0);

	f.mpManager->SetCaptureMode(true);
	AT_PORTABLE_TEST_ASSERT(context, f.GTIA().ReadByte(0x10) != 0);
	AT_PORTABLE_TEST_ASSERT(context, f.mpManager->Poll() == IATJoystickManager::kPollResult_NoControllers);
	f.mpSource->mDevices[0].mButtons = 0;
	AT_PORTABLE_TEST_ASSERT(context, !f.mpManager->PollForCapture(captureUnit, code, code2));
	AT_PORTABLE_TEST_ASSERT(context, f.GTIA().ReadByte(0x10) != 0);
	f.mpSource->mDevices[0].mButtons = 1;
	AT_PORTABLE_TEST_ASSERT(context, f.mpManager->PollForCapture(captureUnit, code, code2));
	AT_PORTABLE_TEST_ASSERT(context, code == kATInputCode_JoyButton0);
	AT_PORTABLE_TEST_ASSERT(context, f.GTIA().ReadByte(0x10) != 0);
	f.mpManager->SetCaptureMode(false);
	AT_PORTABLE_TEST_ASSERT(context, f.mpManager->Poll() == IATJoystickManager::kPollResult_OK);
	AT_PORTABLE_TEST_ASSERT(context, f.GTIA().ReadByte(0x10) == 0);

	f.mpSource->mbPollResult = false;
	f.mpSource->mDevices.clear();
	AT_PORTABLE_TEST_ASSERT(context, f.mpManager->Poll() == IATJoystickManager::kPollResult_NoActivity);
	AT_PORTABLE_TEST_ASSERT(context, f.GTIA().ReadByte(0x10) == 0 && UnitIndex(f.Input(), 1) == unit);
	f.mpSource->mbPollResult = true;
	f.mpManager->RescanForDevices();
	AT_PORTABLE_TEST_ASSERT(context, UnitIndex(f.Input(), 1) < 0 && f.GTIA().ReadByte(0x10) != 0);
	return true;
}

bool ATTestAltirraJoystickManagerCaptureAxisAndPOV(ATPortableTestContext& context) {
	JoystickFixture f;
	AT_PORTABLE_TEST_ASSERT(context, f.Start({MakeDevice(1)}));
	const int unit = UnitIndex(f.Input(), 1);
	AT_PORTABLE_TEST_ASSERT(context, unit >= 0);
	int captureUnit = -1;
	uint32 code = 0, code2 = 99;

	uint32 count = 0;
	CaptureStates(*f.mpManager, count); // Prime the edge history at neutral.
	f.mpSource->mDevices[0].mAxes[0] = 65536;
	AT_PORTABLE_TEST_ASSERT(context, f.mpManager->PollForCapture(captureUnit, code, code2));
	AT_PORTABLE_TEST_ASSERT(context, captureUnit == unit && code == kATInputCode_JoyStick1Right && code2 == kATInputCode_JoyHoriz1);

	f.mpSource->mDevices[0].mAxes[0] = 0;
	CaptureStates(*f.mpManager, count);
	f.mpSource->mDevices[0].mPOVButtons = 1U << 13;
	AT_PORTABLE_TEST_ASSERT(context, f.mpManager->PollForCapture(captureUnit, code, code2));
	AT_PORTABLE_TEST_ASSERT(context, captureUnit == unit && code == kATInputCode_JoyPOVRight && code2 == 0);

	const ATJoystickState *states = CaptureStates(*f.mpManager, count);
	AT_PORTABLE_TEST_ASSERT(context, states && count == 1 && (states[0].mAxisButtons & (1U << 13)) != 0);
	return true;
}

bool ATTestAltirraJoystickManagerLifecycle(ATPortableTestContext& context) {
	{
		auto source = std::make_unique<FakeJoystickSource>();
		source->mbInitResult = false;
		FakeJoystickSource *raw = source.get();
		std::unique_ptr<IATJoystickManager> manager(ATCreateJoystickManagerWithSource(std::move(source)));
		ATSimulatorTest::Machine machine;
		AT_PORTABLE_TEST_ASSERT(context, !manager->Init(nullptr, machine.sim->GetInputManager()));
		manager->Shutdown();
		manager->Shutdown();
		AT_PORTABLE_TEST_ASSERT(context, raw->mInitCount == 1 && raw->mShutdownCount == 1);
	}
	{
		JoystickFixture f;
		AT_PORTABLE_TEST_ASSERT(context, f.Start({MakeDevice(1)}));
		f.mpManager->Shutdown();
		f.mpManager->Shutdown();
		AT_PORTABLE_TEST_ASSERT(context, f.mpSource->mShutdownCount == 1);
		AT_PORTABLE_TEST_ASSERT(context, f.mpManager->Init(nullptr, &f.Input()));
		AT_PORTABLE_TEST_ASSERT(context, f.mpSource->mInitCount == 2 && UnitIndex(f.Input(), 1) >= 0);
		f.mpManager->Shutdown();
		AT_PORTABLE_TEST_ASSERT(context, f.mpSource->mShutdownCount == 2);
	}
	return true;
}
