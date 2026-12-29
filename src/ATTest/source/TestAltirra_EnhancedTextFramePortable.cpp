// Functional snapshot contracts for the portable enhanced-text frame reader.
#include "simulatorportablefixture.h"
#include <enhancedtextframe.h>
#include <at/attest/portabletest.h>
#include <at/atcore/ksyms.h>
#include <virtualscreen.h>
#include <vd2/system/binary.h>
#include <algorithm>

namespace {
using ATSimulatorTest::Machine;

void InstallTextDisplayList(ATSimulator& sim) {
	// Three LMS text rows followed by a jump-and-wait. The real ANTIC fetches
	// the list and screen memory as it renders; no history is fabricated.
	constexpr uint16 displayList = 0x3000;
	constexpr uint16 screenBase = 0x4000;
	const uint8 list[] = {
		0x42, uint8(screenBase), uint8(screenBase >> 8), // mode 2, LMS
		0x46, uint8(screenBase + 0x100), uint8((screenBase + 0x100) >> 8), // mode 6, LMS
		0x47, uint8(screenBase + 0x200), uint8((screenBase + 0x200) >> 8), // mode 7, LMS
		0x41, uint8(displayList), uint8(displayList >> 8) // JVB
	};
	for (uint32 i = 0; i < sizeof list; ++i)
		sim.GetCPUMemory().CPUWriteByte(displayList + i, list[i]);
	for (uint32 i = 0; i < 0x300; ++i)
		sim.GetCPUMemory().CPUWriteByte(screenBase + i, uint8(0x20 + (i % 0x5E)));
	for(uint32 color=0;color<4;++color) {
		sim.GetCPUMemory().CPUWriteByte(screenBase+0x100+color,uint8(0x01+(color<<6)));
		sim.GetCPUMemory().CPUWriteByte(ATKernelSymbols::COLOR0+color,uint8(0x16+(color<<4)));
	}
	sim.GetCPUMemory().CPUWriteByte(ATKernelSymbols::SDMCTL, 0x22);
	sim.GetCPUMemory().CPUWriteByte(ATKernelSymbols::SDLSTL, uint8(displayList));
	sim.GetCPUMemory().CPUWriteByte(ATKernelSymbols::SDLSTH, uint8(displayList >> 8));
	sim.GetAntic().WriteByte(0x00, 0x22);
	sim.GetAntic().WriteByte(0x02, uint8(displayList));
	sim.GetAntic().WriteByte(0x03, uint8(displayList >> 8));
}


const ATEnhancedTextCell *FindCell(const ATEnhancedTextFrame& frame, uint8 ch, int inverse = -1) {
	for (const auto& row : frame.mLines)
		for (const auto& cell : row.mCells)
			if (cell.mATASCII == ch && (inverse < 0 || cell.mbInverse == (inverse != 0)))
				return &cell;
	return nullptr;
}
}

bool ATTestAltirraEnhancedTextNoneClearsWithoutAdvancing(ATPortableTestContext& context) {
	Machine machine;
	ATEnhancedTextFrame frame;
	frame.mLines.resize(1);
	frame.mLines[0].mCells.resize(1);
	frame.mBackground = 0x123456;
	const uint64 tick = machine.sim->GetScheduler()->GetTick64();
	const uint16 pc = machine.sim->GetCPU().GetPC();
	ATReadEnhancedTextFrame(*machine.sim, kATUIEnhancedTextMode_None, frame);
	AT_PORTABLE_TEST_ASSERT(context, frame.mLines.empty());
	AT_PORTABLE_TEST_ASSERT(context, frame.mBackground == 0 && frame.mBorder == 0 && frame.mColumns == 40 && frame.mRows == 24);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetScheduler()->GetTick64() == tick && machine.sim->GetCPU().GetPC() == pc);
	return true;
}

bool ATTestAltirraEnhancedTextSoftwareScreenAndCursor(ATPortableTestContext& context) {
	Machine machine;
	machine.Boot();
	machine.sim->SetVirtualScreenEnabled(true);
	machine.sim->SetVirtualScreenSize(vdsize32(43, 26));
	auto *vs = machine.sim->GetVirtualScreenHandler();
	vs->PushLine("HELLO");
	uint32 w = 0, h = 0, cursorX = 0, cursorY = 0;
	const uint8 *screen = nullptr;
	vs->GetScreen(w, h, screen);
	const bool cursorVisible = vs->GetCursorInfo(cursorX, cursorY);
	machine.sim->GetCPUMemory().CPUWriteByte(ATKernelSymbols::CHACT, 2);

	ATEnhancedTextFrame frame;
	const uint64 tick = machine.sim->GetScheduler()->GetTick64();
	ATReadEnhancedTextFrame(*machine.sim, kATUIEnhancedTextMode_Software, frame);
	AT_PORTABLE_TEST_ASSERT(context, frame.mColumns == w && frame.mRows == h && frame.mLines.size() == h);
	AT_PORTABLE_TEST_ASSERT(context, frame.mbPassThrough == vs->IsPassThroughEnabled());
	AT_PORTABLE_TEST_ASSERT(context, frame.mbCursor == cursorVisible && (!cursorVisible || (frame.mCursorX == cursorX && frame.mCursorY == cursorY)));
	AT_PORTABLE_TEST_ASSERT(context, frame.mLines[0].mWidthScale == 1 && frame.mLines[0].mHeightScale == 1 && frame.mLines[0].mCells.size() == w);
	for (uint32 x = 0; x < w; ++x)
		AT_PORTABLE_TEST_ASSERT(context, frame.mLines[0].mCells[x].mATASCII == (screen[x] & 0x7F));
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetScheduler()->GetTick64() == tick);
	AT_PORTABLE_TEST_ASSERT(context, frame.mBackground == (machine.sim->GetGTIA().GetPlayfieldColor24(2) & 0xFFFFFF));
	AT_PORTABLE_TEST_ASSERT(context, frame.mBorder == (machine.sim->GetGTIA().GetBackgroundColor24() & 0xFFFFFF));

	const ATEnhancedTextFrame captured = frame;
	vs->PushLine("CHANGED");
	AT_PORTABLE_TEST_ASSERT(context, FindCell(frame, 'H') && FindCell(captured, 'H'));
	return true;
}

bool ATTestAltirraEnhancedTextSoftwareInverseAndCustomGlyph(ATPortableTestContext& context) {
	Machine machine;
	machine.Boot();
	machine.sim->SetVirtualScreenEnabled(true);
	auto *vs = machine.sim->GetVirtualScreenHandler();
	vs->PushLine("A");
	const uint16 fontBase = 0x4000;
	machine.sim->GetCPUMemory().CPUWriteByte(ATKernelSymbols::CHBAS, 0x40);
	const std::array<uint8, 8> glyph {0x81, 0x42, 0x24, 0x18, 0x18, 0x24, 0x42, 0x81};
	// ATASCII 'A' (0x41) is in the third 32-character page after the
	// renderer's standard 0x200,0x000,0x100,0x300 ANTIC-font page ordering.
	for (uint32 i = 0; i < glyph.size(); ++i)
		machine.sim->GetCPUMemory().CPUWriteByte(fontBase + 0x108 + i, glyph[i]);
	machine.sim->GetCPUMemory().CPUWriteByte(ATKernelSymbols::CHACT, 0);
	ATEnhancedTextFrame frame;
	ATReadEnhancedTextFrame(*machine.sim, kATUIEnhancedTextMode_Software, frame);
	const auto *cell = FindCell(frame, 'A');
	AT_PORTABLE_TEST_ASSERT(context, cell && cell->mbBitmap && cell->mGlyph == glyph && !cell->mbInverse);

	machine.sim->GetCPUMemory().CPUWriteByte(ATKernelSymbols::CHACT, 2);
	ATReadEnhancedTextFrame(*machine.sim, kATUIEnhancedTextMode_Software, frame);
	cell = FindCell(frame, 'A');
	AT_PORTABLE_TEST_ASSERT(context, cell && cell->mbBitmap && cell->mGlyph == glyph && !cell->mbInverse);
	vs->PushLine("\xC1");
	ATReadEnhancedTextFrame(*machine.sim, kATUIEnhancedTextMode_Software, frame);
	cell = FindCell(frame, 'A', 1);
	AT_PORTABLE_TEST_ASSERT(context, cell != nullptr);
	machine.sim->GetCPUMemory().CPUWriteByte(ATKernelSymbols::CHACT, 0);
	ATReadEnhancedTextFrame(*machine.sim, kATUIEnhancedTextMode_Software, frame);
	cell = FindCell(frame, 'A', 0);
	AT_PORTABLE_TEST_ASSERT(context, cell && !cell->mbInverse);
	return true;
}

bool ATTestAltirraEnhancedTextDefaultFontClassification(ATPortableTestContext& context) {
	Machine machine;
	machine.Boot();
	machine.sim->SetVirtualScreenEnabled(true);
	machine.sim->GetCPUMemory().CPUWriteByte(ATKernelSymbols::CHBAS, 0xE0);
	machine.sim->GetVirtualScreenHandler()->PushLine("A\x01");
	ATEnhancedTextFrame frame;
	ATReadEnhancedTextFrame(*machine.sim, kATUIEnhancedTextMode_Software, frame);
	const auto *printable = FindCell(frame, 'A');
	const auto *control = FindCell(frame, 1);
	AT_PORTABLE_TEST_ASSERT(context, printable && !printable->mbBitmap);
	AT_PORTABLE_TEST_ASSERT(context, control && control->mbBitmap);
	return true;
}

bool ATTestAltirraEnhancedTextHardwareModeHistoryAndScales(ATPortableTestContext& context) {
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.BootReady());
	InstallTextDisplayList(*machine.sim);
	machine.sim->GetCPUMemory().CPUWriteByte(0x4000, 0xA0); // inverse internal character
	AT_PORTABLE_TEST_ASSERT(context, machine.Frames(2));
	ATEnhancedTextFrame frame;
	const uint64 tick = machine.sim->GetScheduler()->GetTick64();
	ATReadEnhancedTextFrame(*machine.sim, kATUIEnhancedTextMode_Hardware, frame);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetScheduler()->GetTick64() == tick);
	AT_PORTABLE_TEST_ASSERT(context, !frame.mLines.empty() && frame.mLines.size() <= 30);
	bool found2xWidth = false;
	bool found2xHeight = false;
	for (const auto& row : frame.mLines) {
		AT_PORTABLE_TEST_ASSERT(context, row.mCells.size() == 32 || row.mCells.size() == 40 || row.mCells.size() == 48 || row.mCells.size() == 16 || row.mCells.size() == 20 || row.mCells.size() == 24);
		if (row.mWidthScale == 2) found2xWidth = true;
		if (row.mHeightScale == 2) found2xHeight = true;
		if(row.mWidthScale==2 && row.mHeightScale==1) {
			AT_PORTABLE_TEST_ASSERT(context,row.mBackground==frame.mBorder && row.mCells.size()>=4);
			for(uint32 color=0;color<4;++color)
				AT_PORTABLE_TEST_ASSERT(context,row.mCells[color].mForeground==(machine.sim->GetGTIA().GetPlayfieldColor24(color)&0xFFFFFF));
		}
	}
	AT_PORTABLE_TEST_ASSERT(context, found2xWidth && found2xHeight);
	return true;
}

bool ATTestAltirraEnhancedTextHardwareATASCIIAndInverse(ATPortableTestContext& context) {
	Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.BootReady());
	InstallTextDisplayList(*machine.sim);
	machine.sim->GetCPUMemory().CPUWriteByte(0x4000, 0xA0);
	AT_PORTABLE_TEST_ASSERT(context, machine.Frames(2));
	ATEnhancedTextFrame frame;
	ATReadEnhancedTextFrame(*machine.sim, kATUIEnhancedTextMode_Hardware, frame);
	const auto *cell = FindCell(frame, '.');
	AT_PORTABLE_TEST_ASSERT(context, cell != nullptr);
	cell = FindCell(frame, '@');
	AT_PORTABLE_TEST_ASSERT(context, cell && cell->mbInverse);
	AT_PORTABLE_TEST_ASSERT(context, frame.mColumns >= 40 && frame.mRows == frame.mLines.size());
	for (const auto& row : frame.mLines)
		AT_PORTABLE_TEST_ASSERT(context, row.mHeightScale == 1 || row.mHeightScale == 2);
	return true;
}

bool ATTestAltirraEnhancedTextSnapshotSurvivesModeAndScreenChanges(ATPortableTestContext& context) {
	Machine machine;
	machine.Boot();
	machine.sim->SetVirtualScreenEnabled(true);
	auto *vs = machine.sim->GetVirtualScreenHandler();
	vs->PushLine("FIRST");
	ATEnhancedTextFrame frame;
	ATReadEnhancedTextFrame(*machine.sim, kATUIEnhancedTextMode_Software, frame);
	const ATEnhancedTextFrame captured = frame;
	ATReadEnhancedTextFrame(*machine.sim, kATUIEnhancedTextMode_None, frame);
	vs->PushLine("SECOND");
	AT_PORTABLE_TEST_ASSERT(context, frame.mLines.empty());
	AT_PORTABLE_TEST_ASSERT(context, captured.mLines.size() > 0 && FindCell(captured, 'F'));
	return true;
}
