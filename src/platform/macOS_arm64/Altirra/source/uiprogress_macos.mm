#import <AppKit/AppKit.h>
#include <uiprogress_macos.h>
#include <uiprogressmodel.h>
#include <at/atnativeui/progress.h>
#include <vd2/system/Error.h>
#include <vd2/system/strutil.h>
#include <algorithm>
#include <atomic>
#include <exception>
#include <mutex>
#include <thread>
#include <chrono>

@interface ATMacProgressActions : NSObject <NSWindowDelegate> {
@public
	void *mpOwner;
	void (*mpCancel)(void *);
	NSButton *mpCancelButton;
}
-(void)cancel:(id)sender;
-(void)parentClosed:(NSNotification *)notification;
@end

@implementation ATMacProgressActions
-(void)cancel:(id)sender {
	if(mpCancelButton && !mpCancelButton.enabled) return;
	mpCancelButton.enabled=NO; mpCancelButton.title=@"Cancelling…";
	if(mpCancel) mpCancel(mpOwner);
}
-(BOOL)windowShouldClose:(NSWindow *)sender { [self cancel:nil]; return NO; }
-(void)parentClosed:(NSNotification *)notification { [self cancel:nil]; }
@end

namespace {
NSString *WideString(const wchar_t *text) {
	const VDStringA utf8=VDTextWToU8(text ? text : L"",-1);
	return [NSString stringWithUTF8String:utf8.c_str()] ?: @"";
}
uint32 GetNowMilliseconds() {
	const auto elapsed=std::chrono::steady_clock::now().time_since_epoch();
	return (uint32)std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();
}
}

class ATMacProgressPanel {
public:
	ATMacProgressPanel()=default;
	ATMacProgressPanel(const ATMacProgressPanel&)=delete;
	ATMacProgressPanel& operator=(const ATMacProgressPanel&)=delete;
	~ATMacProgressPanel() { Close(); }

	bool Open(NSWindow *parent,NSString *description,void *owner,void (*cancel)(void *)) {
		if(![NSThread isMainThread]) return false;
		if(parent && (!parent.visible || parent.isMiniaturized)) return false;
		mpParent=[parent retain];
		mpPanel=[[NSPanel alloc] initWithContentRect:NSMakeRect(0,0,440,178) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO];
		if(!mpPanel) return false;
		mpPanel.releasedWhenClosed=NO; mpPanel.identifier=@"altirra.progress"; mpPanel.title=@"Altirra Status"; mpPanel.delegate=nil; mpPanel.minSize=NSMakeSize(400,165);
		NSView *content=mpPanel.contentView;
		mpDescription=[NSTextField labelWithString:description ?: @""]; mpDescription.identifier=@"altirra.progress.description"; mpDescription.lineBreakMode=NSLineBreakByWordWrapping; mpDescription.maximumNumberOfLines=0; mpDescription.preferredMaxLayoutWidth=396;
		mpStatus=[NSTextField labelWithString:@""]; mpStatus.identifier=@"altirra.progress.status"; mpStatus.lineBreakMode=NSLineBreakByTruncatingTail;
		mpIndicator=[[[NSProgressIndicator alloc] initWithFrame:NSZeroRect] autorelease]; mpIndicator.identifier=@"altirra.progress.indicator"; mpIndicator.style=NSProgressIndicatorStyleBar; mpIndicator.indeterminate=YES; [mpIndicator startAnimation:nil];
		mpCancelButton=[NSButton buttonWithTitle:@"Cancel" target:nil action:nil]; mpCancelButton.identifier=@"altirra.progress.cancel";
		for(NSView *view in @[mpDescription,mpStatus,mpIndicator,mpCancelButton]) { view.translatesAutoresizingMaskIntoConstraints=NO; [content addSubview:view]; }
		[NSLayoutConstraint activateConstraints:@[
			[mpDescription.leadingAnchor constraintEqualToAnchor:content.leadingAnchor constant:18],[mpDescription.trailingAnchor constraintEqualToAnchor:content.trailingAnchor constant:-18],[mpDescription.topAnchor constraintEqualToAnchor:content.topAnchor constant:18],
			[mpStatus.leadingAnchor constraintEqualToAnchor:mpDescription.leadingAnchor],[mpStatus.trailingAnchor constraintEqualToAnchor:mpDescription.trailingAnchor],[mpStatus.topAnchor constraintEqualToAnchor:mpDescription.bottomAnchor constant:10],
			[mpIndicator.leadingAnchor constraintEqualToAnchor:mpDescription.leadingAnchor],[mpIndicator.trailingAnchor constraintEqualToAnchor:mpDescription.trailingAnchor],[mpIndicator.topAnchor constraintEqualToAnchor:mpStatus.bottomAnchor constant:12],[mpIndicator.heightAnchor constraintEqualToConstant:18],
			[mpCancelButton.trailingAnchor constraintEqualToAnchor:content.trailingAnchor constant:-18],[mpCancelButton.bottomAnchor constraintEqualToAnchor:content.bottomAnchor constant:-14]
		]];
		mpActions=[[ATMacProgressActions alloc] init]; mpActions->mpOwner=owner; mpActions->mpCancel=cancel; mpActions->mpCancelButton=mpCancelButton; mpCancelButton.target=mpActions; mpCancelButton.action=@selector(cancel:); mpPanel.delegate=mpActions;
		if(parent) [[NSNotificationCenter defaultCenter] addObserver:mpActions selector:@selector(parentClosed:) name:NSWindowWillCloseNotification object:parent];
		if(parent && !parent.attachedSheet && !NSApp.modalWindow) {
			mbSheet=YES; [parent beginSheet:mpPanel completionHandler:nil];
		} else {
			mModalSession=[NSApp beginModalSessionForWindow:mpPanel];
			if(!mModalSession) { Close(); return false; }
			[mpPanel makeKeyAndOrderFront:nil];
		}
		return true;
	}

	void Pump() {
		if(!mpPanel || ![NSThread isMainThread]) return;
		const auto deadline=std::chrono::steady_clock::now()+std::chrono::milliseconds(6);
		for(unsigned pass=0;pass<8 && mpPanel;++pass) {
			if(mpParent && (!mpParent.visible || mpParent.isMiniaturized) && mpActions->mpCancel) mpActions->mpCancel(mpActions->mpOwner);
			if(mModalSession) [NSApp runModalSession:mModalSession];
			NSRunLoopMode mode=mModalSession ? NSModalPanelRunLoopMode : NSDefaultRunLoopMode;
			CFRunLoopRunInMode((CFStringRef)mode,0.001,false);
			if(!mpPanel) break;
			NSEvent *event=[NSApp nextEventMatchingMask:NSEventMaskAny untilDate:NSDate.date inMode:mode dequeue:YES];
			if(event) [NSApp sendEvent:event];
			// AppKit can stop the first turn while presenting/ending a sheet.
			// Take another turn before applying the bounded message-pump budget.
			if(pass>=1 && std::chrono::steady_clock::now()>=deadline) break;
		}
		[NSApp updateWindows];
	}

	void Close() {
		if(!mpPanel) return;
		[[NSNotificationCenter defaultCenter] removeObserver:mpActions];
		mpPanel.delegate=nil;
		if(mbSheet && mpParent && mpParent.attachedSheet==mpPanel) [NSApp endSheet:mpPanel returnCode:NSModalResponseStop];
		if(mModalSession) { [NSApp endModalSession:mModalSession]; mModalSession=nil; }
		[mpPanel orderOut:nil]; [mpPanel close]; [mpPanel release]; mpPanel=nil;
		[mpActions release]; mpActions=nil;
		[mpParent release]; mpParent=nil;
		mpDescription=nil; mpStatus=nil; mpIndicator=nil; mpCancelButton=nil; mbSheet=NO;
	}

	void SetSynchronous(const ATUIProgressState& state) {
		if(!mpPanel) return;
		mpDescription.stringValue=WideString(state.GetDescription().c_str());
		mpStatus.stringValue=WideString(state.GetStatus().c_str());
		mpIndicator.indeterminate=NO; [mpIndicator stopAnimation:nil]; mpIndicator.minValue=0; mpIndicator.maxValue=std::max<uint32>(1,state.GetBarRange()); mpIndicator.doubleValue=std::min<uint32>(state.GetBarValue(),(uint32)mpIndicator.maxValue);
	}

	void SetTask(const ATUIProgressTaskSnapshot& snapshot) {
		if(!mpPanel) return;
		if(snapshot.mbProgressUpdate) {
			const int position=ATUIGetProgressPosition(snapshot.mProgress);
			if(position<0) { if(!mpIndicator.isIndeterminate) { mpIndicator.indeterminate=YES; [mpIndicator startAnimation:nil]; } }
			else { if(mpIndicator.isIndeterminate) [mpIndicator stopAnimation:nil]; mpIndicator.indeterminate=NO; mpIndicator.minValue=0; mpIndicator.maxValue=4096; mpIndicator.doubleValue=position; }
		}
		if(snapshot.mbStatusUpdate) mpStatus.stringValue=WideString(snapshot.mStatus.c_str());
	}

	NSWindow *GetPanel() const { return mpPanel; }

private:
	NSPanel *mpPanel=nullptr;
	NSWindow *mpParent=nullptr;
	ATMacProgressActions *mpActions=nil;
	NSTextField *mpDescription=nil;
	NSTextField *mpStatus=nil;
	NSProgressIndicator *mpIndicator=nil;
	NSButton *mpCancelButton=nil;
	NSModalSession mModalSession=nullptr;
	bool mbSheet=false;
};

namespace {
NSWindow *ResolveParent(NSWindow *explicitParent) {
	NSWindow *parent=explicitParent ? explicitParent : (NSWindow *)ATUIGetProgressParent();
	if(!parent || !parent.visible || parent.isMiniaturized) return nil;
	NSWindow *modal=NSApp.modalWindow;
	if(modal && modal.visible && !modal.isMiniaturized) return modal;
	while(parent.attachedSheet && parent.attachedSheet.visible) parent=parent.attachedSheet;
	return parent;
}
bool HasProgressParent(NSWindow *explicitParent) { return explicitParent || ATUIGetProgressParent(); }
void CancelSync(void *owner) { static_cast<ATUIProgressState *>(owner)->Cancel(); }
struct ATMacProgressTaskRun {
	ATUIProgressTaskState mState;
	std::atomic<bool> mbCancelled { false };
	std::atomic<bool> mbDone { false };
	std::mutex mErrorMutex;
	std::exception_ptr mError;
	void Cancel() { mbCancelled.store(true,std::memory_order_release); mState.RequestCancellation(); }
};
void CancelTask(void *owner) { static_cast<ATMacProgressTaskRun *>(owner)->Cancel(); }
class ATMacProgressThreadJoin {
public:
	ATMacProgressThreadJoin(std::thread& thread,ATMacProgressTaskRun& run) : mThread(thread),mRun(run) {}
	ATMacProgressThreadJoin(const ATMacProgressThreadJoin&)=delete;
	ATMacProgressThreadJoin& operator=(const ATMacProgressThreadJoin&)=delete;
	~ATMacProgressThreadJoin() { JoinNoThrow(); }
	void Join() { if(mThread.joinable()) mThread.join(); }
private:
	void JoinNoThrow() noexcept { if(mThread.joinable()) { mRun.Cancel(); try { mThread.join(); } catch(...) {} } }
	std::thread& mThread;
	ATMacProgressTaskRun& mRun;
};
}

class ATMacProgressHandlerImpl final : public ATMacProgressHandler {
public:
	explicit ATMacProgressHandlerImpl(VDGUIHandle parent) : mpExplicitParent((NSWindow *)parent) { [mpExplicitParent retain]; }
	~ATMacProgressHandlerImpl() override { Reset(); [mpExplicitParent release]; }

	void Begin(uint32 total,const wchar_t *status,const wchar_t *description) override {
		if(![NSThread isMainThread]) return;
		if(mNestingCount++) return;
		mState.Begin(total,status,description);
		const uint64 generation=++mGeneration;
		auto dialog=std::make_shared<ATMacProgressPanel>(); mpDialog=dialog;
		NSWindow *parent=ResolveParent(mpExplicitParent);
		if(HasProgressParent(mpExplicitParent) && !parent) { mState.Cancel(); mpDialog.reset(); return; }
		if(!dialog->Open(parent,WideString(description),&mState,CancelSync)) { if(HasProgressParent(mpExplicitParent)) mState.Cancel(); if(mGeneration==generation) mpDialog.reset(); return; }
		if(mGeneration==generation && mNestingCount) dialog->SetSynchronous(mState);
		else dialog->Close();
	}
	void BeginF(uint32 total,const wchar_t *status,const wchar_t *descriptionFormat,va_list args) override {
		VDStringW description; description.append_vsprintf(descriptionFormat,args); Begin(total,status,description.c_str());
	}
	void Update(uint32 value) override {
		if(![NSThread isMainThread] || mNestingCount!=1) return;
		if(!mState.Update(value,GetNowMilliseconds())) return;
		if(mpDialog) { auto dialog=mpDialog; dialog->SetSynchronous(mState); dialog->Pump(); }
		if(mState.IsCancelled()) throw MyUserAbortError();
	}
	bool CheckForCancellationOrStatus() override {
		if(![NSThread isMainThread] || mNestingCount!=1) return false;
		if(mpDialog) { auto dialog=mpDialog; dialog->Pump(); }
		if(mState.IsCancelled()) throw MyUserAbortError();
		return mState.CheckForCancellationOrStatus(GetNowMilliseconds());
	}
	void UpdateStatus(const wchar_t *message) override {
		if(![NSThread isMainThread] || mNestingCount!=1) return;
		mState.UpdateStatus(message);
		if(mpDialog) { auto dialog=mpDialog; dialog->SetSynchronous(mState); dialog->Pump(); }
	}
	void End() override {
		if(![NSThread isMainThread] || !mNestingCount) return;
		if(!--mNestingCount) { ++mGeneration; mpDialog.reset(); }
	}
	bool RunTask(const wchar_t *description,const vdfunction<void(IATTaskProgressContext&)>& function) override {
		if(![NSThread isMainThread]) return false;
		ATMacProgressTaskRun run; run.mState.Reset();
		ATMacProgressPanel dialog;
		NSWindow *parent=ResolveParent(mpExplicitParent);
		if(HasProgressParent(mpExplicitParent) && !parent) { run.Cancel(); return true; }
		if(!dialog.Open(parent,WideString(description),&run,CancelTask)) {
			if(parent && (!parent.visible || parent.isMiniaturized)) { run.Cancel(); return true; }
			dialog.Close(); return false;
		}
		if(run.mbCancelled.load(std::memory_order_acquire)) { dialog.Close(); return true; }
		std::thread worker([&] {
			@autoreleasepool {
				try { function(run.mState); }
				catch(const MyUserAbortError&) { run.mbCancelled.store(true,std::memory_order_release); }
				catch(const VDException& e) { if(e.visible()) { std::lock_guard<std::mutex> lock(run.mErrorMutex); run.mError=std::current_exception(); } }
				catch(...) { std::lock_guard<std::mutex> lock(run.mErrorMutex); run.mError=std::current_exception(); }
			}
			run.mbDone.store(true,std::memory_order_release);
		});
		ATMacProgressThreadJoin joinGuard(worker,run);
		uint32 lastStatusUpdate=GetNowMilliseconds();
		while(!run.mbDone.load(std::memory_order_acquire)) {
			const uint32 now=GetNowMilliseconds();
			if((uint32)(now-lastStatusUpdate)>=100) { lastStatusUpdate=now; run.mState.RequestStatusUpdate(); }
			dialog.Pump();
			ATUIProgressTaskSnapshot snapshot;
			if(run.mState.TakeUpdate(snapshot)) dialog.SetTask(snapshot);
		}
		joinGuard.Join();
		ATUIProgressTaskSnapshot snapshot;
		if(run.mState.TakeUpdate(snapshot)) dialog.SetTask(snapshot);
		dialog.Close();
		if(run.mError) std::rethrow_exception(run.mError);
		return true;
	}
	void Reset() override {
		if(![NSThread isMainThread]) return;
		++mGeneration; mNestingCount=0; mpDialog.reset();
	}
private:
	NSWindow *mpExplicitParent=nil;
	uint32 mNestingCount=0;
	ATUIProgressState mState;
	std::shared_ptr<ATMacProgressPanel> mpDialog;
	uint64 mGeneration=0;
};

std::unique_ptr<ATMacProgressHandler> ATCreateMacProgressHandler(VDGUIHandle parent) {
	return std::make_unique<ATMacProgressHandlerImpl>(parent);
}
