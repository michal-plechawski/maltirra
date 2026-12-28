// Native macOS joystick discovery and sampling.
#import <Foundation/Foundation.h>
#import <GameController/GameController.h>
#import <GameController/GCSyntheticDeviceKeys.h>
#include <IOKit/hid/IOHIDManager.h>
#include <IOKit/hid/IOHIDUsageTables.h>
#include <IOKit/hid/IOHIDKeys.h>
#include <IOKit/IOKitLib.h>
#include <joysticksource.h>
#include <joysticksource_macos_internal.h>
#include <joystick_macos.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

constexpr uint32 kHIDPageGenericDesktop = 0x01;
constexpr uint32 kHIDPageSimulation = 0x02;
constexpr uint32 kHIDPageButton = 0x09;

static int32 ReadDeviceNumber(IOHIDDeviceRef device, CFStringRef key) {
	CFTypeRef value = IOHIDDeviceGetProperty(device, key);
	int32 result = 0;
	if (value && CFGetTypeID(value) == CFNumberGetTypeID()) CFNumberGetValue((CFNumberRef)value, kCFNumberSInt32Type, &result);
	return result;
}

static int32 ReadNumberValue(CFTypeRef value) {
	int32 result = 0;
	if (value && CFGetTypeID(value) == CFNumberGetTypeID()) CFNumberGetValue((CFNumberRef)value, kCFNumberSInt32Type, &result);
	return result;
}

static bool DeviceHasControllerUsage(IOHIDDeviceRef device) {
	CFTypeRef pairsValue = IOHIDDeviceGetProperty(device, CFSTR(kIOHIDDeviceUsagePairsKey));
	if (pairsValue && CFGetTypeID(pairsValue) == CFArrayGetTypeID()) {
		CFArrayRef pairs = (CFArrayRef)pairsValue;
		for (CFIndex i = 0; i < CFArrayGetCount(pairs); ++i) {
			CFTypeRef pairValue = CFArrayGetValueAtIndex(pairs, i);
			if (!pairValue || CFGetTypeID(pairValue) != CFDictionaryGetTypeID()) continue;
			CFDictionaryRef pair = (CFDictionaryRef)pairValue;
			const uint32 page = (uint32)ReadNumberValue(CFDictionaryGetValue(pair, CFSTR(kIOHIDDeviceUsagePageKey)));
			const uint32 usage = (uint32)ReadNumberValue(CFDictionaryGetValue(pair, CFSTR(kIOHIDDeviceUsageKey)));
			if (ATJoystickMac::IsControllerApplicationUsage(page, usage)) return true;
		}
	}
	return ATJoystickMac::IsControllerApplicationUsage((uint32)ReadDeviceNumber(device, CFSTR(kIOHIDPrimaryUsagePageKey)),
		(uint32)ReadDeviceNumber(device, CFSTR(kIOHIDPrimaryUsageKey)));
}

static bool ElementInControllerCollection(IOHIDDeviceRef device, IOHIDElementRef element) {
	IOHIDElementRef current = element;
	while (IOHIDElementRef parent = IOHIDElementGetParent(current)) {
		if (IOHIDElementGetType(parent) == kIOHIDElementTypeCollection
			&& IOHIDElementGetCollectionType(parent) == kIOHIDElementCollectionTypeApplication) {
			return ATJoystickMac::IsControllerApplicationUsage(IOHIDElementGetUsagePage(parent), IOHIDElementGetUsage(parent));
		}
		current = parent;
	}
	return DeviceHasControllerUsage(device);
}

static std::string CFStringToUTF8(CFTypeRef value) {
	if (!value || CFGetTypeID(value) != CFStringGetTypeID()) return {};
	CFStringRef str = (CFStringRef)value;
	const CFIndex n = CFStringGetMaximumSizeForEncoding(CFStringGetLength(str), kCFStringEncodingUTF8) + 1;
	std::string result((size_t)std::max<CFIndex>(n, 1), '\0');
	if (!CFStringGetCString(str, result.data(), (CFIndex)result.size(), kCFStringEncodingUTF8)) return {};
	result.resize(strlen(result.c_str()));
	return result;
}

static VDStringW MakeWideName(const std::string& value) {
	NSString *s = [[[NSString alloc] initWithBytes:value.data() length:value.size() encoding:NSUTF8StringEncoding] autorelease];
	if (!s || !s.length) return VDStringW(L"Joystick");
	const NSUInteger count = s.length;
	std::vector<wchar_t> text;
	text.reserve(count + 1);
	for (NSUInteger i = 0; i < count; ++i) {
		uint32 cp = [s characterAtIndex:i];
		if (cp >= 0xd800 && cp <= 0xdbff && i + 1 < count) {
			const uint32 lo = [s characterAtIndex:i + 1];
			if (lo >= 0xdc00 && lo <= 0xdfff) { cp = 0x10000 + ((cp - 0xd800) << 10) + lo - 0xdc00; ++i; }
		}
		text.push_back((wchar_t)cp);
	}
	text.push_back(0);
	return VDStringW(text.data());
}

static std::string HIDDeviceKey(IOHIDDeviceRef device) {
	CFTypeRef uniqueValue = IOHIDDeviceGetProperty(device, CFSTR(kIOHIDUniqueIDKey));
	std::string unique = CFStringToUTF8(uniqueValue);
	if (unique.empty() && uniqueValue && CFGetTypeID(uniqueValue) == CFNumberGetTypeID()) {
		int64 value = 0;
		if (CFNumberGetValue((CFNumberRef)uniqueValue, kCFNumberSInt64Type, &value)) unique = "number:" + std::to_string(value);
	} else if (unique.empty() && uniqueValue && CFGetTypeID(uniqueValue) == CFDataGetTypeID()) {
		const UInt8 *bytes = CFDataGetBytePtr((CFDataRef)uniqueValue);
		const CFIndex size = CFDataGetLength((CFDataRef)uniqueValue);
		static const char hex[] = "0123456789abcdef";
		unique = "data:";
		for (CFIndex i = 0; i < size; ++i) { unique.push_back(hex[bytes[i] >> 4]); unique.push_back(hex[bytes[i] & 15]); }
	}
	std::string serial = CFStringToUTF8(IOHIDDeviceGetProperty(device, CFSTR(kIOHIDSerialNumberKey)));
	int vendor = 0, product = 0;
	CFTypeRef v = IOHIDDeviceGetProperty(device, CFSTR(kIOHIDVendorIDKey));
	CFTypeRef p = IOHIDDeviceGetProperty(device, CFSTR(kIOHIDProductIDKey));
	if (v && CFGetTypeID(v) == CFNumberGetTypeID()) CFNumberGetValue((CFNumberRef)v, kCFNumberIntType, &vendor);
	if (p && CFGetTypeID(p) == CFNumberGetTypeID()) CFNumberGetValue((CFNumberRef)p, kCFNumberIntType, &product);
	uint32 location = 0;
	CFTypeRef l = IOHIDDeviceGetProperty(device, CFSTR(kIOHIDLocationIDKey));
	if (l && CFGetTypeID(l) == CFNumberGetTypeID()) CFNumberGetValue((CFNumberRef)l, kCFNumberSInt32Type, &location);
	uint64 registryId = 0;
	const io_service_t service = IOHIDDeviceGetService(device);
	if (service) IORegistryEntryGetRegistryEntryID(service, &registryId);
	return ATJoystickMac::MakeHIDDeviceKey(unique, serial, (uint32)vendor, (uint32)product, location, registryId, (uintptr_t)device);
}

static std::string HIDDeviceName(IOHIDDeviceRef d) {
	std::string name = CFStringToUTF8(IOHIDDeviceGetProperty(d, CFSTR(kIOHIDProductKey)));
	if (name.empty()) name = CFStringToUTF8(IOHIDDeviceGetProperty(d, CFSTR(kIOHIDManufacturerKey)));
	return name.empty() ? "Joystick" : name;
}

struct HIDAxis {
	IOHIDElementRef element = nullptr;
	unsigned axis = 0;
	bool unsignedAxis = false;
};

struct HIDDevice {
	IOHIDDeviceRef device = nullptr;
	CFArrayRef elements = nullptr;
	std::string key;
	std::string name;
	std::vector<HIDAxis> axes;
	std::vector<std::pair<IOHIDElementRef, unsigned>> buttons;
	IOHIDElementRef hat = nullptr;
	ATJoystickDeviceState mLastSample;
	bool mbHasLastSample = false;

	HIDDevice() = default;
	HIDDevice(const HIDDevice&) = delete;
	HIDDevice& operator=(const HIDDevice&) = delete;
	HIDDevice(HIDDevice&& other) noexcept { *this = std::move(other); }
	HIDDevice& operator=(HIDDevice&& other) noexcept {
		if (this == &other) return *this;
		if (elements) CFRelease(elements);
		if (device) CFRelease(device);
		device = std::exchange(other.device, nullptr);
		elements = std::exchange(other.elements, nullptr);
		key = std::move(other.key); name = std::move(other.name);
		axes = std::move(other.axes); buttons = std::move(other.buttons); hat = other.hat;
		mLastSample = std::move(other.mLastSample); mbHasLastSample = other.mbHasLastSample;
		other.hat = nullptr; other.mbHasLastSample = false;
		return *this;
	}
	~HIDDevice() { if (elements) CFRelease(elements); if (device) CFRelease(device); }
};

static int AxisForUsage(uint32 usage) {
	switch (usage) {
		case kHIDUsage_GD_X: return 0;
		case kHIDUsage_GD_Y: return 1;
		case kHIDUsage_GD_Z: return 2;
		case kHIDUsage_GD_Rx: return 3;
		case kHIDUsage_GD_Ry: return 4;
		case kHIDUsage_GD_Rz: return 5;
		default: return -1;
	}
}

class ATMacJoystickSource final : public IATJoystickSource {
public:
	~ATMacJoystickSource() override { Shutdown(); }
	bool Init() override;
	void Shutdown() override;
	void RescanForDevices() override { mbNeedsScan = true; }
	bool Poll(std::vector<ATJoystickDeviceState>& devices) override;
	const VDStringW& GetStatus() const { return mStatus; }
private:
	static void DeviceMatched(void *context, IOReturn, void *, IOHIDDeviceRef);
	static void DeviceRemoved(void *context, IOReturn, void *, IOHIDDeviceRef);
	bool Scan();
	ATJoystickDeviceState ReadHIDDevice(HIDDevice& device);
	void AddGameControllers(std::vector<ATJoystickDeviceState>& states);
	IOHIDManagerRef mpManager = nullptr;
	std::vector<HIDDevice> mHIDDevices;
	bool mbInitialized = false;
	bool mbNeedsScan = true;
	std::unordered_map<uintptr_t, std::string> mGameControllerIds;
	uint32 mNextGameControllerId = 0;
	VDStringW mStatus;
};

void ATMacJoystickSource::DeviceMatched(void *context, IOReturn, void *, IOHIDDeviceRef) {
	((ATMacJoystickSource *)context)->mbNeedsScan = true;
}

void ATMacJoystickSource::DeviceRemoved(void *context, IOReturn, void *, IOHIDDeviceRef) {
	((ATMacJoystickSource *)context)->mbNeedsScan = true;
}

bool ATMacJoystickSource::Init() {
	if (mbInitialized) return true;
	mpManager = IOHIDManagerCreate(kCFAllocatorDefault, kIOHIDManagerOptionNone);
	if (!mpManager) {
		mStatus = L"HID controller discovery unavailable: IOHIDManagerCreate returned null. GameController profiles remain enabled.";
		mbInitialized = true;
		return true;
	}
	const int usages[] = { kHIDUsage_GD_Joystick, kHIDUsage_GD_GamePad, kHIDUsage_GD_MultiAxisController };
	CFMutableArrayRef matches = CFArrayCreateMutable(kCFAllocatorDefault, 3, &kCFTypeArrayCallBacks);
	for (int usage : usages) {
		int page = kHIDPageGenericDesktop;
		int u = usage;
		CFNumberRef pageNum = CFNumberCreate(kCFAllocatorDefault, kCFNumberIntType, &page);
		CFNumberRef usageNum = CFNumberCreate(kCFAllocatorDefault, kCFNumberIntType, &u);
		const void *keys[] = { CFSTR(kIOHIDDeviceUsagePageKey), CFSTR(kIOHIDDeviceUsageKey), CFSTR(kIOHIDGCSyntheticDeviceKey) };
		const void *values[] = { pageNum, usageNum, kCFBooleanFalse };
		CFDictionaryRef match = CFDictionaryCreate(kCFAllocatorDefault, keys, values, 3, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
		CFArrayAppendValue(matches, match);
		CFRelease(match); CFRelease(pageNum); CFRelease(usageNum);
	}
	IOHIDManagerSetDeviceMatchingMultiple(mpManager, matches);
	CFRelease(matches);
	IOHIDManagerRegisterDeviceMatchingCallback(mpManager, DeviceMatched, this);
	IOHIDManagerRegisterDeviceRemovalCallback(mpManager, DeviceRemoved, this);
	const IOReturn openResult = IOHIDManagerOpen(mpManager, kIOHIDOptionsTypeNone);
	if (openResult != kIOReturnSuccess) {
		CFRelease(mpManager); mpManager = nullptr;
		mStatus.sprintf(L"HID controller discovery unavailable: IOHIDManagerOpen returned 0x%08X. GameController profiles remain enabled.", (unsigned)openResult);
		mbInitialized = true;
		return true;
	}
	IOHIDManagerScheduleWithRunLoop(mpManager, CFRunLoopGetMain(), kCFRunLoopCommonModes);
	mbInitialized = true;
	mbNeedsScan = true;
	if (!Scan()) mStatus = L"HID controller discovery is open, but the initial IOHIDManagerCopyDevices call failed; GameController profiles remain enabled.";
	return true;
}

void ATMacJoystickSource::Shutdown() {
	if (mpManager) {
		IOHIDManagerUnscheduleFromRunLoop(mpManager, CFRunLoopGetMain(), kCFRunLoopCommonModes);
		IOHIDManagerClose(mpManager, kIOHIDOptionsTypeNone);
		CFRelease(mpManager);
		mpManager = nullptr;
	}
	mHIDDevices.clear();
	mGameControllerIds.clear();
	mNextGameControllerId = 0;
	mbInitialized = false;
	mbNeedsScan = true;
	mStatus = L"Joystick source stopped.";
}

bool ATMacJoystickSource::Scan() {
	if (!mpManager) { mHIDDevices.clear(); return true; }
	CFSetRef devices = IOHIDManagerCopyDevices(mpManager);
	if (!devices) {
		mHIDDevices.clear();
		mbNeedsScan = false;
		mStatus = L"HID controller discovery is ready; no HID joystick devices are currently connected.";
		return true;
	}
	std::vector<HIDDevice> scannedDevices;
	const CFIndex count = CFSetGetCount(devices);
	std::vector<const void *> refs((size_t)count);
	CFSetGetValues(devices, refs.data());
	for (const void *ref : refs) {
		IOHIDDeviceRef device = (IOHIDDeviceRef)ref;
		const bool isSynthetic = IOHIDDeviceGetProperty(device, CFSTR(kIOHIDGCSyntheticDeviceKey)) == kCFBooleanTrue;
		if (!ATJoystickMac::IncludeHIDControllerDevice(isSynthetic)) continue;
		HIDDevice record;
		record.device = (IOHIDDeviceRef)CFRetain(device);
		record.key = HIDDeviceKey(device);
		record.name = HIDDeviceName(device);
		auto previous = std::find_if(mHIDDevices.begin(), mHIDDevices.end(), [&](const HIDDevice& old) { return old.key == record.key; });
		if (previous != mHIDDevices.end()) {
			record.mLastSample = previous->mLastSample;
			record.mbHasLastSample = previous->mbHasLastSample;
		}
		CFArrayRef elements = IOHIDDeviceCopyMatchingElements(device, nullptr, kIOHIDOptionsTypeNone);
		if (elements) {
			record.elements = elements;
			std::vector<HIDAxis> extraAxes;
			const CFIndex elementCount = CFArrayGetCount(elements);
			for (CFIndex i = 0; i < elementCount; ++i) {
				IOHIDElementRef element = (IOHIDElementRef)CFArrayGetValueAtIndex(elements, i);
				if (!ElementInControllerCollection(device, element)) continue;
				if (IOHIDElementGetType(element) != kIOHIDElementTypeInput_Axis && IOHIDElementGetType(element) != kIOHIDElementTypeInput_Button && IOHIDElementGetType(element) != kIOHIDElementTypeInput_Misc) continue;
				const uint32 page = IOHIDElementGetUsagePage(element);
				const uint32 usage = IOHIDElementGetUsage(element);
				if (page == kHIDPageGenericDesktop) {
					const int axis = AxisForUsage(usage);
					if (axis >= 0 && record.axes.size() < 24) {
						record.axes.push_back({element, (unsigned)axis, false});
					} else if (usage == 0x36 || usage == 0x37) {
						extraAxes.push_back({element, 0, false});
					} else if (usage == kHIDUsage_GD_Hatswitch && !record.hat) record.hat = element;
				} else if (page == kHIDPageSimulation && (usage == 0xC4 || usage == 0xC5)) {
					extraAxes.push_back({element, usage == 0xC4 ? 2U : 5U, true});
				} else if (page == kHIDPageButton && usage >= 1 && usage <= 32) {
					record.buttons.emplace_back(element, usage - 1);
				}
			}
			bool axisUsed[6] = {};
			for (const HIDAxis& axis : record.axes) if (axis.axis < 6) axisUsed[axis.axis] = true;
			for (const HIDAxis& extra : extraAxes) {
				unsigned axis = extra.axis;
				if (axisUsed[axis]) {
					for (unsigned candidate : {2U, 5U, 3U, 4U, 0U, 1U})
						if (!axisUsed[candidate]) { axis = candidate; break; }
				}
				if (!axisUsed[axis]) {
					record.axes.push_back({extra.element, axis, ATJoystickMac::IsUnsignedTriggerAxis(axis, extra.unsignedAxis)});
					axisUsed[axis] = true;
				}
			}
		}
		if (!record.axes.empty() || !record.buttons.empty() || record.hat) scannedDevices.push_back(std::move(record));
	}
	CFRelease(devices);
	mHIDDevices.swap(scannedDevices);
	mbNeedsScan = false;
	mStatus = mHIDDevices.empty() ? L"HID controller discovery is ready; no HID joystick devices are currently connected." : L"HID controller discovery is ready.";
	return true;
}

ATJoystickDeviceState ATMacJoystickSource::ReadHIDDevice(HIDDevice& device) {
	ATJoystickDeviceState state;
	ATJoystickMac::SetStableId(state.mId, device.key);
	state.mName = MakeWideName(device.name);
	bool readOk = true;
	for (const HIDAxis& axis : device.axes) {
		IOHIDValueRef value = nullptr;
		if (IOHIDDeviceGetValue(device.device, axis.element, &value) != kIOReturnSuccess || !value) { readOk = false; continue; }
		const int64 v = IOHIDValueGetIntegerValue(value);
		const int64 lo = IOHIDElementGetLogicalMin(axis.element), hi = IOHIDElementGetLogicalMax(axis.element);
		if (axis.unsignedAxis) {
			state.mAxes[axis.axis] = ATJoystickMac::NormalizeUnsigned(v, lo, hi);
			if (axis.axis == 2) state.mUnsignedTriggerMask |= 1;
			if (axis.axis == 5) state.mUnsignedTriggerMask |= 2;
		} else {
			state.mAxes[axis.axis] = ATJoystickMac::NormalizeSigned(v, lo, hi);
		}
	}
	for (const auto& button : device.buttons) {
		IOHIDValueRef value = nullptr;
		if (IOHIDDeviceGetValue(device.device, button.first, &value) != kIOReturnSuccess || !value) { readOk = false; continue; }
		if (IOHIDValueGetIntegerValue(value)) state.mButtons |= 1u << button.second;
	}
	if (device.hat) {
		IOHIDValueRef value = nullptr;
		if (IOHIDDeviceGetValue(device.device, device.hat, &value) != kIOReturnSuccess || !value) readOk = false;
		else
			state.mPOVButtons = ATJoystickMac::DecodeHat((int)IOHIDValueGetIntegerValue(value), (int)IOHIDElementGetLogicalMin(device.hat), (int)IOHIDElementGetLogicalMax(device.hat));
	}
	if (readOk) {
		device.mLastSample = state;
		device.mbHasLastSample = true;
	} else if (device.mbHasLastSample) {
		state = device.mLastSample;
	}
	return state;
}

void ATMacJoystickSource::AddGameControllers(std::vector<ATJoystickDeviceState>& states) {
	NSArray<GCController *> *controllers = [GCController controllers];
	std::vector<bool> consumed(mHIDDevices.size(), false);
	std::vector<ATJoystickDeviceState> hidSamples;
	hidSamples.reserve(mHIDDevices.size());
	for (HIDDevice& device : mHIDDevices) hidSamples.push_back(ReadHIDDevice(device));
	struct ControllerEntry {
		GCController *controller = nil;
		GCExtendedGamepad *pad = nil;
		GCMicroGamepad *micro = nil;
		std::string name;
		std::string category;
		uintptr_t key = 0;
		int matched = -1;
	};
	std::vector<ControllerEntry> entries;
	for (GCController *controller in controllers) {
		ControllerEntry entry;
		entry.controller = controller;
		entry.pad = controller.extendedGamepad;
		entry.micro = controller.microGamepad;
		if (!entry.pad && !entry.micro) continue;
		const char *nameBytes = controller.vendorName.UTF8String;
		entry.name = nameBytes ? nameBytes : "Game Controller";
		const char *categoryBytes = controller.productCategory.UTF8String;
		entry.category = categoryBytes ? categoryBytes : "gamepad";
		entry.key = (uintptr_t)controller;
		entries.push_back(std::move(entry));
	}
	// Reserve existing HID assignments first so enumeration order cannot swap IDs.
	for (ControllerEntry& entry : entries) {
		auto previous = mGameControllerIds.find(entry.key);
		if (previous == mGameControllerIds.end()) continue;
		for (size_t i = 0; i < mHIDDevices.size(); ++i) {
			if (consumed[i] || mHIDDevices[i].key != previous->second) continue;
			const std::string manufacturer = CFStringToUTF8(IOHIDDeviceGetProperty(mHIDDevices[i].device, CFSTR(kIOHIDManufacturerKey)));
			if (ATJoystickMac::IsGameControllerHIDSibling(mHIDDevices[i].name, manufacturer, entry.name, entry.category)) {
				entry.matched = (int)i;
				consumed[i] = true;
				break;
			}
		}
	}
	// Pair remaining profiles against sorted stable HID keys for deterministic choices.
	for (ControllerEntry& entry : entries) {
		if (entry.matched >= 0) continue;
		std::vector<std::pair<std::string, int>> candidates;
		for (size_t i = 0; i < mHIDDevices.size(); ++i) {
			if (consumed[i]) continue;
			const std::string manufacturer = CFStringToUTF8(IOHIDDeviceGetProperty(mHIDDevices[i].device, CFSTR(kIOHIDManufacturerKey)));
			if (ATJoystickMac::IsGameControllerHIDSibling(mHIDDevices[i].name, manufacturer, entry.name, entry.category))
				candidates.emplace_back(mHIDDevices[i].key, (int)i);
		}
		entry.matched = ATJoystickMac::ChooseHIDPairCandidate(candidates, {});
		if (entry.matched >= 0) consumed[entry.matched] = true;
	}
	std::unordered_map<uintptr_t, std::string> liveIds;
	for (const ControllerEntry& entry : entries) {
		GCExtendedGamepad *pad = entry.pad;
		GCMicroGamepad *micro = entry.micro;
		const std::string& name = entry.name;
		const std::string& category = entry.category;
		const uintptr_t controllerKey = entry.key;
		const int matched = entry.matched;
		auto idIt = mGameControllerIds.find(controllerKey);
		ATJoystickDeviceState state;
		if (matched >= 0) {
			const std::string key = mHIDDevices[matched].key;
			mGameControllerIds[controllerKey] = key;
			liveIds.emplace(controllerKey, key);
			ATJoystickMac::SetStableId(state.mId, key);
			state.mName = MakeWideName(mHIDDevices[matched].name);
		} else {
			if (idIt == mGameControllerIds.end()) {
				std::string key = ATJoystickMac::MakeGameControllerSlotKey(name, category, mNextGameControllerId++);
				idIt = mGameControllerIds.emplace(controllerKey, std::move(key)).first;
			}
			liveIds.emplace(controllerKey, idIt->second);
			ATJoystickMac::SetStableId(state.mId, idIt->second);
			state.mName = MakeWideName(name);
		}
		state.mbStandardGamepad = true;
		float dx = 0, dy = 0;
		if (pad) {
			state.mAxes[0] = ATJoystickMac::NormalizeGameControllerStick(pad.leftThumbstick.xAxis.value);
			state.mAxes[1] = ATJoystickMac::NormalizeGameControllerStick(pad.leftThumbstick.yAxis.value, true);
			state.mAxes[3] = ATJoystickMac::NormalizeGameControllerStick(pad.rightThumbstick.xAxis.value);
			state.mAxes[4] = ATJoystickMac::NormalizeGameControllerStick(pad.rightThumbstick.yAxis.value, true);
			state.mAxes[2] = ATJoystickMac::NormalizeGameControllerTrigger(pad.leftTrigger.value);
			state.mAxes[5] = ATJoystickMac::NormalizeGameControllerTrigger(pad.rightTrigger.value);
			state.mUnsignedTriggerMask = 3;
			const GCControllerButtonInput *buttons[] = {pad.buttonA, pad.buttonB, pad.buttonX, pad.buttonY, pad.leftShoulder, pad.rightShoulder, pad.buttonOptions, pad.buttonMenu, pad.leftThumbstickButton, pad.rightThumbstickButton, pad.buttonHome};
			for (unsigned i = 0; i < std::size(buttons) && i < 32; ++i) if (buttons[i] && buttons[i].isPressed) state.mButtons |= 1u << i;
			dx = pad.dpad.xAxis.value; dy = pad.dpad.yAxis.value;
		} else {
			if (micro.buttonA.isPressed) state.mButtons |= 1u;
			if (micro.buttonX.isPressed) state.mButtons |= 1u << 1;
			if (micro.buttonMenu.isPressed) state.mButtons |= 1u << 2;
			dx = micro.dpad.xAxis.value; dy = micro.dpad.yAxis.value;
		}
		if (dx < -0.5f) state.mPOVButtons |= 1u << 12;
		if (dx > 0.5f) state.mPOVButtons |= 1u << 13;
		if (dy > 0.5f) state.mPOVButtons |= 1u << 14;
		if (dy < -0.5f) state.mPOVButtons |= 1u << 15;
		if (matched >= 0) {
			state.mButtons |= hidSamples[matched].mButtons & 0xfffff800u;
			state.mPOVButtons |= hidSamples[matched].mPOVButtons;
		}
		states.push_back(std::move(state));
	}
	mGameControllerIds.swap(liveIds);
	for (size_t i = 0; i < mHIDDevices.size(); ++i) {
		if (consumed[i]) continue;
		states.push_back(std::move(hidSamples[i]));
	}
}

bool ATMacJoystickSource::Poll(std::vector<ATJoystickDeviceState>& devices) {
	if (!mbInitialized) return false;
	@autoreleasepool {
		if (mbNeedsScan) Scan();
		std::vector<ATJoystickDeviceState> snapshot;
		AddGameControllers(snapshot);
		devices.swap(snapshot);
	}
	return true;
}

} // namespace

std::unique_ptr<IATJoystickSource> ATCreateMacJoystickSource() {
	return std::make_unique<ATMacJoystickSource>();
}

VDStringW ATGetMacJoystickSourceStatus(const IATJoystickSource& source) {
	return static_cast<const ATMacJoystickSource&>(source).GetStatus();
}

IATJoystickManager *ATCreateJoystickManager() {
	return ATCreateJoystickManagerWithSource(ATCreateMacJoystickSource());
}
