#!/usr/bin/env bash
set -euo pipefail

repository_root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)
cd "$repository_root"

compiler=${CXX:-clang++}
build_root=${BUILD_ROOT:-$repository_root/obj/macOS_arm64}
output_root=${OUTPUT_ROOT:-$repository_root/out/macOS_arm64}

common_flags=(
	-std=c++23
	-arch arm64
	-mmacosx-version-min=15.0
	-O2
	-DNDEBUG
	-Isrc/platform/macOS_arm64/ATNetworkSockets/h
	-Wno-nonportable-include-path
	-Wno-unknown-pragmas
)

compile_one() {
	local source_file=$1
	local relative_path=${source_file#src/}
	local component

	if [[ $relative_path == platform/macOS_arm64/* ]]; then
		local platform_relative=${relative_path#platform/macOS_arm64/}
		component=${platform_relative%%/*}
	else
		component=${relative_path%%/*}
	fi

	local object_file="$build_root/$source_file.o"
	local dependency_file="$object_file.d"
	local stamp_file="$object_file.sha256"
	local object_hash
	local dependency_text
	local dependency_files

	if [[ -f $dependency_file ]]; then
		dependency_text=$(sed -e '1s/^[^:]*: //' -e 's/\\$//' "$dependency_file" | tr '\n' ' ')
		IFS=' ' read -r -a dependency_files <<< "$dependency_text"
	else
		dependency_files=()
	fi

	if [[ -f $object_file && -f $stamp_file && ${#dependency_files[@]} -gt 0 ]]; then
		local dependency
		local dependencies_present=true
		for dependency in "${dependency_files[@]}"; do
			if [[ ! -f $dependency ]]; then
				dependencies_present=false
				break
			fi
		done

		if [[ $dependencies_present == true ]]; then
			object_hash=$(
				{
					printf '%s\n' "$MACOS_ARM64_BUILD_SIGNATURE"
					shasum -a 256 "${dependency_files[@]}"
				} |
				shasum -a 256 |
				awk '{print $1}'
			)

			if [[ $(<"$stamp_file") == "$object_hash" ]]; then
				printf 'CACHED  %s\n' "$source_file"
				return
			fi
		fi
	fi

	mkdir -p "$(dirname "$object_file")"
	local temporary_object="$object_file.tmp.$$"
	local temporary_dependency="$dependency_file.tmp.$$"
	local temporary_stamp="$stamp_file.tmp.$$"

	"$compiler" "${common_flags[@]}" \
		-Isrc/platform/macOS_arm64/"$component"/h \
		-Isrc/platform/macOS_arm64/h \
		-Isrc/"$component"/h \
		-Isrc/"$component"/source \
		-Isrc/"$component"/autogen \
		-Isrc/Altirra/autobuild \
		-Isrc/Altirra/autobuild_default \
		-Isrc/platform/macOS_arm64/Altirra/h \
		-Isrc/Altirra/h \
		-Isrc/ATIO/h \
		-Isrc/h \
		-MMD \
		-MF "$temporary_dependency" \
		-MT "$object_file" \
		-c "$source_file" \
		-o "$temporary_object"

	dependency_text=$(sed -e '1s/^[^:]*: //' -e 's/\\$//' "$temporary_dependency" | tr '\n' ' ')
	IFS=' ' read -r -a dependency_files <<< "$dependency_text"
	object_hash=$(
		{
			printf '%s\n' "$MACOS_ARM64_BUILD_SIGNATURE"
			shasum -a 256 "${dependency_files[@]}"
		} |
		shasum -a 256 |
		awk '{print $1}'
	)

	mv "$temporary_object" "$object_file"
	mv "$temporary_dependency" "$dependency_file"
	printf '%s\n' "$object_hash" > "$temporary_stamp"
	mv "$temporary_stamp" "$stamp_file"
	printf 'COMPILED %s\n' "$source_file"
}

if [[ ${1:-} == --compile-one ]]; then
	compile_one "$2"
	exit 0
fi

build_mode=full
case ${1:-} in
	"") ;;
	--tests-only) build_mode=tests ;;
	--help|-h)
		printf 'Usage: %s [--tests-only]\n' "$0"
		printf '  --tests-only  Build the test runner without packaging the application.\n'
		exit 0 ;;
	*) printf 'Unknown build option: %s\n' "$1" >&2; exit 1 ;;
esac
if [[ $# -gt 1 ]]; then
	printf 'Only one build option is supported.\n' >&2
	exit 1
fi

build_started=$SECONDS
phase_started=$SECONDS
report_phase() {
	printf 'TIMING %s: %ss\n' "$1" "$((SECONDS - phase_started))"
	phase_started=$SECONDS
}

if [[ $(uname -s) != Darwin || $(uname -m) != arm64 ]]; then
	printf 'This build requires macOS on ARM64; detected %s/%s.\n' "$(uname -s)" "$(uname -m)" >&2
	exit 1
fi

if ! command -v "$compiler" >/dev/null 2>&1; then
	printf 'C++ compiler not found: %s\n' "$compiler" >&2
	exit 1
fi

jobs=${JOBS:-$(sysctl -n hw.logicalcpu)}
if [[ ! $jobs =~ ^[1-9][0-9]*$ ]]; then
	printf 'JOBS must be a positive integer; got: %s\n' "$jobs" >&2
	exit 1
fi

mkdir -p "$build_root"

compiler_version=$($compiler --version)
sdk_version=$(xcrun --sdk macosx --show-sdk-version)
build_format_version=4
MACOS_ARM64_BUILD_SIGNATURE=$(printf '%s\n%s\n%s\n%s\n' \
	"$compiler_version" \
	"${common_flags[*]}" \
	"$sdk_version" \
	"$build_format_version" |
	shasum -a 256 |
	awk '{print $1}')

export CXX="$compiler"
export BUILD_ROOT="$build_root"
export OUTPUT_ROOT="$output_root"
export MACOS_ARM64_BUILD_SIGNATURE

portable_test_sources=(
	src/platform/macOS_arm64/ATTest/source/main.cpp
	src/ATTest/source/portabletests.cpp
	src/ATTest/source/TestAltirra_UIPresentationPortable.cpp
	src/ATTest/source/TestAltirra_DebuggerExpressionPortable.cpp
	src/ATTest/source/TestAltirra_AssemblerPortable.cpp
	src/ATTest/source/TestAltirra_CS8900APortable.cpp
	src/ATTest/source/TestAltirra_EthernetClockPortable.cpp
	src/ATTest/source/TestAltirra_DragonCartPortable.cpp
	src/ATTest/source/TestAltirra_DebuggerPortable.cpp
	src/ATTest/source/TestAltirra_SDDevicesPortable.cpp
	src/ATTest/source/TestAltirra_WarpOSPortable.cpp
	src/ATTest/source/TestAltirra_VeronicaPortable.cpp
	src/ATTest/source/TestDevices_BlockFilterPortable.cpp
	src/ATTest/source/TestDevices_SIOClockPortable.cpp
	src/ATTest/source/TestDevices_DonglePortable.cpp
	src/ATTest/source/TestDevices_SerialLeavesPortable.cpp
	src/ATTest/source/TestDevices_ParallelLeavesPortable.cpp
	src/ATTest/source/TestDevices_SIOHelpersPortable.cpp
	src/ATTest/source/TestDevices_CorvusPortable.cpp
	src/ATTest/source/TestDevices_ExeLoaderPortable.cpp
	src/ATTest/source/TestDevices_NetSerialPortable.cpp
	src/ATTest/source/TestAltirra_PipeSerialPortable.cpp
	src/ATTest/source/TestAltirra_DeviceCatalogPortable.cpp
	src/ATTest/source/TestAltirra_DeviceConfigurationPortable.cpp
	src/ATTest/source/TestAltirra_GenericConfigPortable.cpp
	src/ATTest/source/TestAltirra_NetSerialConfigPortable.cpp
	src/ATTest/source/TestAltirra_ConfigValidationPortable.cpp
	src/ATTest/source/TestAltirra_AdapterConfigPortable.cpp
	src/ATTest/source/TestAltirra_PrinterVideoConfigPortable.cpp
	src/ATTest/source/TestAltirra_DeviceOptionsPortable.cpp
	src/ATTest/source/TestAltirra_CovoxKMKConfigPortable.cpp
	src/ATTest/source/TestAltirra_KMK2ConfigPortable.cpp
	src/ATTest/source/TestAltirra_ATR8000ConfigPortable.cpp
	src/ATTest/source/TestAltirra_PercomConfigPortable.cpp
	src/ATTest/source/TestAltirra_GenericConfigExtensionsPortable.cpp
	src/ATTest/source/TestAltirra_AMDCConfigPortable.cpp
	src/ATTest/source/TestAltirra_VirtFATConfigPortable.cpp
	src/ATTest/source/TestAltirra_SliderConfigExtensionsPortable.cpp
	src/ATTest/source/TestAltirra_Happy810ConfigPortable.cpp
	src/ATTest/source/TestAltirra_StringConfigExtensionsPortable.cpp
	src/ATTest/source/TestAltirra_DongleConfigPortable.cpp
	src/ATTest/source/TestAltirra_VeronicaConfigPortable.cpp
	src/ATTest/source/TestAltirra_BlackBoxConfigPortable.cpp
	src/ATTest/source/TestAltirra_GenericConfigIntMappingPortable.cpp
	src/ATTest/source/TestAltirra_GenericConfigStringDropDownPortable.cpp
	src/ATTest/source/TestAltirra_ModemConfigsPortable.cpp
	src/ATTest/source/TestAltirra_StorageConfigPortable.cpp
	src/ATTest/source/TestAltirra_QuickStatePortable.cpp
	src/ATTest/source/TestAltirra_MouseInputPortable.cpp
	src/ATTest/source/TestAltirra_JoystickTransformsPortable.cpp
	src/ATTest/source/TestAltirra_JoystickManagerPortable.cpp
	src/platform/macOS_arm64/ATTest/source/TestAltirra_JoystickMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_JoystickSourceMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_JoystickSetupMac.mm
	src/platform/macOS_arm64/ATTest/source/TestNativeUI_MouseCaptureMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_MouseInputMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_GenericConfigMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_AdapterConfigMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_PrinterVideoConfigMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_DeviceOptionsMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_CovoxKMKConfigMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_KMK2ATRConfigMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_PercomConfigMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_AMDCVirtFATConfigMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_Happy810ConfigMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_DongleConfigMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_VeronicaConfigMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_BlackBoxConfigMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_StringDropDownMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_ModemConfigMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_StorageConfigMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_QuickStateMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_DevicesMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_DevicesApplicationMac.mm
	src/ATTest/source/TestAltirra_PipeSerialSIOPortable.cpp
	src/platform/macOS_arm64/ATTest/source/pipeserialpeer_macos.cpp
	src/platform/macOS_arm64/ATTest/source/TestAltirra_PipeSerialMac.mm
	src/ATTest/source/TestAltirra_CustomNetworkPortable.cpp
	src/ATTest/source/TestAltirra_CustomVMTypesPortable.cpp
	src/ATTest/source/TestAltirra_CustomDevicePortable.cpp
	src/ATTest/source/TestAltirra_CustomHardwarePortable.cpp
	src/ATTest/source/TestAltirra_PNGDecoderPortable.cpp
	src/ATTest/source/TestATVM_CompilerPortable.cpp
	src/ATTest/source/TestIO_AudioReaderDetectPortable.cpp
	src/platform/macOS_arm64/ATTest/source/TestAltirra_UICommandsMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_UICommandFilesMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_CustomDeviceMac.mm
	src/ATTest/source/TestDevices_VideoLeavesPortable.cpp
	src/ATTest/source/TestDevices_SuperSALTPortable.cpp
	src/ATTest/source/TestDevices_LibraryDiskDrivePortable.cpp
	src/ATTest/source/TestDevices_VFATPortable.cpp
	src/ATTest/source/TestDevices_MultiplexerPortable.cpp
	src/ATTest/source/TestDevices_XEP80Portable.cpp
	src/platform/macOS_arm64/ATTest/source/TestAltirra_UIRenderMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_ApplicationMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_EnhancedTextMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_SpeedApplicationMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_CaptionApplicationMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_ApplicationActivityMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_PowerOnDelayMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_ApplicationMenuMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_SystemSettingsMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_BootStorageMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_ResetPolicyMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_BootSettingsMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_BootOptionsMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_DisplayOptionsMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_PanZoomMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_LightPenCalibrationMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_LightPenCalibrationLifetimeMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_LightPenCalibrationInputMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_LightPenOptionsMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_LightPenSettingsDialogMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_FullscreenMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_FullscreenControllerMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_KeyboardApplicationMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_KeyboardInputMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_KeyboardOptionsMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_KeyboardSettingsMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_KeyboardCustomizeMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_KeyboardShortcutsMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_KeyboardShortcutsApplicationMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_CaptionSettingsMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_FirmwareMenusMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_FirmwareCatalogMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_FirmwareCatalogApplicationMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_DebuggerMac.mm
	src/ATTest/source/TestAltirra_ArtifactingFiltersPortable.cpp
	src/ATTest/source/TestAltirra_ArtifactingParamsPortable.cpp
	src/ATTest/source/TestAltirra_ArtifactingEnginePortable.cpp
	src/ATTest/source/TestAltirra_ConsoleTextPortable.cpp
	src/platform/macOS_arm64/ATTest/source/TestAltirra_ConsoleMac.mm
	src/ATTest/source/TestAltirra_ArtifactingColorCorrectPortable.cpp
	src/ATTest/source/TestAltirra_ArtifactingNEONPortable.cpp
	src/ATTest/source/TestAltirra_ArtifactingNTSCNEONPortable.cpp
	src/ATTest/source/TestAltirra_ArtifactingPALNEONPortable.cpp
	src/ATTest/source/TestAltirra_ArtifactingPALPortable.cpp
	src/ATTest/source/TestAltirra_AudioRawSourcePortable.cpp
	src/ATTest/source/TestAltirra_AudioStockSamplesPortable.cpp
	src/ATTest/source/TestAltirra_BlockDevDiskAdapterPortable.cpp
	src/ATTest/source/TestAltirra_CallbackPortable.cpp
	src/ATTest/source/TestAltirra_CartridgePortPortable.cpp
	src/ATTest/source/TestAltirra_CIOPortable.cpp
	src/ATTest/source/TestAltirra_Printer1025Portable.cpp
	src/ATTest/source/TestAltirra_Printer1029Portable.cpp
	src/ATTest/source/TestAltirra_Printer820Portable.cpp
	src/ATTest/source/TestAltirra_Printer820BusPortable.cpp
	src/ATTest/source/TestAltirra_Video1090Portable.cpp
	src/ATTest/source/TestAltirra_Video1090BusPortable.cpp
	src/ATTest/source/TestAltirra_VideoBit3Portable.cpp
	src/ATTest/source/TestAltirra_Interface850CorePortable.cpp
	src/ATTest/source/TestAltirra_BlackBoxFloppyPortable.cpp
	src/ATTest/source/TestAltirra_BlackBoxFloppyDiskPortable.cpp
	src/ATTest/source/TestAltirra_Interface850BusPortable.cpp
	src/ATTest/source/TestAltirra_VideoBit3BusPortable.cpp
	src/ATTest/source/TestEmulation_CRTCPortable.cpp
	src/ATTest/source/TestEmulation_RTCMCP7951XPortable.cpp
	src/ATTest/source/TestEmulation_RIOTPortable.cpp
	src/ATTest/source/TestEmulation_VIAPortable.cpp
	src/ATTest/source/TestEmulation_VIATimer2Portable.cpp
	src/ATTest/source/TestEmulation_VIAShiftPortable.cpp
	src/ATTest/source/TestEmulation_ACIA6551Portable.cpp
	src/ATTest/source/TestAltirra_BlackBoxPortable.cpp
	src/ATTest/source/TestAltirra_BlackBoxBusPortable.cpp
	src/ATTest/source/TestAltirra_BlackBoxStatePortable.cpp
	src/ATTest/source/TestAltirra_MIOPortable.cpp
	src/ATTest/source/TestAltirra_MIOBusPortable.cpp
	src/ATTest/source/TestAltirra_MIOStatePortable.cpp
	src/ATTest/source/TestAltirra_IDEPortable.cpp
	src/ATTest/source/TestAltirra_IDECommandsPortable.cpp
	src/ATTest/source/TestAltirra_IDEStatePortable.cpp
	src/ATTest/source/TestAltirra_XELCFPortable.cpp
	src/ATTest/source/TestAltirra_XELCFStatePortable.cpp
	src/ATTest/source/TestAltirra_PBIDiskPortable.cpp
	src/ATTest/source/TestAltirra_PBIDiskBridgePortable.cpp
	src/ATTest/source/TestAltirra_RapidusPortable.cpp
	src/ATTest/source/TestCore_DeviceServicesPortable.cpp
	src/ATTest/source/TestEmulation_V3021Portable.cpp
	src/ATTest/source/TestEmulation_DS1305Portable.cpp
	src/ATTest/source/TestEmulation_PhonePortable.cpp
	src/ATTest/source/TestDevices_ModemSoundPortable.cpp
	src/ATTest/source/TestAltirra_U1MBPortable.cpp
	src/ATTest/source/TestAltirra_U1MBFlashPortable.cpp
	src/ATTest/source/TestAltirra_U1MBStatePortable.cpp
	src/ATTest/source/TestAltirra_U1MBRTCPortable.cpp
	src/ATTest/source/TestAltirra_AudioMonitorPortable.cpp
	src/ATTest/source/TestAltirra_VGMPortable.cpp
	src/ATTest/source/TestAltirra_ModemTCPPortable.cpp
	src/ATTest/source/TestAltirra_ModemPortable.cpp
	src/ATTest/source/TestAltirra_1400XLPortable.cpp
	src/ATTest/source/TestAltirra_1450XLDPortable.cpp
	src/ATTest/source/TestAltirra_Modem1030FullPortable.cpp
	src/ATTest/source/TestAltirra_Modem1030FullSIOPortable.cpp
	src/ATTest/source/TestAltirra_Modem1030FullNetworkPortable.cpp
	src/ATTest/source/TestAltirra_Modem1030Portable.cpp
	src/ATTest/source/TestAltirra_Modem1030SIOPortable.cpp
	src/ATTest/source/TestAltirra_Modem1030NetworkPortable.cpp
	src/ATTest/source/TestAltirra_PocketModemPortable.cpp
	src/ATTest/source/TestAltirra_PocketModemNetworkPortable.cpp
	src/ATTest/source/TestAltirra_MPP1000EPortable.cpp
	src/ATTest/source/TestAltirra_SX212Portable.cpp
	src/ATTest/source/TestAltirra_UIStatusPortable.cpp
	src/ATTest/source/TestAltirra_UIAudioPortable.cpp
	src/ATTest/source/TestAltirra_SimulatorPortable.cpp
	src/platform/macOS_arm64/ATTest/source/TestAltirra_SimulatorMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_UIAudioMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_UIStatusMac.mm
	src/ATTest/source/TestAltirra_SettingsProfilesPortable.cpp
	src/ATTest/source/TestAltirra_SettingsMachinePortable.cpp
	src/ATTest/source/TestAltirra_SettingsInputMapsPortable.cpp
	src/ATTest/source/TestAltirra_SettingsDevicesPortable.cpp
	src/ATTest/source/TestAltirra_SettingsMediaPortable.cpp
	src/ATTest/source/TestAltirra_SettingsAccelerationPortable.cpp
	src/ATTest/source/TestAltirra_SettingsDebuggingPortable.cpp
	src/ATTest/source/TestAltirra_SettingsSoundPortable.cpp
	src/ATTest/source/TestAltirra_EnhancedTextFramePortable.cpp
	src/ATTest/source/TestAltirra_SettingsInputPortable.cpp
	src/ATTest/source/TestAltirra_SettingsViewPortable.cpp
	src/ATTest/source/TestAltirra_SettingsSessionPortable.cpp
	src/ATTest/source/TestAltirra_SpeedTimingPortable.cpp
	src/ATTest/source/TestAltirra_WindowCaptionPortable.cpp
	src/ATTest/source/TestAltirra_UIActivityPortable.cpp
	src/ATTest/source/TestAltirra_PowerOnDelayPortable.cpp
	src/ATTest/source/TestAltirra_MenuDefinitionPortable.cpp
	src/ATTest/source/TestAltirra_BootStoragePortable.cpp
	src/ATTest/source/TestAltirra_UIResetPolicyPortable.cpp
	src/ATTest/source/TestAltirra_BootSettingsPortable.cpp
	src/ATTest/source/TestAltirra_DisplaySettingsPortable.cpp
	src/ATTest/source/TestAltirra_DisplayPanZoomPortable.cpp
	src/ATTest/source/TestAltirra_LightPenCalibrationPortable.cpp
	src/ATTest/source/TestAltirra_LightPenSettingsPortable.cpp
	src/ATTest/source/TestAltirra_FullscreenStatePortable.cpp
	src/ATTest/source/TestAltirra_KeyboardLayoutPortable.cpp
	src/ATTest/source/TestAltirra_KeyboardSettingsPortable.cpp
	src/ATTest/source/TestAltirra_KeyboardCustomizePortable.cpp
	src/ATTest/source/TestDita_AccelTablePortable.cpp
	src/ATTest/source/TestDita_AccelFormatPortable.cpp
	src/ATTest/source/TestATNativeUI_AccelEditModelPortable.cpp
	src/ATTest/source/TestAltirra_UICommandCatalogPortable.cpp
	src/ATTest/source/TestNativeUI_ProgressParentPortable.cpp
	src/ATTest/source/TestNativeUI_PostedCallsPortable.cpp
	src/ATTest/source/TestCore_ProgressPortable.cpp
	src/ATTest/source/TestAltirra_UIProgressModelPortable.cpp
	src/ATTest/source/TestAltirra_KeyboardAcceleratorsPortable.cpp
	src/ATTest/source/TestAltirra_SettingsColorPortable.cpp
	src/ATTest/source/TestAltirra_SettingsProfileChoicesPortable.cpp
	src/ATTest/source/TestAltirra_SettingsCallbacksPortable.cpp
	src/ATTest/source/TestAltirra_AutoSaveLifetimePortable.cpp
	src/ATTest/source/TestAltirra_AutoSavePortable.cpp
	src/ATTest/source/TestAltirra_DebuggerLogPortable.cpp
	src/ATTest/source/TestAltirra_DebuggerLogMachinePortable.cpp
	src/ATTest/source/TestAltirra_DebugTargetPortable.cpp
	src/ATTest/source/TestAltirra_DebugTargetHistoryPortable.cpp
	src/ATTest/source/TestAltirra_MemoryManagerBanksPortable.cpp
	src/ATTest/source/TestAltirra_OptionsPortable.cpp
	src/ATTest/source/TestAltirra_KMKJZPortable.cpp
	src/ATTest/source/TestAltirra_KMKJZMemoryPortable.cpp
	src/ATTest/source/TestAltirra_KMKJZIRQAudioPortable.cpp
	src/ATTest/source/TestAltirra_SIDEPortable.cpp
	src/ATTest/source/TestAltirra_SIDE3Portable.cpp
	src/ATTest/source/TestAltirra_MidiOutputPortable.cpp
	src/ATTest/source/TestAltirra_MidiMatePortable.cpp
	src/platform/macOS_arm64/ATTest/source/TestAltirra_MidiOutputMac.mm
	src/ATTest/source/TestAltirra_SIDEMemoryPortable.cpp
	src/ATTest/source/TestAltirra_SIDEStatePortable.cpp
	src/ATTest/source/TestAltirra_MyIDEPortable.cpp
	src/ATTest/source/TestAltirra_MyIDEMemoryPortable.cpp
	src/ATTest/source/TestAltirra_MyIDEStatePortable.cpp
	src/ATTest/source/TestAltirra_SoundBoardPortable.cpp
	src/ATTest/source/TestAltirra_SoundBoardAudioPortable.cpp
	src/ATTest/source/TestAltirra_SoundBoardIRQPortable.cpp
	src/ATTest/source/TestAltirra_RS232Portable.cpp
	src/ATTest/source/TestAltirra_RS232NetworkPortable.cpp
	src/ATTest/source/TestAltirra_RS232SIOPortable.cpp
	src/ATTest/source/TestAltirra_SX212SIOPortable.cpp
	src/ATTest/source/TestAltirra_SX212NetworkPortable.cpp
	src/ATTest/source/TestAltirra_MPP1000ENetworkPortable.cpp
	src/ATTest/source/TestAltirra_1450XLDFullPortable.cpp
	src/ATTest/source/TestAltirra_1400XLModemPortable.cpp
	src/ATTest/source/TestAltirra_ModemNetworkPortable.cpp
	src/platform/macOS_arm64/ATTest/source/modemtcpnativefixture_macos.cpp
	src/ATTest/source/TestAltirra_RapidusMemoryPortable.cpp
	src/ATTest/source/TestAltirra_RapidusStoragePortable.cpp
	src/ATTest/source/TestEmulation_ACIA6551StatePortable.cpp
	src/ATTest/source/TestAltirra_Printer1029BusPortable.cpp
	src/ATTest/source/TestCoProc_8048Portable.cpp
	src/ATTest/source/TestAltirra_Printer1025BusPortable.cpp
	src/ATTest/source/TestCoProc_8051InstructionsPortable.cpp
	src/ATTest/source/TestCoProc_8051TimersPortable.cpp
	src/ATTest/source/TestCoProc_8051Portable.cpp
	src/ATTest/source/TestCoProc65802Portable.cpp
	src/ATTest/source/TestAltirra_815Portable.cpp
	src/ATTest/source/TestAltirra_815RawPortable.cpp
	src/ATTest/source/TestAltirra_815BusPortable.cpp
	src/ATTest/source/TestAltirra_ATR8000Portable.cpp
	src/ATTest/source/TestAltirra_ATR8000DiskPortable.cpp
	src/ATTest/source/TestAltirra_ATR8000BusPortable.cpp
	src/ATTest/source/TestEmu_CTCPortable.cpp
	src/ATTest/source/TestAltirra_PercomPortable.cpp
	src/ATTest/source/TestAltirra_PercomDiskPortable.cpp
	src/ATTest/source/TestAltirra_PercomBusPortable.cpp
	src/ATTest/source/TestAltirra_AMDCPortable.cpp
	src/ATTest/source/TestAltirra_AMDCDiskPortable.cpp
	src/ATTest/source/TestAltirra_AMDCBusPortable.cpp
	src/ATTest/source/TestEmu_ACIA6850Portable.cpp
	src/ATTest/source/TestAltirra_IndusGTPortable.cpp
	src/ATTest/source/TestAltirra_IndusGTControlsPortable.cpp
	src/ATTest/source/TestAltirra_IndusGTBusPortable.cpp
	src/ATTest/source/TestAltirra_SpeedyXFPortable.cpp
	src/ATTest/source/TestAltirra_SpeedyXFBusPortable.cpp
	src/ATTest/source/TestAltirra_FullDrivePortable.cpp
	src/ATTest/source/TestAltirra_FullDriveMemoryPortable.cpp
	src/ATTest/source/TestAltirra_FullDriveBusPortable.cpp
	src/ATTest/source/TestAltirra_XF551Portable.cpp
	src/ATTest/source/TestAltirra_XF551BusPortable.cpp
	src/ATTest/source/TestAltirra_FDCPortable.cpp
	src/ATTest/source/TestAltirra_FDCTransferPortable.cpp
	src/ATTest/source/TestAltirra_FDCTrackPortable.cpp
	src/ATTest/source/TestAltirra_DiskDriveBaseQueuesPortable.cpp
	src/ATTest/source/TestAltirra_DiskDriveBaseServicesPortable.cpp
	src/ATTest/source/TestAltirra_DiskDriveBaseTargetPortable.cpp
	src/ATTest/source/TestAltirra_PCLinkPortable.cpp
	src/ATTest/source/TestAltirra_PCLinkFilesPortable.cpp
	src/ATTest/source/TestAltirra_PCLinkStatePortable.cpp
	src/ATTest/source/TestAltirra_HostDevicePortable.cpp
	src/ATTest/source/TestAltirra_HostDeviceFilesPortable.cpp
	src/ATTest/source/TestAltirra_HostDeviceStatePortable.cpp
	src/ATTest/source/TestAltirra_CIOTransfersPortable.cpp
	src/ATTest/source/TestAltirra_CIOIntegrationPortable.cpp
	src/ATTest/source/TestAltirra_VirtualScreenPortable.cpp
	src/ATTest/source/TestAltirra_VirtualScreenInputPortable.cpp
	src/ATTest/source/TestAltirra_BasicLoaderPortable.cpp
	src/ATTest/source/TestAltirra_ProgramLoaderPortable.cpp
	src/ATTest/source/TestAltirra_DeviceManagerPortable.cpp
	src/ATTest/source/TestAltirra_DeviceManagerStatePortable.cpp
	src/ATTest/source/TestAltirra_CPUTraceProcessorPortable.cpp
	src/ATTest/source/TestAltirra_CPUTracerPortable.cpp
	src/ATTest/source/TestAltirra_MathPackPortable.cpp
	src/ATTest/source/TestAltirra_FastBootPortable.cpp
	src/ATTest/source/TestAltirra_CartridgeEmulatorPortable.cpp
	src/ATTest/source/TestAltirra_CartridgeStatePortable.cpp
	src/ATTest/source/TestAltirra_CheatEnginePortable.cpp
	src/ATTest/source/TestAltirra_ConstantsPortable.cpp
	src/ATTest/source/TestAltirra_CompatDBPortable.cpp
	src/ATTest/source/TestAltirra_CPUMemoryPortable.cpp
	src/ATTest/source/TestAltirra_CPUStatesPortable.cpp
	src/ATTest/source/TestAltirra_MainCPUBreakpoints.cpp
	src/ATTest/source/TestAltirra_MainCPU6502Portable.cpp
	src/ATTest/source/TestAltirra_MainCPU816Portable.cpp
	src/ATTest/source/TestAltirra_MainCPUStatePortable.cpp
	src/ATTest/source/TestAltirra_MainCPUDiagnosticsPortable.cpp
	src/ATTest/source/TestAltirra_CPULiveProfilerPortable.cpp
	src/ATTest/source/TestAltirra_CovoxPortable.cpp
	src/ATTest/source/TestAltirra_CovoxDevicePortable.cpp
	src/ATTest/source/TestAltirra_SlightSIDPortable.cpp
	src/ATTest/source/TestAltirra_SlightSIDDevicePortable.cpp
	src/ATTest/source/TestAltirra_MMUPortable.cpp
	src/ATTest/source/TestAltirra_MMUAxlonPortable.cpp
	src/ATTest/source/TestAltirra_PortManagerPortable.cpp
	src/ATTest/source/TestAltirra_LightPenPortable.cpp
	src/ATTest/source/TestAltirra_InputControllerPortable.cpp
	src/ATTest/source/TestAltirra_InputMotionPortable.cpp
	src/ATTest/source/TestAltirra_InputPeripheralPortable.cpp
	src/ATTest/source/TestAltirra_InputManagerDigitalPortable.cpp
	src/ATTest/source/TestAltirra_InputManagerMapsPortable.cpp
	src/ATTest/source/TestAltirra_InputManagerAnalogPortable.cpp
	src/ATTest/source/TestAltirra_FirmwareSelectionPortable.cpp
	src/ATTest/source/TestAltirra_FirmwareCatalogTypesPortable.cpp
	src/ATTest/source/TestAltirra_FirmwareScanPortable.cpp
	src/ATTest/source/TestAltirra_FirmwareManagerPortable.cpp
	src/ATTest/source/TestAltirra_FirmwareCompatibilityPortable.cpp
	src/ATTest/source/TestAltirra_CassettePortable.cpp
	src/ATTest/source/TestAltirra_CassetteDataPortable.cpp
	src/ATTest/source/TestAltirra_SIOManagerPortable.cpp
	src/ATTest/source/TestAltirra_SIOAccelPortable.cpp
	src/ATTest/source/TestAltirra_DiskInterfacePortable.cpp
	src/ATTest/source/TestAltirra_DiskInterfaceFilesPortable.cpp
	src/ATTest/source/TestAltirra_DiskEmulatorPortable.cpp
	src/ATTest/source/TestAltirra_DiskProtocolPortable.cpp
	src/ATTest/source/TestAltirra_DiskStatePortable.cpp
	src/ATTest/source/TestAltirra_DisasmOpcodesPortable.cpp
	src/ATTest/source/TestAltirra_DisasmReferencesPortable.cpp
	src/ATTest/source/TestAltirra_DisasmContextPortable.cpp
	src/ATTest/source/TestAltirra_CPUVerifierPortable.cpp
	src/ATTest/source/TestAltirra_CPUVerifierMachinePortable.cpp
	src/ATTest/source/TestAltirra_BreakpointPCPortable.cpp
	src/ATTest/source/TestAltirra_BreakpointMemoryPortable.cpp
	src/ATTest/source/TestAltirra_ProfileBuilderPortable.cpp
	src/ATTest/source/TestAltirra_CPUHeatMapPortable.cpp
	src/ATTest/source/TestAltirra_CPUHeatMapTrapsPortable.cpp
	src/ATTest/source/TestAltirra_MemoryManagerPortable.cpp
	src/ATTest/source/TestAltirra_RTime8Portable.cpp
	src/ATTest/source/TestAltirra_RVerterPortable.cpp
	src/ATTest/source/TestAltirra_SCSIDiskPortable.cpp
	src/ATTest/source/TestAltirra_ThePillPortable.cpp
	src/ATTest/source/TestAltirra_DebuggerSettingsPortable.cpp
	src/ATTest/source/TestAltirra_DiskTracePortable.cpp
	src/ATTest/source/TestAltirra_DiskProfilePortable.cpp
	src/ATTest/source/TestAltirra_DiskVirtImageBasePortable.cpp
	src/ATTest/source/TestAltirra_DiskVirtImagePortable.cpp
	src/ATTest/source/TestAltirra_DiskVirtImageSDFSPortable.cpp
	src/ATTest/source/TestAltirra_DirectoryWatcherPortable.cpp
	src/ATTest/source/TestAltirra_ErrorDecodePortable.cpp
	src/ATTest/source/TestAltirra_FirmwareDetectPortable.cpp
	src/ATTest/source/TestAltirra_InputDefsPortable.cpp
	src/ATTest/source/TestAltirra_InputMapPortable.cpp
	src/ATTest/source/TestAltirra_CPUHookManagerPortable.cpp
	src/ATTest/source/TestAltirra_IRQControllerPortable.cpp
	src/ATTest/source/TestAltirra_HLEUtilsPortable.cpp
	src/ATTest/source/TestAltirra_GTIATablesPortable.cpp
	src/ATTest/source/TestAltirra_GTIARendererPortable.cpp
	src/ATTest/source/TestAltirra_HostDeviceUtilsPortable.cpp
	src/ATTest/source/TestAltirra_IDERawImagePortable.cpp
	src/ATTest/source/TestAltirra_IDEPhysicalDiskPortable.cpp
	src/ATTest/source/TestAltirra_BrowserPortable.cpp
	src/platform/macOS_arm64/ATTest/source/TestAltirra_BrowserMac.mm
	src/ATTest/source/TestAltirra_IDEVHDImagePortable.cpp
	src/ATTest/source/TestAltirra_KernelDBPortable.cpp
	src/ATTest/source/TestAltirra_OSTracingPortable.cpp
	src/ATTest/source/TestAltirra_OSHelperPortable.cpp
	src/ATTest/source/TestAltirra_PNGPortable.cpp
	src/ATTest/source/TestAltirra_PNGEncoderPortable.cpp
	src/ATTest/source/TestAltirra_PBIPortable.cpp
	src/ATTest/source/TestAltirra_PCLinkErrorPortable.cpp
	src/ATTest/source/TestAltirra_PaletteGeneratorPortable.cpp
	src/ATTest/source/TestAltirra_PaletteSolverPortable.cpp
	src/ATTest/source/TestAltirra_SaveStateTypesPortable.cpp
	src/ATTest/source/TestAltirra_SaveStateReaderPortable.cpp
	src/ATTest/source/TestAltirra_SaveStateIOPortable.cpp
	src/ATTest/source/TestAltirra_Printer1020FontPortable.cpp
	src/ATTest/source/TestAltirra_Printer1020Portable.cpp
	src/ATTest/source/TestAltirra_PrinterBasePortable.cpp
	src/ATTest/source/TestAltirra_PrinterFontsPortable.cpp
	src/ATTest/source/TestAltirra_PrinterOutputPortable.cpp
	src/ATTest/source/TestAltirra_PrintersPortable.cpp
	src/ATTest/source/TestAltirra_PrinterTTFEncoderPortable.cpp
	src/ATTest/source/TestAltirra_PokeyTracePortable.cpp
	src/ATTest/source/TestAltirra_SAPConverterPortable.cpp
	src/ATTest/source/TestAltirra_PokeySaveCompatPortable.cpp
	src/ATTest/source/TestAltirra_TracePortable.cpp
	src/ATTest/source/TestAltirra_TraceCPUPortable.cpp
	src/ATTest/source/TestAltirra_TraceVideoPortable.cpp
	src/ATTest/source/TestAltirra_TraceFileEncodingPortable.cpp
	src/ATTest/source/TestAltirra_TraceFileFormatPortable.cpp
	src/ATTest/source/TestAltirra_TraceTapePortable.cpp
	src/ATTest/source/TestAltirra_TraceImportAtari800Portable.cpp
	src/ATTest/source/TestAltirra_CompatEDBPortable.cpp
	src/ATTest/source/TestAltirra_UpdateFeedPortable.cpp
	src/ATTest/source/TestAltirra_UIAccessorsPortable.cpp
	src/ATTest/source/TestAltirra_UIFileFiltersPortable.cpp
	src/ATTest/source/TestAltirra_SimEventManagerPortable.cpp
	src/ATTest/source/TestAltirra_StartupLoggerPortable.cpp
	src/ATTest/source/TestAltirra_TextDOMPortable.cpp
	src/ATTest/source/TestAltirra_VideoStillImagePortable.cpp
	src/ATTest/source/TestAltirra_VideoManagerPortable.cpp
	src/ATTest/source/TestAltirra_VersionInfoPortable.cpp
	src/ATTest/source/TestAltirra_VBXEStatePortable.cpp
	src/ATTest/source/TestAltirra_VBXEPortable.cpp
	src/ATTest/source/TestAltirra_VBXEDevicePortable.cpp
	src/ATTest/source/TestAltirra_GTIACorePortable.cpp
	src/ATTest/source/TestAltirra_GTIAPlayfieldPortable.cpp
	src/platform/macOS_arm64/ATTest/source/TestAltirra_GTIAFrameMac.mm
	src/ATTest/source/TestAltirra_ANTICCorePortable.cpp
	src/ATTest/source/TestAltirra_ANTICKernelsPortable.cpp
	src/platform/macOS_arm64/ATTest/source/TestAltirra_ANTICFrameMac.mm
	src/ATTest/source/TestAltirra_PIAPortable.cpp
	src/ATTest/source/TestAltirra_PIACountedInputsPortable.cpp
	src/ATTest/source/TestAudio_PokeyHardwarePortable.cpp
	src/ATTest/source/TestAudio_FiltersPortable.cpp
	src/ATTest/source/TestAudio_EdgePlayerPortable.cpp
	src/ATTest/source/TestAudio_NativeOutputPortable.cpp
	src/ATTest/source/TestAudio_NativeBackendPortable.cpp
	src/ATTest/source/TestAudio_OutputPortable.cpp
	src/ATTest/source/TestAudio_RingBufferPortable.cpp
	src/ATTest/source/TestCore_ChecksumPortable.cpp
	src/ATTest/source/TestCore_FFTPortable.cpp
	src/ATTest/source/TestCore_TimerServicePortable.cpp
	src/ATTest/source/TestIO_CartridgeImagePortable.cpp
	src/ATTest/source/TestIO_CassetteAudioFiltersPortable.cpp
	src/ATTest/source/TestIO_CassetteDecoderPortable.cpp
	src/ATTest/source/TestIO_FLACAccelPortable.cpp
	src/ATTest/source/TestIO_VorbisPortable.cpp
	src/ATTest/source/TestKasumi_Resolve4xPortable.cpp
	src/ATTest/source/TestKasumi_ResampleStagesPortable.cpp
	src/ATTest/source/TestKasumi_YCbCr709Portable.cpp
	src/ATTest/source/TestKasumi_YUVReferencePortable.cpp
	src/ATTest/source/TestNet_NativeAddressPortable.cpp
	src/ATTest/source/TestNet_LookupWorkerPortable.cpp
	src/ATTest/source/TestNet_NativeSocketsPortable.cpp
	src/ATTest/source/TestNet_SocketWorkerPortable.cpp
	src/ATTest/source/TestNet_VxlanTunnelPortable.cpp
	src/ATTest/source/TestTessa_ConfigPortable.cpp
	src/ATTest/source/TestTessa_ContextPortable.cpp
	src/ATTest/source/TestTessa_FormatPortable.cpp
	src/ATTest/source/TestTessa_ProgramPortable.cpp
	src/ATTest/source/TestVDDisplay_BicubicPortable.cpp
	src/ATTest/source/TestVDDisplay_BloomPortable.cpp
	src/ATTest/source/TestVDDisplay_CustomEffectPortable.cpp
	src/ATTest/source/TestVDDisplay_DisplayTypesPortable.cpp
	src/ATTest/source/TestVDDisplay_FontBitmapPortable.cpp
	src/ATTest/source/TestVDDisplay_FrameQueuePortable.cpp
	src/ATTest/source/TestVDDisplay_PresentationBufferPortable.cpp
	src/ATTest/source/TestVDDisplay_LoggingPortable.cpp
	src/ATTest/source/TestVDDisplay_RenderCachePortable.cpp
	src/ATTest/source/TestVDDisplay_RendererPortable.cpp
	src/ATTest/source/TestVDDisplay_RendererSoftPortable.cpp
	src/ATTest/source/TestVDDisplay_ScreenFXPortable.cpp
	src/ATTest/source/TestVDDisplay_SoftwareCompositionPortable.cpp
	src/ATTest/source/TestVDDisplay_TextRendererPortable.cpp
	src/platform/macOS_arm64/ATTest/source/TestVDDisplay_ViewMac.cpp
	src/platform/macOS_arm64/ATTest/source/TestVDDisplay_AdapterMac.cpp
	src/platform/macOS_arm64/ATTest/source/TestVDDisplay_CompositionMac.cpp
	src/platform/macOS_arm64/ATTest/source/TestVDDisplay_FilteringMac.cpp
	src/platform/macOS_arm64/ATTest/source/TestVDDisplay_NativeViewMac.mm
	src/platform/macOS_arm64/ATTest/source/TestATNativeUI_MagnifyMac.mm
	src/platform/macOS_arm64/ATTest/source/TestDita_AccelMac.mm
	src/platform/macOS_arm64/ATTest/source/TestATNativeUI_AccelEditMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_KeyboardShortcutsEditorMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_UIProgressMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_ProgressApplicationMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_GTIADisplayMac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_Video1090Mac.mm
	src/platform/macOS_arm64/ATTest/source/TestAltirra_VideoBit3Mac.mm
	src/ATTest/source/TestNativeUI_WindowProxyPortable.cpp
	src/platform/macOS_arm64/ATTest/source/nativewindowfixture.mm
	src/platform/macOS_arm64/ATTest/source/TestNativeUI_WindowProxyMac.mm
	src/platform/macOS_arm64/ATNativeUI/source/nativewindowproxy.mm
	src/ATTest/source/TestNativeUI_WindowLifecyclePortable.cpp
	src/platform/macOS_arm64/ATTest/source/nativewindowlifecyclefixture.mm
	src/platform/macOS_arm64/ATTest/source/TestNativeUI_WindowEventsMac.mm
	src/platform/macOS_arm64/ATNativeUI/source/uinativewindow.mm
	src/ATTest/source/TestSystem_Binary.cpp
	src/ATTest/source/TestSystem_BitMath.cpp
	src/ATTest/source/TestSystem_Cache.cpp
	src/ATTest/source/TestSystem_CommandLine.cpp
	src/ATTest/source/TestSystem_Constexpr.cpp
	src/ATTest/source/TestSystem_CPUAccel.cpp
	src/ATTest/source/TestSystem_Date.cpp
	src/ATTest/source/TestSystem_Debug.cpp
	src/ATTest/source/TestSystem_Error.cpp
	src/ATTest/source/TestSystem_Event.cpp
	src/ATTest/source/TestSystem_File.cpp
	src/ATTest/source/TestSystem_FileAsync.cpp
	src/ATTest/source/TestSystem_FileStream.cpp
	src/ATTest/source/TestSystem_FileWatcher.cpp
	src/ATTest/source/TestSystem_FileSysPortable.cpp
	src/ATTest/source/TestSystem_Fraction.cpp
	src/ATTest/source/TestSystem_Hash.cpp
	src/ATTest/source/TestSystem_HalfFloat.cpp
	src/ATTest/source/TestSystem_Int128Portable.cpp
	src/ATTest/source/TestSystem_LinearAlloc.cpp
	src/ATTest/source/TestSystem_MathPortable.cpp
	src/ATTest/source/TestSystem_Memory.cpp
	src/ATTest/source/TestSystem_Process.cpp
	src/ATTest/source/TestSystem_Registry.cpp
	src/ATTest/source/TestSystem_RegistryMemory.cpp
	src/ATTest/source/TestSystem_RefCount.cpp
	src/ATTest/source/TestSystem_StrUtil.cpp
	src/ATTest/source/TestSystem_Text.cpp
	src/ATTest/source/TestSystem_Thread.cpp
	src/ATTest/source/TestSystem_Thunk.cpp
	src/ATTest/source/TestSystem_Time.cpp
	src/ATTest/source/TestSystem_TLS.cpp
	src/ATTest/source/TestSystem_VDAlloc.cpp
	src/ATTest/source/TestSystem_VDFunction.cpp
	src/ATTest/source/TestSystem_VDString.cpp
	src/ATTest/source/TestSystem_VDSTL.cpp
	src/ATTest/source/TestSystem_VDSTLHash.cpp
	src/ATTest/source/TestSystem_VDSTLHashTable.cpp
	src/ATTest/source/TestSystem_Vectors.cpp
	src/ATTest/source/TestSystem_ZipPortable.cpp
	src/ATCore/source/checksum.cpp
	src/ATCore/source/checksum_arm64.cpp
	src/ATCore/source/asyncdispatcherimpl.cpp
	src/ATCore/source/atascii.cpp
	src/ATCore/source/configvar.cpp
	src/ATCore/source/consoleoutput.cpp
	src/ATCore/source/deviceimpl.cpp
	src/ATCore/source/devicestorageimpl.cpp
	src/ATCore/source/bussignal.cpp
	src/ATCore/source/deviceparentimpl.cpp
	src/ATCore/source/devicesioimpl.cpp
	src/ATCore/source/enumparse.cpp
	src/ATCore/source/fft.cpp
	src/ATCore/source/fft_neon.cpp
	src/ATCore/source/fft_scalar.cpp
	src/ATCore/source/notifylist.cpp
	src/ATCore/source/propertyset.cpp
	src/ATCore/source/progress.cpp
	src/Tessa/source/Config.cpp
	src/Tessa/source/Context.cpp
	src/Tessa/source/Format.cpp
	src/Tessa/source/Program.cpp
	src/VDDisplay/source/bicubic.cpp
	src/VDDisplay/source/bloom.cpp
	src/VDDisplay/source/customeffectbase.cpp
	src/VDDisplay/source/customeffectpassbase.cpp
	src/VDDisplay/source/customeffectutils.cpp
	src/VDDisplay/source/displayframe.cpp
	src/VDDisplay/source/displaytypes.cpp
	src/VDDisplay/source/fontbitmap.cpp
	src/VDDisplay/source/framequeue.cpp
	src/VDDisplay/source/logging.cpp
	src/VDDisplay/source/presentationbuffer.cpp
	src/VDDisplay/source/rendercache.cpp
	src/VDDisplay/source/renderer.cpp
	src/VDDisplay/source/renderersoft.cpp
	src/VDDisplay/source/screenfx.cpp
	src/VDDisplay/source/softwarecomposition.cpp
	src/VDDisplay/source/textrenderer.cpp
	src/platform/macOS_arm64/VDDisplay/source/fontcoretext.mm
	src/platform/macOS_arm64/VDDisplay/source/displayview_macos.mm
	src/platform/macOS_arm64/VDDisplay/source/display_macos.mm
	src/Altirra/source/artifacting_filters.cpp
	src/Altirra/source/artifactingparams.cpp
	src/Altirra/source/artifacting.cpp
	src/Altirra/source/consoletext.cpp
	src/Altirra/source/vbxe.cpp
	src/Altirra/source/gtia.cpp
	src/ATCore/source/profile.cpp
	src/platform/macOS_arm64/Altirra/source/gtiaplayfield.cpp
	src/Altirra/source/antic.cpp
	src/platform/macOS_arm64/Altirra/source/antickernels.cpp
	src/Altirra/source/pia.cpp
	src/Altirra/source/profilebuilder.cpp
	src/Altirra/source/cpuheatmap.cpp
	src/Altirra/source/covox.cpp
	src/Altirra/source/slightsid.cpp
	src/Altirra/source/mmu.cpp
	src/Altirra/source/lightpen.cpp
	src/Altirra/source/portmanager.cpp
	src/Altirra/source/inputcontroller.cpp
	src/Altirra/source/inputmanager.cpp
	src/Altirra/source/firmwaremanager.cpp
	src/Altirra/source/firmwarecompatibility.cpp
	src/Altirra/source/firmwareselection.cpp
	src/Altirra/source/firmwarecatalogtypes.cpp
	src/Altirra/source/firmwarescan.cpp
	src/Altirra/source/cassette.cpp
	src/Altirra/source/siomanager.cpp
	src/Altirra/source/diskinterface.cpp
	src/Altirra/source/disk.cpp
	src/ATCore/source/deferredevent.cpp
	src/ATCore/source/randomization.cpp
	src/ATCore/source/memoryutils.cpp
	src/ATIO/source/cassetteimage.cpp
	src/ATIO/source/cassetteblock.cpp
	src/ATIO/source/tapepiecetable.cpp
	src/ATIO/source/audioreaderwav.cpp
	src/ATIO/source/audioreaderflac.cpp
	src/ATIO/source/image.cpp
	src/ATIO/source/audioutils.cpp
	src/ATIO/source/blobimage.cpp
	src/ATCore/source/md5.cpp
	src/platform/macOS_arm64/Altirra/source/inputkeyname.cpp
	src/Altirra/source/cpuheatmapadapter.cpp
	src/Altirra/source/cpu.cpp
	src/Altirra/source/debugtarget.cpp
	src/Altirra/source/autosavemanager.cpp
	src/Altirra/source/settingsprofiles.cpp
	src/Altirra/source/settingsmachine.cpp
	src/Altirra/source/settingsinputmaps.cpp
	src/Altirra/source/settingsdevices.cpp
	src/Altirra/source/settingsmedia.cpp
	src/Altirra/source/settingsacceleration.cpp
	src/Altirra/source/settingsdebugging.cpp
	src/Altirra/source/settingssound.cpp
	src/Altirra/source/enhancedtextframe.cpp
	src/Altirra/source/settingsinput.cpp
	src/Altirra/source/settingsview.cpp
	src/Altirra/source/settingssession.cpp
	src/Altirra/source/speedtiming.cpp
	src/Altirra/source/menudefinition.cpp
	src/Altirra/source/bootstorage.cpp
	src/Altirra/source/bootsettings.cpp
	src/Altirra/source/displaysettings.cpp
	src/Altirra/source/displaypanzoom.cpp
	src/Altirra/source/lightpencalibration.cpp
	src/Altirra/source/lightpensettings.cpp
	src/Altirra/source/fullscreenstate.cpp
	src/Altirra/source/keyboardlayout.cpp
	src/Altirra/source/keyboardsettings.cpp
	src/Altirra/source/keyboardcustomize.cpp
	src/Altirra/source/keyboardaccelerators.cpp
	src/Altirra/source/uicommandcatalog.cpp
	src/Altirra/source/uiprogressmodel.cpp
	src/Dita/source/accel.cpp
	src/Dita/source/accelformat.cpp
	src/ATNativeUI/source/acceleditmodel.cpp
	src/ATNativeUI/source/progress.cpp
	src/ATNativeUI/source/postedcalls.cpp
	src/platform/macOS_arm64/Dita/source/accel_macos.mm
	src/platform/macOS_arm64/ATNativeUI/source/acceleditdialog_macos.mm
	src/Altirra/source/uicaptionupdater.cpp
	src/Altirra/source/settingscolor.cpp
	src/Altirra/source/settingsprofilechoices.cpp
	src/Altirra/source/uistatus.cpp
	src/Altirra/source/uiaudio.cpp
	src/Altirra/source/keyboardmap.cpp
	src/Altirra/source/uipresentation.cpp
	src/platform/macOS_arm64/Altirra/source/uirender_macos.mm
	src/platform/macOS_arm64/Altirra/source/application_macos.mm
	src/platform/macOS_arm64/Altirra/source/captionsettings_macos.mm
	src/platform/macOS_arm64/Altirra/source/bootsettings_macos.mm
	src/platform/macOS_arm64/Altirra/source/lightpensettings_macos.mm
	src/platform/macOS_arm64/Altirra/source/fullscreen_macos.mm
	src/platform/macOS_arm64/Altirra/source/keyboardinput_macos.mm
	src/platform/macOS_arm64/Altirra/source/keyboardcustomize_macos.mm
	src/platform/macOS_arm64/Altirra/source/keyboardshortcuts_macos.mm
	src/platform/macOS_arm64/Altirra/source/keyboardshortcutseditor_macos.mm
	src/platform/macOS_arm64/Altirra/source/uiprogress_macos.mm
	src/platform/macOS_arm64/Altirra/source/enhancedtext_macos.mm
	src/platform/macOS_arm64/Altirra/source/firmwaremenus_macos.mm
	src/platform/macOS_arm64/Altirra/source/applicationmenu_macos.mm
	src/platform/macOS_arm64/Altirra/source/systemsettings_macos.mm
	src/platform/macOS_arm64/Altirra/source/firmwarecatalog_macos.mm
	src/platform/macOS_arm64/Altirra/source/debugger_macos.mm
	src/Altirra/source/simulator.cpp
	src/Altirra/source/quickstate.cpp
	src/Altirra/source/mouseinput.cpp
	src/Altirra/source/joysticktransform.cpp
	src/Altirra/source/joystickmanager.cpp
	src/platform/macOS_arm64/Altirra/source/joystick_macos.mm
	src/platform/macOS_arm64/Altirra/source/joysticksetup_macos.mm
	src/Altirra/source/diskinterfaceadapter.cpp
	src/ATIO/source/programimage.cpp
	src/Altirra/source/siomanageradapter.cpp
	src/Altirra/source/verifieradapter.cpp
	src/Altirra/source/hleciobindings.cpp
	src/Altirra/source/hleprogramloaderbindings.cpp
	src/Altirra/source/autosavemanageradapter.cpp
	src/platform/macOS_arm64/Altirra/source/uiaudio_macos.mm
	src/platform/macOS_arm64/Altirra/source/uistatus_macos.mm
	src/Altirra/source/settingsnvram.cpp
	src/Altirra/source/debuggerlog.cpp
	src/Altirra/source/debuggerexp.cpp
	src/Altirra/source/debugger.cpp
	src/Altirra/source/sdrive.cpp
	src/Altirra/source/sio2sd.cpp
	src/Altirra/source/warpos.cpp
	src/Altirra/source/veronica.cpp
	src/Altirra/source/bkptmanageradapter.cpp
	src/ATDebugger/source/target.cpp
	src/ATDebugger/source/debugdevice.cpp
	src/ATDebugger/source/defsymbols.cpp
	src/ATDebugger/source/symbols.cpp
	src/ATDebugger/source/symbolio.cpp
	src/Altirra/source/assembler.cpp
	src/Altirra/source/cs8900a.cpp
	src/Altirra/source/dragoncart.cpp
	src/Altirra/source/ethernetclock.cpp
	src/ATNetwork/source/dhcpd.cpp
	src/ATNetwork/source/gatewayserver.cpp
	src/ATNetwork/source/ipstack.cpp
	src/ATNetwork/source/tcpstack.cpp
	src/ATNetwork/source/udp.cpp
	src/ATNetwork/source/udpstack.cpp
	src/ATNetwork/source/ethernetbus.cpp
	src/ATNetwork/source/ethernetframe.cpp
	src/ATNetwork/source/tcp.cpp
	src/Altirra/source/cpu6502.cpp
	src/Altirra/source/cpu6502ill.cpp
	src/Altirra/source/cpu65c02.cpp
	src/Altirra/source/cpu65c816.cpp
	src/Altirra/source/profiler.cpp
	src/platform/macOS_arm64/Altirra/source/cpudiagnostics.cpp
	src/Altirra/source/verifier.cpp
	src/Altirra/source/disasm.cpp
	src/ATCore/source/address.cpp
	src/Altirra/source/bkptmanager.cpp
	src/ATDebugger/source/breakpointsimpl.cpp
	src/ATCPU/source/co6502.cpp
	src/ATCPU/source/co6502machine.cpp
	src/ATCPU/source/co65802.cpp
	src/ATCPU/source/decode6502.cpp
	src/ATCPU/source/decode65816.cpp
	src/ATCPU/source/memorymap.cpp
	src/platform/macOS_arm64/Altirra/source/piacountedinputs.cpp
	src/platform/macOS_arm64/Altirra/source/console_macos.mm
	src/Altirra/source/audiorawsource.cpp
	src/Altirra/source/audiostocksamples.cpp
	src/Altirra/source/artifacting_neon.cpp
	src/Altirra/source/artifacting_ntsc_neon.cpp
	src/Altirra/source/artifacting_pal_neon.cpp
	src/Altirra/source/blockdevdiskadapter.cpp
	src/Altirra/source/cartridgeport.cpp
	src/Altirra/source/cartridge.cpp
	src/Altirra/source/devicemanager.cpp
	src/Altirra/source/cputracer.cpp
	src/Altirra/source/decmath.cpp
	src/ATCore/source/decmath.cpp
	src/Altirra/source/hlefpaccelerator.cpp
	src/Altirra/source/hleciohook.cpp
	src/Altirra/source/virtualscreen.cpp
	src/Altirra/source/hlebasicloader.cpp
	src/Altirra/source/hleprogramloader.cpp
	src/Altirra/source/hlefastboothook.cpp
	src/Altirra/source/options.cpp
	src/Altirra/source/cartridgeoptions.cpp
	src/ATEmulation/source/flash.cpp
	src/ATEmulation/source/diskutils.cpp
	src/ATCore/source/crc.cpp
	src/ATEmulation/source/eeprom.cpp
	src/Altirra/source/cheatengine.cpp
	src/Altirra/source/cpuhookmanager.cpp
	src/Altirra/source/common_png.cpp
	src/Altirra/source/artifacting_pal_scalar.cpp
	src/Altirra/source/encode_png.cpp
	src/Altirra/source/constants.cpp
	src/Altirra/source/compatdb.cpp
	src/Altirra/source/compatedb.cpp
	src/Altirra/source/diskvirtimagebase.cpp
	src/Altirra/source/diskvirtimage.cpp
	src/Altirra/source/diskvirtimagesdfs.cpp
	src/ATCore/source/logging.cpp
	src/ATCore/source/vfs.cpp
	src/ATIO/source/diskimage.cpp
	src/ATIO/source/diskfsdos2.cpp
	src/ATIO/source/diskfs.cpp
	src/ATIO/source/diskfsarc.cpp
	src/ATIO/source/diskfscpm.cpp
	src/ATIO/source/diskfsdos3.cpp
	src/ATIO/source/diskfssdx2.cpp
	src/ATIO/source/diskfssdx2util.cpp
	src/ATIO/source/savestate.cpp
	src/platform/macOS_arm64/Altirra/source/directorywatcher.cpp
	src/platform/macOS_arm64/Altirra/source/ostracing.cpp
	src/platform/macOS_arm64/Altirra/source/oshelper.mm
	src/platform/macOS_arm64/Altirra/source/pclink_posix.cpp
	src/Altirra/source/pclink.cpp
	src/Altirra/source/1025full.cpp
	src/Altirra/source/1029full.cpp
	src/Altirra/source/820full.cpp
	src/Altirra/source/1090.cpp
	src/Altirra/source/bit3.cpp
	src/Altirra/source/850full.cpp
	src/Altirra/source/blackboxfloppy.cpp
	src/Altirra/source/blackbox.cpp
	src/Altirra/source/mio.cpp
	src/Altirra/source/ide.cpp
	src/Altirra/source/xelcf.cpp
	src/Altirra/source/myide.cpp
	src/Altirra/source/side.cpp
	src/Altirra/source/side3.cpp
	src/Altirra/source/midioutput.cpp
	src/Altirra/source/midimate.cpp
	src/platform/macOS_arm64/Altirra/source/midioutput_macos.mm
	src/Altirra/source/kmkjzide.cpp
	src/Altirra/source/pbidisk.cpp
	src/Altirra/source/rapidus.cpp
	src/Altirra/source/ultimate1mb.cpp
	src/Altirra/source/audiomonitor.cpp
	src/Altirra/source/vgmplayer.cpp
	src/Altirra/source/modemtcp.cpp
	src/Altirra/source/modem.cpp
	src/Altirra/source/1400xl.cpp
	src/Altirra/source/1450xld.cpp
	src/Altirra/source/1030full.cpp
	src/Altirra/source/1030.cpp
	src/Altirra/source/pocketmodem.cpp
	src/Altirra/source/mpp1000e.cpp
	src/Altirra/source/sx212.cpp
	src/Altirra/source/rs232.cpp
	src/Altirra/source/soundboard.cpp
	src/platform/macOS_arm64/Altirra/source/modemtcp_macos.cpp
	src/ATEmulation/source/crtc.cpp
	src/ATEmulation/source/rtcds1305.cpp
	src/ATEmulation/source/rtcmcp7951x.cpp
	src/ATEmulation/source/rtcv3021.cpp
	src/ATEmulation/source/phone.cpp
	src/ATDevices/source/modemsound.cpp
	src/ATDevices/source/blockdevwritefilter.cpp
	src/ATDevices/source/sioclock.cpp
	src/ATDevices/source/dongle.cpp
	src/ATDevices/source/loopback.cpp
	src/ATDevices/source/serialsplitter.cpp
	src/ATDevices/source/paralleltoserial.cpp
	src/ATDevices/source/parfilewriter.cpp
	src/ATDevices/source/testdevicesiopoll.cpp
	src/ATDevices/source/testdevicesiohs.cpp
	src/ATDevices/source/corvus.cpp
	src/ATDevices/source/exeloader.cpp
	src/ATDevices/source/netserial.cpp
	src/ATDevices/source/videogenerator.cpp
	src/ATDevices/source/computereyes.cpp
	src/ATDevices/source/supersalt.cpp
	src/ATDevices/source/diskdrive.cpp
	src/Altirra/source/blockdevvirtfat32.cpp
	src/Altirra/source/multiplexer.cpp
	src/Altirra/source/xep80.cpp
	src/ATCPU/source/co8051.cpp
	src/Altirra/source/diskdrive815.cpp
	src/Altirra/source/diskdriveatr8000.cpp
	src/ATEmulation/source/ctc.cpp
	src/Altirra/source/diskdrivepercom.cpp
	src/Altirra/source/diskdriveamdc.cpp
	src/ATCPU/source/co6809.cpp
	src/ATCPU/source/decode6809.cpp
	src/ATEmulation/source/acia6850.cpp
	src/ATEmulation/source/acia.cpp
	src/Altirra/source/diskdriveindusgt.cpp
	src/ATCPU/source/coz80.cpp
	src/ATCPU/source/decodez80.cpp
	src/Altirra/source/diskdrivespeedyxf.cpp
	src/Altirra/source/diskdrivefull.cpp
	src/ATEmulation/source/riot.cpp
	src/ATEmulation/source/via.cpp
	src/Altirra/source/diskdrivexf551.cpp
	src/ATCPU/source/co8048.cpp
	src/Altirra/source/fdc.cpp
	src/Altirra/source/diskdrivefullbase.cpp
	src/platform/macOS_arm64/Altirra/source/startuplogger.cpp
	src/platform/macOS_arm64/Altirra/source/updatefeed_macos.cpp
	src/Altirra/source/errordecode.cpp
	src/Altirra/source/debuggersettings.cpp
	src/Altirra/source/disktrace.cpp
	src/Altirra/source/diskprofile.cpp
	src/Altirra/source/firmwaredetect.cpp
	src/Altirra/source/hleutils.cpp
	src/Altirra/source/gtiatables.cpp
	src/Altirra/source/gtiarenderer.cpp
	src/Altirra/source/inputdefs.cpp
	src/Altirra/source/inputmap.cpp
	src/Altirra/source/irqcontroller.cpp
	src/Altirra/source/memorymanager.cpp
	src/Altirra/source/oshelpercommon.cpp
	src/Altirra/source/palettegenerator.cpp
	src/Altirra/source/paletteconfig.cpp
	src/Altirra/source/palettesolver.cpp
	src/Altirra/source/rtime8.cpp
	src/Altirra/source/rverter.cpp
	src/Altirra/source/scsidisk.cpp
	src/Altirra/source/thepill.cpp
	src/Altirra/source/iderawimage.cpp
	src/Altirra/source/idediskdevices.cpp
	src/Altirra/source/idephysdisk.cpp
	src/Altirra/source/browser.cpp
	src/Altirra/source/customdevicenetwork.cpp
	src/Altirra/source/customdevice.cpp
	src/Altirra/source/customdevicevmtypes.cpp
	src/Altirra/source/pipeserial.cpp
	src/Altirra/source/devicecatalog.cpp
	src/ATDevices/source/devices.cpp
	src/Altirra/source/deviceconfiguration.cpp
	src/Altirra/source/uiconfdevblackboxfloppy.cpp
	src/Altirra/source/uiconfblackbox.cpp
	src/Altirra/source/uiconfdev1020.cpp
	src/Altirra/source/uiconfdevmultiplexer.cpp
	src/Altirra/source/uiconfdevprinter.cpp
	src/Altirra/source/uiconfdevpipeserial.cpp
	src/Altirra/source/uiconfdevvideostillimage.cpp
	src/Altirra/source/uiconfdevnetserial.cpp
	src/Altirra/source/uiconfdevcomputereyes.cpp
	src/Altirra/source/uiconfdevparfilewriter.cpp
	src/Altirra/source/uiconfdevcorvus.cpp
	src/Altirra/source/uiconfdevxep80.cpp
	src/Altirra/source/uiconfdev815.cpp
	src/Altirra/source/uiconfdevside3.cpp
	src/Altirra/source/uiconfdevvbxe.cpp
	src/Altirra/source/uiconfdevkmkjzide.cpp
	src/Altirra/source/uiconfdevcovox.cpp
	src/Altirra/source/uiconfdevkmkjzide2.cpp
	src/Altirra/source/uiconfdevatr8000.cpp
	src/Altirra/source/uiconfdevpercom.cpp
	src/Altirra/source/uiconfdevamdc.cpp
	src/Altirra/source/uiconfdevhdvirtfat32.cpp
	src/Altirra/source/uiconfdevhappy810.cpp
	src/Altirra/source/uiconfdevdongle.cpp
	src/Altirra/source/uiconfveronica.cpp
	src/Altirra/source/uiconfmodem.cpp
	src/Altirra/source/uiconfdev1030.cpp
	src/Altirra/source/uiconfdev1400xl.cpp
	src/Altirra/source/uiconfdevpocketmodem.cpp
	src/Altirra/source/uiconfdevsx212.cpp
	src/Altirra/source/uiconfmyide2.cpp
	src/Altirra/source/uiconfdiskdrivefull.cpp
	src/Altirra/source/uiconfvalidation.cpp
	src/Altirra/source/uiconf850.cpp
	src/Altirra/source/uiconfsoundboard.cpp
	src/platform/macOS_arm64/Altirra/source/uiconfgeneric_macos.mm
	src/platform/macOS_arm64/Altirra/source/devices_macos.mm
	src/platform/macOS_arm64/Altirra/source/pipeserial_macos.cpp
	src/Altirra/source/decode_png.cpp
	src/ATVM/source/compiler.cpp
	src/ATVM/source/vm.cpp
	src/ATIO/source/audioreader.cpp
	src/platform/macOS_arm64/Altirra/source/commands_macos.mm
	src/platform/macOS_arm64/Altirra/source/browser_macos.mm
	src/platform/macOS_arm64/Altirra/source/idephysdisk_macos.cpp
	src/Altirra/source/idevhdimage.cpp
	src/Altirra/source/hostdeviceutils.cpp
	src/Altirra/source/hostdevice.cpp
	src/Altirra/source/printer1020font.cpp
	src/Altirra/source/printer1020.cpp
	src/Altirra/source/printerbase.cpp
	src/Altirra/source/printerfont.cpp
	src/Altirra/source/printeroutput.cpp
	src/Altirra/source/printer.cpp
	src/Altirra/source/printerttfencoder.cpp
	src/Altirra/source/pokeytrace.cpp
	src/Altirra/source/pokeysavecompat.cpp
	src/Altirra/source/pbi.cpp
	src/Altirra/source/savestatetypes.cpp
	src/Altirra/source/savestate.cpp
	src/Altirra/source/savestateio.cpp
	src/Altirra/source/sapconverter.cpp
	src/Altirra/source/textdom.cpp
	src/Altirra/source/trace.cpp
	src/Altirra/source/traceimporta800.cpp
	src/Altirra/source/tracecpu.cpp
	src/Altirra/source/tracevideo.cpp
	src/Altirra/source/tracefileencoding.cpp
	src/Altirra/source/tracefileformat.cpp
	src/Altirra/source/tracetape.cpp
	src/Altirra/source/videostillimage.cpp
	src/Altirra/source/updatefeed.cpp
	src/Altirra/source/uiaccessors.cpp
	src/Altirra/source/uifilefilters.cpp
	src/Altirra/source/simeventmanager.cpp
	src/Altirra/source/videomanager.cpp
	src/Altirra/source/vbxestate.cpp
	src/ATCore/source/serialization.cpp
	src/ATCore/source/savestate.cpp
	src/ATCore/source/scheduler.cpp
	src/ATEmulation/source/scsi.cpp
	src/ATCore/source/sioutils.cpp
	src/ATCore/source/snapshotimpl.cpp
	src/ATAudio/source/pokey.cpp
	src/ATAudio/source/audioedgeplayer.cpp
	src/ATAudio/source/audioringbuffer.cpp
	src/ATAudio/source/audiooutput.cpp
	src/ATAudio/source/audioconvolutionplayer.cpp
	src/ATAudio/source/audiosamplebuffer.cpp
	src/ATAudio/source/audiosampleplayer.cpp
	src/ATAudio/source/audiosamplepool.cpp
	src/ATAudio/source/pokeyrenderer.cpp
	src/ATAudio/source/pokeysavestate.cpp
	src/ATAudio/source/pokeytables.cpp
	src/platform/macOS_arm64/ATAudio/source/audiofilters.cpp
	src/platform/macOS_arm64/ATAudio/source/audiooutputcoreaudio.cpp
	src/ATIO/source/audioreaderflac_arm64.cpp
	src/ATIO/source/audioreadervorbis.cpp
	src/ATIO/source/cartridgeimage.cpp
	src/ATIO/source/cartridgeimage_arm64.cpp
	src/ATIO/source/cartridgetypes.cpp
	src/ATIO/source/cassetteaudiofilters.cpp
	src/ATIO/source/cassettedecoder.cpp
	src/ATIO/source/vorbisbitreader.cpp
	src/ATIO/source/vorbisdecoder.cpp
	src/ATIO/source/vorbismisc.cpp
	src/vdjson/source/jsonnametable.cpp
	src/vdjson/source/jsonoutput.cpp
	src/vdjson/source/jsonreader.cpp
	src/vdjson/source/jsonvalue.cpp
	src/vdjson/source/jsonwriter.cpp
	src/Kasumi/source/blt.cpp
	src/Kasumi/source/blt_reference.cpp
	src/Kasumi/source/blt_reference_pal.cpp
	src/Kasumi/source/blt_reference_rgb.cpp
	src/Kasumi/source/blt_reference_yuv.cpp
	src/Kasumi/source/blt_reference_yuv2yuv.cpp
	src/Kasumi/source/blt_reference_yuvrev.cpp
	src/Kasumi/source/blt_setup.cpp
	src/Kasumi/source/blt_spanutils.cpp
	src/Kasumi/source/blt_spanutils_arm64.cpp
	src/Kasumi/source/blt_uberblit.cpp
	src/Kasumi/source/pixel.cpp
	src/Kasumi/source/pixmaputils.cpp
	src/Kasumi/source/region.cpp
	src/Kasumi/source/region_neon.cpp
	src/Kasumi/source/resample.cpp
	src/Kasumi/source/resample_kernels.cpp
	src/Kasumi/source/resample_stages.cpp
	src/Kasumi/source/resample_stages_arm64.cpp
	src/Kasumi/source/resample_stages_reference.cpp
	src/Kasumi/source/stretchblt_reference.cpp
	src/Kasumi/source/uberblit_ycbcr_neon.cpp
	src/Kasumi/source/uberblit.cpp
	src/Kasumi/source/uberblit_16f.cpp
	src/Kasumi/source/uberblit_gen.cpp
	src/Kasumi/source/uberblit_resample.cpp
	src/Kasumi/source/uberblit_resample_special.cpp
	src/Kasumi/source/uberblit_swizzle.cpp
	src/Kasumi/source/uberblit_ycbcr_generic.cpp
	src/ATNetwork/source/socket.cpp
	src/ATNetworkSockets/source/vxlantunnel.cpp
	src/platform/macOS_arm64/ATNetworkSockets/source/socketutils_posix.cpp
	src/platform/macOS_arm64/ATNetworkSockets/source/lookupworker.cpp
	src/platform/macOS_arm64/ATNetworkSockets/source/socketworker.cpp
	src/platform/macOS_arm64/ATNetworkSockets/source/nativesockets.cpp
	src/platform/macOS_arm64/ATNetworkSockets/source/worker.cpp
	src/platform/macOS_arm64/ATCore/source/timerserviceimpl_macos.cpp
	src/platform/macOS_arm64/system/source/binary.cpp
	src/platform/macOS_arm64/system/source/bitmath.cpp
	src/platform/macOS_arm64/system/source/cache.cpp
	src/platform/macOS_arm64/system/source/cmdline.cpp
	src/platform/macOS_arm64/system/source/constexpr.cpp
	src/platform/macOS_arm64/system/source/cpuaccel.cpp
	src/platform/macOS_arm64/system/source/date.mm
	src/platform/macOS_arm64/system/source/debug.cpp
	src/platform/macOS_arm64/system/source/Error.cpp
	src/platform/macOS_arm64/system/source/error_macos.mm
	src/platform/macOS_arm64/system/source/event.cpp
	src/platform/macOS_arm64/system/source/file.cpp
	src/platform/macOS_arm64/system/source/fileasync.cpp
	src/platform/macOS_arm64/system/source/filestream.cpp
	src/platform/macOS_arm64/system/source/filewatcher.cpp
	src/platform/macOS_arm64/system/source/filesys.cpp
	src/platform/macOS_arm64/system/source/Fraction.cpp
	src/platform/macOS_arm64/system/source/hash.cpp
	src/platform/macOS_arm64/system/source/halffloat.cpp
	src/platform/macOS_arm64/system/source/int128.cpp
	src/platform/macOS_arm64/system/source/linearalloc.cpp
	src/platform/macOS_arm64/system/source/math.cpp
	src/platform/macOS_arm64/system/source/memory.cpp
	src/platform/macOS_arm64/system/source/process.cpp
	src/platform/macOS_arm64/system/source/registry.cpp
	src/platform/macOS_arm64/system/source/registrymemory.cpp
	src/platform/macOS_arm64/system/source/refcount.cpp
	src/platform/macOS_arm64/system/source/stdaccel.cpp
	src/platform/macOS_arm64/system/source/strutil.cpp
	src/platform/macOS_arm64/system/source/text.mm
	src/platform/macOS_arm64/system/source/thread.cpp
	src/platform/macOS_arm64/system/source/thunk.cpp
	src/platform/macOS_arm64/system/source/time.cpp
	src/platform/macOS_arm64/system/source/tls.cpp
	src/platform/macOS_arm64/system/source/vdalloc.cpp
	src/platform/macOS_arm64/system/source/function.cpp
	src/platform/macOS_arm64/system/source/VDString.cpp
	src/platform/macOS_arm64/system/source/vdstl.cpp
	src/platform/macOS_arm64/system/source/vdstl_hash.cpp
	src/platform/macOS_arm64/system/source/vdstl_hashtable.cpp
	src/platform/macOS_arm64/system/source/vectors.cpp
	src/platform/macOS_arm64/system/source/zip.cpp
)

source_list="$build_root/sources.txt"
if [[ $build_mode == tests ]]; then
	printf '%s\n' "${portable_test_sources[@]}" | LC_ALL=C sort -u > "$source_list"
else
	find src \
		-path src/platform/Windows_x64 -prune -o \
		-type f \( -name '*.cpp' -o -name '*.mm' \) -print |
		LC_ALL=C sort > "$source_list"
fi

source_count=$(wc -l < "$source_list" | tr -d ' ')
printf 'Checking object cache for %s source files with %s parallel jobs.\n' "$source_count" "$jobs"

compile_status="$build_root/compile-status.txt"
tr '\n' '\0' < "$source_list" |
	xargs -0 -P "$jobs" -n 1 "$BASH_SOURCE" --compile-one |
	tee "$compile_status"

compiled_count=$(grep -c '^COMPILED ' "$compile_status" || true)
cached_count=$(grep -c '^CACHED  ' "$compile_status" || true)
printf 'Object cache summary: %s reused, %s compiled.\n' "$cached_count" "$compiled_count"
report_phase 'object cache and compilation'

mkdir -p "$output_root"
portable_test_executable="$output_root/AltirraPortableTests"

portable_test_objects=()

for test_source in "${portable_test_sources[@]}"; do
	portable_test_objects+=("$build_root/$test_source.o")
done

native_link_flags=(-arch arm64 -mmacosx-version-min=15.0
	-framework AppKit -framework Carbon -framework AudioToolbox -framework AudioUnit -framework AVFAudio
	-framework CoreFoundation -framework CoreAudio -framework CoreGraphics
	-framework CoreServices -framework CoreText -framework ImageIO -framework Security -framework UniformTypeIdentifiers)
native_link_flags+=(-framework IOKit -framework GameController)
"$compiler" "${portable_test_objects[@]}" "${native_link_flags[@]}" -o "$portable_test_executable"
report_phase 'link test runner'

if [[ $build_mode == tests ]]; then
	printf 'macOS ARM64 test runner build completed: %s objects in %ss.\n' "$source_count" "$((SECONDS - build_started))"
	exit 0
fi

help_output="$output_root/Help"
bash src/platform/macOS_arm64/build-help.sh "$help_output"

# The application links production objects only. In particular, its renderer,
# firmware loading and keyboard input never depend on test fixtures.
application_bundle="$output_root/Altirra.app"
mkdir -p "$application_bundle/Contents/MacOS"
application_objects=("$build_root/src/platform/macOS_arm64/Altirra/source/main_macos.mm.o")
for source_file in "${portable_test_sources[@]}"; do
	case "$source_file" in src/ATTest/*|src/platform/macOS_arm64/ATTest/*) continue ;; esac
	application_objects+=("$build_root/$source_file.o")
done
"$compiler" "${application_objects[@]}" "${native_link_flags[@]}" -o "$application_bundle/Contents/MacOS/Altirra"
report_phase 'help and application link'

manifest="$build_root/build-manifest.txt"
compiler_objects=("$build_root"/src/ATCompiler/source/*.cpp.o)
"$compiler" -arch arm64 -mmacosx-version-min=15.0 "${compiler_objects[@]}" -o "$output_root/ATCompiler"
python3 src/platform/macOS_arm64/build-firmware.py \
	--mads "${MADS:-mads}" --compiler "$output_root/ATCompiler" \
	--cache-root "$build_root/firmware" --output-root "$output_root/firmware"
python3 src/platform/macOS_arm64/package-app.py --bundle "$application_bundle" \
	--firmware "$output_root/firmware" --help-directory "$help_output"
codesign --force --sign - "$application_bundle"
ditto -c -k --sequesterRsrc --keepParent "$application_bundle" "$output_root/Altirra-macOS-arm64.zip"
report_phase 'firmware and application packaging'

{
	printf 'platform=macOS_arm64\n'
	printf 'compiler=%s\n' "$(printf '%s\n' "$compiler_version" | head -n 1)"
	printf 'translation_units=%s\n' "$source_count"
	printf 'cached_objects=%s\n' "$cached_count"
	printf 'compiled_objects=%s\n' "$compiled_count"
	printf 'build_signature=%s\n' "$MACOS_ARM64_BUILD_SIGNATURE"
	printf 'portable_test_executable=%s\n' "${portable_test_executable#$repository_root/}"
	printf 'application_bundle=%s\n' "${application_bundle#$repository_root/}"
	printf 'help_index=%s\n' "${help_output#$repository_root/}/contents.html"
	printf '\nobjects:\n'
	while IFS= read -r source_file; do
		object_file="$build_root/$source_file.o"
		if [[ ! -s $object_file ]]; then
			printf 'Missing object file: %s\n' "$object_file" >&2
			exit 1
		fi
		printf '%s\n' "${object_file#$repository_root/}"
	done < "$source_list"
} > "$manifest"

printf 'macOS ARM64 build completed: %s objects in %ss.\n' "$source_count" "$((SECONDS - build_started))"
