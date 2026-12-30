// Exercise the shared presentation settings exchange against a real simulator.
#include "simulatorportablefixture.h"
#include <settingsview.h>
#include <at/attest/portabletest.h>
#include <vd2/system/Error.h>
#include <vd2/system/bitmath.h>
#include <vd2/VDDisplay/displaytypes.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

namespace {
using ATSimulatorTest::Machine;

struct ViewState {
	ATSimulator *simulator = nullptr;
	ATDisplayFilterMode filter = kATDisplayFilterMode_Bilinear;
	sint32 sharpness = 3;
	ATDisplayStretchMode stretch = kATDisplayStretchMode_PreserveAspectRatio;
	bool indicators = true;
	bool indicatorMargin = false;
	bool pointerAutoHide = true;
	bool constrainPointer = false;
	bool targetPointer = true;
	bool padBounds = false;
	bool padPointers = true;
	VDStringW customPath { L"/default/effect.metallib" };
	float zoom = 1.0f;
	vdfloat2 pan {0.0f, 0.0f};
	bool menuAutoHide = false;
	bool showFPS = true;
	VDStringA altOutput { "default-output" };
	bool altView = false;
	bool altAutoswitch = true;
	std::vector<std::string> calls;
	bool resizeSawDiskCounter = false;
};

ATSettingsViewHost MakeHost(ViewState& state) {
	ATSettingsViewHost host;
	host.mpGetFilterMode = [&] { return state.filter; };
	host.mpSetFilterMode = [&](ATDisplayFilterMode value) { state.filter = value; };
	host.mpGetFilterSharpness = [&] { return state.sharpness; };
	host.mpSetFilterSharpness = [&](sint32 value) { state.sharpness = value; };
	host.mpGetStretchMode = [&] { return state.stretch; };
	host.mpSetStretchMode = [&](ATDisplayStretchMode value) { state.stretch = value; };
	host.mpGetDisplayIndicators = [&] { return state.indicators; };
	host.mpSetDisplayIndicators = [&](bool value) { state.indicators = value; };
	host.mpGetIndicatorMargin = [&] { return state.indicatorMargin; };
	host.mpSetIndicatorMargin = [&](bool value) { state.indicatorMargin = value; };
	host.mpGetPointerAutoHide = [&] { return state.pointerAutoHide; };
	host.mpSetPointerAutoHide = [&](bool value) { state.pointerAutoHide = value; };
	host.mpGetConstrainPointerFullscreen = [&] { return state.constrainPointer; };
	host.mpSetConstrainPointerFullscreen = [&](bool value) { state.constrainPointer = value; };
	host.mpGetTargetPointerVisible = [&] { return state.targetPointer; };
	host.mpSetTargetPointerVisible = [&](bool value) { state.targetPointer = value; };
	host.mpGetPadBoundsVisible = [&] { return state.padBounds; };
	host.mpSetPadBoundsVisible = [&](bool value) { state.padBounds = value; };
	host.mpGetPadPointersVisible = [&] { return state.padPointers; };
	host.mpSetPadPointersVisible = [&](bool value) { state.padPointers = value; };
	host.mpGetCustomEffectPath = [&] { return state.customPath; };
	host.mpSetCustomEffectPath = [&](const wchar_t *value, bool useDefault) {
		state.customPath = value;
		state.calls.push_back(useDefault ? "path-default" : "path-explicit");
	};
	host.mpGetZoom = [&] { return state.zoom; };
	host.mpSetZoom = [&](float value) { state.zoom = value; };
	host.mpGetPanOffset = [&] { return state.pan; };
	host.mpSetPanOffset = [&](vdfloat2 value) { state.pan = value; state.calls.push_back("pan"); };
	host.mpGetMenuAutoHide = [&] { return state.menuAutoHide; };
	host.mpSetMenuAutoHide = [&](bool value) { state.menuAutoHide = value; };
	host.mpGetShowFPS = [&] { return state.showFPS; };
	host.mpSetShowFPS = [&](bool value) { state.showFPS = value; };
	host.mpGetAltOutputName = [&] { return state.altOutput; };
	host.mpSetAltOutputName = [&](const char *value) { state.altOutput = value; };
	host.mpGetAltViewEnabled = [&] { return state.altView; };
	host.mpSetAltViewEnabled = [&](bool value) { state.altView = value; };
	host.mpGetAltViewAutoswitchingEnabled = [&] { return state.altAutoswitch; };
	host.mpSetAltViewAutoswitchingEnabled = [&](bool value) { state.altAutoswitch = value; };
	host.mpResizeDisplay = [&] {
		state.calls.push_back("resize");
		state.resizeSawDiskCounter = state.resizeSawDiskCounter || (state.simulator && state.simulator->IsDiskSectorCounterEnabled());
	};
	return host;
}

bool Near(float a, float b, float tolerance = 0.0001f) { return std::fabs(a - b) <= tolerance; }
VDStringA ReadString(VDRegistryKey& key, const char *name) { VDStringA value; key.getString(name, value); return value; }
}

bool ATTestAltirraSettingsViewWriteFormat(ATPortableTestContext& context) {
	Machine machine;
	auto& simulator = *machine.sim;
	auto& gtia = simulator.GetGTIA();
	ViewState state;
	state.filter = kATDisplayFilterMode_SharpBilinear;
	state.sharpness = 17;
	state.stretch = kATDisplayStretchMode_IntegralPreserveAspectRatio;
	state.customPath = L"/owned/effect \u00FC.metallib";
	state.zoom = 1.375f;
	state.pan = {2.25f, -3.5f};
	state.altOutput = "component-monitor";
	state.altView = true;
	state.altAutoswitch = false;
	ATSettingsViewHost host = MakeHost(state);
	ATArtifactingParams params = gtia.GetArtifactingParams();
	params.mScanlineIntensity = 0.456f;
	params.mBloomRadius = 0.0274f;
	params.mBloomDirectIntensity = 0.375f;
	params.mBloomIndirectIntensity = 1.25f;
	params.mDistortionViewAngleX = 71.4f;
	params.mDistortionYRatio = 0.435f;
	params.mSDRIntensity = 123.5f;
	params.mHDRIntensity = 500.0f;
	params.mbUseSystemSDR = true;
	params.mbUseSystemSDRAsHDR = true;
	gtia.SetArtifactingParams(params);
	gtia.SetArtifactingMode(ATArtifactMode::PALHi);
	gtia.SetPALPhase(19);
	gtia.SetOverscanMode(ATGTIAEmulator::kOverscanFull);
	gtia.SetVerticalOverscanMode(ATGTIAEmulator::kVerticalOverscan_Extended);
	gtia.SetOverscanPALExtended(true);
	gtia.SetBlendModeEnabled(true);
	gtia.SetLinearBlendEnabled(true);
	gtia.SetBlendMonoPersistenceEnabled(true);
	gtia.SetInterlaceEnabled(true);
	gtia.SetDeinterlaceMode(ATVideoDeinterlaceMode::AdaptiveBob);
	gtia.SetScanlinesEnabled(true);
	gtia.SetMonitorMode(ATMonitorMode::MonoAmber);
	gtia.SetVsyncEnabled(false);
	VDDScreenMaskParams mask = ATGTIAEmulator::GetDefaultScreenMaskParams();
	mask.mType = VDDScreenMaskType::DotTriad;
	mask.mSourcePixelsPerDot = 2.375f;
	mask.mOpenness = 0.625f;
	mask.mbScreenMaskIntensityCompensation = false;
	gtia.SetScreenMaskParams(mask);
	simulator.SetDiskSectorCounterEnabled(true);

	VDRegistryKey key("SettingsViewWrite", false, true);
	ATSettingsExchangeView(simulator, true, key, host);
	AT_PORTABLE_TEST_ASSERT(context, key.getInt("Display: Filter mode", -1) == kATDisplayFilterMode_SharpBilinear);
	AT_PORTABLE_TEST_ASSERT(context, key.getInt("Display: Filter sharpness", -1) == 17
		&& key.getInt("Display: Stretch mode", -1) == kATDisplayStretchMode_IntegralPreserveAspectRatio);
	VDStringW savedEffectPath;
	AT_PORTABLE_TEST_ASSERT(context, key.getString("Display: Custom effect path", savedEffectPath)
		&& savedEffectPath == L"/owned/effect \u00FC.metallib"
		&& key.getInt("Display: Zoom", 0) == VDGetFloatAsInt(1.375f));
	AT_PORTABLE_TEST_ASSERT(context, key.getInt("Display: Pan X Offset", 0) == VDGetFloatAsInt(2.25f)
		&& key.getInt("Display: Pan Y Offset", 0) == VDGetFloatAsInt(-3.5f));
	AT_PORTABLE_TEST_ASSERT(context, ReadString(key, "View: Alt output name") == "component-monitor"
		&& key.getBool("View: 80-column view enabled", false) && !key.getBool("View: 80-column view autoswitching enabled", true));
	AT_PORTABLE_TEST_ASSERT(context, key.getInt("GTIA: Artifacting mode", -1) == int(ATArtifactMode::PALHi)
		&& key.getInt("GTIA: PAL phase", -1) == 19 && key.getInt("GTIA: Monitor mode", -1) == int(ATMonitorMode::MonoAmber));
	AT_PORTABLE_TEST_ASSERT(context, key.getBool("Disk: Sector counter enabled", false)
		&& key.getInt("Scanline intensity", -1) == 46
		&& key.getInt("ScreenFX: Bloom V2.1 radius", -1) == 27
		&& key.getInt("ScreenFX: Bloom V2 direct intensity", -1) == 38
		&& key.getInt("ScreenFX: Bloom V2 indirect intensity", -1) == 125);
	AT_PORTABLE_TEST_ASSERT(context, ReadString(key, "ScreenFX: Screen mask type") == "dot_triad"
		&& ReadString(key, "ScreenFX: Screen mask ccs per dot") == "2.375"
		&& ReadString(key, "ScreenFX: Screen mask openness") == "0.625");
	AT_PORTABLE_TEST_ASSERT(context, state.calls.size() == 1 && state.calls[0] == "pan");
	return true;
}

bool ATTestAltirraSettingsViewReadRoundTripAndOrder(ATPortableTestContext& context) {
	Machine machine;
	auto& simulator = *machine.sim;
	VDRegistryKey key("SettingsViewReadRoundTrip", false, true);
	key.setInt("Display: Filter mode", kATDisplayFilterMode_Bicubic);
	key.setInt("Display: Filter sharpness", 21);
	key.setInt("Display: Stretch mode", kATDisplayStretchMode_SquarePixels);
	key.setBool("Display: Show indicators", false);
	key.setBool("Display: Indicator margin", true);
	key.setBool("Display: Auto-hide pointer", false);
	key.setBool("Display: Constrain pointer in full screen", true);
	key.setBool("Display: Show target pointer", false);
	key.setBool("Display: Show pad bounds", true);
	key.setBool("Display: Show pad pointers", false);
	key.setString("Display: Custom effect path", L"/profile/path/\u044D\u0444\u0444\u0435\u043A\u0442.metallib");
	key.setInt("Display: Zoom", VDGetFloatAsInt(1.625f));
	key.setInt("Display: Pan X Offset", VDGetFloatAsInt(-2.75f));
	key.setInt("Display: Pan Y Offset", VDGetFloatAsInt(0.875f));
	key.setBool("View: Auto-hide menu", true);
	key.setBool("View: Show FPS", false);
	key.setBool("View: Vertical sync", false);
	key.setString("View: Alt output name", "native-output");
	key.setBool("View: 80-column view enabled", true);
	key.setBool("View: 80-column view autoswitching enabled", false);
	key.setInt("GTIA: Artifacting mode", int(ATArtifactMode::NTSCHi));
	key.setInt("GTIA: PAL phase", 27);
	key.setInt("GTIA: Overscan mode", int(ATGTIAEmulator::kOverscanFull));
	key.setInt("GTIA: Vertical overscan mode", int(ATGTIAEmulator::kVerticalOverscan_Extended));
	key.setBool("GTIA: PAL extended height", true);
	key.setBool("GTIA: Frame blending", true);
	key.setBool("GTIA: Linear frame blending", true);
	key.setBool("GTIA: Mono persistence blending", true);
	key.setBool("GTIA: Interlace", true);
	key.setString("GTIA: Deinterlacing mode", "adaptivebob");
	key.setBool("GTIA: Scanlines", true);
	key.setInt("GTIA: Monitor mode", int(ATMonitorMode::MonoGreen));
	key.setBool("Disk: Sector counter enabled", true);
	key.setInt("Scanline intensity", 64);
	key.setInt("ScreenFX: Bloom V2.1 radius", 3350);
	key.setInt("ScreenFX: Bloom V2 direct intensity", 145);
	key.setInt("ScreenFX: Bloom V2 indirect intensity", 25);
	key.setInt("ScreenFX: Distortion X View Angle", 85);
	key.setInt("ScreenFX: Distortion Y Ratio", 72);
	key.setString("ScreenFX: SDR intensity", "27.5");
	key.setString("ScreenFX: HDR intensity", "1024");
	key.setBool("ScreenFX: Use system SDR intensity", true);
	key.setBool("ScreenFX: Use system SDR intensity as HDR", true);
	key.setString("ScreenFX: Screen mask type", "slot_mask");
	key.setString("ScreenFX: Screen mask ccs per dot", "3.25");
	key.setString("ScreenFX: Screen mask openness", "0.75");
	key.setBool("ScreenFX: Screen mask intensity compensation", false);

	ViewState state;
	state.simulator = &simulator;
	ATSettingsViewHost host = MakeHost(state);
	ATSettingsExchangeView(simulator, false, key, host);
	auto& gtia = simulator.GetGTIA();
	const ATArtifactingParams params = gtia.GetArtifactingParams();
	const VDDScreenMaskParams mask = gtia.GetScreenMaskParams();
	AT_PORTABLE_TEST_ASSERT(context, state.filter == kATDisplayFilterMode_Bicubic && state.sharpness == 21
		&& state.stretch == kATDisplayStretchMode_SquarePixels && !state.indicators && state.indicatorMargin);
	AT_PORTABLE_TEST_ASSERT(context, !state.pointerAutoHide && state.constrainPointer && !state.targetPointer
		&& state.padBounds && !state.padPointers);
	AT_PORTABLE_TEST_ASSERT(context, state.customPath == L"/profile/path/\u044D\u0444\u0444\u0435\u043A\u0442.metallib" && state.calls[0] == "path-explicit"
		&& Near(state.zoom, 1.625f) && Near(state.pan.x, -2.75f) && Near(state.pan.y, 0.875f));
	AT_PORTABLE_TEST_ASSERT(context, state.menuAutoHide && !state.showFPS && state.altOutput == "native-output"
		&& state.altView && !state.altAutoswitch);
	AT_PORTABLE_TEST_ASSERT(context, gtia.GetArtifactingMode() == ATArtifactMode::NTSCHi && gtia.GetPALPhase() == 27
		&& gtia.GetOverscanMode() == ATGTIAEmulator::kOverscanFull
		&& gtia.GetVerticalOverscanMode() == ATGTIAEmulator::kVerticalOverscan_Extended);
	AT_PORTABLE_TEST_ASSERT(context, gtia.IsVsyncEnabled() == false && gtia.IsOverscanPALExtended()
		&& gtia.IsBlendModeEnabled() && gtia.IsLinearBlendEnabled() && gtia.IsBlendMonoPersistenceEnabled()
		&& gtia.IsInterlaceEnabled() && gtia.GetDeinterlaceMode() == ATVideoDeinterlaceMode::AdaptiveBob
		&& gtia.AreScanlinesEnabled() && gtia.GetMonitorMode() == ATMonitorMode::MonoGreen);
	AT_PORTABLE_TEST_ASSERT(context, simulator.IsDiskSectorCounterEnabled() && state.resizeSawDiskCounter
		&& state.calls.size() >= 3 && state.calls[1] == "pan" && state.calls[2] == "resize");
	AT_PORTABLE_TEST_ASSERT(context, Near(params.mScanlineIntensity, 0.64f) && Near(params.mBloomRadius, 3.35f)
		&& Near(params.mBloomDirectIntensity, 1.45f) && Near(params.mBloomIndirectIntensity, 0.25f)
		&& Near(params.mDistortionViewAngleX, 85.0f) && Near(params.mDistortionYRatio, 0.72f)
		&& Near(params.mSDRIntensity, 27.5f) && Near(params.mHDRIntensity, 1024.0f)
		&& params.mbUseSystemSDR && params.mbUseSystemSDRAsHDR);
	AT_PORTABLE_TEST_ASSERT(context, mask.mType == VDDScreenMaskType::SlotMask && Near(mask.mSourcePixelsPerDot, 3.25f)
		&& Near(mask.mOpenness, 0.75f) && !mask.mbScreenMaskIntensityCompensation);
	return true;
}

bool ATTestAltirraSettingsViewMissingAndInvalidDefaults(ATPortableTestContext& context) {
	Machine machine;
	auto& gtia = machine.sim->GetGTIA();
	gtia.SetArtifactingMode(ATArtifactMode::PAL);
	gtia.SetOverscanMode(ATGTIAEmulator::kOverscanFull);
	gtia.SetVerticalOverscanMode(ATGTIAEmulator::kVerticalOverscan_Extended);
	gtia.SetMonitorMode(ATMonitorMode::MonoAmber);
	VDRegistryKey key("SettingsViewInvalidDefaults", false, true);
	key.setInt("Display: Filter mode", kATDisplayFilterModeCount + 3);
	key.setInt("Display: Stretch mode", -1);
	key.setInt("GTIA: Artifacting mode", int(ATArtifactMode::Count) + 1);
	key.setInt("GTIA: Overscan mode", 99);
	key.setInt("GTIA: Vertical overscan mode", -2);
	key.setString("GTIA: Deinterlacing mode", "broken-mode");
	key.setInt("GTIA: Monitor mode", 100);
	key.setInt("Scanline intensity", 101);
	key.setInt("ScreenFX: Bloom V2.1 radius", 10000);
	key.setInt("ScreenFX: Bloom V2 direct intensity", 201);
	key.setInt("ScreenFX: Bloom V2 indirect intensity", -1);
	key.setInt("ScreenFX: Distortion X View Angle", 181);
	key.setInt("ScreenFX: Distortion Y Ratio", 101);

	ViewState state;
	state.filter = kATDisplayFilterMode_SharpBilinear;
	state.stretch = kATDisplayStretchMode_Integral;
	ATSettingsViewHost host = MakeHost(state);
	ATSettingsExchangeView(*machine.sim, false, key, host);
	const ATArtifactingParams params = machine.sim->GetGTIA().GetArtifactingParams();
	AT_PORTABLE_TEST_ASSERT(context, state.filter == kATDisplayFilterMode_SharpBilinear
		&& state.stretch == kATDisplayStretchMode_Integral);
	AT_PORTABLE_TEST_ASSERT(context, gtia.GetArtifactingMode() == ATArtifactMode::PAL
		&& gtia.GetOverscanMode() == ATGTIAEmulator::kOverscanFull
		&& gtia.GetVerticalOverscanMode() == ATGTIAEmulator::kVerticalOverscan_Extended
		&& gtia.GetDeinterlaceMode() == ATVideoDeinterlaceMode::None
		&& gtia.GetMonitorMode() == ATMonitorMode::MonoAmber);
	const ATArtifactingParams defaults = ATArtifactingParams::GetDefault();
	AT_PORTABLE_TEST_ASSERT(context, Near(params.mScanlineIntensity, defaults.mScanlineIntensity)
		&& Near(params.mBloomRadius, defaults.mBloomRadius) && Near(params.mBloomDirectIntensity, defaults.mBloomDirectIntensity)
		&& Near(params.mBloomIndirectIntensity, defaults.mBloomIndirectIntensity)
		&& Near(params.mDistortionViewAngleX, defaults.mDistortionViewAngleX)
		&& Near(params.mDistortionYRatio, defaults.mDistortionYRatio));
	return true;
}

bool ATTestAltirraSettingsViewFloatFallbackAndClamps(ATPortableTestContext& context) {
	Machine machine;
	VDRegistryKey key("SettingsViewFloatFallback", false, true);
	key.setInt("Display: Zoom", VDGetFloatAsInt(std::numeric_limits<float>::quiet_NaN()));
	key.setInt("Display: Pan X Offset", VDGetFloatAsInt(std::numeric_limits<float>::infinity()));
	key.setInt("Display: Pan Y Offset", VDGetFloatAsInt(-std::numeric_limits<float>::infinity()));
	key.setString("ScreenFX: SDR intensity", "0.5");
	key.setString("ScreenFX: HDR intensity", "12000");
	key.setString("ScreenFX: Screen mask ccs per dot", "0.001");
	key.setString("ScreenFX: Screen mask openness", "2.0");
	ViewState state;
	state.zoom = 1.25f;
	state.pan = {2.5f, -3.75f};
	ATSettingsViewHost host = MakeHost(state);
	ATSettingsExchangeView(*machine.sim, false, key, host);
	const ATArtifactingParams params = machine.sim->GetGTIA().GetArtifactingParams();
	const VDDScreenMaskParams mask = machine.sim->GetGTIA().GetScreenMaskParams();
	AT_PORTABLE_TEST_ASSERT(context, Near(state.zoom, 1.25f) && Near(state.pan.x, 2.5f) && Near(state.pan.y, -3.75f));
	AT_PORTABLE_TEST_ASSERT(context, Near(params.mSDRIntensity, 1.0f) && Near(params.mHDRIntensity, 10000.0f));
	AT_PORTABLE_TEST_ASSERT(context, Near(mask.mSourcePixelsPerDot, 0.01f) && Near(mask.mOpenness, 1.0f));
	return true;
}

bool ATTestAltirraSettingsViewRequiresCompleteHost(ATPortableTestContext& context) {
	Machine machine;
	VDRegistryKey key("SettingsViewIncompleteHost", false, true);
	key.setInt("Sentinel", 0x1234);
	ViewState state;
	state.simulator = machine.sim.get();
	ATSettingsViewHost host = MakeHost(state);
	state.calls.clear();
	host.mpSetStretchMode = {};
	bool threw = false;
	try {
		ATSettingsExchangeView(*machine.sim, false, key, host);
	} catch (const MyError&) {
		threw = true;
	}
	AT_PORTABLE_TEST_ASSERT(context, threw && state.calls.empty() && state.filter == kATDisplayFilterMode_Bilinear
		&& key.getInt("Sentinel", 0) == 0x1234 && !machine.sim->IsDiskSectorCounterEnabled());

	host = MakeHost(state);
	host.mpSetPanOffset = {};
	threw = false;
	try {
		ATSettingsExchangeView(*machine.sim, true, key, host);
	} catch (const MyError&) {
		threw = true;
	}
	AT_PORTABLE_TEST_ASSERT(context, threw && key.getInt("Display: Filter mode", -1) == -1);
	return true;
}

bool ATTestAltirraSettingsViewResizeOrderingAndNoReset(ATPortableTestContext& context) {
	Machine machine;
	ViewState state;
	state.simulator = machine.sim.get();
	ATSettingsViewHost host = MakeHost(state);
	VDRegistryKey key("SettingsViewResizeOrder", false, true);
	key.setBool("Disk: Sector counter enabled", true);
	const uint16 initialPC = machine.sim->GetCPU().GetPC();
	ATSettingsExchangeView(*machine.sim, false, key, host);
	AT_PORTABLE_TEST_ASSERT(context, state.resizeSawDiskCounter && state.calls.size() >= 3
		&& state.calls[state.calls.size() - 2] == "pan" && state.calls.back() == "resize");
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetCPU().GetPC() == initialPC);
	return true;
}
