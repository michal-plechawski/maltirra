// Native AppKit enhanced-text presentation and virtual-terminal input.
#import <AppKit/AppKit.h>
#include <Carbon/Carbon.h>
#include <enhancedtext_macos.h>
#include <enhancedtextframe.h>
#include <at/atcore/atascii.h>
#include <at/atcore/ksyms.h>
#include <simulator.h>
#include <virtualscreen.h>
#include <vd2/system/error.h>
#include <algorithm>
#include <cmath>
#include <deque>
#include <string>
#include <vector>

class ATMacEnhancedTextImpl;

@interface ATEnhancedTextSurface : NSView {
@public
	ATMacEnhancedTextImpl *owner;
}
@end

class ATMacEnhancedTextImpl final : public vdrefcounted<ATMacEnhancedText> {
public:
	~ATMacEnhancedTextImpl() override { DetachImpl(false); }

	void Attach(ATSimulator& simulator, VDGUIHandle parentView, const ATMacEnhancedTextHost& host) override {
		vdrefptr<ATMacEnhancedTextImpl> pin(this);
		if (mpSimulator || mpView || !parentView)
			throw MyError("The enhanced-text surface requires an unattached simulator and native parent view.");

		mpSimulator = &simulator;
		mHost = host;
		mpParent = [(NSView *)parentView retain];
		mpView = [[ATEnhancedTextSurface alloc] initWithFrame:mpParent.bounds];
		mpView->owner = this;
		mpView.identifier = @"altirra.enhancedText";
		mpView.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
		NSView *hud = nil;
		for (NSView *child in mpParent.subviews) {
			if ([child.identifier isEqualToString:@"altirra.hud"]) {
				hud = child;
				break;
			}
		}
		if (hud)
			[mpParent addSubview:mpView positioned:NSWindowBelow relativeTo:hud];
		else
			[mpParent addSubview:mpView];
		Refresh();
	}

	void Detach() override {
		vdrefptr<ATMacEnhancedTextImpl> pin(this);
		DetachImpl(true);
	}

	ATUIEnhancedTextMode GetMode() const override { return mMode; }

	void SetMode(ATUIEnhancedTextMode mode) override {
		if (mode < kATUIEnhancedTextMode_None || mode >= kATUIEnhancedTextModeCount)
			throw MyError("The enhanced-text mode is invalid.");
		if (!mpSimulator)
			throw MyError("The enhanced-text surface is not attached to a simulator.");
		if (mode == mMode) {
			Refresh();
			return;
		}

		vdrefptr<ATMacEnhancedTextImpl> pin(this);
		const bool leavingSoftware = mMode == kATUIEnhancedTextMode_Software && mode != kATUIEnhancedTextMode_Software;
		if (mode == kATUIEnhancedTextMode_Software)
			CapturePhysicalEditorState();
		ClearVirtualScreenCallbacks();
		mMode = mode;
		if (mode == kATUIEnhancedTextMode_Software) {
			mpSimulator->SetVirtualScreenEnabled(true);
			mpSimulator->GetVirtualScreenHandler()->SetLineInputEnabled(true);
			BindVirtualScreenCallbacks();
			mpSimulator->GetPokey().PushBreak();
		} else {
			mpSimulator->SetVirtualScreenEnabled(false);
			if (leavingSoftware)
				RestorePhysicalEditorState();
		}
		mInputBuffer.clear();
		mInputPosition = 0;
		mHistoryPosition = 0;
		mPasteQueue.clear();
		Refresh();
	}

	void SetFrame(const vdrect32& frame) override {
		if (!mpView)
			return;
		[mpView setFrame:NSMakeRect(frame.left, frame.top, std::max<sint32>(0, frame.width()), std::max<sint32>(0, frame.height()))];
		[mpView setNeedsDisplay:YES];
	}

	void Refresh() override {
		if (!mpSimulator || !mpView)
			return;
		vdrefptr<ATMacEnhancedTextImpl> pin(this);
		if (mMode == kATUIEnhancedTextMode_None) {
			SetPresentationVisible(false, true);
			return;
		}

		if (mMode == kATUIEnhancedTextMode_Software) {
			if (IATVirtualScreenHandler *vs = mpSimulator->GetVirtualScreenHandler()) {
				vs->CheckForDisplayListReplaced();
				if (vs->CheckForBell())
					NSBeep();
			}
		}
		ATReadEnhancedTextFrame(*mpSimulator, mMode, mFrame);
		const bool passThrough = mFrame.mbPassThrough;
		SetPresentationVisible(!passThrough, passThrough);
		if (mpView)
			[mpView setNeedsDisplay:YES];
	}

	bool HandleInput(const ATNativeInputEvent& event) override {
		if (!CanEditLine() || (event.mModifiers & kATNativeInputCommand))
			return false;
		if (event.mType == ATNativeInputType::Text) {
			if (event.mCodePoint >= 0x20 && event.mCodePoint < 0x7f) {
				InsertCharacter(char(event.mCodePoint));
				return true;
			}
			return false;
		}
		const bool keyDown = event.mType == ATNativeInputType::KeyDown;
		if (!keyDown && event.mType != ATNativeInputType::KeyUp)
			return false;
		const uint32 key = event.mNativeKeyCode;
		if (!keyDown)
			return IsLineEditKey(key);

		ResetAttractTimeout();
		switch (key) {
			case kVK_LeftArrow:
				if (mInputPosition)
					--mInputPosition;
				SetNeedsDisplay();
				return true;
			case kVK_RightArrow:
				if (mInputPosition < mInputBuffer.size())
					++mInputPosition;
				SetNeedsDisplay();
				return true;
			case kVK_UpArrow:
				SelectHistory(true);
				return true;
			case kVK_DownArrow:
				SelectHistory(false);
				return true;
			case kVK_Delete:
				if (mInputPosition) {
					--mInputPosition;
					mInputBuffer.erase(mInputPosition, 1);
				}
				SetNeedsDisplay();
				return true;
			case kVK_ForwardDelete:
				if (mInputPosition < mInputBuffer.size())
					mInputBuffer.erase(mInputPosition, 1);
				SetNeedsDisplay();
				return true;
			case kVK_Return:
			case kVK_ANSI_KeypadEnter:
				SubmitInputLine();
				return true;
			case kVK_CapsLock:
				ToggleShiftControlLock(event.mModifiers);
				return true;
			default:
				return false;
		}
	}

	void Paste(const std::u32string& text) override {
		if (!CanEditLine())
			return;
		char32_t previous = 0;
		for (char32_t c : text) {
			if ((c == U'\n' && previous == U'\r') || (c == U'\r' && previous == U'\n')) {
				previous = 0;
				continue;
			}
			if (c == U'\r' || c == U'\n')
				mPasteQueue.push_back('\n');
			else if (c >= 0x20 && c < 0x7f)
				mPasteQueue.push_back(char(c));
			else {
				const uint8 converted = UnicodeToATASCII(uint32(c));
				if (converted != 0xff)
					mPasteQueue.push_back(char(converted));
			}
			previous = c;
		}
		ProcessPastedInput();
	}

	std::u32string GetText() const override {
		std::u32string result;
		if (mMode == kATUIEnhancedTextMode_None || mFrame.mbPassThrough)
			return result;
		for (size_t y = 0; y < mFrame.mLines.size(); ++y) {
			const auto& row = mFrame.mLines[y];
			for (size_t x = 0; x < row.mCells.size(); ++x) {
				if (mMode == kATUIEnhancedTextMode_Software && mFrame.mbCursor && y == mFrame.mCursorY && x >= mFrame.mCursorX) {
					const size_t index = x - mFrame.mCursorX;
					if (index < mInputBuffer.size()) {
						result.push_back(char32_t(uint8(mInputBuffer[index])));
						continue;
					}
				}
				result.push_back(DecodeCell(row.mCells[x]));
			}
			if (y + 1 < mFrame.mLines.size())
				result.push_back(U'\n');
		}
		return result;
	}

	VDGUIHandle GetView() const override { return reinterpret_cast<VDGUIHandle>(mpView); }

	void DrawInRect() {
		if (mMode == kATUIEnhancedTextMode_None || mFrame.mbPassThrough || !mpView)
			return;
		const NSRect bounds = mpView.bounds;
		[Color(mFrame.mBorder) setFill];
		NSRectFill(bounds);
		if (mFrame.mLines.empty())
			return;
		double totalHeightScale = 0;
		for (const auto& row : mFrame.mLines)
			totalHeightScale += std::max<uint32>(1, row.mHeightScale);
		const double baseRowHeight = bounds.size.height / std::max(24.0, totalHeightScale);
		const double baseCellWidth = bounds.size.width / std::max<uint32>(1, mFrame.mColumns);
		const double backingScale = mpView.window ? std::max(1.0, mpView.window.backingScaleFactor) : 1.0;
		double yPos = 0;
		for (size_t y = 0; y < mFrame.mLines.size(); ++y) {
			const auto& row = mFrame.mLines[y];
			const double height = baseRowHeight * std::max<uint32>(1, row.mHeightScale);
			const double rowWidth = row.mWidthScale > 1 ? bounds.size.width
				: std::min(bounds.size.width, baseCellWidth * row.mCells.size());
			DrawBackground(row.mBackground, 0, yPos, rowWidth, height, backingScale);

			for (size_t x = 0; x < row.mCells.size(); ++x) {
				const auto& cell = row.mCells[x];
				bool inverse = cell.mbInverse && row.mWidthScale == 1;
				if (mMode == kATUIEnhancedTextMode_Software && mFrame.mbCursor && y == mFrame.mCursorY && x >= mFrame.mCursorX) {
					const size_t index = x - mFrame.mCursorX;
					inverse = index == mInputPosition;
				}
				if (inverse)
					DrawBackground(cell.mForeground, x * baseCellWidth * row.mWidthScale, yPos,
						baseCellWidth * row.mWidthScale, height, backingScale);
			}

			double xPos = 0;
			for (size_t x = 0; x < row.mCells.size(); ++x) {
				const auto& cell = row.mCells[x];
				const double width = baseCellWidth * std::max<uint32>(1, row.mWidthScale);
				bool inverse = cell.mbInverse && row.mWidthScale == 1;
				uint32 fore = inverse ? row.mBackground : cell.mForeground;
				if (mMode == kATUIEnhancedTextMode_Software && mFrame.mbCursor && y == mFrame.mCursorY && x >= mFrame.mCursorX) {
					const size_t index = x - mFrame.mCursorX;
					if (index < mInputBuffer.size())
						DrawGlyph(uint8(mInputBuffer[index]), index == mInputPosition ? row.mBackground : cell.mForeground, xPos, yPos, width, height);
					xPos += width;
					continue;
				}
				if (cell.mbBitmap)
					DrawBitmapGlyph(cell.mGlyph, fore, xPos, yPos, width, height);
				else
					DrawGlyph(DecodeCell(cell), fore, xPos, yPos, width, height);
				xPos += width;
			}
			yPos += height;
		}
	}

private:
	void DetachImpl(bool notifyHost) {
		if (!mpSimulator && !mpView && !mpParent)
			return;
		ClearVirtualScreenCallbacks();
		if (mpSimulator) {
			const bool wasSoftware = mMode == kATUIEnhancedTextMode_Software;
			if (mpSimulator->IsVirtualScreenEnabled())
				mpSimulator->SetVirtualScreenEnabled(false);
			if (wasSoftware)
				RestorePhysicalEditorState();
			mpSimulator = nullptr;
		}
		mMode = kATUIEnhancedTextMode_None;
		mInputBuffer.clear();
		mPasteQueue.clear();
		mHistory.clear();
		mFrame = {};
		if (notifyHost && mHost.mpSetVideoEnabled)
			mHost.mpSetVideoEnabled(true);
		mHost = {};
		if (mpView) {
			mpView->owner = nullptr;
			[mpView removeFromSuperview];
			[mpView release];
			mpView = nil;
		}
		[mpParent release];
		mpParent = nil;
	}

	struct PhysicalEditorState {
		bool mbValid = false;
		uint8 mLeftMargin = 0;
		uint8 mRightMargin = 0;
		uint8 mRow = 0;
		uint16 mColumn = 0;
		uint8 mRamTop = 0;
		uint16 mSaveMemory = 0;
		uint16 mDisplayList = 0;
		uint64 mColdStartId = 0;
		ATHardwareMode mHardwareMode {};
		ATMemoryMode mMemoryMode {};
	};

	void CapturePhysicalEditorState() {
		mPhysicalEditor = {};
		if (!mpSimulator)
			return;

		PhysicalEditorState state;
		state.mLeftMargin = mpSimulator->DebugGlobalReadByte(ATKernelSymbols::LMARGN);
		state.mRightMargin = mpSimulator->DebugGlobalReadByte(ATKernelSymbols::RMARGN);
		state.mRow = mpSimulator->DebugGlobalReadByte(ATKernelSymbols::ROWCRS);
		state.mColumn = mpSimulator->DebugGlobalReadWord(ATKernelSymbols::COLCRS);
		state.mRamTop = mpSimulator->DebugGlobalReadByte(ATKernelSymbols::RAMTOP);
		state.mSaveMemory = mpSimulator->DebugGlobalReadWord(ATKernelSymbols::SAVMSC);
		state.mDisplayList = mpSimulator->DebugGlobalReadWord(ATKernelSymbols::SDLSTL);
		state.mColdStartId = mpSimulator->GetColdStartId();
		state.mHardwareMode = mpSimulator->GetHardwareMode();
		state.mMemoryMode = mpSimulator->GetMemoryMode();
		if (state.mSaveMemory && state.mDisplayList && state.mRamTop
			&& state.mRow < 24 && state.mLeftMargin <= state.mRightMargin && state.mRightMargin < 40
			&& state.mColumn >= state.mLeftMargin && state.mColumn <= state.mRightMargin) {
			state.mbValid = true;
			mPhysicalEditor = state;
		}
	}

	void RestorePhysicalEditorState() {
		if (!mpSimulator || !mPhysicalEditor.mbValid)
			return;
		const PhysicalEditorState state = mPhysicalEditor;
		mPhysicalEditor = {};
		if (mpSimulator->GetHardwareMode() != state.mHardwareMode || mpSimulator->GetMemoryMode() != state.mMemoryMode
			|| mpSimulator->DebugGlobalReadByte(ATKernelSymbols::RAMTOP) != state.mRamTop
			|| mpSimulator->DebugGlobalReadWord(ATKernelSymbols::SAVMSC) != state.mSaveMemory
			|| mpSimulator->DebugGlobalReadWord(ATKernelSymbols::SDLSTL) != state.mDisplayList
			|| mpSimulator->GetColdStartId() != state.mColdStartId)
			return;

		// The shared virtual-screen handler resets these BIOS cursor fields on disable; restore only the same bounded physical screen.
		mpSimulator->DebugGlobalWriteByte(ATKernelSymbols::LMARGN, state.mLeftMargin);
		mpSimulator->DebugGlobalWriteByte(ATKernelSymbols::RMARGN, state.mRightMargin);
		mpSimulator->DebugGlobalWriteByte(ATKernelSymbols::ROWCRS, state.mRow);
		mpSimulator->DebugGlobalWriteByte(ATKernelSymbols::COLCRS, uint8(state.mColumn));
		mpSimulator->DebugGlobalWriteByte(ATKernelSymbols::COLCRS + 1, uint8(state.mColumn >> 8));
	}

	static NSColor *Color(uint32 rgb) {
		return [NSColor colorWithCalibratedRed:double((rgb >> 16) & 255) / 255.0
			green:double((rgb >> 8) & 255) / 255.0 blue:double(rgb & 255) / 255.0 alpha:1.0];
	}

	static char32_t DecodeCell(const ATEnhancedTextCell& cell) {
		const uint16 unicode = kATATASCIITables.mATASCIIToUnicode[0][cell.mATASCII & 0x7f];
		return unicode ? char32_t(unicode) : U' ';
	}

	static uint8 UnicodeToATASCII(uint32 codepoint) {
		if (codepoint < 128)
			return uint8(codepoint);
		for (uint32 i = 0; i < 128; ++i)
			if (kATATASCIITables.mATASCIIToUnicode[0][i] == codepoint || kATATASCIITables.mATASCIIToUnicode[1][i] == codepoint)
				return uint8(i);
		return 0xff;
	}

	static bool IsLineEditKey(uint32 key) {
		return key == kVK_LeftArrow || key == kVK_RightArrow || key == kVK_UpArrow || key == kVK_DownArrow
			|| key == kVK_Delete || key == kVK_ForwardDelete || key == kVK_Return || key == kVK_ANSI_KeypadEnter || key == kVK_CapsLock;
	}

	static void DrawBackground(uint32 color, double x, double y, double w, double h, double backingScale) {
		NSGraphicsContext *graphicsContext = NSGraphicsContext.currentContext;
		const BOOL oldAntialias = graphicsContext.shouldAntialias;
		graphicsContext.shouldAntialias = NO;
		const double x0 = std::floor(x * backingScale) / backingScale;
		const double y0 = std::floor(y * backingScale) / backingScale;
		const double x1 = std::ceil((x + w) * backingScale) / backingScale;
		const double y1 = std::ceil((y + h) * backingScale) / backingScale;
		[Color(color) setFill];
		NSRectFill(NSMakeRect(x0, y0, x1 - x0, y1 - y0));
		graphicsContext.shouldAntialias = oldAntialias;
	}

	static void DrawGlyph(char32_t codepoint, uint32 color, double x, double y, double width, double height) {
		const unichar character = codepoint <= 0xffff ? unichar(codepoint) : unichar(0xfffd);
		NSString *text = [NSString stringWithCharacters:&character length:1];
		NSFont *font = [NSFont fontWithName:@"Menlo" size:std::max(4.0, height * 0.82)];
		if (!font)
			font = [NSFont systemFontOfSize:std::max(4.0, height * 0.82)];
		NSDictionary *attributes = @{ NSFontAttributeName:font, NSForegroundColorAttributeName:Color(color) };
		const NSSize size = [text sizeWithAttributes:attributes];
		if (size.width <= 0)
			return;
		CGContextRef context = NSGraphicsContext.currentContext.CGContext;
		CGContextSaveGState(context);
		CGContextTranslateCTM(context, x, y + (height - size.height) * 0.5);
		CGContextScaleCTM(context, width / size.width, 1.0);
		[text drawAtPoint:NSZeroPoint withAttributes:attributes];
		CGContextRestoreGState(context);
	}

	static void DrawBitmapGlyph(const std::array<uint8, 8>& glyph, uint32 color, double x, double y, double width, double height) {
		[Color(color) setFill];
		const double pixelWidth = width / 8.0;
		const double pixelHeight = height / 8.0;
		for (unsigned row = 0; row < 8; ++row)
			for (unsigned col = 0; col < 8; ++col)
				if (glyph[row] & (0x80 >> col))
					NSRectFill(NSMakeRect(x + col * pixelWidth, y + row * pixelHeight, pixelWidth, pixelHeight));
	}

	void SetNeedsDisplay() {
		if (mpView)
			[mpView setNeedsDisplay:YES];
	}

	void SetPresentationVisible(bool visible, bool showVideo) {
		if (mpView)
			mpView.hidden = !visible;
		if (mHost.mpSetVideoEnabled && (!mbVideoEnabledKnown || mbVideoEnabled != showVideo)) {
			mbVideoEnabledKnown = true;
			mbVideoEnabled = showVideo;
			mHost.mpSetVideoEnabled(showVideo);
		}
	}

	void BindVirtualScreenCallbacks() {
		if (!mpSimulator)
			return;
		IATVirtualScreenHandler *vs = mpSimulator->GetVirtualScreenHandler();
		if (!vs || vs == mpBoundVirtualScreen)
			return;
		ClearVirtualScreenCallbacks();
		mpBoundVirtualScreen = vs;
		mReadyCallback = [this] {
			vdrefptr<ATMacEnhancedTextImpl> pin(this);
			ProcessPastedInput();
			Refresh();
		};
		mResizeCallback = [this] {
			vdrefptr<ATMacEnhancedTextImpl> pin(this);
			Refresh();
		};
		mPassThroughCallback = [this] {
			vdrefptr<ATMacEnhancedTextImpl> pin(this);
			Refresh();
		};
		vs->SetReadyCallback(mReadyCallback);
		vs->SetResizeCallback(mResizeCallback);
		vs->SetPassThroughChangedCallback(mPassThroughCallback);
	}

	void ClearVirtualScreenCallbacks() {
		if (mpBoundVirtualScreen) {
			mpBoundVirtualScreen->SetReadyCallback({});
			mpBoundVirtualScreen->SetResizeCallback({});
			mpBoundVirtualScreen->SetPassThroughChangedCallback({});
		}
		mpBoundVirtualScreen = nullptr;
		mReadyCallback = {};
		mResizeCallback = {};
		mPassThroughCallback = {};
	}

	bool CanEditLine() const {
		if (!mpSimulator || mMode != kATUIEnhancedTextMode_Software)
			return false;
		IATVirtualScreenHandler *vs = mpSimulator->GetVirtualScreenHandler();
		return vs && !vs->IsPassThroughEnabled() && !vs->IsRawInputActive();
	}

	void ResetAttractTimeout() {
		if (mpSimulator && mpSimulator->GetMemoryManager())
			mpSimulator->GetMemoryManager()->WriteByte(ATKernelSymbols::ATRACT, 0);
	}

	void InsertCharacter(char c) {
		if (!CanEditLine())
			return;
		ResetAttractTimeout();
		if (IATVirtualScreenHandler *vs = mpSimulator->GetVirtualScreenHandler(); vs && vs->GetShiftLockState() && c >= 'a' && c <= 'z')
			c = char(c & 0xdf);
		mInputBuffer.insert(mInputBuffer.begin() + mInputPosition, c);
		++mInputPosition;
		mHistoryPosition = 0;
		SetNeedsDisplay();
	}

	void SubmitInputLine() {
		if (!CanEditLine())
			return;
		IATVirtualScreenHandler *vs = mpSimulator->GetVirtualScreenHandler();
		if (!vs)
			return;
		vs->PushLine(mInputBuffer.c_str());
		if (mHistory.empty() || mHistory.back() != mInputBuffer)
			mHistory.push_back(mInputBuffer);
		while (mHistory.size() > 128)
			mHistory.erase(mHistory.begin());
		mInputBuffer.clear();
		mInputPosition = 0;
		mHistoryPosition = 0;
		SetNeedsDisplay();
	}

	void SelectHistory(bool older) {
		if (older) {
			if (mHistoryPosition < mHistory.size())
				++mHistoryPosition;
		} else if (mHistoryPosition) {
			--mHistoryPosition;
		}
		if (mHistoryPosition)
			mInputBuffer = mHistory[mHistory.size() - mHistoryPosition];
		else
			mInputBuffer.clear();
		mInputPosition = mInputBuffer.size();
		SetNeedsDisplay();
	}

	void ToggleShiftControlLock(uint32 modifiers) {
		IATVirtualScreenHandler *vs = mpSimulator ? mpSimulator->GetVirtualScreenHandler() : nullptr;
		if (!vs)
			return;
		const bool shift = (modifiers & kATNativeInputShift) != 0;
		const bool control = (modifiers & kATNativeInputControl) != 0;
		if (shift && !control)
			vs->SetShiftControlLockState(true, false);
		else if (control && !shift)
			vs->SetShiftControlLockState(false, true);
		else if (!shift && !control) {
			const bool locked = vs->GetShiftLockState() || vs->GetControlLockState();
			vs->SetShiftControlLockState(!locked, false);
		}
	}

	void ProcessPastedInput() {
		if (!CanEditLine())
			return;
		IATVirtualScreenHandler *vs = mpSimulator->GetVirtualScreenHandler();
		while (vs && vs->IsReadyForInput() && !mPasteQueue.empty()) {
			const char c = mPasteQueue.front();
			mPasteQueue.pop_front();
			if (c == '\n') {
				SubmitInputLine();
				break;
			}
			InsertCharacter(c);
		}
	}

	ATSimulator *mpSimulator = nullptr;
	ATMacEnhancedTextHost mHost;
	ATUIEnhancedTextMode mMode = kATUIEnhancedTextMode_None;
	ATEnhancedTextSurface *mpView = nil;
	NSView *mpParent = nil;
	IATVirtualScreenHandler *mpBoundVirtualScreen = nullptr;
	vdfunction<void()> mReadyCallback, mResizeCallback, mPassThroughCallback;
	ATEnhancedTextFrame mFrame;
	std::string mInputBuffer;
	size_t mInputPosition = 0, mHistoryPosition = 0;
	std::vector<std::string> mHistory;
	std::deque<char> mPasteQueue;
	PhysicalEditorState mPhysicalEditor;
	bool mbVideoEnabled = false, mbVideoEnabledKnown = false;
};

@implementation ATEnhancedTextSurface
-(BOOL)isFlipped { return YES; }
-(NSView *)hitTest:(NSPoint)point { (void)point; return nil; }
-(void)drawRect:(NSRect)dirtyRect { (void)dirtyRect; if (owner) owner->DrawInRect(); }
@end

vdrefptr<ATMacEnhancedText> ATCreateMacEnhancedText() {
	return vdmakerefptr(new ATMacEnhancedTextImpl);
}
