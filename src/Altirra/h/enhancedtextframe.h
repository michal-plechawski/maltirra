// Portable snapshots consumed by native enhanced-text presentation.
#ifndef f_AT_ENHANCEDTEXTFRAME_H
#define f_AT_ENHANCEDTEXTFRAME_H
#include <vd2/system/vdtypes.h>
#include <uiaccessors.h>
#include <array>
#include <vector>
class ATSimulator;
struct ATEnhancedTextCell {
	uint8 mATASCII=32;
	bool mbInverse=false;
	bool mbBitmap=false;
	uint32 mForeground=0;
	std::array<uint8,8> mGlyph {};
};
struct ATEnhancedTextRow {
	uint32 mBackground=0;
	uint32 mWidthScale=1;
	uint32 mHeightScale=1;
	std::vector<ATEnhancedTextCell> mCells;
};
struct ATEnhancedTextFrame {
	uint32 mBackground=0;
	uint32 mBorder=0;
	uint32 mColumns=40;
	uint32 mRows=24;
	bool mbPassThrough=false;
	bool mbCursor=false;
	uint32 mCursorX=0;
	uint32 mCursorY=0;
	std::vector<ATEnhancedTextRow> mLines;
};
// Colors are 0xRRGGBB; snapshots own their cells and glyphs and do not advance time.
void ATReadEnhancedTextFrame(ATSimulator& simulator,ATUIEnhancedTextMode mode,ATEnhancedTextFrame& frame);
#endif
