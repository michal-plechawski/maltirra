// Functional contracts for the shared device registration and descriptions.
#include <devicecatalog.h>
#include <devicemanager.h>
#include <at/attest/portabletest.h>
#include <cstring>
#include <set>
#include <string>

bool ATTestAltirraDeviceCatalogDefinitions(ATPortableTestContext& context) {
	ATDeviceManager manager;
	manager.Init();
	ATRegisterDeviceDefinitions(manager);
	const auto definitions=ATGetDeviceCatalogDefinitions();
	AT_PORTABLE_TEST_ASSERT(context, definitions.size()==113);
	std::set<std::string> tags;
	for(const auto *definition:definitions) {
		AT_PORTABLE_TEST_ASSERT(context, definition && definition->mpTag && *definition->mpTag);
		AT_PORTABLE_TEST_ASSERT(context, definition->mpName && *definition->mpName && definition->mpFactoryFn);
		AT_PORTABLE_TEST_ASSERT(context, tags.insert(definition->mpTag).second);
		AT_PORTABLE_TEST_ASSERT(context, manager.GetDeviceDefinition(definition->mpTag)==definition);
	}
	return true;
}

bool ATTestAltirraDeviceCatalogDescriptions(ATPortableTestContext& context) {
	ATDeviceManager manager;
	manager.Init(); ATRegisterDeviceDefinitions(manager);
	std::set<std::wstring> categories;
	unsigned entries=0;
	for(const auto& category:ATGetDeviceCatalogCategories()) {
		AT_PORTABLE_TEST_ASSERT(context, category.mpTag && category.mpText && *category.mpText);
		// Several sections can use the same bus (for example, both SIO sections).
		AT_PORTABLE_TEST_ASSERT(context, categories.insert(category.mpText).second);
		AT_PORTABLE_TEST_ASSERT(context, category.mDevices.size()>0);
		std::set<std::string> tags;
		for(const auto& entry:category.mDevices) {
			AT_PORTABLE_TEST_ASSERT(context, entry.mpTag && *entry.mpTag && tags.insert(entry.mpTag).second);
			AT_PORTABLE_TEST_ASSERT(context, entry.mpText && *entry.mpText && entry.mpHelpText && *entry.mpHelpText);
			AT_PORTABLE_TEST_ASSERT(context, manager.GetDeviceDefinition(entry.mpTag)!=nullptr);
			++entries;
		}
	}
	AT_PORTABLE_TEST_ASSERT(context, categories.size()>5 && entries>80);
	return true;
}

bool ATTestAltirraDeviceCatalogRegistration(ATPortableTestContext& context) {
	ATDeviceManager manager;
	manager.Init();
	ATRegisterDeviceDefinitions(manager);
	const auto *serial=manager.GetDeviceDefinition("pipeserial");
	AT_PORTABLE_TEST_ASSERT(context, serial && manager.GetDeviceDefinition("custom") && manager.GetDeviceDefinition("browser"));
	ATRegisterDeviceDefinitions(manager);
	AT_PORTABLE_TEST_ASSERT(context, manager.GetDeviceDefinition("pipeserial")==serial);
	AT_PORTABLE_TEST_ASSERT(context, manager.GetDeviceConfigureFn("pipeserial")==nullptr);
	AT_PORTABLE_TEST_ASSERT(context, manager.GetDeviceCount()==0);
	return true;
}
