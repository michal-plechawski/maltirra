// Production 1090 Pal1 output -> native AppKit view -> captured/drawn pixels.
#import <AppKit/AppKit.h>
#include <at/atnativeui/uinativewindow.h>
#include <vd2/VDDisplay/display_macos.h>
#include <vd2/VDDisplay/displayview_macos.h>
#include "video1090portablefixture.h"

namespace {
	struct WindowGuard {
		vdrefptr<ATUINativeWindow> window {new ATUINativeWindow};
		~WindowGuard() { window->Destroy(); }
	};
	struct ViewDeleter { void operator()(__VDGUIHandle *v) const { VDDestroyDisplayViewMac(v); } };
	struct DisplayDeleter { void operator()(IVDVideoDisplay *d) const { if(d) d->Destroy(); } };
}

bool ATTestAltirraVideo1090Mac(ATPortableTestContext& context) {
	@autoreleasepool {
		auto f=std::make_unique<Video1090Portable::Machine>(); f->Configure(); f->Bank(0x4000);
		for(unsigned i=0;i<2048;++i) f->VRAM(uint16(i),uint8(i*7+i/80));
		f->Base(0x7F0);
		WindowGuard guard;
		AT_PORTABLE_TEST_ASSERT(context, guard.window->CreateWindow({50,50,750,300},L"Atari 1090"));
		std::unique_ptr<__VDGUIHandle,ViewDeleter> handle(VDCreateDisplayViewMac());
		AT_PORTABLE_TEST_ASSERT(context, handle!=nullptr);
		NSView *view=reinterpret_cast<NSView *>(handle.get());
		[view setFrame:NSMakeRect(0,0,640,192)];
		[reinterpret_cast<NSView *>(guard.window->GetClientViewHandle()) addSubview:view];
		std::unique_ptr<IVDVideoDisplay,DisplayDeleter> display(VDCreateVideoDisplayMac(handle.get()));
		AT_PORTABLE_TEST_ASSERT(context, display!=nullptr);
		display->SetFilterMode(IVDVideoDisplay::kFilterPoint);
		IATDeviceVideoOutput *output=f->video.GetOutputByName("1090");
		AT_PORTABLE_TEST_ASSERT(context, output==f->device.get());
		for(bool changed:{false,true}) {
			if(changed) f->VRAM(0x7F0,uint8((0x7F0*7+0x7F0/80)^0x80));
			output->UpdateFrame(); const auto& source=output->GetFrameBuffer();
			AT_PORTABLE_TEST_ASSERT(context, display->SetSource(true,source,true));
			VDPixmapBuffer capture;
			display->RequestCapture([&](const VDPixmap *p) { if(p) capture.assign(*p); });
			const auto info=VDDisplayViewGetOutputInfoMac(handle.get());
			AT_PORTABLE_TEST_ASSERT(context, capture.w==info.mWidth && capture.h==info.mHeight && capture.w>=640 && capture.h>=192 && capture.w%640==0 && capture.h%192==0);
			for(int y=0;y<capture.h;++y) for(int x=0;x<capture.w;++x) {
				const unsigned sx=unsigned(x/(capture.w/640)),sy=unsigned(y/(capture.h/192));
				const uint8 bits=source.GetPixelRow<uint8>(int(sy))[sx/8];
				const uint32 expected=(bits&(0x80>>(sx%8))) ? 0xFFFFFF : 0;
				AT_PORTABLE_TEST_ASSERT(context, (capture.GetPixelRow<uint32>(y)[x]&0xFFFFFF)==expected);
			}
			VDPixmapBuffer drawn(capture.w,capture.h,nsVDPixmap::kPixFormat_XRGB8888);
			CGColorSpaceRef space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
			CGContextRef cg=CGBitmapContextCreate(drawn.data,drawn.w,drawn.h,8,drawn.pitch,space,
				(CGBitmapInfo)((uint32)kCGBitmapByteOrder32Little|(uint32)kCGImageAlphaNoneSkipFirst));
			CGColorSpaceRelease(space);
			AT_PORTABLE_TEST_ASSERT(context, cg!=nullptr);
			CGContextTranslateCTM(cg,0,drawn.h); CGContextScaleCTM(cg,info.mScaleX,-info.mScaleY);
			[NSGraphicsContext saveGraphicsState];
			[NSGraphicsContext setCurrentContext:[NSGraphicsContext graphicsContextWithCGContext:cg flipped:YES]];
			[view drawRect:[view bounds]];
			[NSGraphicsContext restoreGraphicsState]; CGContextRelease(cg);
			for(int y=0;y<capture.h;++y) for(int x=0;x<capture.w;++x)
				AT_PORTABLE_TEST_ASSERT(context, (drawn.GetPixelRow<uint32>(y)[x]&0xFFFFFF)==(capture.GetPixelRow<uint32>(y)[x]&0xFFFFFF));
		}
	}
	return true;
}
