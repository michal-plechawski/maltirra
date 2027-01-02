#import <AppKit/AppKit.h>
#include <at/attest/portabletest.h>
#include <at/atnativeui/acceleditdialog.h>
#include <vd2/Dita/accel.h>
#include <algorithm>
#include <cstring>
#include <cstdio>

namespace {
NSView *FindIdentifier(NSView *view,NSString *identifier) {
	if([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(NSView *found=FindIdentifier(child,identifier)) return found;
	return nil;
}
NSWindow *FindEditorWindow() {
	for(NSWindow *window=NSApp.modalWindow;window;window=window.sheetParent)
		if(window.isVisible && [window.identifier isEqualToString:@"altirra.accel.editor"]) return window;
	return nil;
}
NSButton *FindButtonWithTitle(NSView *view,NSString *title) {
	if([view isKindOfClass:NSButton.class] && [((NSButton *)view).title isEqualToString:title]) return (NSButton *)view;
	for(NSView *child in view.subviews) if(NSButton *found=FindButtonWithTitle(child,title)) return found;
	return nil;
}
NSTimer *DriveEditor(NSTimeInterval timeout,void (^step)(NSWindow *,BOOL *),void (^completion)(BOOL)) {
	const CFAbsoluteTime deadline=CFAbsoluteTimeGetCurrent()+timeout;
	__block BOOL driving=NO;
	NSTimer *timer=[[NSTimer timerWithTimeInterval:0.02 repeats:YES block:^(NSTimer *fired) {
		if(driving) return;
		BOOL completed=NO;
		NSWindow *window=FindEditorWindow();
		driving=YES;
		@try { if(window) step(window,&completed); }
		@finally { driving=NO; }
		if(completed) { completion(YES); [fired invalidate]; return; }
		if(CFAbsoluteTimeGetCurrent()>=deadline) {
			std::fprintf(stderr,"Native accelerator editor test driver timed out (modal=%s)\n",window ? "editor" : "none");
			if(!window) for(NSWindow *candidate in NSApp.windows.reverseObjectEnumerator)
				if(candidate.isVisible && [candidate.identifier isEqualToString:@"altirra.accel.editor"]) { window=candidate; break; }
			if(window) [(NSButton *)FindIdentifier(window.contentView,@"altirra.accel.cancel") performClick:nil];
			completion(NO); [fired invalidate];
		}
	}] retain];
	for(NSRunLoopMode mode in @[NSRunLoopCommonModes,NSModalPanelRunLoopMode,NSDefaultRunLoopMode]) [NSRunLoop.mainRunLoop addTimer:timer forMode:mode];
	return timer;
}
void StopDriver(NSTimer *timer) { [timer invalidate]; [timer release]; }
NSWindow *MakeParent() {
	NSWindow *parent=[[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,320,200) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO] autorelease];
	parent.releasedWhenClosed=NO; [parent center]; [parent makeKeyAndOrderFront:nil]; return parent;
}
NSView *Control(NSWindow *window,NSString *identifier) { return FindIdentifier(window.contentView,identifier); }
void Click(NSWindow *window,NSString *identifier) { [(NSButton *)Control(window,identifier) performClick:nil]; }
NSInteger FindCommandRow(NSTableView *table,const char *name,int column=0) {
	for(NSInteger row=0;row<table.numberOfRows;++row) {
		NSTableCellView *cell=(NSTableCellView *)[table viewAtColumn:column row:row makeIfNecessary:YES];
		if([cell.textField.stringValue isEqualToString:[NSString stringWithUTF8String:name]]) return row;
	}
	return -1;
}
NSEvent *MakeKeyEvent(NSWindow *window,uint16 keyCode,NSEventModifierFlags modifiers) {
	NSString *characters=keyCode==0x30 ? @"\t" : (keyCode==0x24 ? @"\r" : (keyCode==0x35 ? @"\e" : @"a"));
	return [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSMakePoint(8,8) modifierFlags:modifiers timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:window.windowNumber context:nil characters:characters charactersIgnoringModifiers:characters isARepeat:NO keyCode:keyCode];
}
void SendKey(NSWindow *window,uint16 keyCode,NSEventModifierFlags modifiers=0) {
	[window makeFirstResponder:Control(window,@"altirra.accel.capture")];
	[window sendEvent:MakeKeyEvent(window,keyCode,modifiers)];
}
bool ContainsBinding(const VDAccelTableDefinition& table,const char *command,uint32 key,uint32 modifiers) {
	for(uint32 i=0;i<table.GetSize();++i) if(!strcmp(table[i].mpCommand,command) && table[i].mAccel.mVirtKey==key && table[i].mAccel.mModifiers==modifiers) return true;
	return false;
}
struct DialogFixture {
	VDAccelToCommandEntry mCommands[3] { { 1,"Test.Alpha" },{ 2,"Test.Beta" },{ 3,"Test.Gamma" } };
	const wchar_t *mContexts[3] { L"Global",L"Display",L"Debugger" };
	VDAccelTableDefinition mCurrent[3];
	VDAccelTableDefinition mDefaults[3];
	DialogFixture() {
		mDefaults[0].Add({"Test.Alpha",1,{0x41,0}});
		mDefaults[1].Add({"Test.Beta",2,{0x42,VDUIAccelerator::kModCtrl}});
		mDefaults[2].Add({"Test.Gamma",3,{0x43,VDUIAccelerator::kModAlt}});
		mCurrent[0].Add({"Test.Alpha",1,{0x41,0}});
	}
	bool Show(NSWindow *parent,const char *preselect=nullptr) { return ATUIShowDialogEditAccelerators((VDGUIHandle)parent,mCommands,3,mCurrent,mDefaults,3,mContexts,preselect); }
};
bool ShowDriven(DialogFixture& fixture,NSWindow *parent,NSTimer *driver,const char *preselect=nullptr) {
	@try { return fixture.Show(parent,preselect); }
	@finally { StopDriver(driver); }
}
}

bool ATTestNativeUIAccelEditMacCancelIsAtomic(ATPortableTestContext& context) {
	@autoreleasepool {
		[NSApplication sharedApplication]; DialogFixture fixture; NSWindow *parent=MakeParent(); __block BOOL drove=NO;
		NSTimer *driver=DriveEditor(3.0,^(NSWindow *window,BOOL *done) { Click(window,@"altirra.accel.cancel"); *done=YES; },^(BOOL ok) { drove=ok; });
		const bool accepted=ShowDriven(fixture,parent,driver);
		AT_PORTABLE_TEST_ASSERT(context,drove && !accepted);
		AT_PORTABLE_TEST_ASSERT(context,fixture.mCurrent[0].GetSize()==1 && ContainsBinding(fixture.mCurrent[0],"Test.Alpha",0x41,0));
		[parent close];
	}
	return true;
}

bool ATTestNativeUIAccelEditMacPhysicalCaptureAndNextTab(ATPortableTestContext& context) {
	@autoreleasepool {
		[NSApplication sharedApplication]; DialogFixture fixture; fixture.mCurrent[0].Clear(); NSWindow *parent=MakeParent(); __block BOOL drove=NO;
		NSTimer *driver=DriveEditor(3.0,^(NSWindow *window,BOOL *done) {
			NSTableView *available=(NSTableView *)Control(window,@"altirra.accel.availableCommands"); NSInteger row=FindCommandRow(available,"Test.Beta"); if(row>=0) [available selectRowIndexes:[NSIndexSet indexSetWithIndex:row] byExtendingSelection:NO];
			[(NSPopUpButton *)Control(window,@"altirra.accel.context") selectItemAtIndex:1];
			SendKey(window,0x78);
			NSTextView *initialCapture=(NSTextView *)Control(window,@"altirra.accel.capture"); NSString *initialText=[initialCapture.string copy];
			SendKey(window,0x30); BOOL tabTraversed=window.firstResponder!=initialCapture && [initialCapture.string isEqualToString:initialText];
			SendKey(window,0x30,NSEventModifierFlagShift); BOOL shiftTabTraversed=window.firstResponder!=initialCapture && [initialCapture.string isEqualToString:initialText]; [initialText release];
			[window makeFirstResponder:initialCapture];
			NSEvent *command=MakeKeyEvent(window,0x00,NSEventModifierFlagCommand); [window sendEvent:command]; BOOL rejectedCommand=!((NSButton *)Control(window,@"altirra.accel.add")).enabled;
			SendKey(window,0x78); SendKey(window,0xFF); BOOL rejectedUnknown=!((NSButton *)Control(window,@"altirra.accel.add")).enabled;
			Click(window,@"altirra.accel.keyup"); Click(window,@"altirra.accel.nextKey"); SendKey(window,0x30);
			BOOL tabCaptured=[((NSTextView *)Control(window,@"altirra.accel.capture")).string containsString:@"Tab"];
			Click(window,@"altirra.accel.add"); Click(window,@"altirra.accel.keyup");
			NSView *capture=Control(window,@"altirra.accel.capture"); [window makeFirstResponder:capture]; SendKey(window,0x24); BOOL returnCaptured=FindEditorWindow()==window && ((NSButton *)Control(window,@"altirra.accel.add")).enabled && [((NSTextView *)capture).string containsString:@"Return"]; Click(window,@"altirra.accel.add");
			SendKey(window,0x35); BOOL escapeCaptured=FindEditorWindow()==window && ((NSButton *)Control(window,@"altirra.accel.add")).enabled && [((NSTextView *)capture).string containsString:@"Esc"]; Click(window,@"altirra.accel.add");
			Click(window,@"altirra.accel.ok"); *done=tabTraversed && shiftTabTraversed && rejectedCommand && rejectedUnknown && tabCaptured && returnCaptured && escapeCaptured;
		},^(BOOL ok) { drove=ok; });
		const bool accepted=ShowDriven(fixture,parent,driver);
		AT_PORTABLE_TEST_ASSERT(context,drove && accepted);
		AT_PORTABLE_TEST_ASSERT(context,fixture.mCurrent[1].GetSize()==3 && ContainsBinding(fixture.mCurrent[1],"Test.Beta",0x09,VDUIAccelerator::kModUp) && ContainsBinding(fixture.mCurrent[1],"Test.Beta",0x0D,0) && ContainsBinding(fixture.mCurrent[1],"Test.Beta",0x1B,0));
		[parent close];
	}
	return true;
}

bool ATTestNativeUIAccelEditMacFilterAndRemove(ATPortableTestContext& context) {
	@autoreleasepool {
		[NSApplication sharedApplication]; DialogFixture fixture; NSWindow *parent=MakeParent(); __block BOOL filtered=NO,removed=NO;
		NSTimer *driver=DriveEditor(3.0,^(NSWindow *window,BOOL *done) {
			NSTextField *search=(NSTextField *)Control(window,@"altirra.accel.quickSearch"); search.stringValue=@"Gamma"; [search.delegate controlTextDidChange:[NSNotification notificationWithName:@"text" object:search]];
			NSTableView *available=(NSTableView *)Control(window,@"altirra.accel.availableCommands"); filtered=available.numberOfRows==1 && FindCommandRow(available,"Test.Gamma")==0; [available selectRowIndexes:[NSIndexSet indexSetWithIndex:0] byExtendingSelection:NO];
			SendKey(window,0x78); Click(window,@"altirra.accel.add"); NSTableView *bound=(NSTableView *)Control(window,@"altirra.accel.boundCommands");
			removed=bound.numberOfRows==2; NSInteger row=FindCommandRow(bound,"Test.Gamma",1); if(row>=0) [bound selectRowIndexes:[NSIndexSet indexSetWithIndex:row] byExtendingSelection:NO]; Click(window,@"altirra.accel.remove"); removed=removed && bound.numberOfRows==1; Click(window,@"altirra.accel.cancel"); *done=YES;
		},^(BOOL) {});
		const bool accepted=ShowDriven(fixture,parent,driver);
		AT_PORTABLE_TEST_ASSERT(context,!accepted && filtered && removed);
		AT_PORTABLE_TEST_ASSERT(context,fixture.mCurrent[0].GetSize()==1 && ContainsBinding(fixture.mCurrent[0],"Test.Alpha",0x41,0));
		[parent close];
	}
	return true;
}

bool ATTestNativeUIAccelEditMacConflictReassignAndResetSheet(ATPortableTestContext& context) {
	@autoreleasepool {
		[NSApplication sharedApplication]; DialogFixture fixture; fixture.mCurrent[0].Clear(); fixture.mCurrent[1].Clear();
		fixture.mCurrent[0].Add({"Test.Alpha",1,{0x70,VDUIAccelerator::kModCtrl}}); fixture.mCurrent[1].Add({"Test.Beta",2,{0x70,VDUIAccelerator::kModCtrl}});
		NSWindow *parent=MakeParent(); __block BOOL droveConflict=NO; __block int stage=0;
		NSTimer *driver=DriveEditor(3.0,^(NSWindow *window,BOOL *done) {
			if(stage==0) { NSTableView *available=(NSTableView *)Control(window,@"altirra.accel.availableCommands"); NSInteger row=FindCommandRow(available,"Test.Gamma"); if(row>=0) [available selectRowIndexes:[NSIndexSet indexSetWithIndex:row] byExtendingSelection:NO]; [(NSPopUpButton *)Control(window,@"altirra.accel.context") selectItemAtIndex:2]; SendKey(window,0x7A,NSEventModifierFlagControl); Click(window,@"altirra.accel.add"); stage=1; return; }
			if(stage==1 && window.attachedSheet) { NSButton *button=FindButtonWithTitle(window.attachedSheet.contentView,@"Reassign"); if(button) { [button performClick:nil]; stage=2; } return; }
			if(stage==2 && !window.attachedSheet) { Click(window,@"altirra.accel.ok"); droveConflict=YES; *done=YES; }
		},^(BOOL) {});
		const bool accepted=ShowDriven(fixture,parent,driver);
		AT_PORTABLE_TEST_ASSERT(context,accepted && droveConflict);
		AT_PORTABLE_TEST_ASSERT(context,fixture.mCurrent[0].GetSize()==0 && fixture.mCurrent[1].GetSize()==0 && fixture.mCurrent[2].GetSize()==1 && ContainsBinding(fixture.mCurrent[2],"Test.Gamma",0x70,VDUIAccelerator::kModCtrl));
		__block BOOL resetAccepted=NO; __block int resetStage=0;
		driver=DriveEditor(3.0,^(NSWindow *window,BOOL *done) { if(resetStage==0) { Click(window,@"altirra.accel.reset"); resetStage=1; } else if(resetStage==1 && window.attachedSheet) { NSButton *button=FindButtonWithTitle(window.attachedSheet.contentView,@"Reset"); if(button) { [button performClick:nil]; resetStage=2; } } else if(resetStage==2 && !window.attachedSheet) { Click(window,@"altirra.accel.ok"); resetAccepted=YES; *done=YES; } },^(BOOL) {});
		AT_PORTABLE_TEST_ASSERT(context,ShowDriven(fixture,parent,driver));
		AT_PORTABLE_TEST_ASSERT(context,resetAccepted && ContainsBinding(fixture.mCurrent[0],"Test.Alpha",0x41,0) && ContainsBinding(fixture.mCurrent[1],"Test.Beta",0x42,VDUIAccelerator::kModCtrl) && ContainsBinding(fixture.mCurrent[2],"Test.Gamma",0x43,VDUIAccelerator::kModAlt));
		[parent close];
	}
	return true;
}

bool ATTestNativeUIAccelEditMacCookedIMEAndInvalidText(ATPortableTestContext& context) {
	@autoreleasepool {
		[NSApplication sharedApplication]; DialogFixture fixture; fixture.mCurrent[0].Clear(); fixture.mCurrent[0].Add({"Test.Beta",2,{0x78,VDUIAccelerator::kModCooked}}); NSWindow *parent=MakeParent(); __block BOOL drove=NO;
		NSTimer *driver=DriveEditor(3.0,^(NSWindow *window,BOOL *done) {
			NSTableView *available=(NSTableView *)Control(window,@"altirra.accel.availableCommands"); NSInteger row=FindCommandRow(available,"Test.Beta"); if(row>=0) [available selectRowIndexes:[NSIndexSet indexSetWithIndex:row] byExtendingSelection:NO];
			NSTextView *capture=(NSTextView *)Control(window,@"altirra.accel.capture"); [window makeFirstResponder:capture];
			[capture setMarkedText:@"あ" selectedRange:NSMakeRange(1,0) replacementRange:NSMakeRange(NSNotFound,0)]; [capture insertText:@"あ" replacementRange:NSMakeRange(NSNotFound,0)]; BOOL valid=((NSButton *)Control(window,@"altirra.accel.add")).enabled;
			[capture insertText:@"ab" replacementRange:NSMakeRange(NSNotFound,0)]; BOOL multiRejected=!((NSButton *)Control(window,@"altirra.accel.add")).enabled;
			[capture insertText:@"😀" replacementRange:NSMakeRange(NSNotFound,0)]; BOOL nonBmpRejected=!((NSButton *)Control(window,@"altirra.accel.add")).enabled;
			[capture setMarkedText:@"あ" selectedRange:NSMakeRange(1,0) replacementRange:NSMakeRange(NSNotFound,0)]; [capture insertText:@"あ" replacementRange:NSMakeRange(NSNotFound,0)]; Click(window,@"altirra.accel.add"); Click(window,@"altirra.accel.ok"); drove=valid && multiRejected && nonBmpRejected; *done=YES;
		},^(BOOL) {});
		const bool accepted=ShowDriven(fixture,parent,driver,"Test.Beta");
		AT_PORTABLE_TEST_ASSERT(context,drove && accepted && ContainsBinding(fixture.mCurrent[0],"Test.Beta",0x3042,VDUIAccelerator::kModCooked));
		[parent close];
	}
	return true;
}

bool ATTestNativeUIAccelEditMacPreselectAndParentClosure(ATPortableTestContext& context) {
	@autoreleasepool {
		[NSApplication sharedApplication]; DialogFixture fixture; fixture.mCurrent[1].Add({"Test.Beta",2,{0x42,VDUIAccelerator::kModCtrl}}); NSWindow *parent=MakeParent(); __block BOOL preselected=NO; __block int stage=0;
		NSTimer *driver=DriveEditor(3.0,^(NSWindow *window,BOOL *done) { if(stage==0) { NSTableView *bound=(NSTableView *)Control(window,@"altirra.accel.boundCommands"); preselected=bound.selectedRow>=0 && [window.firstResponder isEqual:Control(window,@"altirra.accel.capture")]; Click(window,@"altirra.accel.reset"); stage=1; } else if(stage==1 && window.attachedSheet) { [parent close]; *done=YES; } },^(BOOL) {});
		const bool accepted=ShowDriven(fixture,parent,driver,"Test.Beta");
		AT_PORTABLE_TEST_ASSERT(context,!accepted && preselected && fixture.mCurrent[1].GetSize()==1 && ContainsBinding(fixture.mCurrent[1],"Test.Beta",0x42,VDUIAccelerator::kModCtrl));
		NSWindow *reopened=MakeParent(); __block BOOL reopenedCancelled=NO;
		driver=DriveEditor(3.0,^(NSWindow *window,BOOL *done) { Click(window,@"altirra.accel.cancel"); reopenedCancelled=YES; *done=YES; },^(BOOL) {});
		AT_PORTABLE_TEST_ASSERT(context,!ShowDriven(fixture,reopened,driver));
		AT_PORTABLE_TEST_ASSERT(context,reopenedCancelled && fixture.mCurrent[1].GetSize()==1 && ContainsBinding(fixture.mCurrent[1],"Test.Beta",0x42,VDUIAccelerator::kModCtrl));
		[reopened close];
	}
	return true;
}

bool ATTestNativeUIAccelEditMacBindingSelectionAndUnboundPreselect(ATPortableTestContext& context) {
	@autoreleasepool {
		[NSApplication sharedApplication]; DialogFixture fixture; NSWindow *parent=MakeParent();
		fixture.mCurrent[1].Add({"Test.Beta",2,{0x42,VDUIAccelerator::kModCtrl}});
		__block BOOL selectedBinding=NO,filteredBinding=NO;
		NSTimer *driver=DriveEditor(3.0,^(NSWindow *window,BOOL *done) {
			NSTableView *bound=(NSTableView *)Control(window,@"altirra.accel.boundCommands"),*available=(NSTableView *)Control(window,@"altirra.accel.availableCommands");
			const NSInteger beta=FindCommandRow(bound,"Test.Beta",1);
			if(beta>=0) [bound selectRowIndexes:[NSIndexSet indexSetWithIndex:beta] byExtendingSelection:NO];
			selectedBinding=available.selectedRow==FindCommandRow(available,"Test.Beta");
			SendKey(window,0x63); Click(window,@"altirra.accel.add");
			NSTextField *search=(NSTextField *)Control(window,@"altirra.accel.quickSearch"); search.stringValue=@"Gamma"; [search.delegate controlTextDidChange:[NSNotification notificationWithName:NSControlTextDidChangeNotification object:search]];
			const NSInteger alpha=FindCommandRow(bound,"Test.Alpha",1);
			if(alpha>=0) [bound selectRowIndexes:[NSIndexSet indexSetWithIndex:alpha] byExtendingSelection:NO];
			filteredBinding=available.selectedRow<0 && !((NSButton *)Control(window,@"altirra.accel.add")).enabled;
			Click(window,@"altirra.accel.ok"); *done=YES;
		},^(BOOL) {});
		AT_PORTABLE_TEST_ASSERT(context,ShowDriven(fixture,parent,driver));
		AT_PORTABLE_TEST_ASSERT(context,selectedBinding && filteredBinding && ContainsBinding(fixture.mCurrent[1],"Test.Beta",0x72,0));
		__block BOOL unboundPreselected=NO;
		driver=DriveEditor(3.0,^(NSWindow *window,BOOL *done) {
			NSTableView *available=(NSTableView *)Control(window,@"altirra.accel.availableCommands");
			unboundPreselected=available.selectedRow==FindCommandRow(available,"Test.Gamma") && window.firstResponder==Control(window,@"altirra.accel.capture");
			SendKey(window,0x76); Click(window,@"altirra.accel.add"); Click(window,@"altirra.accel.ok"); *done=YES;
		},^(BOOL) {});
		AT_PORTABLE_TEST_ASSERT(context,ShowDriven(fixture,parent,driver,"Test.Gamma"));
		AT_PORTABLE_TEST_ASSERT(context,unboundPreselected && ContainsBinding(fixture.mCurrent[0],"Test.Gamma",0x73,0));
		[parent close];
	}
	return true;
}
