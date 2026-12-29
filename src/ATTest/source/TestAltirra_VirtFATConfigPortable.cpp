#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <uiconfgeneric.h>
#include <cstring>
#include <cwchar>
#include <stdexcept>
#include "genericconfigportablefixture.h"

using namespace ATGenericConfigTest;

namespace {
bool HasPathProperty(const ATPropertySet& properties, ATPropertyType type = kATPropertyType_None) {
	bool found = false;
	properties.EnumProperties([&](const char *name, const ATPropertyValue& value) {
		if (!std::strcmp(name, "path"))
			found = type == kATPropertyType_None || value.mType == type;
	});
	return found;
}
}

bool ATTestAltirraVirtFATConfigDirectoryAndRequiredPath(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevHDVirtFAT32);
	AT_PORTABLE_TEST_ASSERT(context, view.fields.size() == 1);
	auto& path = view.Find<PathField>("path");
	AT_PORTABLE_TEST_ASSERT(context, path.required && path.directory && !path.save && !path.image);
	AT_PORTABLE_TEST_ASSERT(context, path.label == L"&Path");
	AT_PORTABLE_TEST_ASSERT(context, path.browseKey == 0x76666174 && path.browseCaption == L"Select path to map");

	ATPropertySet properties;
	properties.SetString("unrelated", L"preserved");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, path.value.empty());
	bool rejected = false;
	try { view.Write(properties); }
	catch (const std::invalid_argument&) { rejected = true; }
	AT_PORTABLE_TEST_ASSERT(context, rejected && !HasPathProperty(properties));
	AT_PORTABLE_TEST_ASSERT(context, !std::wcscmp(properties.GetString("unrelated"), L"preserved"));

	const wchar_t *const original = L"/tmp/Altirra źródło 🚀";
	const wchar_t *const replacement = L"/tmp/Altirra nowy katalog 🕹";
	properties.SetString("path", original);
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, path.value == original);
	path.SetValueImpl(replacement);
	ATPropertySet changed = properties;
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context, HasPathProperty(changed, kATPropertyType_String16));
	AT_PORTABLE_TEST_ASSERT(context, !std::wcscmp(changed.GetString("path"), replacement));
	AT_PORTABLE_TEST_ASSERT(context, !std::wcscmp(properties.GetString("path"), original));
	AT_PORTABLE_TEST_ASSERT(context, !std::wcscmp(changed.GetString("unrelated"), L"preserved"));
	view.Read(changed);
	AT_PORTABLE_TEST_ASSERT(context, path.value == replacement);

	path.SetValueImpl(L"");
	rejected = false;
	try { view.Write(changed); }
	catch (const std::invalid_argument&) { rejected = true; }
	AT_PORTABLE_TEST_ASSERT(context, rejected && !std::wcscmp(changed.GetString("path"), replacement));
	return true;
}
