// Functional tests for scripted Custom device hardware mappings.
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <vd2/system/file.h>
#include <vd2/system/filesys.h>
#include <vd2/system/time.h>
#include <cstring>
#include <customdevice.h>
#include <devicemanager.h>
#include "simulatorportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefCustom;

namespace {
class HardwareDescriptionFile {
public:
	explicit HardwareDescriptionFile(const char *text) {
		static uint32 sequence = 0;
		VDStringW leaf;
		leaf.sprintf(L"altirra-custom-hardware-%u-%llu-%u.atdevice",
			unsigned(VDGetCurrentProcessId()),
			static_cast<unsigned long long>(VDGetCurrentTick64()), ++sequence);
		mPath = VDGetFullPath(leaf.c_str());
		VDFile file(mPath.c_str(), nsVDFile::kWrite | nsVDFile::kCreateAlways);
		file.write(text, static_cast<uint32>(strlen(text)));
	}
	~HardwareDescriptionFile() { VDRemoveFile(mPath.c_str()); }
	const VDStringW& Path() const { return mPath; }
private:
	VDStringW mPath;
};

IATDevice *AddCustom(ATSimulatorTest::Machine& machine, const VDStringW& path) {
	ATPropertySet settings;
	settings.SetString("path", path.c_str());
	return machine.sim->GetDeviceManager()->AddDevice(&g_ATDeviceDefCustom, settings);
}
}

bool ATTestAltirraCustomHardwareScriptedRegisters(ATPortableTestContext& context) {
	const char *descriptionText =
		"int latch;\n"
		"int variable_register;\n"
		"MemoryLayer registers: {\n"
		" name: \"Custom scripted registers\", address: $D500, size: $0100,\n"
		" control: [\n"
		"  { address: $D500, mode: \"w\", script: function { latch = $value; } },\n"
		"  { address: $D501, mode: \"r\", script: function { return latch ^ 90; } },\n"
		"  { address: $D502, mode: \"r\", data: [ 195 ] },\n"
		"  { address: $D510, mode: \"rw\", variable: \"variable_register\" }\n"
		" ]\n"
		"};\n";
	HardwareDescriptionFile description(descriptionText);
	ATSimulatorTest::Machine machine;
	IATDevice *device = AddCustom(machine, description.Path());
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->DebugReadByte(0xD501) == 90);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->DebugReadByte(0xD502) == 195);
	machine.sim->DebugGlobalWriteByte(0xD500, 0x3C);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->DebugReadByte(0xD501) == (0x3C ^ 90));
	machine.sim->DebugGlobalWriteByte(0xD510, 0xA7);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->DebugReadByte(0xD510) == 0xA7);
	machine.sim->GetDeviceManager()->RemoveDevice(device);
	return true;
}

bool ATTestAltirraCustomHardwareVBlankCallback(ATPortableTestContext& context) {
	const char *descriptionText =
		"Segment vblank_count: { size: 256, persistence: \"nonvolatile\" };\n"
		"MemoryLayer counter_map: { name: \"VBLANK counter\", address: $5300, size: $0100, "
		"segment: { source: vblank_count, mode: \"rw\" } };\n"
		"event \"vblank\": function { vblank_count.write_byte(0, vblank_count.read_byte(0) + 1); };\n";
	HardwareDescriptionFile description(descriptionText);
	ATSimulatorTest::Machine machine;
	machine.Boot();
	IATDevice *device = AddCustom(machine, description.Path());
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	AT_PORTABLE_TEST_ASSERT(context, machine.Frames(2));
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->DebugReadByte(0x5300) >= 1);
	machine.sim->GetDeviceManager()->RemoveDevice(device);
	return true;
}
