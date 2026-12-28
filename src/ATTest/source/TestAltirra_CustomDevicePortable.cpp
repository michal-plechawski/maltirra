// Functional tests for the portable Custom device implementation.
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <vd2/system/filesys.h>
#include <vd2/system/file.h>
#include <vd2/system/time.h>
#include <cstring>
#include <cstdio>
#include <vd2/system/strutil.h>
#include <cwchar>
#include <vector>
#include <customdevice.h>
#include <devicemanager.h>
#include "simulatorportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefCustom;

namespace {
class CustomDescriptionFile {
public:
	explicit CustomDescriptionFile(const char *text) {
		static uint32 sequence = 0;
		VDStringW leaf;
		leaf.sprintf(L"altirra-custom-device-%u-%llu-%u.atdevice",
			unsigned(VDGetCurrentProcessId()),
			static_cast<unsigned long long>(VDGetCurrentTick64()), ++sequence);
		mPath = VDGetFullPath(leaf.c_str());
		VDFile file(mPath.c_str(), nsVDFile::kWrite | nsVDFile::kCreateAlways);
		file.write(text, static_cast<uint32>(strlen(text)));
	}
	~CustomDescriptionFile() { VDRemoveFile(mPath.c_str()); }
	const VDStringW& Path() const { return mPath; }
private:
	VDStringW mPath;
};

IATDevice *AddCustom(ATSimulatorTest::Machine& machine, const VDStringW& path) {
	ATPropertySet settings;
	settings.SetString("path", path.c_str());
	auto *device = machine.sim->GetDeviceManager()->AddDevice(&g_ATDeviceDefCustom, settings);
	VDStringW error;
	if (device && device->GetErrorStatus(0, error))
		std::fprintf(stderr,"Custom configuration: %s\n",VDTextWToU8(error.c_str(),-1).c_str());
	return device;
}

const char *kBasicDescription =
	"Segment ram: { size: 512, init_pattern: [ 17, 34, 51 ] };\n"
	"MemoryLayer ram_map: { name: \"RAM\", address: $5000, size: $0200, segment: { source: ram, mode: \"rw\" } };\n";
}

bool ATTestAltirraCustomDeviceFactoryAndSettings(ATPortableTestContext& context) {
	CustomDescriptionFile description(kBasicDescription);
	ATSimulatorTest::Machine machine;
	ATPropertySet settings;
	settings.SetString("path", description.Path().c_str());
	settings.SetBool("hotreload", true);
	settings.SetBool("allowunsafe", false);
	IATDevice *device = machine.sim->GetDeviceManager()->AddDevice(&g_ATDeviceDefCustom, settings);
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	ATDeviceInfo info {};
	device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef == &g_ATDeviceDefCustom);
	ATPropertySet actual;
	device->GetSettings(actual);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(actual.GetString("path", L""), description.Path().c_str()));
	AT_PORTABLE_TEST_ASSERT(context, actual.GetBool("hotreload") && !actual.GetBool("allowunsafe"));
	return true;
}

bool ATTestAltirraCustomDeviceSegmentMemoryMapping(ATPortableTestContext& context) {
	CustomDescriptionFile description(kBasicDescription);
	ATSimulatorTest::Machine machine;
	IATDevice *device = AddCustom(machine, description.Path());
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->DebugReadByte(0x5000) == 17);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->DebugReadByte(0x5001) == 34);
	machine.sim->DebugGlobalWriteByte(0x5001, 0xA6);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->DebugReadByte(0x5001) == 0xA6);
	machine.sim->GetDeviceManager()->RemoveDevice(device);
	return true;
}

bool ATTestAltirraCustomDeviceLifecycleEvents(ATPortableTestContext& context) {
	const char *scripted =
		"Segment state: { size: 256, persistence: \"nonvolatile\" };\n"
		"MemoryLayer state_map: { name: \"State\", address: $5200, size: $0100, segment: { source: state, mode: \"rw\" } };\n"
		"event \"init\": function { state.write_byte(0, 49); };\n"
		"event \"cold_reset\": function { state.write_byte(1, 67); };\n"
		"event \"warm_reset\": function { state.write_byte(2, 87); };\n";
	CustomDescriptionFile description(scripted);
	ATSimulatorTest::Machine machine;
	IATDevice *device = AddCustom(machine, description.Path());
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->DebugReadByte(0x5200) == 49);
	device->ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->DebugReadByte(0x5200) == 49 && machine.sim->DebugReadByte(0x5201) == 67);
	device->WarmReset();
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->DebugReadByte(0x5202) == 87);
	machine.sim->GetDeviceManager()->RemoveDevice(device);
	return true;
}

bool ATTestAltirraCustomDeviceFourByteInitialPattern(ATPortableTestContext& context) {
	CustomDescriptionFile description(
		"Segment ram: { size: 256, init_pattern: [ $12, $34, $56, $78 ] };\n"
		"MemoryLayer ram_map: { name: \"Pattern RAM\", address: $5400, size: $0100, segment: { source: ram, mode: \"rw\" } };\n");
	ATSimulatorTest::Machine machine;
	IATDevice *device = AddCustom(machine, description.Path());
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	const uint8 pattern[] = {0x12, 0x34, 0x56, 0x78};
	for (uint32 i = 0; i < 256; ++i)
		AT_PORTABLE_TEST_ASSERT(context, machine.sim->DebugReadByte(0x5400 + i) == pattern[i % 4]);
	machine.sim->DebugGlobalWriteByte(0x54FF, 0);
	device->ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->DebugReadByte(0x54FF) == 0x78);
	return true;
}

bool ATTestAltirraCustomDeviceInvalidConfigRepairAndDetach(ATPortableTestContext& context) {
	CustomDescriptionFile description(
		"Segment broken: { size: 256 };\n"
		"MemoryLayer bad_map: { address: $5001, size: $0100, segment: { source: broken, mode: \"rw\" } };\n");
	ATSimulatorTest::Machine machine;
	IATDevice *device = AddCustom(machine, description.Path());
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	// An invalid description leaves the device present and reports an error.
	VDStringW error;
	AT_PORTABLE_TEST_ASSERT(context, device->GetErrorStatus(0, error) && !error.empty());
	{
		VDFile file(description.Path().c_str(), nsVDFile::kWrite | nsVDFile::kCreateAlways);
		file.write(kBasicDescription, static_cast<uint32>(strlen(kBasicDescription)));
	}
	ATPropertySet settings;
	device->GetSettings(settings);
	settings.SetBool("hotreload", false);
	device->SetSettings(settings);
	settings.SetBool("hotreload", true);
	device->SetSettings(settings);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->DebugReadByte(0x5000) == 17);
	machine.sim->GetDeviceManager()->RemoveDevice(device);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->DebugReadByte(0x5000) != 17);
	return true;
}

bool ATTestAltirraCustomDeviceConsoleTargetsMachine(ATPortableTestContext& context) {
	const char *scripted =
		"event \"init\": function { Console.set_console_button_state(1, 1); };\n";
	CustomDescriptionFile aDescription(scripted), bDescription("option \"name\": \"idle custom\";\n");
	ATSimulatorTest::Machine first, second;
	const uint8 firstBefore = first.sim->GetGTIA().ReadConsoleSwitchInputs();
	const uint8 secondBefore = second.sim->GetGTIA().ReadConsoleSwitchInputs();
	IATDevice *a = AddCustom(first, aDescription.Path());
	IATDevice *b = AddCustom(second, bDescription.Path());
	AT_PORTABLE_TEST_ASSERT(context, a && b);
	// Button 1 is the Start switch; its input is active low.
	AT_PORTABLE_TEST_ASSERT(context, first.sim->GetGTIA().ReadConsoleSwitchInputs() == (firstBefore & ~1));
	AT_PORTABLE_TEST_ASSERT(context, second.sim->GetGTIA().ReadConsoleSwitchInputs() == secondBefore);
	first.sim->GetDeviceManager()->RemoveDevice(a);
	second.sim->GetDeviceManager()->RemoveDevice(b);
	return true;
}

bool ATTestAltirraCustomDeviceDeferredUICommand(ATPortableTestContext& context) {
	CustomDescriptionFile description("Thread worker; function void run_ui() { $emulator.run_command(\"System.ColdReset!\"); } event \"warm_reset\": function { worker.run(run_ui); };\n");
	std::vector<vdfunction<void()>> queued;
	std::string executed; bool quiet=false;
	ATSimulatorTest::Machine machine(nullptr,[&](ATSimulatorHostServices& host) {
		host.mpQueueUICommand=[&](vdfunction<void()> step) { queued.push_back(std::move(step)); };
		host.mpExecuteUICommand=[&](const char *command,bool q) { executed=command; quiet=q; };
	});
	ATPropertySet settings; settings.SetString("path",description.Path().c_str()); settings.SetBool("allowunsafe",true);
	auto *device=machine.sim->GetDeviceManager()->AddDevice(&g_ATDeviceDefCustom,settings);
	VDStringW error;
	AT_PORTABLE_TEST_ASSERT(context, device && !device->GetErrorStatus(0,error));
	device->WarmReset();
	for(unsigned i=0;i<8;++i) ATSCHEDULER_ADVANCE(machine.sim->GetScheduler());
	AT_PORTABLE_TEST_ASSERT(context, queued.size()==1 && executed.empty());
	queued.front()();
	AT_PORTABLE_TEST_ASSERT(context, executed=="System.ColdReset" && quiet);
	return true;
}

bool ATTestAltirraCustomDeviceCancelQueuedUICommand(ATPortableTestContext& context) {
	CustomDescriptionFile description("Thread worker; function void run_ui() { $emulator.run_command(\"System.ColdReset\"); } event \"warm_reset\": function { worker.run(run_ui); };\n");
	std::vector<vdfunction<void()>> queued; unsigned executed=0;
	ATSimulatorTest::Machine machine(nullptr,[&](ATSimulatorHostServices& host) {
		host.mpQueueUICommand=[&](vdfunction<void()> step) { queued.push_back(std::move(step)); };
		host.mpExecuteUICommand=[&](const char *,bool) { ++executed; };
	});
	ATPropertySet settings; settings.SetString("path",description.Path().c_str()); settings.SetBool("allowunsafe",true);
	auto *device=machine.sim->GetDeviceManager()->AddDevice(&g_ATDeviceDefCustom,settings);
	VDStringW error;
	AT_PORTABLE_TEST_ASSERT(context, device && !device->GetErrorStatus(0,error));
	device->WarmReset();
	for(unsigned i=0;i<8;++i) ATSCHEDULER_ADVANCE(machine.sim->GetScheduler());
	AT_PORTABLE_TEST_ASSERT(context, queued.size()==1);
	machine.sim->GetDeviceManager()->RemoveDevice(device);
	queued.front()();
	AT_PORTABLE_TEST_ASSERT(context, executed==0);
	return true;
}

namespace {
struct UICommandFixture {
	std::vector<vdfunction<void()>> queued;
	std::vector<std::pair<std::string,bool>> executed;
	ATSimulatorTest::Machine machine;
	UICommandFixture() : machine(nullptr,[this](ATSimulatorHostServices& host) {
		host.mpQueueUICommand=[this](vdfunction<void()> step) { queued.push_back(std::move(step)); };
		host.mpExecuteUICommand=[this](const char *command,bool quiet) { executed.emplace_back(command,quiet); };
	}) {}
	IATDevice *Add(const CustomDescriptionFile& description) {
		ATPropertySet settings;
		settings.SetString("path",description.Path().c_str()); settings.SetBool("allowunsafe",true);
		return machine.sim->GetDeviceManager()->AddDevice(&g_ATDeviceDefCustom,settings);
	}
	void Advance() { for(unsigned i=0;i<8;++i) ATSCHEDULER_ADVANCE(machine.sim->GetScheduler()); }
};
}

bool ATTestAltirraCustomDeviceIndependentUICommands(ATPortableTestContext& context) {
	CustomDescriptionFile description(
		"Thread first; Thread second;\n"
		"function void run_first() { $emulator.run_command(\"Video.StandardPAL\"); }\n"
		"function void run_second() { $emulator.run_command(\"Video.StandardNTSC!\"); }\n"
		"event \"warm_reset\": function { first.run(run_first); second.run(run_second); };\n");
	UICommandFixture f; auto *device=f.Add(description);
	VDStringW error; AT_PORTABLE_TEST_ASSERT(context, device && !device->GetErrorStatus(0,error));
	device->WarmReset(); f.Advance();
	AT_PORTABLE_TEST_ASSERT(context, f.queued.size()==2 && f.executed.empty());
	f.queued[0](); f.queued[1]();
	AT_PORTABLE_TEST_ASSERT(context, f.executed.size()==2);
	AT_PORTABLE_TEST_ASSERT(context, f.executed[0].first=="Video.StandardPAL" && !f.executed[0].second);
	AT_PORTABLE_TEST_ASSERT(context, f.executed[1].first=="Video.StandardNTSC" && f.executed[1].second);
	return true;
}

bool ATTestAltirraCustomDeviceDuplicateUICommands(ATPortableTestContext& context) {
	CustomDescriptionFile description(
		"Thread first; Thread second;\n"
		"function void run_ui() { $emulator.run_command(\"System.TogglePause\"); }\n"
		"event \"warm_reset\": function { first.run(run_ui); second.run(run_ui); };\n");
	UICommandFixture f; auto *device=f.Add(description);
	VDStringW error; AT_PORTABLE_TEST_ASSERT(context, device && !device->GetErrorStatus(0,error));
	device->WarmReset(); f.Advance();
	AT_PORTABLE_TEST_ASSERT(context, f.queued.size()==2);
	for(auto& step:f.queued) step();
	AT_PORTABLE_TEST_ASSERT(context, f.executed.size()==2);
	AT_PORTABLE_TEST_ASSERT(context, f.executed[0].first=="System.TogglePause" && f.executed[1].first=="System.TogglePause");
	return true;
}

bool ATTestAltirraCustomDeviceCancelOneUICommand(ATPortableTestContext& context) {
	CustomDescriptionFile description(
		"Thread first; Thread second;\n"
		"function void run_first() { $emulator.run_command(\"Video.StandardPAL\"); }\n"
		"function void run_second() { $emulator.run_command(\"Video.StandardNTSC\"); }\n"
		"event \"warm_reset\": function { first.run(run_first); second.run(run_second); };\n"
		"MemoryLayer control: { name: \"Cancel first thread\", address: $D500, size: $100, control: [ "
		"{ address: $D500, mode: \"w\", script: function { first.interrupt(); } } ] };\n");
	UICommandFixture f; auto *device=f.Add(description);
	VDStringW error; AT_PORTABLE_TEST_ASSERT(context, device && !device->GetErrorStatus(0,error));
	device->WarmReset(); f.Advance();
	AT_PORTABLE_TEST_ASSERT(context, f.queued.size()==2);
	f.machine.sim->DebugGlobalWriteByte(0xD500,1);
	for(auto& step:f.queued) step();
	AT_PORTABLE_TEST_ASSERT(context, f.executed.size()==1 && f.executed[0].first=="Video.StandardNTSC");
	return true;
}

bool ATTestAltirraCustomDeviceRestartUICommandThread(ATPortableTestContext& context) {
	CustomDescriptionFile description(
		"Thread worker; function void run_ui() { $emulator.run_command(\"System.TogglePause\"); }\n"
		"event \"warm_reset\": function { worker.run(run_ui); };\n");
	UICommandFixture f; auto *device=f.Add(description);
	VDStringW error; AT_PORTABLE_TEST_ASSERT(context, device && !device->GetErrorStatus(0,error));
	device->WarmReset(); f.Advance();
	device->WarmReset(); f.Advance();
	AT_PORTABLE_TEST_ASSERT(context, f.queued.size()==2);
	f.queued[0]();
	AT_PORTABLE_TEST_ASSERT(context, f.executed.empty());
	f.queued[1]();
	AT_PORTABLE_TEST_ASSERT(context, f.executed.size()==1 && f.executed[0].first=="System.TogglePause");
	return true;
}
