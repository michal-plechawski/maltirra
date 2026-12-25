// Full production machine: firmware/6502 -> ANTIC DMA -> GTIA -> native AppKit.
#import <AppKit/AppKit.h>
#include <at/attest/portabletest.h>
#include <at/atnativeui/uinativewindow.h>
#include <vd2/Kasumi/pixmaputils.h>
#include <vd2/VDDisplay/display_macos.h>
#include <vd2/VDDisplay/displayview_macos.h>
#include <cstdlib>
#include "../../../../ATTest/source/simulatorportablefixture.h"

namespace {
struct ViewDeleter { void operator()(__VDGUIHandle *v) const { if(v) VDDestroyDisplayViewMac(v); } };
struct DisplayDeleter { void operator()(IVDVideoDisplay *d) const { if(d) d->Destroy(); } };
struct NativeMachine {
	ATSimulatorTest::Machine machine;
	vdrefptr<ATUINativeWindow> window=vdmakerefptr(new ATUINativeWindow);
	std::unique_ptr<__VDGUIHandle,ViewDeleter> view;
	std::unique_ptr<IVDVideoDisplay,DisplayDeleter> display;
	~NativeMachine() {
		machine.pump={}; machine.sim->GetGTIA().SetVideoOutput(nullptr);
		display.reset(); view.reset(); window->Destroy();
	}
	bool Create() {
		if(!window->CreateWindow({50,50,530,350},L"Altirra - full Atari XL machine",false)) return false;
		view.reset(VDCreateDisplayViewMac()); if(!view) return false;
		NSView *native=reinterpret_cast<NSView *>(view.get()); [native setFrame:NSMakeRect(0,0,456,262)];
		[reinterpret_cast<NSView *>(window->GetClientViewHandle()) addSubview:native];
		display.reset(VDCreateVideoDisplayMac(view.get())); if(!display) return false;
		display->SetFilterMode(IVDVideoDisplay::kFilterPoint);
		auto& gtia=machine.sim->GetGTIA(); gtia.SetColorSettings(gtia.GetDefaultColorSettings()); gtia.SetArtifactingMode(ATArtifactMode::None);
		gtia.SetVideoOutput(display.get());
		machine.pump=[this] { display->Update(0); CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false); };
		return true;
	}
};
}
bool ATTestAltirraSimulatorMacBootFrame(ATPortableTestContext& context) {
	@autoreleasepool {
		NativeMachine f; AT_PORTABLE_TEST_ASSERT(context,f.Create());
		AT_PORTABLE_TEST_ASSERT(context,f.machine.BootReady() && f.machine.Frames(3));
		AT_PORTABLE_TEST_ASSERT(context,f.machine.Screen().find("Altirra 8K BASIC")!=std::string::npos);
		auto& gtia=f.machine.sim->GetGTIA();
		VDPixmapBuffer rawStorage; VDPixmap raw {}; float par=0;
		AT_PORTABLE_TEST_ASSERT(context,gtia.GetLastFrameBufferRaw(rawStorage,raw,par) && raw.data && raw.w>200 && raw.h>100);
		const uint32 foreground=gtia.GetPlayfieldColorPF2H()&0xffffff,background=gtia.GetPlayfieldColor24(2)&0xffffff;
		AT_PORTABLE_TEST_ASSERT(context,foreground!=background);
		VDPixmapBuffer capture; f.display->Update(0);
		f.display->RequestCapture([&](const VDPixmap *px) { if(px) capture.assign(*px); });
		for(unsigned i=0;i<100 && !capture.data;++i) CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.01,false);
		AT_PORTABLE_TEST_ASSERT(context,capture.data && capture.format==nsVDPixmap::kPixFormat_XRGB8888);
		uint32 textPixels=0,backgroundPixels=0;
		for(int y=0;y<capture.h;++y) for(int x=0;x<capture.w;++x) {
			const uint32 rgb=capture.GetPixelRow<uint32>(y)[x]&0xffffff;
			textPixels+=rgb==foreground; backgroundPixels+=rgb==background;
		}
		AT_PORTABLE_TEST_ASSERT(context,textPixels>100 && backgroundPixels>1000);
		if(const char *path=std::getenv("ALTIRRA_SIMULATOR_SNAPSHOT")) {
			NSView *view=reinterpret_cast<NSView *>(f.view.get()); NSBitmapImageRep *image=[view bitmapImageRepForCachingDisplayInRect:view.bounds]; [view cacheDisplayInRect:view.bounds toBitmapImageRep:image];
			AT_PORTABLE_TEST_ASSERT(context,[[image representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:[NSString stringWithUTF8String:path] atomically:YES]);
		}
		// Live CPU-driven frames continue through the same native display.
		AT_PORTABLE_TEST_ASSERT(context,f.machine.Frames(3));
	}
	return true;
}
