// Altirra - portable delivery of host joystick samples to the input manager.
#include <joysticksource.h>
#include <joysticktransform.h>
#include <inputdefs.h>
#include <vd2/system/strutil.h>
#include <algorithm>
#include <cmath>
#include <utility>

namespace {
	struct Device final : IATInputUnitNameSource {
		ATJoystickDeviceState mSample;
		ATJoystickState mDelivered {}, mCapture {};
		int mUnit = -1;
		bool mbDelivered = false, mbCapture = false, mbReleasing = false;
		bool GetInputCodeName(uint32 id, VDStringW& name) const override {
			static const wchar_t *const gamepadButtons[] = {
				L"A button", L"B button", L"X button", L"Y button", L"Left shoulder", L"Right shoulder",
				L"Back / Options", L"Start / Menu", L"Left thumb button", L"Right thumb button", L"Home button"
			};
			const uint32 button = id - kATInputCode_JoyButton0;
			if (button >= 32) return false;
			if (mSample.mbStandardGamepad && button < vdcountof(gamepadButtons)) name = gamepadButtons[button];
			else name.sprintf(L"Button %u", button + 1);
			return true;
		}
	};

	struct State {
		explicit State(std::unique_ptr<IATJoystickSource> source) : mpSource(std::move(source)) {}
		std::unique_ptr<IATJoystickSource> mpSource;
		ATInputManager *mpInputManager = nullptr;
		std::vector<std::shared_ptr<Device>> mDevices;
		std::vector<ATJoystickDeviceState> mSamples;
		std::vector<ATJoystickState> mCaptureStates;
		ATJoystickTransforms mTransforms = ATJoystickGetDefaultTransforms();
		vdfunction<void()> mOnActivity;
		bool mbActive = false, mbStopping = false, mbPolling = false, mbCaptureMode = false, mbForceAxes = true, mbSourceStarted = false;

		ATJoystickState Decode(const Device& device) const {
			ATJoystickState state {};
			state.mUnit = (uint32)device.mUnit;
			state.mButtons = device.mSample.mButtons;
			for (unsigned i = 0; i < 6; ++i) state.mAxisVals[i] = device.mSample.mAxes[i];
			for (unsigned i = 0; i < 6; i += 3) {
				ATJoystickTransformStick(state.mDeadifiedAxisVals + i, state.mAxisVals[i], state.mAxisVals[i+1], mTransforms, true);
				const bool unsignedTrigger = (device.mSample.mUnsignedTriggerMask & (1U << (i / 3))) != 0;
				state.mDeadifiedAxisVals[i+2] = unsignedTrigger
					? ATJoystickTransformUnsignedAxis(state.mAxisVals[i+2], mTransforms)
					: ATJoystickTransformSignedTrigger(state.mAxisVals[i+2], mTransforms);
				state.mAxisButtons |= ATJoystickConvertAnalogToDirectionMask(state.mAxisVals[i], -state.mAxisVals[i+1], mTransforms.mStickDigitalDeadZone) << (i*2);
				if (!unsignedTrigger && state.mAxisVals[i+2] < -mTransforms.mTriggerDigitalDeadZone) state.mAxisButtons |= 1U << (i*2+4);
				if (state.mAxisVals[i+2] > mTransforms.mTriggerDigitalDeadZone) state.mAxisButtons |= 1U << (i*2+5);
			}
			state.mAxisButtons |= device.mSample.mPOVButtons & 0xF000;
			return state;
		}

		void Release(Device& device, ATInputManager *manager, bool unregister) {
			if (device.mUnit < 0 || device.mbReleasing) return;
			device.mbReleasing = true;
			const int unit = device.mUnit;
			const auto delivered = device.mDelivered;
			device.mDelivered = {}; device.mbDelivered = false;
			for (unsigned i = 0; i < 6; ++i)
				manager->OnAxisInput(unit, kATInputCode_JoyHoriz1+i, 0, 0);
			for (unsigned i = 0; i < 32; ++i)
				if (delivered.mButtons & (1U << i)) manager->OnButtonUp(unit, kATInputCode_JoyButton0+i);
			for (unsigned i = 0; i < 16; ++i)
				if (delivered.mAxisButtons & (1U << i)) manager->OnButtonUp(unit, kATInputCode_JoyStick1Left+i);
			if (unregister) { manager->UnregisterInputUnit(unit); device.mUnit = -1; }
			device.mbReleasing = false;
		}

		void Stop() {
			if (mbStopping) return;
			mbStopping = true; mbActive = false;
			ATInputManager *const manager = std::exchange(mpInputManager, nullptr);
			auto devices = std::move(mDevices);
			if (manager) for (const auto& device : devices) Release(*device, manager, true);
			if (mpSource && std::exchange(mbSourceStarted, false)) mpSource->Shutdown();
			mSamples.clear(); mCaptureStates.clear(); mbCaptureMode = false; mbForceAxes = true;
			mbStopping = false;
		}

		bool Refresh() {
			if (!mbActive) return false;
			std::vector<ATJoystickDeviceState> samples;
			if (mpSource->Poll(samples)) mSamples = std::move(samples);
			const auto previous = mDevices;
			for (const auto& device : previous) {
				if (std::none_of(mSamples.begin(), mSamples.end(), [&](const auto& sample) { return sample.mId == device->mSample.mId; })) {
					Release(*device, mpInputManager, true);
					if (!mbActive) return false;
					std::erase(mDevices, device); mbForceAxes = true;
				}
			}
			for (const auto& sample : mSamples) {
				auto found = std::find_if(mDevices.begin(), mDevices.end(), [&](const auto& device) { return device->mSample.mId == sample.mId; });
				if (found != mDevices.end()) { (*found)->mSample = sample; continue; }
				if (mpInputManager->GetInputUnitIndexById(sample.mId) >= 0) continue;
				auto device = std::make_shared<Device>(); device->mSample = sample;
				device->mUnit = mpInputManager->RegisterInputUnit(sample.mId, sample.mName.c_str(), device.get());
				if (device->mUnit >= 0) mDevices.push_back(std::move(device));
			}
			return true;
		}

		bool Init(ATInputManager *manager) {
			if (!manager || !mpSource || mbPolling || mbStopping) return false;
			Stop();
			mbSourceStarted = true;
			try {
				if (!mpSource->Init()) { Stop(); return false; }
			} catch (...) { Stop(); throw; }
			mpInputManager = manager; mbActive = true;
			Refresh(); return mbActive;
		}

		IATJoystickManager::PollResult Poll(bool& activity) {
			if (!mbActive || mbPolling) return IATJoystickManager::kPollResult_NoControllers;
			struct PollGuard { bool& flag; explicit PollGuard(bool& p):flag(p) { flag=true; } ~PollGuard() { flag=false; } } guard(mbPolling);
			Refresh();
			if (!mbActive || mbCaptureMode || mDevices.empty()) return IATJoystickManager::kPollResult_NoControllers;
			bool changed = false;
			const bool forceAxes = std::exchange(mbForceAxes, false);
			const auto devices = mDevices;
			for (const auto& device : devices) {
				const auto current = Decode(*device), previous = device->mDelivered;
				const uint32 buttons = current.mButtons ^ previous.mButtons;
				const uint32 directions = current.mAxisButtons ^ previous.mAxisButtons;
				const bool first = !device->mbDelivered;
				device->mDelivered = current; device->mbDelivered = true;
				activity |= buttons || directions;
				changed |= buttons || directions;
				ATInputManager *const manager = mpInputManager;
				for (unsigned i = 0; i < 32; ++i) {
					if (buttons & (1U << i)) manager->OnButtonChanged((int)current.mUnit, kATInputCode_JoyButton0+i, (current.mButtons & (1U << i)) != 0);
					if (!mbActive) return IATJoystickManager::kPollResult_NoControllers;
				}
				for (unsigned i = 0; i < 16; ++i) {
					if (directions & (1U << i)) manager->OnButtonChanged((int)current.mUnit, kATInputCode_JoyStick1Left+i, (current.mAxisButtons & (1U << i)) != 0);
					if (!mbActive) return IATJoystickManager::kPollResult_NoControllers;
				}
				for (unsigned i = 0; i < 6; ++i) {
					if (first || forceAxes || current.mAxisVals[i] != previous.mAxisVals[i] || current.mDeadifiedAxisVals[i] != previous.mDeadifiedAxisVals[i]) {
						manager->OnAxisInput((int)current.mUnit, kATInputCode_JoyHoriz1+i, current.mAxisVals[i], current.mDeadifiedAxisVals[i]); changed = true;
					}
					if (!mbActive) return IATJoystickManager::kPollResult_NoControllers;
				}
			}
			return changed ? IATJoystickManager::kPollResult_OK : IATJoystickManager::kPollResult_NoActivity;
		}
	};

	class JoystickManager final : public IATJoystickManager {
	public:
		explicit JoystickManager(std::unique_ptr<IATJoystickSource> source) : mpState(std::make_shared<State>(std::move(source))) {}
		~JoystickManager() override { mpState->Stop(); }
		bool Init(void *, ATInputManager *manager) override { const auto state=mpState; return state->Init(manager); }
		void Shutdown() override { const auto state=mpState; state->Stop(); }
		ATJoystickTransforms GetTransforms() const override { return mpState->mTransforms; }
		void SetTransforms(const ATJoystickTransforms& transforms) override {
			auto value=transforms;
			value.mStickAnalogDeadZone=std::clamp(value.mStickAnalogDeadZone,0,65536);
			value.mStickDigitalDeadZone=std::clamp(value.mStickDigitalDeadZone,0,65536);
			value.mTriggerAnalogDeadZone=std::clamp(value.mTriggerAnalogDeadZone,0,65536);
			value.mTriggerDigitalDeadZone=std::clamp(value.mTriggerDigitalDeadZone,0,65536);
			if (!std::isfinite(value.mStickAnalogPower) || value.mStickAnalogPower <= 0) value.mStickAnalogPower=1;
			if (!std::isfinite(value.mTriggerAnalogPower) || value.mTriggerAnalogPower <= 0) value.mTriggerAnalogPower=1;
			mpState->mTransforms=value; mpState->mbForceAxes=true;
		}
		void SetCaptureMode(bool capture) override {
			const auto state=mpState;
			if (state->mbCaptureMode==capture) return;
			state->mbCaptureMode=capture; state->mbForceAxes=true;
			if (!state->mbActive) return;
			if (capture) {
				state->Refresh(); const auto devices=state->mDevices;
				for (const auto& device:devices) {
					device->mCapture=state->Decode(*device); device->mbCapture=true;
					state->Release(*device,state->mpInputManager,false);
					if (!state->mbActive) break;
				}
			}
		}
		void SetOnActivity(const vdfunction<void()>& fn) override { mpState->mOnActivity=fn; }
		void RescanForDevices() override {
			const auto state=mpState;
			if (!state->mbActive || state->mbPolling) return;
			state->mpSource->RescanForDevices(); state->Refresh();
		}
		PollResult Poll() override {
			const auto state=mpState; bool activity=false;
			const auto result=state->Poll(activity);
			const auto callback=state->mOnActivity;
			if (activity && state->mbActive && callback) callback();
			return result;
		}
		bool PollForCapture(int& unit,uint32& code,uint32& secondary) override {
			const auto state=mpState;
			if (!state->mbActive || state->mbPolling || !state->Refresh()) return false;
			bool found=false;
			for (const auto& device:state->mDevices) {
				const auto current=state->Decode(*device);
				const uint32 buttons=current.mButtons & ~device->mCapture.mButtons;
				const uint32 axes=current.mAxisButtons & ~device->mCapture.mAxisButtons;
				device->mCapture=current; device->mbCapture=true;
				if (found || (!buttons && !axes)) continue;
				unit=device->mUnit; secondary=0; found=true;
				if (buttons) {
					unsigned i=0; while (!(buttons & (1U<<i))) ++i;
					code=kATInputCode_JoyButton0+i;
				} else {
					unsigned i=0; while (!(axes & (1U<<i))) ++i;
					code=kATInputCode_JoyStick1Left+i;
					if (i<12) secondary=kATInputCode_JoyHoriz1+(i>>1);
				}
			}
			return found;
		}
		const ATJoystickState *PollForCapture(uint32& count) override {
			const auto state=mpState; state->mCaptureStates.clear();
			if (state->mbActive && !state->mbPolling && state->Refresh())
				for (const auto& device:state->mDevices) state->mCaptureStates.push_back(state->Decode(*device));
			count=(uint32)state->mCaptureStates.size(); return state->mCaptureStates.data();
		}
		uint32 GetJoystickPortStates() const override { return 0; }
	private:
		std::shared_ptr<State> mpState;
	};
}

IATJoystickManager *ATCreateJoystickManagerWithSource(std::unique_ptr<IATJoystickSource> source) {
	return new JoystickManager(std::move(source));
}
