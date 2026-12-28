//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2014 Avery Lee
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
#include <devicecatalog.h>
#include <windows.h>
#include <richedit.h>
#include <vd2/system/error.h>
#include <vd2/system/file.h>
#include <vd2/system/filesys.h>
#include <vd2/system/math.h>
#include <vd2/system/registry.h>
#include <vd2/Dita/services.h>
#include <vd2/Kasumi/pixmaputils.h>
#include <at/atcore/device.h>
#include <at/atcore/devicediskdrive.h>
#include <at/atcore/deviceparent.h>
#include <at/atcore/propertyset.h>
#include <at/atnativeui/dialog.h>
#include <at/atnativeui/theme.h>
#include "devicemanager.h"
#include "devxcmdcopypaste.h"
#include "diskinterface.h"
#include "oshelper.h"
#include "resource.h"
#include "simulator.h"
#include "uidevices.h"
#include "uiconfirm.h"

extern ATSimulator g_sim;

///////////////////////////////////////////////////////////////////////////

class ATUIDialogDeviceNew final : public VDResizableDialogFrameW32 {
public:
	ATUIDialogDeviceNew(const vdfunction<bool(const char *)>& filter);

	const char *GetDeviceTag() const { return mpDeviceTag; }

protected:
	bool OnLoaded() override;
	void OnDestroy() override;
	bool OnOK() override;
	void OnDataExchange(bool write) override;

	void OnItemSelectionChanged(VDUIProxyTreeViewControl *sender, int);
	void UpdateHelpText();
	void AppendRTF(VDStringA& rtf, const wchar_t *text);

	const vdfunction<bool(const char *)>& mFilter;
	VDUIProxyTreeViewControl mTreeView;
	VDUIProxyRichEditControl mHelpView;
	VDDelegate mDelItemSelChanged;
	const char *mpDeviceTag;
	const wchar_t *mpLastHelpText;

	using TreeEntry = ATDeviceCatalogEntry;
	using CategoryEntry = ATDeviceCatalogCategory;

	class TreeNode : public vdrefcounted<IVDUITreeViewVirtualItem> {
	public:
		TreeNode(const TreeEntry& node) : mNode(node) {}

		void *AsInterface(uint32 id) { return nullptr; }

		virtual void GetText(VDStringW& s) const {
			s = mNode.mpText;
		}

		const TreeEntry& mNode;
	};

};

ATUIDialogDeviceNew::ATUIDialogDeviceNew(const vdfunction<bool(const char *)>& filter)
	: VDResizableDialogFrameW32(IDD_DEVICE_NEW)
	, mFilter(filter)
	, mpDeviceTag(nullptr)
	, mpLastHelpText(nullptr)
{
	mTreeView.OnItemSelectionChanged() += mDelItemSelChanged.Bind(this, &ATUIDialogDeviceNew::OnItemSelectionChanged);
}

bool ATUIDialogDeviceNew::OnLoaded() {
	AddProxy(&mTreeView, IDC_TREE);
	AddProxy(&mHelpView, IDC_HELP_INFO);

	mResizer.Add(IDC_HELP_INFO, mResizer.kML | mResizer.kSuppressFontChange);
	mResizer.Add(IDC_TREE, mResizer.kMC);
	mResizer.Add(IDOK, mResizer.kBR);
	mResizer.Add(IDCANCEL, mResizer.kBR);

	ATUIRestoreWindowPlacement(mhdlg, "Add new device", SW_SHOW, true);

	mHelpView.SetReadOnlyBackground();

	VDStringA s;
	
	s = "{\\rtf";

	const uint32 fg = ATUIGetThemeColors().mStaticFg;
	s.append_sprintf("{\\colortbl;\\red%u\\green%u\\blue%u;}"
		, (fg >> 16) & 0xFF
		, (fg >>  8) & 0xFF
		, fg & 0xFF);

	s += "{\\fonttbl{\\f0\\fcharset0 MS Shell Dlg;}} \\f0\\cf1\\sa90\\fs16 ";

	AppendRTF(s, L"Select a device to add.");
	s += "}";

	mHelpView.SetTextRTF(s.c_str());

	mTreeView.SetRedraw(false);

	for(const auto& category : ATGetDeviceCatalogCategories()) {
		if (mFilter && !mFilter(category.mpTag))
			continue;

		VDUIProxyTreeViewControl::NodeRef catNode = mTreeView.AddItem(mTreeView.kNodeRoot, mTreeView.kNodeLast, category.mpText);

		vdfastvector<const TreeEntry *> devs;

		for(const auto& device : category.mDevices)
			devs.push_back(&device);

		std::ranges::sort(
			devs,
			[](const TreeEntry *a, const TreeEntry *b) {
				return VDStringSpanW(a->mpText).comparei(b->mpText) < 0;
			}
		);

		for(const auto *device : devs)
			mTreeView.AddVirtualItem(catNode, mTreeView.kNodeLast, vdmakerefptr(new TreeNode(*device)));

		mTreeView.ExpandNode(catNode, true);
	}

	mTreeView.SetRedraw(true);
	SetFocusToControl(IDC_TREE);

	VDDialogFrameW32::OnLoaded();

	return true;
}

void ATUIDialogDeviceNew::OnDestroy() {
	ATUISaveWindowPlacement(mhdlg, "Add new device");
}

bool ATUIDialogDeviceNew::OnOK() {
	if (VDResizableDialogFrameW32::OnOK())
		return true;

	if (!strncmp(mpDeviceTag, "diskdrive", 9)) {
		if (!ATUIConfirmAddFullDrive())
			return true;
	}

	return false;
}

void ATUIDialogDeviceNew::OnDataExchange(bool write) {
	if (write) {
		TreeNode *node = static_cast<TreeNode *>(mTreeView.GetSelectedVirtualItem());

		if (!node) {
			FailValidation(IDC_TREE);
			return;
		}

		mpDeviceTag = node->mNode.mpTag;
	}
}

void ATUIDialogDeviceNew::OnItemSelectionChanged(VDUIProxyTreeViewControl *sender, int) {
	TreeNode *node = static_cast<TreeNode *>(mTreeView.GetSelectedVirtualItem());

	EnableControl(IDOK, node != nullptr);

	UpdateHelpText();
}

void ATUIDialogDeviceNew::UpdateHelpText() {
	TreeNode *node = static_cast<TreeNode *>(mTreeView.GetSelectedVirtualItem());
	if (!node) {
		if (mpLastHelpText) {
			mpLastHelpText = nullptr;

			mHelpView.SetTextRTF("{\\rtf}");
		}
		return;
	}

	const TreeEntry& te = node->mNode;

	if (mpLastHelpText == te.mpHelpText)
		return;

	mpLastHelpText = te.mpHelpText;

	VDStringA s;

	s = "{\\rtf";

	const uint32 fg = ATUIGetThemeColors().mStaticFg;
	s.append_sprintf("{\\colortbl;\\red%u\\green%u\\blue%u;}"
		, (fg >> 16) & 0xFF
		, (fg >>  8) & 0xFF
		, fg & 0xFF);

	s += "{\\fonttbl{\\f0\\fnil\\fcharset0 MS Shell Dlg;}}\\cf1\\f0\\sa90\\fs16{\\b ";
	AppendRTF(s, te.mpText);
	s += "}\\par ";
	AppendRTF(s, te.mpHelpText);
	s += "}";

	mHelpView.SetTextRTF(s.c_str());
}

void ATUIDialogDeviceNew::AppendRTF(VDStringA& rtf, const wchar_t *text) {
	while(const wchar_t c = *text++) {
		if (c == '\n')
			rtf += "\\par ";
		else if (c < 0x20 || c >= 0x7f)
			rtf.append_sprintf("\\u%d?", (sint16)c);	// yes, this needs to be negative at times
		else if (c == '{' || c == '}' || c == '\\')
			rtf.append_sprintf("\\'%02x", c);
		else
			rtf += (char)c;
	}
}

///////////////////////////////////////////////////////////////////////////

struct ATUIControllerDevices::DeviceNode final : public vdrefcounted<IVDUITreeViewVirtualItem> {
	DeviceNode(IATDevice *dev, const wchar_t *prefix) : mpDev(dev) {
		ATDeviceInfo info;
		dev->GetDeviceInfo(info);

		mName = prefix;
		mName.append(info.mpDef->mpName);
		mbHasSettings = info.mpDef->mpConfigTag != nullptr;
		mbCanRemove = !(info.mpDef->mFlags & kATDeviceDefFlag_Internal);
	}

	DeviceNode(DeviceNode *parentNode, IATDeviceParent *parent, uint32 busIndex) {
		mpParent = parentNode;
		mpDevParent = parent;
		mBusIndex = busIndex;

		mpDevBus = parent->GetDeviceBus(busIndex);

		mName = mpDevBus->GetBusName();
		mbHasSettings = false;
		mbCanRemove = false;
	}

	DeviceNode(DeviceNode *parent, const wchar_t *label) {
		mName = label;
		mpParent = parent;
	}

	void *AsInterface(uint32 id) override {
		return nullptr;
	}

	void GetText(VDStringW& s) const override {
		s = mName;

		if (mpDev) {
			VDStringW buf;
			mpDev->GetSettingsBlurb(buf);

			if (!buf.empty()) {
				s += L" - ";
				s += buf;
			}
		}
	}

	vdrefptr<IATDevice> mpDev;
	IATDeviceParent *mpDevParent = nullptr;
	uint32 mBusIndex = 0;
	IATDeviceBus *mpDevBus = nullptr;
	VDStringW mName;
	bool mbHasSettings = false;
	bool mbCanRemove = false;
	VDUIProxyTreeViewControl::NodeRef mNode = {};
	VDUIProxyTreeViewControl::NodeRef mChildNode = {};
	DeviceNode *mpParent = nullptr;

	vdfastvector<VDUIProxyTreeViewControl::NodeRef> mErrorNodes;
};

///////////////////////////////////////////////////////////////////////////////

class ATUIControllerDevices::XCmdRemove final : public vdrefcounted<IATDeviceXCmd> {
public:
	XCmdRemove(ATUIControllerDevices& parent, DeviceNode *node) : mParent(parent), mpNode(node) {}

	bool IsPostRefreshNeeded() const override { return false; }
	bool IsSupported(IATDevice *dev, int busIndex) const override;
	ATDeviceXCmdInfo GetInfo() const override;
	void Invoke(ATDeviceManager& devmgr, IATDevice *dev, int busIndex) override;

private:
	ATUIControllerDevices& mParent;
	vdrefptr<DeviceNode> mpNode;
};

bool ATUIControllerDevices::XCmdRemove::IsSupported(IATDevice *dev, int busIndex) const
{
	return mpNode && mpNode->mbCanRemove;
}

ATDeviceXCmdInfo ATUIControllerDevices::XCmdRemove::GetInfo() const
{
	ATDeviceXCmdInfo info {};
	info.mDisplayName = L"Remove";
	info.mbRequiresElevation = false;

	return info;
}

void ATUIControllerDevices::XCmdRemove::Invoke(ATDeviceManager& devmgr, IATDevice *dev, int busIndex)
{
	mParent.Remove(mpNode);
}

///////////////////////////////////////////////////////////////////////////////

class ATUIControllerDevices::XCmdSettings final : public vdrefcounted<IATDeviceXCmd> {
public:
	XCmdSettings(ATUIControllerDevices& parent, DeviceNode *node) : mParent(parent), mpNode(node) {}

	bool IsPostRefreshNeeded() const override { return false; }
	bool IsSupported(IATDevice *dev, int busIndex) const override;
	ATDeviceXCmdInfo GetInfo() const override;
	void Invoke(ATDeviceManager& devmgr, IATDevice *dev, int busIndex) override;

private:
	ATUIControllerDevices& mParent;
	vdrefptr<DeviceNode> mpNode;
};

bool ATUIControllerDevices::XCmdSettings::IsSupported(IATDevice *dev, int busIndex) const
{
	return mpNode && mpNode->mbHasSettings;
}

ATDeviceXCmdInfo ATUIControllerDevices::XCmdSettings::GetInfo() const
{
	ATDeviceXCmdInfo info {};
	info.mDisplayName = L"Settings...";
	info.mbRequiresElevation = false;

	return info;
}

void ATUIControllerDevices::XCmdSettings::Invoke(ATDeviceManager& devmgr, IATDevice *dev, int busIndex)
{
	mParent.Settings(mpNode);
}

///////////////////////////////////////////////////////////////////////////////
ATUIControllerDevices::ATUIControllerDevices(VDDialogFrameW32& parent, ATDeviceManager& devMgr, VDUIProxyTreeViewControl& treeView, VDUIProxyButtonControl& settingsView, VDUIProxyButtonControl& removeView,
	VDUIProxyButtonControl& moreView)
	: mParent(parent)
	, mDevMgr(devMgr)
	, mTreeView(treeView)
	, mSettingsView(settingsView)
	, mRemoveView(removeView)
	, mMoreView(moreView)
{
	mTreeView.OnItemSelectionChanged() += mDelSelectionChanged.Bind(this, &ATUIControllerDevices::OnItemSelectionChanged);
	mTreeView.OnItemDoubleClicked() += mDelDoubleClicked.Bind(this, &ATUIControllerDevices::OnItemDoubleClicked);
	mTreeView.OnItemGetDisplayAttributes() += mDelGetDisplayAttributes.Bind(this, &ATUIControllerDevices::OnItemGetDisplayAttributes);
	mTreeView.SetOnContextMenu([this](const auto& event) -> bool { return OnContextMenu(event); });

	mDeviceStatusCallback = std::bind_front(&ATUIControllerDevices::OnDeviceStatusChanged, this);
	mDevMgr.AddDeviceStatusCallback(&mDeviceStatusCallback);
}

ATUIControllerDevices::~ATUIControllerDevices() {
	mDevMgr.RemoveDeviceStatusCallback(&mDeviceStatusCallback);
}

void ATUIControllerDevices::OnDataExchange(bool write) {
	if (write) {
	} else {
		mDeviceNodeLookup.clear();

		mTreeView.SetRedraw(false);
		mTreeView.Clear();

		auto p = mTreeView.AddItem(mTreeView.kNodeRoot, mTreeView.kNodeLast, L"Computer");

		for(IATDevice *dev : mDevMgr.GetDevices(true, true, false))
			CreateDeviceNode(p, dev, L"");

		mTreeView.ExpandNode(p, true);

		mTreeView.SetRedraw(true);
	}
}

void ATUIControllerDevices::OnDpiChanged() {
	UpdateIcons();
}

void ATUIControllerDevices::Add() {
	IATDeviceParent *devParent = nullptr;
	IATDeviceBus *devBus = nullptr;

	auto *p = static_cast<DeviceNode *>(mTreeView.GetSelectedVirtualItem());
	if (p) {
		for(;;) {
			if (!devBus)
				devBus = p->mpDevBus;

			if (!p->mpParent)
				break;

			p = p->mpParent;
		}

		devParent = vdpoly_cast<IATDeviceParent *>(p->mpDev);

		// ignore devices that have no actual buses, just to make shared device
		// base implementation easier
		if (devParent && !devParent->GetDeviceBus(0))
			devParent = nullptr;
	}

	static const char *const kBaseCategories[]={
		"pbi",
		"cartridge",
		"internal",
		"joyport",
		"sio",
		"hle",
		"other",
	};

	vdfunction<bool(const char *)> filter;

	if (devBus) {
		filter = [devBus](const char *tag) -> bool {
			uint32 i=0;

			while(const char *s = devBus->GetSupportedType(i++)) {
				if (!strcmp(tag, s))
					return true;
			}

			return false;
		};
	} else if (devParent) {
		filter = [devParent](const char *tag) -> bool {
			uint32 busIndex = 0;

			for(;;) {
				IATDeviceBus *bus = devParent->GetDeviceBus(busIndex++);

				if (!bus)
					break;

				uint32 i = 0;

				while(const char *s = bus->GetSupportedType(i++)) {
					if (!strcmp(tag, s))
						return true;
				}
			}

			return false;
		};
	} else {
		filter = [](const char *tag) -> bool {
			for(const char *s : kBaseCategories) {
				if (!strcmp(s, tag))
					return true;
			}

			return false;
		};
	}

	ATUIDialogDeviceNew dlg(filter);
	if (dlg.ShowDialog(&mParent)) {
		const ATDeviceDefinition *def = mDevMgr.GetDeviceDefinition(dlg.GetDeviceTag());

		if (!def) {
			VDFAIL("Device dialog contains unregistered device type.");
			return;
		}

		ATPropertySet props;

		{
			VDRegistryAppKey key("Device config history", false);
			VDStringW propstr;
			key.getString(dlg.GetDeviceTag(), propstr);
			if (!propstr.empty())
				mDevMgr.DeserializeProps(props, propstr.c_str());
		}

		ATDeviceConfigureFn cfn = mDevMgr.GetDeviceConfigureFn(dlg.GetDeviceTag());

		if (!cfn || cfn((VDGUIHandle)mParent.GetWindowHandle(), props)) {
			const bool needsReboot = (def->mFlags & kATDeviceDefFlag_RebootOnPlug) != 0;

			if (needsReboot) {
				if (!ATUIConfirmReset((VDGUIHandle)mParent.GetWindowHandle(), "AddDevicesAndReboot", L"The emulated computer will be rebooted to add this device. Are you sure?", L"Adding device and rebooting"))
					return;
			}

			vdrefptr<IATDevice> dev;
			try {
				dev = mDevMgr.AddDevice(def, props, devParent != nullptr || devBus != nullptr);

				try {
					if (devBus)
						devBus->AddChildDevice(dev);
					else if (devParent) {
						for(uint32 busIndex = 0; ; ++busIndex) {
							IATDeviceBus *bus = devParent->GetDeviceBus(busIndex);

							if (!bus)
								break;

							bus->AddChildDevice(dev);
							if (dev->GetParent())
								break;
						}
					}

					SaveSettings(dlg.GetDeviceTag(), props);
				} catch(...) {
					mDevMgr.RemoveDevice(dev);
					throw;
				}
			} catch(const MyError& err) {
				mParent.ShowError2(err, L"Unable to create device");
				return;
			}

			if (needsReboot)
				ATUIConfirmResetComplete();

			OnDataExchange(false);

			VDUIProxyTreeViewControl::NodeRef itemToSelect = VDUIProxyTreeViewControl::kNodeRoot;

			mTreeView.EnumChildrenRecursive(VDUIProxyTreeViewControl::kNodeRoot,
				[p = dev.get(), &itemToSelect](IVDUITreeViewVirtualItem *item) {
					DeviceNode *node = static_cast<DeviceNode *>(item);

					if (node->mpDev == p)
						itemToSelect = node->mNode;
				}
			);

			if (itemToSelect != VDUIProxyTreeViewControl::kNodeRoot)
				mTreeView.SelectNode(itemToSelect);
		}
	}
}

void ATUIControllerDevices::Remove() {
	auto *p = static_cast<DeviceNode *>(mTreeView.GetSelectedVirtualItem());

	Remove(p);
}

void ATUIControllerDevices::Remove(DeviceNode *p) {
	if (!p || !p->mpDev || !p->mbCanRemove)
		return;

	IATDevice *dev = p->mpDev;
	vdrefptr<IATDevice> devholder(dev);

	vdfastvector<IATDevice *> childDevices;
	mDevMgr.MarkAndSweep(&dev, 1, childDevices);

	ATDeviceInfo info;
	dev->GetDeviceInfo(info);

	bool needsReboot = false;

	if (info.mpDef->mFlags & kATDeviceDefFlag_RebootOnPlug)
		needsReboot = true;

	if (childDevices.empty()) {
		if (needsReboot) {
			if (!ATUIConfirmReset((VDGUIHandle)mParent.GetWindowHandle(), "RemoveDevicesAndReboot", L"The emulated computer will be rebooted to remove this device. Are you sure?", L"Removing devices and rebooting"))
				return;
		}
	} else {
		for(IATDevice *dev : childDevices) {
			ATDeviceInfo info;
			dev->GetDeviceInfo(info);

			if (info.mpDef->mFlags & kATDeviceDefFlag_RebootOnPlug) {
				needsReboot = true;
				break;
			}
		}

		VDStringW msg;

		msg = L"These attached devices will also be removed:\n\n";

		for(auto it = childDevices.begin(), itEnd = childDevices.end();
			it != itEnd;
			++it)
		{
			ATDeviceInfo info;
			(*it)->GetDeviceInfo(info);

			msg.append_sprintf(L"    %ls\n", info.mpDef->mpName);
		}

		msg += L"\nProceed?";

		if (needsReboot) {
			if (!ATUIConfirmReset((VDGUIHandle)mParent.GetWindowHandle(), "RemoveDevicesAndReboot", msg.c_str(), L"Removing devices and rebooting"))
				return;
		} else {
			if (!mParent.Confirm2("RemoveDevices", msg.c_str(), L"Removing devices"))
				return;
		}
	}
	
	p->mpDev = nullptr;

	IATDeviceParent *parent = dev->GetParent();
	uint32 parentBusIndex = 0;

	if (parent) {
		parentBusIndex = dev->GetParentBusIndex();
		parent->GetDeviceBus(parentBusIndex)->RemoveChildDevice(dev);
	}

	vdrefptr<IATDevice> parentDevice(vdpoly_cast<IATDevice *>(parent));

	mDevMgr.RemoveDevice(dev);

	while(!childDevices.empty()) {
		IATDevice *child = childDevices.back();
		childDevices.pop_back();

		mDevMgr.RemoveDevice(child);
	}

	if (needsReboot)
		ATUIConfirmResetComplete();

	OnDataExchange(false);

	VDUIProxyTreeViewControl::NodeRef itemToSelect = VDUIProxyTreeViewControl::kNodeRoot;
	if (parent) {
		mTreeView.EnumChildrenRecursive(VDUIProxyTreeViewControl::kNodeRoot,
			[parent, parentBusIndex, &itemToSelect](IVDUITreeViewVirtualItem *item) {
				DeviceNode *node = static_cast<DeviceNode *>(item);

				if (node->mpDevParent == parent && node->mBusIndex == parentBusIndex)
					itemToSelect = node->mNode;
			}
		);
	}

	if (itemToSelect == VDUIProxyTreeViewControl::kNodeRoot)
		itemToSelect = mTreeView.GetChildNode(itemToSelect);

	if (itemToSelect != VDUIProxyTreeViewControl::kNodeRoot)
		mTreeView.SelectNode(itemToSelect);
}

void ATUIControllerDevices::RemoveAll() {
	bool needsReboot = false;

	for(IATDevice *dev : mDevMgr.GetDevices(false, true, true)) {
		ATDeviceInfo info;
		dev->GetDeviceInfo(info);

		if (info.mpDef->mFlags & kATDeviceDefFlag_RebootOnPlug) {
			needsReboot = true;
			break;
		}
	}

	if (needsReboot) {
		if (!ATUIConfirmReset((VDGUIHandle)mParent.GetWindowHandle(), "RemoveAllDevicesAndReboot", L"This will remove all devices and reboot the emulated computer. Are you sure?", L"Removing devices and rebooting"))
			return;
	} else {
		if (!mParent.Confirm2("RemoveAllDevices", L"This will remove all devices. Are you sure?", L"Removing devices"))
			return;
	}

	mDevMgr.RemoveAllDevices(false);

	if (needsReboot)
		ATUIConfirmResetComplete();

	OnDataExchange(false);
}

void ATUIControllerDevices::Settings() {
	auto *p = static_cast<DeviceNode *>(mTreeView.GetSelectedVirtualItem());

	Settings(p);
}

void ATUIControllerDevices::Settings(DeviceNode *p) {
	if (!p || !p->mpDev || !p->mbHasSettings)
		return;

	IATDevice *dev = p->mpDev;
	if (!dev)
		return;

	ATDeviceInfo info;
	dev->GetDeviceInfo(info);

	if (!info.mpDef->mpConfigTag)
		return;

	const VDStringA configTag(info.mpDef->mpConfigTag);
	ATDeviceConfigureFn fn = mDevMgr.GetDeviceConfigureFn(configTag.c_str());
	if (!fn)
		return;

	ATPropertySet pset;
	dev->GetSettings(pset);
	
	if (fn((VDGUIHandle)mParent.GetWindowHandle(), pset)) {
		try {
			mDevMgr.ReconfigureDevice(*dev, pset);

			SaveSettings(configTag.c_str(), pset);
		} catch(const MyError& err) {
			err.post(mParent.GetWindowHandle(), "Error");
		}

		// We may have lost the previous device, so we need to reinit the tree
		// even on failure.
		OnDataExchange(false);
	}
}

void ATUIControllerDevices::More() {
	VDUIProxyTreeViewControl::ContextMenuEvent event {};
	event.mpItem = mTreeView.GetSelectedVirtualItem();

	if (event.mpItem) {
		DisplayMore(event, true);
	}
}

void ATUIControllerDevices::Copy() {
	IATDevice *dev = nullptr;
	sint32 busIndex = -1;
	if (GetXCmdContext(dev, busIndex)) {
		ExecuteXCmd(dev, busIndex, ATGetDeviceXCmdCopyWithChildren());
	}
}

void ATUIControllerDevices::Paste() {
	IATDevice *dev = nullptr;
	sint32 busIndex = -1;
	if (GetXCmdContext(dev, busIndex)) {
		ExecuteXCmd(dev, busIndex, ATGetDeviceXCmdPaste());
	}
}

void ATUIControllerDevices::CreateDeviceNode(VDUIProxyTreeViewControl::NodeRef parentNode, IATDevice *dev, const wchar_t *prefix) {
	auto nodeObject = vdmakerefptr(new DeviceNode(dev, prefix));

	mDeviceNodeLookup.insert_as(dev).first->second = nodeObject;

	auto devnode = mTreeView.AddVirtualItem(parentNode, mTreeView.kNodeLast, nodeObject);

	nodeObject->mNode = devnode;

	RefreshNodeErrors(*nodeObject);

	IATDeviceParent *devParent = vdpoly_cast<IATDeviceParent *>(dev);
	if (devParent) {
		for(uint32 busIndex = 0; ; ++busIndex) {
			IATDeviceBus *bus = devParent->GetDeviceBus(busIndex);

			if (!bus)
				break;

			auto busNode = vdmakerefptr(new DeviceNode(nodeObject, devParent, busIndex));
			auto busTreeNode = mTreeView.AddVirtualItem(devnode, mTreeView.kNodeLast, busNode);

			busNode->mNode = busTreeNode;

			vdfastvector<IATDevice *> childDevs;

			bus->GetChildDevices(childDevs);

			if (childDevs.empty()) {
				auto emptyNode = vdmakerefptr(new DeviceNode(busNode, L"(No attached devices)"));
				auto emptyTreeNode = mTreeView.AddVirtualItem(busTreeNode, mTreeView.kNodeLast, emptyNode);

				emptyNode->mNode = emptyTreeNode;
				nodeObject->mChildNode = emptyTreeNode;
			} else {
				uint32 index = 0;
				VDStringW childPrefix;

				for(IATDevice *child : childDevs) {
					VDASSERT(child->GetParent() == devParent);

					childPrefix.clear();
					bus->GetChildDevicePrefix(index++, childPrefix);
					CreateDeviceNode(busTreeNode, child, childPrefix.c_str());
				}
			}
		}
	}

	mTreeView.ExpandNode(devnode, true);
}

void ATUIControllerDevices::SaveSettings(const char *configTag, const ATPropertySet& props) {
	VDRegistryAppKey key("Device config history", true);
	if (props.IsEmpty()) {
		key.removeValue(configTag);
	} else {
		VDStringW s;
		mDevMgr.SerializeProps(props, s);
		key.setString(configTag, s.c_str());
	}
}

void ATUIControllerDevices::OnItemSelectionChanged(VDUIProxyTreeViewControl *sender, int idx) {
	const auto *node = static_cast<DeviceNode *>(mTreeView.GetSelectedVirtualItem());
	bool enabled = node && node->mbHasSettings;

	mSettingsView.SetEnabled(enabled);
	mRemoveView.SetEnabled(node && node->mbCanRemove);
	mMoreView.SetEnabled(node && node->mpDev);
}

void ATUIControllerDevices::OnItemDoubleClicked(VDUIProxyTreeViewControl *sender, bool *handled) {
	Settings();

	*handled = true;
}

void ATUIControllerDevices::OnItemGetDisplayAttributes(VDUIProxyTreeViewControl *sender, VDUIProxyTreeViewControl::GetDispAttrEvent *event) {
	const auto *node = static_cast<DeviceNode *>(event->mpItem);

	if (node && node->mpParent)
		event->mbIsMuted = true;
}

bool ATUIControllerDevices::OnContextMenu(const VDUIProxyTreeViewControl::ContextMenuEvent& event) {
	return DisplayMore(event, false);
}

void ATUIControllerDevices::OnDeviceStatusChanged(IATDevice& dev) {
	if (mDevicesToRefresh.insert(vdrefptr(&dev)).second) {
		if (!mbDeviceRefreshQueued) {
			mbDeviceRefreshQueued = true;

			mParent.PostCall([this] { RefreshDeviceStatuses(); });
		}
	}
}

void ATUIControllerDevices::RefreshDeviceStatuses() {
	if (mbDeviceRefreshQueued) {
		mbDeviceRefreshQueued = false;

		auto devices(std::move(mDevicesToRefresh));
		mDevicesToRefresh.clear();

		for(IATDevice *dev : devices) {
			auto it = mDeviceNodeLookup.find(dev);
			if (it != mDeviceNodeLookup.end()) {
				RefreshNodeErrors(*it->second);
			}
		}
	}
}

void ATUIControllerDevices::RefreshNodeErrors(DeviceNode& devnode) {
	IATDevice *dev = devnode.mpDev;
	auto devtreenode = devnode.mNode;

	while(!devnode.mErrorNodes.empty()) {
		mTreeView.DeleteItem(devnode.mErrorNodes.back());
		devnode.mErrorNodes.pop_back();
	}

	if (IATDeviceFirmware *fw = vdpoly_cast<IATDeviceFirmware *>(dev)) {
		ATDeviceFirmwareStatus status = fw->GetFirmwareStatus();

		if (status != ATDeviceFirmwareStatus::OK) {
			auto node = mTreeView.AddItem(devtreenode, mTreeView.kNodeLast, status == ATDeviceFirmwareStatus::Invalid ? L"Current device firmware failed validation checks and may not work" : L"Missing firmware for device");
			mTreeView.SetNodeImage(node, 1);
			devnode.mErrorNodes.push_back(node);
		}
	}

	if (IATDeviceDiskDrive *dd = vdpoly_cast<IATDeviceDiskDrive *>(dev)) {
		uint32 index = 0;

		for(;;) {
			const auto& diBinding = dd->GetDiskInterfaceClient(index);

			if (!diBinding.mpClient)
				break;

			ATDiskInterface& di = g_sim.GetDiskInterface(diBinding.mInterfaceIndex);

			IATDiskImage *image = di.GetDiskImage();
			if (image && !diBinding.mpClient->IsImageSupported(*image)) {
				const ATDiskGeometryInfo& geometry = image->GetGeometry();

				VDStringW msg;
				msg.sprintf(L"Disk drive model cannot read disk format in D%u: (%u tracks of %u sectors%s%s%s)"
					, (unsigned)diBinding.mInterfaceIndex + 1
					, geometry.mTrackCount
					, geometry.mSectorsPerTrack
					, geometry.mSideCount > 1 ? L", double-sided" : L""
					, geometry.mbMFM ? L", MFM" : L""
					, geometry.mbHighDensity ? L", HD" : L""
				);

				auto node = mTreeView.AddItem(devtreenode, mTreeView.kNodeLast, msg.c_str());
				mTreeView.SetNodeImage(node, 1);
				devnode.mErrorNodes.push_back(node);
				break;
			}

			++index;
		}
	}

	VDStringW err;
	for(uint32 i=0; dev->GetErrorStatus(i, err); ++i) {
		auto node = mTreeView.AddItem(devtreenode, mTreeView.kNodeLast, err.c_str());
		mTreeView.SetNodeImage(node, 1);
		devnode.mErrorNodes.push_back(node);
	}

	mTreeView.ExpandNode(devtreenode, true);
}

bool ATUIControllerDevices::DisplayMore(const VDUIProxyTreeViewControl::ContextMenuEvent& event, bool fromButton) {
	vdvector<VDDialogFrameW32::PopupMenuItem> items;

	DeviceNode *node = static_cast<DeviceNode *>(event.mpItem);
	vdfastvector<IATDeviceXCmd *> xcmds;
	vdfastvector<int> xcmdOrder;
	IATDevice *dev = nullptr;
	sint32 busIndex = -1;
	bool validNode = GetXCmdContext(event.mNode, node, dev, busIndex);

	vdrefptr<IATDeviceXCmd> removeXcmd;
	vdrefptr<IATDeviceXCmd> settingsXcmd;
	if (validNode) {
		xcmds = mDevMgr.GetExtendedCommandsForDevice(dev, busIndex);

		if (node) {
			if (node->mbCanRemove) {
				removeXcmd = new XCmdRemove(*this, node);
				xcmds.emplace_back(removeXcmd);
			}

			if (node->mbHasSettings) {
				settingsXcmd = new XCmdSettings(*this, node);
				xcmds.emplace_back(settingsXcmd);
			}
		}

		auto n = xcmds.size();

		xcmdOrder.resize(n);
		for(size_t i=0; i<n; ++i)
			xcmdOrder[i] = i;

		vdvector<ATDeviceXCmdInfo> xcmdInfos;
		xcmdInfos.reserve(n);

		for(IATDeviceXCmd *xcmd : xcmds)
			xcmdInfos.emplace_back(xcmd->GetInfo());

		std::sort(xcmdOrder.begin(), xcmdOrder.end(),
			[&xcmdInfos](int i, int j) {
				return xcmdInfos[i].mDisplayName.comparei(xcmdInfos[j].mDisplayName) < 0;
			}
		);

		for(int index : xcmdOrder) {
			const auto& xcmdInfo = xcmdInfos[index];

			items.emplace_back();
			auto& menuItem = items.back();

			menuItem.mDisplayName = xcmdInfo.mDisplayName;
			menuItem.mbElevationRequired = xcmdInfo.mbRequiresElevation;
		}
	}

	if (items.empty()) {
		items.emplace_back();

		auto& noItem = items.back();
		noItem.mDisplayName = L"No commands available";
		noItem.mbDisabled = true;
	}

	int index;
	
	if (fromButton)
		index = mParent.ActivateMenuButton(mMoreView.GetWindowId(), vdspan(items.begin(), items.end()));
	else
		index = mParent.ActivatePopupMenu(event.mScreenPos.x, event.mScreenPos.y, vdspan(items.begin(), items.end()));

	if ((unsigned)index < xcmdOrder.size() && !items[index].mbDisabled) {
		ExecuteXCmd(dev, busIndex, *xcmds[xcmdOrder[index]]);
		return true;
	}

	return false;
}

bool ATUIControllerDevices::GetXCmdContext(IATDevice *&dev, sint32& busIndex) {
	return GetXCmdContext(mTreeView.GetSelectedNode(), static_cast<DeviceNode *>(mTreeView.GetSelectedVirtualItem()), dev, busIndex);
}

bool ATUIControllerDevices::GetXCmdContext(VDUIProxyTreeViewControl::NodeRef selectedTreeNode, DeviceNode *selectedDeviceNode, IATDevice *&dev, sint32& busIndex) {
	dev = nullptr;
	busIndex = -1;

	if (selectedTreeNode && selectedTreeNode == mTreeView.GetRootNode()) {
		// computer node
		return true;
	}
	
	if (!selectedDeviceNode)
		return false;

	if (selectedDeviceNode->mpDev) {
		// device node
		dev = selectedDeviceNode->mpDev;

		return true;
	} else if (selectedDeviceNode->mpDevParent) {
		// bus node
		dev = selectedDeviceNode->mpParent->mpDev;
		busIndex = (sint32)selectedDeviceNode->mBusIndex;

		return true;
	}

	return false;
}

void ATUIControllerDevices::ExecuteXCmd(IATDevice *dev, sint32 busIndex, IATDeviceXCmd& xcmd) {
	try {
		xcmd.Invoke(mDevMgr, dev, busIndex);
	} catch(const MyError& e) {
		mParent.ShowError(e);
	}

	if (xcmd.IsPostRefreshNeeded())
		OnDataExchange(false);
}

void ATUIControllerDevices::UpdateIcons() {
	mTreeView.InitImageList(1, 0, 0);

	VDPixmapBuffer pxbuf;
	if (ATLoadImageResource(IDB_WARNING, pxbuf))
		mTreeView.AddImage(pxbuf);
}
