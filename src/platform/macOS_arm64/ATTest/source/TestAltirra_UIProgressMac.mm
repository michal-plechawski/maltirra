#import <AppKit/AppKit.h>
#include <uiprogress_macos.h>
#include <at/attest/portabletest.h>
#include <at/atcore/progress.h>
#include <vd2/system/Error.h>
#include <atomic>
#include <chrono>
#include <thread>

namespace {
struct ActivationScope {
	NSApplication *mApplication=NSApplication.sharedApplication;
	NSApplicationActivationPolicy mPrevious=mApplication.activationPolicy;
	bool Enable() { return [mApplication setActivationPolicy:NSApplicationActivationPolicyRegular] && ([mApplication finishLaunching], [mApplication activateIgnoringOtherApps:YES], true); }
	~ActivationScope() { [mApplication deactivate]; [mApplication setActivationPolicy:mPrevious]; }
};
NSView *Find(NSView *view,NSString *identifier) {
	if([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(NSView *found=Find(child,identifier)) return found;
	return nil;
}
NSWindow *ProgressWindow() {
	for(NSWindow *window in NSApp.windows.reverseObjectEnumerator) if(window.visible && [window.identifier isEqualToString:@"altirra.progress"]) return window;
	return nil;
}
NSTimer *DriveProgress(NSTimeInterval timeout,void (^step)(NSWindow *,BOOL *),void (^completion)(BOOL)) {
	const CFAbsoluteTime deadline=CFAbsoluteTimeGetCurrent()+timeout;
	__block BOOL driving=NO;
	NSTimer *timer=[[NSTimer timerWithTimeInterval:0.02 repeats:YES block:^(NSTimer *fired) {
		if(driving) return;
		driving=YES;
		@try {
			BOOL completed=NO; NSWindow *window=ProgressWindow();
			if(window) step(window,&completed);
			if(completed) { completion(YES); [fired invalidate]; return; }
			if(CFAbsoluteTimeGetCurrent()>=deadline) { if(window) [(NSButton *)Find(window.contentView,@"altirra.progress.cancel") performClick:nil]; completion(NO); [fired invalidate]; }
		} @finally { driving=NO; }
	}] retain];
	for(NSRunLoopMode mode in @[NSRunLoopCommonModes,NSModalPanelRunLoopMode,NSDefaultRunLoopMode]) [NSRunLoop.mainRunLoop addTimer:timer forMode:mode];
	return timer;
}
void StopDriver(NSTimer *timer) { [timer invalidate]; [timer release]; }
struct ProgressDriver {
	NSTimer *mpTimer=nullptr;
	explicit ProgressDriver(NSTimer *timer) : mpTimer(timer) {}
	~ProgressDriver() { Stop(); }
	void Stop() { if(mpTimer) { StopDriver(mpTimer); mpTimer=nullptr; } }
};
struct ProgressHandlerScope {
	IATProgressHandler *mpPrevious=ATGetProgressHandler();
	explicit ProgressHandlerScope(IATProgressHandler *handler) { ATSetProgressHandler(handler); }
	~ProgressHandlerScope() { ATSetProgressHandler(mpPrevious); }
};
bool WaitForAbort(IATProgressHandler& handler,double timeout) {
	const CFAbsoluteTime deadline=CFAbsoluteTimeGetCurrent()+timeout;
	while(CFAbsoluteTimeGetCurrent()<deadline) {
		try { handler.CheckForCancellationOrStatus(); }
		catch(const MyUserAbortError&) { return true; }
	}
	return false;
}
NSWindow *MakeParent() {
	NSWindow *parent=[[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,320,200) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO] autorelease];
	parent.releasedWhenClosed=NO; [parent center]; [parent makeKeyAndOrderFront:nil]; return parent;
}
}

bool ATTestAltirraUIProgressMacSynchronousNestedClampAndStatus(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable()); auto handler=ATCreateMacProgressHandler();
		handler->Begin(100,L"%u of %u",L"Outer operation");
		NSWindow *window=ProgressWindow(); AT_PORTABLE_TEST_ASSERT(context,window!=nil);
		NSTextField *description=(NSTextField *)Find(window.contentView,@"altirra.progress.description");
		NSProgressIndicator *indicator=(NSProgressIndicator *)Find(window.contentView,@"altirra.progress.indicator");
		NSTextField *status=(NSTextField *)Find(window.contentView,@"altirra.progress.status");
		AT_PORTABLE_TEST_ASSERT(context,[description.stringValue isEqualToString:@"Outer operation"]);
		handler->Begin(2,L"nested %u",L"Nested operation"); handler->Update(200); handler->UpdateStatus(L"Suppressed nested status");
		AT_PORTABLE_TEST_ASSERT(context,[description.stringValue isEqualToString:@"Outer operation"] && indicator.doubleValue==0 && status.stringValue.length==0);
		handler->End(); handler->Update(200);
		AT_PORTABLE_TEST_ASSERT(context,indicator.doubleValue==100 && [status.stringValue isEqualToString:@"100 of 100"]);
		handler->UpdateStatus(L"Waiting for media");
		AT_PORTABLE_TEST_ASSERT(context,[((NSTextField *)Find(window.contentView,@"altirra.progress.status")).stringValue isEqualToString:@"Waiting for media"]);
		handler->End(); AT_PORTABLE_TEST_ASSERT(context,ProgressWindow()==nil);
		handler->Reset();
	}
	return true;
}

bool ATTestAltirraUIProgressMacCancelAndParentClose(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable()); auto handler=ATCreateMacProgressHandler();
		handler->Begin(10,nullptr,L"Cancel me"); __block BOOL clicked=NO;
		ProgressDriver driver(DriveProgress(2.0,^(NSWindow *window,BOOL *done) { [(NSButton *)Find(window.contentView,@"altirra.progress.cancel") performClick:nil]; clicked=YES; *done=YES; },^(BOOL) {}));
		const bool cancelled=WaitForAbort(*handler,1.5); driver.Stop(); handler->End();
		AT_PORTABLE_TEST_ASSERT(context,clicked && cancelled && ProgressWindow()==nil);
		NSWindow *parent=MakeParent(); auto parentHandler=ATCreateMacProgressHandler((VDGUIHandle)parent); parentHandler->Begin(10,nullptr,L"Parent closes"); __block BOOL closed=NO;
		ProgressDriver parentDriver(DriveProgress(2.0,^(NSWindow *window,BOOL *done) { [parent close]; closed=YES; *done=YES; },^(BOOL) {}));
		const bool parentCancelled=WaitForAbort(*parentHandler,1.5); parentDriver.Stop(); parentHandler->End();
		AT_PORTABLE_TEST_ASSERT(context,closed && parentCancelled && ProgressWindow()==nil);
		handler->Reset(); parentHandler->Reset();
	}
	return true;
}

bool ATTestAltirraUIProgressMacWorkerSuccessAndIndeterminate(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable()); auto handler=ATCreateMacProgressHandler(); std::atomic<uint32> calls { 0 };
		std::atomic<bool> sawIndeterminate { false },sawDeterminate { false },sawStatus { false };
		std::atomic<bool> *sawIndeterminatePtr=&sawIndeterminate,*sawDeterminatePtr=&sawDeterminate,*sawStatusPtr=&sawStatus;
		std::atomic<uint32> statusTicks { 0 }; __block BOOL driverCompleted=NO;
		ProgressDriver driver(DriveProgress(3.0,^(NSWindow *window,BOOL *done) {
			NSProgressIndicator *indicator=(NSProgressIndicator *)Find(window.contentView,@"altirra.progress.indicator");
			NSTextField *status=(NSTextField *)Find(window.contentView,@"altirra.progress.status");
			if(indicator.isIndeterminate) sawIndeterminatePtr->store(true,std::memory_order_release); else if(indicator.doubleValue>0) sawDeterminatePtr->store(true,std::memory_order_release);
			if([status.stringValue containsString:@"Reading"]) sawStatusPtr->store(true,std::memory_order_release);
			*done=sawIndeterminatePtr->load(std::memory_order_acquire) && sawDeterminatePtr->load(std::memory_order_acquire) && sawStatusPtr->load(std::memory_order_acquire);
		},^(BOOL ok) { driverCompleted=ok; }));
		const bool succeeded=handler->RunTask(L"Background operation",[&](IATTaskProgressContext& task) {
			++calls; task.SetProgress(-1.0);
			const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(2);
			while(!sawIndeterminate.load(std::memory_order_acquire) && std::chrono::steady_clock::now()<deadline) { if(task.CheckForCancellationOrStatus()) ++statusTicks; std::this_thread::sleep_for(std::chrono::milliseconds(2)); }
			task.SetProgressF(0.65,L"Reading %u",7);
			while((!sawStatus.load(std::memory_order_acquire) || !statusTicks.load(std::memory_order_acquire)) && std::chrono::steady_clock::now()<deadline) { if(task.CheckForCancellationOrStatus()) ++statusTicks; std::this_thread::sleep_for(std::chrono::milliseconds(2)); }
		});
		driver.Stop();
		AT_PORTABLE_TEST_ASSERT(context,succeeded && calls.load()==1);
		AT_PORTABLE_TEST_ASSERT(context,driverCompleted && sawIndeterminate.load() && sawDeterminate.load() && sawStatus.load() && statusTicks.load()>0 && ProgressWindow()==nil);
	}
	return true;
}

bool ATTestAltirraUIProgressMacWorkerCancellationAndVisibleError(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable()); auto handler=ATCreateMacProgressHandler(); std::atomic<uint32> calls { 0 }; __block BOOL cancelledClick=NO;
		std::atomic<uint32> *started=&calls;
		ProgressDriver driver(DriveProgress(2.0,^(NSWindow *window,BOOL *done) {
			if(!started->load(std::memory_order_acquire)) return;
			[(NSButton *)Find(window.contentView,@"altirra.progress.cancel") performClick:nil]; cancelledClick=YES; *done=YES;
		},^(BOOL) {}));
		IATProgressHandler *oldHandler=ATGetProgressHandler();
		{
			ProgressHandlerScope installed(handler.get());
			ATRunTaskWithProgress(L"Cancelable task",[&](IATTaskProgressContext& task) { if(++calls==1) for(;;) { task.CheckForCancellationOrStatus(); std::this_thread::sleep_for(std::chrono::milliseconds(5)); } });
			AT_PORTABLE_TEST_ASSERT(context,ATGetProgressHandler()==handler.get());
		}
		driver.Stop();
		AT_PORTABLE_TEST_ASSERT(context,ATGetProgressHandler()==oldHandler && cancelledClick && calls.load()==1 && ProgressWindow()==nil);
		bool visibleError=false;
		try { handler->RunTask(L"Failing task",[](IATTaskProgressContext&) { throw MyError(L"Visible progress failure"); }); }
		catch(const MyError& e) { visibleError=e.visible(); }
		AT_PORTABLE_TEST_ASSERT(context,visibleError && ProgressWindow()==nil);
		handler->Reset();
	}
	return true;
}

bool ATTestAltirraUIProgressMacParentCloseAndReopen(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable()); NSWindow *parent=MakeParent(); auto handler=ATCreateMacProgressHandler((VDGUIHandle)parent); __block BOOL closed=NO;
		std::atomic<uint32> calls { 0 }; std::atomic<uint32> *started=&calls;
		ProgressDriver driver(DriveProgress(2.0,^(NSWindow *window,BOOL *done) {
			if(!started->load(std::memory_order_acquire)) return;
			[parent close]; closed=YES; *done=YES;
		},^(BOOL) {}));
		const bool completed=handler->RunTask(L"Parent-bound task",[&](IATTaskProgressContext& task) { ++calls; for(;;) { task.CheckForCancellationOrStatus(); std::this_thread::sleep_for(std::chrono::milliseconds(5)); } });
		driver.Stop(); AT_PORTABLE_TEST_ASSERT(context,completed && closed && calls.load()==1 && ProgressWindow()==nil);
		NSWindow *reopened=MakeParent(); auto second=ATCreateMacProgressHandler((VDGUIHandle)reopened); std::atomic<uint32> secondCalls { 0 };
		const bool succeeded=second->RunTask(L"Reopened task",[&](IATTaskProgressContext& task) { ++secondCalls; task.SetProgress(0.5); });
		AT_PORTABLE_TEST_ASSERT(context,succeeded && secondCalls.load()==1 && ProgressWindow()==nil);
		[parent close]; [reopened close];
	}
	return true;
}

bool ATTestAltirraUIProgressMacResetKeepsExplicitParent(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		NSWindow *parent=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,320,200) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
		parent.releasedWhenClosed=NO; [parent makeKeyAndOrderFront:nil];
		auto handler=ATCreateMacProgressHandler(reinterpret_cast<VDGUIHandle>(parent));
		bool firstParent=false,secondParent=false;
		@try {
			handler->Begin(10,nullptr,L"First parent session"); firstParent=ProgressWindow().sheetParent==parent; handler->End(); handler->Reset();
			handler->Begin(10,nullptr,L"Second parent session"); secondParent=ProgressWindow().sheetParent==parent; handler->End();
		} @finally { [parent close]; [parent release]; }
		AT_PORTABLE_TEST_ASSERT(context,firstParent && secondParent && ProgressWindow()==nil);
		handler->Begin(10,nullptr,L"Retained closed parent");
		const bool aborted=WaitForAbort(*handler,1.0); handler->End(); handler->Reset();
		AT_PORTABLE_TEST_ASSERT(context,aborted && ProgressWindow()==nil);
	}
	return true;
}

bool ATTestAltirraUIProgressMacSynchronousUpdatePumpsDueTimer(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable()); NSWindow *parent=MakeParent();
		auto handler=ATCreateMacProgressHandler(reinterpret_cast<VDGUIHandle>(parent)); handler->Begin(10,nullptr,L"Pending UI timer");
		__block BOOL fired=NO;
		NSTimer *timer=[[NSTimer timerWithTimeInterval:0.01 repeats:NO block:^(NSTimer *) { fired=YES; }] retain]; timer.fireDate=NSDate.date;
		for(NSRunLoopMode mode in @[NSRunLoopCommonModes,NSModalPanelRunLoopMode,NSDefaultRunLoopMode]) [NSRunLoop.mainRunLoop addTimer:timer forMode:mode];
		ProgressDriver driver(timer); handler->Update(1); driver.Stop(); handler->End();
		AT_PORTABLE_TEST_ASSERT(context,fired && ProgressWindow()==nil); [parent close];
	}
	return true;
}
