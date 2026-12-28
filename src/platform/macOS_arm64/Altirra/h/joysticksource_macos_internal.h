#ifndef f_AT_JOYSTICKSOURCE_MACOS_INTERNAL_H
#define f_AT_JOYSTICKSOURCE_MACOS_INTERNAL_H

#include <inputmanager.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace ATJoystickMac {

inline bool IsControllerApplicationUsage(uint32 page, uint32 usage) {
	return page == 0x01 && (usage == 0x04 || usage == 0x05 || usage == 0x08);
}

inline bool IncludeHIDControllerDevice(bool isGameControllerSynthetic) {
	return !isGameControllerSynthetic;
}

inline void SetStableId(ATInputUnitIdentifier& id, const std::string& key) {
	uint32 h[4] = {2166136261u, 0x9e3779b9u, 0x85ebca6bu, 0xc2b2ae35u};
	for (unsigned char c : key) {
		for (unsigned i = 0; i < 4; ++i) {
			h[i] ^= (uint32)(c + i * 0x3du);
			h[i] *= 16777619u + i * 2u;
		}
	}
	memcpy(id.buf, h, sizeof h);
}

inline std::string MakeGameControllerSlotKey(const std::string& vendor, const std::string& category, uint32 ordinal) {
	return "gc:" + vendor + ":" + category + ":" + std::to_string(ordinal);
}

inline std::string MakeHIDDeviceKey(const std::string& uniqueId, const std::string& serial, uint32 vendor,
	uint32 product, uint32 location, uint64 registryId, uintptr_t objectIdentity) {
	const std::string prefix = "hid:" + std::to_string(vendor) + ":" + std::to_string(product) + ":";
	if (!uniqueId.empty()) return prefix + "u:" + uniqueId + ":" + serial + ":" + std::to_string(location);
	if (!serial.empty()) return prefix + "s:" + serial + ":" + std::to_string(location);
	if (location) return prefix + "l:" + std::to_string(location);
	if (registryId) return prefix + "r:" + std::to_string(registryId);
	return prefix + "p:" + std::to_string((uint64)objectIdentity);
}

inline int ChooseHIDPairCandidate(const std::vector<std::pair<std::string, int>>& candidates,
	const std::string& preferredKey) {
	for (const auto& candidate : candidates)
		if (!preferredKey.empty() && candidate.first == preferredKey) return candidate.second;
	if (candidates.empty()) return -1;
	const auto it = std::min_element(candidates.begin(), candidates.end(), [](const auto& a, const auto& b) {
		return a.first < b.first;
	});
	return it->second;
}

inline sint32 NormalizeSigned(int64 value, int64 minValue, int64 maxValue) {
	if (maxValue <= minValue) return 0;
	const int64 midpoint = (minValue + maxValue) / 2;
	if (value < midpoint) return (sint32)std::clamp<int64>((value - midpoint) * 65536 / (midpoint - minValue), -65536, 65536);
	return (sint32)std::clamp<int64>((value - midpoint) * 65536 / std::max<int64>(1, maxValue - midpoint), -65536, 65536);
}

inline sint32 NormalizeUnsigned(int64 value, int64 minValue, int64 maxValue) {
	if (maxValue <= minValue) return 0;
	return (sint32)std::clamp<int64>((value - minValue) * 65536 / (maxValue - minValue), 0, 65536);
}

inline bool IsUnsignedTriggerAxis(unsigned axis, bool explicitlyUnsignedTrigger = false) {
	return (axis == 2 || axis == 5) && explicitlyUnsignedTrigger;
}

inline sint32 NormalizeGameControllerStick(float value, bool invertY = false) {
	if (!std::isfinite(value)) return 0;
	return (sint32)std::lround(std::clamp(invertY ? -value : value, -1.0f, 1.0f) * 65536.0f);
}

inline sint32 NormalizeGameControllerTrigger(float value) {
	if (!std::isfinite(value)) return 0;
	return (sint32)std::lround(std::clamp(value, 0.0f, 1.0f) * 65536.0f);
}

inline uint32 DecodeHat(int value, int minValue, int maxValue) {
	if (value < minValue || value > maxValue || maxValue < minValue) return 0;
	const int count = maxValue - minValue + 1;
	if (count < 4) return 0;
	const int sector = ((value - minValue) * 8 + count / 2) / count;
	static const uint8 dirs[8] = {4, 6, 2, 10, 8, 9, 1, 5};
	const uint8 d = dirs[sector & 7];
	uint32 bits = 0;
	if (d & 1) bits |= 1u << 12;
	if (d & 2) bits |= 1u << 13;
	if (d & 4) bits |= 1u << 14;
	if (d & 8) bits |= 1u << 15;
	return bits;
}

inline std::string LowerASCII(std::string value) {
	for (char& c : value) if (c >= 'A' && c <= 'Z') c = (char)(c + ('a' - 'A'));
	return value;
}

inline bool LooksLikeControllerFamily(const std::string& value) {
	const std::string lower = LowerASCII(value);
	return lower.find("controller") != std::string::npos || lower.find("gamepad") != std::string::npos || lower.find("joystick") != std::string::npos;
}

inline bool IsGameControllerHIDSibling(const std::string& hidProduct, const std::string& hidManufacturer,
	const std::string& gcVendor, const std::string& gcCategory) {
	const std::string hidName = LowerASCII(hidProduct);
	const std::string vendor = LowerASCII(gcVendor);
	return hidName == vendor
		|| (LowerASCII(hidManufacturer) == vendor && LooksLikeControllerFamily(hidProduct))
		|| (LooksLikeControllerFamily(gcCategory) && hidName.find(LowerASCII(gcCategory)) != std::string::npos);
}

} // namespace ATJoystickMac

#endif
