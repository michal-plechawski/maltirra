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

#include <stdafx.h>

#include <windows.h>
#include <commctrl.h>
#include <vd2/system/filesys.h>
#include <vd2/system/strutil.h>
#include <vd2/Dita/accel.h>
#include <at/atnativeui/dialog.h>
#include <at/atnativeui/uiproxies.h>
#include <at/atnativeui/hotkeyexcontrol.h>
#include <at/atnativeui/hotkeyscandialog.h>
#include <at/atnativeui/acceleditmodel.h>
#include "resource.h"


extern const wchar_t g_wszWarning[];

///////////////////////////////////////////////////////////////////////////

class VDDialogEditAccelerators : public VDResizableDialogFrameW32 {
public:
	VDDialogEditAccelerators(const VDAccelToCommandEntry *commands,
		uint32 commandCount,
		VDAccelTableDefinition *tables,
		const VDAccelTableDefinition *defaultTables,
		uint32 tableCount,
		const wchar_t *const *contextNames,
		const char *preSelectedCommand);
	~VDDialogEditAccelerators();

protected:
	void OnDataExchange(bool write);
	bool OnLoaded();
	bool OnCommand(uint32 id, uint32 extcode);
	void OnSize();
	void OnDestroy();
	bool OnErase(VDZHDC hdc);
	void LoadTables(const VDAccelTableDefinition *tables);
	void LoadTablesFromModel();
	void RefilterCommands(const char *pattern, const char *defaultSelect = nullptr);
	void RefreshBoundList();
	void DestroyBoundCommands();

	void OnColumnClicked(VDUIProxyListView *source, int column);
	void OnItemSelectionChanged(VDUIProxyListView *source, int index);
	void OnHotKeyChanged(IVDUIHotKeyExControl *source, const VDUIAccelerator& accel);

	uint32		mTableCount;
	const wchar_t *const *mpContextNames;
	ATUIAcceleratorEditorModel mModel;
	vdfastvector<uint32> mFilteredCommands;

	struct BoundCommand : public vdrefcounted<IVDUIListViewVirtualItem>, public VDAccelTableEntry {
		void GetText(int subItem, VDStringW& s) const;

		VDStringA mCommandName;
		uint32 mContext;
		const wchar_t *mpContextName;
	};

	typedef vdfastvector<BoundCommand *> BoundCommands;
	BoundCommands	mBoundCommands;
	VDAccelTableDefinition *mpBoundCommandsResults;
	const VDAccelTableDefinition *mpBoundCommandsDefaults;

	VDUIProxyComboBoxControl	mComboContext;
	VDUIProxyListView		mListViewBoundCommands;
	vdrefptr<IVDUIHotKeyExControl>	mpHotKeyControl;

	VDDelegate	mDelegateColumnClicked;
	VDDelegate	mDelegateItemSelectionChanged;
	VDDelegate	mDelegateHotKeyChanged;

	bool	mbBlockCommandUpdate;
	VDStringA mDefaultSelectedCommand;
};

VDDialogEditAccelerators::VDDialogEditAccelerators(
	const VDAccelToCommandEntry *commands,
	uint32 commandCount,
	VDAccelTableDefinition *tables,
	const VDAccelTableDefinition *defaultTables,
	uint32 tableCount,
	const wchar_t *const *contextNames,
	const char *preSelectedCommand
)
	: VDResizableDialogFrameW32(IDD_CONFIGURE_ACCEL)
	, mTableCount(tableCount)
	, mpContextNames(contextNames)
	, mpBoundCommandsResults(tables)
	, mpBoundCommandsDefaults(defaultTables)
	, mbBlockCommandUpdate(false)
	, mDefaultSelectedCommand(preSelectedCommand ? preSelectedCommand : "")
{
	mModel.Initialize(commands, commandCount, tables, tableCount);

	mListViewBoundCommands.OnColumnClicked() += mDelegateColumnClicked.Bind(this, &VDDialogEditAccelerators::OnColumnClicked);
	mListViewBoundCommands.OnItemSelectionChanged() += mDelegateItemSelectionChanged.Bind(this, &VDDialogEditAccelerators::OnItemSelectionChanged);
}

VDDialogEditAccelerators::~VDDialogEditAccelerators() {
	DestroyBoundCommands();
}

void VDDialogEditAccelerators::OnDataExchange(bool write) {
	if (write) {
		mModel.CopyTables(mpBoundCommandsResults, mTableCount);
	} else {
		LoadTables(mpBoundCommandsResults);
	}
}

bool VDDialogEditAccelerators::OnLoaded() {
	mpHotKeyControl = VDGetUIHotKeyExControl((VDGUIHandle)GetControl(IDC_HOTKEY));
	if (mpHotKeyControl)
		mpHotKeyControl->OnChange() += mDelegateHotKeyChanged(this, &VDDialogEditAccelerators::OnHotKeyChanged);

	mResizer.Add(IDOK, VDDialogResizerW32::kBR);
	mResizer.Add(IDCANCEL, VDDialogResizerW32::kBR);
	mResizer.Add(IDC_ADD, VDDialogResizerW32::kBR);
	mResizer.Add(IDC_REMOVE, VDDialogResizerW32::kBR);
	mResizer.Add(IDC_RESET, VDDialogResizerW32::kBL);
	mResizer.Add(IDC_HOTKEY, VDDialogResizerW32::kBC);
	mResizer.Add(IDC_STATIC_QUICKSEARCH, VDDialogResizerW32::kBL);
	mResizer.Add(IDC_STATIC_SHORTCUT, VDDialogResizerW32::kBL);
	mResizer.Add(IDC_STATIC_AVAILABLECOMMANDS, VDDialogResizerW32::kAnchorX2_C);
	mResizer.Add(IDC_STATIC_BOUNDCOMMANDS, VDDialogResizerW32::kAnchorX1_C | VDDialogResizerW32::kAnchorX2_R);
	mResizer.Add(IDC_AVAILCOMMANDS, VDDialogResizerW32::kAnchorX2_C | VDDialogResizerW32::kAnchorY2_B | VDDialogResizerW32::kAvoidFlicker);
	mResizer.Add(IDC_BOUNDCOMMANDS, VDDialogResizerW32::kAnchorX1_C
		| VDDialogResizerW32::kAnchorX2_R
		| VDDialogResizerW32::kAnchorY2_B
		| VDDialogResizerW32::kAvoidFlicker
		);
	mResizer.Add(IDC_FILTER, VDDialogResizerW32::kAnchorY1_B | VDDialogResizerW32::kAnchorX2_C | VDDialogResizerW32::kAnchorY2_B);
	mResizer.Add(IDC_HOTKEY, VDDialogResizerW32::kBC | VDDialogResizerW32::kAvoidFlicker);
	mResizer.Add(IDC_CONTEXT, VDDialogResizerW32::kBL | VDDialogResizerW32::kAvoidFlicker);
	mResizer.Add(IDC_KEYUP, VDDialogResizerW32::kBL);
	mResizer.Add(IDC_NEXTKEY, VDDialogResizerW32::kBL);

	AddProxy(&mListViewBoundCommands, IDC_BOUNDCOMMANDS);
	AddProxy(&mComboContext, IDC_CONTEXT);

	for(uint32 i=0; i<mTableCount; ++i)
		mComboContext.AddItem(mpContextNames[i]);

	mComboContext.SetSelection(0);

	mListViewBoundCommands.SetFullRowSelectEnabled(true);
	mListViewBoundCommands.InsertColumn(0, L"Context", 50);
	mListViewBoundCommands.InsertColumn(1, L"Command", 50);
	mListViewBoundCommands.InsertColumn(2, L"Shortcut", 50);
	mListViewBoundCommands.AutoSizeColumns();

	RefilterCommands("*", mDefaultSelectedCommand.empty() ? nullptr : mDefaultSelectedCommand.c_str());

	VDDialogFrameW32::OnLoaded();

	if (mDefaultSelectedCommand.empty()) {
		SetFocusToControl(IDC_FILTER);
	} else {
		int boundIdx = 0;
		for(const BoundCommand *p : mBoundCommands) {
			if (mDefaultSelectedCommand == p->mpCommand) {
				mListViewBoundCommands.SetSelectedIndex(boundIdx);
				mListViewBoundCommands.EnsureItemVisible(boundIdx);
				break;
			}

			++boundIdx;
		}

		SetFocusToControl(IDC_HOTKEY);
	}

	return true;
}

bool VDDialogEditAccelerators::OnCommand(uint32 id, uint32 extcode) {
	if (id == IDC_FILTER) {
		if (extcode == EN_CHANGE) {
			VDStringA s("*");
			s += VDTextWToA(GetControlValueString(id)).c_str();
			s += '*';

			RefilterCommands(s.c_str());
			return true;
		}
	} else if (id == IDC_ADD) {
		VDUIAccelerator accel;

		int selIdx = LBGetSelectedIndex(IDC_AVAILCOMMANDS);

		if ((size_t)selIdx < mFilteredCommands.size()) {
			const ATUIAcceleratorEditorCommand& ace = mModel.GetCommands()[mFilteredCommands[selIdx]];

			if (mpHotKeyControl) {
				mpHotKeyControl->GetAccelerator(accel);

				if (accel.mVirtKey == 0 && accel.mModifiers == 0)
					return 0;

				// Look for a conflicting command.
				size_t conflict = mModel.FindConflict(accel);
				if (conflict != size_t(-1)) {
					const ATUIAcceleratorEditorBinding& old = mModel.GetBindings()[conflict];
					VDStringW keyName;
					VDUIGetAcceleratorString(accel, keyName);
					VDStringW msg;
					msg.sprintf(L"The key %ls is already bound to %hs. Rebind it to %hs?", keyName.c_str(), old.mCommand.c_str(), ace.mName.c_str());
					if (IDOK != MessageBoxW(mhdlg, msg.c_str(), g_wszWarning, MB_OKCANCEL | MB_ICONEXCLAMATION))
						return true;
				}

				int context = mComboContext.GetSelection();
				size_t newIndex = mModel.Bind(ace.mName.c_str(), ace.mId, accel, context < 0 ? mTableCount : (uint32)context);
				if (newIndex != size_t(-1)) {
					LoadTablesFromModel();
					mListViewBoundCommands.SetSelectedIndex((int)newIndex);
					mListViewBoundCommands.EnsureItemVisible((int)newIndex);
				}
			}
		}

		return true;
	} else if (id == IDC_REMOVE) {
		int selIdx = mListViewBoundCommands.GetSelectedIndex();

		if (selIdx >= 0 && mModel.Remove((size_t)selIdx)) {
			LoadTablesFromModel();
		}

		return true;
	} else if (id == IDC_KEYUP) {
		if (mpHotKeyControl) {
			const bool up = IsButtonChecked(id);

			VDUIAccelerator accel;
			mpHotKeyControl->GetAccelerator(accel);

			const bool wasUp = (accel.mModifiers & VDUIAccelerator::kModUp) != 0;

			if (up != wasUp) {
				accel.mModifiers ^= VDUIAccelerator::kModUp;
				mpHotKeyControl->SetAccelerator(accel);
			}
		}
	} else if (id == IDC_RESET) {
		if (IDOK == MessageBoxW(mhdlg, L"Really reset?", g_wszWarning, MB_OKCANCEL | MB_ICONEXCLAMATION))
			LoadTables(mpBoundCommandsDefaults);

		return true;
	} else if (id == IDC_NEXTKEY) {
		if (mpHotKeyControl)
			mpHotKeyControl->CaptureAnyNextKey();
		return true;
	} else if (id == ID_TOOLS_SCANFORBLOCKEDKEYS) {
		ATUIShowDialogScanHotKeys((VDGUIHandle)mhdlg);
		return true;
	}

	return false;
}

void VDDialogEditAccelerators::OnSize() {
	mResizer.Relayout();
}

void VDDialogEditAccelerators::OnDestroy() {
	mListViewBoundCommands.Clear();
}

bool VDDialogEditAccelerators::OnErase(VDZHDC hdc) {
	mResizer.Erase(&hdc);
	return true;
}

void VDDialogEditAccelerators::RefilterCommands(const char *pattern, const char *defaultSelect) {
	mFilteredCommands.clear();
	mModel.FilterCommands(pattern, mFilteredCommands);

	LBClear(IDC_AVAILCOMMANDS);

	int selIdx = -1;
	int idx = 0;
	for(uint32 commandIndex : mFilteredCommands) {
		const ATUIAcceleratorEditorCommand& ent = mModel.GetCommands()[commandIndex];
		const VDStringW s(VDTextAToW(ent.mName.c_str()));
		if (defaultSelect && selIdx < 0 && !strcmp(ent.mName.c_str(), defaultSelect))
			selIdx = idx;
		LBAddString(IDC_AVAILCOMMANDS, s.c_str());
		++idx;
	}

	LBSetSelectedIndex(IDC_AVAILCOMMANDS, selIdx < 0 ? 0 : selIdx);
}

void VDDialogEditAccelerators::LoadTables(const VDAccelTableDefinition *tables) {
	if (!mModel.LoadTables(tables, mTableCount))
		return;
	LoadTablesFromModel();
}

void VDDialogEditAccelerators::LoadTablesFromModel() {
	DestroyBoundCommands();
	const auto& bindings = mModel.GetBindings();
	mBoundCommands.reserve(bindings.size());
	for(const ATUIAcceleratorEditorBinding& ent : bindings) {
		vdrefptr<BoundCommand> bc(new_nothrow BoundCommand);
		if (!bc)
			break;
		bc->mCommandName = ent.mCommand;
		bc->mpCommand = bc->mCommandName.c_str();
		bc->mCommandId = ent.mCommandId;
		bc->mAccel = ent.mAccelerator;
		bc->mContext = ent.mContext;
		bc->mpContextName = mpContextNames[ent.mContext];
		mBoundCommands.push_back(bc.release());
	}
	RefreshBoundList();
}

void VDDialogEditAccelerators::RefreshBoundList() {
	int visIdx = mListViewBoundCommands.GetVisibleTopIndex();

	mListViewBoundCommands.SetRedraw(false);
	mListViewBoundCommands.Clear();

	BoundCommands::const_iterator it(mBoundCommands.begin()), itEnd(mBoundCommands.end());
	int index = 0;

	for(; it != itEnd; ++it) {
		BoundCommand *bc = *it;

		mListViewBoundCommands.InsertVirtualItem(index++, bc);
	}

	mListViewBoundCommands.AutoSizeColumns();
	mListViewBoundCommands.SetVisibleTopIndex(visIdx);
	mListViewBoundCommands.SetRedraw(true);
}

void VDDialogEditAccelerators::DestroyBoundCommands() {
	mListViewBoundCommands.Clear();

	while(!mBoundCommands.empty()) {
		BoundCommand *bc = mBoundCommands.back();
		mBoundCommands.pop_back();

		bc->Release();
	}
}

void VDDialogEditAccelerators::OnColumnClicked(VDUIProxyListView *source, int column) {
	mModel.CycleSortColumn((uint32)column);
	LoadTablesFromModel();
}

void VDDialogEditAccelerators::OnItemSelectionChanged(VDUIProxyListView *source, int index) {
	if (index < 0 || mbBlockCommandUpdate)
		return;

	const BoundCommand& bcmd = *mBoundCommands[index];

	if (mpHotKeyControl)
		mpHotKeyControl->SetAccelerator(bcmd.mAccel);

	CheckButton(IDC_KEYUP, (bcmd.mAccel.mModifiers & VDUIAccelerator::kModUp) != 0);

	uint32 n = (uint32)mFilteredCommands.size();
	int cmdSelIndex = -1;

	for(uint32 i=0; i<n; ++i) {
		const ATUIAcceleratorEditorCommand& cent = mModel.GetCommands()[mFilteredCommands[i]];

		if (!_stricmp(cent.mName.c_str(), bcmd.mpCommand)) {
			cmdSelIndex = i;
			break;
		}
	}

	LBSetSelectedIndex(IDC_AVAILCOMMANDS, cmdSelIndex);
}

void VDDialogEditAccelerators::OnHotKeyChanged(IVDUIHotKeyExControl *source, const VDUIAccelerator& accel) {
	if (accel.mVirtKey || accel.mModifiers)
		EnableControl(IDC_ADD, true);
	else
		EnableControl(IDC_ADD, false);

	size_t conflict = mModel.FindConflict(accel);
	if (conflict != size_t(-1)) {
		mbBlockCommandUpdate = true;
		mListViewBoundCommands.SetSelectedIndex((int)conflict);
		mbBlockCommandUpdate = false;
		mListViewBoundCommands.EnsureItemVisible((int)conflict);
	}
}

///////////////////////////////////////////////////////////////////////////

void VDDialogEditAccelerators::BoundCommand::GetText(int subItem, VDStringW& s) const {
	switch(subItem) {
		case 0:
			s = mpContextName;
			break;

		case 1:
			s = VDTextAToW(mpCommand);
			break;

		case 2:
			VDUIGetAcceleratorString(mAccel, s);
			break;
	}
}

///////////////////////////////////////////////////////////////////////////

bool ATUIShowDialogEditAccelerators(VDGUIHandle hParent,
	const VDAccelToCommandEntry *commands,
	uint32 commandCount,
	VDAccelTableDefinition *accelTables,
	const VDAccelTableDefinition *defaultTables,
	uint32 tableCount,
	const wchar_t *const *contextNames,
	const char *preSelectedCommand)
{
	VDDialogEditAccelerators dlg(commands, commandCount, accelTables, defaultTables, tableCount, contextNames, preSelectedCommand);
	return dlg.ShowDialog(hParent) != 0;
}
