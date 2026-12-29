// Functional tests for the firmware selection lists used by the system dialog.
#include <algorithm>
#include <array>
#include <at/attest/portabletest.h>
#include <vd2/system/registry.h>
#include <vd2/system/registrymemory.h>
#include <firmwareselection.h>

namespace {
	struct RegistryScope {
		IVDRegistryProvider *mpPrevious = VDGetRegistryProvider();
		VDStringA mAppKey {VDRegistryAppKey::getDefaultKey()};
		VDRegistryProviderMemory mProvider;
		RegistryScope() {
			VDSetRegistryProvider(&mProvider);
			VDRegistryAppKey::setDefaultKey("FirmwareSelectionPortableTests");
		}
		~RegistryScope() {
			VDRegistryAppKey::setDefaultKey(mAppKey.c_str());
			VDSetRegistryProvider(mpPrevious);
		}
	};

	uint64 AddFirmware(ATFirmwareManager& manager, const wchar_t *path, const wchar_t *name, ATFirmwareType type) {
		ATFirmwareInfo info {};
		info.mPath = path;
		info.mName = name;
		info.mType = type;
		manager.AddFirmware(info);
		return ATGetFirmwareIdFromPath(path);
	}

	bool HasId(const vdfastvector<const ATFirmwareInfo *>& list, uint64 id) {
		return std::any_of(list.begin(), list.end(), [id](const ATFirmwareInfo *info) { return info->mId == id; });
	}

	bool IsOwned(const vdvector<ATFirmwareInfo>& owner, const ATFirmwareInfo *info) {
		return std::any_of(owner.begin(), owner.end(), [info](const ATFirmwareInfo& item) { return &item == info; });
	}

	bool HasOwnerId(const vdvector<ATFirmwareInfo>& owner, uint64 id) {
		return std::any_of(owner.begin(), owner.end(), [id](const ATFirmwareInfo& info) { return info.mId == id; });
	}

	size_t FindIdIndex(const vdfastvector<const ATFirmwareInfo *>& list, uint64 id) {
		for (size_t i = 0; i < list.size(); ++i)
			if (list[i]->mId == id)
				return i;
		return list.size();
	}

	bool HasUniqueOwnedPointers(const vdvector<ATFirmwareInfo>& owner, const vdfastvector<const ATFirmwareInfo *>& list) {
		for (size_t i = 0; i < list.size(); ++i) {
			if (!list[i] || !IsOwned(owner, list[i]))
				return false;
			for (size_t j = i + 1; j < list.size(); ++j)
				if (list[i] == list[j] || list[i]->mId == list[j]->mId)
					return false;
		}
		return true;
	}

	void BuildKernel(const ATFirmwareManager& manager, ATHardwareMode mode, vdvector<ATFirmwareInfo>& owner, vdfastvector<const ATFirmwareInfo *>& list) {
		ATBuildKernelFirmwareList(manager, mode, owner, list);
	}
}

bool ATTestAltirraFirmwareSelectionAutoselectAndOwnership(ATPortableTestContext& context) {
	RegistryScope registry;
	ATFirmwareManager manager;
	const uint64 osa = AddFirmware(manager, L"selection-auto-osa.rom", L"Visible OSA", kATFirmwareType_Kernel800_OSA);
	AddFirmware(manager, L"selection-auto-basic.rom", L"Visible BASIC", kATFirmwareType_Basic);

	vdvector<ATFirmwareInfo> owner;
	vdfastvector<const ATFirmwareInfo *> list;
	ATBuildKernelFirmwareList(manager, kATHardwareMode_800, owner, list);
	AT_PORTABLE_TEST_ASSERT(context, !list.empty() && list[0]->mId == 0 && list[0]->mName == L"[Autoselect]");
	AT_PORTABLE_TEST_ASSERT(context, list[0]->mFlags == 0 && list[0]->mPath.empty() && list[0]->mType == kATFirmwareType_Unknown && list[0]->mbVisible && !list[0]->mbAutoselect);
	AT_PORTABLE_TEST_ASSERT(context, HasId(list, osa) && HasUniqueOwnedPointers(owner, list));
	for (const ATFirmwareInfo *info : list)
		AT_PORTABLE_TEST_ASSERT(context, info->mbVisible);
	vdvector<ATFirmwareInfo> catalog;
	manager.GetFirmwareList(catalog);
	bool foundHiddenKernel = false;
	for (const ATFirmwareInfo& info : catalog) {
		if (!info.mbVisible && ATIsKernelFirmwareType(info.mType)) {
			foundHiddenKernel = true;
			AT_PORTABLE_TEST_ASSERT(context, !HasId(list, info.mId));
		}
	}
	AT_PORTABLE_TEST_ASSERT(context, foundHiddenKernel);
	AT_PORTABLE_TEST_ASSERT(context, HasOwnerId(owner, kATFirmwareId_NoKernel));
	BuildKernel(manager, kATHardwareMode_800XL, owner, list);
	AT_PORTABLE_TEST_ASSERT(context, HasOwnerId(owner, kATFirmwareId_NoKernel) && !HasId(list, kATFirmwareId_NoKernel));

	ATBuildBASICFirmwareList(manager, owner, list);
	AT_PORTABLE_TEST_ASSERT(context, !list.empty() && list[0]->mId == 0 && HasUniqueOwnedPointers(owner, list));
	AT_PORTABLE_TEST_ASSERT(context, HasId(list, ATGetFirmwareIdFromPath(L"selection-auto-basic.rom")));
	for (const ATFirmwareInfo *info : list)
		AT_PORTABLE_TEST_ASSERT(context, info->mId == 0 || (info->mbVisible && info->mType == kATFirmwareType_Basic));

	for (const ATFirmwareInfo *info : list)
		AT_PORTABLE_TEST_ASSERT(context, info->mbVisible);
	return true;
}

bool ATTestAltirraFirmwareSelectionKernelCompatibility(ATPortableTestContext& context) {
	RegistryScope registry;
	ATFirmwareManager manager;
	constexpr std::array<ATFirmwareType, 7> types {{
		kATFirmwareType_Kernel800_OSA, kATFirmwareType_Kernel800_OSB, kATFirmwareType_KernelXL,
		kATFirmwareType_KernelXEGS, kATFirmwareType_Kernel5200, kATFirmwareType_Kernel1200XL,
		kATFirmwareType_Basic
	}};
	constexpr bool expectedByMode[kATHardwareModeCount][6] = {
		// OSA, OSB, XL, XEGS, 5200, 1200XL
		{ true,  true,  false, false, false, false }, // 800
		{ true,  true,  true,  true,  false, true  }, // 800XL
		{ false, false, false, false, true,  false }, // 5200
		{ true,  true,  true,  true,  false, true  }, // XEGS
		{ true,  true,  true,  true,  false, true  }, // 1200XL
		{ true,  true,  true,  true,  false, true  }, // 130XE
		{ true,  true,  true,  true,  false, true  }, // 1400XL
	};
	std::array<uint64, types.size()> ids {};
	for (size_t i = 0; i < types.size(); ++i) {
		VDStringW path;
		path.sprintf(L"selection-kernel-%u.rom", static_cast<unsigned>(i));
		VDStringW name;
		name.sprintf(L"Kernel candidate %u", static_cast<unsigned>(i));
		ids[i] = AddFirmware(manager, path.c_str(), name.c_str(), types[i]);
	}

	vdvector<ATFirmwareInfo> owner;
	vdfastvector<const ATFirmwareInfo *> list;
	for (uint32 modeIndex = 0; modeIndex < kATHardwareModeCount; ++modeIndex) {
		const auto mode = static_cast<ATHardwareMode>(modeIndex);
		BuildKernel(manager, mode, owner, list);
		AT_PORTABLE_TEST_ASSERT(context, list.size() >= 1 && list[0]->mId == 0 && HasUniqueOwnedPointers(owner, list));
		for (size_t i = 0; i < types.size(); ++i)
			AT_PORTABLE_TEST_ASSERT(context, HasId(list, ids[i]) == (i < 6 && expectedByMode[modeIndex][i]));
		for (size_t i = 1; i < list.size(); ++i)
			AT_PORTABLE_TEST_ASSERT(context, list[i]->mType != kATFirmwareType_Basic && list[i]->mbVisible);
	}

	BuildKernel(manager, static_cast<ATHardwareMode>(UINT32_MAX), owner, list);
	AT_PORTABLE_TEST_ASSERT(context, list.size() == 1 && list[0]->mId == 0 && HasUniqueOwnedPointers(owner, list));
	BuildKernel(manager, static_cast<ATHardwareMode>(kATHardwareModeCount), owner, list);
	AT_PORTABLE_TEST_ASSERT(context, list.size() == 1 && list[0]->mId == 0 && HasUniqueOwnedPointers(owner, list));
	return true;
}

bool ATTestAltirraFirmwareSelectionBasicAndOrdering(ATPortableTestContext& context) {
	RegistryScope registry;
	ATFirmwareManager manager;
	const uint64 alpha = AddFirmware(manager, L"selection-basic-alpha.rom", L"alpha BASIC", kATFirmwareType_Basic);
	const uint64 bravo = AddFirmware(manager, L"selection-basic-bravo.rom", L"Bravo BASIC", kATFirmwareType_Basic);
	const uint64 charlie = AddFirmware(manager, L"selection-basic-charlie.rom", L"CHARLIE BASIC", kATFirmwareType_Basic);
	const uint64 kernel = AddFirmware(manager, L"selection-basic-kernel.rom", L"A kernel", kATFirmwareType_KernelXL);

	vdvector<ATFirmwareInfo> owner;
	vdfastvector<const ATFirmwareInfo *> list;
	ATBuildBASICFirmwareList(manager, owner, list);
	AT_PORTABLE_TEST_ASSERT(context, list.size() >= 4 && list[0]->mId == 0 && HasUniqueOwnedPointers(owner, list));
	AT_PORTABLE_TEST_ASSERT(context, HasId(list, alpha) && HasId(list, bravo) && HasId(list, charlie) && !HasId(list, kernel));
	for (size_t i = 1; i < list.size(); ++i) {
		AT_PORTABLE_TEST_ASSERT(context, list[i]->mbVisible && list[i]->mType == kATFirmwareType_Basic);
		if (i > 1)
			AT_PORTABLE_TEST_ASSERT(context, list[i - 1]->mName.comparei(list[i]->mName) <= 0);
	}
	AT_PORTABLE_TEST_ASSERT(context, FindIdIndex(list, alpha) < FindIdIndex(list, bravo));
	AT_PORTABLE_TEST_ASSERT(context, FindIdIndex(list, bravo) < FindIdIndex(list, charlie));
	return true;
}

bool ATTestAltirraFirmwareSelectionRefresh(ATPortableTestContext& context) {
	RegistryScope registry;
	ATFirmwareManager manager;
	const uint64 first = AddFirmware(manager, L"selection-refresh-first.rom", L"First BASIC", kATFirmwareType_Basic);
	vdvector<ATFirmwareInfo> ownerA;
	vdfastvector<const ATFirmwareInfo *> listA;
	ATBuildBASICFirmwareList(manager, ownerA, listA);
	AT_PORTABLE_TEST_ASSERT(context, HasId(listA, first));

	const uint64 second = AddFirmware(manager, L"selection-refresh-second.rom", L"Second BASIC", kATFirmwareType_Basic);
	ATBuildBASICFirmwareList(manager, ownerA, listA);
	AT_PORTABLE_TEST_ASSERT(context, HasId(listA, first) && HasId(listA, second) && HasUniqueOwnedPointers(ownerA, listA));

	vdvector<ATFirmwareInfo> ownerB;
	vdfastvector<const ATFirmwareInfo *> listB;
	ATBuildKernelFirmwareList(manager, kATHardwareMode_800, ownerB, listB);
	AT_PORTABLE_TEST_ASSERT(context, listB.size() == 2 && listB[0]->mId == 0 && HasId(listB, kATFirmwareId_Kernel_LLE) && HasUniqueOwnedPointers(ownerB, listB));
	AT_PORTABLE_TEST_ASSERT(context, HasId(listA, second) && IsOwned(ownerA, listA[1]) && IsOwned(ownerB, listB[0]));

	manager.RemoveFirmware(first);
	ATBuildBASICFirmwareList(manager, ownerA, listA);
	AT_PORTABLE_TEST_ASSERT(context, !HasId(listA, first) && HasId(listA, second) && HasUniqueOwnedPointers(ownerA, listA));

	manager.RemoveFirmware(second);
	const uint64 changed = AddFirmware(manager, L"selection-refresh-second.rom", L"Second kernel", kATFirmwareType_Kernel800_OSB);
	ATBuildBASICFirmwareList(manager, ownerA, listA);
	AT_PORTABLE_TEST_ASSERT(context, !HasId(listA, second) && !HasId(listA, changed) && listA.size() >= 1 && listA[0]->mId == 0);
	BuildKernel(manager, kATHardwareMode_800, ownerA, listA);
	AT_PORTABLE_TEST_ASSERT(context, HasId(listA, changed) && !HasId(listA, first) && HasUniqueOwnedPointers(ownerA, listA));
	return true;
}
