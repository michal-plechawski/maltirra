// Native custom keyboard editor controls and modal behavior.
#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <keyboardcustomize_macos.h>
#include <keyboardcustomize.h>
#include <keyboardmap.h>
#include <keyboardlayout.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>
#include <algorithm>
#include <objc/message.h>
#include <cstdio>
#include <objc/message.h>

namespace {
struct RegistryScope {
	IVDRegistryProvider *mPrevious=VDGetRegistryProvider(); VDStringA mPreviousKey{VDRegistryAppKey::getDefaultKey()}; VDRegistryProviderMemory mRegistry;
	RegistryScope() { VDSetRegistryProvider(&mRegistry); VDRegistryAppKey::setDefaultKey("NativeKeyboardCustomizeTests"); }
	~RegistryScope() { VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mPrevious); }
};
struct ActivationScope {
	NSApplication *mApp=[NSApplication sharedApplication]; NSApplicationActivationPolicy mPrevious=[mApp activationPolicy];
	bool Enable() { if(![mApp setActivationPolicy:NSApplicationActivationPolicyRegular]) return false; [mApp finishLaunching]; [mApp activateIgnoringOtherApps:YES]; return true; }
	~ActivationScope() { [mApp deactivate]; [mApp setActivationPolicy:mPrevious]; }
};
struct Fixture {
	vdrefptr<ATMacApplication> mApp=ATCreateMacApplication();
	void Create(bool visible=true,bool panels=true) { ATMacApplicationOptions o; o.observeApplicationActivity=false; o.visible=visible; o.runTimer=false; o.persistPreferences=false; o.muted=true; o.allowFilePanels=panels; mApp->Create(o); }
	~Fixture() { if(mApp) mApp->Destroy(); }
};
NSView *FindView(NSView *view,NSString *identifier) {
	if([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(NSView *found=FindView(child,identifier)) return found;
	return nil;
}
NSWindow *FindEditorWindow() {
	for(NSWindow *window in NSApp.windows) if([window.identifier isEqualToString:@"altirra.keyboard.customize.window"]) return window;
	return nil;
}
NSEvent *KeyEvent(NSWindow *window,NSEventType type,NSUInteger keyCode,NSEventModifierFlags flags,NSString *characters) {
	return [NSEvent keyEventWithType:type location:NSZeroPoint modifierFlags:flags timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:window.windowNumber context:nil characters:characters ?: @"" charactersIgnoringModifiers:characters ?: @"" isARepeat:NO keyCode:(unsigned short)keyCode];
}
struct MachineState {
	ATSimulator& mSim; uint64 mTick; uint32 mCold; uint16 mPC; bool mRunning,mPaused;
	explicit MachineState(ATSimulator& sim):mSim(sim),mTick(sim.GetScheduler()->GetTick64()),mCold(sim.GetColdStartId()),mPC(sim.GetCPU().GetPC()),mRunning(sim.IsRunning()),mPaused(sim.IsPaused()) {}
	bool Unchanged() const { return mSim.GetScheduler()->GetTick64()==mTick && mSim.GetColdStartId()==mCold && mSim.GetCPU().GetPC()==mPC && mSim.IsRunning()==mRunning && mSim.IsPaused()==mPaused; }
};
}

@interface ATKeyboardCustomizeModalDriver : NSObject {
@public
	ATMacApplication *mpApplication;
	NSInteger mMode;
	NSUInteger mEmulatedRow;
	BOOL mbFinished;
	BOOL mbTimedOut;
	BOOL mbSelectionStable;
	BOOL mbFileIOValid;
	BOOL mbAddEnabled;
	BOOL mbCaptureFocused;
	BOOL mbSheetShown;
	BOOL mbAppMapUnchangedBeforeClose;
	BOOL mbControllerHasCapture;
	uint32 mControllerCaptureBase,mControllerSelectedScanCode;
	NSUInteger mControllerInvocationCount;
	CGFloat mKeyViewportWidth,mKeyViewportHeight,mMappingViewportWidth,mMappingViewportHeight,mCaptureViewportWidth,mCaptureViewportHeight;
	BOOL mbActiveCaptureVisible;
	NSInteger mSelectedEmulatedRow;
	NSString *mpCaptureText;
	NSString *mpStatusText;
	vdfastvector<uint32> mExpectedMap;
	NSTimeInterval mDeadline;
}
-(void)drive:(NSTimer *)timer;
@end
@implementation ATKeyboardCustomizeModalDriver
-(void)dealloc { [mpCaptureText release]; [mpStatusText release]; [super dealloc]; }
-(void)drive:(NSTimer *)timer {
	NSWindow *window=FindEditorWindow();
	if(!window || mbFinished) return;
	if(!mDeadline) mDeadline=NSProcessInfo.processInfo.systemUptime+5.0;
	if(NSProcessInfo.processInfo.systemUptime>mDeadline) {
		mbTimedOut=YES;
		NSButton *cancel=(NSButton *)FindView(window.contentView,@"altirra.keyboard.customize.cancel");
		[cancel performClick:nil]; mbFinished=YES; return;
	}
	NSTableView *keys=(NSTableView *)FindView(window.contentView,@"altirra.keyboard.customize.emulatedKeys");
	NSTextView *character=(NSTextView *)FindView(window.contentView,@"altirra.keyboard.customize.character");
	NSView *virtualKey=FindView(window.contentView,@"altirra.keyboard.customize.virtualKey");
	NSButton *button=(NSButton *)FindView(window.contentView,mMode==2 ? @"altirra.keyboard.customize.cancel" : @"altirra.keyboard.customize.ok");
	if(!keys || !button) return;
	if(mMode==0) {
		[window.contentView layoutSubtreeIfNeeded];
		NSScrollView *keyViewport=keys.enclosingScrollView; NSScrollView *mappingViewport=((NSTableView *)FindView(window.contentView,@"altirra.keyboard.customize.mappings")).enclosingScrollView;
		mKeyViewportWidth=keyViewport.frame.size.width; mKeyViewportHeight=keyViewport.frame.size.height; mMappingViewportWidth=mappingViewport.frame.size.width; mMappingViewportHeight=mappingViewport.frame.size.height;
		if(keys.numberOfRows) [keys selectRowIndexes:[NSIndexSet indexSetWithIndex:MIN(mEmulatedRow,(NSUInteger)keys.numberOfRows-1)] byExtendingSelection:NO];
		NSButton *mode=(NSButton *)FindView(window.contentView,@"altirra.keyboard.customize.characterMode"); [mode performClick:nil];
		if(character) {
			mbCaptureFocused=[window makeFirstResponder:character] && window.firstResponder==character;
			[character setMarkedText:@"語" selectedRange:NSMakeRange(1,0) replacementRange:NSMakeRange(NSNotFound,0)];
			[character insertText:[[[NSAttributedString alloc] initWithString:@"界"] autorelease] replacementRange:NSMakeRange(NSNotFound,0)];
			[character insertText:@"ab" replacementRange:NSMakeRange(NSNotFound,0)];
			[character insertText:@"\U0001F600" replacementRange:NSMakeRange(NSNotFound,0)];
			[character insertText:@"x" replacementRange:NSMakeRange(NSNotFound,0)];
		}
		NSButton *add=(NSButton *)FindView(window.contentView,@"altirra.keyboard.customize.add"); mbAddEnabled=add.enabled; mSelectedEmulatedRow=keys.selectedRow;
		if(character) { [mpCaptureText release]; mpCaptureText=[character.string copy]; }
		mCaptureViewportWidth=character.enclosingScrollView.frame.size.width; mCaptureViewportHeight=character.enclosingScrollView.frame.size.height; mbActiveCaptureVisible=!character.hidden && !character.enclosingScrollView.hidden;
		NSTextField *status=(NSTextField *)FindView(window.contentView,@"altirra.keyboard.customize.status"); [mpStatusText release]; mpStatusText=[status.stringValue copy];
		id target=[character valueForKey:@"captureTarget"];
		mbControllerHasCapture=((BOOL(*)(id,SEL))objc_msgSend)(target,@selector(hasCapturedInput));
		mControllerCaptureBase=((uint32(*)(id,SEL))objc_msgSend)(target,@selector(capturedInputBase));
		mControllerSelectedScanCode=((uint32(*)(id,SEL))objc_msgSend)(target,@selector(selectedEmulatedScanCode));
		mControllerInvocationCount=((NSUInteger(*)(id,SEL))objc_msgSend)(target,@selector(characterCaptureInvocationCount));
		if(add.enabled) [add performClick:nil];
		[button performClick:nil]; mbFinished=YES;
	} else if(mMode==1) {
		[window.contentView layoutSubtreeIfNeeded];
		NSScrollView *keyViewport=keys.enclosingScrollView; NSScrollView *mappingViewport=((NSTableView *)FindView(window.contentView,@"altirra.keyboard.customize.mappings")).enclosingScrollView;
		mKeyViewportWidth=keyViewport.frame.size.width; mKeyViewportHeight=keyViewport.frame.size.height; mMappingViewportWidth=mappingViewport.frame.size.width; mMappingViewportHeight=mappingViewport.frame.size.height;
		if(keys.numberOfRows) [keys selectRowIndexes:[NSIndexSet indexSetWithIndex:MIN(mEmulatedRow,(NSUInteger)keys.numberOfRows-1)] byExtendingSelection:NO];
		NSButton *mode=(NSButton *)FindView(window.contentView,@"altirra.keyboard.customize.virtualKeyMode"); [mode performClick:nil];
		mbCaptureFocused=[window makeFirstResponder:virtualKey] && window.firstResponder==virtualKey;
		mCaptureViewportWidth=virtualKey.frame.size.width; mCaptureViewportHeight=virtualKey.frame.size.height; mbActiveCaptureVisible=!virtualKey.hidden;
		for(NSUInteger keyCode : {48U,36U,53U}) [NSApp sendEvent:KeyEvent(window,NSEventTypeKeyDown,keyCode,0,@"")];
		[NSApp sendEvent:KeyEvent(window,NSEventTypeKeyDown,0,NSEventModifierFlagControl|NSEventModifierFlagOption,@"a")];
		NSButton *add=(NSButton *)FindView(window.contentView,@"altirra.keyboard.customize.add"); mbAddEnabled=add.enabled; mSelectedEmulatedRow=keys.selectedRow;
		[mpCaptureText release]; mpCaptureText=[[virtualKey valueForKey:@"stringValue"] copy];
		NSTextField *status=(NSTextField *)FindView(window.contentView,@"altirra.keyboard.customize.status"); [mpStatusText release]; mpStatusText=[status.stringValue copy];
		id target=[virtualKey valueForKey:@"captureTarget"];
		mControllerInvocationCount=((NSUInteger(*)(id,SEL))objc_msgSend)(target,@selector(virtualCaptureInvocationCount));
		mbControllerHasCapture=((BOOL(*)(id,SEL))objc_msgSend)(target,@selector(hasCapturedInput));
		mControllerCaptureBase=((uint32(*)(id,SEL))objc_msgSend)(target,@selector(capturedInputBase));
		mControllerSelectedScanCode=((uint32(*)(id,SEL))objc_msgSend)(target,@selector(selectedEmulatedScanCode));
		if(add.enabled) [add performClick:nil];
		[button performClick:nil]; mbFinished=YES;
	} else if(mMode==2) {
		if(keys.numberOfRows) [keys selectRowIndexes:[NSIndexSet indexSetWithIndex:MIN(mEmulatedRow,(NSUInteger)keys.numberOfRows-1)] byExtendingSelection:NO];
		[button performClick:nil]; mbFinished=YES;
	} else if(mMode==3) {
		const auto scanCodes=ATGetKeyboardEditorScanCodes(); const uint32 scan=scanCodes[0];
		vdfastvector<uint32> staged{ATUIPackKeyboardMapping(scan,'Q',kATUIKeyboardMappingModifier_Cooked),ATUIPackKeyboardMapping(scan,'W',kATUIKeyboardMappingModifier_Cooked)};
		VDStringW encoded; ATWriteKeyboardMap(std::span<const uint32>(staged.data(),staged.size()),encoded);
		const VDStringA utf8=VDTextWToU8(encoded.c_str(),-1);
		NSString *base=[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString];
		NSURL *source=[NSURL fileURLWithPath:[base stringByAppendingPathExtension:@"atkmap"]];
		NSURL *output=[NSURL fileURLWithPath:[[base stringByAppendingString:@"-out"] stringByAppendingPathExtension:@"atkmap"]];
		NSURL *invalid=[NSURL fileURLWithPath:[[base stringByAppendingString:@"-bad"] stringByAppendingPathExtension:@"atkmap"]];
		NSData *data=[NSData dataWithBytes:utf8.data() length:utf8.size()]; [data writeToURL:source atomically:YES];
		NSButton *importButton=(NSButton *)FindView(window.contentView,@"altirra.keyboard.customize.import");
		NSButton *exportButton=(NSButton *)FindView(window.contentView,@"altirra.keyboard.customize.export");
		NSTableView *maps=(NSTableView *)FindView(window.contentView,@"altirra.keyboard.customize.mappings");
		if(maps.numberOfRows>1) [maps selectRowIndexes:[NSIndexSet indexSetWithIndex:1] byExtendingSelection:NO];
		mbSelectionStable=maps.selectedRow==1;
		NSButton *remove=(NSButton *)FindView(window.contentView,@"altirra.keyboard.customize.remove"); if(remove.enabled) [remove performClick:nil];
		NSSearchField *search=(NSSearchField *)FindView(window.contentView,@"altirra.keyboard.customize.search"); search.stringValue=@"no-emulated-key-matches-this"; [search.target performSelector:search.action withObject:search];
		const BOOL filtered=keys.numberOfRows==0; search.stringValue=@""; [search.target performSelector:search.action withObject:search];
		const BOOL imported=((BOOL(*)(id,SEL,id))objc_msgSend)(importButton.target,@selector(importURL:),source);
		const BOOL exported=((BOOL(*)(id,SEL,id))objc_msgSend)(exportButton.target,@selector(exportURL:),output);
		NSData *written=[NSData dataWithContentsOfURL:output]; vdfastvector<uint32> decoded;
		const BOOL roundTrip=written && ATReadKeyboardMap((const char *)written.bytes,written.length,decoded) && decoded.size()==staged.size();
		NSData *badData=[NSData dataWithBytes:"not a keyboard map" length:18]; [badData writeToURL:invalid atomically:YES];
		const BOOL rejected=!((BOOL(*)(id,SEL,id))objc_msgSend)(importButton.target,@selector(importURL:),invalid);
		for(NSWindow *sheet in window.sheets) [sheet close];
		const BOOL exportedAfterReject=((BOOL(*)(id,SEL,id))objc_msgSend)(exportButton.target,@selector(exportURL:),output);
		NSData *afterReject=[NSData dataWithContentsOfURL:output];
		mbFileIOValid=imported && exported && roundTrip && rejected && exportedAfterReject && [written isEqualToData:afterReject] && filtered;
		mbFinished=mbFileIOValid && mbSelectionStable;
		if(mbFinished) [button performClick:nil];
		[[NSFileManager defaultManager] removeItemAtURL:source error:nil]; [[NSFileManager defaultManager] removeItemAtURL:output error:nil]; [[NSFileManager defaultManager] removeItemAtURL:invalid error:nil];
	} else if(mMode==4) {
		NSButton *importButton=(NSButton *)FindView(window.contentView,@"altirra.keyboard.customize.import");
		[importButton performClick:nil];
		mbSheetShown=window.sheets.count==1;
		vdfastvector<uint32> current; mpApplication->GetCustomKeyboardMap(current);
		mbAppMapUnchangedBeforeClose=current.size()==mExpectedMap.size() && std::equal(current.begin(),current.end(),mExpectedMap.begin());
		NSWindow *parent=(NSWindow *)mpApplication->GetWindow().GetWindowHandle(); [parent close];
		mbFinished=YES;
	}
}
@end

namespace {
bool RunModal(ATMacApplication& app,ATKeyboardCustomizeModalDriver *driver) {
	NSTimer *timer=[NSTimer timerWithTimeInterval:0.02 target:driver selector:@selector(drive:) userInfo:nil repeats:YES];
	for(NSRunLoopMode mode in @[NSRunLoopCommonModes,NSModalPanelRunLoopMode,NSDefaultRunLoopMode]) [NSRunLoop.mainRunLoop addTimer:timer forMode:mode];
	const bool result=ATUIShowMacKeyboardCustomizeDialog(app);
	[timer invalidate]; return result && !driver->mbTimedOut;
}
}

bool ATTestAltirraKeyboardCustomizeMacAvailabilityAndCancelAtomic(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; f.Create(false,true); AT_PORTABLE_TEST_ASSERT(context,!ATCanShowMacKeyboardCustomizeDialog(*f.mApp));
		f.mApp->Destroy(); f.Create(true,false); ATUIKeyboardOptions options=f.mApp->GetKeyboardOptions(); options.mLayoutMode=ATUIKeyboardOptions::kLM_Custom; AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetKeyboardOptions(options));
		AT_PORTABLE_TEST_ASSERT(context,!ATCanShowMacKeyboardCustomizeDialog(*f.mApp));
		f.mApp->Destroy(); f.Create(true,true); options=f.mApp->GetKeyboardOptions(); options.mLayoutMode=ATUIKeyboardOptions::kLM_Custom; AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetKeyboardOptions(options));
		AT_PORTABLE_TEST_ASSERT(context,ATCanShowMacKeyboardCustomizeDialog(*f.mApp));
		vdfastvector<uint32> original; f.mApp->GetCustomKeyboardMap(original);
		ATKeyboardCustomizeModalDriver *driver=[[[ATKeyboardCustomizeModalDriver alloc] init] autorelease]; driver->mMode=2; driver->mEmulatedRow=0;
		AT_PORTABLE_TEST_ASSERT(context,!RunModal(*f.mApp,driver));
		vdfastvector<uint32> after; f.mApp->GetCustomKeyboardMap(after);
		AT_PORTABLE_TEST_ASSERT(context,original.size()==after.size() && std::equal(original.begin(),original.end(),after.begin()));
	}
	return true;
}

bool ATTestAltirraKeyboardCustomizeMacParentCloseCancelsLiveSheet(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; f.Create(); ATUIKeyboardOptions options=f.mApp->GetKeyboardOptions(); options.mLayoutMode=ATUIKeyboardOptions::kLM_Custom; AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetKeyboardOptions(options));
		const uint32 scan=ATGetKeyboardEditorScanCodes()[0]; const uint32 mapping=ATUIPackKeyboardMapping(scan,'A',kATUIKeyboardMappingModifier_Cooked);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetCustomKeyboardMap(&mapping,1));
		vdfastvector<uint32> original; f.mApp->GetCustomKeyboardMap(original);
		ATKeyboardCustomizeModalDriver *driver=[[[ATKeyboardCustomizeModalDriver alloc] init] autorelease]; driver->mpApplication=f.mApp; driver->mMode=4; driver->mExpectedMap=original;
		AT_PORTABLE_TEST_ASSERT(context,!RunModal(*f.mApp,driver) && !driver->mbTimedOut);
		AT_PORTABLE_TEST_ASSERT(context,driver->mbSheetShown && driver->mbAppMapUnchangedBeforeClose);
	}
	return true;
}

bool ATTestAltirraKeyboardCustomizeMacVirtualCaptureAndAcceptNoReset(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; f.Create(); ATUIKeyboardOptions options=f.mApp->GetKeyboardOptions(); options.mLayoutMode=ATUIKeyboardOptions::kLM_Custom; AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetKeyboardOptions(options));
		f.mApp->Pause(true); MachineState machine(f.mApp->GetSimulator());
		ATKeyboardCustomizeModalDriver *driver=[[[ATKeyboardCustomizeModalDriver alloc] init] autorelease]; driver->mMode=1; driver->mEmulatedRow=0;
		AT_PORTABLE_TEST_ASSERT(context,RunModal(*f.mApp,driver));
		AT_PORTABLE_TEST_ASSERT(context,driver->mSelectedEmulatedRow==0);
		fprintf(stderr,"Keyboard editor virtual capture: focused=%d add=%d selectedRow=%ld selectedScan=%u count=%lu captured=%d inputBase=0x%08X text='%s' status='%s' view=%gx%g keys=%gx%g mappings=%gx%g\n",(int)driver->mbCaptureFocused,(int)driver->mbAddEnabled,(long)driver->mSelectedEmulatedRow,(unsigned)driver->mControllerSelectedScanCode,(unsigned long)driver->mControllerInvocationCount,(int)driver->mbControllerHasCapture,(unsigned)driver->mControllerCaptureBase,driver->mpCaptureText.UTF8String ?: "",driver->mpStatusText.UTF8String ?: "",driver->mCaptureViewportWidth,driver->mCaptureViewportHeight,driver->mKeyViewportWidth,driver->mKeyViewportHeight,driver->mMappingViewportWidth,driver->mMappingViewportHeight);
		AT_PORTABLE_TEST_ASSERT(context,driver->mbCaptureFocused && driver->mbActiveCaptureVisible && driver->mbAddEnabled && driver->mbControllerHasCapture && driver->mControllerInvocationCount>=4 && driver->mpStatusText.length==0);
		AT_PORTABLE_TEST_ASSERT(context,driver->mKeyViewportWidth>=200 && driver->mKeyViewportHeight>=100 && driver->mMappingViewportWidth>=300 && driver->mMappingViewportHeight>=100 && driver->mCaptureViewportWidth>=100 && driver->mCaptureViewportHeight>=20);
		AT_PORTABLE_TEST_ASSERT(context,[driver->mpCaptureText containsString:@"A"]);
		vdfastvector<uint32> mappings; f.mApp->GetCustomKeyboardMap(mappings);
		AT_PORTABLE_TEST_ASSERT(context,!mappings.empty());
		const uint32 inputBase=ATUIPackKeyboardMapping(0,'A',kATUIKeyboardMappingModifier_Ctrl|kATUIKeyboardMappingModifier_Alt);
		bool found=false; for(uint32 mapping:mappings) if((mapping&0xFFFFFE00U)==inputBase) found=true;
		AT_PORTABLE_TEST_ASSERT(context,found && f.mApp->GetKeyboardOptions().mLayoutMode==ATUIKeyboardOptions::kLM_Custom && machine.Unchanged());
	}
	return true;
}

bool ATTestAltirraKeyboardCustomizeMacCharacterCaptureAndCodecAtomicity(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; f.Create(); ATUIKeyboardOptions options=f.mApp->GetKeyboardOptions(); options.mLayoutMode=ATUIKeyboardOptions::kLM_Custom; AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetKeyboardOptions(options));
		ATKeyboardCustomizeModalDriver *driver=[[[ATKeyboardCustomizeModalDriver alloc] init] autorelease]; driver->mMode=0; driver->mEmulatedRow=0;
		AT_PORTABLE_TEST_ASSERT(context,RunModal(*f.mApp,driver));
		fprintf(stderr,"Keyboard editor character capture: focused=%d add=%d selectedRow=%ld selectedScan=%u count=%lu captured=%d inputBase=0x%08X text='%s' status='%s' view=%gx%g keys=%gx%g mappings=%gx%g\n",(int)driver->mbCaptureFocused,(int)driver->mbAddEnabled,(long)driver->mSelectedEmulatedRow,(unsigned)driver->mControllerSelectedScanCode,(unsigned long)driver->mControllerInvocationCount,(int)driver->mbControllerHasCapture,(unsigned)driver->mControllerCaptureBase,driver->mpCaptureText.UTF8String ?: "",driver->mpStatusText.UTF8String ?: "",driver->mCaptureViewportWidth,driver->mCaptureViewportHeight,driver->mKeyViewportWidth,driver->mKeyViewportHeight,driver->mMappingViewportWidth,driver->mMappingViewportHeight);
		AT_PORTABLE_TEST_ASSERT(context,driver->mSelectedEmulatedRow==0 && driver->mbCaptureFocused && driver->mbActiveCaptureVisible && driver->mbAddEnabled && driver->mbControllerHasCapture && driver->mControllerInvocationCount>=4 && driver->mpStatusText.length==0);
		AT_PORTABLE_TEST_ASSERT(context,driver->mKeyViewportWidth>=200 && driver->mKeyViewportHeight>=100 && driver->mMappingViewportWidth>=300 && driver->mMappingViewportHeight>=100 && driver->mCaptureViewportWidth>=100 && driver->mCaptureViewportHeight>=20);
		AT_PORTABLE_TEST_ASSERT(context,[driver->mpCaptureText isEqualToString:@"x"]);
		vdfastvector<uint32> mappings; f.mApp->GetCustomKeyboardMap(mappings);
		const auto scanCodes=ATGetKeyboardEditorScanCodes(); bool characterFound=false;
		for(uint32 mapping:mappings) if((mapping&0x1FF)==scanCodes[0] && (mapping&kATUIKeyboardMappingModifier_Cooked) && ((mapping>>9)&0xFFFF)=='x') characterFound=true;
		AT_PORTABLE_TEST_ASSERT(context,characterFound);
		VDStringW encoded; ATWriteKeyboardMap(std::span<const uint32>(mappings.data(),mappings.size()),encoded);
		const VDStringA utf8=VDTextWToU8(encoded.c_str(),-1); vdfastvector<uint32> decoded;
		AT_PORTABLE_TEST_ASSERT(context,ATReadKeyboardMap(utf8.c_str(),utf8.size(),decoded) && decoded.size()==mappings.size());
		vdfastvector<uint32> invalid; const char bad[]="{\"type\":\"not-a-map\"}";
		AT_PORTABLE_TEST_ASSERT(context,!ATReadKeyboardMap(bad,sizeof(bad)-1,invalid) && invalid.empty());
	}
	return true;
}

bool ATTestAltirraKeyboardCustomizeMacSelectionAndFileIO(ATPortableTestContext& context) {
	@autoreleasepool {
		RegistryScope registry; ActivationScope activation; AT_PORTABLE_TEST_ASSERT(context,activation.Enable());
		Fixture f; f.Create(); ATUIKeyboardOptions options=f.mApp->GetKeyboardOptions(); options.mLayoutMode=ATUIKeyboardOptions::kLM_Custom; AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetKeyboardOptions(options));
		const auto scanCodes=ATGetKeyboardEditorScanCodes(); vdfastvector<uint32> initial{ATUIPackKeyboardMapping(scanCodes[0],'A',kATUIKeyboardMappingModifier_Cooked),ATUIPackKeyboardMapping(scanCodes[0],'B',kATUIKeyboardMappingModifier_Cooked)};
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->SetCustomKeyboardMap(initial.data(),initial.size()));
		ATKeyboardCustomizeModalDriver *driver=[[[ATKeyboardCustomizeModalDriver alloc] init] autorelease]; driver->mMode=3; driver->mEmulatedRow=0;
		AT_PORTABLE_TEST_ASSERT(context,RunModal(*f.mApp,driver) && driver->mbFileIOValid && driver->mbSelectionStable);
		vdfastvector<uint32> result; f.mApp->GetCustomKeyboardMap(result);
		AT_PORTABLE_TEST_ASSERT(context,result.size()==2 && f.mApp->GetKeyboardOptions().mLayoutMode==ATUIKeyboardOptions::kLM_Custom);
	}
	return true;
}
