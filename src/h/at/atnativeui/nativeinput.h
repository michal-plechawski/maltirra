// Platform-independent payloads from native UI event hosts.
#ifndef f_AT_ATNATIVEUI_NATIVEINPUT_H
#define f_AT_ATNATIVEUI_NATIVEINPUT_H

#include <vd2/system/vectors.h>
#include <string>

enum class ATNativeInputType : uint8 {
	KeyDown, KeyUp, Text, Composition, PointerDown, PointerUp, PointerMove, PointerEnter, PointerLeave, Scroll, Touch, Magnify
};
enum ATNativeInputModifiers : uint32 {
	kATNativeInputShift = 1, kATNativeInputControl = 2,
	kATNativeInputAlt = 4, kATNativeInputCommand = 8, kATNativeInputCapsLock = 16, kATNativeInputFunction = 32
};
struct ATNativeInputEvent {
	ATNativeInputType mType = ATNativeInputType::KeyDown;
	uint32 mModifiers = 0;
	// Physical, platform-specific key code, kept separate from Unicode text.
	uint32 mNativeKeyCode = 0;
	uint32 mCodePoint = 0;
	std::u32string mComposition; // Current IME preedit; empty means cleared.
	vdpoint32 mPosition {0, 0}; // Top-left client coordinates in logical units.
	uint32 mButton = 0; // 0=left, 1=right, 2=middle, >=3=auxiliary.
	uint32 mClickCount = 0;
	float mScrollX = 0, mScrollY = 0;
	float mDeltaX = 0, mDeltaY = 0;
	bool mbHasRelativeMotion = false;
	bool mbPreciseScroll = false;
	bool mbScrollDirectionInverted = false;
	bool mbRepeat = false;
	uintptr mPointerId = 0;
	uint8 mTouchPhase = 0; // 0=began, 1=moved, 2=ended, 3=cancelled.
	float mMagnification = 0.0f; // Per-event fractional scale change; NSEvent magnification uses factor 1 + value.
	// True only for a one-character commit produced by this view's current keyDown interpretation.
	bool mbHasKeyOrigin = false;
	// Committed by this view's text input context or active IME preedit; queued
	// delivery still uses the selected character map without requiring key-up.
	bool mbIsTextInputCommit = false;
};

#endif
