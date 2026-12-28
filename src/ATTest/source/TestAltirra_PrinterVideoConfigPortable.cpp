#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <uiconfgeneric.h>
#include <array>
#include <cwchar>
#include <limits>
#include <stdexcept>
#include "genericconfigportablefixture.h"

using namespace ATGenericConfigTest;

bool ATTestAltirraComputerEyesConfigPortable(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevComputerEyes);
	AT_PORTABLE_TEST_ASSERT(context, view.fields.size()==1);
	auto& brightness=view.Find<SliderField>("brightness");
	AT_PORTABLE_TEST_ASSERT(context, brightness.minValue==0&&brightness.maxValue==100);
	AT_PORTABLE_TEST_ASSERT(context, brightness.defaultValue==50&&brightness.writeDefault);
	AT_PORTABLE_TEST_ASSERT(context, brightness.page==10&&brightness.displayOffset==-50);

	ATPropertySet properties;
	properties.SetUint32("brightness",120);
	properties.SetString("unrelated",L"preserved");
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, brightness.GetValue()==100&&brightness.GetValue()+brightness.displayOffset==50);
	AT_PORTABLE_TEST_ASSERT(context, properties.GetUint32("brightness")==120);
	properties.SetUint32("brightness",std::numeric_limits<uint32>::max());
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, brightness.GetValue()==100&&brightness.GetValue()+brightness.displayOffset==50);
	AT_PORTABLE_TEST_ASSERT(context, properties.GetUint32("brightness")==std::numeric_limits<uint32>::max());
	brightness.SetValueImpl(120);
	AT_PORTABLE_TEST_ASSERT(context, brightness.GetValue()==100);
	brightness.SetValueImpl(0);
	AT_PORTABLE_TEST_ASSERT(context, brightness.GetValue()==0&&brightness.GetValue()+brightness.displayOffset==-50);
	brightness.SetValueImpl(-20);
	AT_PORTABLE_TEST_ASSERT(context, brightness.GetValue()==0);
	brightness.SetValueImpl(75);
	ATPropertySet changed=properties;
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context, changed.GetUint32("brightness")==75);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(changed.GetString("unrelated"),L"preserved"));

	ATPropertySet defaults;
	view.Read(defaults);
	AT_PORTABLE_TEST_ASSERT(context, brightness.GetValue()==50);
	view.Write(defaults);
	AT_PORTABLE_TEST_ASSERT(context, defaults.GetUint32("brightness")==50);
	ATPropertySet negative;
	negative.SetInt32("brightness",-1);
	view.Read(negative);
	AT_PORTABLE_TEST_ASSERT(context, brightness.GetValue()==50);
	return true;
}

bool ATTestAltirraParFileWriterConfigPortable(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view, ATUIBuildConfigDevParFileWriter);
	AT_PORTABLE_TEST_ASSERT(context, view.fields.size()==2);
	auto& path=view.Find<PathField>("path");
	auto& textMode=view.Find<BoolField>("text_mode");
	AT_PORTABLE_TEST_ASSERT(context, path.required&&path.save&&path.browseKey==(uint32)'prnt');
	AT_PORTABLE_TEST_ASSERT(context, path.browseCaption==L"Select file for parallel port output");
	AT_PORTABLE_TEST_ASSERT(context, path.label==L"Output &path");
	AT_PORTABLE_TEST_ASSERT(context, path.filterEntries.size()==2&&path.filterEntries[0]==L"All files"&&path.filterEntries[1]==L"*.*");
	AT_PORTABLE_TEST_ASSERT(context, !textMode.defaultValue&&textMode.text==L"Enable &text translation");

	ATPropertySet properties;
	properties.SetString("path",L"existing.bin");
	properties.SetBool("text_mode",false);
	properties.SetUint32("unrelated",44);
	view.Read(properties);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(path.GetValue(),L"existing.bin")&&!textMode.GetValue());
	path.SetValueImpl(L"");
	textMode.SetValueImpl(true);
	ATPropertySet rejected=properties;
	bool rejectedEmptyPath=false;
	try { view.Write(rejected); } catch(const std::invalid_argument&) { rejectedEmptyPath=true; }
	AT_PORTABLE_TEST_ASSERT(context, rejectedEmptyPath);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(rejected.GetString("path"),L"existing.bin")&&!rejected.GetBool("text_mode")&&rejected.GetUint32("unrelated")==44);

	path.SetValueImpl(L"capture.bin");
	ATPropertySet changed=properties;
	view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(changed.GetString("path"),L"capture.bin")&&changed.GetBool("text_mode"));
	AT_PORTABLE_TEST_ASSERT(context, changed.GetUint32("unrelated")==44);
	return true;
}
