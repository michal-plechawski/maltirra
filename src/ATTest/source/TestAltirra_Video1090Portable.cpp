#include "video1090portablefixture.h"
#include <limits>
using namespace Video1090Portable;

bool ATTestAltirraVideo1090Layout(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Configure(); const auto& p=f->Frame(); const auto& v=f->device->GetVideoInfo();
	AT_PORTABLE_TEST_ASSERT(context, p.w==640 && p.h==192 && p.pitch==80 && p.format==nsVDPixmap::kPixFormat_Pal1 && p.palette[0]==0 && p.palette[1]==0xFFFFFF);
	AT_PORTABLE_TEST_ASSERT(context, v.mTextColumns==80 && v.mTextRows==24 && v.mDisplayArea==vdrect32(0,0,640,192) && v.mPixelAspectRatio==double(6.0f/14.0f) && !v.mbSignalPassThrough && !v.mbForceExactPixels);
	return true;
}

bool ATTestAltirraVideo1090Glyphs(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Configure(); f->Bank(0x4000);
	for(unsigned i=0;i<2048;++i) f->VRAM(uint16(i),uint8(i));
	const auto& p=f->Frame();
	for(unsigned y=0;y<192;++y) for(unsigned x=0;x<80;++x) {
		const uint8 c=uint8((y/8)*80+x);
		const uint8 glyph=f->charset[(c&0x7F)*8+y%8];
		AT_PORTABLE_TEST_ASSERT(context, p.GetPixelRow<uint8>(int(y))[x]==uint8(c&0x80 ? ~glyph : glyph));
	}
	return true;
}

bool ATTestAltirraVideo1090ScrollWrap(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Configure(); f->Bank(0x4000);
	for(unsigned i=0;i<2048;++i) f->VRAM(uint16(i),uint8(i*7+i/80));
	for(uint16 base:{0x7F0,0x7FF,0x3FF0}) {
		f->Base(base); const auto& p=f->Frame();
		for(unsigned y=0;y<192;++y) for(unsigned x=0;x<80;++x) {
			const unsigned address=(base+(y/8)*80+x)&0x7FF;
			const uint8 c=uint8(address*7+address/80),glyph=f->charset[(c&0x7F)*8+y%8];
			AT_PORTABLE_TEST_ASSERT(context, p.GetPixelRow<uint8>(int(y))[x]==uint8(c&0x80 ? ~glyph : glyph));
		}
	}
	return true;
}

bool ATTestAltirraVideo1090CharsetReload(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Configure(); f->Bank(0x4000); f->VRAM(0,3);
	const uint8 before=f->FrameByte(0,4); const uint32 counter=f->device->GetVideoInfo().mFrameBufferChangeCount;
	f->charset[3*8+4]^=0xFF; AT_PORTABLE_TEST_ASSERT(context, f->Reload());
	AT_PORTABLE_TEST_ASSERT(context, f->FrameByte(0,4)==uint8(~before) && f->device->GetVideoInfo().mFrameBufferChangeCount==counter+1);
	AT_PORTABLE_TEST_ASSERT(context, !f->Reload()); f->Frame();
	AT_PORTABLE_TEST_ASSERT(context, f->device->GetVideoInfo().mFrameBufferChangeCount==counter+1);
	return true;
}

bool ATTestAltirraVideo1090BlankCharset(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(true); f->Configure(); f->Bank(0x4000); f->VRAM(0,0); f->VRAM(1,0x80);
	const auto& p=f->Frame();
	for(unsigned row=0;row<8;++row) AT_PORTABLE_TEST_ASSERT(context, p.GetPixelRow<uint8>(int(row))[0]==0 && p.GetPixelRow<uint8>(int(row))[1]==0xFF);
	return true;
}

bool ATTestAltirraVideo1090Invalidation(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Configure(); f->Bank(0x4000); f->VRAM(0,0x12); f->Frame();
	const uint32 before=f->device->GetVideoInfo().mFrameBufferChangeCount;
	f->VRAM(0,0x12); f->Frame();
	AT_PORTABLE_TEST_ASSERT(context, f->device->GetVideoInfo().mFrameBufferChangeCount==before);
	f->VRAM(0,0x13); f->Frame();
	AT_PORTABLE_TEST_ASSERT(context, f->device->GetVideoInfo().mFrameBufferChangeCount==before+1);
	f->Base(1); f->Frame();
	AT_PORTABLE_TEST_ASSERT(context, f->device->GetVideoInfo().mFrameBufferChangeCount==before+2);
	return true;
}

bool ATTestAltirraVideo1090Cursor(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Configure(); f->Bank(0x4000); f->VRAM(0,0x12); f->Cursor(0,2,4);
	const auto& p=f->Frame();
	for(unsigned row=0;row<8;++row) {
		const uint8 glyph=f->charset[0x12*8+row];
		AT_PORTABLE_TEST_ASSERT(context, p.GetPixelRow<uint8>(int(row))[0]==uint8(row>=2 && row<=4 ? ~glyph : glyph));
	}
	f->Cursor(0,0x22,4); const auto& off=f->Frame();
	for(unsigned row=0;row<8;++row) AT_PORTABLE_TEST_ASSERT(context, off.GetPixelRow<uint8>(int(row))[0]==f->charset[0x12*8+row]);
	return true;
}

bool ATTestAltirraVideo1090CursorWrap(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Configure(); f->Bank(0x4000); f->Base(0x7F0); f->VRAM(0x41,0x23);
	// 81 cells from the display origin: row one, column one, across VRAM wrap.
	f->Cursor(0x841,1,3); const auto& p=f->Frame();
	for(unsigned row=0;row<8;++row) {
		const uint8 glyph=f->charset[0x23*8+row];
		AT_PORTABLE_TEST_ASSERT(context, p.GetPixelRow<uint8>(int(8+row))[1]==uint8(row>=1 && row<=3 ? ~glyph : glyph));
	}
	f->Cursor(0x7F0+1920,0,7); f->Frame();
	AT_PORTABLE_TEST_ASSERT(context, f->FrameByte(1,9)==f->charset[0x23*8+1]);
	return true;
}

bool ATTestAltirraVideo1090ResetImage(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Configure(); f->Bank(0x4000); f->VRAM(0,0); f->Cursor(0,2,4); f->Frame(); f->Reset();
	const auto& p=f->Frame();
	for(unsigned row=0;row<8;++row) AT_PORTABLE_TEST_ASSERT(context, p.GetPixelRow<uint8>(int(row))[0]==uint8(~f->charset[127*8+row]));
	AT_PORTABLE_TEST_ASSERT(context, !f->device->GetVideoInfo().mbSignalValid && !f->pbi.IsROMOverlayActive());
	return true;
}

bool ATTestAltirraVideo1090Text(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Configure(); f->Bank(0x4000);
	for(unsigned i=0;i<2048;++i) f->VRAM(uint16(i),uint8(i));
	f->Base(0x7F0); std::array<uint8,84> text; text.fill(0xCD);
	for(int y=0;y<24;++y) {
		AT_PORTABLE_TEST_ASSERT(context, f->device->ReadRawText(text.data()+2,0,y,80)==80 && text[0]==0xCD && text[1]==0xCD && text[82]==0xCD && text[83]==0xCD);
		for(unsigned x=0;x<80;++x) AT_PORTABLE_TEST_ASSERT(context, text[x+2]==ATASCII(uint8(0x7F0+y*80+x)));
	}
	AT_PORTABLE_TEST_ASSERT(context, f->device->ReadRawText(text.data(),78,0,80)==2);
	return true;
}

bool ATTestAltirraVideo1090TextBounds(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Configure(); uint8 guard=0x37;
	for(auto p:{vdpoint32(-1,0),vdpoint32(80,0),vdpoint32(0,-1),vdpoint32(0,24)})
		AT_PORTABLE_TEST_ASSERT(context, !f->device->ReadRawText(&guard,p.x,p.y,1) && guard==0x37);
	AT_PORTABLE_TEST_ASSERT(context, !f->device->ReadRawText(&guard,0,0,-1) && !f->device->ReadRawText(nullptr,0,0,0) && guard==0x37);
	return true;
}

bool ATTestAltirraVideo1090Caret(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto& d=*f->device;
	AT_PORTABLE_TEST_ASSERT(context, d.PixelToCaretPos({4,0})==vdpoint32(1,0) && d.PixelToCaretPos({635,191})==vdpoint32(79,23) && d.PixelToCaretPos({636,191})==vdpoint32(80,23));
	AT_PORTABLE_TEST_ASSERT(context, d.PixelToCaretPos({20,-1})==vdpoint32(0,0) && d.PixelToCaretPos({20,192})==vdpoint32(80,23));
	AT_PORTABLE_TEST_ASSERT(context, d.PixelToCaretPos({std::numeric_limits<int>::max(),0})==vdpoint32(80,0) && d.PixelToCaretPos({std::numeric_limits<int>::min(),0})==vdpoint32(0,0));
	AT_PORTABLE_TEST_ASSERT(context, d.CharToPixelRect({1,2,80,24})==vdrect32(8,16,640,192));
	return true;
}

bool ATTestAltirraVideo1090Timing(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();
	for(bool pal:{false,true}) {
		f->Configure(pal); const auto& v=f->device->GetVideoInfo();
		const float horiz=(14318180.0f/8)/114;
		AT_PORTABLE_TEST_ASSERT(context, v.mbSignalValid && Near(v.mHorizScanRate,horiz) && Near(v.mVertScanRate,horiz/(pal ? 312 : 262)));
		f->Reg(0,0); f->device->Tick(0);
		AT_PORTABLE_TEST_ASSERT(context, !f->device->GetVideoInfo().mbSignalValid);
	}
	return true;
}
