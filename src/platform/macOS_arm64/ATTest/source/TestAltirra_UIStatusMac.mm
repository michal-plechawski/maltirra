#import <AppKit/AppKit.h>
#include <at/attest/portabletest.h>
#include <uistatus_macos.h>
#include <chrono>
#include <cstdlib>
#include <thread>
#include <vector>

namespace {
NSView *Find(NSView *view,NSString *identifier) {
	if([[view identifier] isEqualToString:identifier]) return view;
	for(NSView *child in [view subviews]) if(auto *found=Find(child,identifier)) return found;
	return nil;
}
NSTextField *Field(ATUIStatusWindowMac& window,NSString *identifier) { return (NSTextField *)Find(reinterpret_cast<NSView *>(window.GetClientViewHandle()),identifier); }
struct Scope {
	vdrefptr<ATUIStatusWindowMac> window;
	~Scope() { if(window) window->Destroy(); }
};
std::vector<uint8> Render(NSView *view) {
	NSBitmapImageRep *image=[view bitmapImageRepForCachingDisplayInRect:[view bounds]];
	[view cacheDisplayInRect:[view bounds] toBitmapImageRep:image];
	return std::vector<uint8>([image bitmapData],[image bitmapData]+[image bytesPerRow]*[image pixelsHigh]);
}
}
@interface ATStatusCloseObserver : NSObject { @public ATUIStatusWindowMac *window; }
@end
@implementation ATStatusCloseObserver
-(void)observeValueForKeyPath:(NSString *)keyPath ofObject:(id)object change:(NSDictionary *)change context:(void *)context { if(window) window->Destroy(); }
@end

bool ATTestAltirraUIStatusMacControls(ATPortableTestContext& context) {
	@autoreleasepool {
		Scope scope{ATCreateStatusWindowMac()}; auto& window=*scope.window;
		AT_PORTABLE_TEST_ASSERT(context,window.CreateWindow({100,100,900,450},L"Altirra Device Status",false));
		auto& model=window.GetStatus(); model.SetStatusCounter(0,720); model.SetDiskMotorActivity(0,true); model.SetStatusFlags(1); model.SetIDEActivity(true,12345); model.SetCassetteIndicatorVisible(true); model.SetCassettePosition(10,100,true,false); model.SetRecordingPosition(61,2*1048576,false); model.SetStatusMessage(L"Za\u017c\u00f3\u0142\u0107 \U0001F3AE"); model.ReportError(1,L"Disk error"); window.Update();
		AT_PORTABLE_TEST_ASSERT(context,[[Field(window,@"altirra.disk.0") stringValue] isEqualToString:@"D1: 720"] && ![Field(window,@"altirra.disk.0") isHidden]);
		AT_PORTABLE_TEST_ASSERT(context,[[Field(window,@"altirra.ide") stringValue] isEqualToString:@"W12345"] && [[Field(window,@"altirra.cassette") stringValue] isEqualToString:@"00:00:10 [10%] T-REC"]);
		AT_PORTABLE_TEST_ASSERT(context,[[Field(window,@"altirra.recording") stringValue] isEqualToString:@"R00:01:01 (2.0M)"] && [[Field(window,@"altirra.message") stringValue] isEqualToString:@"Zażółć 🎮"] && [[Field(window,@"altirra.error.0") stringValue] isEqualToString:@"Disk error"]);
		AT_PORTABLE_TEST_ASSERT(context,![Field(window,@"altirra.message") isEditable] && [Field(window,@"altirra.message") isSelectable] && [[Field(window,@"altirra.disk.0") font] isFixedPitch]);
		NSWindow *native=reinterpret_cast<NSWindow *>(window.GetWindowHandle()); [native setContentSize:NSMakeSize(260,180)];
		NSView *host=reinterpret_cast<NSView *>(window.GetClientViewHandle()); NSScrollView *scroll=(NSScrollView *)[[host subviews] firstObject];
		AT_PORTABLE_TEST_ASSERT(context,NSEqualSizes([scroll frame].size,[host bounds].size) && [[scroll documentView] frame].size.height>100);
		if(const char *path=std::getenv("ALTIRRA_UISTATUS_SNAPSHOT")) {
			NSBitmapImageRep *image=[host bitmapImageRepForCachingDisplayInRect:[host bounds]]; [host cacheDisplayInRect:[host bounds] toBitmapImageRep:image];
			AT_PORTABLE_TEST_ASSERT(context,[[image representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:[NSString stringWithUTF8String:path] atomically:YES]);
		}
		window.Destroy(); window.Destroy(); AT_PORTABLE_TEST_ASSERT(context,!window.IsValid());
		AT_PORTABLE_TEST_ASSERT(context,window.CreateWindow({100,100,600,300},L"Reopened status",false)); window.Refresh();
		AT_PORTABLE_TEST_ASSERT(context,[[Field(window,@"altirra.disk.0") stringValue] isEqualToString:@"D1: 720"]);
	}
	return true;
}
bool ATTestAltirraUIStatusMacTimer(ATPortableTestContext& context) {
	@autoreleasepool {
		uint32 now=0; Scope scope{ATCreateStatusWindowMac([&] { return now; })}; auto& window=*scope.window;
		AT_PORTABLE_TEST_ASSERT(context,window.CreateWindow({100,100,700,300},L"Timed status",false));
		window.GetStatus().PulseStatusFlags(1); window.GetStatus().SetStatusMessage(L"temporary"); window.GetStatus().ReportError(1,L"temporary error"); window.Refresh(); now=8000;
		const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(2);
		while(![Field(window,@"altirra.message") isHidden] && std::chrono::steady_clock::now()<deadline) { ATPortableTestPumpMessages(); std::this_thread::sleep_for(std::chrono::milliseconds(10)); }
		AT_PORTABLE_TEST_ASSERT(context,[Field(window,@"altirra.message") isHidden] && [Field(window,@"altirra.error.0") isHidden] && ![Field(window,@"altirra.disk.0") isHidden]);
		window.Update(); AT_PORTABLE_TEST_ASSERT(context,![Field(window,@"altirra.disk.0") isHidden]); window.Update(); AT_PORTABLE_TEST_ASSERT(context,[Field(window,@"altirra.disk.0") isHidden]);
	}
	return true;
}
bool ATTestAltirraUIStatusMacSegments(ATPortableTestContext& context) {
	@autoreleasepool {
		Scope scope{ATCreateStatusWindowMac()}; auto& window=*scope.window; AT_PORTABLE_TEST_ASSERT(context,window.CreateWindow({100,100,700,300},L"LED segments",false));
		NSView *segments=Find(reinterpret_cast<NSView *>(window.GetClientViewHandle()),@"altirra.segments.0");
		window.GetStatus().SetDiskLEDState(0,0); window.Refresh(); const auto blank=Render(segments);
		AT_PORTABLE_TEST_ASSERT(context,[[Field(window,@"altirra.disk.0") stringValue] isEqualToString:@"D1"]);
		for(unsigned bit=0;bit<7;++bit) for(unsigned digit=0;digit<2;++digit) {
			window.GetStatus().SetDiskLEDState(0,1U<<(bit+digit*8)); window.Refresh(); AT_PORTABLE_TEST_ASSERT(context,Render(segments)!=blank);
		}
		window.GetStatus().SetDiskLEDState(0,-1); window.Refresh(); AT_PORTABLE_TEST_ASSERT(context,[segments isHidden]);
	}
	return true;
}
bool ATTestAltirraUIStatusMacChild(ATPortableTestContext& context) {
	@autoreleasepool {
		Scope host{ATCreateStatusWindowMac()},child{ATCreateStatusWindowMac()};
		AT_PORTABLE_TEST_ASSERT(context,host.window->CreateWindow({100,100,700,400},L"Host",false));
		AT_PORTABLE_TEST_ASSERT(context,child.window->CreateChild(host.window->GetClientViewHandle(),42,10,20,400,180,true));
		child.window->GetStatus().SetIDEActivity(false,77); child.window->Refresh(); AT_PORTABLE_TEST_ASSERT(context,[[Field(*child.window,@"altirra.ide") stringValue] isEqualToString:@"R77"]);
		host.window->Destroy(); AT_PORTABLE_TEST_ASSERT(context,!child.window->IsValid());
	}
	return true;
}
bool ATTestAltirraUIStatusMacCloseDuringUpdate(ATPortableTestContext& context) {
	@autoreleasepool {
		Scope scope{ATCreateStatusWindowMac()}; auto& window=*scope.window; AT_PORTABLE_TEST_ASSERT(context,window.CreateWindow({100,100,700,300},L"Closing status",false));
		NSTextField *label=[Field(window,@"altirra.disk.0") retain]; ATStatusCloseObserver *observer=[[ATStatusCloseObserver alloc] init]; observer->window=&window;
		[label addObserver:observer forKeyPath:@"stringValue" options:0 context:nullptr]; window.GetStatus().SetStatusFlags(1); window.GetStatus().SetStatusCounter(0,720); window.Refresh();
		[label removeObserver:observer forKeyPath:@"stringValue"]; [label release]; [observer release];
		AT_PORTABLE_TEST_ASSERT(context,!window.IsValid());
	}
	return true;
}
bool ATTestAltirraUIStatusMacReleaseDuringClock(ATPortableTestContext& context) {
	@autoreleasepool {
		bool close=false; vdrefptr<ATUIStatusWindowMac> window;
		window=ATCreateStatusWindowMac([&] { if(close) { close=false; window->Destroy(); window=nullptr; } return uint32(0); });
		AT_PORTABLE_TEST_ASSERT(context,window->CreateWindow({100,100,700,300},L"Closing clock",false));
		close=true; window->Update(); AT_PORTABLE_TEST_ASSERT(context,!window);
	}
	return true;
}
