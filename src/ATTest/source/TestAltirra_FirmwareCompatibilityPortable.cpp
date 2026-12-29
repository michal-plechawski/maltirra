// Functional compatibility policy tests for kernel firmware selection.
#include <array>
#include <cstdint>
#include <at/attest/portabletest.h>
#include <firmwarecompatibility.h>

bool ATTestAltirraFirmwareCompatibilityHardwareModes(ATPortableTestContext& context) {
	constexpr std::array<ATHardwareMode, kATHardwareModeCount> modes {{
		kATHardwareMode_800, kATHardwareMode_800XL, kATHardwareMode_5200,
		kATHardwareMode_XEGS, kATHardwareMode_1200XL, kATHardwareMode_130XE,
		kATHardwareMode_1400XL
	}};
	constexpr std::array<ATFirmwareType, 9> types {{
		kATFirmwareType_Kernel800_OSA, kATFirmwareType_Kernel800_OSB,
		kATFirmwareType_KernelXL, kATFirmwareType_KernelXEGS, kATFirmwareType_Kernel5200,
		kATFirmwareType_Kernel1200XL, kATFirmwareType_Basic, kATFirmwareType_Game,
		kATFirmwareType_850Handler
	}};
	constexpr ATHardwareMode expected[kATHardwareModeCount][9] = {
		// OSA, OSB, XL, XEGS, 5200, 1200XL, BASIC, Game, 850Handler
		{kATHardwareMode_800, kATHardwareMode_800, kATHardwareMode_800XL, kATHardwareMode_XEGS, kATHardwareMode_5200, kATHardwareMode_1200XL, kATHardwareMode_800, kATHardwareMode_800, kATHardwareMode_800},
		{kATHardwareMode_800XL, kATHardwareMode_800XL, kATHardwareMode_800XL, kATHardwareMode_800XL, kATHardwareMode_5200, kATHardwareMode_800XL, kATHardwareMode_800XL, kATHardwareMode_800XL, kATHardwareMode_800XL},
		{kATHardwareMode_800, kATHardwareMode_800, kATHardwareMode_800XL, kATHardwareMode_XEGS, kATHardwareMode_5200, kATHardwareMode_1200XL, kATHardwareMode_5200, kATHardwareMode_5200, kATHardwareMode_5200},
		{kATHardwareMode_XEGS, kATHardwareMode_XEGS, kATHardwareMode_XEGS, kATHardwareMode_XEGS, kATHardwareMode_5200, kATHardwareMode_XEGS, kATHardwareMode_XEGS, kATHardwareMode_XEGS, kATHardwareMode_XEGS},
		{kATHardwareMode_1200XL, kATHardwareMode_1200XL, kATHardwareMode_1200XL, kATHardwareMode_1200XL, kATHardwareMode_5200, kATHardwareMode_1200XL, kATHardwareMode_1200XL, kATHardwareMode_1200XL, kATHardwareMode_1200XL},
		{kATHardwareMode_130XE, kATHardwareMode_130XE, kATHardwareMode_130XE, kATHardwareMode_130XE, kATHardwareMode_5200, kATHardwareMode_130XE, kATHardwareMode_130XE, kATHardwareMode_130XE, kATHardwareMode_130XE},
		{kATHardwareMode_1400XL, kATHardwareMode_1400XL, kATHardwareMode_1400XL, kATHardwareMode_1400XL, kATHardwareMode_5200, kATHardwareMode_1400XL, kATHardwareMode_1400XL, kATHardwareMode_1400XL, kATHardwareMode_1400XL},
	};

	for (size_t modeIndex = 0; modeIndex < modes.size(); ++modeIndex)
		for (size_t typeIndex = 0; typeIndex < types.size(); ++typeIndex)
			AT_PORTABLE_TEST_ASSERT(context, ATGetKernelFirmwareHardwareMode(modes[modeIndex], types[typeIndex]) == expected[modeIndex][typeIndex]);

	for (const ATHardwareMode invalid : {kATHardwareModeCount, static_cast<ATHardwareMode>(UINT32_MAX)})
		for (ATFirmwareType type : types)
			AT_PORTABLE_TEST_ASSERT(context, ATGetKernelFirmwareHardwareMode(invalid, type) == invalid);

	return true;
}

bool ATTestAltirraFirmwareCompatibilityMemoryModes(ATPortableTestContext& context) {
	constexpr std::array<ATMemoryMode, kATMemoryModeCount> modes {{
		kATMemoryMode_48K, kATMemoryMode_52K, kATMemoryMode_64K, kATMemoryMode_128K,
		kATMemoryMode_320K, kATMemoryMode_576K, kATMemoryMode_1088K, kATMemoryMode_16K,
		kATMemoryMode_8K, kATMemoryMode_24K, kATMemoryMode_32K, kATMemoryMode_40K,
		kATMemoryMode_320K_Compy, kATMemoryMode_576K_Compy, kATMemoryMode_256K
	}};
	constexpr std::array<ATFirmwareType, 6> types {{
		kATFirmwareType_KernelXL, kATFirmwareType_Kernel1200XL, kATFirmwareType_KernelXEGS,
		kATFirmwareType_Kernel5200, kATFirmwareType_Kernel800_OSA, kATFirmwareType_Basic
	}};
	constexpr ATMemoryMode expected[kATMemoryModeCount][6] = {
		{kATMemoryMode_64K, kATMemoryMode_64K, kATMemoryMode_48K, kATMemoryMode_48K, kATMemoryMode_48K, kATMemoryMode_48K},
		{kATMemoryMode_64K, kATMemoryMode_64K, kATMemoryMode_52K, kATMemoryMode_52K, kATMemoryMode_52K, kATMemoryMode_52K},
		{kATMemoryMode_64K, kATMemoryMode_64K, kATMemoryMode_64K, kATMemoryMode_64K, kATMemoryMode_64K, kATMemoryMode_64K},
		{kATMemoryMode_128K, kATMemoryMode_128K, kATMemoryMode_128K, kATMemoryMode_128K, kATMemoryMode_128K, kATMemoryMode_128K},
		{kATMemoryMode_320K, kATMemoryMode_320K, kATMemoryMode_320K, kATMemoryMode_320K, kATMemoryMode_320K, kATMemoryMode_320K},
		{kATMemoryMode_576K, kATMemoryMode_576K, kATMemoryMode_576K, kATMemoryMode_576K, kATMemoryMode_576K, kATMemoryMode_576K},
		{kATMemoryMode_1088K, kATMemoryMode_1088K, kATMemoryMode_1088K, kATMemoryMode_1088K, kATMemoryMode_1088K, kATMemoryMode_1088K},
		{kATMemoryMode_16K, kATMemoryMode_16K, kATMemoryMode_16K, kATMemoryMode_16K, kATMemoryMode_16K, kATMemoryMode_16K},
		{kATMemoryMode_64K, kATMemoryMode_64K, kATMemoryMode_8K, kATMemoryMode_8K, kATMemoryMode_8K, kATMemoryMode_8K},
		{kATMemoryMode_64K, kATMemoryMode_64K, kATMemoryMode_24K, kATMemoryMode_24K, kATMemoryMode_24K, kATMemoryMode_24K},
		{kATMemoryMode_64K, kATMemoryMode_64K, kATMemoryMode_32K, kATMemoryMode_32K, kATMemoryMode_32K, kATMemoryMode_32K},
		{kATMemoryMode_64K, kATMemoryMode_64K, kATMemoryMode_40K, kATMemoryMode_40K, kATMemoryMode_40K, kATMemoryMode_40K},
		{kATMemoryMode_320K_Compy, kATMemoryMode_320K_Compy, kATMemoryMode_320K_Compy, kATMemoryMode_320K_Compy, kATMemoryMode_320K_Compy, kATMemoryMode_320K_Compy},
		{kATMemoryMode_576K_Compy, kATMemoryMode_576K_Compy, kATMemoryMode_576K_Compy, kATMemoryMode_576K_Compy, kATMemoryMode_576K_Compy, kATMemoryMode_576K_Compy},
		{kATMemoryMode_256K, kATMemoryMode_256K, kATMemoryMode_256K, kATMemoryMode_256K, kATMemoryMode_256K, kATMemoryMode_256K},
	};

	for (size_t modeIndex = 0; modeIndex < modes.size(); ++modeIndex)
		for (size_t typeIndex = 0; typeIndex < types.size(); ++typeIndex)
			AT_PORTABLE_TEST_ASSERT(context, ATGetKernelFirmwareMemoryMode(modes[modeIndex], types[typeIndex]) == expected[modeIndex][typeIndex]);

	for (const ATMemoryMode invalid : {kATMemoryModeCount, static_cast<ATMemoryMode>(UINT32_MAX)})
		for (ATFirmwareType type : types)
			AT_PORTABLE_TEST_ASSERT(context, ATGetKernelFirmwareMemoryMode(invalid, type) == invalid);

	// Hardware/profile changes can set a fresh 16K mode. The helper must use
	// that current state, not a previous larger value that it may have seen.
	const ATMemoryMode memoryAfterProfileChange = kATMemoryMode_16K;
	AT_PORTABLE_TEST_ASSERT(context, ATGetKernelFirmwareMemoryMode(memoryAfterProfileChange, kATFirmwareType_KernelXL) == kATMemoryMode_16K);
	return true;
}
