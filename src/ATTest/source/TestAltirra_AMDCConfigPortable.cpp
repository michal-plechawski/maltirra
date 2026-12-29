#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <uiconfgeneric.h>
#include <cstring>
#include <cwchar>
#include "genericconfigportablefixture.h"

using namespace ATGenericConfigTest;

static bool ATTestAMDCPropertyHasType(const ATPropertySet& props, const char *target, ATPropertyType type) {
	bool found = false;
	props.EnumProperties([&](const char *name, const ATPropertyValue& value) {
		if (!strcmp(name, target))
			found = value.mType == type;
	});
	return found;
}

static bool ATTestAMDCPropertyExists(const ATPropertySet& props, const char *target) {
	bool found = false;
	props.EnumProperties([&](const char *name, const ATPropertyValue&) {
		if (!strcmp(name, target))
			found = true;
	});
	return found;
}

static BoolField& ATTestAMDCCheckbox(HeadlessView& view, const wchar_t *text) {
	for (auto& field : view.fields) {
		if (field->kind == Field::Kind::Bool) {
			auto& checkbox = static_cast<BoolField&>(*field);
			if (checkbox.text == text)
				return checkbox;
		}
	}
	throw std::runtime_error("Missing AMDC checkbox");
}

bool ATTestAltirraAMDCConfigDefaultsAndSwitches(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevAMDC);
	AT_PORTABLE_TEST_ASSERT(context, view.fields.size() == 11);

	auto& id = view.Find<IntDropField>("switches");
	auto& ext0 = view.Find<IntDropField>("extdrive0");
	auto& ext1 = view.Find<IntDropField>("extdrive1");
	auto& drive2 = ATTestAMDCCheckbox(view, L"Enable (AMDC-II)");
	AT_PORTABLE_TEST_ASSERT(context, id.defaultValue == 0 && id.choices.size() == 4);
	AT_PORTABLE_TEST_ASSERT(context, ext0.defaultValue == 0 && ext1.defaultValue == 0);
	AT_PORTABLE_TEST_ASSERT(context, ext0.choices.size() == 3 && ext1.choices.size() == 3);
	for (sint32 i = 0; i < 4; ++i)
		AT_PORTABLE_TEST_ASSERT(context, id.choices[(size_t)i].first == i);
	for (sint32 i = 0; i < 3; ++i)
		AT_PORTABLE_TEST_ASSERT(context, ext0.choices[(size_t)i].first == i && ext1.choices[(size_t)i].first == i);
	AT_PORTABLE_TEST_ASSERT(context, drive2.defaultValue == false);
	AT_PORTABLE_TEST_ASSERT(context, drive2.label == L"Internal drive 2");
	AT_PORTABLE_TEST_ASSERT(context, drive2.help.find(L"drive 1 is always present") != std::wstring::npos);

	const wchar_t *const switchLabels[] = {
		L"SW1: Default to SD", L"SW2: Default to SD", L"SW3: Default to SD", L"SW4: Default to SD",
		L"SW7: Assign drive IDs to internal drives first", L"SW8: DOS 3.0 1050 compatibility mode",
		L"Diagnostic test jumper enabled"
	};
	const uint32 switchBits[] = { 0x01, 0x02, 0x04, 0x08, 0x40, 0x80, 0x100 };
	for (size_t i = 0; i < vdcountof(switchLabels); ++i) {
		auto& checkbox = ATTestAMDCCheckbox(view, switchLabels[i]);
		AT_PORTABLE_TEST_ASSERT(context, checkbox.defaultValue == (switchBits[i] == 0x40));
	}

	ATPropertySet properties;
	properties.SetString("unrelated", L"preserved");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, id.GetValue() == 0 && drive2.GetValue() == false);
	AT_PORTABLE_TEST_ASSERT(context, ext0.GetValue() == 0 && ext1.GetValue() == 0);
	for (size_t i = 0; i < vdcountof(switchLabels); ++i)
		AT_PORTABLE_TEST_ASSERT(context, ATTestAMDCCheckbox(view, switchLabels[i]).GetValue() == (switchBits[i] == 0x40));

	view.Write(properties);
	AT_PORTABLE_TEST_ASSERT(context, properties.GetUint32("switches") == 0x40);
	AT_PORTABLE_TEST_ASSERT(context, properties.GetUint32("extdrive0") == 0 && properties.GetUint32("extdrive1") == 0);
	AT_PORTABLE_TEST_ASSERT(context, !properties.GetBool("drive2", false));
	AT_PORTABLE_TEST_ASSERT(context, !ATTestAMDCPropertyExists(properties, "drive2"));
	AT_PORTABLE_TEST_ASSERT(context, ATTestAMDCPropertyHasType(properties, "switches", kATPropertyType_Uint32));
	AT_PORTABLE_TEST_ASSERT(context, ATTestAMDCPropertyHasType(properties, "extdrive0", kATPropertyType_Uint32));
	AT_PORTABLE_TEST_ASSERT(context, ATTestAMDCPropertyHasType(properties, "extdrive1", kATPropertyType_Uint32));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(properties.GetString("unrelated"), L"preserved"));
	return true;
}

bool ATTestAltirraAMDCConfigBindingsAndNormalization(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevAMDC);

	const wchar_t *const switchLabels[] = {
		L"SW1: Default to SD", L"SW2: Default to SD", L"SW3: Default to SD", L"SW4: Default to SD",
		L"SW7: Assign drive IDs to internal drives first", L"SW8: DOS 3.0 1050 compatibility mode",
		L"Diagnostic test jumper enabled"
	};
	const uint32 switchBits[] = { 0x01, 0x02, 0x04, 0x08, 0x40, 0x80, 0x100 };
	for (uint32 bit : switchBits) {
		ATPropertySet oneBit;
		oneBit.SetUint32("switches", bit);
		view.Read(oneBit);
		for (size_t i = 0; i < vdcountof(switchLabels); ++i)
			AT_PORTABLE_TEST_ASSERT(context, ATTestAMDCCheckbox(view, switchLabels[i]).GetValue() == (bit == switchBits[i]));
		AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("switches").GetValue() == ((bit >> 4) & 3));
	}

	ATPropertySet topBits;
	topBits.SetUint32("switches", 0xFFFFFFFF);
	topBits.SetUint32("extdrive0", 99);
	topBits.SetUint32("extdrive1", 3);
	topBits.SetString("unrelated", L"still here");
	view.Read(topBits);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("switches").GetValue() == 3);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("extdrive0").GetValue() == 0);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("extdrive1").GetValue() == 0);
	ATPropertySet validDriveTypes;
	validDriveTypes.SetUint32("extdrive0", 1);
	validDriveTypes.SetUint32("extdrive1", 2);
	view.Read(validDriveTypes);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("extdrive0").GetValue() == 1);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("extdrive1").GetValue() == 2);
	view.Write(validDriveTypes);
	AT_PORTABLE_TEST_ASSERT(context, validDriveTypes.GetUint32("extdrive0") == 1 && validDriveTypes.GetUint32("extdrive1") == 2);
	view.Read(topBits);

	auto& id = view.Find<IntDropField>("switches");
	for (sint32 driveId = 0; driveId < 4; ++driveId) {
		id.SetValue(driveId);
		ATPropertySet out = topBits;
		view.Write(out);
		AT_PORTABLE_TEST_ASSERT(context, out.GetUint32("switches") == ((0x1FF & ~0x30U) | ((uint32)driveId << 4)));
		AT_PORTABLE_TEST_ASSERT(context, ATTestAMDCPropertyHasType(out, "switches", kATPropertyType_Uint32));
		view.Read(out);
		AT_PORTABLE_TEST_ASSERT(context, id.GetValue() == driveId);
	}

	// Each checkbox updates only its bit; SW7's true default must remain encoded.
	for (size_t i = 0; i < vdcountof(switchLabels); ++i) {
		ATPropertySet out;
		out.SetUint32("switches", 0x1FF);
		view.Read(out);
		auto& checkbox = ATTestAMDCCheckbox(view, switchLabels[i]);
		checkbox.SetValue(false);
		view.Write(out);
		AT_PORTABLE_TEST_ASSERT(context, out.GetUint32("switches") == (0x1FF & ~switchBits[i]));
	}

	ATPropertySet packed;
	packed.SetUint32("switches", 0xFFFFFFFF);
	packed.SetUint32("extdrive0", 99);
	packed.SetUint32("extdrive1", 3);
	packed.SetString("unrelated", L"still here");
	view.Read(packed);
	ATTestAMDCCheckbox(view, L"Enable (AMDC-II)").SetValue(true);
	view.Write(packed);
	AT_PORTABLE_TEST_ASSERT(context, packed.GetUint32("switches") == 0x1FF);
	AT_PORTABLE_TEST_ASSERT(context, packed.GetUint32("extdrive0") == 0 && packed.GetUint32("extdrive1") == 0);
	AT_PORTABLE_TEST_ASSERT(context, packed.GetBool("drive2", false));
	AT_PORTABLE_TEST_ASSERT(context, ATTestAMDCPropertyHasType(packed, "drive2", kATPropertyType_Bool));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(packed.GetString("unrelated"), L"still here"));
	AT_PORTABLE_TEST_ASSERT(context, ATTestAMDCPropertyHasType(packed, "extdrive0", kATPropertyType_Uint32));
	AT_PORTABLE_TEST_ASSERT(context, ATTestAMDCPropertyHasType(packed, "extdrive1", kATPropertyType_Uint32));
	return true;
}
