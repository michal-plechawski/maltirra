// Renderer-independent fixture for declarative device configuration tests.
#ifndef f_ATTEST_GENERICCONFIGPORTABLEFIXTURE_H
#define f_ATTEST_GENERICCONFIGPORTABLEFIXTURE_H

#include <at/atcore/propertyset.h>
#include <uiconfvalidation.h>
#include <uiconfgeneric.h>
#include <vd2/system/text.h>
#include <algorithm>
#include <climits>
#include <cwchar>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace ATGenericConfigTest {
class Field : public virtual IATUIConfigPropView {
public:
	enum class Kind { Unknown, Bool, BoolDrop, Int, String, StringDrop, Path, Color, IntDrop, EnumDrop, Slider };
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
	vdfunction<bool(const ATPropertySet&)> readMapping;
	vdfunction<void(ATPropertySet&,bool)> writeMapping;
	void SetDefaultImpl(bool v) override { defaultValue=v; }
	void SetReadMappingImpl(vdfunction<bool(const ATPropertySet&)> mapping) override { readMapping=std::move(mapping); }
	void SetWriteMappingImpl(vdfunction<void(ATPropertySet&,bool)> mapping) override { writeMapping=std::move(mapping); }
	bool GetValue() const override { return value; }
	void SetValueImpl(bool v) override { value=v; }
	IATUIConfigCheckboxView& SetText(const wchar_t *s) override { text=s?s:L"";return *this; }
	void Read(const ATPropertySet& p) override { if(readMapping)value=readMapping(p);else if(!tag.empty())value=p.GetBool(tag.c_str(),defaultValue); }
	void Write(ATPropertySet& p) const override { if(writeMapping)writeMapping(p,value);else if(!tag.empty()){if(value==defaultValue)p.Unset(tag.c_str());else p.SetBool(tag.c_str(),value);} }
};

class BoolDropField final : public Field, public IATUIConfigBoolDropDownView {
public:
	static constexpr Kind kKind=Kind::BoolDrop;
	bool defaultValue=false,value=false;
	std::wstring falseText,trueText;
	vdfunction<bool(const ATPropertySet&)> readMapping;
	vdfunction<void(ATPropertySet&,bool)> writeMapping;
	void SetDefaultImpl(bool v) override { defaultValue=v; }
	void SetReadMappingImpl(vdfunction<bool(const ATPropertySet&)> mapping) override { readMapping=std::move(mapping); }
	void SetWriteMappingImpl(vdfunction<void(ATPropertySet&,bool)> mapping) override { writeMapping=std::move(mapping); }
	bool GetValue() const override { return value; }
	void SetValueImpl(bool v) override { value=v; }
	IATUIConfigBoolDropDownView& SetChoices(const wchar_t *whenFalse,const wchar_t *whenTrue) override { falseText=whenFalse?whenFalse:L"";trueText=whenTrue?whenTrue:L"";return *this; }
	void Read(const ATPropertySet& p) override { if(readMapping)value=readMapping(p);else if(!tag.empty())value=p.GetBool(tag.c_str(),defaultValue); }
	void Write(ATPropertySet& p) const override { if(writeMapping)writeMapping(p,value);else if(!tag.empty()){if(value==defaultValue)p.Unset(tag.c_str());else p.SetBool(tag.c_str(),value);} }
};

class IntField : public Field, public virtual IATUIConfigIntView {
public:
	static constexpr Kind kKind=Kind::Int;
	sint32 defaultValue=0,value=0,minValue=INT32_MIN,maxValue=INT32_MAX;
	bool writeDefault=false;
	vdfunction<sint32(const ATPropertySet&)> readMapping;
	vdfunction<void(ATPropertySet&,sint32)> writeMapping;
	void SetDefaultImpl(sint32 v,bool write) override { defaultValue=v;writeDefault=write; }
	void SetReadMappingImpl(vdfunction<sint32(const ATPropertySet&)> mapping) override { readMapping=std::move(mapping); }
	void SetWriteMappingImpl(vdfunction<void(ATPropertySet&,sint32)> mapping) override { writeMapping=std::move(mapping); }
	sint32 GetValue() const override { return value; }
	void SetValueImpl(sint32 v) override { value=v; }
	void SetRange(sint32 minValue_,sint32 maxValue_) { minValue=minValue_;maxValue=maxValue_; }
	void Read(const ATPropertySet& p) override { if(readMapping)value=readMapping(p);else if(!tag.empty())value=p.GetInt32(tag.c_str(),defaultValue); }
	void Write(ATPropertySet& p) const override { if(writeMapping)writeMapping(p,value);else if(!tag.empty()){if(writeDefault||value!=defaultValue)p.SetInt32(tag.c_str(),value);else p.Unset(tag.c_str());} }
};
class IntEditField final : public IntField, public IATUIConfigIntEditView {
public:
	IATUIConfigIntEditView& SetRange(sint32 minValue,sint32 maxValue) override { IntField::SetRange(minValue,maxValue);return *this; }
	void Write(ATPropertySet& p) const override {
		const bool mappedAndDisabled=writeMapping&&enabled&&!IsEnabled();
		if(!mappedAndDisabled&&(value<minValue||value>maxValue))throw std::invalid_argument("Integer value outside configured range");
		if(writeMapping)writeMapping(p,value);
		else if(!tag.empty()){if(writeDefault||value!=defaultValue)p.SetInt32(tag.c_str(),value);else p.Unset(tag.c_str());}
	}
};

class SliderField final : public IntField, public IATUIConfigSliderView {
public:
	static constexpr Kind kKind=Kind::Slider;
	sint32 page=0,displayOffset=0;
	std::wstring displaySuffix;
	vdfunction<bool()> displayEnable;
	void SetDisplaySuffixImpl(const wchar_t *suffix) override { displaySuffix=suffix?suffix:L""; }
	void SetDisplayEnableExprImpl(vdfunction<bool()> fn) override { displayEnable=std::move(fn); }
	void SetValueImpl(sint32 value_) override { value=std::clamp(value_,minValue,maxValue); }
	void Read(const ATPropertySet& p) override {
		if(readMapping)
			value=std::clamp(readMapping(p),minValue,maxValue);
		else if(!tag.empty()) {
			const uint32 raw=p.GetUint32(tag.c_str(),(uint32)defaultValue);
			value=(sint32)std::clamp<sint64>((sint64)raw,minValue,maxValue);
		}
	}
	void Write(ATPropertySet& p) const override { if(writeMapping)writeMapping(p,value);else if(!tag.empty()){if(writeDefault||value!=defaultValue)p.SetUint32(tag.c_str(),(uint32)value);else p.Unset(tag.c_str());} }
	IATUIConfigSliderView& SetRange(sint32 minValue_,sint32 maxValue_) override { IntField::SetRange(minValue_,maxValue_);value=std::clamp(value,minValue,maxValue);return *this; }
	IATUIConfigSliderView& SetPage(sint32 page_) override { page=page_;return *this; }
	IATUIConfigSliderView& SetDisplayOffset(sint32 offset) override { displayOffset=offset;return *this; }
};

class StringField : public Field, public virtual IATUIConfigStringView {
public:
	static constexpr Kind kKind=Kind::String;
	std::wstring defaultValue,value;
	bool writeDefault=false,required=false;
	vdfunction<bool(VDStringW&)> validation;
	std::wstring validationMessage;
	const wchar_t *GetValue() const override { return value.c_str(); }
	void SetValueImpl(const wchar_t *s) override { value=s?s:L""; }
	void SetDefaultImpl(const wchar_t *s,bool write) override { defaultValue=s?s:L"";writeDefault=write; }
	void SetRequiredImpl(bool required_) override { required=required_; }
	void SetValidationImpl(vdfunction<bool(VDStringW&)> fn,const wchar_t *message) override { validation=std::move(fn);validationMessage=message?message:L""; }
	void Read(const ATPropertySet& p) override { if(!tag.empty())value=p.GetString(tag.c_str(),defaultValue.c_str()); }
	void Write(ATPropertySet& p) const override {
		VDStringW candidate(value.c_str());
		if(validation&&!validation(candidate)) {
			const VDStringW messageText=validationMessage.empty()?VDStringW(L"Invalid text value."):VDStringW(validationMessage.c_str());
			const VDStringA message=VDTextWToU8(messageText);
			throw std::invalid_argument(message.c_str());
		}
		if(!ATUIConfigIsTextValid(candidate.c_str(),required))throw std::invalid_argument("This text field is required.");
		if(tag.empty())return;
		if(writeDefault||std::wstring(candidate.c_str())!=defaultValue)p.SetString(tag.c_str(),candidate.c_str());else p.Unset(tag.c_str());
	}
};
class StringEditField final : public StringField, public IATUIConfigStringEditView {};
class StringDropDownField final : public StringField, public IATUIConfigStringDropDownView {
public:
	static constexpr Kind kKind=Kind::StringDrop;
	std::vector<std::pair<std::wstring,std::wstring>> choices;
	IATUIConfigStringDropDownView& AddChoice(const wchar_t *value_,const wchar_t *label_) override { choices.emplace_back(value_?value_:L"",label_?label_:L"");return *this; }
	sint32 GetSelectionIndex() const { for(size_t i=0;i<choices.size();++i)if(choices[i].first==value)return (sint32)i;return -1; }
};
class PathField final : public StringField, public IATUIConfigPathView {
public:
	static constexpr Kind kKind=Kind::Path;
	bool image=false,save=false,directory=false;
	uint32 browseKey=0;
	std::wstring browseCaption,defaultExtension;
	std::vector<std::wstring> filterEntries;
	IATUIConfigPathView& SetBrowseCaption(const wchar_t *s) override { browseCaption=s?s:L"";return *this; }
	IATUIConfigPathView& SetBrowseKey(uint32 key) override { browseKey=key;return *this; }
	IATUIConfigPathView& SetDirectory() override { directory=true;return *this; }
	IATUIConfigPathView& SetSave() override { save=true;return *this; }
	IATUIConfigPathView& SetType(const wchar_t *filter,const wchar_t *extension) override {
		defaultExtension=extension?extension:L"";
		filterEntries.clear();
		for(const wchar_t *entry=filter;entry&&*entry;entry+=std::wcslen(entry)+1)
			filterEntries.emplace_back(entry);
		return *this;
	}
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
	sint32 value=0,defaultValue=0;
	bool hasDefault=false;
	vdfunction<sint32(const ATPropertySet&)> readMapping;
	vdfunction<void(ATPropertySet&,sint32)> writeMapping;
	IATUIConfigIntDropDownView& AddChoice(sint32 v,const wchar_t *s) override { choices.emplace_back(v,s?s:L"");return *this; }
	IATUIConfigIntDropDownView& SetDefault(sint32 v) override { defaultValue=v;hasDefault=true;return *this; }
	IATUIConfigIntDropDownView& SetReadMapping(vdfunction<sint32(const ATPropertySet&)> mapping) override { readMapping=std::move(mapping);return *this; }
	IATUIConfigIntDropDownView& SetWriteMapping(vdfunction<void(ATPropertySet&,sint32)> mapping) override { writeMapping=std::move(mapping);return *this; }
	sint32 GetValue() const override { return value; }
	sint32 Normalize(sint32 v) const {
		if(choices.empty())return v;
		for(const auto& choice:choices)if(choice.first==v)return v;
		if(hasDefault)for(const auto& choice:choices)if(choice.first==defaultValue)return defaultValue;
		return choices.front().first;
	}
	void SetValue(sint32 v) override { value=Normalize(v); }
	void Read(const ATPropertySet& p) override { if(tag.empty()&&!readMapping)return;const sint32 stored=readMapping?readMapping(p):p.GetInt32(tag.c_str(),hasDefault?defaultValue:choices.empty()?0:choices.front().first);value=Normalize(stored); }
	void Write(ATPropertySet& p) const override { if(writeMapping)writeMapping(p,value);else if(!tag.empty())p.SetInt32(tag.c_str(),value); }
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
	IATUIConfigBoolDropDownView& AddBoolDropDown() override { return Add<BoolDropField>(); }
	IATUIConfigPathView& AddPath() override { return Add<PathField>(); }
	IATUIConfigStringEditView& AddStringEdit() override { return Add<StringEditField>(); }
	IATUIConfigStringDropDownView& AddStringDropDown() override { return Add<StringDropDownField>(); }
	IATUIConfigIntEditView& AddIntEdit() override { return Add<IntEditField>(); }
	IATUIConfigSliderView& AddSlider() override { return Add<SliderField>(); }
	IATUIConfigColorView& AddColor() override { return Add<ColorField>(); }
	IATUIConfigIntDropDownView& AddIntDropDown() override { return Add<IntDropField>(); }
	IATUIConfigDropDownView& AddDropDown(const ATEnumLookupTable& table) override { auto& field=Add<EnumDropField>();field.table=&table;field.defaultValue=table.mDefaultValue;return field; }
	void AddVerticalSpace() override {}
	void Read(const ATPropertySet& p) override { for(auto& field:fields)field->Read(p); }
	void Write(ATPropertySet& p) const override { ATPropertySet draft=p;for(auto& field:fields)field->Write(draft);p=std::move(draft); }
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

inline void Build(HeadlessView& view,void (*builder)(IATUIConfigView&)) { builder(view); }
}

#endif
