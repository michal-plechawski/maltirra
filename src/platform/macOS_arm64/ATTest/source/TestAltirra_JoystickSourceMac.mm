#include <joysticksource_macos_internal.h>
#include <at/attest/portabletest.h>

bool ATTestAltirraJoystickMacAxisMapping(ATPortableTestContext& context) {
	// HID X/Y values often use unsigned report ranges even though the axes are centered.
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::NormalizeSigned(127, 0, 255) == 0);
	AT_PORTABLE_TEST_ASSERT(context, !ATJoystickMac::IsUnsignedTriggerAxis(0));
	AT_PORTABLE_TEST_ASSERT(context, !ATJoystickMac::IsUnsignedTriggerAxis(1));
	AT_PORTABLE_TEST_ASSERT(context, !ATJoystickMac::IsUnsignedTriggerAxis(2));
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::IsUnsignedTriggerAxis(2, true));
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::IsUnsignedTriggerAxis(5, true));
	AT_PORTABLE_TEST_ASSERT(context, !ATJoystickMac::IsUnsignedTriggerAxis(4, true));
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::NormalizeSigned(0, 0, 255) == -65536);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::NormalizeSigned(255, 0, 255) == 65536);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::NormalizeSigned(-100, -100, 300) == -65536);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::NormalizeSigned(100, -100, 300) == 0);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::NormalizeSigned(300, -100, 300) == 65536);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::NormalizeSigned(500, -100, 300) == 65536);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::NormalizeUnsigned(5, 5, 105) == 0);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::NormalizeUnsigned(55, 5, 105) == 32768);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::NormalizeUnsigned(105, 5, 105) == 65536);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::NormalizeGameControllerStick(1.0f) == 65536);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::NormalizeGameControllerStick(-1.0f) == -65536);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::NormalizeGameControllerStick(0.5f) == 32768);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::NormalizeGameControllerStick(0.5f, true) == -32768);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::NormalizeGameControllerTrigger(0.0f) == 0);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::NormalizeGameControllerTrigger(0.5f) == 32768);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::NormalizeGameControllerTrigger(0.12345f) == 8090);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::NormalizeGameControllerTrigger(1.0f) == 65536);
	return true;
}

bool ATTestAltirraJoystickMacHatSwitch(ATPortableTestContext& context) {
	const uint32 directions4[] = {1u << 14, 1u << 13, 1u << 15, 1u << 12};
	for (int i = 0; i < 4; ++i)
		AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::DecodeHat(i, 0, 3) == directions4[i]);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::DecodeHat(4, 0, 3) == 0); // HID null state
	const uint32 directions8[] = {0x4000, 0x6000, 0x2000, 0xA000, 0x8000, 0x9000, 0x1000, 0x5000};
	for (int i = 0; i < 8; ++i)
		AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::DecodeHat(i, 0, 7) == directions8[i]);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::DecodeHat(8, 0, 7) == 0);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::DecodeHat(2, 4, 3) == 0);
	return true;
}

bool ATTestAltirraJoystickMacStableIdentityAndPairing(ATPortableTestContext& context) {
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::IsControllerApplicationUsage(0x01, 0x04));
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::IsControllerApplicationUsage(0x01, 0x05));
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::IsControllerApplicationUsage(0x01, 0x08));
	AT_PORTABLE_TEST_ASSERT(context, !ATJoystickMac::IsControllerApplicationUsage(0x01, 0x02)); // mouse collection
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::IncludeHIDControllerDevice(false));
	AT_PORTABLE_TEST_ASSERT(context, !ATJoystickMac::IncludeHIDControllerDevice(true));
	ATInputUnitIdentifier idA {}, idB {}, idC {};
	const std::string slot = ATJoystickMac::MakeGameControllerSlotKey("Vendor", "Extended Gamepad", 2);
	AT_PORTABLE_TEST_ASSERT(context, slot == "gc:Vendor:Extended Gamepad:2");
	ATJoystickMac::SetStableId(idA, slot);
	ATJoystickMac::SetStableId(idB, ATJoystickMac::MakeGameControllerSlotKey("Vendor", "Extended Gamepad", 2));
	ATJoystickMac::SetStableId(idC, ATJoystickMac::MakeGameControllerSlotKey("Vendor", "Extended Gamepad", 3));
	AT_PORTABLE_TEST_ASSERT(context, idA == idB);
	AT_PORTABLE_TEST_ASSERT(context, !(idA == idC));
	const std::string fallbackA = ATJoystickMac::MakeHIDDeviceKey({}, {}, 0x1234, 0x5678, 0, 101, 0);
	const std::string fallbackB = ATJoystickMac::MakeHIDDeviceKey({}, {}, 0x1234, 0x5678, 0, 102, 0);
	const std::string typedUnique = ATJoystickMac::MakeHIDDeviceKey("number:42", {}, 0x1234, 0x5678, 0, 0, 0);
	AT_PORTABLE_TEST_ASSERT(context, fallbackA != fallbackB);
	AT_PORTABLE_TEST_ASSERT(context, typedUnique == ATJoystickMac::MakeHIDDeviceKey("number:42", {}, 0x1234, 0x5678, 0, 0, 0));
	AT_PORTABLE_TEST_ASSERT(context, typedUnique != ATJoystickMac::MakeHIDDeviceKey("number:42", {}, 0x1234, 0x5679, 0, 0, 0));
	const std::vector<std::pair<std::string, int>> candidates = {{"hid:z", 0}, {"hid:a", 1}};
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::ChooseHIDPairCandidate(candidates, "hid:z") == 0);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::ChooseHIDPairCandidate(candidates, {}) == 1);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::ChooseHIDPairCandidate({}, {}) == -1);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::IsGameControllerHIDSibling("Xbox Wireless Controller", "Microsoft", "Xbox Wireless Controller", "Xbox Controller"));
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::IsGameControllerHIDSibling("Wireless Controller", "Sony Interactive Entertainment", "Sony Interactive Entertainment", "DualShock 4"));
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickMac::IsGameControllerHIDSibling("Sony DualShock 4 Gamepad", "Sony", "Other Vendor", "DualShock 4 Gamepad"));
	AT_PORTABLE_TEST_ASSERT(context, !ATJoystickMac::IsGameControllerHIDSibling("Flight Simulator Yoke", "Logitech", "Logitech", "Xbox Controller"));
	AT_PORTABLE_TEST_ASSERT(context, !ATJoystickMac::IsGameControllerHIDSibling("Generic Joystick", "Vendor A", "Vendor B", "Extended Gamepad"));
	return true;
}
