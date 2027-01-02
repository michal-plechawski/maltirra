// Headless macOS display filtering, cached presentation, and capture coverage.

#include <memory>
#include <algorithm>
#include <cmath>
#include <iterator>
#include <at/attest/portabletest.h>
#include <vd2/Kasumi/pixmaputils.h>
#include <vd2/Kasumi/resample.h>
#include <vd2/VDDisplay/compositor.h>
#include <vd2/VDDisplay/renderer.h>
#include <vd2/VDDisplay/display_macos.h>

namespace {
struct DestroyFilteringDisplay {
	void operator()(IVDVideoDisplay *display) const { if (display) display->Destroy(); }
};

class FilteringCompositor final : public vdrefcounted<IVDDisplayCompositor> {
public:
	void AttachCompositor(IVDDisplayCompositionEngine& engine) override { mpEngine=&engine; }
	void DetachCompositor() override { mpEngine=nullptr; }
	void PreComposite(const VDDisplayCompositeInfo& info) override { mInfo=info; }
	void Composite(IVDDisplayRenderer& renderer,const VDDisplayCompositeInfo&) override {
		renderer.SetColorRGB(0x00A040E0);
		renderer.FillRect(0,0,2,1);
	}
	IVDDisplayCompositionEngine *mpEngine=nullptr;
	VDDisplayCompositeInfo mInfo {};
};
}

bool ATTestVDDisplayFilteringMac(ATPortableTestContext& context) {
	uint32 pixels[] = {
		0x00001020, 0x00F01020, 0x0020E040, 0x00F0D020,
		0x00F000D0, 0x0010E0D0, 0x00E03090, 0x002020F0,
		0x0030F010, 0x00D0A010, 0x001050F0, 0x00F07030,
		0x00E0E0E0, 0x00201010, 0x00A0F0B0, 0x0000A080
	};
	uint32 originalPixels[16];
	std::copy(std::begin(pixels),std::end(pixels),std::begin(originalPixels));
	VDPixmap source {};
	source.data=pixels; source.w=4; source.h=4; source.pitch=4*sizeof(uint32); source.format=nsVDPixmap::kPixFormat_XRGB8888;
	VDPixmap original=source; original.data=originalPixels;
	std::unique_ptr<IVDVideoDisplay,DestroyFilteringDisplay> display(VDCreateVideoDisplayMac(nullptr,9,7));
	AT_PORTABLE_TEST_ASSERT(context,display!=nullptr);
	display->SetFilterMode(IVDVideoDisplay::kFilterBilinear);
	display->SetPixelSharpness(1.0f,1.0f);
	display->SetDestRectF(nullptr,0x00112233);
	AT_PORTABLE_TEST_ASSERT(context,display->SetSource(true,source,false));
	display->Cache();
	for(uint32& pixel:pixels) pixel=0x00000000;
	VDPixmapBuffer capture;
	auto request=[&] {
		bool called=false;
		display->RequestCapture([&](const VDPixmap *px) { called=true; if(px) capture.assign(*px); });
		return called && capture.data && capture.w==9 && capture.h==7;
	};
	AT_PORTABLE_TEST_ASSERT(context,request());
	VDPixmapBuffer bilinear; bilinear.assign(capture);

	// Filter changes rebuild the paused frame from its owned snapshot, not the
	// producer memory changed above. Cubic output matches Kasumi's resampler.
	display->SetFilterMode(IVDVideoDisplay::kFilterBicubic);
	AT_PORTABLE_TEST_ASSERT(context,request());
	VDPixmapBuffer cubic; cubic.assign(capture);
	VDPixmapBuffer expectedCubic(9,7,nsVDPixmap::kPixFormat_XRGB8888);
	AT_PORTABLE_TEST_ASSERT(context,VDPixmapResample(expectedCubic,original,IVDPixmapResampler::kFilterCubic));
	bool cubicDiffers=false;
	for(int y=0;y<7;++y) for(int x=0;x<9;++x) {
		const uint32 actual=cubic.GetPixelRow<uint32>(y)[x]&0x00FFFFFF;
		const uint32 expected=expectedCubic.GetPixelRow<uint32>(y)[x]&0x00FFFFFF;
		AT_PORTABLE_TEST_ASSERT(context,actual==expected);
		if(actual!=(bilinear.GetPixelRow<uint32>(y)[x]&0x00FFFFFF)) cubicDiffers=true;
	}
	AT_PORTABLE_TEST_ASSERT(context,cubicDiffers);

	// Sharp linear factors are effective for bilinear mode and 1.0 restores the
	// original CoreGraphics bilinear pixels exactly.
	display->SetFilterMode(IVDVideoDisplay::kFilterBilinear);
	display->SetPixelSharpness(2.0f,1.75f);
	AT_PORTABLE_TEST_ASSERT(context,request());
	VDPixmapBuffer sharp; sharp.assign(capture);
	bool sharpDiffers=false;
	for(int y=0;y<7;++y) for(int x=0;x<9;++x)
		if((sharp.GetPixelRow<uint32>(y)[x]&0x00FFFFFF)!=(bilinear.GetPixelRow<uint32>(y)[x]&0x00FFFFFF)) sharpDiffers=true;
	AT_PORTABLE_TEST_ASSERT(context,sharpDiffers);
	VDPixmapBuffer expectedSharp(9,7,nsVDPixmap::kPixFormat_XRGB8888);
	std::unique_ptr<IVDPixmapResampler> sharpReference(VDCreatePixmapResampler());
	sharpReference->SetFilters(IVDPixmapResampler::kFilterSharpLinear,IVDPixmapResampler::kFilterSharpLinear,false);
	sharpReference->SetSharpnessFactors(2.0f,1.75f);
	AT_PORTABLE_TEST_ASSERT(context,sharpReference->Init(9,7,nsVDPixmap::kPixFormat_XRGB8888,4,4,original.format));
	sharpReference->Process(expectedSharp,original);
	for(int y=0;y<7;++y) for(int x=0;x<9;++x)
		AT_PORTABLE_TEST_ASSERT(context,(sharp.GetPixelRow<uint32>(y)[x]&0x00FFFFFF)==(expectedSharp.GetPixelRow<uint32>(y)[x]&0x00FFFFFF));
	display->SetPixelSharpness(1.0f,1.0f);
	AT_PORTABLE_TEST_ASSERT(context,request());
	for(int y=0;y<7;++y) for(int x=0;x<9;++x)
		AT_PORTABLE_TEST_ASSERT(context,(capture.GetPixelRow<uint32>(y)[x]&0x00FFFFFF)==(bilinear.GetPixelRow<uint32>(y)[x]&0x00FFFFFF));

	// Invalid sharpness inputs are normalized safely; empty crop renders only
	// the configured border. Fractional/offscreen layout keeps its clipping.
	display->SetPixelSharpness(std::numeric_limits<float>::quiet_NaN(),-3.0f);
	AT_PORTABLE_TEST_ASSERT(context,request());
	for(int y=0;y<7;++y) for(int x=0;x<9;++x)
		AT_PORTABLE_TEST_ASSERT(context,(capture.GetPixelRow<uint32>(y)[x]&0x00FFFFFF)==(bilinear.GetPixelRow<uint32>(y)[x]&0x00FFFFFF));
	display->SetFilterMode(IVDVideoDisplay::kFilterBicubic);
	const vdrect32 crop(1,1,4,4);
	display->SetSourceSubrect(&crop);
	const vdrect32f dest(-1.25f,1.5f,6.75f,6.5f);
	display->SetDestRectF(&dest,0x00112233);
	AT_PORTABLE_TEST_ASSERT(context,request());
	AT_PORTABLE_TEST_ASSERT(context,(capture.GetPixelRow<uint32>(0)[0]&0x00FFFFFF)==0x00112233);
	AT_PORTABLE_TEST_ASSERT(context,(capture.GetPixelRow<uint32>(3)[8]&0x00FFFFFF)==0x00112233);
	AT_PORTABLE_TEST_ASSERT(context,(capture.GetPixelRow<uint32>(3)[0]&0x00FFFFFF)!=0x00112233);
	const vdrect32 emptyCrop(20,20,24,24);
	display->SetSourceSubrect(&emptyCrop);
	AT_PORTABLE_TEST_ASSERT(context,request());
	for(int y=0;y<7;++y) for(int x=0;x<9;++x)
		AT_PORTABLE_TEST_ASSERT(context,(capture.GetPixelRow<uint32>(y)[x]&0x00FFFFFF)==0x00112233);

	// Inverted rectangles are empty, consistently with the CoreGraphics path.
	display->SetSourceSubrect(nullptr);
	const vdrect32f invertedDest(6,1,2,6);
	display->SetDestRectF(&invertedDest,0x00112233);
	AT_PORTABLE_TEST_ASSERT(context,request());
	for(int y=0;y<7;++y) for(int x=0;x<9;++x)
		AT_PORTABLE_TEST_ASSERT(context,(capture.GetPixelRow<uint32>(y)[x]&0x00FFFFFF)==0x00112233);

	// The compositor remains after resampling and captures contain its overlay.
	vdrefptr<FilteringCompositor> compositor(new FilteringCompositor);
	display->SetSourceSubrect(nullptr);
	display->SetDestRectF(nullptr,0x00112233);
	display->SetFilterMode(IVDVideoDisplay::kFilterBicubic);
	display->SetCompositor(compositor);
	AT_PORTABLE_TEST_ASSERT(context,request());
	AT_PORTABLE_TEST_ASSERT(context,compositor->mInfo.mWidth==9 && compositor->mInfo.mHeight==7);
	AT_PORTABLE_TEST_ASSERT(context,(capture.GetPixelRow<uint32>(0)[0]&0x00FFFFFF)==0x00A040E0);
	AT_PORTABLE_TEST_ASSERT(context,(capture.GetPixelRow<uint32>(0)[8]&0x00FFFFFF)==(expectedCubic.GetPixelRow<uint32>(0)[8]&0x00FFFFFF));
	return true;
}
