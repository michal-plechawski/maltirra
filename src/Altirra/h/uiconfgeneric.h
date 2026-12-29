//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2022 Avery Lee
//
//	This program is free software; you can redistribute it and/or modify
//	it under the terms of the GNU General Public License as published by
//	the Free Software Foundation; either version 2 of the License, or
//	(at your option) any later version.
//
//	This program is distributed in the hope that it will be useful,
//	but WITHOUT ANY WARRANTY; without even the implied warranty of
//	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//	GNU General Public License for more details.
//
//	You should have received a copy of the GNU General Public License along
//	with this program. If not, see <http://www.gnu.org/licenses/>.

#ifndef f_AT_UICONFGENERIC_H
#define f_AT_UICONFGENERIC_H

#include <type_traits>
#include <utility>
#include <vd2/system/function.h>
#include <vd2/system/vdtypes.h>
#include <vd2/system/vdstl_span.h>
#include <at/atcore/propertyset.h>
#include <at/atcore/enumparseimpl.h>

class IATUIConfigPropView {
public:
	template<typename T>
	T& SetTag(this T& self, const char *tag) {
		self.SetTagImpl(tag);
		return self;
	}

	template<typename T>
	T& SetLabel(this T& self, const wchar_t *label) {
		self.SetLabelImpl(label);
		return self;
	}

	template<typename T>
	T& SetHelp(this T& self, const wchar_t *text) {
		self.SetHelpImpl(text);
		return self;
	}

	template<typename T>
	T& SetHelp(this T& self, const wchar_t *caption, const wchar_t *text) {
		self.SetHelpImpl(caption, text);
		return self;
	}

	template<typename T>
	T& SetEnableExpr(this T& self, vdfunction<bool()> fn) {
		self.SetEnableExprImpl(fn);
		return self;
	}

	virtual void SetTagImpl(const char *tag) = 0;
	virtual void SetLabelImpl(const wchar_t *label) = 0;
	virtual void SetHelpImpl(const wchar_t *text) = 0;
	virtual void SetHelpImpl(const wchar_t *caption, const wchar_t *text) = 0;
	virtual void SetEnableExprImpl(vdfunction<bool()> fn) = 0;
};

///////////////////////////////////////////////////////////////////////////

class IATUIConfigBoolView : public virtual IATUIConfigPropView {
public:
	template<typename T>
	T& SetReadMapping(this T& self, vdfunction<bool(const ATPropertySet&)> mapping) {
		self.SetReadMappingImpl(mapping);
		return self;
	}

	template<typename T>
	T& SetWriteMapping(this T& self, vdfunction<void(ATPropertySet&, bool)> mapping) {
		self.SetWriteMappingImpl(mapping);
		return self;
	}

	template<typename T>
	T& SetDefault(this T& self, bool val) {
		self.SetDefaultImpl(val);
		return self;
	}

	template<typename T>
	T& SetValue(this T& self, bool val) {
		self.SetValueImpl(val);
		return self;
	}

	virtual void SetDefaultImpl(bool val) = 0;
	virtual void SetReadMappingImpl(vdfunction<bool(const ATPropertySet&)> mapping) = 0;
	virtual void SetWriteMappingImpl(vdfunction<void(ATPropertySet&, bool)> mapping) = 0;
	virtual bool GetValue() const = 0;
	virtual void SetValueImpl(bool v) = 0;
};

class IATUIConfigIntView : public virtual IATUIConfigPropView  {
public:
	template<typename T>
	T& SetReadMapping(this T& self, vdfunction<sint32(const ATPropertySet&)> mapping) {
		self.SetReadMappingImpl(std::move(mapping));
		return self;
	}

	template<typename T>
	T& SetWriteMapping(this T& self, vdfunction<void(ATPropertySet&, sint32)> mapping) {
		self.SetWriteMappingImpl(std::move(mapping));
		return self;
	}

	template<typename T>
	T& SetDefault(this T& self, sint32 val, bool writeDefault = false) {
		self.SetDefaultImpl(val, writeDefault);
		return self;
	}

	template<typename T>
	T& SetValue(this T& self, sint32 val) {
		self.SetValueImpl(val);
		return self;
	}

	virtual void SetDefaultImpl(sint32 val, bool writeDefault) = 0;
	virtual void SetReadMappingImpl(vdfunction<sint32(const ATPropertySet&)> mapping) = 0;
	virtual void SetWriteMappingImpl(vdfunction<void(ATPropertySet&, sint32)> mapping) = 0;

	virtual sint32 GetValue() const = 0;
	virtual void SetValueImpl(sint32 v) = 0;
};

class IATUIConfigStringView : public virtual IATUIConfigPropView  {
public:
	template<typename T>
	T& SetValue(this T& self, const wchar_t *s) {
		self.SetValueImpl(s);
		return self;
	}

	template<typename T>
	T& SetDefault(this T& self, const wchar_t *s, bool writeDefault = false) {
		self.SetDefaultImpl(s, writeDefault);
		return self;
	}

	template<typename T>
	T& SetRequired(this T& self, bool required = true) {
		self.SetRequiredImpl(required);
		return self;
	}

	// Validates and may normalize a copy during Write. Returning false rejects
	// with message; required validation runs after normalization. The raw field
	// value is left unchanged, and the renderer commits properties transactionally.
	template<typename T>
	T& SetValidation(this T& self, vdfunction<bool(VDStringW&)> validation, const wchar_t *message) {
		self.SetValidationImpl(std::move(validation), message);
		return self;
	}

	virtual const wchar_t *GetValue() const = 0;
	virtual void SetValueImpl(const wchar_t *s) = 0;
	virtual void SetDefaultImpl(const wchar_t *s, bool writeDefault) = 0;
	virtual void SetRequiredImpl(bool required) = 0;
	virtual void SetValidationImpl(vdfunction<bool(VDStringW&)> validation, const wchar_t *message) = 0;
};

class IATUIConfigColorView : public virtual IATUIConfigPropView  {
public:
	template<typename T>
	T& SetValue(this T& self, sint32 color) {
		self.SetValueImpl(color);
		return self;
	}

	template<typename T>
	T& SetFixedPalette(this T& self, vdspan<const uint32> colors) {
		self.SetFixedPaletteImpl(colors);
		return self;
	}

	template<typename T>
	T& SetCustomPaletteKey(this T& self, const char *key) {
		self.SetCustomPaletteKeyImpl(key);
		return self;
	}

	virtual sint32 GetValue() const = 0;
	virtual void SetValueImpl(sint32 color) = 0;
	virtual void SetFixedPaletteImpl(vdspan<const uint32> colors) = 0;
	virtual void SetCustomPaletteKeyImpl(const char *key) = 0;
};

///////////////////////////////////////////////////////////////////////////

class IATUIConfigCheckboxView : public virtual IATUIConfigBoolView {
public:
	virtual IATUIConfigCheckboxView& SetText(const wchar_t *text) = 0;
};

class IATUIConfigBoolDropDownView : public virtual IATUIConfigBoolView {
public:
	virtual IATUIConfigBoolDropDownView& SetChoices(const wchar_t *falseText, const wchar_t *trueText) = 0;
};

class IATUIConfigSliderView : public virtual IATUIConfigIntView {
public:
	template<typename T>
	T& SetDisplaySuffix(this T& self, const wchar_t *suffix) {
		self.SetDisplaySuffixImpl(suffix);
		return self;
	}

	template<typename T>
	T& SetDisplayEnableExpr(this T& self, vdfunction<bool()> fn) {
		self.SetDisplayEnableExprImpl(fn);
		return self;
	}

	virtual IATUIConfigSliderView& SetRange(sint32 minVal, sint32 maxVal) = 0;
	virtual IATUIConfigSliderView& SetPage(sint32 pageSize) = 0;
	virtual IATUIConfigSliderView& SetDisplayOffset(sint32 offset) = 0;
	virtual void SetDisplaySuffixImpl(const wchar_t *suffix) = 0;
	virtual void SetDisplayEnableExprImpl(vdfunction<bool()> fn) = 0;
};

class IATUIConfigPathView : public virtual IATUIConfigStringView {
public:
	virtual IATUIConfigPathView& SetBrowseCaption(const wchar_t *caption) = 0;
	virtual IATUIConfigPathView& SetBrowseKey(uint32 key) = 0;
	virtual IATUIConfigPathView& SetDirectory() = 0;
	virtual IATUIConfigPathView& SetSave() = 0;
	virtual IATUIConfigPathView& SetType(const wchar_t *filter, const wchar_t *ext) = 0;
	virtual IATUIConfigPathView& SetTypeImage() = 0;
};

class IATUIConfigStringEditView : public virtual IATUIConfigStringView {
public:
};

class IATUIConfigStringDropDownView : public virtual IATUIConfigStringView {
public:
	// The raw value is stored as a string. Known values display labels; unmatched
	// values remain editable text and round-trip unchanged.
	virtual IATUIConfigStringDropDownView& AddChoice(const wchar_t *value, const wchar_t *label) = 0;
};

class IATUIConfigIntEditView : public virtual IATUIConfigIntView {
public:
	virtual IATUIConfigIntEditView& SetRange(sint32 minVal, sint32 maxVal) = 0;
};

class IATUIConfigIntDropDownView : public virtual IATUIConfigPropView {
public:
	virtual IATUIConfigIntDropDownView& AddChoice(sint32 value, const wchar_t *text) = 0;
	virtual IATUIConfigIntDropDownView& SetDefault(sint32 value) = 0;
	// Decode legacy property values before matching them to a displayed choice.
	virtual IATUIConfigIntDropDownView& SetReadMapping(vdfunction<sint32(const ATPropertySet&)> mapping) = 0;
	// Encode a displayed choice into one or more real properties.
	virtual IATUIConfigIntDropDownView& SetWriteMapping(vdfunction<void(ATPropertySet&, sint32)> mapping) = 0;

	virtual sint32 GetValue() const = 0;
	virtual void SetValue(sint32 value) = 0;
};

class IATUIConfigDropDownView : public virtual IATUIConfigPropView {
public:
	virtual IATUIConfigDropDownView& AddRawChoice(uint32 value, const wchar_t *text) = 0;

	template<typename T> requires std::is_enum_v<T>
	IATUIConfigDropDownView& AddChoice(T value, const wchar_t *text) {
		return AddRawChoice((uint32)value, text);
	}
	
	template<typename T> requires std::is_enum_v<T>
	void SetDefaultValue(T value) {
		SetRawDefaultValue((uint32)value);
	}

	virtual uint32 GetRawValue() const = 0;
	virtual void SetRawValue(uint32 value) = 0;
	virtual void SetRawDefaultValue(uint32 value) = 0;

	template<typename T> requires std::is_enum_v<T>
	T GetValue() {
		return (T)GetRawValue();
	}

	template<typename T> requires std::is_enum_v<T>
	void SetValue(T value) {
		SetRawValue((uint32)value);
	}
};

///////////////////////////////////////////////////////////////////////////

class IATUIConfigView {
public:
	virtual IATUIConfigCheckboxView& AddCheckbox() = 0;
	virtual IATUIConfigBoolDropDownView& AddBoolDropDown() = 0;
	virtual IATUIConfigPathView& AddPath() = 0;
	virtual IATUIConfigStringEditView& AddStringEdit() = 0;
	virtual IATUIConfigStringDropDownView& AddStringDropDown() = 0;
	virtual IATUIConfigIntEditView& AddIntEdit() = 0;
	virtual IATUIConfigSliderView& AddSlider() = 0;

	virtual IATUIConfigColorView& AddColor() = 0;
	virtual IATUIConfigIntDropDownView& AddIntDropDown() = 0;
	virtual IATUIConfigDropDownView& AddDropDown(const ATEnumLookupTable& enumTable) = 0;

	virtual void AddVerticalSpace() = 0;

	template<typename T>
	IATUIConfigDropDownView& AddDropDown() {
		return AddDropDown(ATGetEnumLookupTable<T>());
	}

	virtual void Read(const ATPropertySet& pset) = 0;
	virtual void Write(ATPropertySet& pset) const = 0;
};

class IATUIConfigController {
public:
	virtual void BuildDialog(IATUIConfigView& view) = 0;
};

bool ATUIShowDialogGenericConfig(VDGUIHandle h, IATUIConfigController& controller);
bool ATUIShowDialogGenericConfig(VDGUIHandle h, ATPropertySet& pset, const wchar_t *name, vdfunction<void(IATUIConfigView&)> fn);

// Form builders are exposed so shared, non-windowed tests can verify their
// property bindings on both platform renderers.
void ATUIBuildConfigDevBlackBoxFloppy(IATUIConfigView& view);
void ATUIBuildConfigDevBlackBox(IATUIConfigView& view);
void ATUIBuildConfigDev1020(IATUIConfigView& view);
void ATUIBuildConfigDevMultiplexer(IATUIConfigView& view);
void ATUIBuildConfigDevPrinter(IATUIConfigView& view);
void ATUIBuildConfigDevPrinterHLE(IATUIConfigView& view);
void ATUIBuildConfigDevPipeSerial(IATUIConfigView& view);
void ATUIBuildConfigDevVideoStillImage(IATUIConfigView& view);
void ATUIBuildConfigDevComputerEyes(IATUIConfigView& view);
void ATUIBuildConfigDevParFileWriter(IATUIConfigView& view);
void ATUIBuildConfigDevCorvus(IATUIConfigView& view);
void ATUIBuildConfigDevXEP80(IATUIConfigView& view);
void ATUIBuildConfigDev815(IATUIConfigView& view);
void ATUIBuildConfigDevSIDE3(IATUIConfigView& view);
void ATUIBuildConfigDevVBXE(IATUIConfigView& view);
void ATUIBuildConfigDevNetSerial(IATUIConfigView& view);
void ATUIBuildConfigDev850(IATUIConfigView& view);
void ATUIBuildConfigDev850Full(IATUIConfigView& view);
void ATUIBuildConfigDevSoundBoard(IATUIConfigView& view);
void ATUIBuildConfigDevKMKJZIDE(IATUIConfigView& view);
void ATUIBuildConfigDevCovox(IATUIConfigView& view);
void ATUIBuildConfigDevKMKJZIDE2(IATUIConfigView& view);
void ATUIBuildConfigDevAMDC(IATUIConfigView& view);
void ATUIBuildConfigDevHDVirtFAT32(IATUIConfigView& view);
void ATUIBuildConfigDevHappy810(IATUIConfigView& view);
void ATUIBuildConfigDevDongle(IATUIConfigView& view);
void ATUIBuildConfigDevVeronica(IATUIConfigView& view);
void ATUIBuildConfigDevMyIDE2(IATUIConfigView& view);
void ATUIBuildConfigDevDiskDriveFull(IATUIConfigView& view);
void ATUIBuildConfigDevModem(IATUIConfigView& view);
void ATUIBuildConfigDev1030(IATUIConfigView& view);
void ATUIBuildConfigDev1030Full(IATUIConfigView& view);
void ATUIBuildConfigDev835(IATUIConfigView& view);
void ATUIBuildConfigDev835Full(IATUIConfigView& view);
void ATUIBuildConfigDev1400XL(IATUIConfigView& view);
void ATUIBuildConfigDevPocketModem(IATUIConfigView& view);
void ATUIBuildConfigDevSX212(IATUIConfigView& view);
void ATUIBuildConfigDevATR8000(IATUIConfigView& view);
void ATUIBuildConfigDevPercomRFD(IATUIConfigView& view);
void ATUIBuildConfigDevPercomAT(IATUIConfigView& view);
void ATUIBuildConfigDevPercomATSPD(IATUIConfigView& view);

#endif
