// Altirra portable ATR8000 configuration tests.
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <uiconfgeneric.h>
#include <cstdio>
#include <cstdint>
#include <cwchar>
#include "genericconfigportablefixture.h"

using namespace ATGenericConfigTest;

bool ATTestAltirraATR8000ConfigDefaultsAndDrives(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevATR8000);
	AT_PORTABLE_TEST_ASSERT(context, view.fields.size() == 6);
	const sint32 defaults[] = {1, 0, 0, 0};
	const wchar_t *const labels[] = {L"None", L"5.25\"", L"8\""};
	for (unsigned i = 0; i < 4; ++i) {
		char tag[16];
		snprintf(tag, sizeof tag, "drivetype%u", i);
		const auto& drive = view.Find<IntDropField>(tag);
		AT_PORTABLE_TEST_ASSERT(context, drive.defaultValue == defaults[i] && drive.choices.size() == 3);
		for (unsigned j = 0; j < 3; ++j)
			AT_PORTABLE_TEST_ASSERT(context, drive.choices[j].first == (sint32)j && drive.choices[j].second == labels[j]);
	}
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("signal1").defaultValue == 0);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("signal2").defaultValue == 0);

	ATPropertySet properties;
	properties.SetString("unrelated", L"preserved");
	view.Read(properties);
	for (unsigned i = 0; i < 4; ++i) {
		char tag[16];
		snprintf(tag, sizeof tag, "drivetype%u", i);
		AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>(tag).GetValue() == defaults[i]);
	}
	view.Write(properties);
	for (unsigned i = 0; i < 4; ++i) {
		char tag[16]; uint32 value = 99;
		snprintf(tag, sizeof tag, "drivetype%u", i);
		AT_PORTABLE_TEST_ASSERT(context, properties.TryGetUint32(tag, value) && value == (uint32)defaults[i]);
	}
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(properties.GetString("signal1"), L"rts"));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(properties.GetString("signal2"), L"cts"));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(properties.GetString("unrelated"), L"preserved"));

	properties.SetUint32("drivetype0", 99);
	properties.SetUint32("drivetype1", UINT32_MAX);
	properties.SetUint32("drivetype2", 3);
	properties.SetUint32("drivetype3", 2);
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("drivetype0").GetValue() == 1);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("drivetype1").GetValue() == 0);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("drivetype2").GetValue() == 0);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("drivetype3").GetValue() == 2);
	return true;
}

bool ATTestAltirraATR8000ConfigSignalBindings(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevATR8000);
	ATPropertySet properties;
	properties.SetString("signal1", L"dtr");
	properties.SetString("signal2", L"srts");
	properties.SetUint32("drivetype0", 2);
	properties.SetString("unrelated", L"keep me");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("signal1").GetValue() == 1);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("signal2").GetValue() == 3);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("drivetype0").GetValue() == 2);
	view.Find<IntDropField>("signal1").SetValue(0);
	view.Find<IntDropField>("signal2").SetValue(2);
	view.Find<IntDropField>("drivetype0").SetValue(1);
	view.Write(properties);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(properties.GetString("signal1"), L"rts"));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(properties.GetString("signal2"), L"cd"));
	uint32 driveType = 0;
	AT_PORTABLE_TEST_ASSERT(context, properties.TryGetUint32("drivetype0", driveType) && driveType == 1);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(properties.GetString("unrelated"), L"keep me"));

	properties.SetString("signal1", L"unknown");
	properties.SetString("signal2", L"unknown");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("signal1").GetValue() == 0);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("signal2").GetValue() == 0);
	return true;
}
