// Native display configuration commands and destination geometry mapping.
#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <commands_macos.h>
#include <displaysettings.h>
#include <vd2/VDDisplay/display_macos.h>
#include <vd2/Kasumi/pixmaputils.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>
#include <vd2/system/Error.h>
#include <algorithm>
#include <cmath>

namespace {
struct DefaultsGuard {
	static constexpr const char *kKeys[]={"Altirra.Mac.DisplayFilterMode","Altirra.Mac.DisplayFilterSharpness","Altirra.Mac.DisplayStretchMode","Altirra.Mac.DisplayZoom","Altirra.Mac.DisplayPanX","Altirra.Mac.DisplayPanY"};
	id mValues[6]{}; bool mHad[6]{};
	DefaultsGuard() { for(unsigned i=0;i<6;++i) { NSString *key=[NSString stringWithUTF8String:kKeys[i]]; id value=[NSUserDefaults.standardUserDefaults objectForKey:key]; mHad[i]=value!=nil; mValues[i]=[value retain]; [NSUserDefaults.standardUserDefaults removeObjectForKey:key]; } }
	~DefaultsGuard() { for(unsigned i=0;i<6;++i) { NSString *key=[NSString stringWithUTF8String:kKeys[i]]; if(mHad[i]) [NSUserDefaults.standardUserDefaults setObject:mValues[i] forKey:key]; else [NSUserDefaults.standardUserDefaults removeObjectForKey:key]; [mValues[i] release]; } }
};
struct Fixture {
	IVDRegistryProvider *mPrevious=VDGetRegistryProvider(); VDStringA mPreviousKey{VDRegistryAppKey::getDefaultKey()}; VDRegistryProviderMemory mRegistry; DefaultsGuard mDefaults;
	vdrefptr<ATMacApplication> mApp=ATCreateMacApplication();
	Fixture() { VDSetRegistryProvider(&mRegistry); VDRegistryAppKey::setDefaultKey("NativeDisplayOptionsTests"); }
	~Fixture() { if(mApp) mApp->Destroy(); VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mPrevious); }
	void Create(bool persist=false) { ATMacApplicationOptions o; o.observeApplicationActivity=false; o.visible=false; o.runTimer=false; o.persistPreferences=persist; o.muted=true; o.allowFilePanels=false; mApp->Create(o); }
	std::string Screen() const { auto& sim=mApp->GetSimulator(); const uint16 base=sim.DebugReadWord(0x58); std::string text; for(unsigned i=0;i<960;++i) { const uint8 c=sim.DebugReadByte(uint16(base+i))&127; text.push_back(char(c<64?c+32:c<96?c-64:c)); } return text; }
	bool BootReady() { for(unsigned i=0;i<900;++i) { const auto text=Screen(); if(text.find("Altirra 8K BASIC")!=std::string::npos && text.find("Ready")!=std::string::npos) return true; mApp->Advance(1.0/60); CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false); } return false; }
};
bool Close(float a,float b) { return std::abs(a-b)<0.0001f; }
}

bool ATTestAltirraDisplayOptionsMacCommandsAndNoMachineMutation(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(); AT_PORTABLE_TEST_ASSERT(context,f.BootReady()); auto& sim=f.mApp->GetSimulator(); f.mApp->Pause(true);
		const uint64 tick=sim.GetScheduler()->GetTick64(); const uint32 cold=sim.GetColdStartId(); const uint16 pc=sim.GetCPU().GetPC(); const bool running=sim.IsRunning(),paused=sim.IsPaused();
		auto unchanged=[&] { return sim.GetScheduler()->GetTick64()==tick && sim.GetColdStartId()==cold && sim.GetCPU().GetPC()==pc && sim.IsRunning()==running && sim.IsPaused()==paused; };
		const ATDisplayFilterMode filters[]={kATDisplayFilterMode_Point,kATDisplayFilterMode_Bilinear,kATDisplayFilterMode_SharpBilinear,kATDisplayFilterMode_Bicubic,kATDisplayFilterMode_AnySuitable};
		const char *filterCommands[]={"View.FilterModePoint","View.FilterModeBilinear","View.FilterModeSharpBilinear","View.FilterModeBicubic","View.FilterModeDefault"};
		for(unsigned i=0;i<5;++i) { ATExecuteMacUICommand(*f.mApp,filterCommands[i],true); AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetDisplayFilterMode()==filters[i] && unchanged()); }
		ATExecuteMacUICommand(*f.mApp,"View.FilterModePoint",true);
		for(unsigned i=0;i<5;++i) { ATExecuteMacUICommand(*f.mApp,"View.NextFilterMode",true); AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetDisplayFilterMode()==filters[(i+1)%5] && unchanged()); }
		ATExecuteMacUICommand(*f.mApp,"View.FilterModePoint",true);
		const char *sharpnessCommands[]={"View.FilterSharpnessSofter","View.FilterSharpnessSoft","View.FilterSharpnessNormal","View.FilterSharpnessSharp","View.FilterSharpnessSharper"};
		for(int i=0;i<5;++i) { ATExecuteMacUICommand(*f.mApp,sharpnessCommands[i],true); AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetDisplayFilterSharpness()==i-2 && unchanged()); }
		const ATDisplayStretchMode stretches[]={kATDisplayStretchMode_Unconstrained,kATDisplayStretchMode_PreserveAspectRatio,kATDisplayStretchMode_IntegralPreserveAspectRatio,kATDisplayStretchMode_SquarePixels,kATDisplayStretchMode_Integral};
		const char *stretchCommands[]={"View.StretchFitToWindow","View.StretchPreserveAspectRatio","View.StretchPreserveAspectRatioInt","View.StretchSquarePixels","View.StretchSquarePixelsInt"};
		for(unsigned i=0;i<5;++i) { ATExecuteMacUICommand(*f.mApp,stretchCommands[i],true); AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetDisplayStretchMode()==stretches[i] && unchanged()); }
		f.mApp->SetDisplayPanOffset({3.0f,-4.0f}); f.mApp->SetDisplayZoom(2.5f);
		ATExecuteMacUICommand(*f.mApp,"View.ResetPan",true); AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetDisplayPanOffset().x==0 && f.mApp->GetDisplayPanOffset().y==0 && Close(f.mApp->GetDisplayZoom(),2.5f) && unchanged());
		ATExecuteMacUICommand(*f.mApp,"View.ResetZoom",true); AT_PORTABLE_TEST_ASSERT(context,Close(f.mApp->GetDisplayZoom(),1.0f) && unchanged());
		f.mApp->SetDisplayPanOffset({2.0f,1.0f}); f.mApp->SetDisplayZoom(4.0f); ATExecuteMacUICommand(*f.mApp,"View.ResetViewFrame",true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetDisplayPanOffset().x==0 && f.mApp->GetDisplayPanOffset().y==0 && Close(f.mApp->GetDisplayZoom(),1.0f) && unchanged());
		bool rejected=false; try { ATExecuteMacUICommand(*f.mApp,"View.FilterModePoint extra",true); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && f.mApp->GetDisplayFilterMode()==kATDisplayFilterMode_Point && unchanged());
		rejected=false; try { ATExecuteMacUICommand(*f.mApp,"View.UnknownDisplaySetting",true); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && unchanged());
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetVideoDisplay()!=nullptr);
	}
	return true;
}

bool ATTestAltirraDisplayOptionsMacValidationPersistenceAndEmbedding(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; NSUserDefaults *defaults=NSUserDefaults.standardUserDefaults;
		f.Create();
		const auto initialFilter=f.mApp->GetDisplayFilterMode(); const auto initialStretch=f.mApp->GetDisplayStretchMode();
		f.mApp->SetDisplayZoom(500.0f); AT_PORTABLE_TEST_ASSERT(context,Close(f.mApp->GetDisplayZoom(),100.0f));
		f.mApp->SetDisplayZoom(-2.0f); AT_PORTABLE_TEST_ASSERT(context,Close(f.mApp->GetDisplayZoom(),0.01f));
		f.mApp->SetDisplayPanOffset({20.0f,-20.0f}); AT_PORTABLE_TEST_ASSERT(context,Close(f.mApp->GetDisplayPanOffset().x,10.0f) && Close(f.mApp->GetDisplayPanOffset().y,-10.0f));
		f.mApp->SetDisplayFilterSharpness(99); AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetDisplayFilterSharpness()==99);
		bool rejected=false; try { f.mApp->SetDisplayZoom(NAN); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && Close(f.mApp->GetDisplayZoom(),0.01f));
		rejected=false; try { f.mApp->SetDisplayPanOffset({INFINITY,1.0f}); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && Close(f.mApp->GetDisplayPanOffset().x,10.0f) && Close(f.mApp->GetDisplayPanOffset().y,-10.0f));
		rejected=false; try { f.mApp->SetDisplayFilterMode((ATDisplayFilterMode)kATDisplayFilterModeCount); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && f.mApp->GetDisplayFilterMode()==initialFilter);
		rejected=false; try { f.mApp->SetDisplayStretchMode((ATDisplayStretchMode)kATDisplayStretchModeCount); } catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && f.mApp->GetDisplayStretchMode()==initialStretch);
		AT_PORTABLE_TEST_ASSERT(context,[defaults objectForKey:@"Altirra.Mac.DisplayFilterMode"]==nil && [defaults objectForKey:@"Altirra.Mac.DisplayZoom"]==nil);
		f.mApp->Destroy(); AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetVideoDisplay()==nullptr);
		[defaults setInteger:kATDisplayFilterMode_Bicubic forKey:@"Altirra.Mac.DisplayFilterMode"];
		[defaults setInteger:-2 forKey:@"Altirra.Mac.DisplayFilterSharpness"];
		[defaults setInteger:kATDisplayStretchMode_Integral forKey:@"Altirra.Mac.DisplayStretchMode"];
		[defaults setFloat:2.25f forKey:@"Altirra.Mac.DisplayZoom"];
		[defaults setFloat:-3.5f forKey:@"Altirra.Mac.DisplayPanX"]; [defaults setFloat:4.25f forKey:@"Altirra.Mac.DisplayPanY"];
		f.Create(true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetDisplayFilterMode()==kATDisplayFilterMode_Bicubic && f.mApp->GetDisplayFilterSharpness()==-2 && f.mApp->GetDisplayStretchMode()==kATDisplayStretchMode_Integral && Close(f.mApp->GetDisplayZoom(),2.25f) && Close(f.mApp->GetDisplayPanOffset().x,-3.5f) && Close(f.mApp->GetDisplayPanOffset().y,4.25f));
		f.mApp->SetDisplayFilterMode(kATDisplayFilterMode_Point); f.mApp->SetDisplayFilterSharpness(4); f.mApp->SetDisplayStretchMode(kATDisplayStretchMode_Unconstrained); f.mApp->SetDisplayZoom(7.0f); f.mApp->SetDisplayPanOffset({1.25f,-2.5f});
		AT_PORTABLE_TEST_ASSERT(context,[[defaults objectForKey:@"Altirra.Mac.DisplayFilterMode"] integerValue]==kATDisplayFilterMode_Point && [[defaults objectForKey:@"Altirra.Mac.DisplayFilterSharpness"] integerValue]==4 && [[defaults objectForKey:@"Altirra.Mac.DisplayStretchMode"] integerValue]==kATDisplayStretchMode_Unconstrained && Close([[defaults objectForKey:@"Altirra.Mac.DisplayZoom"] floatValue],7.0f) && Close([[defaults objectForKey:@"Altirra.Mac.DisplayPanX"] floatValue],1.25f) && Close([[defaults objectForKey:@"Altirra.Mac.DisplayPanY"] floatValue],-2.5f));
		f.mApp->Destroy(); f.Create(true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetDisplayFilterMode()==kATDisplayFilterMode_Point && f.mApp->GetDisplayFilterSharpness()==4 && f.mApp->GetDisplayStretchMode()==kATDisplayStretchMode_Unconstrained && Close(f.mApp->GetDisplayZoom(),7.0f) && Close(f.mApp->GetDisplayPanOffset().x,1.25f) && Close(f.mApp->GetDisplayPanOffset().y,-2.5f));
		f.mApp->Destroy();
		[defaults setInteger:99 forKey:@"Altirra.Mac.DisplayFilterMode"]; [defaults setObject:@"invalid" forKey:@"Altirra.Mac.DisplayFilterSharpness"];
		[defaults setInteger:99 forKey:@"Altirra.Mac.DisplayStretchMode"]; [defaults setObject:@"invalid" forKey:@"Altirra.Mac.DisplayZoom"];
		[defaults setFloat:99.0f forKey:@"Altirra.Mac.DisplayPanX"]; [defaults setFloat:-99.0f forKey:@"Altirra.Mac.DisplayPanY"];
		f.Create(true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetDisplayFilterMode()==kATDisplayFilterMode_SharpBilinear && f.mApp->GetDisplayFilterSharpness()==1 && f.mApp->GetDisplayStretchMode()==kATDisplayStretchMode_PreserveAspectRatio && Close(f.mApp->GetDisplayZoom(),1.0f) && Close(f.mApp->GetDisplayPanOffset().x,10.0f) && Close(f.mApp->GetDisplayPanOffset().y,-10.0f));
	}
	return true;
}

bool ATTestAltirraDisplayOptionsMacDestinationMapping(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(); AT_PORTABLE_TEST_ASSERT(context,f.BootReady());
		NSWindow *window=reinterpret_cast<NSWindow *>(f.mApp->GetWindow().GetWindowHandle());
		[window setContentSize:NSMakeSize(960,300)]; [window displayIfNeeded]; CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.02,false); [window displayIfNeeded];
		vdfloat2 border{0.02f,0.5f};
		f.mApp->SetDisplayStretchMode(kATDisplayStretchMode_PreserveAspectRatio);
		AT_PORTABLE_TEST_ASSERT(context,!VDMapVideoDisplayPointMac(f.mApp->GetVideoDisplay(),border));
		VDPixmapBuffer capture; bool captured=false;
		f.mApp->GetVideoDisplay()->RequestCapture([&](const VDPixmap *px) { if(px) { capture.assign(*px); captured=true; } });
		const auto client=f.mApp->GetWindow().GetClientSize(); const CGFloat scale=window.backingScaleFactor;
		const int expectedWidth=(int)std::lround(client.w*scale);
		const int expectedHeight=(int)std::lround(std::max(0,client.h-f.mApp->GetRenderer().GetIndicatorSafeHeight())*scale);
		AT_PORTABLE_TEST_ASSERT(context,captured && capture.w==expectedWidth && capture.h==expectedHeight && capture.h>0);
		AT_PORTABLE_TEST_ASSERT(context,(capture.GetPixelRow<uint32>(capture.h/2)[0]&0x00FFFFFF)==0);
		border={0.02f,0.5f}; f.mApp->SetDisplayStretchMode(kATDisplayStretchMode_Unconstrained);
		AT_PORTABLE_TEST_ASSERT(context,VDMapVideoDisplayPointMac(f.mApp->GetVideoDisplay(),border));
		vdfloat2 center{0.25f,0.5f}; AT_PORTABLE_TEST_ASSERT(context,VDMapVideoDisplayPointMac(f.mApp->GetVideoDisplay(),center));
		const vdfloat2 unzoomed=center;
		f.mApp->SetDisplayZoom(2.0f); center={0.25f,0.5f};
		AT_PORTABLE_TEST_ASSERT(context,VDMapVideoDisplayPointMac(f.mApp->GetVideoDisplay(),center) && (!Close(center.x,unzoomed.x) || !Close(center.y,unzoomed.y)));
		const vdfloat2 zoomed=center; f.mApp->SetDisplayPanOffset({0.25f,-0.25f}); center={0.25f,0.5f};
		AT_PORTABLE_TEST_ASSERT(context,VDMapVideoDisplayPointMac(f.mApp->GetVideoDisplay(),center) && (!Close(center.x,zoomed.x) || !Close(center.y,zoomed.y)));
	}
	return true;
}
