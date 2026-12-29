//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2010 Avery Lee
//
//	This program is free software; you can redistribute it and/or modify
//	it under the terms of the GNU General Public License as published by
//	the Free Software Foundation; either version 2 of the License, or
//	(at your option) any later version.
//
//	This program is distributed in the hope that it will be useful,
//	but WITHOUT ANY WARRANTY; without even the implied warranty of
//	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//	GNU General Public License for more details.
//
//	You should have received a copy of the GNU General Public License
//	along with this program. If not, write to the Free Software
//	Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

#include <enhancedtextframe.h>

#include <at/atcore/ksyms.h>
#include <antic.h>
#include <gtia.h>
#include <memorymanager.h>
#include <simulator.h>
#include <virtualscreen.h>
#include <vd2/system/binary.h>
#include <algorithm>

namespace {
uint32 ToRGB(uint32 color) {
	const uint32 bgr = VDSwizzleU32(color) >> 8;
	return ((bgr & 0xFF) << 16) | (bgr & 0xFF00) | ((bgr >> 16) & 0xFF);
}

uint8 InternalToATASCII(uint8 c) {
	static constexpr uint8 kInternalToATASCIIXorTab[4] = { 0x20, 0x60, 0x40, 0x00 };
	return c ^ kInternalToATASCIIXorTab[(c >> 5) & 3];
}

uint8 ATASCIIToInternalFontIndex(uint8 c) {
	c &= 0x7F;
	if (c < 0x20)
		return c + 0x40;
	if (c < 0x40)
		return c - 0x20;
	if (c < 0x60)
		return c - 0x20;
	return c;
}

bool IsPrintableATASCII(uint8 c) {
	return c >= 0x20 && c <= 0x7E;
}

void ReadGlyph(ATSimulator& simulator, uint8 chbase, uint8 atascii, std::array<uint8, 8>& glyph) {
	const uint16 base = uint16(chbase & 0xFC) << 8;
	const uint16 address = uint16(base + uint16(ATASCIIToInternalFontIndex(atascii)) * 8);
	simulator.GetMemoryManager()->DebugAnticReadMemory(glyph.data(), address, 8);
}

void SetColors(ATSimulator& simulator, ATEnhancedTextFrame& frame) {
	const auto& gtia = simulator.GetGTIA();
	frame.mBackground = ToRGB(gtia.GetPlayfieldColor24(2));
	frame.mBorder = ToRGB(gtia.GetBackgroundColor24());
}
}

void ATReadEnhancedTextFrame(ATSimulator& simulator, ATUIEnhancedTextMode mode, ATEnhancedTextFrame& frame) {
	if (mode == kATUIEnhancedTextMode_None) {
		frame = ATEnhancedTextFrame {};
		return;
	}

	frame = ATEnhancedTextFrame {};
	SetColors(simulator, frame);
	const uint32 foreground = ToRGB(simulator.GetGTIA().GetPlayfieldColorPF2H());

	if (mode == kATUIEnhancedTextMode_Software) {
		IATVirtualScreenHandler *const vs = simulator.GetVirtualScreenHandler();
		if (!vs)
			return;

		uint32 width = 0;
		uint32 height = 0;
		const uint8 *screen = nullptr;
		vs->GetScreen(width, height, screen);
		if (!screen || !width || !height || uint64(width) * height > 255 * 255)
			return;

		frame.mColumns = width;
		frame.mRows = height;
		frame.mbPassThrough = vs->IsPassThroughEnabled();
		const uint8 chact = simulator.GetMemoryManager()->DebugReadByte(ATKernelSymbols::CHACT);
		const bool inverseEnabled = (chact & 2) != 0;
		uint32 cursorX = 0;
		uint32 cursorY = 0;
		frame.mbCursor = vs->GetCursorInfo(cursorX, cursorY) && cursorX < width && cursorY < height;
		if (frame.mbCursor) {
			frame.mCursorX = cursorX;
			frame.mCursorY = cursorY;
		}

		const uint8 chbase = simulator.GetMemoryManager()->DebugReadByte(ATKernelSymbols::CHBAS);
		const bool defaultFont = chbase == 0xE0;
		frame.mLines.resize(height);
		for (uint32 y = 0; y < height; ++y) {
			ATEnhancedTextRow& row = frame.mLines[y];
			row.mBackground = frame.mBackground;
			row.mCells.resize(width);
			for (uint32 x = 0; x < width; ++x) {
				uint8 c = screen[y * width + x];
				if (!inverseEnabled)
					c &= 0x7F;

				ATEnhancedTextCell& cell = row.mCells[x];
				cell.mATASCII = c & 0x7F;
				cell.mbInverse = inverseEnabled && (c & 0x80) != 0;
				cell.mForeground = foreground;
				cell.mbBitmap = !defaultFont || !IsPrintableATASCII(cell.mATASCII);
				if (cell.mbBitmap)
					ReadGlyph(simulator, chbase, cell.mATASCII, cell.mGlyph);
			}
		}
		return;
	}

	if (mode != kATUIEnhancedTextMode_Hardware)
		return;

	const ATAnticEmulator::DLHistoryEntry *const history = simulator.GetAntic().GetDLHistory();
	frame.mColumns = 40;
	for (uint32 y = 8; y < 240 && frame.mLines.size() < 30; ++y) {
		const auto& hval = history[y];
		if (!hval.mbValid)
			continue;

		const uint8 textMode = hval.mControl & 0x0F;
		if (textMode != 2 && textMode != 6 && textMode != 7)
			continue;

		const uint32 playfieldWidth = hval.mDMACTL & 3;
		if (!playfieldWidth)
			continue;

		const uint32 baseWidth = playfieldWidth == 1 ? 16 : playfieldWidth == 2 ? 20 : 24;
		const uint32 count = textMode == 2 ? baseWidth * 2 : baseWidth;
		ATEnhancedTextRow row;
		row.mBackground = textMode == 2 ? frame.mBackground : frame.mBorder;
		row.mWidthScale = textMode == 2 ? 1 : 2;
		row.mHeightScale = textMode == 7 ? 2 : 1;
		row.mCells.resize(count);
		for (uint32 x = 0; x < count; ++x) {
			const uint8 raw = simulator.DebugAnticReadByte(uint32(hval.mPFAddress) + x);
			uint8 c = raw;
			if (textMode != 2) {
				c &= 0x3F;
				const uint8 chbase = hval.mCHBASE << 1;
				if (chbase & 0x02)
					c |= 0x40;
			}
			c = InternalToATASCII(c);
			if (uint8((c & 0x7F) - 0x20) >= 0x5F)
				c = uint8((c & 0x80) | '.');

			ATEnhancedTextCell& cell = row.mCells[x];
			cell.mATASCII = c & 0x7F;
			cell.mbInverse = (c & 0x80) != 0;
			cell.mForeground = textMode == 2 ? foreground : ToRGB(simulator.GetGTIA().GetPlayfieldColor24(raw >> 6));
		}
		frame.mColumns = std::max<uint32>(frame.mColumns, count * row.mWidthScale);
		frame.mLines.emplace_back(std::move(row));
	}
	frame.mRows = static_cast<uint32>(frame.mLines.size());
}
