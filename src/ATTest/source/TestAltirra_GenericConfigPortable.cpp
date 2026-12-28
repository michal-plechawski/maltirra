#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <blackboxfloppy.h>
#include <printertypes.h>
#include <uiconfgeneric.h>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
class Field : public virtual IATUIConfigPropView {
public:
	enum class Kind { Unknown, Bool, Int, String, Path, Color, IntDrop, EnumDrop };
	Kind kind=Kind::Unknown;
	virtual ~Field() = default;
	std::string tag;
	std::wstring label, help;
	vdfunction<bool()> enabled;
	void SetTagImpl(const char *s) override { tag=s?s:""; }
	void SetLabelImpl(const wchar_t *s) override { label=s?s:L""; }
	void SetHelpImpl(const wchar_t *s) override { help=s?s:L""; }
	void SetHelpImpl(const wchar_t *, const wchar_t *s) override { SetHelpImpl(s); }
	void SetEnableExprImpl(vdfunction<bool()> fn) override { enabled=std::move(fn); }
	bool IsEnabled() const { return !enabled || enabled(); }
	virtual void Read(const ATPropertySet&) = 0;
	virtual void Write(ATPropertySet&) const = 0;
};

class BoolField final : public Field, public IATUIConfigCheckboxView {
public:
	static constexpr Kind kKind=Kind::Bool;
	bool defaultValue=false, value=false;
	std::wstring text;
	void SetDefaultImpl(bool v) override { defaultValue=v; }
	bool GetValue() const override { return value; }
	void SetValueImpl(bool v) override { value=v; }
	IATUIConfigCheckboxView& SetText(const wchar_t *s) override { text=s?s:L"";return *this; }
	void Read(const ATPropertySet& p) override { if(!tag.empty())value=p.GetBool(tag.c_str(),defaultValue); }
	void Write(ATPropertySet& p) const override { if(tag.empty())return;if(value==defaultValue)p.Unset(tag.c_str());else p.SetBool(tag.c_str(),value); }
};

class IntField : public Field, public virtual IATUIConfigIntView {
public:
	static constexpr Kind kKind=Kind::Int;
	sint32 defaultValue=0,value=0,minValue=INT32_MIN,maxValue=INT32_MAX;
	bool writeDefault=false;
	void SetDefaultImpl(sint32 v,bool write) override { defaultValue=v;writeDefault=write; }
	sint32 GetValue() const override { return value; }
	void SetValueImpl(sint32 v) override { value=v; }
	void SetRange(sint32 minValue_,sint32 maxValue_) { minValue=minValue_;maxValue=maxValue_; }
	void Read(const ATPropertySet& p) override { if(!tag.empty())value=p.GetInt32(tag.c_str(),defaultValue); }
	void Write(ATPropertySet& p) const override { if(tag.empty())return;if(writeDefault||value!=defaultValue)p.SetInt32(tag.c_str(),value);else p.Unset(tag.c_str()); }
};
class IntEditField final : public IntField, public IATUIConfigIntEditView {
public:
	IATUIConfigIntEditView& SetRange(sint32 minValue,sint32 maxValue) override { IntField::SetRange(minValue,maxValue);return *this; }
};

class StringField : public Field, public virtual IATUIConfigStringView {
public:
	static constexpr Kind kKind=Kind::String;
	std::wstring defaultValue,value;
	bool writeDefault=false;
	const wchar_t *GetValue() const override { return value.c_str(); }
	void SetValueImpl(const wchar_t *s) override { value=s?s:L""; }
	void SetDefaultImpl(const wchar_t *s,bool write) override { defaultValue=s?s:L"";writeDefault=write; }
	void Read(const ATPropertySet& p) override { if(!tag.empty())value=p.GetString(tag.c_str(),defaultValue.c_str()); }
	void Write(ATPropertySet& p) const override { if(tag.empty())return;if(writeDefault||value!=defaultValue)p.SetString(tag.c_str(),value.c_str());else p.Unset(tag.c_str()); }
};
class StringEditField final : public StringField, public IATUIConfigStringEditView {};
class PathField final : public StringField, public IATUIConfigPathView {
public:
	static constexpr Kind kKind=Kind::Path;
	bool image=false,save=false;
	uint32 browseKey=0;
	std::wstring browseCaption;
	IATUIConfigPathView& SetBrowseCaption(const wchar_t *s) override { browseCaption=s?s:L"";return *this; }
	IATUIConfigPathView& SetBrowseKey(uint32 key) override { browseKey=key;return *this; }
	IATUIConfigPathView& SetSave() override { save=true;return *this; }
	IATUIConfigPathView& SetType(const wchar_t *,const wchar_t *) override { return *this; }
	IATUIConfigPathView& SetTypeImage() override { image=true;return *this; }
};
class ColorField final : public Field, public IATUIConfigColorView {
public:
	static constexpr Kind kKind=Kind::Color;
	sint32 value=-1;
	std::vector<uint32> palette;
	std::string customPaletteKey;
	void SetValueImpl(sint32 v) override { value=v; }
	sint32 GetValue() const override { return value; }
	void SetFixedPaletteImpl(vdspan<const uint32> colors) override { palette.assign(colors.begin(),colors.end()); }
	void SetCustomPaletteKeyImpl(const char *s) override { customPaletteKey=s?s:""; }
	void Read(const ATPropertySet& p) override { uint32 color;if(!tag.empty()&&p.TryGetUint32(tag.c_str(),color))value=(sint32)(color&0xffffff);else value=-1; }
	void Write(ATPropertySet& p) const override { if(tag.empty())return;if(value<0)p.Unset(tag.c_str());else p.SetUint32(tag.c_str(),(uint32)value&0xffffff); }
};
class IntDropField final : public Field, public IATUIConfigIntDropDownView {
public:
	static constexpr Kind kKind=Kind::IntDrop;
	std::vector<std::pair<sint32,std::wstring>> choices;
	sint32 value=0;
	IATUIConfigIntDropDownView& AddChoice(sint32 v,const wchar_t *s) override { choices.emplace_back(v,s?s:L"");return *this; }
	sint32 GetValue() const override { return value; }
	void SetValue(sint32 v) override { value=v; }
	void Read(const ATPropertySet& p) override { if(!tag.empty())value=p.GetInt32(tag.c_str(),choices.empty()?0:choices.front().first); }
	void Write(ATPropertySet& p) const override { if(!tag.empty())p.SetInt32(tag.c_str(),value); }
};
class EnumDropField final : public Field, public IATUIConfigDropDownView {
public:
	static constexpr Kind kKind=Kind::EnumDrop;
	const ATEnumLookupTable *table=nullptr;
	std::vector<std::pair<uint32,std::wstring>> choices;
	uint32 defaultValue=0,value=0;
	IATUIConfigDropDownView& AddRawChoice(uint32 v,const wchar_t *s) override { choices.emplace_back(v,s?s:L"");return *this; }
	uint32 GetRawValue() const override { return value; }
	void SetRawValue(uint32 v) override { value=v; }
	void SetRawDefaultValue(uint32 v) override { defaultValue=v; }
	void Read(const ATPropertySet& p) override { uint32 v;if(!tag.empty()&&table&&p.TryGetEnum(*table,tag.c_str(),v))value=v;else value=defaultValue; }
	void Write(ATPropertySet& p) const override { if(!tag.empty()&&table)p.SetEnum(*table,tag.c_str(),value); }
};

class HeadlessView final : public IATUIConfigView {
public:
	std::vector<std::unique_ptr<Field>> fields;
	IATUIConfigCheckboxView& AddCheckbox() override { return Add<BoolField>(); }
	IATUIConfigPathView& AddPath() override { return Add<PathField>(); }
	IATUIConfigStringEditView& AddStringEdit() override { return Add<StringEditField>(); }
	IATUIConfigIntEditView& AddIntEdit() override { return Add<IntEditField>(); }
	IATUIConfigColorView& AddColor() override { return Add<ColorField>(); }
	IATUIConfigIntDropDownView& AddIntDropDown() override { return Add<IntDropField>(); }
	IATUIConfigDropDownView& AddDropDown(const ATEnumLookupTable& table) override { auto& field=Add<EnumDropField>();field.table=&table;field.defaultValue=table.mDefaultValue;return field; }
	void AddVerticalSpace() override {}
	void Read(const ATPropertySet& p) override { for(auto& field:fields)field->Read(p); }
	void Write(ATPropertySet& p) const override { for(auto& field:fields)field->Write(p); }
	template<class T> T& Find(const char *tag) const {
		for(auto& field:fields) {
			if(field->tag!=tag)
				continue;
			if(field->kind!=T::kKind)
				throw std::runtime_error(std::string("Wrong field type for binding: ")+tag);
			return static_cast<T&>(*field);
		}
		throw std::runtime_error(std::string("Missing field binding: ")+tag);
	}
private:
	template<class T> T& Add() { auto field=std::make_unique<T>();field->kind=T::kKind;auto& result=*field;fields.push_back(std::move(field));return result; }
};

void Build(HeadlessView& view,void (*builder)(IATUIConfigView&)) { builder(view); }
}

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
