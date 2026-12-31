#include <application_macos.h>
#include <devicemanager.h>
#include <at/attest/portabletest.h>
#include <vd2/system/file.h>
#include <vd2/system/filesys.h>
#include <vd2/system/time.h>
#include <cstring>
#include <chrono>
#include <thread>

namespace {
class Description {
public:
	explicit Description(const char *text) {
		VDStringW leaf;
		leaf.sprintf(L"altirra-native-custom-%u-%llu.atdevice",unsigned(VDGetCurrentProcessId()),(unsigned long long)VDGetCurrentTick64());
		path=VDGetFullPath(leaf.c_str());
		VDFile file(path.c_str(),nsVDFile::kWrite|nsVDFile::kCreateAlways); file.write(text,(long)strlen(text));
	}
	~Description() { VDRemoveFile(path.c_str()); }
	VDStringW path;
};
ATMacApplicationOptions Options() {
	ATMacApplicationOptions options; options.observeApplicationActivity=false; options.visible=false; options.runTimer=false;
	options.persistPreferences=false; options.muted=true; options.allowFilePanels=false; return options;
}
}

bool ATTestAltirraCustomDeviceMacAttach(ATPortableTestContext& context) {
	@autoreleasepool {
		Description description("Segment ram: { size: 256, init_pattern: [ $6B ] };\nMemoryLayer layer: { name: \"Custom RAM\", address: $5000, size: $100, segment: { source: ram, mode: \"rw\" } };\n");
		auto app=ATCreateMacApplication(); app->Create(Options());
		AT_PORTABLE_TEST_ASSERT(context, app->GetCustomDeviceCount()==0);
		app->AddCustomDevice(description.path.c_str());
		AT_PORTABLE_TEST_ASSERT(context, app->GetCustomDeviceCount()==1 && app->GetSimulator().DebugReadByte(0x5000)==0x6B);
		app->GetSimulator().DebugGlobalWriteByte(0x5000,0x37);
		AT_PORTABLE_TEST_ASSERT(context, app->GetSimulator().DebugReadByte(0x5000)==0x37);
		app->RemoveCustomDevices();
		AT_PORTABLE_TEST_ASSERT(context, app->GetCustomDeviceCount()==0 && app->GetSimulator().DebugReadByte(0x5000)!=0x37);
		app->Destroy();
	}
	return true;
}

bool ATTestAltirraCustomDeviceMacUICommand(ATPortableTestContext& context) {
	@autoreleasepool {
		Description description("Thread worker; function void run_ui() { $emulator.run_command(\"System.ToggleBASIC!\"); } event \"warm_reset\": function { worker.run(run_ui); };\n");
		auto app=ATCreateMacApplication(); app->Create(Options());
		app->AddCustomDevice(description.path.c_str(),false,true);
		auto *device=app->GetSimulator().GetDeviceManager()->GetDeviceByTag("custom");
		VDStringW error;
		AT_PORTABLE_TEST_ASSERT(context, device && !device->GetErrorStatus(0,error));
		const bool before=app->GetSimulator().IsBASICEnabled();
		device->WarmReset();
		for(unsigned i=0;i<8;++i) ATSCHEDULER_ADVANCE(app->GetSimulator().GetScheduler());
		AT_PORTABLE_TEST_ASSERT(context, app->GetSimulator().IsBASICEnabled()==before);
		const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(3);
		while(app->GetSimulator().IsBASICEnabled()==before && std::chrono::steady_clock::now()<deadline) {
			ATPortableTestPumpMessages(); std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		AT_PORTABLE_TEST_ASSERT(context, app->GetSimulator().IsBASICEnabled()!=before);
		app->Destroy();
	}
	return true;
}

bool ATTestAltirraCustomDeviceMacCancelAfterClose(ATPortableTestContext& context) {
	@autoreleasepool {
		Description description("Thread worker; function void run_ui() { $emulator.run_command(\"System.ToggleBASIC!\"); } event \"warm_reset\": function { worker.run(run_ui); };\n");
		auto app=ATCreateMacApplication(); app->Create(Options());
		app->AddCustomDevice(description.path.c_str(),false,true);
		auto *device=app->GetSimulator().GetDeviceManager()->GetDeviceByTag("custom");
		VDStringW error;
		AT_PORTABLE_TEST_ASSERT(context, device && !device->GetErrorStatus(0,error));
		device->WarmReset();
		for(unsigned i=0;i<8;++i) ATSCHEDULER_ADVANCE(app->GetSimulator().GetScheduler());
		app->Destroy(); app=nullptr;
		for(unsigned i=0;i<5;++i) ATPortableTestPumpMessages();
	}
	return true;
}
