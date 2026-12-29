// Exercise shared GTIA color profile exchange against a real simulator GTIA.
#include "simulatorportablefixture.h"
#include <settingscolor.h>
#include <at/attest/portabletest.h>
#include <vd2/system/bitmath.h>
#include <cmath>
#include <limits>

namespace {
using ATSimulatorTest::Machine;

bool Near(float a,float b,float tolerance=0.00001f) { return std::fabs(a-b)<=tolerance; }
VDStringA ReadString(VDRegistryKey& key,const char *name) { VDStringA value; key.getString(name,value); return value; }
bool SameParams(const ATColorParams& a,const ATColorParams& b,float hueTolerance=0.00001f) {
	return Near(a.mHueStart,b.mHueStart,hueTolerance) && Near(a.mHueRange,b.mHueRange) && Near(a.mBrightness,b.mBrightness)
		&& Near(a.mContrast,b.mContrast) && Near(a.mSaturation,b.mSaturation) && Near(a.mGammaCorrect,b.mGammaCorrect)
		&& Near(a.mIntensityScale,b.mIntensityScale) && Near(a.mArtifactHue,b.mArtifactHue) && Near(a.mArtifactSat,b.mArtifactSat)
		&& Near(a.mArtifactSharpness,b.mArtifactSharpness) && Near(a.mRedShift,b.mRedShift) && Near(a.mRedScale,b.mRedScale)
		&& Near(a.mGrnShift,b.mGrnShift) && Near(a.mGrnScale,b.mGrnScale) && Near(a.mBluShift,b.mBluShift)
		&& Near(a.mBluScale,b.mBluScale) && a.mbUsePALQuirks==b.mbUsePALQuirks
		&& a.mLumaRampMode==b.mLumaRampMode && a.mColorMatchingMode==b.mColorMatchingMode;
}
void SetCustomColors(ATColorSettings& colors) {
	colors.mNTSCParams.mPresetTag.clear();
	colors.mNTSCParams.mHueStart=43.125f; colors.mNTSCParams.mHueRange=227.75f; colors.mNTSCParams.mBrightness=-0.1375f;
	colors.mNTSCParams.mContrast=1.173f; colors.mNTSCParams.mSaturation=0.381f; colors.mNTSCParams.mGammaCorrect=1.27f;
	colors.mNTSCParams.mArtifactHue=31.75f; colors.mNTSCParams.mArtifactSat=1.33f; colors.mNTSCParams.mArtifactSharpness=0.67f;
	colors.mNTSCParams.mIntensityScale=0.93f; colors.mNTSCParams.mRedShift=0.0125f; colors.mNTSCParams.mRedScale=1.08f;
	colors.mNTSCParams.mGrnShift=-0.0175f; colors.mNTSCParams.mGrnScale=0.96f; colors.mNTSCParams.mBluShift=0.021f;
	colors.mNTSCParams.mBluScale=1.12f; colors.mNTSCParams.mbUsePALQuirks=false;
	colors.mNTSCParams.mLumaRampMode=kATLumaRampMode_Linear; colors.mNTSCParams.mColorMatchingMode=ATColorMatchingMode::Gamma22;
	colors.mPALParams=colors.mNTSCParams; colors.mPALParams.mPresetTag.clear();
	colors.mPALParams.mHueStart=-17.125f; colors.mPALParams.mHueRange=271.25f; colors.mPALParams.mArtifactHue=-96.5f;
	colors.mPALParams.mbUsePALQuirks=true; colors.mbUsePALParams=false;
}
void WritePresetRaw(VDRegistryKey& key,const ATColorParams& p) {
	float hue=p.mHueStart;
	if(p.mbUsePALQuirks) { hue+=33.0f-p.mHueRange*(2.0f/15.0f); hue=roundf(hue*1000.0f)/1000.0f; }
	key.setInt("Hue Start",VDGetFloatAsInt(hue)); key.setInt("Hue Range",VDGetFloatAsInt(p.mHueRange));
	key.setInt("Brightness",VDGetFloatAsInt(p.mBrightness)); key.setInt("Contrast",VDGetFloatAsInt(p.mContrast));
	key.setInt("Saturation",VDGetFloatAsInt(p.mSaturation)); key.setInt("Gamma Correction2",VDGetFloatAsInt(p.mGammaCorrect));
	key.setInt("Artifact Hue",VDGetFloatAsInt(-p.mArtifactHue)); key.setInt("Artifact Saturation",VDGetFloatAsInt(p.mArtifactSat));
	key.setInt("Artifact Sharpness",VDGetFloatAsInt(p.mArtifactSharpness)); key.setInt("Intensity Scale",VDGetFloatAsInt(p.mIntensityScale));
	key.setInt("Red Shift",VDGetFloatAsInt(p.mRedShift)); key.setInt("Red Scale",VDGetFloatAsInt(p.mRedScale));
	key.setInt("Green Shift",VDGetFloatAsInt(p.mGrnShift)); key.setInt("Green Scale",VDGetFloatAsInt(p.mGrnScale));
	key.setInt("Blue Shift",VDGetFloatAsInt(p.mBluShift)); key.setInt("Blue Scale",VDGetFloatAsInt(p.mBluScale));
	key.setBool("PAL quirks",p.mbUsePALQuirks); key.setInt("Luma ramp mode",p.mLumaRampMode);
	key.setString("Color matching mode",p.mColorMatchingMode==ATColorMatchingMode::SRGB?"srgb":p.mColorMatchingMode==ATColorMatchingMode::Gamma22?"gamma22":p.mColorMatchingMode==ATColorMatchingMode::Gamma24?"gamma24":p.mColorMatchingMode==ATColorMatchingMode::AdobeRGB?"adobergb":"none");
}
}

bool ATTestAltirraSettingsColorDefaultColorSettings(ATPortableTestContext& context) {
	Machine f; auto& gtia=f.sim->GetGTIA(); const ATColorSettings defaults=gtia.GetDefaultColorSettings();
	VDRegistryKey key("SettingsColorDefault",false,true);
	ATSettingsExchangeGTIAColors(gtia,false,key);
	const ATColorSettings loaded=gtia.GetColorSettings();
	AT_PORTABLE_TEST_ASSERT(context,SameParams(loaded.mNTSCParams,defaults.mNTSCParams) && SameParams(loaded.mPALParams,defaults.mPALParams));
	AT_PORTABLE_TEST_ASSERT(context,loaded.mNTSCParams.mPresetTag=="default_ntsc" && loaded.mPALParams.mPresetTag=="default_pal" && loaded.mbUsePALParams==defaults.mbUsePALParams);
	return true;
}

bool ATTestAltirraSettingsColorRawRegistryFormat(ATPortableTestContext& context) {
	Machine f; auto& gtia=f.sim->GetGTIA(); ATColorSettings colors=gtia.GetDefaultColorSettings(); SetCustomColors(colors); gtia.SetColorSettings(colors);
	VDRegistryKey key("SettingsColorRawFormat",false,true);
	ATSettingsExchangeGTIAColors(gtia,true,key);
	VDRegistryKey colorKey(key,"Colors",false); VDRegistryKey ntsc(colorKey,"NTSC",false); VDRegistryKey pal(colorKey,"PAL",false);
	const float encodedPALHue=roundf((colors.mPALParams.mHueStart+33.0f-colors.mPALParams.mHueRange*(2.0f/15.0f))*1000.0f)/1000.0f;
	AT_PORTABLE_TEST_ASSERT(context,ReadString(ntsc,"Preset Tag").empty() && ReadString(pal,"Preset Tag").empty());
	AT_PORTABLE_TEST_ASSERT(context,ntsc.getInt("Hue Start")==VDGetFloatAsInt(colors.mNTSCParams.mHueStart) && ntsc.getInt("Artifact Hue")==VDGetFloatAsInt(-colors.mNTSCParams.mArtifactHue));
	AT_PORTABLE_TEST_ASSERT(context,pal.getInt("Hue Start")==VDGetFloatAsInt(encodedPALHue) && pal.getInt("Artifact Hue")==VDGetFloatAsInt(-colors.mPALParams.mArtifactHue));
	AT_PORTABLE_TEST_ASSERT(context,ntsc.getInt("Gamma Correction2")==VDGetFloatAsInt(colors.mNTSCParams.mGammaCorrect) && ReadString(ntsc,"Color matching mode")=="gamma22");
	AT_PORTABLE_TEST_ASSERT(context,colorKey.getBool("Use separate color profiles",true)==false);
	return true;
}

bool ATTestAltirraSettingsColorCustomRoundTrip(ATPortableTestContext& context) {
	Machine f; auto& gtia=f.sim->GetGTIA(); ATColorSettings original=gtia.GetDefaultColorSettings(); SetCustomColors(original); gtia.SetColorSettings(original);
	VDRegistryKey key("SettingsColorRoundTrip",false,true); ATSettingsExchangeGTIAColors(gtia,true,key);
	gtia.SetColorSettings(gtia.GetDefaultColorSettings()); ATSettingsExchangeGTIAColors(gtia,false,key);
	const ATColorSettings loaded=gtia.GetColorSettings();
	AT_PORTABLE_TEST_ASSERT(context,SameParams(loaded.mNTSCParams,original.mNTSCParams) && SameParams(loaded.mPALParams,original.mPALParams,0.0011f));
	AT_PORTABLE_TEST_ASSERT(context,loaded.mNTSCParams.mPresetTag.empty() && loaded.mPALParams.mPresetTag.empty() && !loaded.mbUsePALParams);
	return true;
}

bool ATTestAltirraSettingsColorPresetAndInvalidTag(ATPortableTestContext& context) {
	Machine f; auto& gtia=f.sim->GetGTIA(); const ATColorSettings defaults=gtia.GetDefaultColorSettings();
	const uint32 presetIndex=ATGetColorPresetCount()>2?2:0;
	const char *presetTag=ATGetColorPresetTagByIndex(presetIndex); const ATColorParams preset=ATGetColorPresetByIndex(presetIndex);
	VDRegistryKey key("SettingsColorPresetAndInvalid",false,true); VDRegistryKey colorKey(key,"Colors",true); VDRegistryKey ntsc(colorKey,"NTSC",true);
	ntsc.setString("Preset Tag",presetTag); ntsc.setInt("Hue Start",VDGetFloatAsInt(901.0f));
	VDRegistryKey pal(colorKey,"PAL",true); pal.setString("Preset Tag","not-a-real-preset"); pal.setBool("PAL quirks",false); pal.setInt("Hue Start",VDGetFloatAsInt(41.25f)); pal.setInt("Hue Range",VDGetFloatAsInt(222.5f));
	ATSettingsExchangeGTIAColors(gtia,false,key); const ATColorSettings loaded=gtia.GetColorSettings();
	AT_PORTABLE_TEST_ASSERT(context,SameParams(loaded.mNTSCParams,preset) && loaded.mNTSCParams.mPresetTag==presetTag);
	AT_PORTABLE_TEST_ASSERT(context,loaded.mPALParams.mPresetTag=="not-a-real-preset" && Near(loaded.mPALParams.mHueStart,41.25f) && Near(loaded.mPALParams.mHueRange,222.5f));
	AT_PORTABLE_TEST_ASSERT(context,Near(loaded.mPALParams.mBrightness,defaults.mPALParams.mBrightness));
	return true;
}

bool ATTestAltirraSettingsColorMissingAndEmptyPresetTags(ATPortableTestContext& context) {
	Machine f; auto& gtia=f.sim->GetGTIA(); const ATColorSettings defaults=gtia.GetDefaultColorSettings();
	VDRegistryKey key("SettingsColorMissingAndEmptyTags",false,true); VDRegistryKey colorKey(key,"Colors",true);
	VDRegistryKey ntsc(colorKey,"NTSC",true); WritePresetRaw(ntsc,ATGetColorPresetByIndex(ATGetColorPresetIndexByTag("default_ntsc")));
	VDRegistryKey pal(colorKey,"PAL",true); pal.setString("Preset Tag",""); WritePresetRaw(pal,ATGetColorPresetByIndex(ATGetColorPresetIndexByTag("default_pal")));
	ATSettingsExchangeGTIAColors(gtia,false,key); const ATColorSettings loaded=gtia.GetColorSettings();
	AT_PORTABLE_TEST_ASSERT(context,loaded.mNTSCParams.mPresetTag=="default_ntsc" && SameParams(loaded.mNTSCParams,defaults.mNTSCParams));
	AT_PORTABLE_TEST_ASSERT(context,loaded.mPALParams.mPresetTag.empty() && SameParams(loaded.mPALParams,defaults.mPALParams,0.0011f));
	return true;
}

bool ATTestAltirraSettingsColorMissingHueAndNonFiniteFallback(ATPortableTestContext& context) {
	Machine f; auto& gtia=f.sim->GetGTIA(); const ATColorSettings defaults=gtia.GetDefaultColorSettings();
	VDRegistryKey key("SettingsColorHueGateAndFinite",false,true); VDRegistryKey colorKey(key,"Colors",true);
	VDRegistryKey ntsc(colorKey,"NTSC",true); ntsc.setString("Preset Tag","unknown-but-explicit"); ntsc.setInt("Brightness",VDGetFloatAsInt(0.75f));
	VDRegistryKey pal(colorKey,"PAL",true); pal.setString("Preset Tag","unknown-but-explicit"); pal.setBool("PAL quirks",false); pal.setInt("Hue Start",VDGetFloatAsInt(42.0f));
	pal.setInt("Hue Range",VDGetFloatAsInt(std::numeric_limits<float>::quiet_NaN())); pal.setInt("Brightness",VDGetFloatAsInt(std::numeric_limits<float>::infinity()));
	ATSettingsExchangeGTIAColors(gtia,false,key); const ATColorSettings loaded=gtia.GetColorSettings();
	AT_PORTABLE_TEST_ASSERT(context,Near(loaded.mNTSCParams.mBrightness,defaults.mNTSCParams.mBrightness));
	AT_PORTABLE_TEST_ASSERT(context,Near(loaded.mPALParams.mHueStart,42.0f) && Near(loaded.mPALParams.mHueRange,defaults.mPALParams.mHueRange));
	AT_PORTABLE_TEST_ASSERT(context,Near(loaded.mPALParams.mBrightness,defaults.mPALParams.mBrightness) && std::isfinite(loaded.mPALParams.mHueRange) && std::isfinite(loaded.mPALParams.mBrightness));
	return true;
}

bool ATTestAltirraSettingsColorSeparatePALSetting(ATPortableTestContext& context) {
	Machine f; auto& gtia=f.sim->GetGTIA(); ATColorSettings colors=gtia.GetDefaultColorSettings(); colors.mbUsePALParams=false; gtia.SetColorSettings(colors);
	VDRegistryKey key("SettingsColorSeparatePAL",false,true); ATSettingsExchangeGTIAColors(gtia,true,key);
	VDRegistryKey colorKey(key,"Colors",false);
	AT_PORTABLE_TEST_ASSERT(context,!colorKey.getBool("Use separate color profiles",true));
	colors.mbUsePALParams=true; gtia.SetColorSettings(colors); ATSettingsExchangeGTIAColors(gtia,false,key);
	AT_PORTABLE_TEST_ASSERT(context,!gtia.GetColorSettings().mbUsePALParams);
	return true;
}
