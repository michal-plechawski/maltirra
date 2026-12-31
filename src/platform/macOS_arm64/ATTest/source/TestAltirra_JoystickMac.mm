// Native application integration for the macOS joystick source and shared manager.
#include <application_macos.h>
#include <Carbon/Carbon.h>
#include <vd2/system/strutil.h>
#include <cstdio>
#include <joystick_macos.h>
#include <at/attest/portabletest.h>
#include <vd2/system/error.h>
#include <algorithm>
#include <cstring>
#include <memory>
#include <set>
#include <vector>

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
	uint32 mInitCount = 0, mShutdownCount = 0, mRescanCount = 0, mPollCount = 0;
};

ATInputUnitIdentifier MakeId(uint8 value) {
	ATInputUnitIdentifier id {};
	id.SetZero();
	id.buf[0] = (char)value;
	id.buf[7] = (char)(value ^ 0xC3);
	id.buf[15] = (char)(value ^ 0x69);
	return id;
}

ATJoystickDeviceState MakeDevice(uint8 id) {
	ATJoystickDeviceState result;
	result.mId = MakeId(id);
	result.mName = L"Portable Gamepad";
	result.mbStandardGamepad = true;
	return result;
}

struct Fixture {
	vdrefptr<ATMacApplication> app = ATCreateMacApplication();
	FakeJoystickSource *source = nullptr;
	~Fixture() { if (app) app->Destroy(); }
	void Create(std::vector<ATJoystickDeviceState> devices) {
		auto owned = std::make_shared<std::unique_ptr<FakeJoystickSource>>(std::make_unique<FakeJoystickSource>());
		(*owned)->mDevices = std::move(devices);
		source = owned->get();
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible = false;
		options.runTimer = false;
		options.persistPreferences = false;
		options.muted = true;
		options.allowFilePanels = false;
		options.createJoystickSource = [owned]() mutable { return std::move(*owned); };
		app->Create(options);
	}
};

bool Contains(const std::vector<std::wstring>& values, const wchar_t *expected) {
	return std::find(values.begin(), values.end(), std::wstring(expected)) != values.end();
}

bool TriggerDown(ATMacApplication& app) {
	return (app.GetSimulator().GetGTIA().ReadByte(0x10) & 1) == 0;
}

bool TriggerDownAt(ATMacApplication& app, unsigned port) {
	return (app.GetSimulator().GetGTIA().ReadByte(0x10 + port) & 1) == 0;
}

bool RightDown(ATMacApplication& app) {
	return (app.GetSimulator().GetPIA().ReadByte(0) & 0x08) == 0;
}

uint8 ConsolePressed(ATMacApplication& app) {
	return (uint8)(~app.GetSimulator().GetGTIA().ReadConsoleSwitchInputs()) & 7;
}
}

bool ATTestAltirraJoystickMacPresetsAndButtonRoute(ATPortableTestContext& context) {
	Fixture f;
	f.Create({MakeDevice(1)});
	const auto presets = f.app->GetJoystickInputPresets();
	AT_PORTABLE_TEST_ASSERT(context, Contains(presets, L"Gamepad -> Joystick (port 1)"));
	AT_PORTABLE_TEST_ASSERT(context, Contains(presets, L"Gamepad 1 -> Joystick (port 1)"));
	AT_PORTABLE_TEST_ASSERT(context, Contains(presets, L"Gamepad 2 -> Joystick (port 2)"));
	AT_PORTABLE_TEST_ASSERT(context, Contains(presets, L"Xbox 360 Controller -> Joystick (port 1)"));
	AT_PORTABLE_TEST_ASSERT(context, f.app->GetJoystickInputPreset().empty());

	f.app->Pause(true);
	f.source->mDevices[0].mButtons = 1;
	f.app->Advance(1.0 / 60.0);
	AT_PORTABLE_TEST_ASSERT(context, !TriggerDown(*f.app)); // no implicit controller map
	f.source->mDevices[0].mButtons = 0;
	f.app->Advance(1.0 / 60.0);
	f.app->SetJoystickInputPreset(L"Gamepad 1 -> Joystick (port 1)");
	AT_PORTABLE_TEST_ASSERT(context, f.app->GetJoystickInputPreset() == L"Gamepad 1 -> Joystick (port 1)");
	f.source->mDevices[0].mButtons = 1;
	f.app->Advance(1.0 / 60.0);
	AT_PORTABLE_TEST_ASSERT(context, TriggerDown(*f.app));
	bool rejected = false;
	try { f.app->SetJoystickInputPreset(L"Gamepad -> Does Not Exist"); }
	catch(const MyError&) { rejected = true; }
	AT_PORTABLE_TEST_ASSERT(context, rejected && f.app->GetJoystickInputPreset() == L"Gamepad 1 -> Joystick (port 1)");
	f.app->SetJoystickInputPreset(nullptr);
	AT_PORTABLE_TEST_ASSERT(context, f.app->GetJoystickInputPreset().empty());
	f.app->Advance(1.0 / 60.0);
	AT_PORTABLE_TEST_ASSERT(context, !TriggerDown(*f.app));
	return true;
}

bool ATTestAltirraJoystickMacPausedPollAndRescan(ATPortableTestContext& context) {
	Fixture f;
	f.Create({MakeDevice(1)});
	f.app->SetJoystickInputPreset(L"Gamepad 1 -> Joystick (port 1)");
	f.app->Pause(true);
	auto& sim = f.app->GetSimulator();
	sim.GetPIA().WriteByte(2, 4); // select PIA PORTA data for the real downstream port read
	const uint64 tick = sim.GetScheduler()->GetTick64();
	f.source->mDevices[0].mButtons = 1;
	f.source->mDevices[0].mAxes[0] = 65536;
	f.source->mDevices[0].mPOVButtons = 1U << 13;
	f.app->Advance(1.0 / 30.0);
	AT_PORTABLE_TEST_ASSERT(context, sim.IsPaused() && sim.GetScheduler()->GetTick64() == tick);
	AT_PORTABLE_TEST_ASSERT(context, TriggerDown(*f.app) && RightDown(*f.app));
	AT_PORTABLE_TEST_ASSERT(context, (sim.GetPIA().ReadByte(0) & 0x08) == 0);

	f.source->mDevices.clear();
	f.app->RescanJoysticks();
	AT_PORTABLE_TEST_ASSERT(context, !TriggerDown(*f.app) && (sim.GetPIA().ReadByte(0) & 0x08) != 0);
	AT_PORTABLE_TEST_ASSERT(context, sim.IsPaused() && sim.GetScheduler()->GetTick64() == tick);
	return true;
}

bool ATTestAltirraJoystickMacMultiplePorts(ATPortableTestContext& context) {
	Fixture f;
	f.Create({MakeDevice(1), MakeDevice(2)});
	constexpr const wchar_t *const port1 = L"Gamepad 1 -> Joystick (port 1)";
	constexpr const wchar_t *const port2 = L"Gamepad 2 -> Joystick (port 2)";
	f.app->Pause(true);
	f.app->SetJoystickInputPresetEnabled(port1, true);
	f.app->SetJoystickInputPresetEnabled(port2, true);
	const auto enabled = f.app->GetEnabledJoystickInputPresets();
	AT_PORTABLE_TEST_ASSERT(context, Contains(enabled, port1) && Contains(enabled, port2));
	AT_PORTABLE_TEST_ASSERT(context, f.app->IsJoystickInputPresetEnabled(port1) && f.app->IsJoystickInputPresetEnabled(port2));
	AT_PORTABLE_TEST_ASSERT(context, f.app->GetJoystickInputPreset().empty()); // two independent maps are enabled

	f.source->mDevices[0].mButtons = 1;
	f.app->Advance(1.0 / 60.0);
	AT_PORTABLE_TEST_ASSERT(context, TriggerDownAt(*f.app, 0) && !TriggerDownAt(*f.app, 1));
	f.source->mDevices[1].mButtons = 1;
	f.app->Advance(1.0 / 60.0);
	AT_PORTABLE_TEST_ASSERT(context, TriggerDownAt(*f.app, 0) && TriggerDownAt(*f.app, 1));

	bool rejected = false;
	try { f.app->SetJoystickInputPresetEnabled(L"No such joystick map", true); }
	catch(const MyError&) { rejected = true; }
	AT_PORTABLE_TEST_ASSERT(context, rejected && f.app->IsJoystickInputPresetEnabled(port1)
		&& f.app->IsJoystickInputPresetEnabled(port2) && TriggerDownAt(*f.app, 0) && TriggerDownAt(*f.app, 1));

	f.app->SetJoystickInputPresetEnabled(port1, false);
	AT_PORTABLE_TEST_ASSERT(context, !f.app->IsJoystickInputPresetEnabled(port1) && f.app->IsJoystickInputPresetEnabled(port2));
	AT_PORTABLE_TEST_ASSERT(context, !TriggerDownAt(*f.app, 0) && TriggerDownAt(*f.app, 1));
	f.app->SetJoystickInputPresetEnabled(port1, true);
	AT_PORTABLE_TEST_ASSERT(context, TriggerDownAt(*f.app, 0) && TriggerDownAt(*f.app, 1));

	f.app->SetMouseInputPreset(L"Mouse -> Light Pen (CX-70/CX-75)");
	AT_PORTABLE_TEST_ASSERT(context, f.app->GetMouseInputPreset() == L"Mouse -> Light Pen (CX-70/CX-75)");
	AT_PORTABLE_TEST_ASSERT(context, TriggerDownAt(*f.app, 0) && TriggerDownAt(*f.app, 1));

	f.app->SetJoystickInputPreset(nullptr);
	AT_PORTABLE_TEST_ASSERT(context, f.app->GetEnabledJoystickInputPresets().empty());
	AT_PORTABLE_TEST_ASSERT(context, !TriggerDownAt(*f.app, 0) && !TriggerDownAt(*f.app, 1));
	return true;
}

bool ATTestAltirraJoystickMacXboxConsoleControls(ATPortableTestContext& context) {
	Fixture f;
	f.Create({MakeDevice(1)});
	f.app->SetJoystickInputPreset(L"Xbox 360 Controller -> Joystick (port 1)");
	f.app->Pause(true);
	constexpr uint32 option = 1U << 2;
	constexpr uint32 select = 1U << 6;
	constexpr uint32 start = 1U << 7;
	constexpr uint32 turbo = 1U << 4;

	f.source->mDevices[0].mButtons = option;
	f.app->Advance(1.0 / 60.0);
	AT_PORTABLE_TEST_ASSERT(context, ConsolePressed(*f.app) == 4);
	f.source->mDevices[0].mButtons |= select;
	f.app->Advance(1.0 / 60.0);
	AT_PORTABLE_TEST_ASSERT(context, ConsolePressed(*f.app) == 6);
	f.source->mDevices[0].mButtons |= start;
	f.app->Advance(1.0 / 60.0);
	AT_PORTABLE_TEST_ASSERT(context, ConsolePressed(*f.app) == 7);

	ATNativeInputEvent key;
	key.mType = ATNativeInputType::KeyDown;
	key.mNativeKeyCode = kVK_F2;
	AT_PORTABLE_TEST_ASSERT(context, f.app->HandleInput(key) && ConsolePressed(*f.app) == 7);
	f.source->mDevices[0].mButtons &= ~start;
	f.app->Advance(1.0 / 60.0);
	AT_PORTABLE_TEST_ASSERT(context, ConsolePressed(*f.app) == 7); // F2 keeps Start asserted after gamepad release.
	key.mType = ATNativeInputType::KeyUp;
	AT_PORTABLE_TEST_ASSERT(context, f.app->HandleInput(key) && ConsolePressed(*f.app) == 6);

	f.source->mDevices[0].mButtons |= start;
	f.app->Advance(1.0 / 60.0);
	AT_PORTABLE_TEST_ASSERT(context, ConsolePressed(*f.app) == 7);
	f.app->SetJoystickInputPreset(nullptr);
	AT_PORTABLE_TEST_ASSERT(context, ConsolePressed(*f.app) == 0);

	f.app->SetJoystickInputPreset(L"Xbox 360 Controller -> Joystick (port 1)");
	AT_PORTABLE_TEST_ASSERT(context, ConsolePressed(*f.app) == 7);
	f.source->mDevices.clear();
	f.app->RescanJoysticks();
	AT_PORTABLE_TEST_ASSERT(context, ConsolePressed(*f.app) == 0); // unplug releases all console contributions.

	f.source->mDevices.push_back(MakeDevice(1));
	f.source->mDevices[0].mButtons = turbo;
	f.app->RescanJoysticks();
	f.app->Pause(false);
	f.app->Advance(0.02);
	AT_PORTABLE_TEST_ASSERT(context, f.app->GetSimulator().IsTurboModeEnabled());
	f.source->mDevices[0].mButtons = 0;
	f.app->Advance(0.02);
	AT_PORTABLE_TEST_ASSERT(context, !f.app->GetSimulator().IsTurboModeEnabled());
	const uint64 releasedTick = f.app->GetSimulator().GetScheduler()->GetTick64();
	f.app->Advance(0);
	AT_PORTABLE_TEST_ASSERT(context, f.app->GetSimulator().GetScheduler()->GetTick64() == releasedTick);
	// Releasing the controller must retain independent menu and command sources.
	f.source->mDevices[0].mButtons = turbo;
	f.app->Advance(0);
	f.app->SetTurboEnabled(true);
	f.source->mDevices[0].mButtons = 0;
	f.app->Advance(0);
	AT_PORTABLE_TEST_ASSERT(context, f.app->IsTurboEnabled() && f.app->GetSimulator().IsTurboModeEnabled());
	f.app->SetTurboEnabled(false);
	AT_PORTABLE_TEST_ASSERT(context, !f.app->GetSimulator().IsTurboModeEnabled());
	f.source->mDevices[0].mButtons = turbo;
	f.app->Advance(0);
	f.app->SetTurboPulse(true);
	f.source->mDevices[0].mButtons = 0;
	f.app->Advance(0);
	AT_PORTABLE_TEST_ASSERT(context, !f.app->IsTurboEnabled() && f.app->GetSimulator().IsTurboModeEnabled());
	f.app->SetTurboPulse(false);
	AT_PORTABLE_TEST_ASSERT(context, !f.app->GetSimulator().IsTurboModeEnabled());
	return true;
}

bool ATTestAltirraJoystickMacApplicationIsolation(ATPortableTestContext& context) {
	Fixture first, second;
	first.Create({MakeDevice(1)});
	second.Create({MakeDevice(2)});
	first.app->SetJoystickInputPreset(L"Gamepad 1 -> Joystick (port 1)");
	second.app->SetJoystickInputPreset(L"Gamepad 1 -> Joystick (port 1)");
	first.app->Pause(true);
	second.app->Pause(true);
	first.source->mDevices[0].mButtons = 1;
	first.app->Advance(1.0 / 60.0);
	AT_PORTABLE_TEST_ASSERT(context, TriggerDown(*first.app) && !TriggerDown(*second.app));
	second.source->mDevices[0].mButtons = 1;
	second.app->Advance(1.0 / 60.0);
	AT_PORTABLE_TEST_ASSERT(context, TriggerDown(*first.app) && TriggerDown(*second.app));

	first.app->Destroy();
	AT_PORTABLE_TEST_ASSERT(context, TriggerDown(*second.app));
	first.Create({MakeDevice(3)});
	AT_PORTABLE_TEST_ASSERT(context, first.app->GetJoystickInputPreset().empty() && !TriggerDown(*first.app));
	first.app->SetJoystickInputPreset(L"Gamepad 1 -> Joystick (port 1)");
	first.app->Pause(true);
	first.source->mDevices[0].mButtons = 1;
	first.app->Advance(1.0 / 60.0);
	AT_PORTABLE_TEST_ASSERT(context, TriggerDown(*first.app) && TriggerDown(*second.app));
	return true;
}

bool ATTestAltirraJoystickMacNativeSourceLifecycle(ATPortableTestContext& context) {
	auto first = ATCreateMacJoystickSource();
	auto second = ATCreateMacJoystickSource();
	AT_PORTABLE_TEST_ASSERT(context, first && second && first->Init() && second->Init());
	const VDStringA hostStatus=VDTextWToU8(ATGetMacJoystickSourceStatus(*first));
	std::printf("Native controller source: %s\n",hostStatus.c_str());
	std::vector<ATJoystickDeviceState> firstDevices, secondDevices;
	AT_PORTABLE_TEST_ASSERT(context, first->Poll(firstDevices) && second->Poll(secondDevices));
	const auto checkSnapshot = [](const std::vector<ATJoystickDeviceState>& devices) {
		std::set<std::array<char,16>> ids;
		for(const auto& device : devices) {
			if (device.mId.IsZero() || device.mName.empty() || (device.mPOVButtons & 0x0FFF)) return false;
			if (device.mUnsignedTriggerMask & ~3U) return false;
			std::array<char,16> id;
			std::memcpy(id.data(), device.mId.buf, id.size());
			if (!ids.insert(id).second) return false;
			for(unsigned i=0; i<6; ++i) {
				const bool unsignedAxis = i == 2 ? (device.mUnsignedTriggerMask & 1) != 0
					: i == 5 ? (device.mUnsignedTriggerMask & 2) != 0 : false;
				const sint32 value = device.mAxes[i];
				if (unsignedAxis ? (value < 0 || value > 65536) : (value < -65536 || value > 65536)) return false;
			}
		}
		return true;
	};
	AT_PORTABLE_TEST_ASSERT(context, checkSnapshot(firstDevices) && checkSnapshot(secondDevices));
	first->RescanForDevices();
	AT_PORTABLE_TEST_ASSERT(context, first->Poll(firstDevices));
	first->Shutdown();
	first->Shutdown();
	AT_PORTABLE_TEST_ASSERT(context, second->Poll(secondDevices));
	AT_PORTABLE_TEST_ASSERT(context, first->Init() && first->Poll(firstDevices));
	first->Shutdown();
	second->Shutdown();
	return true;
}
