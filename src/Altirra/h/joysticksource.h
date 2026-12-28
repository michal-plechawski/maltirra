// Altirra - host controller samples and portable joystick manager.
#ifndef f_AT_JOYSTICKSOURCE_H
#define f_AT_JOYSTICKSOURCE_H

#include <inputmanager.h>
#include <joystick.h>
#include <array>
#include <memory>
#include <vector>

// Host axes are X/Y/Z/Rx/Ry/Rz in signed 16.16 units, with Y down-positive.
// A trigger selected by mUnsignedTriggerMask instead spans 0..65536 (Z/Rz).
// Host adapters provide stable identities and one sample per physical device.
struct ATJoystickDeviceState {
	ATInputUnitIdentifier mId {};
	VDStringW mName;
	std::array<sint32,6> mAxes {};
	uint32 mButtons = 0;
	uint32 mPOVButtons = 0; // Bits 12..15: left/right/up/down.
	uint8 mUnsignedTriggerMask = 0; // Bit 0 selects Z, bit 1 selects Rz.
	bool mbStandardGamepad = false;
};

class IATJoystickSource {
public:
	virtual ~IATJoystickSource() = default;
	virtual bool Init() = 0;
	virtual void Shutdown() = 0;
	virtual void RescanForDevices() = 0;
	// A successful poll replaces the complete connected-device snapshot. A
	// transient read failure leaves the prior snapshot active until the next poll.
	virtual bool Poll(std::vector<ATJoystickDeviceState>& devices) = 0;
};

// Takes ownership of the source; the returned manager follows the existing
// IATJoystickManager ownership contract (the simulator owns an installed one).
IATJoystickManager *ATCreateJoystickManagerWithSource(std::unique_ptr<IATJoystickSource> source);

#endif
