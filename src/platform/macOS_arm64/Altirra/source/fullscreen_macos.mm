#import <AppKit/AppKit.h>
#import <dispatch/dispatch.h>
#include <fullscreen_macos.h>
#include <fullscreenstate.h>
#include <at/atnativeui/uinativewindow.h>
#include <memory>
#include <vector>

namespace {
template<class F> void OnFullscreenMain(F&& fn) {
	if([NSThread isMainThread]) { fn(); return; }
	dispatch_sync(dispatch_get_main_queue(),^{ fn(); });
}

class ATMacFullscreenControllerImpl;
struct FullscreenControllerState : std::enable_shared_from_this<FullscreenControllerState> {
	enum class Notice { WillEnter, DidEnter, WillExit, DidExit, BecameKey, Exposed, Updated, Closing, Failed };
	~FullscreenControllerState() { Detach(false); }
	bool Attach(NSWindow *window,const vdfunction<void()>& stateChanged) {
		Detach(false);
		if(!window || ![NSThread isMainThread]) return false;
		mpWindow=[window retain]; mbAttached=true; ++mGeneration; ++mTransitionToken;
		mState={}; mState.mbActual=ActualFromWindow(); mState.mbRequested=mState.mbActual;
		mState.mbTransitionTarget=mState.mbActual; mStateChanged=stateChanged;
		mOriginalCollectionBehavior=window.collectionBehavior;
		const NSWindowCollectionBehavior mask=NSWindowCollectionBehaviorFullScreenPrimary
			|NSWindowCollectionBehaviorFullScreenAuxiliary|NSWindowCollectionBehaviorFullScreenNone;
		const NSWindowCollectionBehavior oldBits=mOriginalCollectionBehavior&mask;
		if(!(oldBits&(NSWindowCollectionBehaviorFullScreenPrimary|NSWindowCollectionBehaviorFullScreenAuxiliary))) {
			window.collectionBehavior=(mOriginalCollectionBehavior&~mask)|NSWindowCollectionBehaviorFullScreenPrimary;
			mbCollectionBehaviorChanged=true;
		}
		const uint64 generation=mGeneration;
		AddObserver(NSWindowWillEnterFullScreenNotification,Notice::WillEnter,generation);
		AddObserver(NSWindowDidEnterFullScreenNotification,Notice::DidEnter,generation);
		AddObserver(NSWindowWillExitFullScreenNotification,Notice::WillExit,generation);
		AddObserver(NSWindowDidExitFullScreenNotification,Notice::DidExit,generation);
		AddObserver(NSWindowDidBecomeKeyNotification,Notice::BecameKey,generation);
		AddObserver(NSWindowDidExposeNotification,Notice::Exposed,generation);
		AddObserver(NSWindowDidUpdateNotification,Notice::Updated,generation);
		AddObserver(NSWindowWillCloseNotification,Notice::Closing,generation);
		AddObserver([NSString stringWithUTF8String:kATNativeWindowFullscreenFailedNotification],Notice::Failed,generation);
		EmitChanged();
		return mbAttached && mpWindow==window && mGeneration==generation;
	}
	void Detach(bool notify=true) {
		if(!mbAttached && !mpWindow) return;
		const vdfunction<void()> callback=mStateChanged;
		mbAttached=false; ++mGeneration; ++mTransitionToken;
		NSNotificationCenter *center=NSNotificationCenter.defaultCenter;
		for(id observer:mObservers) { [center removeObserver:observer]; [observer release]; }
		mObservers.clear();
		if(mpWindow && mbCollectionBehaviorChanged) {
			const NSWindowCollectionBehavior mask=NSWindowCollectionBehaviorFullScreenPrimary
				|NSWindowCollectionBehaviorFullScreenAuxiliary|NSWindowCollectionBehaviorFullScreenNone;
			mpWindow.collectionBehavior=(mpWindow.collectionBehavior&~mask)|(mOriginalCollectionBehavior&mask);
		}
		mbCollectionBehaviorChanged=false;
		[mpWindow release]; mpWindow=nil;
		mState={}; mStateChanged=nullptr;
		if(notify) EmitCallback(callback);
	}
	void SetRequested(bool enabled) {
		if(!mbAttached || !mpWindow) return;
		const bool oldRequested=mState.mbRequested;
		const ATFullscreenAction action=ATRequestFullscreen(mState,enabled,CanTransition());
		if(action!=ATFullscreenAction::None) StartTransition(action,false);
		else if(oldRequested!=mState.mbRequested) EmitChanged();
	}
	bool GetRequested() const { return mbAttached && mState.mbRequested; }
	bool IsActualFullscreen() const { return mbAttached && mState.mbActual; }
	bool IsTransitioning() const { return mbAttached && mState.mbTransitioning; }
	void Update() {
		if(!mbAttached || !mpWindow) return;
		const ATFullscreenAction action=ATReconcileFullscreen(mState,CanTransition());
		if(action!=ATFullscreenAction::None) StartTransition(action,false);
	}
	void OnNotice(Notice notice,uint64 generation,NSNotification *notification) {
		if(!mbAttached || !mpWindow || generation!=mGeneration || notification.object!=mpWindow) return;
		struct NoticeGuard { unsigned& depth; explicit NoticeGuard(unsigned& d):depth(d) { ++depth; } ~NoticeGuard() { --depth; } } noticeGuard(mNoticeDepth);
		switch(notice) {
			case Notice::WillEnter: case Notice::WillExit: {
				ATNotifyFullscreenWillChange(mState,notice==Notice::WillEnter);
				ScheduleWatchdog(++mTransitionToken);
				EmitChanged();
				break;
			}
			case Notice::DidEnter: case Notice::DidExit: {
				const uint64 token=++mTransitionToken;
				const ATFullscreenAction next=ATNotifyFullscreenDidChange(mState,ActualFromWindow(),CanTransition());
				EmitChanged();
				if(mbAttached && generation==mGeneration && token==mTransitionToken && next!=ATFullscreenAction::None) StartTransition(next,true);
				break;
			}
			case Notice::Failed:
				ATNotifyFullscreenFailure(mState,ActualFromWindow()); ++mTransitionToken; EmitChanged(); break;
			case Notice::Closing:
				Detach(true); break;
			case Notice::BecameKey: case Notice::Exposed: case Notice::Updated:
				Update(); break;
		}
	}
	bool CanTransition() const {
		return mbAttached && mpWindow && [NSThread isMainThread] && NSApp.isActive
			&& mpWindow.isVisible && !mpWindow.isMiniaturized;
	}
private:
	static void EmitCallback(const vdfunction<void()>& callback) {
		if(callback) { try { callback(); } catch(...) {} }
	}
	void EmitChanged() const { const vdfunction<void()> callback=mStateChanged; EmitCallback(callback); }
	bool ActualFromWindow() const { return mpWindow && !!(mpWindow.styleMask&NSWindowStyleMaskFullScreen); }
	void AddObserver(NSString *name,Notice notice,uint64 generation) {
		const std::weak_ptr<FullscreenControllerState> weak=shared_from_this();
		id token=[NSNotificationCenter.defaultCenter addObserverForName:name object:mpWindow queue:NSOperationQueue.mainQueue
			usingBlock:^(NSNotification *event) {
				if(const auto state=weak.lock()) state->OnNotice(notice,generation,event);
			}];
		if(token) mObservers.push_back([token retain]);
	}
	void StartTransition(ATFullscreenAction action,bool defer) {
		if(action==ATFullscreenAction::None || !mbAttached || !mpWindow) return;
		const bool target=action==ATFullscreenAction::Enter;
		const uint64 token=++mTransitionToken;
		const uint64 generation=mGeneration;
		EmitChanged();
		if(!mbAttached || !mpWindow || generation!=mGeneration || token!=mTransitionToken) return;
		if(defer || mNoticeDepth) {
			const std::weak_ptr<FullscreenControllerState> weak=shared_from_this();
			dispatch_async(dispatch_get_main_queue(),^{
				if(const auto state=weak.lock()) state->RunDeferredToggle(token,target);
			});
		} else RunDeferredToggle(token,target);
	}
	void RunDeferredToggle(uint64 token,bool target) {
		if(!mbAttached || !mpWindow || token!=mTransitionToken || !mState.mbTransitioning) return;
		if(!CanTransition()) {
			mState.mbTransitioning=false; mState.mbTransitionTarget=mState.mbActual; EmitChanged(); return;
		}
		if(mState.mbTransitionTarget!=target || mState.mbRequested!=target) {
			mState.mbTransitioning=false;
			const ATFullscreenAction next=ATReconcileFullscreen(mState,CanTransition());
			if(next!=ATFullscreenAction::None) StartTransition(next,true);
			else EmitChanged();
			return;
		}
		if(CanTransition()) RunNativeToggle(token,target);
	}
	void RunNativeToggle(uint64 token,bool target) {
		if(!mbAttached || !mpWindow || token!=mTransitionToken || !mState.mbTransitioning
			|| mState.mbTransitionTarget!=target || mState.mbRequested!=target || !CanTransition()) return;
		NSWindow *window=[mpWindow retain];
		[window toggleFullScreen:nil];
		[window release];
		if(mbAttached && mpWindow && token==mTransitionToken && mState.mbTransitioning) ScheduleWatchdog(token);
	}
	void ScheduleWatchdog(uint64 token) {
		const std::weak_ptr<FullscreenControllerState> weak=shared_from_this();
		dispatch_after(dispatch_time(DISPATCH_TIME_NOW,8*NSEC_PER_SEC),dispatch_get_main_queue(),^{
			if(const auto state=weak.lock()) {
				if(state->mbAttached && state->mpWindow && state->mTransitionToken==token && state->mState.mbTransitioning) {
					ATNotifyFullscreenFailure(state->mState,state->ActualFromWindow());
					++state->mTransitionToken; state->EmitChanged();
				}
			}
		});
	}
	NSWindow *mpWindow=nil;
	std::vector<id> mObservers;
	vdfunction<void()> mStateChanged;
	ATFullscreenState mState {};
	NSWindowCollectionBehavior mOriginalCollectionBehavior=0;
	uint64 mGeneration=0;
	uint64 mTransitionToken=0;
	unsigned mNoticeDepth=0;
	bool mbAttached=false;
	bool mbCollectionBehaviorChanged=false;
};

class ATMacFullscreenControllerImpl final : public vdrefcounted<ATMacFullscreenController> {
public:
	bool Attach(VDGUIHandle handle,const vdfunction<void()>& stateChanged) override {
		const vdrefptr<ATMacFullscreenController> pin(this);
		bool result=false;
		OnFullscreenMain([&] {
			id object=reinterpret_cast<id>(handle);
			if([object isKindOfClass:NSWindow.class]) result=mpState->Attach((NSWindow *)object,stateChanged);
			else mpState->Detach();
		});
		return result;
	}
	void Detach() override { const vdrefptr<ATMacFullscreenController> pin(this); auto state=mpState; OnFullscreenMain([&] { state->Detach(); }); }
	void SetRequested(bool enabled) override { const vdrefptr<ATMacFullscreenController> pin(this); auto state=mpState; OnFullscreenMain([&] { state->SetRequested(enabled); }); }
	bool GetRequested() const override { bool result=false; auto state=mpState; OnFullscreenMain([&] { result=state->GetRequested(); }); return result; }
	bool IsActualFullscreen() const override { bool result=false; auto state=mpState; OnFullscreenMain([&] { result=state->IsActualFullscreen(); }); return result; }
	bool IsTransitioning() const override { bool result=false; auto state=mpState; OnFullscreenMain([&] { result=state->IsTransitioning(); }); return result; }
	void Update() override { const vdrefptr<ATMacFullscreenController> pin(this); auto state=mpState; OnFullscreenMain([&] { state->Update(); }); }
	~ATMacFullscreenControllerImpl() override { auto state=mpState; OnFullscreenMain([&] { state->Detach(false); }); }
private:
	std::shared_ptr<FullscreenControllerState> mpState=std::make_shared<FullscreenControllerState>();
};
}

vdrefptr<ATMacFullscreenController> ATCreateMacFullscreenController() {
	return vdrefptr<ATMacFullscreenController>(new ATMacFullscreenControllerImpl);
}
