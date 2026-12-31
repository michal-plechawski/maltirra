#include <application_macos.h>
#include <devicecatalog.h>
#include <devicemanager.h>
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>

bool ATTestAltirraDevicesApplicationMacCatalogAndLifecycle(ATPortableTestContext& context) {
	@autoreleasepool {
		struct Registry {
			IVDRegistryProvider *previous=VDGetRegistryProvider();
			VDRegistryProviderMemory provider;
			Registry() { VDSetRegistryProvider(&provider); }
			~Registry() { VDSetRegistryProvider(previous); }
		} registry;
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible=false; options.runTimer=false; options.persistPreferences=false;
		options.muted=true; options.allowFilePanels=false;
		auto app=ATCreateMacApplication(); app->Create(options);
		auto& manager=*app->GetSimulator().GetDeviceManager();
		for(const auto *definition:ATGetDeviceCatalogDefinitions())
			AT_PORTABLE_TEST_ASSERT(context, manager.GetDeviceDefinition(definition->mpTag)==definition);
		vdrefptr<ATMacDevicesUI> devices(&app->GetDevicesUI());
		app->ShowDevices();
		AT_PORTABLE_TEST_ASSERT(context, devices->IsVisible());
		auto clock=devices->AddDevice("rtime8",ATPropertySet());
		AT_PORTABLE_TEST_ASSERT(context, clock && manager.GetDeviceByTag("rtime8")==clock.get());
		devices->RemoveDevice(*clock);
		AT_PORTABLE_TEST_ASSERT(context, !manager.GetDeviceByTag("rtime8"));
		app->Destroy();
		AT_PORTABLE_TEST_ASSERT(context, !devices->IsVisible());
	}
	return true;
}
