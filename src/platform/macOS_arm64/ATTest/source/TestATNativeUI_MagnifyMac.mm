// Actual AppKit magnify selector delivery into native UI input payloads.

#import <AppKit/AppKit.h>
#include <vector>
#include <functional>
#include <at/attest/portabletest.h>
#include <at/atnativeui/uinativewindow.h>
#include <vd2/system/refcount.h>

namespace {
struct MagnifyCounts {
	int mCreated=0, mDestroyed=0, mDeleted=0;
	std::vector<ATNativeInputEvent> mEvents;
};

class MagnifyTestWindow final : public ATUINativeWindow {
public:
	explicit MagnifyTestWindow(MagnifyCounts& counts) : mCounts(counts) {}
	~MagnifyTestWindow() override { ++mCounts.mDeleted; }
	std::function<void()> mOnInput;
protected:
	bool OnCreate() override { ++mCounts.mCreated; return true; }
	void OnDestroy() override { ++mCounts.mDestroyed; }
	bool OnInput(const ATNativeInputEvent& event) override {
		mCounts.mEvents.push_back(event);
		if (mOnInput) mOnInput();
		return true;
	}
private:
	MagnifyCounts& mCounts;
};

struct DestroyMagnifyWindow {
	vdrefptr<MagnifyTestWindow>& mWindow;
	~DestroyMagnifyWindow() { if (mWindow) mWindow->Destroy(); }
};

struct ReleaseMagnifyView {
	NSView *mpView;
	~ReleaseMagnifyView() { if (mpView) [mpView release]; }
};
}

@interface ATTestMagnifyEvent : NSEvent {
@public
	NSPoint mLocation;
	NSEventModifierFlags mFlags;
	CGFloat mDelta;
}
-(id)initWithLocation:(NSPoint)location magnification:(CGFloat)delta modifiers:(NSEventModifierFlags)flags;
@end
@implementation ATTestMagnifyEvent
-(id)initWithLocation:(NSPoint)location magnification:(CGFloat)delta modifiers:(NSEventModifierFlags)flags {
	self=[super init];
	if(self) { mLocation=location; mDelta=delta; mFlags=flags; }
	return self;
}
-(NSEventType)type { return NSEventTypeMagnify; }
-(NSPoint)locationInWindow { return mLocation; }
-(NSEventModifierFlags)modifierFlags { return mFlags; }
-(CGFloat)magnification { return mDelta; }
@end

bool ATTestNativeUIMagnifyMac(ATPortableTestContext& context) {
	static_assert((uint8)ATNativeInputType::Touch==10);
	static_assert((uint8)ATNativeInputType::Magnify==11);
	@autoreleasepool {
		MagnifyCounts rootCounts, childCounts;
		vdrefptr<MagnifyTestWindow> root(new MagnifyTestWindow(rootCounts));
		vdrefptr<MagnifyTestWindow> child(new MagnifyTestWindow(childCounts));
		DestroyMagnifyWindow rootGuard { root }, childGuard { child };
		AT_PORTABLE_TEST_ASSERT(context,root->CreateWindow({120,130,440,350},L"Native magnification test"));
		AT_PORTABLE_TEST_ASSERT(context,child->CreateChild(root->GetClientViewHandle(),1,23,31,80,60));
		NSView *view=reinterpret_cast<NSView *>(child->GetClientViewHandle());
		const NSPoint windowPoint=[view convertPoint:NSMakePoint(7,11) toView:nil];
		ATTestMagnifyEvent *positive=[[[ATTestMagnifyEvent alloc] initWithLocation:windowPoint magnification:0.125
			modifiers:NSEventModifierFlagShift|NSEventModifierFlagOption|NSEventModifierFlagCommand] autorelease];
		[view magnifyWithEvent:positive];
		AT_PORTABLE_TEST_ASSERT(context,childCounts.mEvents.size()==1);
		const ATNativeInputEvent& first=childCounts.mEvents.back();
		AT_PORTABLE_TEST_ASSERT(context,first.mType==ATNativeInputType::Magnify && first.mMagnification==0.125f);
		AT_PORTABLE_TEST_ASSERT(context,first.mPosition.x==7 && first.mPosition.y==11);
		AT_PORTABLE_TEST_ASSERT(context,first.mModifiers==(kATNativeInputShift|kATNativeInputAlt|kATNativeInputCommand));
		ATTestMagnifyEvent *zero=[[[ATTestMagnifyEvent alloc] initWithLocation:windowPoint magnification:0
			modifiers:NSEventModifierFlagControl] autorelease];
		[view magnifyWithEvent:zero];
		AT_PORTABLE_TEST_ASSERT(context,childCounts.mEvents.back().mType==ATNativeInputType::Magnify);
		AT_PORTABLE_TEST_ASSERT(context,childCounts.mEvents.back().mMagnification==0.0f);
		AT_PORTABLE_TEST_ASSERT(context,childCounts.mEvents.back().mModifiers==kATNativeInputControl);
		ATTestMagnifyEvent *negative=[[[ATTestMagnifyEvent alloc] initWithLocation:windowPoint magnification:-0.375
			modifiers:NSEventModifierFlagCapsLock] autorelease];
		[view magnifyWithEvent:negative];
		AT_PORTABLE_TEST_ASSERT(context,childCounts.mEvents.back().mMagnification==-0.375f);
		AT_PORTABLE_TEST_ASSERT(context,childCounts.mEvents.back().mModifiers==kATNativeInputCapsLock);

		// Destroy the native owner and release the external view reference during
		// OnInput. The receiver pin must keep the active AppKit callback alive.
		MagnifyCounts dyingCounts;
		vdrefptr<MagnifyTestWindow> dying(new MagnifyTestWindow(dyingCounts));
		DestroyMagnifyWindow dyingGuard { dying };
		AT_PORTABLE_TEST_ASSERT(context,dying->CreateChild(root->GetClientViewHandle(),2,0,0,40,40));
		NSView *dyingView=[reinterpret_cast<NSView *>(dying->GetClientViewHandle()) retain];
		ReleaseMagnifyView dyingViewGuard { dyingView };
		dying->mOnInput=[&] {
			NSView *releaseTarget=dyingViewGuard.mpView;
			dyingViewGuard.mpView=nil;
			[releaseTarget release];
			dying->Destroy();
			dying=nullptr;
		};
		ATTestMagnifyEvent *duringDestroy=[[[ATTestMagnifyEvent alloc] initWithLocation:windowPoint magnification:-0.2 modifiers:0] autorelease];
		[dyingView magnifyWithEvent:duringDestroy];
		AT_PORTABLE_TEST_ASSERT(context,dyingCounts.mEvents.size()==1 && dyingCounts.mEvents.back().mMagnification==-0.2f);
		AT_PORTABLE_TEST_ASSERT(context,dyingCounts.mDestroyed==1 && dyingCounts.mDeleted==1 && !dying);
		return true;
	}
}
