#include <at/attest/portabletest.h>
#include <uiconfgeneric.h>
#include <cstring>
#include <cwchar>
#include "genericconfigportablefixture.h"

using namespace ATGenericConfigTest;

static bool HasPropertyType(const ATPropertySet& properties,const char *name,ATPropertyType type) {
	bool found=false;
	properties.EnumProperties([&](const char *key,const ATPropertyValue& value) {
		if(!strcmp(key,name))found=value.mType==type;
	});
	return found;
}

bool ATTestAltirraGenericStringDropDownChoices(ATPortableTestContext& context) {
	HeadlessView view;
	view.AddStringDropDown()
		.AddChoice(L"",L"(None)")
		.AddChoice(L"ansi",L"ansi")
		.AddChoice(L"dec-vt52",L"dec-vt52")
		.AddChoice(L"dec-vt100",L"dec-vt100")
		.AddChoice(L"vt52",L"vt52")
		.AddChoice(L"vt100",L"vt100")
		.AddChoice(L"vt102",L"vt102")
		.AddChoice(L"vt320",L"vt320")
		.SetDefault(L"")
		.SetTag("termtype");
	auto& termtype=view.Find<StringDropDownField>("termtype");

	ATPropertySet properties;
	properties.SetString("unrelated",L"preserved");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context,termtype.GetValue()[0]==0&&termtype.GetSelectionIndex()==0);
	termtype.SetValue(L"");
	view.Write(properties);
	const wchar_t *stored=nullptr;
	AT_PORTABLE_TEST_ASSERT(context,!properties.TryGetString("termtype",stored));
	AT_PORTABLE_TEST_ASSERT(context,!wcscmp(properties.GetString("unrelated"),L"preserved"));

	properties.SetString("termtype",L"vt320");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context,!wcscmp(termtype.GetValue(),L"vt320")&&termtype.GetSelectionIndex()==7);
	view.Write(properties);
	AT_PORTABLE_TEST_ASSERT(context,properties.TryGetString("termtype",stored)&&!wcscmp(stored,L"vt320"));
	AT_PORTABLE_TEST_ASSERT(context,HasPropertyType(properties,"termtype",kATPropertyType_String16));
	return true;
}

bool ATTestAltirraGenericStringDropDownCustomText(ATPortableTestContext& context) {
	HeadlessView view;
	view.AddStringDropDown()
		.AddChoice(L"",L"(None)")
		.AddChoice(L"ansi",L"ansi")
		.AddChoice(L"vt100",L"vt100")
		.SetDefault(L"")
		.SetTag("termtype");
	auto& termtype=view.Find<StringDropDownField>("termtype");

	ATPropertySet properties;
	properties.SetString("termtype",L"x-terminal-42");
	properties.SetString("unrelated",L"keep");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context,!wcscmp(termtype.GetValue(),L"x-terminal-42")&&termtype.GetSelectionIndex()==-1);
	view.Write(properties);
	const wchar_t *stored=nullptr;
	AT_PORTABLE_TEST_ASSERT(context,properties.TryGetString("termtype",stored)&&!wcscmp(stored,L"x-terminal-42"));

	termtype.SetValue(L"ansi");
	AT_PORTABLE_TEST_ASSERT(context,termtype.GetSelectionIndex()==1);
	termtype.SetValue(L"custom-entered-after-choice");
	AT_PORTABLE_TEST_ASSERT(context,termtype.GetSelectionIndex()==-1);
	view.Write(properties);
	AT_PORTABLE_TEST_ASSERT(context,properties.TryGetString("termtype",stored)&&!wcscmp(stored,L"custom-entered-after-choice"));
	AT_PORTABLE_TEST_ASSERT(context,!wcscmp(properties.GetString("unrelated"),L"keep"));
	return true;
}
