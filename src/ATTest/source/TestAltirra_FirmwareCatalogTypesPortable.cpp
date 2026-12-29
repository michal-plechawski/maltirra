#include <array>
#include <cwchar>
#include <vector>

#include <at/attest/portabletest.h>
#include <firmwarecatalogtypes.h>

bool ATTestAltirraFirmwareCatalogCategories(ATPortableTestContext& context) {
	const auto categories=ATGetFirmwareCategories();
	AT_PORTABLE_TEST_ASSERT(context,categories.size()==4);
	static constexpr const wchar_t *kNames[]={L"Computer",L"Printers",L"Disk Drives",L"Hardware"};
	static constexpr size_t kCounts[]={12,3,24,23};
	static constexpr ATFirmwareType kComputer[]={
		kATFirmwareType_Kernel800_OSA,kATFirmwareType_Kernel800_OSB,kATFirmwareType_Kernel1200XL,kATFirmwareType_KernelXL,
		kATFirmwareType_KernelXEGS,kATFirmwareType_Game,kATFirmwareType_1400XLHandler,kATFirmwareType_1450XLDiskHandler,
		kATFirmwareType_1450XLDiskController,kATFirmwareType_1450XLTONGDiskController,kATFirmwareType_Kernel5200,kATFirmwareType_Basic
	};
	static constexpr ATFirmwareType kPrinters[]={kATFirmwareType_820,kATFirmwareType_1025,kATFirmwareType_1029};
	static constexpr ATFirmwareType kDiskDrives[]={
		kATFirmwareType_810,kATFirmwareType_Happy810,kATFirmwareType_810Archiver,kATFirmwareType_810Turbo,kATFirmwareType_815,
		kATFirmwareType_1050,kATFirmwareType_1050Duplicator,kATFirmwareType_USDoubler,kATFirmwareType_Speedy1050,kATFirmwareType_Happy1050,
		kATFirmwareType_SuperArchiver,kATFirmwareType_TOMS1050,kATFirmwareType_Tygrys1050,kATFirmwareType_IndusGT,
		kATFirmwareType_1050Turbo,kATFirmwareType_1050TurboII,kATFirmwareType_ISPlate,kATFirmwareType_XF551,kATFirmwareType_ATR8000,
		kATFirmwareType_Percom,kATFirmwareType_PercomAT,kATFirmwareType_PercomATSPD,kATFirmwareType_AMDC,kATFirmwareType_SpeedyXF
	};
	static constexpr ATFirmwareType kHardware[]={
		kATFirmwareType_U1MB,kATFirmwareType_MyIDE2,kATFirmwareType_SIDE,kATFirmwareType_SIDE2,kATFirmwareType_SIDE3,
		kATFirmwareType_KMKJZIDE,kATFirmwareType_KMKJZIDE2,kATFirmwareType_KMKJZIDE2_SDX,kATFirmwareType_BlackBox,
		kATFirmwareType_BlackBoxFloppy,kATFirmwareType_MIO,kATFirmwareType_835,kATFirmwareType_850,kATFirmwareType_1030Firmware,
		kATFirmwareType_1030InternalROM,kATFirmwareType_1030ExternalROM,kATFirmwareType_RapidusFlash,kATFirmwareType_RapidusCorePBI,
		kATFirmwareType_WarpOS,kATFirmwareType_1090Firmware,kATFirmwareType_1090Charset,kATFirmwareType_Bit3Firmware,kATFirmwareType_Bit3Charset
	};
	static constexpr const ATFirmwareType *kExpectedTypes[]={kComputer,kPrinters,kDiskDrives,kHardware};
	std::vector<bool> seen(kATFirmwareTypeCount,false);
	size_t total=0;
	for(size_t i=0;i<categories.size();++i) {
		AT_PORTABLE_TEST_ASSERT(context,categories[i].mpCategoryName && !std::wcscmp(categories[i].mpCategoryName,kNames[i]));
		AT_PORTABLE_TEST_ASSERT(context,categories[i].mEntries.size()==kCounts[i]);
		size_t entryIndex=0;
		for(const auto& entry:categories[i].mEntries) {
			AT_PORTABLE_TEST_ASSERT(context,entry.mType>kATFirmwareType_Unknown && entry.mType<kATFirmwareTypeCount);
			AT_PORTABLE_TEST_ASSERT(context,entry.mType==kExpectedTypes[i][entryIndex]);
			AT_PORTABLE_TEST_ASSERT(context,!seen[entry.mType]);
			AT_PORTABLE_TEST_ASSERT(context,entry.mpShortName && *entry.mpShortName);
			seen[entry.mType]=true;
			++total;
			++entryIndex;
		}
	}
	AT_PORTABLE_TEST_ASSERT(context,total==62);
	AT_PORTABLE_TEST_ASSERT(context,!seen[kATFirmwareType_Unknown]);
	for(ATFirmwareType type:{kATFirmwareType_5200Cartridge,kATFirmwareType_MyIDE,kATFirmwareType_850Relocator,kATFirmwareType_850Handler})
		AT_PORTABLE_TEST_ASSERT(context,!seen[type]);
	return true;
}

bool ATTestAltirraFirmwareCatalogNamesAndAliases(ATPortableTestContext& context) {
	const wchar_t *shortName=ATTryGetFirmwareShortTypeName(kATFirmwareType_1400XLHandler);
	AT_PORTABLE_TEST_ASSERT(context,shortName && !std::wcscmp(shortName,L"1400XL Handler"));
	AT_PORTABLE_TEST_ASSERT(context,!std::wcscmp(ATTryGetFirmwareLongTypeName(kATFirmwareType_1400XLHandler),L"1400XL/XLD Handler"));
	AT_PORTABLE_TEST_ASSERT(context,!std::wcscmp(ATTryGetFirmwareShortTypeName(kATFirmwareType_1450XLTONGDiskController),L"\"TONG\" Disk Controller"));
	AT_PORTABLE_TEST_ASSERT(context,!std::wcscmp(ATTryGetFirmwareLongTypeName(kATFirmwareType_1450XLTONGDiskController),L"1450XLD \"TONG\" Disk Controller"));
	AT_PORTABLE_TEST_ASSERT(context,!std::wcscmp(ATTryGetFirmwareShortTypeName(kATFirmwareType_BlackBoxFloppy),L"BB Floppy Board"));
	AT_PORTABLE_TEST_ASSERT(context,!std::wcscmp(ATTryGetFirmwareLongTypeName(kATFirmwareType_BlackBoxFloppy),L"Black Box Floppy Board"));
	const wchar_t *fallback=ATTryGetFirmwareLongTypeName(kATFirmwareType_Kernel800_OSA);
	AT_PORTABLE_TEST_ASSERT(context,fallback==ATTryGetFirmwareShortTypeName(kATFirmwareType_Kernel800_OSA));
	AT_PORTABLE_TEST_ASSERT(context,!std::wcscmp(fallback,L"400/800 OS-A"));
	AT_PORTABLE_TEST_ASSERT(context,ATTryGetFirmwareShortTypeName(kATFirmwareType_MyIDE)==nullptr);
	AT_PORTABLE_TEST_ASSERT(context,ATTryGetFirmwareShortTypeName(kATFirmwareType_5200Cartridge)==nullptr);
	AT_PORTABLE_TEST_ASSERT(context,ATTryGetFirmwareLongTypeName(kATFirmwareType_850Relocator)==nullptr);
	AT_PORTABLE_TEST_ASSERT(context,ATTryGetFirmwareLongTypeName(kATFirmwareType_850Handler)==nullptr);
	AT_PORTABLE_TEST_ASSERT(context,ATTryGetFirmwareShortTypeName(kATFirmwareType_Unknown)==nullptr);
	AT_PORTABLE_TEST_ASSERT(context,ATTryGetFirmwareLongTypeName((ATFirmwareType)-1)==nullptr);
	AT_PORTABLE_TEST_ASSERT(context,ATTryGetFirmwareShortTypeName(kATFirmwareTypeCount)==nullptr);
	const auto categories=ATGetFirmwareCategories();
	const wchar_t *stableName=categories[0].mEntries.begin()->mpShortName;
	(void)ATGetFirmwareCategories();
	AT_PORTABLE_TEST_ASSERT(context,stableName==ATTryGetFirmwareShortTypeName(kATFirmwareType_Kernel800_OSA));
	return true;
}

bool ATTestAltirraFirmwareCatalogSpecificLabels(ATPortableTestContext& context) {
	static constexpr const wchar_t *kLabels[]={
		L"BASIC rev. A",L"BASIC rev. B",L"BASIC rev. C",L"OS-A",L"OS-B",L"XL/XE OS ver. 2",L"XL/XE/XEGS OS ver. 4"
	};
	for(uint32 i=1;i<kATSpecificFirmwareTypeCount;++i) {
		const auto type=(ATSpecificFirmwareType)i;
		const wchar_t *label=ATGetSpecificFirmwareLabel(type);
		AT_PORTABLE_TEST_ASSERT(context,label && !std::wcscmp(label,kLabels[i-1]));
		AT_PORTABLE_TEST_ASSERT(context,label==ATGetSpecificFirmwareLabel(type));
	}
	AT_PORTABLE_TEST_ASSERT(context,ATGetSpecificFirmwareLabel(kATSpecificFirmwareType_None)==nullptr);
	AT_PORTABLE_TEST_ASSERT(context,ATGetSpecificFirmwareLabel(kATSpecificFirmwareTypeCount)==nullptr);
	AT_PORTABLE_TEST_ASSERT(context,ATGetSpecificFirmwareLabel((ATSpecificFirmwareType)-1)==nullptr);
	return true;
}
