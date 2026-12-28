#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <uiconfgeneric.h>
#include <array>
#include <cstring>
#include <limits>
#include <cwchar>
#include "genericconfigportablefixture.h"

using namespace ATGenericConfigTest;

static bool HasProperty(const ATPropertySet& properties,const char *name,ATPropertyType type=kATPropertyType_None) {
	bool found=false;
	properties.EnumProperties([&](const char *key,const ATPropertyValue& value) {
		if(!strcmp(key,name))found=type==kATPropertyType_None||value.mType==type;
	});
	return found;
}

bool ATTestAltirraDeviceOptionsCorvus(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevCorvus);
	AT_PORTABLE_TEST_ASSERT(context, view.fields.size()==1);
	auto& ports=view.Find<BoolDropField>("altports");
	AT_PORTABLE_TEST_ASSERT(context, !ports.defaultValue);
	AT_PORTABLE_TEST_ASSERT(context, ports.falseText==L"Ports 3+4 (standard, but 400/800 only)");
	AT_PORTABLE_TEST_ASSERT(context, ports.trueText==L"Ports 1+2 (XL/XE compatible)");

	ATPropertySet properties;
	properties.SetString("unrelated",L"keep");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, !ports.GetValue());
	ports.SetValueImpl(true);
	ATPropertySet changed=properties;
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context, changed.GetBool("altports")&& !wcscmp(changed.GetString("unrelated"),L"keep"));
	properties.SetBool("altports",true);
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, ports.GetValue());
	ports.SetValueImpl(false);
	ATPropertySet reset=properties;
	view.Write(reset);
	AT_PORTABLE_TEST_ASSERT(context, !HasProperty(reset,"altports")&& !reset.GetBool("altports",false));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(reset.GetString("unrelated"),L"keep"));
	ATPropertySet storedTrue;
	ports.SetValueImpl(true);
	view.Write(storedTrue);
	AT_PORTABLE_TEST_ASSERT(context, HasProperty(storedTrue,"altports",kATPropertyType_Bool)&&storedTrue.GetBool("altports"));
	return true;
}

bool ATTestAltirraDeviceOptionsXEP80(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevXEP80);
	auto& port=view.Find<IntDropField>("port");
	const std::array<sint32,4> values={1,2,3,4};
	const std::array<const wchar_t *,4> labels={L"Port 1",L"Port 2 (default)",L"Port 3 (400/800 only)",L"Port 4 (400/800 only)"};
	AT_PORTABLE_TEST_ASSERT(context, port.defaultValue==2&&port.choices.size()==values.size());
	for(size_t i=0;i<values.size();++i)
		AT_PORTABLE_TEST_ASSERT(context,port.choices[i].first==values[i]&&port.choices[i].second==labels[i]);

	ATPropertySet properties;
	properties.SetString("unrelated",L"keep");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context,port.GetValue()==2);
	properties.SetUint32("port",0);
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context,port.GetValue()==4);
	properties.SetUint32("port",std::numeric_limits<uint32>::max());
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context,port.GetValue()==4);
	properties.SetUint32("port",1);
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context,port.GetValue()==1);
	port.SetValue(3);
	ATPropertySet changed=properties;
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context,changed.GetInt32("port")==3&&!wcscmp(changed.GetString("unrelated"),L"keep"));
	return true;
}

bool ATTestAltirraDeviceOptions815(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDev815);
	auto& drive=view.Find<IntDropField>("id");
	auto& inversion=view.Find<BoolDropField>("accurate_invert");
	const std::array<sint32,4> values={0,2,4,6};
	const std::array<const wchar_t *,4> labels={L"Drives 1-2 (D1-D2:)",L"Drives 3-4 (D3-D4:)",L"Drives 5-6 (D5-D6:)",L"Drives 7-8 (D7-D8:)"};
	AT_PORTABLE_TEST_ASSERT(context,drive.defaultValue==0&&drive.choices.size()==values.size());
	for(size_t i=0;i<values.size();++i)
		AT_PORTABLE_TEST_ASSERT(context,drive.choices[i].first==values[i]&&drive.choices[i].second==labels[i]);
	AT_PORTABLE_TEST_ASSERT(context,!inversion.defaultValue);
	AT_PORTABLE_TEST_ASSERT(context,inversion.falseText==L"Automatically un-invert data for 815 (compatible)");
	AT_PORTABLE_TEST_ASSERT(context,inversion.trueText==L"Store data inverted from other drives (accurate)");

	ATPropertySet properties;
	properties.SetUint32("id",3);
	properties.SetBool("accurate_invert",true);
	properties.SetString("unrelated",L"keep");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context,drive.GetValue()==2&&inversion.GetValue());
	AT_PORTABLE_TEST_ASSERT(context,HasProperty(properties,"accurate_invert",kATPropertyType_Bool));
	ATPropertySet empty;
	view.Read(empty);
	AT_PORTABLE_TEST_ASSERT(context,drive.GetValue()==0&&!inversion.GetValue());
	properties.SetUint32("id",std::numeric_limits<uint32>::max());
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context,drive.GetValue()==6);
	properties.SetUint32("id",3);
	view.Read(properties);
	drive.SetValue(6);
	inversion.SetValueImpl(true);
	ATPropertySet changed=properties;
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context,changed.GetInt32("id")==6&&changed.GetBool("accurate_invert"));
	AT_PORTABLE_TEST_ASSERT(context,HasProperty(changed,"accurate_invert",kATPropertyType_Bool));
	AT_PORTABLE_TEST_ASSERT(context,!wcscmp(changed.GetString("unrelated"),L"keep"));
	return true;
}

bool ATTestAltirraDeviceOptionsSIDE3(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevSIDE3);
	auto& version=view.Find<IntDropField>("version");
	auto& led=view.Find<BoolField>("led_enable");
	auto& recovery=view.Find<BoolField>("recovery");
	AT_PORTABLE_TEST_ASSERT(context,version.defaultValue==10&&version.choices.size()==2);
	AT_PORTABLE_TEST_ASSERT(context,version.choices[0].first==10&&version.choices[0].second==L"SIDE 3 (JED 1.1: 2MB RAM)");
	AT_PORTABLE_TEST_ASSERT(context,version.choices[1].first==14&&version.choices[1].second==L"SIDE 3.1 (JED 1.4: 8MB RAM, enhanced DMA)");
	AT_PORTABLE_TEST_ASSERT(context,led.defaultValue&&!recovery.defaultValue);
	AT_PORTABLE_TEST_ASSERT(context,led.text==L"Show activity &LED"&&recovery.text==L"&Recovery mode (hold button on power-up)");

	ATPropertySet properties;
	properties.SetUint32("version",11);
	properties.SetBool("led_enable",false);
	properties.SetString("unrelated",L"keep");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context,version.GetValue()==14&&!led.GetValue()&&!recovery.GetValue());
	ATPropertySet empty;
	view.Read(empty);
	AT_PORTABLE_TEST_ASSERT(context,version.GetValue()==10&&led.GetValue()&&!recovery.GetValue());
	properties.SetUint32("version",std::numeric_limits<uint32>::max());
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context,version.GetValue()==14);
	properties.SetUint32("version",10);
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context,version.GetValue()==10);
	version.SetValue(14);
	led.SetValueImpl(false);
	recovery.SetValueImpl(true);
	ATPropertySet changed=properties;
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context,changed.GetUint32("version")==14&&!changed.GetBool("led_enable")&&changed.GetBool("recovery"));
	AT_PORTABLE_TEST_ASSERT(context,HasProperty(changed,"led_enable",kATPropertyType_Bool));
	AT_PORTABLE_TEST_ASSERT(context,HasProperty(changed,"recovery",kATPropertyType_Bool));
	ATPropertySet reset=changed;
	led.SetValueImpl(true);
	view.Write(reset);
	AT_PORTABLE_TEST_ASSERT(context,!HasProperty(reset,"led_enable")&&reset.GetBool("led_enable",true));
	AT_PORTABLE_TEST_ASSERT(context,!wcscmp(changed.GetString("unrelated"),L"keep"));
	return true;
}

bool ATTestAltirraDeviceOptionsVBXE(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevVBXE);
	auto& base=view.Find<BoolDropField>("alt_page");
	auto& shared=view.Find<BoolField>("shared_mem");
	auto& version=view.Find<IntDropField>("version");
	AT_PORTABLE_TEST_ASSERT(context,!base.defaultValue&&base.falseText==L"$D600-D6FF"&&base.trueText==L"$D700-D7FF");
	AT_PORTABLE_TEST_ASSERT(context,!shared.defaultValue&&shared.text==L"Use VBXE for PORTB extended memory");
	const std::array<sint32,3> values={120,124,126};
	const std::array<const wchar_t *,3> labels={L"FX 1.20",L"FX 1.24",L"FX 1.26"};
	AT_PORTABLE_TEST_ASSERT(context,version.defaultValue==126&&version.choices.size()==values.size());
	for(size_t i=0;i<values.size();++i)
		AT_PORTABLE_TEST_ASSERT(context,version.choices[i].first==values[i]&&version.choices[i].second==labels[i]);

	ATPropertySet properties;
	properties.SetUint32("version",123);
	properties.SetBool("alt_page",true);
	properties.SetBool("shared_mem",true);
	properties.SetString("unrelated",L"keep");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context,version.GetValue()==120&&base.GetValue()&&shared.GetValue());
	ATPropertySet empty;
	view.Read(empty);
	AT_PORTABLE_TEST_ASSERT(context,version.GetValue()==126&&!base.GetValue()&&!shared.GetValue());
	properties.SetUint32("version",0);
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context,version.GetValue()==120);
	properties.SetUint32("version",124);
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context,version.GetValue()==124);
	properties.SetUint32("version",std::numeric_limits<uint32>::max());
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context,version.GetValue()==126);
	properties.SetUint32("version",125);
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context,version.GetValue()==124);
	properties.SetUint32("version",126);
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context,version.GetValue()==126);
	version.SetValue(120);
	base.SetValueImpl(false);
	shared.SetValueImpl(false);
	ATPropertySet changed=properties;
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context,changed.GetInt32("version")==120&&!changed.GetBool("alt_page")&&!changed.GetBool("shared_mem"));
	AT_PORTABLE_TEST_ASSERT(context,!wcscmp(changed.GetString("unrelated"),L"keep"));
	return true;
}
