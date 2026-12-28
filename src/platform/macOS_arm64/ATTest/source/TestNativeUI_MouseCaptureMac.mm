// Native AppKit mouse event metadata and capture lifecycle tests.
#import <AppKit/AppKit.h>
#include <at/attest/portabletest.h>
#include <at/atnativeui/uinativewindow.h>
#include <vd2/system/function.h>
#include <vd2/system/refcount.h>
#include <vector>

namespace {
	struct AppActivationScope {
		NSApplication *mpApplication = [NSApplication sharedApplication];
		NSApplicationActivationPolicy mPreviousPolicy = [mpApplication activationPolicy];
		bool Enable() {
			if (![mpApplication setActivationPolicy:NSApplicationActivationPolicyRegular]) return false;
			[mpApplication finishLaunching];
			[mpApplication activateIgnoringOtherApps:YES];
			return true;
		}
		~AppActivationScope() {
			[mpApplication deactivate];
			[mpApplication setActivationPolicy:mPreviousPolicy];
		}
	};

	struct Counts {
		std::vector<ATNativeInputEvent> mEvents;
		uint32 mCaptureLost = 0, mFocusLost = 0;
	};

	class CaptureTestWindow final : public ATUINativeWindow {
	public:
		explicit CaptureTestWindow(Counts& counts) : mCounts(counts) {}
		vdfunction<void()> mOnCaptureLost;
	protected:
		bool OnInput(const ATNativeInputEvent& event) override { mCounts.mEvents.push_back(event); return true; }
		void OnKillFocus() override { ++mCounts.mFocusLost; }
		void OnMouseCaptureLost() override { ++mCounts.mCaptureLost; if (mOnCaptureLost) mOnCaptureLost(); }
	private:
		Counts& mCounts;
	};

	struct WindowGuard {
		vdrefptr<CaptureTestWindow>& mWindow;
		~WindowGuard() { if (mWindow) { mWindow->ReleaseMouse(); mWindow->Destroy(); } }
	};

	bool PumpUntil(const vdfunction<bool()>& complete) {
		const CFAbsoluteTime deadline = CFAbsoluteTimeGetCurrent() + 1.0;
		NSApplication *const application = [NSApplication sharedApplication];
		while(!complete() && CFAbsoluteTimeGetCurrent() < deadline) {
			@autoreleasepool {
				NSEvent *event = [application nextEventMatchingMask:NSEventMaskAny
					untilDate:[NSDate dateWithTimeIntervalSinceNow:0.01]
					inMode:NSDefaultRunLoopMode dequeue:YES];
				if (event) [application sendEvent:event];
				[application updateWindows];
			}
		}
		return complete();
	}

	NSEvent *PointerEvent(CGEventType type, CGFloat dx, CGFloat dy) {
		CGEventRef cg = CGEventCreateMouseEvent(nullptr, type, CGPointMake(300, 240), kCGMouseButtonLeft);
		CGEventSetIntegerValueField(cg, kCGMouseEventDeltaX, (int64_t)dx);
		CGEventSetIntegerValueField(cg, kCGMouseEventDeltaY, (int64_t)dy);
		NSEvent *event = [NSEvent eventWithCGEvent:cg];
		CFRelease(cg);
		return event;
	}
}

bool ATTestNativeUIMouseCaptureMac(ATPortableTestContext& context) {
	@autoreleasepool {
		AppActivationScope activation;
		AT_PORTABLE_TEST_ASSERT(context, activation.Enable());
		Counts counts;
		vdrefptr<CaptureTestWindow> window(new CaptureTestWindow(counts));
		WindowGuard guard { window };
		AT_PORTABLE_TEST_ASSERT(context, window->CreateWindow({140, 150, 500, 410}, L"Mouse capture test", true));
		[[NSApplication sharedApplication] activateIgnoringOtherApps:YES];
		window->Activate();
		NSWindow *nativeWindow = reinterpret_cast<NSWindow *>(window->GetWindowHandle());
		AT_PORTABLE_TEST_ASSERT(context, PumpUntil([&] { return [nativeWindow isKeyWindow]; }));

		Counts hiddenCounts;
		vdrefptr<CaptureTestWindow> hidden(new CaptureTestWindow(hiddenCounts));
		WindowGuard hiddenGuard { hidden };
		AT_PORTABLE_TEST_ASSERT(context, hidden->CreateWindow({180, 190, 540, 450}, L"Hidden mouse capture test", false));
		AT_PORTABLE_TEST_ASSERT(context, !hidden->CaptureMouse(true) && !hidden->IsMouseCaptured());

		NSView *view = reinterpret_cast<NSView *>(window->GetClientViewHandle());
		NSEvent *move = PointerEvent(kCGEventMouseMoved, 7, -5);
		[view mouseMoved:move];
		AT_PORTABLE_TEST_ASSERT(context, !counts.mEvents.empty());
		AT_PORTABLE_TEST_ASSERT(context, counts.mEvents.back().mType == ATNativeInputType::PointerMove);
		AT_PORTABLE_TEST_ASSERT(context, counts.mEvents.back().mbHasRelativeMotion);
		AT_PORTABLE_TEST_ASSERT(context, counts.mEvents.back().mDeltaX == (float)[move deltaX]);
		AT_PORTABLE_TEST_ASSERT(context, counts.mEvents.back().mDeltaY == (float)[move deltaY]);
		NSEvent *drag = PointerEvent(kCGEventLeftMouseDragged, -4, 3);
		[view mouseDragged:drag];
		AT_PORTABLE_TEST_ASSERT(context, counts.mEvents.back().mType == ATNativeInputType::PointerMove);
		AT_PORTABLE_TEST_ASSERT(context, counts.mEvents.back().mDeltaX == (float)[drag deltaX]);
		AT_PORTABLE_TEST_ASSERT(context, counts.mEvents.back().mDeltaY == (float)[drag deltaY]);

		CGEventRef scrollCG = CGEventCreateScrollWheelEvent(nullptr, kCGScrollEventUnitPixel, 2, 3, 4);
		AT_PORTABLE_TEST_ASSERT(context, scrollCG != nullptr);
		NSEvent *scroll = [NSEvent eventWithCGEvent:scrollCG];
		CFRelease(scrollCG);
		[view scrollWheel:scroll];
		const auto& scrollPayload = counts.mEvents.back();
		AT_PORTABLE_TEST_ASSERT(context, scrollPayload.mType == ATNativeInputType::Scroll);
		AT_PORTABLE_TEST_ASSERT(context, scrollPayload.mScrollX == (float)[scroll scrollingDeltaX]);
		AT_PORTABLE_TEST_ASSERT(context, scrollPayload.mScrollY == (float)[scroll scrollingDeltaY]);
		AT_PORTABLE_TEST_ASSERT(context, scrollPayload.mbPreciseScroll == [scroll hasPreciseScrollingDeltas]);
		AT_PORTABLE_TEST_ASSERT(context, scrollPayload.mbScrollDirectionInverted == [scroll isDirectionInvertedFromDevice]);

		AT_PORTABLE_TEST_ASSERT(context, window->CaptureMouse(true) && window->IsMouseCaptured());
		AT_PORTABLE_TEST_ASSERT(context, window->CaptureMouse(true) && counts.mCaptureLost == 0);
		window->ReleaseMouse();
		AT_PORTABLE_TEST_ASSERT(context, !window->IsMouseCaptured() && counts.mCaptureLost == 0);

		AT_PORTABLE_TEST_ASSERT(context, window->CaptureMouse(false) && window->IsMouseCaptured());
		window->mOnCaptureLost = [&] { window->ReleaseMouse(); };
		Counts otherCounts;
		vdrefptr<CaptureTestWindow> other(new CaptureTestWindow(otherCounts));
		WindowGuard otherGuard { other };
		AT_PORTABLE_TEST_ASSERT(context, other->CreateWindow({560, 160, 900, 420}, L"Other mouse capture test", true));
		other->Activate();
		AT_PORTABLE_TEST_ASSERT(context, PumpUntil([&] { return !window->IsMouseCaptured(); }));
		AT_PORTABLE_TEST_ASSERT(context, counts.mCaptureLost == 1);
		AT_PORTABLE_TEST_ASSERT(context, counts.mFocusLost > 0);

		other->mOnCaptureLost = [&] { throw 1; };
		AT_PORTABLE_TEST_ASSERT(context, other->CaptureMouse(true));
		window->Activate();
		AT_PORTABLE_TEST_ASSERT(context, PumpUntil([&] { return !other->IsMouseCaptured(); }));
		AT_PORTABLE_TEST_ASSERT(context, otherCounts.mCaptureLost == 1);

		Counts currentCounts, requestedCounts;
		vdrefptr<CaptureTestWindow> current(new CaptureTestWindow(currentCounts));
		vdrefptr<CaptureTestWindow> requested(new CaptureTestWindow(requestedCounts));
		WindowGuard currentGuard { current }, requestedGuard { requested };
		AT_PORTABLE_TEST_ASSERT(context, current->CreateChild(window->GetClientViewHandle(), 17, 15, 15, 90, 60, true));
		AT_PORTABLE_TEST_ASSERT(context, requested->CreateChild(window->GetClientViewHandle(), 18, 30, 30, 90, 60, true));
		current->mOnCaptureLost = [&] { requested->Destroy(); };
		AT_PORTABLE_TEST_ASSERT(context, current->CaptureMouse(true));
		AT_PORTABLE_TEST_ASSERT(context, !requested->CaptureMouse(true));
		AT_PORTABLE_TEST_ASSERT(context, currentCounts.mCaptureLost == 1 && !current->IsMouseCaptured());
		AT_PORTABLE_TEST_ASSERT(context, !requested->IsValid() && !requested->IsMouseCaptured());

		AT_PORTABLE_TEST_ASSERT(context, window->CaptureMouse(true));
		window->Destroy();
		AT_PORTABLE_TEST_ASSERT(context, counts.mCaptureLost == 1 && !window->IsValid());
		other->ReleaseMouse();
	}
	return true;
}
