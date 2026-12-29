#include <at/attest/portabletest.h>
#include <rs232.h>
#include "genericconfigportablefixture.h"
#include "uiconfmodem.h"


using namespace ATGenericConfigTest;

bool ATTestAltirraModemDefaultsAndBindings(ATPortableTestContext& context) {
	HeadlessView view; Build(view, ATUIBuildConfigDevModem);
	ATPropertySet defaults; view.Read(defaults);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<BoolField>("telnet").GetValue());
	AT_PORTABLE_TEST_ASSERT(context, view.Find<BoolField>("telnetlf").GetValue());
	AT_PORTABLE_TEST_ASSERT(context, view.Find<BoolField>("outbound").GetValue());
	AT_PORTABLE_TEST_ASSERT(context, view.Find<StringDropDownField>("termtype").IsEnabled());
	AT_PORTABLE_TEST_ASSERT(context, view.Find<StringDropDownField>("termtype").GetValue()[0] == 0);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("netmode").GetValue() == 2);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("connect_rate").GetValue() == 9600);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<BoolField>("check_rate").GetValue() == false);
	auto& term = view.Find<StringDropDownField>("termtype");
	AT_PORTABLE_TEST_ASSERT(context, term.choices.size() == 8 && term.choices[0].first.empty() && term.choices[0].second == L"(None)");
	AT_PORTABLE_TEST_ASSERT(context, term.choices[1].first == L"ansi" && term.choices[7].first == L"vt320");
	view.Find<BoolField>("outbound").SetValueImpl(false);
	view.Find<BoolField>("telnet").SetValueImpl(false);
	AT_PORTABLE_TEST_ASSERT(context, !term.IsEnabled() && !view.Find<BoolField>("telnetlf").IsEnabled());
	ATPropertySet wrongTypes; wrongTypes.SetUint32("netmode", 3); wrongTypes.SetString("port", L"bad");
	view.Read(wrongTypes);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("netmode").GetValue()==2);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntEditField>("port").GetValue()==9000);
	return true;
}

bool ATTestAltirraModemCustomAndNetworkModes(ATPortableTestContext& context) {
	ATPropertySet original; original.SetString("termtype", L"xterm-256color");
	original.SetString("netmode", L"future-mode"); original.SetString("unrelated", L"preserve");
	HeadlessView view; Build(view, ATUIBuildConfigDevModem); view.Read(original);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(view.Find<StringDropDownField>("termtype").GetValue(), L"xterm-256color"));
	AT_PORTABLE_TEST_ASSERT(context, view.Find<StringDropDownField>("termtype").GetSelectionIndex() == -1);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("netmode").GetValue() == 2);
	view.Find<StringDropDownField>("termtype").SetValueImpl(L"custom-term");
	view.Find<IntDropField>("netmode").SetValue(1);
	ATPropertySet updated=original; view.Write(updated);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(updated.GetString("termtype"), L"custom-term"));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(updated.GetString("netmode"), L"minimal"));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(updated.GetString("unrelated"), L"preserve"));
	view.Find<StringDropDownField>("termtype").SetValueImpl(L"");
	updated=original; view.Write(updated);
	const wchar_t *termValue=nullptr;
	AT_PORTABLE_TEST_ASSERT(context, !updated.TryGetString("termtype", termValue));
	return true;
}

bool ATTestAltirraModemPortAndRateNormalization(ATPortableTestContext& context) {
	ATPropertySet original; original.SetUint32("port", 12345); original.SetUint32("connect_rate", 8400);
	HeadlessView view; Build(view, ATUIBuildConfigDevModem); view.Read(original);
	AT_PORTABLE_TEST_ASSERT(context, view.fields.size() >= 7);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("connect_rate").GetValue() == 9600);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntEditField>("port").GetValue() == 12345);
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntEditField>("port").IsEnabled());
	view.Find<BoolField>("check_rate").SetValueImpl(true);
	view.Find<IntEditField>("port").SetValueImpl(65536);
	ATPropertySet committed=original;
	bool rejected=false; try { view.Write(committed); } catch (...) { rejected=true; }
	AT_PORTABLE_TEST_ASSERT(context, rejected && committed.GetUint32("port")==12345);
	static_cast<BoolField&>(*view.fields[4]).SetValueImpl(false);
	view.Find<IntEditField>("port").SetValueImpl(0);
	view.Write(committed);
	uint32 port=0;
	AT_PORTABLE_TEST_ASSERT(context, !committed.TryGetUint32("port",port));
	AT_PORTABLE_TEST_ASSERT(context, committed.GetBool("check_rate",false));
	return true;
}

bool ATTestAltirra1030VariantsAndTypedEmulation(ATPortableTestContext& context) {
	AT_PORTABLE_TEST_ASSERT(context, kAT850SIOEmulationLevel_None==0 && kAT850SIOEmulationLevel_StubLoader==1 && kAT850SIOEmulationLevel_Full==2);
	HeadlessView basic; Build(basic, ATUIBuildConfigDev1030); ATPropertySet props; basic.Read(props);
	AT_PORTABLE_TEST_ASSERT(context, basic.Find<IntDropField>("emulevel").choices.size()==3);
	AT_PORTABLE_TEST_ASSERT(context, basic.Find<IntDropField>("emulevel").GetValue()==0);
	AT_PORTABLE_TEST_ASSERT(context, !basic.Find<BoolField>("unthrottled").IsEnabled());
	basic.Find<IntDropField>("emulevel").SetValue(2); ATPropertySet result; basic.Write(result);
	uint32 emu=0; AT_PORTABLE_TEST_ASSERT(context, result.TryGetUint32("emulevel",emu)&&emu==2);
	HeadlessView full; Build(full, ATUIBuildConfigDev1030Full); full.Read(props);
	HeadlessView drive835; Build(drive835, ATUIBuildConfigDev835); drive835.Read(props);
	HeadlessView drive835Full; Build(drive835Full, ATUIBuildConfigDev835Full); drive835Full.Read(props);
	AT_PORTABLE_TEST_ASSERT(context, full.fields.size()+2==basic.fields.size());
	AT_PORTABLE_TEST_ASSERT(context, drive835.fields.size()+1==basic.fields.size());
	AT_PORTABLE_TEST_ASSERT(context, drive835Full.fields.size()+2==basic.fields.size());
	return true;
}

bool ATTestAltirra1400XLAndPocketModemOptions(ATPortableTestContext& context) {
	ATPropertySet props; props.SetString("termtype",L"vt102"); props.SetString("dialaddr",L"localhost"); props.SetString("unrelated",L"retained");
	HeadlessView xl; Build(xl,ATUIBuildConfigDev1400XL); xl.Read(props);
	HeadlessView pocket; Build(pocket,ATUIBuildConfigDevPocketModem); pocket.Read(props);
	AT_PORTABLE_TEST_ASSERT(context, xl.Find<StringDropDownField>("termtype").GetSelectionIndex()==6);
	AT_PORTABLE_TEST_ASSERT(context, pocket.Find<StringDropDownField>("termtype").GetSelectionIndex()==6);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(pocket.Find<StringField>("dialaddr").GetValue(),L"localhost"));
	AT_PORTABLE_TEST_ASSERT(context, std::none_of(pocket.fields.begin(),pocket.fields.end(),[](const auto& field){return field->tag=="unthrottled";}));
	pocket.Find<StringDropDownField>("termtype").SetValueImpl(L"");
	ATPropertySet changed=props; pocket.Write(changed);
	const wchar_t *term=nullptr;
	AT_PORTABLE_TEST_ASSERT(context, !changed.TryGetString("termtype",term));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(changed.GetString("unrelated"),L"retained"));
	return true;
}

bool ATTestAltirraSX212TypedRatesAndEmulation(ATPortableTestContext& context) {
	ATPropertySet props; props.SetUint32("connect_rate",300); props.SetUint32("emulevel",kAT850SIOEmulationLevel_Full);
	HeadlessView view; Build(view,ATUIBuildConfigDevSX212); view.Read(props);
	auto& rate=view.Find<BoolField>("connect_rate");
	AT_PORTABLE_TEST_ASSERT(context, !rate.GetValue());
	AT_PORTABLE_TEST_ASSERT(context, view.Find<IntDropField>("emulevel").GetValue()==kAT850SIOEmulationLevel_Full);
	rate.SetValueImpl(true); view.Find<IntDropField>("emulevel").SetValue(kAT850SIOEmulationLevel_None);
	ATPropertySet changed=props; view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context, changed.GetUint32("connect_rate")==1200 && changed.GetUint32("emulevel")==kAT850SIOEmulationLevel_None);
	return true;
}
