#import <AppKit/AppKit.h>
#include <uiaudio_macos.h>
#include <at/ataudio/audiooutput.h>
#include <at/attest/portabletest.h>
#include <cstdlib>
#include <memory>
#include "../../../../ATTest/source/uiaudioportablefixture.h"
#include "../../../../ATTest/source/slightsidportablefixture.h"

namespace {
NSView *Find(NSView *view,NSString *identifier) {
	if([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(auto *found=Find(child,identifier)) return found;
	return nil;
}
struct Fixture {
	std::unique_ptr<ATUIAudioTest::Fixture> chips=std::make_unique<ATUIAudioTest::Fixture>();
	vdrefptr<ATUIAudioWindowMac> window=ATCreateAudioWindowMac();
	~Fixture() { chips->monitor.Shutdown(); chips->secondMonitor.Shutdown(); window->SetSlightSID(nullptr); window->Destroy(); }
	void Attach(bool secondary=false) {
		(secondary ? chips->secondMonitor : chips->monitor).Init(secondary ? &chips->secondPokey : &chips->pokey,
			[this](bool second,ATAudioMonitor *monitor) { window->SetAudioMonitor(second,monitor); },secondary);
	}
	NSView *View(NSString *identifier) { return Find(reinterpret_cast<NSView *>(window->GetClientViewHandle()),identifier); }
	NSString *Text(NSString *identifier) { return [(NSTextField *)View(identifier) stringValue]; }
};
std::vector<uint8> Render(NSView *view) {
	NSBitmapImageRep *image=[view bitmapImageRepForCachingDisplayInRect:view.bounds];
	[view cacheDisplayInRect:view.bounds toBitmapImageRep:image];
	return {[image bitmapData],[image bitmapData]+[image bytesPerRow]*[image pixelsHigh]};
}
void Fill(ATPokeyAudioLog& log,float value) { std::fill_n(log.mpMixedSamples,log.mMaxMixedSamples,value); log.mNumMixedSamples=log.mMaxMixedSamples; }
}
@interface ATAudioCloseObserver : NSObject { @public ATUIAudioWindowMac *window; }
@end
@implementation ATAudioCloseObserver
-(void)observeValueForKeyPath:(NSString *)keyPath ofObject:(id)object change:(NSDictionary *)change context:(void *)context { if(window) window->Destroy(); }
@end

bool ATTestAltirraUIAudioMacControls(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Attach(); f.window->SetAudioDisplayEnabled(false,true);
		AT_PORTABLE_TEST_ASSERT(context,f.window->CreateWindow({100,100,1000,1000},L"Altirra Audio Monitor",false));
		f.window->Update(); NSView *wave=f.View(@"altirra.audio.0.wave.0"); const auto blank=Render(wave);
		f.chips->Sound(f.chips->pokey); f.chips->Frame(); f.window->Update();
		AT_PORTABLE_TEST_ASSERT(context,[f.Text(@"altirra.audio.0.frequency.0") isEqualToString:@"99431.8"]);
		AT_PORTABLE_TEST_ASSERT(context,[f.Text(@"altirra.audio.0.details.0") containsString:@"1.79"] && [f.Text(@"altirra.audio.0.details.0") containsString:@"volume 15"]);
		AT_PORTABLE_TEST_ASSERT(context,[(NSLevelIndicator *)f.View(@"altirra.audio.0.level.0") doubleValue]==1 && Render(wave)!=blank);
		AT_PORTABLE_TEST_ASSERT(context,![(NSTextField *)f.View(@"altirra.audio.0.frequency.0") isEditable] && [(NSTextField *)f.View(@"altirra.audio.0.frequency.0") isSelectable]);
		f.chips->pokey.WriteByte(0,20); f.window->Refresh();
		AT_PORTABLE_TEST_ASSERT(context,[f.Text(@"altirra.audio.0.frequency.0") isEqualToString:@"99431.8"]);
		f.window->Update(); AT_PORTABLE_TEST_ASSERT(context,[f.Text(@"altirra.audio.0.frequency.0") isEqualToString:@"37286.9"]);
		f.window->SetAudioDisplayEnabled(false,false); AT_PORTABLE_TEST_ASSERT(context,[wave isHidden]);
		f.window->SetAudioDisplayEnabled(false,true); f.window->SetAudioScopeEnabled(true); Fill(f.chips->Log(),0.25f); f.window->Update();
		ATUIAudioStatus status {2,3,4,960,1920,1024,4096,63920.8,64000,48000,true}; f.window->SetAudioStatus(&status); status.mUnderflowCount=999;
		f.window->Refresh(); AT_PORTABLE_TEST_ASSERT(context,[f.Text(@"altirra.audio.status.0") isEqualToString:@"Underflow count: 2"] && [f.Text(@"altirra.audio.status.7") isEqualToString:@"Mixing mode: stereo"]);
		if(const char *path=std::getenv("ALTIRRA_UIAUDIO_SNAPSHOT")) {
			NSView *host=reinterpret_cast<NSView *>(f.window->GetClientViewHandle()); NSBitmapImageRep *image=[host bitmapImageRepForCachingDisplayInRect:host.bounds]; [host cacheDisplayInRect:host.bounds toBitmapImageRep:image];
			AT_PORTABLE_TEST_ASSERT(context,[[image representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:[NSString stringWithUTF8String:path] atomically:YES]);
		}
		f.window->SetAudioStatus(nullptr); AT_PORTABLE_TEST_ASSERT(context,[f.View(@"altirra.audio.status.0") isHidden]);
	}
	return true;
}
bool ATTestAltirraUIAudioMacStereoCapture(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Attach(); f.Attach(true); f.window->SetAudioScopeEnabled(true);
		AT_PORTABLE_TEST_ASSERT(context,!f.chips->Log().mMaxMixedSamples && f.window->CreateWindow({100,100,900,900},L"Stereo scope",false));
		Fill(f.chips->Log(),0.25f); Fill(f.chips->Log(true),-0.5f); f.chips->Log(true).mNumMixedSamples--;
		f.window->Update(); f.window->Refresh(); Render(f.View(@"altirra.audio.scope.wave"));
		[reinterpret_cast<NSWindow *>(f.window->GetWindowHandle()) setContentSize:NSMakeSize(700,600)];
		AT_PORTABLE_TEST_ASSERT(context,f.chips->Log().mNumMixedSamples==640 && f.chips->Log(true).mNumMixedSamples==639 && f.window->GetScope().GetWaveforms()[0].empty());
		const auto blank=Render(f.View(@"altirra.audio.scope.wave"));
		f.chips->Log(true).mNumMixedSamples++; f.window->Update();
		AT_PORTABLE_TEST_ASSERT(context,!f.chips->Log().mNumMixedSamples && !f.chips->Log(true).mNumMixedSamples && f.window->GetScope().GetWaveforms()[0][0]==0.25f && f.window->GetScope().GetWaveforms()[1][0]==-0.5f);
		AT_PORTABLE_TEST_ASSERT(context,Render(f.View(@"altirra.audio.scope.wave"))!=blank);
	}
	return true;
}
bool ATTestAltirraUIAudioMacRateButtons(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Attach(); f.window->SetAudioScopeEnabled(true);
		AT_PORTABLE_TEST_ASSERT(context,f.window->CreateWindow({100,100,900,900},L"Scope rate",false));
		[(NSButton *)f.View(@"altirra.audio.scope.minus") performClick:nil];
		AT_PORTABLE_TEST_ASSERT(context,f.window->GetScope().GetRateIndex()==2 && f.chips->Log().mMaxMixedSamples==320 && [f.Text(@"altirra.audio.scope.rate") isEqualToString:@"0.5 ms/div"]);
		[(NSButton *)f.View(@"altirra.audio.scope.plus") performClick:nil];
		AT_PORTABLE_TEST_ASSERT(context,f.window->GetScope().GetRateIndex()==3 && f.chips->Log().mMaxMixedSamples==640);
		NSButton *button=[(NSButton *)f.View(@"altirra.audio.scope.minus") retain]; f.window->Destroy(); [button performClick:nil]; [button release];
		AT_PORTABLE_TEST_ASSERT(context,!f.chips->Log().mMaxMixedSamples);
	}
	return true;
}
bool ATTestAltirraUIAudioMacLifecycle(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Attach(); f.window->SetAudioDisplayEnabled(false,true); f.window->SetAudioScopeEnabled(true);
		AT_PORTABLE_TEST_ASSERT(context,f.window->CreateWindow({100,100,900,900},L"Audio lifecycle",false));
		f.window->Destroy(); f.window->Destroy(); AT_PORTABLE_TEST_ASSERT(context,!f.chips->Log().mMaxMixedSamples);
		AT_PORTABLE_TEST_ASSERT(context,f.window->CreateWindow({100,100,900,900},L"Reopened audio",false) && f.chips->Log().mMaxMixedSamples==640);
		f.chips->Sound(f.chips->pokey); f.chips->Frame(); f.window->Update();
		AT_PORTABLE_TEST_ASSERT(context,![f.View(@"altirra.audio.0.frequency.0") isHidden]);
		f.chips->monitor.Shutdown(); f.window->Update(); AT_PORTABLE_TEST_ASSERT(context,[f.View(@"altirra.audio.0.frequency.0") isHidden] && !f.chips->Log().mMaxMixedSamples);
		f.window->SetAudioScopeEnabled(false); AT_PORTABLE_TEST_ASSERT(context,[f.View(@"altirra.audio.scope.wave") isHidden]);
	}
	return true;
}
bool ATTestAltirraUIAudioMacSID(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; auto sid=std::make_unique<SlightSIDPortableFixture>();
		sid->Voice(0,0x1d44,0x21,0x800,0x34,0x87); sid->Write(24,0x1f); f.window->SetSlightSID(&sid->mSID); f.window->SetAudioDisplayEnabled(false,true);
		AT_PORTABLE_TEST_ASSERT(context,f.window->CreateWindow({100,100,900,900},L"SID monitor",false)); f.window->Update();
		AT_PORTABLE_TEST_ASSERT(context,[f.Text(@"altirra.audio.heading.0") isEqualToString:@"SlightSID"] && [f.Text(@"altirra.audio.0.frequency.0") isEqualToString:@"440.0"]);
		AT_PORTABLE_TEST_ASSERT(context,[f.Text(@"altirra.audio.0.details.0") containsString:@"3487"] && [f.View(@"altirra.audio.0.frequency.3") isHidden] && ![f.View(@"altirra.audio.sid.filter") isHidden]);
		f.window->SetSlightSID(nullptr); sid.reset(); f.window->Update(); AT_PORTABLE_TEST_ASSERT(context,[f.View(@"altirra.audio.sid.filter") isHidden]);
	}
	return true;
}
bool ATTestAltirraUIAudioMacChild(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; auto parent=ATCreateAudioWindowMac(); f.Attach(); f.window->SetAudioScopeEnabled(true);
		AT_PORTABLE_TEST_ASSERT(context,parent->CreateWindow({100,100,900,900},L"Host",false));
		AT_PORTABLE_TEST_ASSERT(context,f.window->CreateChild(parent->GetClientViewHandle(),33,10,20,700,400,true));
		AT_PORTABLE_TEST_ASSERT(context,f.chips->Log().mMaxMixedSamples==640); parent->Destroy();
		AT_PORTABLE_TEST_ASSERT(context,!f.window->IsValid() && !f.chips->Log().mMaxMixedSamples);
	}
	return true;
}
bool ATTestAltirraUIAudioMacCloseDuringUpdate(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Attach(); f.window->SetAudioDisplayEnabled(false,true); f.window->SetAudioScopeEnabled(true);
		AT_PORTABLE_TEST_ASSERT(context,f.window->CreateWindow({100,100,900,900},L"Closing audio",false));
		NSTextField *field=[(NSTextField *)f.View(@"altirra.audio.0.frequency.0") retain]; ATAudioCloseObserver *observer=[[ATAudioCloseObserver alloc] init]; observer->window=f.window;
		[field addObserver:observer forKeyPath:@"stringValue" options:0 context:nullptr]; f.window->Update();
		[field removeObserver:observer forKeyPath:@"stringValue"]; [field release]; [observer release];
		AT_PORTABLE_TEST_ASSERT(context,!f.window->IsValid() && !f.chips->Log().mMaxMixedSamples);
	}
	return true;
}
