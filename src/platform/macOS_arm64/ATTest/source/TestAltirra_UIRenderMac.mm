#import <AppKit/AppKit.h>
#include <uirender_macos.h>
#include <at/atnativeui/uinativewindow.h>
#include <at/attest/portabletest.h>

namespace {
NSView *Find(NSView *view,NSString *identifier) {
	if([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(auto *found=Find(child,identifier)) return found;
	return nil;
}
struct Fixture {
	vdrefptr<ATUINativeWindow> window=vdmakerefptr(new ATUINativeWindow);
	vdrefptr<ATUIRendererMac> renderer=ATCreateUIRendererMac();
	~Fixture() { if(renderer) renderer->Destroy(); window->Destroy(); }
	bool Create() { if(!window->CreateWindow({50,50,850,650},L"Native machine indicators",false)) return false; renderer->Attach(window->GetClientViewHandle(),false); return true; }
	NSView *View(NSString *id) { return Find(reinterpret_cast<NSView *>(renderer->GetView()),id); }
	NSString *Text(NSString *id) { return [(NSTextField *)View(id) stringValue]; }
};
}
@interface ATHUDCloseObserver : NSObject { @public ATUIRendererMac *renderer; }
@end
@implementation ATHUDCloseObserver
-(void)observeValueForKeyPath:(NSString *)path ofObject:(id)object change:(NSDictionary *)change context:(void *)context { if(renderer) renderer->Destroy(); }
@end
bool ATTestAltirraUIRenderMacControls(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.renderer->SetWatchedValue(0,0x1234,IATUIRenderer::WatchFormat::Hex16);
		AT_PORTABLE_TEST_ASSERT(context,f.Create() && [f.Text(@"altirra.watch.0") isEqualToString:@"1234"]);
		f.renderer->SetWatchedValue(-1,1,IATUIRenderer::WatchFormat::Dec); f.renderer->SetWatchedValue(8,1,IATUIRenderer::WatchFormat::Dec);
		f.renderer->SetWatchedValue(7,0xffffffff,IATUIRenderer::WatchFormat::Dec);
		f.renderer->SetLedStatus(3); f.renderer->SetHeldButtonStatus(5); f.renderer->SetPendingHeldKey(0x3f); f.renderer->SetPendingHeldButtons(2);
		f.renderer->SetPaused(true); f.renderer->SetFpsIndicator(60); f.renderer->SetTracingSize(1048576); f.renderer->Refresh();
		AT_PORTABLE_TEST_ASSERT(context,[f.Text(@"altirra.watch.7") isEqualToString:@"-1"] && [f.Text(@"altirra.pending") isEqualToString:@"Select+A"]);
		AT_PORTABLE_TEST_ASSERT(context,[f.Text(@"altirra.info") containsString:@"START"] && [f.Text(@"altirra.info") containsString:@"OPTION"]);
		AT_PORTABLE_TEST_ASSERT(context,[f.Text(@"altirra.fps") isEqualToString:@"60.000 fps"] && [f.Text(@"altirra.trace") isEqualToString:@"Tracing 1.0M"] && [f.Text(@"altirra.paused") isEqualToString:@"Paused"]);
		AT_PORTABLE_TEST_ASSERT(context,[(NSTextField *)f.View(@"altirra.watch.0") isSelectable] && ![(NSTextField *)f.View(@"altirra.watch.0") isEditable]);
		NSView *hud=reinterpret_cast<NSView *>(f.renderer->GetView());
		NSView *watch=f.View(@"altirra.watch.0");
		AT_PORTABLE_TEST_ASSERT(context,[hud hitTest:NSMakePoint(NSMidX(watch.frame),NSMidY(watch.frame))]==watch);
		NSView *info=f.View(@"altirra.info");
		AT_PORTABLE_TEST_ASSERT(context,!info.isHidden&&[hud hitTest:NSMakePoint(NSMidX(info.frame),NSMidY(info.frame))]==nil);
		f.renderer->ClearWatchedValue(0); f.renderer->SetWatchedValue(7,3,IATUIRenderer::WatchFormat::None); f.renderer->Refresh();
		AT_PORTABLE_TEST_ASSERT(context,[f.View(@"altirra.watch.0") isHidden] && [f.View(@"altirra.watch.7") isHidden]);
		f.renderer->SetHoverTip(20,20,L"Atari display"); f.renderer->SetHoverTip(0,0,nullptr);
	}
	return true;
}
bool ATTestAltirraUIRenderMacLayout(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create()); unsigned notifications=0;
		vdfunction<void()> changed=[&] { ++notifications; }; f.renderer->AddIndicatorSafeHeightChangedHandler(&changed);
		AT_PORTABLE_TEST_ASSERT(context,f.renderer->GetIndicatorSafeHeight()==0);
		f.renderer->SetStatusMessage(L"Disk is ready"); f.renderer->SetIDEActivity(false,123); f.renderer->SetDiskMotorActivity(0,true); f.renderer->Update();
		AT_PORTABLE_TEST_ASSERT(context,f.renderer->GetIndicatorSafeHeight()==80 && notifications==1 && f.renderer->GetStatusWindow().GetStatus().GetSnapshot().disks[0].visible);
		f.renderer->SetPadInputEnabled(true); const auto pad=f.renderer->GetPadArea();
		AT_PORTABLE_TEST_ASSERT(context,pad.width()==240 && pad.height()==120);
		f.renderer->SetVisible(false); AT_PORTABLE_TEST_ASSERT(context,f.renderer->GetIndicatorSafeHeight()==0 && f.renderer->GetPadArea().empty());
		f.renderer->SetVisible(true); f.renderer->BeginCustomization(); NSWindow *panel=nil;
		for(NSWindow *w in NSApp.windows) if([w.title isEqualToString:@"Indicator layout"]) panel=w;
		AT_PORTABLE_TEST_ASSERT(context,panel!=nil);
		NSSlider *slider=(NSSlider *)Find(panel.contentView,@"altirra.custom.statusHeight"); slider.doubleValue=120; [slider sendAction:slider.action to:slider.target];
		AT_PORTABLE_TEST_ASSERT(context,f.renderer->GetIndicatorSafeHeight()==120);
		[panel close]; f.renderer->RemoveIndicatorSafeHeightChangedHandler(&changed); f.renderer->Destroy(); f.renderer->Destroy();
		AT_PORTABLE_TEST_ASSERT(context,!f.renderer->GetView() && !f.renderer->GetStatusWindow().IsValid());
	}
	return true;
}
bool ATTestAltirraUIRenderMacCloseDuringUpdate(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create());
		NSTextField *label=[(NSTextField *)f.View(@"altirra.watch.0") retain]; ATHUDCloseObserver *observer=[[ATHUDCloseObserver alloc] init]; observer->renderer=f.renderer;
		[label addObserver:observer forKeyPath:@"stringValue" options:0 context:nullptr]; f.renderer->SetWatchedValue(0,42,IATUIRenderer::WatchFormat::Dec); f.renderer->Refresh();
		[label removeObserver:observer forKeyPath:@"stringValue"]; [label release]; [observer release];
		AT_PORTABLE_TEST_ASSERT(context,!f.renderer->GetView());
	}
	return true;
}
