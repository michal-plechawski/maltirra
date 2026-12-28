#include <at/attest/portabletest.h>
#include <blackboxfloppy.h>
#include <printertypes.h>
#include "genericconfigportablefixture.h"

using namespace ATGenericConfigTest;

bool ATTestAltirraGenericConfigPortablePipeSerial(ATPortableTestContext& context) {
	HeadlessView view;Build(view,ATUIBuildConfigDevPipeSerial);
	ATPropertySet initial;initial.SetString("unrelated",L"keep");view.Read(initial);
	AT_PORTABLE_TEST_ASSERT(context,!wcscmp(view.Find<StringField>("pipe_name").GetValue(),L"AltirraSerial"));
	AT_PORTABLE_TEST_ASSERT(context,view.Find<IntField>("baud_rate").GetValue()==9600);
	view.Find<StringField>("pipe_name").SetValueImpl(L"PortablePeer");
	view.Find<IntField>("baud_rate").SetValueImpl(19200);
	ATPropertySet committed=initial;view.Write(committed);
	AT_PORTABLE_TEST_ASSERT(context,!wcscmp(committed.GetString("pipe_name"),L"PortablePeer")&&committed.GetInt32("baud_rate")==19200);
	AT_PORTABLE_TEST_ASSERT(context,!wcscmp(committed.GetString("unrelated"),L"keep"));
	return true;
}

bool ATTestAltirraGenericConfigPortableMultiplexer(ATPortableTestContext& context) {
	HeadlessView view;Build(view,ATUIBuildConfigDevMultiplexer);ATPropertySet initial;view.Read(initial);
	auto& id=view.Find<IntDropField>("device_id");
	AT_PORTABLE_TEST_ASSERT(context,id.GetValue()==-1&&view.Find<IntField>("port").GetValue()==6522);
	AT_PORTABLE_TEST_ASSERT(context,!view.Find<StringField>("host_address").IsEnabled()&&view.Find<BoolField>("allow_external").IsEnabled());
	id.SetValue(0);
	AT_PORTABLE_TEST_ASSERT(context,view.Find<StringField>("host_address").IsEnabled()&&!view.Find<BoolField>("allow_external").IsEnabled());
	view.Find<StringField>("host_address").SetValueImpl(L"127.0.0.1");
	ATPropertySet changed;view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context,changed.GetInt32("device_id")==0&&!wcscmp(changed.GetString("host_address"),L"127.0.0.1"));
	return true;
}

bool ATTestAltirraGenericConfigPortablePrinter(ATPortableTestContext& context) {
	HeadlessView view;Build(view,ATUIBuildConfigDevPrinter);ATPropertySet initial;view.Read(initial);
	AT_PORTABLE_TEST_ASSERT(context,!view.Find<BoolField>("graphics").GetValue()&&!view.Find<BoolField>("accurate_timing").GetValue()&&!view.Find<BoolField>("sound").GetValue());
	AT_PORTABLE_TEST_ASSERT(context,!view.Find<BoolField>("accurate_timing").IsEnabled()&&!view.Find<BoolField>("sound").IsEnabled());
	view.Find<BoolField>("graphics").SetValueImpl(true);view.Find<BoolField>("accurate_timing").SetValueImpl(true);
	AT_PORTABLE_TEST_ASSERT(context,view.Find<BoolField>("accurate_timing").IsEnabled()&&view.Find<BoolField>("sound").IsEnabled());
	ATPropertySet changed;view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context,changed.GetBool("graphics")&&changed.GetBool("accurate_timing"));

	HeadlessView hle;Build(hle,ATUIBuildConfigDevPrinterHLE);hle.Read(initial);
	AT_PORTABLE_TEST_ASSERT(context,hle.Find<EnumDropField>("translation_mode").GetRawValue()==(uint32)ATPrinterPortTranslationMode::Default);
	return true;
}

bool ATTestAltirraGenericConfigPortableBlackBoxFloppy(ATPortableTestContext& context) {
	HeadlessView view;Build(view,ATUIBuildConfigDevBlackBoxFloppy);ATPropertySet initial;view.Read(initial);
	AT_PORTABLE_TEST_ASSERT(context,view.fields.size()==12);
	AT_PORTABLE_TEST_ASSERT(context,view.Find<IntDropField>("driveslot0").GetValue()==0);
	AT_PORTABLE_TEST_ASSERT(context,view.Find<EnumDropField>("drivetype0").GetRawValue()==(uint32)ATBlackBoxFloppyType::FiveInch180K);
	AT_PORTABLE_TEST_ASSERT(context,view.Find<EnumDropField>("drivemapping3").GetRawValue()==(uint32)ATBlackBoxFloppyMappingType::XF551);
	view.Find<IntDropField>("driveslot0").SetValue(4);
	view.Find<EnumDropField>("drivetype0").SetRawValue((uint32)ATBlackBoxFloppyType::ThreeInch720K);
	ATPropertySet changed;view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context,changed.GetInt32("driveslot0")==4&&changed.GetEnum<ATBlackBoxFloppyType>("drivetype0")==ATBlackBoxFloppyType::ThreeInch720K);
	return true;
}

bool ATTestAltirraGenericConfigPortable1020(ATPortableTestContext& context) {
	HeadlessView view;Build(view,ATUIBuildConfigDev1020);ATPropertySet initial;view.Read(initial);
	AT_PORTABLE_TEST_ASSERT(context,view.fields.size()==4);
	auto& color=view.Find<ColorField>("pencolor0");
	AT_PORTABLE_TEST_ASSERT(context,color.GetValue()==-1&&color.palette.size()==4&&color.customPaletteKey=="1020 Pens");
	color.SetValueImpl(0x0B9C2F);
	ATPropertySet changed;view.Write(changed);
	AT_PORTABLE_TEST_ASSERT(context,changed.GetUint32("pencolor0")==0x0B9C2F);
	return true;
}

bool ATTestAltirraGenericConfigPortableVideoStillImage(ATPortableTestContext& context) {
	HeadlessView view;Build(view,ATUIBuildConfigDevVideoStillImage);ATPropertySet initial;view.Read(initial);
	auto& path=view.Find<PathField>("path");
	AT_PORTABLE_TEST_ASSERT(context,path.image&&path.GetValue()[0]==0);
	path.SetValueImpl(L"capture.png");
	ATPropertySet accepted;view.Write(accepted);
	AT_PORTABLE_TEST_ASSERT(context,!wcscmp(accepted.GetString("path"),L"capture.png"));
	return true;
}
