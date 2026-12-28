// Shared device registration and descriptions used by native frontends.
#ifndef f_AT_DEVICECATALOG_H
#define f_AT_DEVICECATALOG_H
#include <initializer_list>
#include <vd2/system/vdstl_span.h>
class ATDeviceManager;
struct ATDeviceDefinition;

struct ATDeviceCatalogEntry {
	const char *mpTag;
	const wchar_t *mpText;
	const wchar_t *mpHelpText;
};
struct ATDeviceCatalogCategory {
	const wchar_t *mpText;
	const char *mpTag;
	std::initializer_list<ATDeviceCatalogEntry> mDevices;
};
vdspan<const ATDeviceDefinition *const> ATGetDeviceCatalogDefinitions();
vdspan<const ATDeviceCatalogCategory> ATGetDeviceCatalogCategories();
void ATRegisterDeviceDefinitions(ATDeviceManager& manager);
#endif
