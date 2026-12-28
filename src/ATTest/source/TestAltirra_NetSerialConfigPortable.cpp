#include <at/attest/portabletest.h>
#include "genericconfigportablefixture.h"

using namespace ATGenericConfigTest;

bool ATTestAltirraNetSerialConfigPortableDefaultsAndLimits(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevNetSerial);
	ATPropertySet properties;
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, view.fields.size() == 4);
	AT_PORTABLE_TEST_ASSERT(context, !view.Find<BoolField>("listen").GetValue());
	AT_PORTABLE_TEST_ASSERT(context, !*view.Find<StringField>("connect_addr").GetValue());
	const auto& port = view.Find<IntField>("port");
	const auto& baud = view.Find<IntField>("baud_rate");
	AT_PORTABLE_TEST_ASSERT(context, port.GetValue() == 9000 && port.minValue == 1 && port.maxValue == 65535);
	AT_PORTABLE_TEST_ASSERT(context, baud.GetValue() == 31250 && baud.minValue == 1 && baud.maxValue == 1000000);
	view.Write(properties);
	AT_PORTABLE_TEST_ASSERT(context, properties.GetUint32("port") == 9000 && properties.GetUint32("baud_rate") == 31250);
	AT_PORTABLE_TEST_ASSERT(context, !properties.GetBool("listen"));
	return true;
}

bool ATTestAltirraNetSerialConfigPortableReadAndEdit(ATPortableTestContext& context) {
	ATPropertySet properties;
	properties.SetBool("listen", true);
	properties.SetString("connect_addr", L"localhost");
	properties.SetUint32("port", 4242);
	properties.SetUint32("baud_rate", 115200);
	properties.SetString("unrelated", L"preserved");
	HeadlessView view;
	Build(view, ATUIBuildConfigDevNetSerial);
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<BoolField>("listen").GetValue());
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(view.Find<StringField>("connect_addr").GetValue(), L"localhost"));
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntField>("port").GetValue() == 4242);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntField>("baud_rate").GetValue() == 115200);
	view.Find<BoolField>("listen").SetValue(false);
	view.Find<StringField>("connect_addr").SetValue(L"127.0.0.1");
	view.Find<IntField>("port").SetValue(6502);
	view.Find<IntField>("baud_rate").SetValue(9600);
	view.Write(properties);
	AT_PORTABLE_TEST_ASSERT(context, !properties.GetBool("listen"));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(properties.GetString("connect_addr"), L"127.0.0.1"));
	AT_PORTABLE_TEST_ASSERT(context, properties.GetUint32("port") == 6502 && properties.GetUint32("baud_rate") == 9600);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(properties.GetString("unrelated"), L"preserved"));
	return true;
}

bool ATTestAltirraNetSerialConfigPortableBoundaryValues(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevNetSerial);
	view.Read(ATPropertySet());
	for (const auto& values : {std::pair<sint32, sint32>{1, 1}, {65535, 1000000}}) {
		view.Find<IntField>("port").SetValue(values.first);
		view.Find<IntField>("baud_rate").SetValue(values.second);
		ATPropertySet properties;
		view.Write(properties);
		AT_PORTABLE_TEST_ASSERT(context, properties.GetUint32("port") == (uint32)values.first);
		AT_PORTABLE_TEST_ASSERT(context, properties.GetUint32("baud_rate") == (uint32)values.second);
	}
	return true;
}
