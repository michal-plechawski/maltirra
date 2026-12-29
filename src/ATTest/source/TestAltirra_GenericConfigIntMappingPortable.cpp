#include <at/attest/portabletest.h>
#include <uiconfgeneric.h>
#include <cstring>
#include <cwchar>
#include <stdexcept>
#include "genericconfigportablefixture.h"

using namespace ATGenericConfigTest;

static bool HasPropertyType(const ATPropertySet& properties,const char *name,ATPropertyType type) {
	bool found=false;
	properties.EnumProperties([&](const char *key,const ATPropertyValue& value) {
		if(!strcmp(key,name))found=value.mType==type;
	});
	return found;
}

bool ATTestAltirraGenericIntPropertyMapping(ATPortableTestContext& context) {
	HeadlessView view;
	auto& listen=view.AddCheckbox();
	listen.SetTag("listen").SetDefault(false);
	view.AddIntEdit()
		.SetTag("port")
		.SetDefault(0)
		.SetRange(1,65535)
		.SetReadMapping([](const ATPropertySet& properties) {
			const uint32 value=properties.GetUint32("port",0);
			return value>65535?65535:(sint32)value;
		})
		.SetWriteMapping([&listen](ATPropertySet& properties,sint32 value) {
			if(!listen.GetValue())properties.Unset("port");
			else properties.SetUint32("port",(uint32)value);
		});
	view.AddIntEdit().SetTag("legacy").SetDefault(4);
	auto& port=view.Find<IntEditField>("port");
	auto& legacy=view.Find<IntEditField>("legacy");

	ATPropertySet properties;
	properties.SetUint32("port",4321);
	properties.SetInt32("legacy",9);
	properties.SetString("unrelated",L"preserved");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context,port.GetValue()==4321&&legacy.GetValue()==9);
	listen.SetValue(false);
	view.Write(properties);
	uint32 storedPort=0;
	AT_PORTABLE_TEST_ASSERT(context,!properties.TryGetUint32("port",storedPort));
	AT_PORTABLE_TEST_ASSERT(context,properties.GetInt32("legacy")==9);
	AT_PORTABLE_TEST_ASSERT(context,HasPropertyType(properties,"legacy",kATPropertyType_Int32));
	AT_PORTABLE_TEST_ASSERT(context,!wcscmp(properties.GetString("unrelated"),L"preserved"));

	listen.SetValue(true);
	port.SetValue(9000);
	view.Write(properties);
	AT_PORTABLE_TEST_ASSERT(context,properties.TryGetUint32("port",storedPort)&&storedPort==9000);
	AT_PORTABLE_TEST_ASSERT(context,HasPropertyType(properties,"port",kATPropertyType_Uint32));

	legacy.SetValue(4);
	view.Write(properties);
	sint32 storedLegacy=0;
	AT_PORTABLE_TEST_ASSERT(context,!properties.TryGetInt32("legacy",storedLegacy));
	return true;
}

bool ATTestAltirraGenericIntMappingValidation(ATPortableTestContext& context) {
	HeadlessView view;
	auto& enabled=view.AddCheckbox();
	enabled.SetDefault(false).SetTag("enabled");
	view.AddIntEdit()
		.SetTag("port")
		.SetDefault(0)
		.SetRange(1,65535)
		.SetEnableExpr([&enabled] { return enabled.GetValue(); })
		.SetWriteMapping([&enabled](ATPropertySet& properties,sint32 value) {
			if(enabled.GetValue())properties.SetUint32("port",(uint32)value);
			else properties.Unset("port");
		});
	auto& port=view.Find<IntEditField>("port");
	ATPropertySet properties;
	properties.SetUint32("port",3200);
	properties.SetString("unrelated",L"preserved");
	view.Read(properties);
	port.SetValue(70000);
	view.Write(properties);
	uint32 storedPort=0;
	AT_PORTABLE_TEST_ASSERT(context,!properties.TryGetUint32("port",storedPort));
	AT_PORTABLE_TEST_ASSERT(context,!wcscmp(properties.GetString("unrelated"),L"preserved"));

	enabled.SetValue(true);
	port.SetValue(70000);
	bool rejected=false;
	try { view.Write(properties); } catch(const std::invalid_argument&) { rejected=true; }
	AT_PORTABLE_TEST_ASSERT(context,rejected);
	AT_PORTABLE_TEST_ASSERT(context,!properties.TryGetUint32("port",storedPort));
	bool storedEnabled=false;
	AT_PORTABLE_TEST_ASSERT(context,!properties.TryGetBool("enabled",storedEnabled));
	AT_PORTABLE_TEST_ASSERT(context,!wcscmp(properties.GetString("unrelated"),L"preserved"));
	return true;
}
