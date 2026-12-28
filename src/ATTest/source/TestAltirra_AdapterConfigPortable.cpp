#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <rs232.h>
#include <uiconfgeneric.h>
#include <array>
#include <cstring>
#include <cstdio>
#include <string>
#include <cwchar>
#include <genericconfigportablefixture.h>

using namespace ATGenericConfigTest;

bool ATTestAltirraAdapterConfig850(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDev850);
	AT_PORTABLE_TEST_ASSERT(context, view.fields.size()==3);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<BoolField>("baudex").text==L"Enable e&xtended baud rate support (57600, 115K, 230Kbaud)");
	AT_PORTABLE_TEST_ASSERT(context, view.Find<BoolField>("baudex").help==L"Baud rate");
	AT_PORTABLE_TEST_ASSERT(context, view.Find<BoolField>("unthrottled").text==L"Disable serial port rate t&hrottling");

	auto& emulation=view.Find<IntDropField>("emulevel");
	AT_PORTABLE_TEST_ASSERT(context, emulation.defaultValue==0&&emulation.choices.size()==3);
	AT_PORTABLE_TEST_ASSERT(context, emulation.choices[0].first==0&&emulation.choices[1].first==1&&emulation.choices[2].first==2);
	AT_PORTABLE_TEST_ASSERT(context, emulation.choices[0].second==L"None - Emulated R: handler only");
	AT_PORTABLE_TEST_ASSERT(context, emulation.choices[1].second==L"Minimal - Emulated R: handler + stub loader only");
	AT_PORTABLE_TEST_ASSERT(context, emulation.choices[2].second==L"Full - SIO protocol and 6502 R: handler");

	ATPropertySet properties;
	properties.SetBool("baudex",true);
	properties.SetInt32("emulevel",99);
	properties.SetString("unrelated",L"preserved");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<BoolField>("baudex").GetValue());
	AT_PORTABLE_TEST_ASSERT(context, emulation.GetValue()==0);

	view.Find<BoolField>("unthrottled").SetValueImpl(true);
	emulation.SetValue(2);
	ATPropertySet changed=properties;
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context, changed.GetBool("baudex")&&changed.GetBool("unthrottled"));
	AT_PORTABLE_TEST_ASSERT(context, changed.GetInt32("emulevel")==2);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(changed.GetString("unrelated"),L"preserved"));
	return true;
}

bool ATTestAltirraAdapterConfig850FullBaudChoices(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDev850Full);
	const std::array<sint32,15> expected={0,2,3,4,5,6,7,8,1,10,11,12,13,14,15};
	for(unsigned port=1;port<=4;++port) {
		char tag[16];
		snprintf(tag,sizeof(tag),"serbaud%u",port);
		auto& field=view.Find<IntDropField>(tag);
		AT_PORTABLE_TEST_ASSERT(context,field.choices.size()==expected.size()&&field.defaultValue==0);
		for(size_t i=0;i<expected.size();++i)
			AT_PORTABLE_TEST_ASSERT(context,field.choices[i].first==expected[i]);
		const std::array<const wchar_t *,15> labels={L"Auto",L"45.5 baud",L"50 baud",L"56.875 baud",L"75 baud",L"110 baud",L"134.5 baud",L"150 baud",L"300 baud",L"600 baud",L"1200 baud",L"1800 baud",L"2400 baud",L"4800 baud",L"9600 baud"};
		for(size_t i=0;i<labels.size();++i)
			AT_PORTABLE_TEST_ASSERT(context,field.choices[i].second==labels[i]);
	}

	ATPropertySet properties;
	properties.SetInt32("serbaud1",15);
	properties.SetInt32("serbaud2",99);
	properties.SetInt32("serbaud3",2);
	properties.SetInt32("unrelated",321);
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context,view.Find<IntDropField>("serbaud1").GetValue()==15);
	AT_PORTABLE_TEST_ASSERT(context,view.Find<IntDropField>("serbaud2").GetValue()==0);
	AT_PORTABLE_TEST_ASSERT(context,view.Find<IntDropField>("serbaud3").GetValue()==2);
	view.Find<IntDropField>("serbaud4").SetValue(14);
	view.Find<IntDropField>("serbaud1").SetValue(1);
	ATPropertySet changed=properties;
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context,changed.GetInt32("serbaud1")==1&&changed.GetInt32("serbaud4")==14);
	AT_PORTABLE_TEST_ASSERT(context,changed.GetInt32("serbaud2")==0&&changed.GetInt32("unrelated")==321);
	return true;
}

bool ATTestAltirraAdapterConfigSoundBoard(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevSoundBoard);
	auto& version=view.Find<IntDropField>("version");
	auto& base=view.Find<IntDropField>("base");
	const std::array<sint32,3> versions={110,120,200};
	const std::array<sint32,4> bases={0xD280,0xD2C0,0xD600,0xD700};
	const std::array<const wchar_t *,3> versionLabels={L"1.1 (VBXE-based)",L"1.2 (with multiplier)",L"2.0 Preview"};
	const std::array<const wchar_t *,4> baseLabels={L"$D280",L"$D2C0",L"$D600",L"$D700"};
	AT_PORTABLE_TEST_ASSERT(context,version.defaultValue==120&&version.choices.size()==versions.size());
	AT_PORTABLE_TEST_ASSERT(context,base.defaultValue==0xD2C0&&base.choices.size()==bases.size());
	for(size_t i=0;i<versions.size();++i)AT_PORTABLE_TEST_ASSERT(context,version.choices[i].first==versions[i]&&version.choices[i].second==versionLabels[i]);
	for(size_t i=0;i<bases.size();++i)AT_PORTABLE_TEST_ASSERT(context,base.choices[i].first==bases[i]&&base.choices[i].second==baseLabels[i]);
	AT_PORTABLE_TEST_ASSERT(context,base.help==L"Note: If Ultimate1MB emulation is enabled, the above setting will have no effect for V1.x cores. Instead, the U1MB BIOS setting will switch the SoundBoard between being disabled and $D2C0-D2FF.");

	ATPropertySet properties;
	properties.SetInt32("version",999);
	properties.SetInt32("base",0xD300);
	properties.SetInt32("unrelated",87);
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context,version.GetValue()==120&&base.GetValue()==0xD2C0);
	version.SetValue(200);
	base.SetValue(0xD700);
	ATPropertySet changed=properties;
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context,changed.GetInt32("version")==200&&changed.GetInt32("base")==0xD700);
	AT_PORTABLE_TEST_ASSERT(context,changed.GetInt32("unrelated")==87);
	return true;
}
