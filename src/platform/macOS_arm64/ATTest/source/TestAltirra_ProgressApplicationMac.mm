// Progress and cancellation through real cassette imports in the native application.
#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <cassette.h>
#include <at/atcore/progress.h>
#include <at/atnativeui/progress.h>
#include <at/atio/cassetteimage.h>
#include <at/attest/portabletest.h>
#include <vd2/system/Error.h>
#include <vd2/system/file.h>
#include <vd2/system/registrymemory.h>
#include <vd2/system/strutil.h>
#include <cstdio>

namespace {
struct HandlerScope {
	IATProgressHandler *previous=ATGetProgressHandler();
	explicit HandlerScope(IATProgressHandler *handler) { ATSetProgressHandler(handler); }
	~HandlerScope() { ATSetProgressHandler(previous); }
};
struct ActivationScope {
	NSApplication *app=NSApplication.sharedApplication;
	NSApplicationActivationPolicy previous=app.activationPolicy;
	bool Enable() { if(![app setActivationPolicy:NSApplicationActivationPolicyRegular]) return false; [app finishLaunching]; [app activateIgnoringOtherApps:YES]; return true; }
	~ActivationScope() { [app deactivate]; [app setActivationPolicy:previous]; }
};
struct ParentWindow {
	NSWindow *window=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,320,200) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
	ParentWindow() { window.releasedWhenClosed=NO; }
	~ParentWindow() { [window close]; [window release]; }
};
struct MachineState {
	uint64 tick=0; uint16 pc=0; uint32 cold=0; bool paused=false,running=false;
	explicit MachineState(ATSimulator& sim):tick(sim.GetScheduler()->GetTick64()),pc(sim.GetCPU().GetPC()),cold(sim.GetColdStartId()),paused(sim.IsPaused()),running(sim.IsRunning()) {}
	MachineState()=default;
	bool Equals(ATSimulator& sim) const { return sim.GetScheduler()->GetTick64()==tick && sim.GetCPU().GetPC()==pc && sim.GetColdStartId()==cold && sim.IsPaused()==paused && sim.IsRunning()==running; }
};
class HostProgress final : public IATProgressHandler {
public:
	ATMacApplication *app=nullptr;
	VDGUIHandle expectedParent=nullptr;
	bool parentCorrect=true,handlerCorrect=true,guestUnchanged=true,throwVisible=false;
	uint32 begins=0,updates=0,ends=0;
	VDStringW description;
	void Begin(uint32,const wchar_t *,const wchar_t *desc) override { ++begins; description=desc ? desc : L""; Inspect(); }
	void BeginF(uint32 total,const wchar_t *status,const wchar_t *format,va_list args) override { VDStringW text; text.append_vsprintf(format,args); Begin(total,status,text.c_str()); }
	void Update(uint32) override { ++updates; Inspect(); if(throwVisible) throw MyError("Expected progress application fixture error"); }
	bool CheckForCancellationOrStatus() override { Inspect(); return false; }
	void UpdateStatus(const wchar_t *) override { Inspect(); }
	void End() override { ++ends; Inspect(); }
	bool RunTask(const wchar_t *,const vdfunction<void(IATTaskProgressContext&)>&) override { return false; }
private:
	void Inspect() {
		if(!app) return;
		parentCorrect=parentCorrect && ATUIGetProgressParent()==expectedParent;
		handlerCorrect=handlerCorrect && ATGetProgressHandler()==this;
		MachineState before(app->GetSimulator()); app->Advance(0.1); guestUnchanged=guestUnchanged && before.Equals(app->GetSimulator());
	}
};
struct CassetteFile {
	NSString *directory=nil,*path=nil;
	explicit CassetteFile(uint8 value=0x52) {
		directory=[[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString] copy];
		[[NSFileManager defaultManager] createDirectoryAtPath:directory withIntermediateDirectories:YES attributes:nil error:nil];
		path=[[directory stringByAppendingPathComponent:@"progress.cas"] copy];
		vdrefptr<IATCassetteImage> image; ATCreateNewCassetteImage(~image);
		ATCassetteWriteCursor cursor{}; image->WriteBlankData(cursor,1800,false); image->WriteStdData(cursor,value,600,false);
		VDFileStream output(Wide().c_str(),nsVDFile::kWrite|nsVDFile::kCreateAlways); ATSaveCassetteImageCAS(output,image);
	}
	~CassetteFile() { [[NSFileManager defaultManager] removeItemAtPath:directory error:nil]; [path release]; [directory release]; }
	VDStringW Wide() const { return VDTextU8ToW(path.fileSystemRepresentation,-1); }
};
struct Fixture {
	IVDRegistryProvider *previous=VDGetRegistryProvider(); VDStringA previousKey{VDRegistryAppKey::getDefaultKey()}; VDRegistryProviderMemory registry;
	vdrefptr<ATMacApplication> app=ATCreateMacApplication();
	NSWindow *window=nil;
	Fixture() { VDSetRegistryProvider(&registry); VDRegistryAppKey::setDefaultKey("NativeProgressApplicationTests"); }
	~Fixture() { app->Destroy(); VDRegistryAppKey::setDefaultKey(previousKey.c_str()); VDSetRegistryProvider(previous); }
	bool Create(bool visible=true,bool panels=true) {
		ATMacApplicationOptions o; o.visible=visible; o.runTimer=false; o.observeApplicationActivity=false; o.persistPreferences=false; o.muted=true; o.allowFilePanels=panels;
		app->Create(o); window=reinterpret_cast<NSWindow *>(app->GetWindow().GetWindowHandle());
		if(visible && panels && NSApp.activationPolicy==NSApplicationActivationPolicyRegular) {
			const CFAbsoluteTime deadline=CFAbsoluteTimeGetCurrent()+3;
			while((!NSApp.isActive || !window.isKeyWindow) && CFAbsoluteTimeGetCurrent()<deadline) {
				[NSApp activateIgnoringOtherApps:YES]; [window makeKeyAndOrderFront:nil];
				NSEvent *event=[NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate dateWithTimeIntervalSinceNow:0.01] inMode:NSDefaultRunLoopMode dequeue:YES];
				if(event) [NSApp sendEvent:event]; [NSApp updateWindows];
			}
			return NSApp.isActive && window.isKeyWindow;
		}
		return true;
	}
	bool MountOld(const CassetteFile& file) { HostProgress silent; HandlerScope handler(&silent); return app->OpenFile(file.Wide().c_str(),false,false)==ATMacMediaResult::Loaded; }
};
NSView *Find(NSView *view,NSString *identifier) {
	if([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(NSView *found=Find(child,identifier)) return found;
	return nil;
}
NSWindow *ProgressWindow(NSWindow *parent) {
	NSWindow *modal=NSApp.modalWindow;
	if(modal.visible && [modal.identifier isEqualToString:@"altirra.progress"]) return modal;
	if(parent.attachedSheet.visible && [parent.attachedSheet.identifier isEqualToString:@"altirra.progress"]) return parent.attachedSheet;
	for(NSWindow *window in NSApp.windows.reverseObjectEnumerator)
		if(window.visible && [window.identifier isEqualToString:@"altirra.progress"] && (window.sheetParent==parent || window.parentWindow==parent)) return window;
	return nil;
}
bool AnyProgressWindow() {
	for(NSWindow *window in NSApp.windows) if(window.visible && [window.identifier isEqualToString:@"altirra.progress"]) return true;
	return false;
}
}

@interface ATProgressApplicationDriver : NSObject {
@public
	ATMacApplication *app;
	NSWindow *parent;
	IATCassetteImage *oldImage;
	MachineState before;
	NSInteger mode;
	uint32 polls;
	BOOL handlerObserved;
	BOOL seen,finished,timedOut,driving,controlsPresent,guestUnchanged,mediaUnchanged,nestedBlocked,handlerInstalled;
	NSTimeInterval deadline;
}
-(void)fire:(NSTimer *)timer;
@end
@implementation ATProgressApplicationDriver
-(void)fire:(NSTimer *)timer {
	if(finished || driving) return;
	++polls; handlerObserved=handlerObserved || ATGetProgressHandler()!=nullptr;
	NSWindow *window=ProgressWindow(parent);
	if(NSProcessInfo.processInfo.systemUptime>=deadline) { timedOut=YES; finished=YES; [(NSButton *)Find(window.contentView,@"altirra.progress.cancel") performClick:nil]; return; }
	if(!window) return;
	driving=YES;
	@try {
		seen=YES; [window.contentView layoutSubtreeIfNeeded];
		NSView *desc=Find(window.contentView,@"altirra.progress.description"),*status=Find(window.contentView,@"altirra.progress.status"),*indicator=Find(window.contentView,@"altirra.progress.indicator"),*cancel=Find(window.contentView,@"altirra.progress.cancel");
		controlsPresent=desc && status && [indicator isKindOfClass:NSProgressIndicator.class] && [cancel isKindOfClass:NSButton.class] && ((NSButton *)cancel).enabled;
		for(NSView *view in @[desc ?: window.contentView,status ?: window.contentView,indicator ?: window.contentView,cancel ?: window.contentView])
			controlsPresent=controlsPresent && !view.hidden && view.frame.size.width>10 && view.frame.size.height>10 && NSContainsRect(window.contentView.bounds,[view convertRect:view.bounds toView:window.contentView]);
		handlerInstalled=ATGetProgressHandler()!=nullptr;
		mediaUnchanged=app->GetSimulator().GetCassette().GetImage()==oldImage;
		app->Advance(0.1); guestUnchanged=before.Equals(app->GetSimulator());
		nestedBlocked=app->OpenFile(L"/not/a/real/nested-media.cas",false,false)==ATMacMediaResult::Cancelled && !app->QuickSaveState();
		finished=YES;
		if(mode==1) [(NSButton *)cancel performClick:nil];
		else if(mode==2) [parent close];
	} @finally { driving=NO; }
}
@end

namespace {
struct ImportResult { ATMacMediaResult result=ATMacMediaResult::Cancelled; bool aborted=false; };
ImportResult DriveImport(Fixture& f,const CassetteFile& file,ATProgressApplicationDriver *driver) {
	driver->app=f.app; driver->parent=f.window; driver->oldImage=f.app->GetSimulator().GetCassette().GetImage(); driver->before=MachineState(f.app->GetSimulator());
	driver->deadline=NSProcessInfo.processInfo.systemUptime+8;
	NSTimer *timer=[NSTimer timerWithTimeInterval:0.005 target:driver selector:@selector(fire:) userInfo:nil repeats:YES]; timer.fireDate=NSDate.date;
	for(NSRunLoopMode mode in @[NSRunLoopCommonModes,NSModalPanelRunLoopMode,NSDefaultRunLoopMode]) [NSRunLoop.mainRunLoop addTimer:timer forMode:mode];
	ImportResult result;
	@try { try { result.result=f.app->OpenFile(file.Wide().c_str(),false,false); } catch(const MyUserAbortError&) { result.aborted=true; } }
	@finally { [timer invalidate]; }
	if(!driver->seen || driver->timedOut || !driver->controlsPresent || !driver->guestUnchanged || !driver->mediaUnchanged || !driver->nestedBlocked || !driver->handlerInstalled)
		std::fprintf(stderr,"Progress application: mode=%ld polls=%u handlerObserved=%d seen=%d timeout=%d controls=%d unchanged=%d oldMedia=%d nested=%d handler=%d aborted=%d result=%d\n",(long)driver->mode,driver->polls,(int)driver->handlerObserved,(int)driver->seen,(int)driver->timedOut,(int)driver->controlsPresent,(int)driver->guestUnchanged,(int)driver->mediaUnchanged,(int)driver->nestedBlocked,(int)driver->handlerInstalled,(int)result.aborted,(int)result.result);
	return result;
}
bool DriverPassed(ATProgressApplicationDriver *driver) { return driver->seen && driver->finished && !driver->timedOut && driver->controlsPresent && driver->guestUnchanged && driver->mediaUnchanged && driver->nestedBlocked && driver->handlerInstalled; }
}

bool ATTestAltirraProgressApplicationMacRealCASAndRestoration(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable()); HandlerScope handler(nullptr);
		ParentWindow outer; ATUIProgressParentScope parent(reinterpret_cast<VDGUIHandle>(outer.window));
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create()); CassetteFile oldFile(0x31),file(0x52); AT_PORTABLE_TEST_ASSERT(context,f.MountOld(oldFile));
		MachineState before(f.app->GetSimulator());
		ATProgressApplicationDriver *driver=[[[ATProgressApplicationDriver alloc] init] autorelease];
		const auto result=DriveImport(f,file,driver);
		AT_PORTABLE_TEST_ASSERT(context,DriverPassed(driver) && !result.aborted && result.result==ATMacMediaResult::Loaded);
		AT_PORTABLE_TEST_ASSERT(context,before.Equals(f.app->GetSimulator()) && VDStringW(f.app->GetSimulator().GetCassette().GetPath())==file.Wide());
		AT_PORTABLE_TEST_ASSERT(context,!ATGetProgressHandler() && ATUIGetProgressParent()==reinterpret_cast<VDGUIHandle>(outer.window) && !AnyProgressWindow());
	}
	return true;
}

bool ATTestAltirraProgressApplicationMacCancellationIsTransactionalAndReopens(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable()); HandlerScope handler(nullptr);
		ParentWindow outer; ATUIProgressParentScope parent(reinterpret_cast<VDGUIHandle>(outer.window));
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create()); CassetteFile oldFile(0x31),file(0x52); AT_PORTABLE_TEST_ASSERT(context,f.MountOld(oldFile));
		MachineState before(f.app->GetSimulator()); vdrefptr<IATCassetteImage> old(f.app->GetSimulator().GetCassette().GetImage());
		ATProgressApplicationDriver *cancel=[[[ATProgressApplicationDriver alloc] init] autorelease]; cancel->mode=1;
		const auto cancelled=DriveImport(f,file,cancel);
		AT_PORTABLE_TEST_ASSERT(context,DriverPassed(cancel) && (cancelled.aborted || cancelled.result==ATMacMediaResult::Cancelled));
		AT_PORTABLE_TEST_ASSERT(context,old==f.app->GetSimulator().GetCassette().GetImage() && before.Equals(f.app->GetSimulator()) && VDStringW(f.app->GetSimulator().GetCassette().GetPath())==oldFile.Wide());
		AT_PORTABLE_TEST_ASSERT(context,!ATGetProgressHandler() && ATUIGetProgressParent()==reinterpret_cast<VDGUIHandle>(outer.window) && !AnyProgressWindow());
		ATProgressApplicationDriver *reopen=[[[ATProgressApplicationDriver alloc] init] autorelease];
		const auto loaded=DriveImport(f,file,reopen);
		AT_PORTABLE_TEST_ASSERT(context,DriverPassed(reopen) && !loaded.aborted && loaded.result==ATMacMediaResult::Loaded && !AnyProgressWindow());
	}
	return true;
}

bool ATTestAltirraProgressApplicationMacParentCloseDefersDestruction(ATPortableTestContext& context) {
	@autoreleasepool {
		ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable()); HandlerScope handler(nullptr);
		ParentWindow outer; ATUIProgressParentScope parent(reinterpret_cast<VDGUIHandle>(outer.window));
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create()); CassetteFile file(0x52);
		ATProgressApplicationDriver *driver=[[[ATProgressApplicationDriver alloc] init] autorelease]; driver->mode=2;
		const auto result=DriveImport(f,file,driver);
		AT_PORTABLE_TEST_ASSERT(context,DriverPassed(driver) && (result.aborted || result.result==ATMacMediaResult::Cancelled));
		AT_PORTABLE_TEST_ASSERT(context,!f.app->GetWindow().IsValid() && !ATGetProgressHandler() && ATUIGetProgressParent()==reinterpret_cast<VDGUIHandle>(outer.window) && !AnyProgressWindow());
	}
	return true;
}

bool ATTestAltirraProgressApplicationMacPreservesHostHandlerAndErrors(ATPortableTestContext& context) {
	@autoreleasepool {
		[NSApplication sharedApplication]; ParentWindow outer; ATUIProgressParentScope parent(reinterpret_cast<VDGUIHandle>(outer.window));
		for(bool error : {false,true}) {
			Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create()); CassetteFile file; HostProgress host; host.app=f.app; host.expectedParent=reinterpret_cast<VDGUIHandle>(outer.window); host.throwVisible=error; HandlerScope handler(&host);
			MachineState before(f.app->GetSimulator()); bool caught=false; ATMacMediaResult result=ATMacMediaResult::Cancelled;
			try { result=f.app->OpenFile(file.Wide().c_str(),false,false); } catch(const MyError& e) { caught=VDStringA(e.c_str())=="Expected progress application fixture error"; }
			AT_PORTABLE_TEST_ASSERT(context,caught==error && (error || result==ATMacMediaResult::Loaded));
			AT_PORTABLE_TEST_ASSERT(context,host.begins==1 && host.updates>0 && host.ends==1 && host.parentCorrect && host.handlerCorrect && host.guestUnchanged);
			AT_PORTABLE_TEST_ASSERT(context,ATGetProgressHandler()==&host && ATUIGetProgressParent()==reinterpret_cast<VDGUIHandle>(outer.window) && before.Equals(f.app->GetSimulator()) && !AnyProgressWindow());
			if(error) AT_PORTABLE_TEST_ASSERT(context,!f.app->GetSimulator().GetCassette().IsLoaded());
		}
	}
	return true;
}

bool ATTestAltirraProgressApplicationMacHiddenAndPanelDisabledEmbedding(ATPortableTestContext& context) {
	@autoreleasepool {
		[NSApplication sharedApplication]; HandlerScope handler(nullptr);
		ParentWindow outer; ATUIProgressParentScope parent(reinterpret_cast<VDGUIHandle>(outer.window));
		for(bool visible : {false,true}) {
			Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Create(visible,!visible)); CassetteFile file; MachineState before(f.app->GetSimulator());
			AT_PORTABLE_TEST_ASSERT(context,f.app->OpenFile(file.Wide().c_str(),false,false)==ATMacMediaResult::Loaded);
			AT_PORTABLE_TEST_ASSERT(context,!ATGetProgressHandler() && ATUIGetProgressParent()==reinterpret_cast<VDGUIHandle>(outer.window) && before.Equals(f.app->GetSimulator()) && !AnyProgressWindow());
		}
	}
	return true;
}
