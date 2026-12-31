#include <application_macos.h>
#include <commands_macos.h>
#include <at/attest/portabletest.h>
#include <vd2/system/error.h>
#include <vd2/system/registrymemory.h>

namespace {
struct Fixture {
	IVDRegistryProvider *previous = VDGetRegistryProvider();
	VDStringA previousKey { VDRegistryAppKey::getDefaultKey() };
	VDRegistryProviderMemory registry;
	vdrefptr<ATMacApplication> app = ATCreateMacApplication();
	Fixture() { VDSetRegistryProvider(&registry); VDRegistryAppKey::setDefaultKey("NativeUICommandTests"); }
	~Fixture() { if (app) app->Destroy(); VDRegistryAppKey::setDefaultKey(previousKey.c_str()); VDSetRegistryProvider(previous); }
	void Create() {
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible = false; options.runTimer = false; options.persistPreferences = false;
		options.muted = true; options.allowFilePanels = false;
		app->Create(options);
	}
};
}

bool ATTestAltirraUICommandsMacMachineState(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(); auto& sim = f.app->GetSimulator();
		ATExecuteMacUICommand(*f.app, "System.ToggleBASIC", true);
		AT_PORTABLE_TEST_ASSERT(context, !sim.IsBASICEnabled());
		ATExecuteMacUICommand(*f.app, "System.ToggleBASIC", true);
		AT_PORTABLE_TEST_ASSERT(context, sim.IsBASICEnabled());
		ATExecuteMacUICommand(*f.app, "Video.StandardPAL", true);
		AT_PORTABLE_TEST_ASSERT(context, sim.IsVideo50Hz());
		ATExecuteMacUICommand(*f.app, "Video.StandardNTSC", true);
		AT_PORTABLE_TEST_ASSERT(context, !sim.IsVideo50Hz());
		const bool monitor = sim.IsAudioMonitorEnabled();
		ATExecuteMacUICommand(*f.app, "Audio.ToggleMonitor", true);
		AT_PORTABLE_TEST_ASSERT(context, sim.IsAudioMonitorEnabled() != monitor);
		ATExecuteMacUICommand(*f.app, "Audio.ToggleMonitor", true);
		AT_PORTABLE_TEST_ASSERT(context, sim.IsAudioMonitorEnabled() == monitor);
		ATExecuteMacUICommand(*f.app, "Debug.ToggleDebugger", true);
		AT_PORTABLE_TEST_ASSERT(context, f.app->GetDebuggerUI().IsVisible());
		ATExecuteMacUICommand(*f.app, "Debug.ToggleDebugger", true);
		AT_PORTABLE_TEST_ASSERT(context, !f.app->GetDebuggerUI().IsVisible());
		return true;
	}
}

bool ATTestAltirraUICommandsMacPauseResetAndArguments(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(); auto& sim = f.app->GetSimulator();
		ATExecuteMacUICommand(*f.app, "System.TogglePause", true);
		AT_PORTABLE_TEST_ASSERT(context, !sim.IsRunning());
		ATExecuteMacUICommand(*f.app, "System.TogglePause", true);
		AT_PORTABLE_TEST_ASSERT(context, sim.IsRunning());
		ATExecuteMacUICommand(*f.app, "System.WarmReset", true);
		ATExecuteMacUICommand(*f.app, "System.ColdReset", true);
		bool rejected = false;
		try { ATExecuteMacUICommand(*f.app, "System.WarmReset now", true); }
		catch (const MyError&) { rejected = true; }
		AT_PORTABLE_TEST_ASSERT(context, rejected);
		rejected = false;
		try { ATExecuteMacUICommand(*f.app, "Custom.NotACommand", true); }
		catch (const MyError&) { rejected = true; }
		AT_PORTABLE_TEST_ASSERT(context, rejected);
		return true;
	}
}
