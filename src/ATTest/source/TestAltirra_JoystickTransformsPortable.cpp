// Portable joystick normalization tests based on the Windows controller paths.
#include <at/attest/portabletest.h>
#include <joysticktransform.h>

bool ATTestAltirraJoystickTransformDefaultsAndStick(ATPortableTestContext& context) {
	const ATJoystickTransforms transforms = ATJoystickGetDefaultTransforms();
	AT_PORTABLE_TEST_ASSERT(context, transforms.mStickAnalogDeadZone == 0x2666);
	AT_PORTABLE_TEST_ASSERT(context, transforms.mStickDigitalDeadZone == 0x7333);
	AT_PORTABLE_TEST_ASSERT(context, transforms.mStickAnalogPower == 1.0f);
	AT_PORTABLE_TEST_ASSERT(context, transforms.mTriggerAnalogDeadZone == 0x0CCC);
	AT_PORTABLE_TEST_ASSERT(context, transforms.mTriggerDigitalDeadZone == 0x3333);
	AT_PORTABLE_TEST_ASSERT(context, transforms.mTriggerAnalogPower == 1.0f);

	sint32 axis[2] = { 7, 9 };
	ATJoystickTransformStick(axis, 0, 0, transforms, false);
	AT_PORTABLE_TEST_ASSERT(context, axis[0] == 0 && axis[1] == 0);
	ATJoystickTransformStick(axis, 32768, 0, transforms, false);
	AT_PORTABLE_TEST_ASSERT(context, axis[0] == 26986 && axis[1] == 0);
	ATJoystickTransformStick(axis, 32768, -32768, transforms, false);
	AT_PORTABLE_TEST_ASSERT(context, axis[0] > 0 && axis[1] < 0 && axis[0] == -axis[1]);

	ATJoystickTransforms noDeadZone = transforms;
	noDeadZone.mStickAnalogDeadZone = 0;
	noDeadZone.mStickAnalogPower = 2.0f;
	ATJoystickTransformStick(axis, 32768, 0, noDeadZone, false);
	AT_PORTABLE_TEST_ASSERT(context, axis[0] == 16384 && axis[1] == 0);
	noDeadZone.mStickAnalogPower = 1.0f;
	ATJoystickTransformStick(axis, 100000, -100000, noDeadZone, false);
	AT_PORTABLE_TEST_ASSERT(context, axis[0] == 100000 && axis[1] == -100000);
	ATJoystickTransformStick(axis, 100000, -100000, noDeadZone, true);
	AT_PORTABLE_TEST_ASSERT(context, axis[0] == 65536 && axis[1] == -65536);

	noDeadZone.mStickAnalogDeadZone = 65536;
	ATJoystickTransformStick(axis, 65536, 0, noDeadZone, false);
	AT_PORTABLE_TEST_ASSERT(context, axis[0] == 0 && axis[1] == 0);
	return true;
}

bool ATTestAltirraJoystickTransformTriggers(ATPortableTestContext& context) {
	const ATJoystickTransforms transforms = ATJoystickGetDefaultTransforms();
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickTransformSignedTrigger(0, transforms) == 0);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickTransformSignedTrigger(32768, transforms) == 31044);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickTransformSignedTrigger(-32768, transforms) == -31044);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickTransformSignedTrigger(0x0CCC, transforms) == 0);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickTransformUnsignedTrigger(0, transforms) == 0);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickTransformUnsignedTrigger(12, transforms) == 0);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickTransformUnsignedTrigger(13, transforms) > 0);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickTransformUnsignedTrigger(128, transforms) == 31179);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickTransformUnsignedTrigger(255, transforms) == 65536);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickTransformUnsignedAxis(0, transforms) == 0);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickTransformUnsignedAxis(0x0CCC, transforms) == 0);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickTransformUnsignedAxis(32768, transforms) == 31044);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickTransformUnsignedAxis(65536, transforms) == 65536);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickTransformUnsignedAxis(70000, transforms) == 65536);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickTransformUnsignedAxis(-1, transforms) == 0);
	ATJoystickTransforms squared = transforms;
	squared.mTriggerAnalogDeadZone = 0;
	squared.mTriggerAnalogPower = 2.0f;
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickTransformSignedTrigger(32768, squared) == 16384);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickTransformUnsignedTrigger(128, squared) == 16513);

	ATJoystickTransforms fullDeadZone = transforms;
	fullDeadZone.mTriggerAnalogDeadZone = 65536;
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickTransformSignedTrigger(65536, fullDeadZone) == 0);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickTransformUnsignedTrigger(255, fullDeadZone) == 0);
	return true;
}

bool ATTestAltirraJoystickTransformDirections(ATPortableTestContext& context) {
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickConvertAnalogToDirectionMask(0, 0, 100) == 0);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickConvertAnalogToDirectionMask(-100, 0, 100) == 1);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickConvertAnalogToDirectionMask(100, 0, 100) == 2);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickConvertAnalogToDirectionMask(0, 100, 100) == 4);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickConvertAnalogToDirectionMask(0, -100, 100) == 8);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickConvertAnalogToDirectionMask(99, 0, 100) == 0);
	// 22.5 degrees is a strict cutoff: at y/x ~= tan(22.5), both directions
	// are active; just below it only the horizontal direction is active.
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickConvertAnalogToDirectionMask(100, 41, 0) == 2);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickConvertAnalogToDirectionMask(100, 42, 0) == 6);
	AT_PORTABLE_TEST_ASSERT(context, ATJoystickConvertAnalogToDirectionMask(-100, -43, 0) == 9);
	return true;
}
