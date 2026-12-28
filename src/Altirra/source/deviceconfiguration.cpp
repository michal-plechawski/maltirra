#include <deviceconfiguration.h>

#include <algorithm>
#include <exception>
#include <unordered_set>
#include <vector>

#include <at/atcore/device.h>
#include <at/atcore/deviceparent.h>
#include <at/atcore/propertyset.h>
#include <vd2/system/Error.h>
#include <vd2/system/strutil.h>
#include <vd2/vdjson/jsonreader.h>
#include <vd2/vdjson/jsonvalue.h>

#include <devicemanager.h>

namespace {
	[[noreturn]] void InvalidConfiguration(const char *message) {
		throw MyError("Invalid device configuration: %s", message);
	}

	bool ParseIndex(const wchar_t *text, uint32& index) {
		if (!text || !*text) return false;
		uint32 value = 0;
		for (const wchar_t *p = text; *p; ++p) {
			if (*p < L'0' || *p > L'9') return false;
			const uint32 digit = (uint32)(*p - L'0');
			if (value > (UINT32_MAX - digit) / 10) return false;
			value = value * 10 + digit;
		}
		index = value;
		return true;
	}

	const ATDeviceDefinition *ValidateNode(ATDeviceManager& manager, const VDJSONValueRef& node, bool child, uint32 depth = 0) {
		if (depth > 64 || !node.IsObject())
			InvalidConfiguration("device entries must be objects with a bounded nesting depth");

		const VDJSONValueRef tagValue = node["tag"];
		if (!tagValue.IsString() || !*tagValue.AsString())
			InvalidConfiguration("every device needs a non-empty string tag");

		VDStringA tag = VDTextWToA(tagValue.AsString());
		if (tag.empty()) InvalidConfiguration("device tag is not representable");

		bool markedInternal = tag[0] == '_';
		if (markedInternal) tag.erase(tag.begin());
		const ATDeviceDefinition *def = manager.GetDeviceDefinition(tag.c_str());
		if (!def || !def->mpFactoryFn)
			InvalidConfiguration("device tag has no registered factory");
		const bool internal = (def->mFlags & kATDeviceDefFlag_Internal) != 0;
		if (markedInternal != internal)
			InvalidConfiguration("internal device tags must use the serialized underscore form");
		if (internal && child)
			InvalidConfiguration("internal devices cannot be attached as children");
		if ((def->mFlags & kATDeviceDefFlag_Hidden) && !child)
			InvalidConfiguration("hidden root devices cannot be imported as user devices");
		if (internal && !manager.GetDeviceByTag(def->mpTag))
			InvalidConfiguration("serialized internal device is not present in the manager");

		const VDJSONValueRef params = node["params"];
		if (!params.IsNull()) {
			if (!params.IsObject()) InvalidConfiguration("device params must be an object");
			for (const auto& property : params.AsObject()) {
				const VDJSONValueRef value = property.GetValue();
				if (!value.IsNull() && !value.IsBool() && !value.IsNumeric() && !value.IsString())
					InvalidConfiguration("device params must contain scalar values");
			}
		}

		const VDJSONValueRef buses = node["buses"];
		const VDJSONValueRef legacyChildren = node["children"];
		if (!buses.IsNull()) {
			if (!buses.IsObject() || !legacyChildren.IsNull())
				InvalidConfiguration("buses must be an object and cannot be combined with legacy children");
			for (const auto& busEntry : buses.AsObject()) {
				uint32 busIndex = 0;
				if (!ParseIndex(busEntry.GetName(), busIndex))
					InvalidConfiguration("bus keys must be unsigned decimal indices");
				const VDJSONValueRef busNode = busEntry.GetValue();
				if (!busNode.IsObject() || !busNode["children"].IsArray())
					InvalidConfiguration("each bus needs a children array");
				const VDJSONValueRef children = busNode["children"];
				for (size_t i = 0; i < children.GetArrayLength(); ++i)
					ValidateNode(manager, children[i], true, depth + 1);
			}
		} else if (!legacyChildren.IsNull()) {
			if (!legacyChildren.IsArray()) InvalidConfiguration("legacy children must be an array");
			for (size_t i = 0; i < legacyChildren.GetArrayLength(); ++i)
				ValidateNode(manager, legacyChildren[i], true, depth + 1);
		}

		return def;
	}

	void ValidateDocument(ATDeviceManager& manager, const VDJSONValueRef& root) {
		if (root.IsObject()) {
			ValidateNode(manager, root, false);
			return;
		}
		if (!root.IsArray()) InvalidConfiguration("root must be a device object or array");
		for (size_t i = 0; i < root.GetArrayLength(); ++i)
			ValidateNode(manager, root[i], false);
	}

	void AttachChild(ATDeviceManager& manager, IATDeviceParent& parent, IATDevice *child, uint32 busIndex) {
		IATDeviceBus *bus = parent.GetDeviceBus(busIndex);
		if (!bus) {
			manager.RemoveDevice(child);
			InvalidConfiguration("requested parent bus does not exist");
		}
		bus->AddChildDevice(child);
		if (child->GetParent() != &parent || child->GetParentBusIndex() != busIndex) {
			manager.RemoveDevice(child);
			InvalidConfiguration("device does not support the requested parent bus");
		}
	}

	IATDevice *CreateNode(ATDeviceManager& manager, const VDJSONValueRef& node, IATDeviceParent *parent = nullptr, int64 busIndex = -1) {
		VDStringA serializedTag = VDTextWToA(node["tag"].AsString());
		const bool internal = !serializedTag.empty() && serializedTag[0] == '_';
		if (internal) serializedTag.erase(serializedTag.begin());
		const ATDeviceDefinition *def = manager.GetDeviceDefinition(serializedTag.c_str());
		ATPropertySet properties;
		manager.DeserializeProps(properties, node["params"]);

		IATDevice *device = nullptr;
		if (internal) {
			device = manager.GetDeviceByTag(def->mpTag);
			if (!device) InvalidConfiguration("serialized internal device is not present");
			device->SetSettings(properties);
		} else {
			device = manager.AddDevice(def, properties, parent != nullptr);
			if (!device) InvalidConfiguration("device factory did not register a device");
			if (parent) {
				if (busIndex >= 0) {
					AttachChild(manager, *parent, device, (uint32)busIndex);
				} else {
					bool attached = false;
					for (uint32 i = 0; IATDeviceBus *bus = parent->GetDeviceBus(i); ++i) {
						bus->AddChildDevice(device);
						if (device->GetParent() == parent && device->GetParentBusIndex() == i) {
							attached = true;
							break;
						}
					}
					if (!attached) {
						manager.RemoveDevice(device);
						InvalidConfiguration("device does not support any bus on its requested parent");
					}
				}
			}
		}

		if (const VDJSONValueRef buses = node["buses"]; buses.IsObject()) {
			auto *deviceParent = vdpoly_cast<IATDeviceParent *>(device);
			if (!deviceParent) InvalidConfiguration("device declares buses but is not a parent");
			for (const auto& busEntry : buses.AsObject()) {
				uint32 index = 0;
				if (!ParseIndex(busEntry.GetName(), index)) InvalidConfiguration("invalid bus index");
				const VDJSONValueRef children = busEntry.GetValue()["children"];
				for (size_t i = 0; i < children.GetArrayLength(); ++i)
					CreateNode(manager, children[i], deviceParent, (int64)index);
			}
		} else if (const VDJSONValueRef children = node["children"]; children.IsArray()) {
			auto *deviceParent = vdpoly_cast<IATDeviceParent *>(device);
			if (!deviceParent) InvalidConfiguration("device declares children but is not a parent");
			for (size_t i = 0; i < children.GetArrayLength(); ++i)
				CreateNode(manager, children[i], deviceParent);
		}

		return device;
	}

	void RemoveSubtree(ATDeviceManager& manager, IATDevice& device) {
		if (auto *parent = vdpoly_cast<IATDeviceParent *>(&device)) {
			for (uint32 i = 0; IATDeviceBus *bus = parent->GetDeviceBus(i); ++i) {
				vdfastvector<IATDevice *> children;
				bus->GetChildDevices(children);
				for (IATDevice *child : children)
					RemoveSubtree(manager, *child);
			}
		}
		manager.RemoveDevice(&device);
	}

	void RemoveNewDevices(ATDeviceManager& manager, const std::unordered_set<IATDevice *>& oldDevices) {
		std::vector<vdrefptr<IATDevice>> roots;
		for (IATDevice *device : manager.GetDevices(true, false, false)) {
			if (!oldDevices.contains(device)) roots.emplace_back(device);
		}
		for (const auto& device : roots) {
			RemoveSubtree(manager, *device);
		}
	}

	bool HasProtectedFlag(IATDevice& device) {
		ATDeviceInfo info {};
		device.GetDeviceInfo(info);
		return (info.mpDef->mFlags & (kATDeviceDefFlag_Internal | kATDeviceDefFlag_Hidden)) != 0;
	}

	bool HasProtectedDescendant(IATDevice& device) {
		if (HasProtectedFlag(device)) return true;
		if (auto *parent = vdpoly_cast<IATDeviceParent *>(&device)) {
			for (uint32 i = 0; IATDeviceBus *bus = parent->GetDeviceBus(i); ++i) {
				vdfastvector<IATDevice *> children;
				bus->GetChildDevices(children);
				for (IATDevice *child : children)
					if (HasProtectedDescendant(*child)) return true;
			}
		}
		return false;
	}

	void ApplyDocument(ATDeviceManager& manager, const VDJSONValueRef& root) {
		if (root.IsObject()) {
			CreateNode(manager, root);
		} else {
			for (size_t i = 0; i < root.GetArrayLength(); ++i)
				CreateNode(manager, root[i]);
		}
	}

	void RestoreInternalSettings(ATDeviceManager& manager, const VDJSONValueRef& root) {
		auto restoreNode = [&](auto&& self, const VDJSONValueRef& node) -> void {
			const VDJSONValueRef tagValue = node["tag"];
			if (tagValue.IsString()) {
				VDStringA tag = VDTextWToA(tagValue.AsString());
				if (!tag.empty() && tag[0] == '_') {
					tag.erase(tag.begin());
					if (const ATDeviceDefinition *def = manager.GetDeviceDefinition(tag.c_str())) {
						if (IATDevice *device = manager.GetDeviceByTag(def->mpTag)) {
							ATPropertySet properties;
							manager.DeserializeProps(properties, node["params"]);
							device->SetSettings(properties);
						}
					}
				}
			}
			const VDJSONValueRef buses = node["buses"];
			if (buses.IsObject()) {
				for (const auto& busEntry : buses.AsObject()) {
					const VDJSONValueRef children = busEntry.GetValue()["children"];
					if (children.IsArray())
						for (size_t i = 0; i < children.GetArrayLength(); ++i) self(self, children[i]);
				}
			} else {
				const VDJSONValueRef children = node["children"];
				if (children.IsArray())
					for (size_t i = 0; i < children.GetArrayLength(); ++i) self(self, children[i]);
			}
		};
		if (root.IsObject()) restoreNode(restoreNode, root);
		else if (root.IsArray())
			for (size_t i = 0; i < root.GetArrayLength(); ++i) restoreNode(restoreNode, root[i]);
	}

	void ParseDocument(const wchar_t *text, VDJSONDocument& doc) {
		if (!text) InvalidConfiguration("document is null");
		VDJSONReader reader;
		if (!reader.Parse(text, wcslen(text) * sizeof(wchar_t), doc))
			InvalidConfiguration("document is not valid JSON");
	}
}

vdrefptr<IATDevice> ATDeviceConfiguration::Add(const char *tag, const ATPropertySet& properties, IATDevice *parent, uint32 busIndex) {
	const ATDeviceDefinition *def = mManager.GetDeviceDefinition(tag);
	if (!def || !def->mpFactoryFn) InvalidConfiguration("device tag has no registered factory");
	if (def->mFlags & (kATDeviceDefFlag_Internal | kATDeviceDefFlag_Hidden))
		InvalidConfiguration("internal or hidden devices cannot be added by user configuration");
	if (!parent && busIndex)
		InvalidConfiguration("a bus index requires a parent device");
	if (parent) {
		auto *parentDevice = vdpoly_cast<IATDevice *>(parent);
		if (!parentDevice) InvalidConfiguration("parent is not a device");
		bool attached = false;
		for (IATDevice *current : mManager.GetDevices(false, false, false))
			attached |= current == parentDevice;
		if (!attached) InvalidConfiguration("parent is not an attached device");
		auto *parentInterface = vdpoly_cast<IATDeviceParent *>(parent);
		if (!parentInterface || !parentInterface->GetDeviceBus(busIndex)) InvalidConfiguration("requested parent bus does not exist");
	}

	IATDevice *device = mManager.AddDevice(def, properties, parent != nullptr);
	if (!device) InvalidConfiguration("device factory did not register a device");
	if (parent) AttachChild(mManager, *vdpoly_cast<IATDeviceParent *>(parent), device, busIndex);
	return vdrefptr<IATDevice>(device);
}

void ATDeviceConfiguration::Update(IATDevice& device, const ATPropertySet& properties) {
	bool found = false;
	for (IATDevice *current : mManager.GetDevices(false, false, false))
		found |= current == &device;
	if (!found) InvalidConfiguration("device is not attached to this manager");
	if (HasProtectedFlag(device)) {
		device.SetSettings(properties);
		return;
	}
	mManager.ReconfigureDevice(device, properties);
}

void ATDeviceConfiguration::Remove(IATDevice& device) {
	bool found = false;
	for (IATDevice *current : mManager.GetDevices(false, false, false))
		found |= current == &device;
	if (!found) InvalidConfiguration("device is not attached to this manager");
	if (HasProtectedDescendant(device))
		InvalidConfiguration("internal or hidden devices cannot be deleted");
	RemoveSubtree(mManager, device);
}

VDStringW ATDeviceConfiguration::Export() const {
	VDStringW document;
	mManager.SerializeDevice(nullptr, document, true, true);
	return document;
}

void ATDeviceConfiguration::Import(const wchar_t *text, bool replace) {
	VDJSONDocument document;
	ParseDocument(text, document);
	ValidateDocument(mManager, document.Root());

	VDStringW rollbackDocument;
	mManager.SerializeDevice(nullptr, rollbackDocument, true, true);
	VDJSONDocument rollback;
	ParseDocument(rollbackDocument.c_str(), rollback);
	ValidateDocument(mManager, rollback.Root());

	std::unordered_set<IATDevice *> oldDevices;
	for (IATDevice *device : mManager.GetDevices(false, false, false)) oldDevices.insert(device);

	if (replace) {
		std::vector<vdrefptr<IATDevice>> roots;
		for (IATDevice *device : mManager.GetDevices(true, false, false)) roots.emplace_back(device);
		for (const auto& device : roots) {
			ATDeviceInfo info {};
			device->GetDeviceInfo(info);
			if (!(info.mpDef->mFlags & (kATDeviceDefFlag_Hidden | kATDeviceDefFlag_Internal)) && HasProtectedDescendant(*device))
				InvalidConfiguration("cannot replace a device tree containing protected devices");
		}
		for (const auto& device : roots) {
			ATDeviceInfo info {};
			device->GetDeviceInfo(info);
			if (!(info.mpDef->mFlags & (kATDeviceDefFlag_Hidden | kATDeviceDefFlag_Internal)))
				RemoveSubtree(mManager, *device);
		}
	}

	try {
		ApplyDocument(mManager, document.Root());
	} catch (...) {
		const std::exception_ptr failure = std::current_exception();
		RemoveNewDevices(mManager, oldDevices);
		if (replace) {
			std::vector<vdrefptr<IATDevice>> roots;
			for (IATDevice *device : mManager.GetDevices(true, false, false)) roots.emplace_back(device);
			for (const auto& device : roots) {
				ATDeviceInfo info {};
				device->GetDeviceInfo(info);
				if (!(info.mpDef->mFlags & (kATDeviceDefFlag_Hidden | kATDeviceDefFlag_Internal)))
					RemoveSubtree(mManager, *device);
			}
		}
		try {
			if (replace) ApplyDocument(mManager, rollback.Root());
			else RestoreInternalSettings(mManager, rollback.Root());
		} catch (...) { throw MyError("Device configuration rollback failed."); }
		std::rethrow_exception(failure);
	}
}
