#include "videobit3portablefixture.h"
#include <limits>
using namespace VideoBit3Portable;

bool ATTestAltirraVideoBit3Layout(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>(); f->Configure(); const auto& p = f->Frame(); const auto& v = f->device->GetVideoInfo();
	AT_PORTABLE_TEST_ASSERT(context, p.w == 640 && p.h == 240 && p.pitch == 80 && p.format == nsVDPixmap::kPixFormat_Pal1 && p.palette[0] == 0 && p.palette[1] == 0xFFFFFF);
	AT_PORTABLE_TEST_ASSERT(context, v.mTextColumns == 80 && v.mTextRows == 24 && v.mDisplayArea == vdrect32(0,0,640,240) && v.mPixelAspectRatio == double(6.0f/14.0f) && !v.mbSignalPassThrough && !v.mbForceExactPixels);
	return true;
}

bool ATTestAltirraVideoBit3Glyphs(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>(); f->Configure();
	for(unsigned i = 0; i < 2048; ++i) f->VRAM(uint16(i), uint8(i));
	const auto& p = f->Frame();
	for(unsigned y = 0; y < 240; ++y) for(unsigned x = 0; x < 80; ++x) {
		const uint8 code = uint8((y/10)*80+x);
		AT_PORTABLE_TEST_ASSERT(context, p.GetPixelRow<uint8>(int(y))[x] == f->Expected(code, y%10));
	}
	return true;
}

bool ATTestAltirraVideoBit3ScrollWrap(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>(); f->Configure();
	for(unsigned i = 0; i < 2048; ++i) f->VRAM(uint16(i), uint8(i*7+i/80));
	for(uint16 base : {0x7F0, 0x7FF, 0x3FF0}) {
		f->Base(base); const auto& p = f->Frame();
		for(unsigned y = 0; y < 240; ++y) for(unsigned x = 0; x < 80; ++x) {
			const unsigned address = (base+(y/10)*80+x)&0x7FF;
			AT_PORTABLE_TEST_ASSERT(context, p.GetPixelRow<uint8>(int(y))[x] == f->Expected(uint8(address*7+address/80), y%10));
		}
	}
	return true;
}

bool ATTestAltirraVideoBit3CharsetReload(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>(); f->Configure(); f->VRAM(0,3); f->VRAM(1,0x83);
	const uint8 before = f->FrameByte(0,4); const uint32 counter = f->device->GetVideoInfo().mFrameBufferChangeCount;
	f->charset[3*16+4] ^= 0xFF; AT_PORTABLE_TEST_ASSERT(context, f->Reload());
	AT_PORTABLE_TEST_ASSERT(context, f->FrameByte(0,4) == uint8(~before) && f->FrameByte(1,4) == before && f->device->GetVideoInfo().mFrameBufferChangeCount == counter+1);
	AT_PORTABLE_TEST_ASSERT(context, !f->Reload()); f->Frame();
	AT_PORTABLE_TEST_ASSERT(context, f->device->GetVideoInfo().mFrameBufferChangeCount == counter+1);
	return true;
}

bool ATTestAltirraVideoBit3BlankCharset(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>(true); f->Configure(); f->VRAM(0,0); f->VRAM(1,0x80);
	const auto& p = f->Frame();
	for(unsigned row = 0; row < 10; ++row) AT_PORTABLE_TEST_ASSERT(context, p.GetPixelRow<uint8>(int(row))[0] == 0 && p.GetPixelRow<uint8>(int(row))[1] == 0xFF);
	return true;
}

bool ATTestAltirraVideoBit3Blanking(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>(true); f->Configure(); f->VRAM(0,0x80);
	AT_PORTABLE_TEST_ASSERT(context, f->FrameByte(0,0) == 0xFF);
	f->Control(0x10); const auto& blank = f->Frame();
	AT_PORTABLE_TEST_ASSERT(context, !f->device->GetVideoInfo().mbSignalPassThrough);
	for(int y = 0; y < blank.h; ++y) for(int x = 0; x < (blank.w+7)/8; ++x) AT_PORTABLE_TEST_ASSERT(context, !blank.GetPixelRow<uint8>(y)[x]);
	const uint32 changes = f->device->GetVideoInfo().mFrameBufferChangeCount;
	f->Control(0x10); f->Frame();
	AT_PORTABLE_TEST_ASSERT(context, f->device->GetVideoInfo().mFrameBufferChangeCount == changes);
	f->Control(0x18); AT_PORTABLE_TEST_ASSERT(context, f->FrameByte(0,0) == 0xFF);
	f->Control(0x08); AT_PORTABLE_TEST_ASSERT(context, f->device->GetVideoInfo().mbSignalPassThrough && f->FrameByte(0,0) == 0xFF);
	return true;
}

bool ATTestAltirraVideoBit3Invalidation(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>(); f->Configure(); f->VRAM(0,0x12); f->Frame();
	const uint32 before = f->device->GetVideoInfo().mFrameBufferChangeCount;
	f->VRAM(0,0x12); f->Frame(); AT_PORTABLE_TEST_ASSERT(context, f->device->GetVideoInfo().mFrameBufferChangeCount == before);
	f->VRAM(0,0x13); f->Frame(); AT_PORTABLE_TEST_ASSERT(context, f->device->GetVideoInfo().mFrameBufferChangeCount == before+1);
	f->Base(1); f->Frame(); AT_PORTABLE_TEST_ASSERT(context, f->device->GetVideoInfo().mFrameBufferChangeCount == before+2);
	f->Reg(1,79); f->Frame(); AT_PORTABLE_TEST_ASSERT(context, f->device->GetVideoInfo().mFrameBufferChangeCount == before+3 && f->device->GetVideoInfo().mTextColumns == 79 && f->Frame().w == 632);
	return true;
}

bool ATTestAltirraVideoBit3Cursor(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>(); f->Configure(); f->VRAM(0,0x12); f->Cursor(0,2,4);
	const auto& p = f->Frame();
	for(unsigned row = 0; row < 10; ++row) {
		const uint8 glyph = f->Expected(0x12,row);
		AT_PORTABLE_TEST_ASSERT(context, p.GetPixelRow<uint8>(int(row))[0] == uint8(row >= 2 && row <= 4 ? ~glyph : glyph));
	}
	f->Cursor(0,0x22,4); const auto& off = f->Frame();
	for(unsigned row = 0; row < 10; ++row) AT_PORTABLE_TEST_ASSERT(context, off.GetPixelRow<uint8>(int(row))[0] == f->Expected(0x12,row));
	return true;
}

bool ATTestAltirraVideoBit3CursorWrap(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>(); f->Configure(); f->Base(0x3FF0); f->VRAM(0x41,0x23);
	// Cursor address wraps at 14 bits; display RAM decodes only eleven bits.
	f->Cursor(0x41,1,3); const auto& p = f->Frame();
	for(unsigned row = 0; row < 10; ++row) {
		const uint8 glyph = f->Expected(0x23,row);
		AT_PORTABLE_TEST_ASSERT(context, p.GetPixelRow<uint8>(int(10+row))[1] == uint8(row >= 1 && row <= 3 ? ~glyph : glyph));
	}
	f->Cursor(0x3FF0+1920,0,9); f->Frame();
	AT_PORTABLE_TEST_ASSERT(context, f->FrameByte(1,11) == f->Expected(0x23,1));
	return true;
}

bool ATTestAltirraVideoBit3Text(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>(); f->Configure();
	for(unsigned i = 0; i < 2048; ++i) f->VRAM(uint16(i),uint8(i));
	f->Base(0x7F0); std::array<uint8,84> text; text.fill(0xCD);
	for(int y = 0; y < 24; ++y) {
		AT_PORTABLE_TEST_ASSERT(context, f->device->ReadRawText(text.data()+2,0,y,80) == 80 && text[0] == 0xCD && text[1] == 0xCD && text[82] == 0xCD && text[83] == 0xCD);
		for(unsigned x = 0; x < 80; ++x) AT_PORTABLE_TEST_ASSERT(context, text[x+2] == uint8((0x7F0+y*80+x)&0x7FF));
	}
	AT_PORTABLE_TEST_ASSERT(context, f->device->ReadRawText(text.data(),78,0,80) == 2);
	return true;
}

bool ATTestAltirraVideoBit3TextBounds(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>(); f->Configure(); uint8 guard = 0x37;
	for(auto p : {vdpoint32(-1,0),vdpoint32(80,0),vdpoint32(0,-1),vdpoint32(0,24)})
		AT_PORTABLE_TEST_ASSERT(context, !f->device->ReadRawText(&guard,p.x,p.y,1) && guard == 0x37);
	AT_PORTABLE_TEST_ASSERT(context, !f->device->ReadRawText(&guard,0,0,-1) && !f->device->ReadRawText(nullptr,0,0,0) && !f->device->ReadRawText(nullptr,0,0,1) && guard == 0x37);
	return true;
}

bool ATTestAltirraVideoBit3Caret(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>(); f->Configure(); auto& d = *f->device;
	AT_PORTABLE_TEST_ASSERT(context, d.PixelToCaretPos({4,0}) == vdpoint32(1,0) && d.PixelToCaretPos({635,239}) == vdpoint32(79,23) && d.PixelToCaretPos({636,239}) == vdpoint32(80,23));
	AT_PORTABLE_TEST_ASSERT(context, d.PixelToCaretPos({20,-1}) == vdpoint32(0,0) && d.PixelToCaretPos({20,240}) == vdpoint32(80,23));
	AT_PORTABLE_TEST_ASSERT(context, d.PixelToCaretPos({std::numeric_limits<int>::max(),0}) == vdpoint32(80,0) && d.PixelToCaretPos({std::numeric_limits<int>::min(),0}) == vdpoint32(0,0));
	AT_PORTABLE_TEST_ASSERT(context, d.CharToPixelRect({1,2,80,24}) == vdrect32(8,20,640,240));
	f->Configure(false,132,15,16);
	AT_PORTABLE_TEST_ASSERT(context, d.PixelToCaretPos({1000,239}) == vdpoint32(125,14) && d.PixelToCaretPos({2000,240}) == vdpoint32(132,14));
	AT_PORTABLE_TEST_ASSERT(context, d.CharToPixelRect({1,2,132,15}) == vdrect32(8,32,1056,240));
	return true;
}

bool ATTestAltirraVideoBit3Timing(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>();
	for(bool pal : {false,true}) {
		f->Configure(pal); const auto& v = f->device->GetVideoInfo(); const float horiz = (14318180.0f/8)/114;
		AT_PORTABLE_TEST_ASSERT(context, v.mbSignalValid && Near(v.mHorizScanRate,horiz) && Near(v.mVertScanRate,horiz/(pal ? 312 : 262)));
		f->Reg(0,0); f->device->Tick(0); AT_PORTABLE_TEST_ASSERT(context, !f->device->GetVideoInfo().mbSignalValid);
	}
	return true;
}

bool ATTestAltirraVideoBit3LargeGeometry(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>(); f->Configure(false,255,127,32);
	for(unsigned i = 0; i < 2048; ++i) f->VRAM(uint16(i),uint8(i*7+i/80));
	f->Base(0x3FFF); const auto& p = f->Frame();
	AT_PORTABLE_TEST_ASSERT(context, p.w == 2040 && p.h == 4064 && p.pitch >= 255);
	for(unsigned y = 0; y < 4064; ++y) for(unsigned x = 0; x < 255; ++x) {
		const unsigned address = (0x3FFF+(y/32)*255+x)&0x7FF;
		// Only RA0-RA3 reach the character EPROM; RA4 is the transparent strobe.
		AT_PORTABLE_TEST_ASSERT(context, p.GetPixelRow<uint8>(int(y))[x] == f->Expected(uint8(address*7+address/80), y%32));
	}
	return true;
}

bool ATTestAltirraVideoBit3FullCell(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>(); f->Configure(false,80,15,16);
	for(unsigned i = 0; i < 1200; ++i) f->VRAM(uint16(i),uint8(i));
	const auto& p = f->Frame(); AT_PORTABLE_TEST_ASSERT(context, p.w == 640 && p.h == 240);
	for(unsigned y = 0; y < 240; ++y) for(unsigned x = 0; x < 80; ++x)
		AT_PORTABLE_TEST_ASSERT(context, p.GetPixelRow<uint8>(int(y))[x] == f->Expected(uint8((y/16)*80+x), y%16));
	return true;
}

bool ATTestAltirraVideoBit3PaddedRows(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>();
	for(unsigned i = 0; i < 2048; ++i) f->VRAM(uint16(i),uint8(i));
	for(uint8 columns : {1,79,132,255}) for(uint8 height : {1,8,16,32}) {
		f->Configure(false,columns,3,height); const auto& p = f->Frame();
		AT_PORTABLE_TEST_ASSERT(context, p.w == columns*8 && p.h == 3*height && p.pitch >= columns);
		for(unsigned y = 0; y < unsigned(p.h); ++y) for(unsigned x = 0; x < columns; ++x)
			AT_PORTABLE_TEST_ASSERT(context, p.GetPixelRow<uint8>(int(y))[x] == f->Expected(uint8((y/height)*columns+x), y%height));
	}
	return true;
}

bool ATTestAltirraVideoBit3EmptyGeometry(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>(); f->Configure(); f->Frame();
	for(uint8 reg : {1,6}) {
		f->Configure(); f->Reg(reg,0); const auto& p = f->Frame();
		AT_PORTABLE_TEST_ASSERT(context, p.data && p.w == 640 && p.h == 240);
		for(int y = 0; y < p.h; ++y) for(int x = 0; x < (p.w+7)/8; ++x) AT_PORTABLE_TEST_ASSERT(context, !p.GetPixelRow<uint8>(y)[x]);
		AT_PORTABLE_TEST_ASSERT(context, !f->device->GetVideoInfo().mbSignalValid && f->device->PixelToCaretPos({30,30}) == vdpoint32(0,0));
		uint8 guard = 0x51; AT_PORTABLE_TEST_ASSERT(context, !f->device->ReadRawText(&guard,0,0,1) && guard == 0x51);
	}
	return true;
}

bool ATTestAltirraVideoBit3ResetImage(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>(); f->Configure(); f->VRAM(0,0); f->Cursor(0,2,4); f->Frame(); f->Reset();
	// No displayed cells after CRTC reset; the previous allocation remains usable and black.
	const auto& blank = f->Frame();
	AT_PORTABLE_TEST_ASSERT(context, blank.w == 640 && blank.h == 240 && !f->device->GetVideoInfo().mbSignalValid);
	for(int y = 0; y < blank.h; ++y) for(int x = 0; x < 80; ++x) AT_PORTABLE_TEST_ASSERT(context, !blank.GetPixelRow<uint8>(y)[x]);
	f->Configure(); const auto& p = f->Frame();
	for(unsigned row = 0; row < 10; ++row) AT_PORTABLE_TEST_ASSERT(context, p.GetPixelRow<uint8>(int(row))[0] == f->Expected(0xFF,row));
	return true;
}
