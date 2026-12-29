#import <AppKit/AppKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#include <at/atcore/propertyset.h>
#include <at/atcore/enumparseimpl.h>
#include <devicemanager.h>
#include <uiconfgeneric.h>
#include <uiconfvalidation.h>
#include <vd2/system/VDString.h>
#include <vd2/system/text.h>
#include <algorithm>
#include <climits>
#include <cstring>
#include <memory>
#include <string>
#include <stdexcept>
#include <cwchar>
#include <cmath>
#include <vector>

namespace {
NSString *ToNSString(const wchar_t *s) {
	if (!s) return @"";
	VDStringA utf8=VDTextWToU8(s,-1);
	return [NSString stringWithUTF8String:utf8.c_str()];
}
VDStringW ToWide(NSString *s) {
	if (!s) return VDStringW();
	const char *utf8=[s UTF8String];
	return VDTextU8ToW(utf8,(int)strlen(utf8));
}
NSString *ToLabel(const wchar_t *s) {
	VDStringW clean;
	for(;s&&*s;++s) { if(*s==L'&'&&s[1]==L'&') { clean.append(L"&"); ++s; } else if(*s!=L'&') clean.append(s,1); }
	return ToNSString(clean.c_str());
}
VDStringW CleanLabel(const VDStringW& label) {
	VDStringW clean;
	for(size_t i=0;i<label.size();++i) {
		if(label[i]==L'&' && i+1<label.size() && label[i+1]==L'&') { clean.append(L"&"); ++i; }
		else if(label[i]!=L'&') clean.append(label.c_str()+i,1);
	}
	return clean;
}
NSColor *ColorFromRGB(uint32 c) { return [NSColor colorWithCalibratedRed:((c >> 16) & 255) / 255.0 green:((c >> 8) & 255) / 255.0 blue:(c & 255) / 255.0 alpha:1.0]; }
uint32 RGBFromColor(NSColor *c) {
	c = [c colorUsingColorSpace:[NSColorSpace deviceRGBColorSpace]];
	return ((uint32)lrint([c redComponent] * 255) << 16) | ((uint32)lrint([c greenComponent] * 255) << 8) | (uint32)lrint([c blueComponent] * 255);
}

class MacView;
class Field {
public:
	virtual ~Field() = default;
	std::string tag;
	VDStringW label, help;
	NSControl *control = nil;
	std::vector<NSControl *> extraControls;
	NSView *row = nil;
	vdfunction<bool()> enable;
	virtual void Read(const ATPropertySet&) = 0;
	virtual void Write(ATPropertySet&) const = 0;
	virtual bool SyncFromControl() = 0;
	virtual void SyncToControl() = 0;
	virtual void UpdateEnable() { const bool state=!enable||enable();if(control)[control setEnabled:state];for(NSControl *c:extraControls)[c setEnabled:state]; }
	virtual void AssignTag(const char *s) { tag = s ? s : ""; if (control) control.identifier = [NSString stringWithUTF8String:tag.c_str()]; }
	virtual void AssignLabel(const wchar_t *s) { label = s ? s : L""; }
	virtual void AssignHelp(const wchar_t *s) { help = s ? s : L""; }
	virtual void AssignHelp(const wchar_t *c, const wchar_t *s) { AssignHelp(s); }
	void SetEnable(vdfunction<bool()> fn) { enable = std::move(fn); UpdateEnable(); }
};
class BoolField : public Field, public virtual IATUIConfigBoolView {
public:
	bool def=false, value=false;
	void SetDefaultImpl(bool v) override { def=v; }
	void SetReadMappingImpl(vdfunction<bool(const ATPropertySet&)> mapping) override { readMapping=std::move(mapping); }
	void SetWriteMappingImpl(vdfunction<void(ATPropertySet&,bool)> mapping) override { writeMapping=std::move(mapping); }
	bool GetValue() const override { return value; }
	void SetValueImpl(bool v) override { value=v; SyncToControl(); }
	void Read(const ATPropertySet& p) override { if(readMapping)value=readMapping(p);else if(!tag.empty())value=p.GetBool(tag.c_str(),def);SyncToControl(); }
	void Write(ATPropertySet& p) const override { if(writeMapping)writeMapping(p,value);else if(!tag.empty()) { if(value!=def) p.SetBool(tag.c_str(),value); else p.Unset(tag.c_str()); } }
	bool SyncFromControl() override { if(auto *b=(NSButton *)control) value=b.state==NSControlStateValueOn; return true; }
	void SyncToControl() override { if(control) ((NSButton *)control).state=value?NSControlStateValueOn:NSControlStateValueOff; }
	void SetTagImpl(const char *s) override { AssignTag(s); }
	void SetLabelImpl(const wchar_t *s) override { AssignLabel(s); }
	void SetHelpImpl(const wchar_t *s) override { AssignHelp(s); }
	void SetHelpImpl(const wchar_t *c,const wchar_t *s) override { AssignHelp(c,s); }
	void SetEnableExprImpl(vdfunction<bool()> f) override { SetEnable(std::move(f)); }
private:
	vdfunction<bool(const ATPropertySet&)> readMapping;
	vdfunction<void(ATPropertySet&,bool)> writeMapping;
};
class CheckboxField final : public BoolField, public IATUIConfigCheckboxView {
public:
	VDStringW text;
	IATUIConfigCheckboxView& SetText(const wchar_t *s) override { text=s?s:L""; if(control) ((NSButton *)control).title=ToNSString(text.c_str()); return *this; }
};
class BoolDropField final : public BoolField, public IATUIConfigBoolDropDownView {
public:
	VDStringW falseText{L"No"},trueText{L"Yes"};
	IATUIConfigBoolDropDownView& SetChoices(const wchar_t *f,const wchar_t *t) override {
		falseText=f?f:L"No"; trueText=t?t:L"Yes";
		if(control) {
			NSPopUpButton *popup=(NSPopUpButton *)control;
			[popup removeAllItems];
			[popup addItemWithTitle:ToLabel(falseText.c_str())];
			[popup addItemWithTitle:ToLabel(trueText.c_str())];
			SyncToControl();
		}
		return *this;
	}
	bool SyncFromControl() override {
		if(control) value=((NSPopUpButton *)control).indexOfSelectedItem==1;
		return true;
	}
	void SyncToControl() override {
		if(control) [(NSPopUpButton *)control selectItemAtIndex:value?1:0];
	}
};
class IntField : public Field, public virtual IATUIConfigIntView {
public:
	sint32 def=0,value=0,min=INT32_MIN,max=INT32_MAX; bool writeDefault=false;
	vdfunction<sint32(const ATPropertySet&)> readMapping;
	vdfunction<void(ATPropertySet&,sint32)> writeMapping;
	void SetReadMappingImpl(vdfunction<sint32(const ATPropertySet&)> mapping) override { readMapping=std::move(mapping); }
	void SetWriteMappingImpl(vdfunction<void(ATPropertySet&,sint32)> mapping) override { writeMapping=std::move(mapping); }
	void SetDefaultImpl(sint32 v,bool wd) override { def=v;writeDefault=wd; }
	sint32 GetValue() const override { return value; }
	void SetValueImpl(sint32 v) override { value=std::clamp(v,min,max);SyncToControl(); }
	void SetRange(sint32 a,sint32 b) { min=a;max=b; value=std::clamp(value,min,max);SyncToControl(); }
	void Read(const ATPropertySet& p) override { if(readMapping)value=readMapping(p);else if(!tag.empty())value=p.GetInt32(tag.c_str(),def);SyncToControl(); }
	void Write(ATPropertySet& p) const override { if(writeMapping)writeMapping(p,value);else if(!tag.empty()) { if(writeDefault||value!=def)p.SetInt32(tag.c_str(),value);else p.Unset(tag.c_str()); } }
	bool SyncFromControl() override { if(!control)return true; const VDStringW text=ToWide(((NSTextField *)control).stringValue);return ATUIConfigTryParseInt(text.c_str(),min,max,value); }
	void SyncToControl() override { if(control)((NSTextField *)control).stringValue=[NSString stringWithFormat:@"%d",value]; }
	void SetTagImpl(const char *s) override { AssignTag(s); }
	void SetLabelImpl(const wchar_t *s) override { AssignLabel(s); }
	void SetHelpImpl(const wchar_t *s) override { AssignHelp(s); }
	void SetHelpImpl(const wchar_t *c,const wchar_t *s) override { AssignHelp(c,s); }
	void SetEnableExprImpl(vdfunction<bool()> f) override { SetEnable(std::move(f)); }
};
class IntEditField final : public IntField, public IATUIConfigIntEditView {
public:
	IATUIConfigIntEditView& SetRange(sint32 a,sint32 b) override { IntField::SetRange(a,b);return *this; }
	bool SyncFromControl() override {
		if(!control)return true;
		const VDStringW text=ToWide(((NSTextField *)control).stringValue);
		const bool mappedAndDisabled=writeMapping&&enable&&!enable();
		if(mappedAndDisabled)return true;
		return ATUIConfigTryParseInt(text.c_str(),min,max,value);
	}
};
class SliderField final : public IntField, public IATUIConfigSliderView {
public:
	sint32 page=1,displayOffset=0;
	VDStringW displaySuffix;
	NSTextField *valueLabel=nil;
	vdfunction<bool()> displayEnable;
	IATUIConfigSliderView& SetRange(sint32 a,sint32 b) override { IntField::SetRange(a,b);return *this; }
	IATUIConfigSliderView& SetPage(sint32 v) override { page=std::max<sint32>(1,v);return *this; }
	IATUIConfigSliderView& SetDisplayOffset(sint32 v) override { displayOffset=v;SyncToControl();return *this; }
	void SetDisplaySuffixImpl(const wchar_t *suffix) override { displaySuffix=suffix?suffix:L"";SyncDisplayLabel(); }
	void SetDisplayEnableExprImpl(vdfunction<bool()> fn) override { displayEnable=std::move(fn); }
	void Read(const ATPropertySet& properties) override {
		if(readMapping)
			value=std::clamp(readMapping(properties),min,max);
		else {
			const uint32 rawValue=tag.empty() ? (uint32)std::max<sint32>(0,def) : properties.GetUint32(tag.c_str(),(uint32)std::max<sint32>(0,def));
			value=(sint32)std::clamp<uint64>(rawValue,(uint64)std::max<sint32>(0,min),(uint64)std::max<sint32>(0,max));
		}
		SyncToControl();
	}
	void Write(ATPropertySet& properties) const override {
		if(writeMapping)
			writeMapping(properties,value);
		else if(!tag.empty()) {
			if(writeDefault||value!=def)properties.SetUint32(tag.c_str(),(uint32)value);
			else properties.Unset(tag.c_str());
		}
	}
	bool SyncFromControl() override {
		if(control) value=(sint32)std::clamp<sint64>((sint64)llround(((NSSlider *)control).doubleValue),min,max);
		SyncDisplayLabel();
		return true;
	}
	void SyncToControl() override {
		if(control) ((NSSlider *)control).doubleValue=value;
		SyncDisplayLabel();
	}
	void UpdateEnable() override {
		IntField::UpdateEnable();
		if(valueLabel) valueLabel.enabled=(!enable||enable())&&(!displayEnable||displayEnable());
	}
	void SyncDisplayLabel() { if(valueLabel)valueLabel.stringValue=[NSString stringWithFormat:@"%d%@",value+displayOffset,ToNSString(displaySuffix.c_str())]; }
};
class StringField : public Field, public virtual IATUIConfigStringView {
public:
	VDStringW def,value;bool writeDefault=false,required=false;
	vdfunction<bool(VDStringW&)> validation;
	VDStringW validationMessage;
	const wchar_t *GetValue() const override{return value.c_str();}
	void SetValueImpl(const wchar_t *s) override{value=s?s:L"";SyncToControl();}
	void SetDefaultImpl(const wchar_t *s,bool wd) override{def=s?s:L"";writeDefault=wd;}
	void Read(const ATPropertySet&p)override{if(!tag.empty())value=p.GetString(tag.c_str(),def.c_str());SyncToControl();}
	void Write(ATPropertySet&p)const override {
		VDStringW candidate=value;
		if(validation&&!validation(candidate)) {
			const VDStringW messageText=validationMessage.empty()?VDStringW(L"Invalid text value."):validationMessage;
			const VDStringA message=VDTextWToU8(messageText);
			throw std::invalid_argument(message.c_str());
		}
		if(!ATUIConfigIsTextValid(candidate.c_str(),required)) {
			const VDStringW fieldLabel=CleanLabel(label.empty()?VDStringW(L"Value"):label);
			VDStringW message;
			message.sprintf(L"%ls: enter a value.",fieldLabel.c_str());
			throw std::invalid_argument(VDTextWToU8(message).c_str());
		}
		if(!tag.empty()) { if(writeDefault||candidate!=def)p.SetString(tag.c_str(),candidate.c_str());else p.Unset(tag.c_str()); }
	}
	bool SyncFromControl()override{if(control)value=ToWide(((NSTextField *)control).stringValue);return true;}
	void SyncToControl()override{if(control)((NSTextField *)control).stringValue=ToNSString(value.c_str());}
	void SetRequiredImpl(bool v) override { required=v; }
	void SetValidationImpl(vdfunction<bool(VDStringW&)> fn,const wchar_t *message) override { validation=std::move(fn);validationMessage=message?message:L""; }
	void SetTagImpl(const char*s)override{AssignTag(s);} void SetLabelImpl(const wchar_t*s)override{AssignLabel(s);} void SetHelpImpl(const wchar_t*s)override{AssignHelp(s);} void SetHelpImpl(const wchar_t*c,const wchar_t*s)override{AssignHelp(c,s);} void SetEnableExprImpl(vdfunction<bool()> f)override{SetEnable(std::move(f));}
};
class StringEditField final : public StringField, public IATUIConfigStringEditView {};
class StringDropDownField final : public StringField, public IATUIConfigStringDropDownView {
public:
	struct Choice { VDStringW value; VDStringW label; };
	std::vector<Choice> choices;
	IATUIConfigStringDropDownView& AddChoice(const wchar_t *value_,const wchar_t *label_) override {
		auto& choice=choices.emplace_back();
		choice.value=value_?value_:L"";
		choice.label=label_?label_:L"";
		if(control) [(NSComboBox *)control addItemWithObjectValue:ToNSString(choices.back().label.c_str())];
		SyncToControl();
		return *this;
	}
	bool SyncFromControl() override {
		if(!control)return true;
		NSComboBox *combo=(NSComboBox *)control;
		const VDStringW caption=ToWide(combo.stringValue);
		const NSInteger index=combo.indexOfSelectedItem;
		if(index>=0&&(size_t)index<choices.size()&&[combo.stringValue isEqualToString:ToNSString(choices[index].label.c_str())])
			value=choices[index].value;
		else
			value=caption;
		return true;
	}
	void SyncToControl() override {
		if(!control)return;
		NSComboBox *combo=(NSComboBox *)control;
		NSInteger index=-1;
		for(size_t i=0;i<choices.size();++i)if(choices[i].value==value){index=(NSInteger)i;break;}
		if(index>=0) [combo selectItemAtIndex:index];
		else if(combo.indexOfSelectedItem>=0) [combo deselectItemAtIndex:combo.indexOfSelectedItem];
		combo.stringValue=ToNSString(index>=0?choices[(size_t)index].label.c_str():value.c_str());
	}
};
class ColorField final : public Field, public IATUIConfigColorView {
public:
	sint32 value=-1;std::vector<uint32> palette;std::string paletteKey;NSButton *enableCheck=nil;NSPopUpButton *palettePopup=nil;
	void UpdateEnable() override {
		Field::UpdateEnable();
		const bool active=(!enable||enable()) && value>=0;
		if(control) control.enabled=active;
		if(palettePopup) palettePopup.enabled=active;
	}
	sint32 GetValue()const override{return value;} void SetValueImpl(sint32 v)override{value=v;SyncToControl();}
	void SetFixedPaletteImpl(vdspan<const uint32> c)override{palette.assign(c.begin(),c.end());}
	void SetCustomPaletteKeyImpl(const char*k)override{paletteKey=k?k:"";}
	void LoadCustomPalette(){
		if(paletteKey.empty())return;
		NSString *key=[NSString stringWithFormat:@"Altirra.GenericConfig.Palette.%s",paletteKey.c_str()];
		for(NSNumber *number in [[NSUserDefaults standardUserDefaults] arrayForKey:key]){
			uint32 color=number.unsignedIntValue&0xffffff;
			if(std::find(palette.begin(),palette.end(),color)==palette.end())palette.push_back(color);
		}
	}
	void RememberCustomColor(uint32 color){
		if(paletteKey.empty()||std::find(palette.begin(),palette.end(),color)!=palette.end())return;
		palette.push_back(color);
		NSMutableArray *colors=[NSMutableArray array];
		for(uint32 value:palette) [colors addObject:@(value)];
		NSString *key=[NSString stringWithFormat:@"Altirra.GenericConfig.Palette.%s",paletteKey.c_str()];
		[[NSUserDefaults standardUserDefaults] setObject:colors forKey:key];
	}
	void Read(const ATPropertySet&p)override{uint32 v;if(!tag.empty()&&p.TryGetUint32(tag.c_str(),v))value=(sint32)(v&0xffffff);SyncToControl();}
	void Write(ATPropertySet&p)const override{if(!tag.empty()) { if(value>=0)p.SetUint32(tag.c_str(),(uint32)value&0xffffff);else p.Unset(tag.c_str()); }}
	bool SyncFromControl() override {
		if(enableCheck && enableCheck.state!=NSControlStateValueOn) {
			value=-1;
			return true;
		}
		if(palettePopup && palettePopup.indexOfSelectedItem>=0 && (size_t)palettePopup.indexOfSelectedItem<palette.size())
			value=(sint32)palette[palettePopup.indexOfSelectedItem];
		else if(control)
			value=(sint32)RGBFromColor(((NSColorWell *)control).color);
		return true;
	}
	void SyncToControl() override {
		if(enableCheck)
			enableCheck.state=value>=0?NSControlStateValueOn:NSControlStateValueOff;
		if(control) {
			((NSColorWell *)control).enabled=value>=0;
			if(value>=0)((NSColorWell *)control).color=ColorFromRGB((uint32)value);
		}
		if(palettePopup) {
			[palettePopup selectItemAtIndex:-1];
			if(value>=0)for(size_t i=0;i<palette.size();++i)if(palette[i]==(uint32)value) {
				[palettePopup selectItemAtIndex:(NSInteger)i];
				break;
			}
		}
	}
	void SetTagImpl(const char*s)override{AssignTag(s);} void SetLabelImpl(const wchar_t*s)override{AssignLabel(s);} void SetHelpImpl(const wchar_t*s)override{AssignHelp(s);} void SetHelpImpl(const wchar_t*c,const wchar_t*s)override{AssignHelp(c,s);} void SetEnableExprImpl(vdfunction<bool()>f)override{SetEnable(std::move(f));}
};
class IntDropField final : public Field, public IATUIConfigIntDropDownView {
public:
	std::vector<std::pair<sint32,VDStringW>> choices;sint32 value=0,defaultValue=0;bool hasDefault=false;vdfunction<sint32(const ATPropertySet&)> readMapping;vdfunction<void(ATPropertySet&,sint32)> writeMapping;
	IATUIConfigIntDropDownView& AddChoice(sint32 v,const wchar_t*s)override{choices.emplace_back(v,s?s:L"");if(control)[(NSPopUpButton *)control addItemWithTitle:ToNSString(s)];return *this;}
	IATUIConfigIntDropDownView& SetDefault(sint32 v)override{defaultValue=v;hasDefault=true;return *this;}
	IATUIConfigIntDropDownView& SetReadMapping(vdfunction<sint32(const ATPropertySet&)> mapping)override{readMapping=std::move(mapping);return *this;}
	IATUIConfigIntDropDownView& SetWriteMapping(vdfunction<void(ATPropertySet&,sint32)> mapping)override{writeMapping=std::move(mapping);return *this;}
	sint32 Normalize(sint32 v) const {
		if(choices.empty())return v;
		for(const auto& choice:choices)if(choice.first==v)return v;
		if(hasDefault)for(const auto& choice:choices)if(choice.first==defaultValue)return defaultValue;
		return choices.front().first;
	}
	sint32 GetValue()const override{return value;}void SetValue(sint32 v)override{value=Normalize(v);SyncToControl();}
	void Read(const ATPropertySet&p)override{if(readMapping)value=Normalize(readMapping(p));else if(!tag.empty())value=Normalize(p.GetInt32(tag.c_str(),hasDefault?defaultValue:choices.empty()?0:choices.front().first));SyncToControl();}
	void Write(ATPropertySet&p)const override{if(writeMapping)writeMapping(p,value);else if(!tag.empty())p.SetInt32(tag.c_str(),value);}
	bool SyncFromControl()override{if(control){NSInteger i=((NSPopUpButton *)control).indexOfSelectedItem;if(i>=0&&(size_t)i<choices.size())value=choices[i].first;}return true;}
	void SyncToControl()override{if(control){for(size_t i=0;i<choices.size();++i)if(choices[i].first==value){[(NSPopUpButton *)control selectItemAtIndex:(NSInteger)i];break;}}}
	void SetTagImpl(const char*s)override{AssignTag(s);}void SetLabelImpl(const wchar_t*s)override{AssignLabel(s);}void SetHelpImpl(const wchar_t*s)override{AssignHelp(s);}void SetHelpImpl(const wchar_t*c,const wchar_t*s)override{AssignHelp(c,s);}void SetEnableExprImpl(vdfunction<bool()>f)override{SetEnable(std::move(f));}
};
class EnumDropField final : public Field, public IATUIConfigDropDownView {
public:
	std::vector<std::pair<uint32,VDStringW>> choices;uint32 value=0,def=0;const ATEnumLookupTable *table=nullptr;
	IATUIConfigDropDownView& AddRawChoice(uint32 v,const wchar_t*s)override{choices.emplace_back(v,s?s:L"");if(control)[(NSPopUpButton *)control addItemWithTitle:ToNSString(s)];return *this;}
	uint32 GetRawValue()const override{return value;}void SetRawValue(uint32 v)override{value=v;SyncToControl();}void SetRawDefaultValue(uint32 v)override{def=v;}
	void Read(const ATPropertySet&p)override{uint32 v;if(table&&!tag.empty()&&p.TryGetEnum(*table,tag.c_str(),v))value=v;else value=def;SyncToControl();}
	void Write(ATPropertySet&p)const override{if(table&&!tag.empty())p.SetEnum(*table,tag.c_str(),value);}
	bool SyncFromControl()override{if(control){NSInteger i=((NSPopUpButton *)control).indexOfSelectedItem;if(i>=0&&(size_t)i<choices.size())value=choices[i].first;}return true;}
	void SyncToControl()override{if(control){for(size_t i=0;i<choices.size();++i)if(choices[i].first==value){[(NSPopUpButton *)control selectItemAtIndex:(NSInteger)i];break;}}}
	void SetTagImpl(const char*s)override{AssignTag(s);}void SetLabelImpl(const wchar_t*s)override{AssignLabel(s);}void SetHelpImpl(const wchar_t*s)override{AssignHelp(s);}void SetHelpImpl(const wchar_t*c,const wchar_t*s)override{AssignHelp(c,s);}void SetEnableExprImpl(vdfunction<bool()>f)override{SetEnable(std::move(f));}
};
class SpaceField final : public Field {
public:
	void Read(const ATPropertySet&) override {} void Write(ATPropertySet&) const override {} bool SyncFromControl() override { return true; } void SyncToControl() override {}
};
class PathField final : public StringField, public IATUIConfigPathView {
public:
	VDStringW caption,ext;bool save=false,image=false,directory=false;std::vector<NSString *> types;uint32 key=0;
	PathField() { caption=L"Browse…"; }
	IATUIConfigPathView& SetBrowseCaption(const wchar_t*s)override{caption=s?s:L"Browse…";return *this;}IATUIConfigPathView& SetBrowseKey(uint32 k)override{key=k;return *this;}IATUIConfigPathView& SetSave()override{save=true;return *this;}
	IATUIConfigPathView& SetDirectory()override{directory=true;return *this;}
	IATUIConfigPathView& SetType(const wchar_t *filter,const wchar_t *extension) override {
		ext=extension?extension:L"";
		if(filter) {
			VDStringW filterString(filter);
			const wchar_t *p=filterString.c_str();
			while((p=wcsstr(p,L"*."))) {
				p+=2;
				const wchar_t *begin=p;
				while(*p && *p!=L';' && *p!=L' ' && *p!=L'\t' && *p!=L'\r' && *p!=L'\n')
					++p;
				if(p>begin)
					types.push_back(ToNSString(VDStringW(begin,(size_t)(p-begin)).c_str()));
			}
		}
		return *this;
	}
	IATUIConfigPathView& SetTypeImage()override{image=true;return *this;}
};

}
@interface ATGenericBrowseTarget : NSObject { @public void *fieldPtr; }
-(void)browse:(id)sender;
-(void)applySelection:(NSURL *)url;
@end
@implementation ATGenericBrowseTarget
-(void)browse:(id)sender {
	PathField *field=(PathField *)fieldPtr;
	if(!field) return;

	NSOpenPanel *open=[NSOpenPanel openPanel];
	NSSavePanel *panel=(!field->directory&&field->save) ? [NSSavePanel savePanel] : open;
	panel.title=ToNSString(field->caption.c_str());
	if(field->directory) {
		[open setCanChooseFiles:NO];
		[open setCanChooseDirectories:YES];
		[open setAllowsMultipleSelection:NO];
	} else if(field->save) {
		NSString *currentPath=ToNSString(field->value.c_str());
		if(currentPath.length) {
			NSURL *currentURL=[NSURL fileURLWithPath:currentPath];
			panel.nameFieldStringValue=currentURL.lastPathComponent;
			panel.directoryURL=currentURL.URLByDeletingLastPathComponent;
		}
	} else {
		[open setCanChooseFiles:YES];
		[open setCanChooseDirectories:NO];
		[open setAllowsMultipleSelection:NO];
	}
	if(field->key) {
		NSString *key=[NSString stringWithFormat:@"Altirra.GenericConfig.Directory.%u",field->key];
		NSString *path=[[NSUserDefaults standardUserDefaults] stringForKey:key];
		if(path.length)panel.directoryURL=[NSURL fileURLWithPath:path isDirectory:YES];
	}
	if(field->directory) {
		NSString *currentPath=ToNSString(field->value.c_str());
		if(currentPath.length)
			panel.directoryURL=[NSURL fileURLWithPath:currentPath isDirectory:YES];
	}

	if(!field->directory&&field->image) {
		[panel setAllowedContentTypes:@[
			[UTType typeWithFilenameExtension:@"png"],
			[UTType typeWithFilenameExtension:@"jpg"],
			[UTType typeWithFilenameExtension:@"jpeg"]
		]];
	} else if(!field->directory&&!field->types.empty()) {
		NSMutableArray *allowed=[NSMutableArray array];
		for(NSString *extension : field->types) {
			if(UTType *type=[UTType typeWithFilenameExtension:extension])
				[allowed addObject:type];
		}
		if(allowed.count)
			[panel setAllowedContentTypes:allowed];
	}

	if([panel runModal]==NSModalResponseOK)
		[self applySelection:panel.URL];
}
-(void)applySelection:(NSURL *)url {
	PathField *field=(PathField *)fieldPtr;
	if(!field || !url.isFileURL || !url.path.length) return;
	field->value=ToWide(url.path);
	field->SyncToControl();
	if(field->key) {
		NSString *key=[NSString stringWithFormat:@"Altirra.GenericConfig.Directory.%u",field->key];
		NSString *directoryPath=field->directory?url.path:url.URLByDeletingLastPathComponent.path;
		[[NSUserDefaults standardUserDefaults] setObject:directoryPath forKey:key];
	}
}
@end

@interface ATGenericChangeTarget : NSObject { @public void *viewPtr; }
-(void)changed:(id)sender;
@end

namespace {
class MacView final : public IATUIConfigView {
public:
	std::vector<std::unique_ptr<Field>> fields;
	std::vector<id> targets;
	~MacView() { for(id target:targets)[target release]; }
	void RefreshFields() { for(auto& f:fields) { f->SyncFromControl(); f->UpdateEnable(); } }
	NSView *Build() {
		NSStackView *stack=[[NSStackView alloc] initWithFrame:NSMakeRect(0,0,500,40)];
		stack.orientation=NSUserInterfaceLayoutOrientationVertical;
		stack.alignment=NSLayoutAttributeLeading;
		stack.spacing=10;
		stack.edgeInsets=NSEdgeInsetsMake(10,12,10,12);
		for(auto& f:fields) {
			NSView *row=[[NSView alloc] initWithFrame:NSMakeRect(0,0,470,30)];
			row.translatesAutoresizingMaskIntoConstraints=NO;
			[row.widthAnchor constraintEqualToConstant:470].active=YES;
			[row.heightAnchor constraintEqualToConstant:dynamic_cast<SpaceField *>(f.get()) ? 10 : 30].active=YES;
			f->row=row;
			NSControl *control=nil;
			if(dynamic_cast<SpaceField *>(f.get())) {
				row.frame=NSMakeRect(0,0,470,10);
			} else if(auto *checkbox=dynamic_cast<CheckboxField *>(f.get())) {
				NSButton *button=[NSButton checkboxWithTitle:ToLabel(checkbox->text.c_str()) target:nil action:nil];
				button.frame=NSMakeRect(0,3,450,24);
				control=button;
				[row addSubview:button];
			} else {
				if(!f->label.empty()) {
					NSTextField *label=[NSTextField labelWithString:ToLabel(f->label.c_str())];
					label.frame=NSMakeRect(0,4,150,22);
					[row addSubview:label];
				}
				CGFloat x=f->label.empty()?0:160;
				if(auto *boolDrop=dynamic_cast<BoolDropField *>(f.get())) {
					NSPopUpButton *popup=[[NSPopUpButton alloc] initWithFrame:NSMakeRect(x,1,300,26) pullsDown:NO];
					[popup addItemWithTitle:ToLabel(boolDrop->falseText.c_str())];
					[popup addItemWithTitle:ToLabel(boolDrop->trueText.c_str())];
					control=popup;
				} else if(dynamic_cast<IntDropField *>(f.get()) || dynamic_cast<EnumDropField *>(f.get())) {
					NSPopUpButton *popup=[[NSPopUpButton alloc] initWithFrame:NSMakeRect(x,1,300,26) pullsDown:NO];
					if(auto *dropdown=dynamic_cast<IntDropField *>(f.get()))
						for(auto& choice:dropdown->choices)[popup addItemWithTitle:ToLabel(choice.second.c_str())];
					if(auto *dropdown=dynamic_cast<EnumDropField *>(f.get()))
						for(auto& choice:dropdown->choices)[popup addItemWithTitle:ToLabel(choice.second.c_str())];
					control=popup;
				} else if(auto *color=dynamic_cast<ColorField *>(f.get())) {
					color->LoadCustomPalette();
					NSButton *enabled=[NSButton checkboxWithTitle:@"Use" target:nil action:nil];
					enabled.frame=NSMakeRect(x,2,58,24);
					color->enableCheck=enabled;
					[row addSubview:enabled];
					color->extraControls.push_back(enabled);
					x+=62;
					if(!color->palette.empty()) {
						NSPopUpButton *palette=[[NSPopUpButton alloc] initWithFrame:NSMakeRect(x,1,145,26) pullsDown:NO];
						for(uint32 rgb:color->palette)[palette addItemWithTitle:[NSString stringWithFormat:@"#%06X",rgb]];
						color->palettePopup=palette;
						[row addSubview:palette];
						color->extraControls.push_back(palette);
						[palette release];
						x+=150;
					}
					control=[[NSColorWell alloc] initWithFrame:NSMakeRect(x,1,70,26)];
				} else if(auto *combo=dynamic_cast<StringDropDownField *>(f.get())) {
					NSComboBox *native=[[NSComboBox alloc] initWithFrame:NSMakeRect(x,1,300,26)];
					native.editable=YES;
					for(const auto& choice:combo->choices)
						[native addItemWithObjectValue:ToNSString(choice.label.c_str())];
					control=native;
				} else if(auto *path=dynamic_cast<PathField *>(f.get())) {
					NSTextField *text=[[NSTextField alloc] initWithFrame:NSMakeRect(x,1,245,26)];
					[row addSubview:text];
					NSButton *browse=[NSButton buttonWithTitle:@"Browse…" target:nil action:nil];
					browse.frame=NSMakeRect(x+250,1,80,26);
					ATGenericBrowseTarget *target=[[ATGenericBrowseTarget alloc] init];
					target->fieldPtr=path;
					browse.target=target;
					browse.action=@selector(browse:);
					targets.push_back(target);
					[row addSubview:browse];
					path->extraControls.push_back(browse);
					control=text;
					} else if(auto *slider=dynamic_cast<SliderField *>(f.get())) {
						NSSlider *native=[[NSSlider alloc] initWithFrame:NSMakeRect(x,1,220,26)];
						native.minValue=slider->min;
						native.maxValue=slider->max;
						native.continuous=YES;
						native.allowsTickMarkValuesOnly=NO;
						if(slider->max>slider->min) {
							native.numberOfTickMarks=(slider->max-slider->min)/slider->page+1;
						native.tickMarkPosition=NSTickMarkPositionBelow;
							((NSSliderCell *)native.cell).altIncrementValue=slider->page;
						}
						NSTextField *valueLabel=[NSTextField labelWithString:@""];
						valueLabel.frame=NSMakeRect(x+230,4,80,22);
						valueLabel.alignment=NSTextAlignmentRight;
						if(!slider->tag.empty()) valueLabel.identifier=[NSString stringWithFormat:@"%s.value",slider->tag.c_str()];
						slider->valueLabel=valueLabel;
						[row addSubview:valueLabel];
						control=native;
				} else {
					control=[[NSTextField alloc] initWithFrame:NSMakeRect(x,1,300,26)];
				}
				[row addSubview:control];
				[control release];
			}

			f->control=control;
			if(control) {
				if(!f->tag.empty())control.identifier=[NSString stringWithUTF8String:f->tag.c_str()];
				if(!f->help.empty())control.toolTip=ToNSString(f->help.c_str());
			}
			f->SyncToControl();
			f->UpdateEnable();
			for(NSControl *subcontrol:f->extraControls) {
				if(subcontrol.target)
					continue;
				ATGenericChangeTarget *target=[[ATGenericChangeTarget alloc] init];
				target->viewPtr=this;
				subcontrol.target=target;
				subcontrol.action=@selector(changed:);
				targets.push_back(target);
			}
			if(control) {
				ATGenericChangeTarget *target=[[ATGenericChangeTarget alloc] init];
				target->viewPtr=this;
				control.target=target;
				control.action=@selector(changed:);
				targets.push_back(target);
			}
			[stack addArrangedSubview:row];
			[row release];
		}
		[stack setFrameSize:NSMakeSize(500,std::max<CGFloat>(40,stack.fittingSize.height))];
		return [stack autorelease];
	}
	IATUIConfigCheckboxView& AddCheckbox()override{auto p=std::make_unique<CheckboxField>();auto&r=*p;fields.push_back(std::move(p));return r;}
	IATUIConfigBoolDropDownView& AddBoolDropDown()override{auto p=std::make_unique<BoolDropField>();auto&r=*p;fields.push_back(std::move(p));return r;}
	IATUIConfigPathView& AddPath()override{auto p=std::make_unique<PathField>();auto&r=*p;fields.push_back(std::move(p));return r;}
	IATUIConfigStringEditView& AddStringEdit()override{auto p=std::make_unique<StringEditField>();auto&r=*p;fields.push_back(std::move(p));return r;}
	IATUIConfigStringDropDownView& AddStringDropDown()override{auto p=std::make_unique<StringDropDownField>();auto&r=*p;fields.push_back(std::move(p));return r;}
	IATUIConfigIntEditView& AddIntEdit()override{auto p=std::make_unique<IntEditField>();auto&r=*p;fields.push_back(std::move(p));return r;}
	IATUIConfigSliderView& AddSlider()override{auto p=std::make_unique<SliderField>();auto&r=*p;fields.push_back(std::move(p));return r;}
	IATUIConfigColorView& AddColor()override{auto p=std::make_unique<ColorField>();auto&r=*p;fields.push_back(std::move(p));return r;}
	IATUIConfigIntDropDownView& AddIntDropDown()override{auto p=std::make_unique<IntDropField>();auto&r=*p;fields.push_back(std::move(p));return r;}
	IATUIConfigDropDownView& AddDropDown(const ATEnumLookupTable&t)override{auto p=std::make_unique<EnumDropField>();p->table=&t;p->def=t.mDefaultValue;auto&r=*p;fields.push_back(std::move(p));return r;}
	void AddVerticalSpace()override{fields.push_back(std::make_unique<SpaceField>());}
	void Read(const ATPropertySet&p)override{for(auto&f:fields)f->Read(p);}
	void Write(ATPropertySet& properties) const override {
		ATPropertySet draft=properties;
		for(auto& field:fields) {
			if(!field->SyncFromControl()) {
				VDStringW message(L"Check the entered value.");
				if(auto *integer=dynamic_cast<IntField *>(field.get())) {
					const VDStringW label=CleanLabel(integer->label.empty()?VDStringW(L"Value"):integer->label);
					message.sprintf(L"%ls: enter a whole number between %d and %d.",label.c_str(),integer->min,integer->max);
				} else if(auto *string=dynamic_cast<StringField *>(field.get());string&&string->required) {
					const VDStringW label=CleanLabel(string->label.empty()?VDStringW(L"Value"):string->label);
					message.sprintf(L"%ls: enter a value.",label.c_str());
				}
				throw std::invalid_argument(VDTextWToU8(message).c_str());
			}
			field->Write(draft);
		}
		properties=std::move(draft);
	}
};

}
@implementation ATGenericChangeTarget
-(void)changed:(id)sender {
	MacView *view=(MacView *)viewPtr;
	if(!view)return;
	for(auto& base:view->fields) {
		auto *color=dynamic_cast<ColorField *>(base.get());
		if(!color)continue;
		if(sender==color->control) {
			if(color->palettePopup)[color->palettePopup selectItemAtIndex:-1];
			color->RememberCustomColor(RGBFromColor(((NSColorWell *)color->control).color));
		} else if(sender==color->palettePopup && color->control) {
			NSInteger index=color->palettePopup.indexOfSelectedItem;
			if(index>=0 && (size_t)index<color->palette.size())
				((NSColorWell *)color->control).color=ColorFromRGB(color->palette[(size_t)index]);
		}
	}
	view->RefreshFields();
}
@end

static bool ShowGeneric(VDGUIHandle h, ATPropertySet& properties,const wchar_t*name,vdfunction<void(IATUIConfigView&)> fn,bool readProperties=true) {
	MacView view;
	fn(view);
	if(readProperties)
		view.Read(properties);
	NSView *content=view.Build();
	NSScrollView *scroll=[[NSScrollView alloc] initWithFrame:NSMakeRect(0,0,520,MIN(content.frame.size.height,560))];
	scroll.hasVerticalScroller=content.frame.size.height>560;
	scroll.documentView=content;
	NSAlert *alert=[[NSAlert alloc] init];
	alert.messageText=ToNSString(name);
	alert.accessoryView=scroll;
	[alert addButtonWithTitle:@"OK"];
	[alert addButtonWithTitle:@"Cancel"];
	bool accepted=false;
	for(;;) {
		NSInteger result=[alert runModal];
		if(result!=NSAlertFirstButtonReturn)break;
		ATPropertySet draft=properties;
		try {
			view.Write(draft);
			properties=std::move(draft);
			accepted=true;
			break;
		} catch(const std::invalid_argument& validationError) {
			NSAlert *error=[[NSAlert alloc] init];
			error.messageText=@"Check the entered values";
			error.informativeText=[NSString stringWithUTF8String:validationError.what()];
			[error addButtonWithTitle:@"OK"];
			[error runModal];
			[error release];
		}
	}
	[alert release];
	[scroll release];
	return accepted;
}

bool ATUIShowDialogGenericConfig(VDGUIHandle h,IATUIConfigController& controller) { ATPropertySet properties;return ShowGeneric(h,properties,L"Device configuration",[&](IATUIConfigView&v){controller.BuildDialog(v);},false); }
bool ATUIShowDialogGenericConfig(VDGUIHandle h,ATPropertySet&pset,const wchar_t*name,vdfunction<void(IATUIConfigView&)>fn){return ShowGeneric(h,pset,name,std::move(fn));}

bool ATUIConfDevBlackBoxFloppy(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevBlackBox(VDGUIHandle,ATPropertySet&);
bool ATUIConfDev1020(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevMultiplexer(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevPrinter(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevPrinterHLE(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevPipeSerial(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevVideoStillImage(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevNetSerial(VDGUIHandle,ATPropertySet&);
bool ATUIConfDev850(VDGUIHandle,ATPropertySet&);
bool ATUIConfDev850Full(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevSoundBoard(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevComputerEyes(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevParFileWriter(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevCorvus(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevXEP80(VDGUIHandle,ATPropertySet&);
bool ATUIConfDev815(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevSIDE3(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevVBXE(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevKMKJZIDE(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevCovox(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevKMKJZIDE2(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevATR8000(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevPercomRFD(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevPercomAT(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevPercomATSPD(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevAMDC(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevHDVirtFAT32(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevHappy810(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevDongle(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevVeronica(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevModem(VDGUIHandle,ATPropertySet&);
bool ATUIConfDev1030(VDGUIHandle,ATPropertySet&);
bool ATUIConfDev1030Full(VDGUIHandle,ATPropertySet&);
bool ATUIConfDev835(VDGUIHandle,ATPropertySet&);
bool ATUIConfDev835Full(VDGUIHandle,ATPropertySet&);
bool ATUIConfDev1400XL(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevPocketModem(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevSX212(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevMyIDE2(VDGUIHandle,ATPropertySet&);
bool ATUIConfDevDiskDriveFull(VDGUIHandle,ATPropertySet&);
void ATRegisterMacDeviceConfigurers(ATDeviceManager& manager) {
	manager.AddDeviceConfigurer("blackbox", ATUIConfDevBlackBox);
	manager.AddDeviceConfigurer("blackboxfloppy", ATUIConfDevBlackBoxFloppy);
	manager.AddDeviceConfigurer("1020", ATUIConfDev1020);
	manager.AddDeviceConfigurer("multiplexer", ATUIConfDevMultiplexer);
	manager.AddDeviceConfigurer("820", ATUIConfDevPrinter);
	manager.AddDeviceConfigurer("1025", ATUIConfDevPrinter);
	manager.AddDeviceConfigurer("1029", ATUIConfDevPrinter);
	manager.AddDeviceConfigurer("printer", ATUIConfDevPrinterHLE);
	manager.AddDeviceConfigurer("pipeserial", ATUIConfDevPipeSerial);
	manager.AddDeviceConfigurer("videostillimage", ATUIConfDevVideoStillImage);
	manager.AddDeviceConfigurer("netserial", ATUIConfDevNetSerial);
	manager.AddDeviceConfigurer("850", ATUIConfDev850);
	manager.AddDeviceConfigurer("850full", ATUIConfDev850Full);
	manager.AddDeviceConfigurer("soundboard", ATUIConfDevSoundBoard);
	manager.AddDeviceConfigurer("computereyes", ATUIConfDevComputerEyes);
	manager.AddDeviceConfigurer("parfilewriter", ATUIConfDevParFileWriter);
	manager.AddDeviceConfigurer("corvus", ATUIConfDevCorvus);
	manager.AddDeviceConfigurer("xep80", ATUIConfDevXEP80);
	manager.AddDeviceConfigurer("diskdrive815", ATUIConfDev815);
	manager.AddDeviceConfigurer("side3", ATUIConfDevSIDE3);
	manager.AddDeviceConfigurer("vbxe", ATUIConfDevVBXE);
	manager.AddDeviceConfigurer("kmkjzide", ATUIConfDevKMKJZIDE);
	manager.AddDeviceConfigurer("covox", ATUIConfDevCovox);
	manager.AddDeviceConfigurer("kmkjzide2", ATUIConfDevKMKJZIDE2);
	manager.AddDeviceConfigurer("diskdriveatr8000", ATUIConfDevATR8000);
	manager.AddDeviceConfigurer("diskdrivepercom", ATUIConfDevPercomRFD);
	manager.AddDeviceConfigurer("diskdrivepercomat", ATUIConfDevPercomAT);
	manager.AddDeviceConfigurer("diskdrivepercomatspd", ATUIConfDevPercomATSPD);
	manager.AddDeviceConfigurer("diskdriveamdc", ATUIConfDevAMDC);
	manager.AddDeviceConfigurer("hdvirtfat16", ATUIConfDevHDVirtFAT32);
	manager.AddDeviceConfigurer("hdvirtfat32", ATUIConfDevHDVirtFAT32);
	manager.AddDeviceConfigurer("hdvirtsdfs", ATUIConfDevHDVirtFAT32);
	manager.AddDeviceConfigurer("diskdrivehappy810", ATUIConfDevHappy810);
	manager.AddDeviceConfigurer("dongle", ATUIConfDevDongle);
	manager.AddDeviceConfigurer("veronica", ATUIConfDevVeronica);
	manager.AddDeviceConfigurer("modem", ATUIConfDevModem);
	manager.AddDeviceConfigurer("1030", ATUIConfDev1030);
	manager.AddDeviceConfigurer("1030full", ATUIConfDev1030Full);
	manager.AddDeviceConfigurer("835", ATUIConfDev835);
	manager.AddDeviceConfigurer("835full", ATUIConfDev835Full);
	manager.AddDeviceConfigurer("1400xl", ATUIConfDev1400XL);
	manager.AddDeviceConfigurer("pocketmodem", ATUIConfDevPocketModem);
	manager.AddDeviceConfigurer("sx212", ATUIConfDevSX212);
	manager.AddDeviceConfigurer("myide2", ATUIConfDevMyIDE2);
	manager.AddDeviceConfigurer("diskdrive810", ATUIConfDevDiskDriveFull);
	manager.AddDeviceConfigurer("diskdrive810archiver", ATUIConfDevDiskDriveFull);
	manager.AddDeviceConfigurer("diskdrive1050", ATUIConfDevDiskDriveFull);
	manager.AddDeviceConfigurer("diskdriveusdoubler", ATUIConfDevDiskDriveFull);
	manager.AddDeviceConfigurer("diskdrivespeedy1050", ATUIConfDevDiskDriveFull);
	manager.AddDeviceConfigurer("diskdrivehappy1050", ATUIConfDevDiskDriveFull);
	manager.AddDeviceConfigurer("diskdrivesuperarchiver", ATUIConfDevDiskDriveFull);
	manager.AddDeviceConfigurer("diskdrivesuperarchiverbw", ATUIConfDevDiskDriveFull);
	manager.AddDeviceConfigurer("diskdrivetoms1050", ATUIConfDevDiskDriveFull);
	manager.AddDeviceConfigurer("diskdrive1050duplicator", ATUIConfDevDiskDriveFull);
	manager.AddDeviceConfigurer("diskdrivetygrys1050", ATUIConfDevDiskDriveFull);
	manager.AddDeviceConfigurer("diskdrive1050turbo", ATUIConfDevDiskDriveFull);
	manager.AddDeviceConfigurer("diskdrive1050turboii", ATUIConfDevDiskDriveFull);
	manager.AddDeviceConfigurer("diskdriveisplate", ATUIConfDevDiskDriveFull);
	manager.AddDeviceConfigurer("diskdriveindusgt", ATUIConfDevDiskDriveFull);
	manager.AddDeviceConfigurer("diskdrivexf551", ATUIConfDevDiskDriveFull);
	manager.AddDeviceConfigurer("diskdrive810turbo", ATUIConfDevDiskDriveFull);
	manager.AddDeviceConfigurer("diskdrivespeedyxf", ATUIConfDevDiskDriveFull);
}
