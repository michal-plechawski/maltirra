//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2015 Avery Lee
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
//	You should have received a copy of the GNU General Public License
//	along with this program; if not, write to the Free Software
//	Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

#include <stdafx.h>
#include <vd2/system/error.h>
#include <vd2/system/file.h>
#include <vd2/system/strutil.h>
#include <vd2/Dita/accel.h>
#include <vd2/Dita/services.h>
#include <at/atnativeui/dialog.h>
#include <at/atnativeui/hotkeyexcontrol.h>
#include <at/atnativeui/hotkeyscandialog.h>
#include <at/atnativeui/uiproxies.h>
#include "resource.h"
#include "uikeyboard.h"
#include <keyboardcustomize.h>

class ATUIDialogKeyboardCustomize : public VDDialogFrameW32 {
public:
	ATUIDialogKeyboardCustomize();

protected:
	class MappingEntry;

	bool OnLoaded() override;
	void OnDataExchange(bool write) override;
	bool OnCommand(uint32 id, uint32 extcode) override;

	void OnScanCodeSelChanged(VDUIProxyListBoxControl *, int idx);
	void OnBindingSelChanged(VDUIProxyListView *, int idx);
	void OnHotKeyChanged(IVDUIHotKeyExControl *, VDUIAccelerator);

	void OnAddClicked();
	void OnRemoveClicked();
	void OnImportClicked();
	void OnExportClicked();
	void OnClearClicked();

	void SetCookedMode(bool enabled);
	void ReloadEmuKeyList();
	void SortMappings();
	void RebuildMappingList();

	uint32 GetCurrentAccelMapping() const;

	static uint32 GetMappingForAccel(const VDUIAccelerator& accel);
	static VDUIAccelerator GetAccelForMapping(uint32 mapping);

	bool IsScanCodeMapped(uint32 scanCode) const;
	void UpdateScanCodeIsMapped(uint32 scanCode);

	uint32 mSelChangeRecursionLock = 0;

	vdrefptr<IVDUIHotKeyExControl> mpHotKeyControl;
	vdfastvector<uint32> mMappings;
	vdfastvector<uint32> mScanCodeFilteredList;

	VDUIProxyEditControl mSearchControl;
	VDUIProxyListBoxControl mScanCodeList;
	VDUIProxyListView mBindingListControl;
	VDUIProxyButtonControl mCharModeControl;
	VDUIProxyButtonControl mVKModeControl;
	VDUIProxyButtonControl mAddControl;
	VDUIProxyButtonControl mRemoveControl;
	VDUIProxyButtonControl mImportControl;
	VDUIProxyButtonControl mExportControl;
	VDUIProxyButtonControl mClearButton;

	VDDelegate mDelScanCodeSelChanged;
	VDDelegate mDelBindingSelChanged;
	VDDelegate mDelHotKeyChanged;

};

///////////////////////////////////////////////////////////////////////////

class ATUIDialogKeyboardCustomize::MappingEntry final : public vdrefcounted<IVDUIListViewVirtualItem> {
public:
	MappingEntry(uint32 scanCodeEntryIndex, uint32 mapping);

	uint32 GetMapping() const { return mMapping; }
	void GetText(int subItem, VDStringW& s) const override;

private:
	uint32 mScanCodeEntryIndex;
	uint32 mMapping;
};

ATUIDialogKeyboardCustomize::MappingEntry::MappingEntry(uint32 scanCodeEntryIndex, uint32 mapping)
	: mScanCodeEntryIndex(scanCodeEntryIndex)
	, mMapping(mapping)
{
}

void ATUIDialogKeyboardCustomize::MappingEntry::GetText(int subItem, VDStringW& s) const {
	if (subItem == 0) {
		const wchar_t *label = nullptr;
		const auto scanCodes = ATGetKeyboardEditorScanCodes();

		if (mScanCodeEntryIndex < scanCodes.size())
			label = ATUIGetNameForKeyCode(scanCodes[mScanCodeEntryIndex]);

		s = label ? label : L"?";
	} else {
		VDUIAccelerator accel = GetAccelForMapping(mMapping);

		VDUIGetAcceleratorString(accel, s);

		VDASSERT(!wcsstr(s.c_str(), L"Num"));
	}
}

///////////////////////////////////////////////////////////////////////////

ATUIDialogKeyboardCustomize::ATUIDialogKeyboardCustomize()
	: VDDialogFrameW32(IDD_KEYBOARD_CUSTOMIZE)
{
	mScanCodeList.OnSelectionChanged() += mDelScanCodeSelChanged.Bind(this, &ATUIDialogKeyboardCustomize::OnScanCodeSelChanged);
	mBindingListControl.OnItemSelectionChanged() += mDelBindingSelChanged.Bind(this, &ATUIDialogKeyboardCustomize::OnBindingSelChanged);
	mSearchControl.SetOnTextChanged([this](VDUIProxyEditControl*) { ReloadEmuKeyList(); });
	mCharModeControl.SetOnClicked([this] { SetCookedMode(true); });
	mVKModeControl.SetOnClicked([this] { SetCookedMode(false); });
	mAddControl.SetOnClicked([this] { OnAddClicked(); });
	mRemoveControl.SetOnClicked([this] { OnRemoveClicked(); });
	mImportControl.SetOnClicked([this] { OnImportClicked(); });
	mExportControl.SetOnClicked([this] { OnExportClicked(); });
	mClearButton.SetOnClicked([this] { OnClearClicked(); });
}

bool ATUIDialogKeyboardCustomize::OnLoaded() {
	AddProxy(&mScanCodeList, IDC_EMUKEY_LIST);
	AddProxy(&mSearchControl, IDC_SEARCH);
	AddProxy(&mBindingListControl, IDC_HOSTKEY_BINDINGS);
	AddProxy(&mCharModeControl, IDC_KEYMODE_CHAR);
	AddProxy(&mVKModeControl, IDC_KEYMODE_VK);
	AddProxy(&mAddControl, IDC_ADD);
	AddProxy(&mRemoveControl, IDC_REMOVE);
	AddProxy(&mImportControl, IDC_IMPORT);
	AddProxy(&mExportControl, IDC_EXPORT);
	AddProxy(&mClearButton, IDC_CLEAR);

	mBindingListControl.InsertColumn(0, L"Emulation Key", 0);
	mBindingListControl.InsertColumn(1, L"Host Key", 0);

	mBindingListControl.SetFullRowSelectEnabled(true);

	mVKModeControl.SetChecked(true);

	auto h = GetControl(IDC_HOTKEY);
	if (h) {
		auto *p = VDGetUIHotKeyExControl((VDGUIHandle)h);

		if (p) {
			mpHotKeyControl = p;
			mpHotKeyControl->OnChange() += mDelHotKeyChanged.Bind(this, &ATUIDialogKeyboardCustomize::OnHotKeyChanged);
		}
	}

	return VDDialogFrameW32::OnLoaded();
}

void ATUIDialogKeyboardCustomize::OnDataExchange(bool write) {
	if (write) {
		ATUISetCustomKeyMap(mMappings.data(), mMappings.size());
	} else {
		mMappings.clear();
		ATUIGetCustomKeyMap(mMappings);

		SortMappings();
		RebuildMappingList();
		ReloadEmuKeyList();
	}
}

bool ATUIDialogKeyboardCustomize::OnCommand(uint32 id, uint32 extcode) {
	if (id == ID_TOOLS_SCANFORBLOCKEDKEYS) {
		ATUIShowDialogScanHotKeys((VDGUIHandle)mhdlg);
		return true;
	}

	return false;
}

void ATUIDialogKeyboardCustomize::OnScanCodeSelChanged(VDUIProxyListBoxControl *, int idx) {
	if (mSelChangeRecursionLock)
		return;

	if ((unsigned)idx >= mScanCodeFilteredList.size())
		return;

	const uint32 scanCode = ATGetKeyboardEditorScanCodes()[mScanCodeFilteredList[idx]];
	auto it = std::find_if(mMappings.begin(), mMappings.end(), 
		[=](uint32 mapping) { return (mapping & 0x1FF) == scanCode; });

	if (it != mMappings.end()) {
		const int bindingIdx = (int)(it - mMappings.begin());

		++mSelChangeRecursionLock;
		mBindingListControl.SetSelectedIndex(bindingIdx);
		mBindingListControl.EnsureItemVisible(bindingIdx);
		--mSelChangeRecursionLock;
	}
}

void ATUIDialogKeyboardCustomize::OnBindingSelChanged(VDUIProxyListView *, int idx) {
	if (mSelChangeRecursionLock)
		return;

	auto *p = static_cast<MappingEntry *>(mBindingListControl.GetSelectedVirtualItem());

	if (!p)
		return;

	++mSelChangeRecursionLock;

	const uint32 mapping = p->GetMapping();
	const size_t scanCodeIndex = ATGetKeyboardEditorScanCodeIndex(mapping & 0x1FF);

	if (scanCodeIndex < ATGetKeyboardEditorScanCodes().size()) {
		auto it = std::lower_bound(mScanCodeFilteredList.begin(), mScanCodeFilteredList.end(), scanCodeIndex);

		if (it != mScanCodeFilteredList.end() && *it == scanCodeIndex)
			mScanCodeList.SetSelection((int)(it - mScanCodeFilteredList.begin()));
	}

	if (mapping & kATUIKeyboardMappingModifier_Cooked) {
		mCharModeControl.SetChecked(true);
		mVKModeControl.SetChecked(false);
	} else {
		mCharModeControl.SetChecked(false);
		mVKModeControl.SetChecked(true);
	}

	if (mpHotKeyControl) {
		VDUIAccelerator accel = GetAccelForMapping(mapping);

		mpHotKeyControl->SetAccelerator(accel);
	}

	--mSelChangeRecursionLock;
}

void ATUIDialogKeyboardCustomize::OnHotKeyChanged(IVDUIHotKeyExControl *, VDUIAccelerator) {
	if (mSelChangeRecursionLock)
		return;

	uint32 mappingBase = GetCurrentAccelMapping();
	if (!mappingBase)
		return;

	// try to find a mapping
	for(int i=0; i<2; ++i) {
		auto it = std::find_if(mMappings.begin(), mMappings.end(), [=](uint32 mapping) { return (mapping & 0xFFFFFE00) == mappingBase; });
		if (it != mMappings.end()) {
			++mSelChangeRecursionLock;
			int selIdx = (int)(it - mMappings.begin());
			mBindingListControl.SetSelectedIndex(selIdx);
			mBindingListControl.EnsureItemVisible(selIdx);
			--mSelChangeRecursionLock;
		}

		// couldn't find mapping of current type -- try flipping the mapping
		VDUIAccelerator accel;
		if (mappingBase & kATUIKeyboardMappingModifier_Cooked) {
			if (!VDUIGetVkAcceleratorForChar(accel, (wchar_t)((mappingBase >> 9) & 0xFFFF)))
				break;
		} else {
			accel = GetAccelForMapping(mappingBase);
			if (!VDUIGetCharAcceleratorForVk(accel))
				break;
		}

		mappingBase = GetMappingForAccel(accel);
		if (!mappingBase)
			break;
	}
}

void ATUIDialogKeyboardCustomize::OnAddClicked() {
	const int scanCodeSelIndex = mScanCodeList.GetSelection();
	if (scanCodeSelIndex < 0 || !mpHotKeyControl)
		return;

	const uint32 scanCodeIndex = static_cast<uint32>(mScanCodeList.GetItemData(scanCodeSelIndex));
	const auto scanCodes = ATGetKeyboardEditorScanCodes();
	if (scanCodeIndex >= scanCodes.size())
		return;

	VDUIAccelerator accel;
	mpHotKeyControl->GetAccelerator(accel);
	if (!(accel.mModifiers & VDUIAccelerator::kModCooked)) {
		const VDAccelTableEntry *accelMap = ATUIFindConflictingVirtKeyMapping(accel.mVirtKey,
			(accel.mModifiers & VDUIAccelerator::kModAlt) != 0,
			(accel.mModifiers & VDUIAccelerator::kModCtrl) != 0,
			(accel.mModifiers & VDUIAccelerator::kModShift) != 0,
			(accel.mModifiers & VDUIAccelerator::kModExtended) != 0,
			kATUIAccelContext_Display);

		if (accelMap) {
			VDStringW msg;
			msg.sprintf(L"This key is already bound as a keyboard shortcut to the command %hs, which will override this mapping. Bind it anyway?\n\n(Keyboard shortcuts can be edited in Tools, Keyboard Shortcuts.)",
				accelMap->mpCommand);

			if (!Confirm2("KeyboardAcceleratorConflict", msg.c_str(), L"Keyboard shortcut conflict"))
				return;
		}
	}

	const uint32 inputBase = GetMappingForAccel(accel);
	if (!inputBase)
		return;

	const size_t insertIndex = ATBindKeyboardEditorMapping(mMappings, inputBase, scanCodes[scanCodeIndex]);
	if (insertIndex == size_t(-1))
		return;

	++mSelChangeRecursionLock;
	RebuildMappingList();
	mBindingListControl.SetSelectedIndex(static_cast<int>(insertIndex));
	mBindingListControl.EnsureItemVisible(static_cast<int>(insertIndex));
	mBindingListControl.AutoSizeColumns(true);
	--mSelChangeRecursionLock;
}

void ATUIDialogKeyboardCustomize::OnRemoveClicked() {
	auto *entry = static_cast<MappingEntry *>(mBindingListControl.GetSelectedVirtualItem());
	if (!entry)
		return;

	const uint32 scanCode = entry->GetMapping() & 0x1FF;
	const int index = mBindingListControl.GetSelectedIndex();
	if (index < 0 || !ATRemoveKeyboardEditorMapping(mMappings, static_cast<size_t>(index)))
		return;

	++mSelChangeRecursionLock;
	mBindingListControl.DeleteItem(index);
	mBindingListControl.SetSelectedIndex(index);
	mBindingListControl.EnsureItemVisible(index);
	--mSelChangeRecursionLock;

	UpdateScanCodeIsMapped(scanCode);
}

void ATUIDialogKeyboardCustomize::OnImportClicked() {
	const auto& path = VDGetLoadFileName('kmap', (VDGUIHandle)mhdlg, L"Load custom keyboard map", L"Altirra keyboard map (*.atkmap)\0*.atkmap\0All files\0*.*\0", L"atkmap");
	if (path.empty())
		return;

	struct InvalidKeyboardMapFileException {};
	try {
		VDFile file(path.c_str());
		const sint64 fileSize = file.size();
		if (fileSize < 0 || fileSize > 0x1000000)
			throw InvalidKeyboardMapFileException();

		vdblock<char> buffer(static_cast<uint32>(fileSize));
		file.read(buffer.data(), static_cast<long>(fileSize));
		file.close();

		vdfastvector<uint32> mappings;
		if (!ATReadKeyboardMap(buffer.data(), static_cast<size_t>(fileSize), mappings))
			throw InvalidKeyboardMapFileException();

		mMappings.swap(mappings);
		SortMappings();
		ReloadEmuKeyList();
		RebuildMappingList();
	} catch(const MyError& e) {
		ShowError(e);
	} catch(const InvalidKeyboardMapFileException&) {
		ShowError(path.c_str());
	}
}

void ATUIDialogKeyboardCustomize::OnExportClicked() {
	const auto& path = VDGetSaveFileName('kmap', (VDGUIHandle)mhdlg, L"Save custom keyboard map", L"Altirra keyboard map (*.atkmap)\0*.atkmap\0", L"atkmap");
	if (path.empty())
		return;

	try {
		VDStringW text;
		ATWriteKeyboardMap(std::span<const uint32>(mMappings.data(), mMappings.size()), text);

		VDFileStream file(path.c_str(), nsVDFile::kWrite | nsVDFile::kCreateAlways | nsVDFile::kDenyAll | nsVDFile::kSequential);
		VDStringA utf8(VDTextWToU8(text));
		file.write(utf8.data(), utf8.size());
	} catch(const MyError& e) {
		ShowError(e);
	}
}

void ATUIDialogKeyboardCustomize::OnClearClicked() {
	if (Confirm(L"Are you sure you want to clear all key mappings?")) {
		mMappings.clear();
		ReloadEmuKeyList();
		RebuildMappingList();
	}
}

void ATUIDialogKeyboardCustomize::SetCookedMode(bool enabled) {
	if (mpHotKeyControl)
		mpHotKeyControl->SetCookedMode(enabled);
}

void ATUIDialogKeyboardCustomize::ReloadEmuKeyList() {
	mScanCodeList.SetRedraw(false);
	mScanCodeList.Clear();

	VDStringW searchText;
	GetControlText(IDC_SEARCH, searchText);
	ATFilterKeyboardEditorScanCodes(searchText.c_str(), mScanCodeFilteredList);

	const auto scanCodes = ATGetKeyboardEditorScanCodes();
	for(uint32 index : mScanCodeFilteredList) {
		const uint32 scanCode = scanCodes[index];
		const wchar_t *label = ATUIGetNameForKeyCode(scanCode);
		if (!label)
			continue;

		if (ATIsKeyboardEditorScanCodeMapped(std::span<const uint32>(mMappings.data(), mMappings.size()), scanCode)) {
			mScanCodeList.AddItem(label, index);
		} else {
			VDStringW displayLabel(label);
			displayLabel += L" [not mapped]";
			mScanCodeList.AddItem(displayLabel.c_str(), index);
		}
	}

	mScanCodeList.SetRedraw(true);
}

void ATUIDialogKeyboardCustomize::SortMappings() {
	ATSortKeyboardEditorMappings(mMappings);
}

void ATUIDialogKeyboardCustomize::RebuildMappingList() {
	mBindingListControl.SetRedraw(false);
	mBindingListControl.Clear();

	for(const auto& mapping : mMappings) {
		const size_t scanCodeIndex = ATGetKeyboardEditorScanCodeIndex(mapping & 0x1FF);
		auto entry = vdmakerefptr(new MappingEntry(static_cast<uint32>(scanCodeIndex), mapping));
		mBindingListControl.InsertVirtualItem(-1, entry);
	}

	mBindingListControl.SetRedraw(true);
	mBindingListControl.AutoSizeColumns(true);
}

uint32 ATUIDialogKeyboardCustomize::GetCurrentAccelMapping() const {
	if (!mpHotKeyControl)
		return 0;

	VDUIAccelerator acc;
	mpHotKeyControl->GetAccelerator(acc);

	return GetMappingForAccel(acc);
}

uint32 ATUIDialogKeyboardCustomize::GetMappingForAccel(const VDUIAccelerator& acc) {
	if (!acc.mVirtKey)
		return 0;

	uint32 modifiers = 0;

	if (acc.mModifiers & acc.kModShift)
		modifiers += kATUIKeyboardMappingModifier_Shift;

	if (acc.mModifiers & acc.kModCtrl)
		modifiers += kATUIKeyboardMappingModifier_Ctrl;

	if (acc.mModifiers & acc.kModAlt)
		modifiers += kATUIKeyboardMappingModifier_Alt;

	if (acc.mModifiers & acc.kModExtended)
		modifiers += kATUIKeyboardMappingModifier_Extended;

	if (acc.mModifiers & acc.kModCooked)
		modifiers += kATUIKeyboardMappingModifier_Cooked;

	return ATUIPackKeyboardMapping(0, acc.mVirtKey, modifiers);
}

VDUIAccelerator ATUIDialogKeyboardCustomize::GetAccelForMapping(uint32 mapping) {
	VDUIAccelerator accel = {};
	accel.mVirtKey = (mapping >> 9) & 0xFFFF;

	if (mapping & kATUIKeyboardMappingModifier_Shift)
		accel.mModifiers += VDUIAccelerator::kModShift;

	if (mapping & kATUIKeyboardMappingModifier_Ctrl)
		accel.mModifiers += VDUIAccelerator::kModCtrl;

	if (mapping & kATUIKeyboardMappingModifier_Alt)
		accel.mModifiers += VDUIAccelerator::kModAlt;

	if (mapping & kATUIKeyboardMappingModifier_Extended)
		accel.mModifiers += VDUIAccelerator::kModExtended;

	if (mapping & kATUIKeyboardMappingModifier_Cooked)
		accel.mModifiers += VDUIAccelerator::kModCooked;

	return accel;
}

bool ATUIDialogKeyboardCustomize::IsScanCodeMapped(uint32 scanCode) const {
	return ATIsKeyboardEditorScanCodeMapped(std::span<const uint32>(mMappings.data(), mMappings.size()), scanCode);
}

void ATUIDialogKeyboardCustomize::UpdateScanCodeIsMapped(uint32 scanCode) {
	const size_t scanCodeIndex = ATGetKeyboardEditorScanCodeIndex(scanCode);
	if (scanCodeIndex == ATGetKeyboardEditorScanCodes().size())
		return;

	auto it = std::lower_bound(mScanCodeFilteredList.begin(), mScanCodeFilteredList.end(), static_cast<uint32>(scanCodeIndex));
	if (it == mScanCodeFilteredList.end() || *it != scanCodeIndex)
		return;

	const int filteredIndex = static_cast<int>(it - mScanCodeFilteredList.begin());
	const wchar_t *label = ATUIGetNameForKeyCode(scanCode);
	VDStringW text = label ? label : L"";
	if (!IsScanCodeMapped(scanCode))
		text += L" [not mapped]";

	mScanCodeList.SetItemText(filteredIndex, text.c_str());
}

///////////////////////////////////////////////////////////////////////////

bool ATUIShowDialogKeyboardCustomize(VDGUIHandle hParent) {
	ATUIDialogKeyboardCustomize dlg;

	if (!dlg.ShowDialog(hParent))
		return false;

	return true;
}
