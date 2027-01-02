#import <AppKit/AppKit.h>
#include <at/atnativeui/acceleditdialog.h>
#include <at/atnativeui/acceleditmodel.h>
#include <vd2/Dita/accel_macos.h>
#include <vd2/system/strutil.h>
#include <algorithm>
#include <string>

@class ATMacAcceleratorEditorController;

@interface ATMacAcceleratorCaptureView : NSTextView {
@public
	ATMacAcceleratorEditorController *mpOwner;
	BOOL mbTextCapture;
}
@end

@interface ATMacAcceleratorEditorController : NSObject <NSWindowDelegate,NSTableViewDataSource,NSTableViewDelegate,NSTextFieldDelegate> {
@public
	NSWindow *mpWindow;
	NSWindow *mpParent;
	NSTableView *mpAvailableTable;
	NSTableView *mpBoundTable;
	NSTextField *mpSearch;
	ATMacAcceleratorCaptureView *mpCapture;
	NSPopUpButton *mpContext;
	NSButton *mpKeyUp;
	NSButton *mpAdd;
	NSButton *mpRemove;
	NSButton *mpNextKey;
	NSTextField *mpStatus;
	NSTimer *mpLifetimeTimer;
	ATUIAcceleratorEditorModel mModel;
	vdfastvector<uint32> mFilteredCommands;
	vdvector<VDAccelTableDefinition> mDefaults;
	std::string mPreselected;
	VDUIAccelerator mCapturedAccelerator;
	BOOL mHasCapturedAccelerator;
	const wchar_t *const *mpContextNames;
	uint32 mTableCount;
	VDAccelTableDefinition *mpOutputTables;
	std::string mPendingCommand;
	uint32 mPendingCommandId;
	VDUIAccelerator mPendingAccel;
	uint32 mPendingContext;
	uint64 mSheetToken;
	BOOL mbModalRunning;
	BOOL mbFinishing;
	BOOL mbAccepted;
	BOOL mbNextKeyArmed;
}
-(BOOL)initializeWithCommands:(const VDAccelToCommandEntry *)commands commandCount:(uint32)commandCount tables:(VDAccelTableDefinition *)tables defaults:(const VDAccelTableDefinition *)defaults tableCount:(uint32)tableCount contexts:(const wchar_t *const *)contextNames preselected:(const char *)preselected;
-(void)runWithParent:(NSWindow *)parent;
-(void)finish:(BOOL)accepted;
-(void)refreshBindingsSelecting:(NSInteger)index;
-(void)updateCaptureFromSelection;
-(void)captureKeyEvent:(NSEvent *)event;
-(void)captureText:(NSString *)text;
-(void)startBindConfirmation;
-(void)startResetConfirmation;
-(void)parentClosed:(NSNotification *)notification;
-(void)checkLifetime:(NSTimer *)timer;
-(void)searchChanged:(id)sender;
-(void)addBinding:(id)sender;
-(void)removeBinding:(id)sender;
-(void)resetBindings:(id)sender;
-(void)toggleKeyUp:(id)sender;
-(void)armNextKey:(id)sender;
-(void)accept:(id)sender;
-(void)cancel:(id)sender;
@end

@implementation ATMacAcceleratorCaptureView
-(BOOL)acceptsFirstResponder { return YES; }
-(void)keyDown:(NSEvent *)event {
	if(mpOwner && (event.modifierFlags&NSEventModifierFlagCommand)) { [mpOwner captureKeyEvent:event]; return; }
	if(mpOwner && !mbTextCapture) { [mpOwner captureKeyEvent:event]; return; }
	if(!mbTextCapture && event.keyCode==0x30) { [self.window selectNextKeyView:self]; return; }
	[super keyDown:event];
}
-(BOOL)performKeyEquivalent:(NSEvent *)event {
	if(!mpOwner || self.window.firstResponder!=self) return [super performKeyEquivalent:event];
	if(event.modifierFlags&NSEventModifierFlagCommand) { [mpOwner captureKeyEvent:event]; return YES; }
	if(event.keyCode==0x30) {
		if(((ATMacAcceleratorEditorController *)mpOwner)->mbNextKeyArmed) [mpOwner captureKeyEvent:event];
		else if(event.modifierFlags&NSEventModifierFlagShift) [self.window selectPreviousKeyView:self];
		else [self.window selectNextKeyView:self];
		return YES;
	}
	if(event.keyCode==0x24 || event.keyCode==0x35) {
		if(mbTextCapture) {
			unichar c=event.keyCode==0x24 ? '\r' : 0x1B;
			NSString *text=[NSString stringWithCharacters:&c length:1]; [mpOwner captureText:text];
		} else [mpOwner captureKeyEvent:event];
		return YES;
	}
	return [super performKeyEquivalent:event];
}
-(void)insertText:(id)value replacementRange:(NSRange)range {
	if(!mbTextCapture || !mpOwner) return;
	NSString *text=[value isKindOfClass:NSString.class] ? value : ([value isKindOfClass:NSAttributedString.class] ? [(NSAttributedString *)value string] : nil);
	if(text) { NSString *committed=[text copy]; [self unmarkText]; [mpOwner captureText:committed]; [committed release]; }
}
-(void)doCommandBySelector:(SEL)selector {
	if(mbTextCapture && mpOwner) {
		unichar c=0;
		if(selector==@selector(insertTab:)) c='\t';
		else if(selector==@selector(insertNewline:) || selector==@selector(insertLineBreak:)) c='\r';
		else if(selector==@selector(deleteBackward:)) c='\b';
		else if(selector==@selector(cancelOperation:)) c=0x1B;
		if(c) { NSString *text=[NSString stringWithCharacters:&c length:1]; [mpOwner captureText:text]; return; }
	}
	[super doCommandBySelector:selector];
}
@end

namespace {
NSString *WideString(const wchar_t *text) {
	const VDStringA utf8=VDTextWToU8(text ? text : L"",-1);
	return [NSString stringWithUTF8String:utf8.c_str()] ?: @"";
}
NSString *Utf8String(const char *text) { return text ? ([NSString stringWithUTF8String:text] ?: @"") : @""; }
uint32 AcceleratorModifiers(NSEventModifierFlags flags) {
	uint32 modifiers=0;
	if(flags&NSEventModifierFlagControl) modifiers|=VDUIAccelerator::kModCtrl;
	if(flags&NSEventModifierFlagShift) modifiers|=VDUIAccelerator::kModShift;
	if(flags&NSEventModifierFlagOption) modifiers|=VDUIAccelerator::kModAlt;
	return modifiers;
}
}

@implementation ATMacAcceleratorEditorController
-(BOOL)initializeWithCommands:(const VDAccelToCommandEntry *)commands commandCount:(uint32)commandCount tables:(VDAccelTableDefinition *)tables defaults:(const VDAccelTableDefinition *)defaults tableCount:(uint32)tableCount contexts:(const wchar_t *const *)contextNames preselected:(const char *)preselected {
	if(!contextNames || !tableCount || !mModel.Initialize(commands,commandCount,tables,tableCount)) return NO;
	mpContextNames=contextNames; mTableCount=tableCount; mpOutputTables=tables;
	if(defaults) { /* Keep a private copy for Reset so caller-owned data may go away after entry. */ mDefaults.reserve(tableCount); for(uint32 i=0;i<tableCount;++i) mDefaults.push_back(defaults[i]); }
	else { mDefaults.resize(tableCount); }
	if(preselected) mPreselected=preselected;
	return YES;
}
-(void)dealloc {
	if(mpLifetimeTimer) [mpLifetimeTimer invalidate];
	if(mpWindow) { mpWindow.delegate=nil; [mpWindow close]; [mpWindow release]; }
	[mpParent release]; [mpLifetimeTimer release];
	[super dealloc];
}
-(void)buildWindow {
	mpWindow=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,860,530) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable backing:NSBackingStoreBuffered defer:NO];
	mpWindow.releasedWhenClosed=NO; mpWindow.title=@"Configure Keyboard Shortcuts"; mpWindow.identifier=@"altirra.accel.editor"; mpWindow.delegate=self; mpWindow.contentMinSize=NSMakeSize(850,470);
	NSView *content=mpWindow.contentView;
	NSTextField *availableLabel=[NSTextField labelWithString:@"Available commands:"]; availableLabel.identifier=@"altirra.accel.availableLabel";
	mpSearch=[NSTextField textFieldWithString:@""]; mpSearch.identifier=@"altirra.accel.quickSearch"; mpSearch.placeholderString=@"Quick Search"; mpSearch.delegate=self;
	mpAvailableTable=[[[NSTableView alloc] initWithFrame:NSZeroRect] autorelease]; mpAvailableTable.identifier=@"altirra.accel.availableCommands"; mpAvailableTable.dataSource=self; mpAvailableTable.delegate=self; mpAvailableTable.allowsMultipleSelection=NO;
	NSTableColumn *availableColumn=[[[NSTableColumn alloc] initWithIdentifier:@"command"] autorelease]; availableColumn.title=@"Command"; [mpAvailableTable addTableColumn:availableColumn];
	NSScrollView *availableScroll=[[[NSScrollView alloc] initWithFrame:NSZeroRect] autorelease]; availableScroll.identifier=@"altirra.accel.availableScroll"; availableScroll.documentView=mpAvailableTable; availableScroll.hasVerticalScroller=YES; availableScroll.borderType=NSBezelBorder;
	NSTextField *boundLabel=[NSTextField labelWithString:@"Bound commands:"];
	mpBoundTable=[[[NSTableView alloc] initWithFrame:NSZeroRect] autorelease]; mpBoundTable.identifier=@"altirra.accel.boundCommands"; mpBoundTable.dataSource=self; mpBoundTable.delegate=self; mpBoundTable.allowsMultipleSelection=NO; mpBoundTable.autoresizingMask=NSViewWidthSizable;
	mpBoundTable.columnAutoresizingStyle=NSTableViewLastColumnOnlyAutoresizingStyle;
	const NSArray *titles=@[@"Context",@"Command",@"Shortcut"];
	const CGFloat widths[]={84,300,150},minimumWidths[]={70,240,100};
	for(NSUInteger i=0;i<titles.count;++i) {
		NSTableColumn *column=[[[NSTableColumn alloc] initWithIdentifier:[NSString stringWithFormat:@"column%lu",(unsigned long)i]] autorelease];
		column.title=titles[i]; column.minWidth=minimumWidths[i]; column.width=widths[i];
		[mpBoundTable addTableColumn:column];
	}
	NSScrollView *boundScroll=[[[NSScrollView alloc] initWithFrame:NSZeroRect] autorelease]; boundScroll.identifier=@"altirra.accel.boundScroll"; boundScroll.documentView=mpBoundTable; boundScroll.hasVerticalScroller=YES; boundScroll.hasHorizontalScroller=YES; boundScroll.autohidesScrollers=YES; boundScroll.borderType=NSBezelBorder;
	NSTextField *shortcutLabel=[NSTextField labelWithString:@"Shortcut:"];
	mpCapture=[[[ATMacAcceleratorCaptureView alloc] initWithFrame:NSMakeRect(0,0,220,24)] autorelease]; mpCapture->mpOwner=self; mpCapture.identifier=@"altirra.accel.capture"; mpCapture.editable=YES; mpCapture.selectable=YES; mpCapture.richText=NO; mpCapture.font=[NSFont systemFontOfSize:NSFont.smallSystemFontSize]; mpCapture.textContainerInset=NSMakeSize(4,3); mpCapture.string=@"Press a key";
	mpContext=[[[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO] autorelease]; mpContext.identifier=@"altirra.accel.context";
	for(uint32 i=0;i<mTableCount;++i) [mpContext addItemWithTitle:WideString(mpContextNames[i])];
	mpKeyUp=[NSButton checkboxWithTitle:@"Key up" target:self action:@selector(toggleKeyUp:)]; mpKeyUp.identifier=@"altirra.accel.keyup";
	mpNextKey=[NSButton buttonWithTitle:@"Next key…" target:self action:@selector(armNextKey:)]; mpNextKey.identifier=@"altirra.accel.nextKey";
	mpAdd=[NSButton buttonWithTitle:@"Add" target:self action:@selector(addBinding:)]; mpAdd.identifier=@"altirra.accel.add";
	mpRemove=[NSButton buttonWithTitle:@"Remove" target:self action:@selector(removeBinding:)]; mpRemove.identifier=@"altirra.accel.remove";
	NSButton *reset=[NSButton buttonWithTitle:@"Reset to Defaults" target:self action:@selector(resetBindings:)]; reset.identifier=@"altirra.accel.reset";
	NSButton *ok=[NSButton buttonWithTitle:@"OK" target:self action:@selector(accept:)]; ok.identifier=@"altirra.accel.ok"; ok.keyEquivalent=@"\r";
	NSButton *cancel=[NSButton buttonWithTitle:@"Cancel" target:self action:@selector(cancel:)]; cancel.identifier=@"altirra.accel.cancel";
	mpStatus=[NSTextField labelWithString:@""]; mpStatus.identifier=@"altirra.accel.status"; mpStatus.textColor=NSColor.systemRedColor; mpStatus.lineBreakMode=NSLineBreakByTruncatingTail;
	NSArray *views=@[availableLabel,mpSearch,availableScroll,boundLabel,boundScroll,shortcutLabel,mpCapture,mpContext,mpKeyUp,mpNextKey,mpAdd,mpRemove,reset,ok,cancel,mpStatus];
	for(NSView *view in views) { view.translatesAutoresizingMaskIntoConstraints=NO; [content addSubview:view]; }
	[NSLayoutConstraint activateConstraints:@[
		[availableLabel.leadingAnchor constraintEqualToAnchor:content.leadingAnchor constant:18],[availableLabel.topAnchor constraintEqualToAnchor:content.topAnchor constant:18],
		[mpSearch.leadingAnchor constraintEqualToAnchor:availableLabel.leadingAnchor],[mpSearch.topAnchor constraintEqualToAnchor:availableLabel.bottomAnchor constant:7],[mpSearch.widthAnchor constraintEqualToConstant:250],
		[availableScroll.leadingAnchor constraintEqualToAnchor:availableLabel.leadingAnchor],[availableScroll.topAnchor constraintEqualToAnchor:mpSearch.bottomAnchor constant:7],[availableScroll.bottomAnchor constraintEqualToAnchor:content.bottomAnchor constant:-58],[availableScroll.widthAnchor constraintEqualToConstant:250],
		[boundLabel.leadingAnchor constraintEqualToAnchor:availableScroll.trailingAnchor constant:16],[boundLabel.topAnchor constraintEqualToAnchor:content.topAnchor constant:18],
		[boundScroll.leadingAnchor constraintEqualToAnchor:boundLabel.leadingAnchor],[boundScroll.trailingAnchor constraintEqualToAnchor:content.trailingAnchor constant:-18],[boundScroll.topAnchor constraintEqualToAnchor:boundLabel.bottomAnchor constant:7],[boundScroll.bottomAnchor constraintEqualToAnchor:content.bottomAnchor constant:-172],
		[shortcutLabel.leadingAnchor constraintEqualToAnchor:boundLabel.leadingAnchor],[shortcutLabel.topAnchor constraintEqualToAnchor:boundScroll.bottomAnchor constant:12],
		[mpCapture.leadingAnchor constraintEqualToAnchor:shortcutLabel.trailingAnchor constant:10],[mpCapture.centerYAnchor constraintEqualToAnchor:shortcutLabel.centerYAnchor],[mpCapture.widthAnchor constraintEqualToConstant:180],[mpCapture.heightAnchor constraintEqualToConstant:25],
		[mpContext.leadingAnchor constraintEqualToAnchor:mpCapture.trailingAnchor constant:9],[mpContext.centerYAnchor constraintEqualToAnchor:mpCapture.centerYAnchor],[mpContext.trailingAnchor constraintLessThanOrEqualToAnchor:content.trailingAnchor constant:-18],
		[mpAdd.leadingAnchor constraintEqualToAnchor:mpContext.trailingAnchor constant:8],[mpAdd.centerYAnchor constraintEqualToAnchor:mpKeyUp.centerYAnchor],[mpRemove.leadingAnchor constraintEqualToAnchor:mpAdd.trailingAnchor constant:8],[mpRemove.centerYAnchor constraintEqualToAnchor:mpKeyUp.centerYAnchor],[mpRemove.trailingAnchor constraintEqualToAnchor:content.trailingAnchor constant:-18],
		[mpKeyUp.leadingAnchor constraintEqualToAnchor:boundLabel.leadingAnchor],[mpKeyUp.topAnchor constraintEqualToAnchor:mpCapture.bottomAnchor constant:11],
		[mpNextKey.leadingAnchor constraintEqualToAnchor:mpKeyUp.trailingAnchor constant:14],[mpNextKey.centerYAnchor constraintEqualToAnchor:mpKeyUp.centerYAnchor],
		[mpStatus.leadingAnchor constraintEqualToAnchor:boundLabel.leadingAnchor],[mpStatus.trailingAnchor constraintEqualToAnchor:content.trailingAnchor constant:-18],[mpStatus.topAnchor constraintEqualToAnchor:mpKeyUp.bottomAnchor constant:6],
		[reset.leadingAnchor constraintEqualToAnchor:content.leadingAnchor constant:18],[reset.bottomAnchor constraintEqualToAnchor:content.bottomAnchor constant:-16],[ok.trailingAnchor constraintEqualToAnchor:cancel.leadingAnchor constant:-8],[ok.bottomAnchor constraintEqualToAnchor:content.bottomAnchor constant:-16],[cancel.trailingAnchor constraintEqualToAnchor:content.trailingAnchor constant:-18],[cancel.bottomAnchor constraintEqualToAnchor:content.bottomAnchor constant:-16]
	]];
	[mpAdd setEnabled:NO]; [mpRemove setEnabled:NO];
	[self refilter]; [self refreshBindingsSelecting:-1];
	if(!mPreselected.empty()) {
		[mpAvailableTable deselectAll:nil];
		for(size_t i=0;i<mFilteredCommands.size();++i) if(mModel.GetCommands()[mFilteredCommands[i]].mName==mPreselected.c_str()) { [mpAvailableTable selectRowIndexes:[NSIndexSet indexSetWithIndex:i] byExtendingSelection:NO]; break; }
		for(NSInteger i=0;i<(NSInteger)mModel.GetBindings().size();++i) if(mModel.GetBindings()[i].mCommand==mPreselected.c_str()) { [mpBoundTable selectRowIndexes:[NSIndexSet indexSetWithIndex:i] byExtendingSelection:NO]; [self updateCaptureFromSelection]; break; }
		[mpWindow makeFirstResponder:mpCapture];
	} else [mpWindow makeFirstResponder:mpSearch];
}
-(void)runWithParent:(NSWindow *)parent {
	mpParent=[parent retain]; [self buildWindow];
	if(mbFinishing || (parent && !parent.isVisible)) { [self finish:NO]; return; }
	if(parent) [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(parentClosed:) name:NSWindowWillCloseNotification object:parent];
	if(mbFinishing || (parent && !parent.isVisible)) { [self finish:NO]; [[NSNotificationCenter defaultCenter] removeObserver:self]; return; }
	[mpWindow center]; [mpWindow makeKeyAndOrderFront:nil];
	mpLifetimeTimer=[[NSTimer timerWithTimeInterval:0.1 target:self selector:@selector(checkLifetime:) userInfo:nil repeats:YES] retain];
	for(NSRunLoopMode mode in @[NSRunLoopCommonModes,NSModalPanelRunLoopMode,NSDefaultRunLoopMode]) [NSRunLoop.mainRunLoop addTimer:mpLifetimeTimer forMode:mode];
	if(!mbFinishing && (!mpParent || mpParent.isVisible)) {
		mbModalRunning=YES; [NSApp runModalForWindow:mpWindow]; mbModalRunning=NO;
	} else [self finish:NO];
	[mpLifetimeTimer invalidate]; [mpLifetimeTimer release]; mpLifetimeTimer=nil;
	[[NSNotificationCenter defaultCenter] removeObserver:self];
	if(mpWindow.isVisible) [mpWindow close];
}
-(void)finish:(BOOL)accepted {
	if(mbFinishing) return;
	mbFinishing=YES; mbAccepted=accepted; ++mSheetToken;
	NSWindow *sheet=[mpWindow.attachedSheet retain];
	if(sheet) { [mpWindow endSheet:sheet returnCode:NSModalResponseCancel]; [sheet orderOut:nil]; [sheet release]; }
	if(mbModalRunning) [NSApp stopModal];
	if(mpWindow.isVisible) [mpWindow close];
}
-(void)windowWillClose:(NSNotification *)notification { if(notification.object==mpWindow && !mbFinishing) [self finish:NO]; }
-(void)parentClosed:(NSNotification *)notification { if(notification.object==mpParent) [self finish:NO]; }
-(void)checkLifetime:(NSTimer *)timer {
	if(mbFinishing) return;
	if(mpParent && (!mpParent.isVisible || mpParent.isMiniaturized)) [self finish:NO];
}
-(void)accept:(id)sender {
	[mpWindow makeFirstResponder:nil];
	if(!mbFinishing) [self finish:YES];
}
-(void)cancel:(id)sender { [self finish:NO]; }
-(void)searchChanged:(id)sender { [self refilter]; }
-(void)controlTextDidChange:(NSNotification *)notification { if(notification.object==mpSearch) [self refilter]; }
-(void)refilter {
	const char *utf8=mpSearch.stringValue.UTF8String ?: "";
	std::string pattern="*"; pattern+=utf8; pattern+="*";
	mModel.FilterCommands(pattern.c_str(),mFilteredCommands); [mpAvailableTable reloadData];
	if(mFilteredCommands.size()) [mpAvailableTable selectRowIndexes:[NSIndexSet indexSetWithIndex:0] byExtendingSelection:NO];
	[self updateAddEnabled];
}
-(NSInteger)numberOfRowsInTableView:(NSTableView *)tableView {
	return tableView==mpAvailableTable ? (NSInteger)mFilteredCommands.size() : (NSInteger)mModel.GetBindings().size();
}
-(NSView *)tableView:(NSTableView *)tableView viewForTableColumn:(NSTableColumn *)column row:(NSInteger)row {
	NSTableCellView *cell=[tableView makeViewWithIdentifier:column.identifier owner:self];
	if(!cell) { cell=[[[NSTableCellView alloc] initWithFrame:NSMakeRect(0,0,120,20)] autorelease]; cell.identifier=column.identifier; NSTextField *field=[NSTextField labelWithString:@""]; field.translatesAutoresizingMaskIntoConstraints=NO; field.lineBreakMode=NSLineBreakByTruncatingTail; cell.textField=field; [cell addSubview:field]; [NSLayoutConstraint activateConstraints:@[[field.leadingAnchor constraintEqualToAnchor:cell.leadingAnchor constant:4],[field.trailingAnchor constraintEqualToAnchor:cell.trailingAnchor constant:-4],[field.centerYAnchor constraintEqualToAnchor:cell.centerYAnchor]]]; }
	if(tableView==mpAvailableTable) { if(row>=0 && (size_t)row<mFilteredCommands.size()) cell.textField.stringValue=Utf8String(mModel.GetCommands()[mFilteredCommands[row]].mName.c_str()); }
	else if(row>=0 && (size_t)row<mModel.GetBindings().size()) {
		const auto& binding=mModel.GetBindings()[row];
		if([column.identifier isEqualToString:@"column0"]) cell.textField.stringValue=WideString(mpContextNames[binding.mContext]);
		else if([column.identifier isEqualToString:@"column1"]) cell.textField.stringValue=Utf8String(binding.mCommand.c_str());
		else { VDStringW display; VDUIGetAcceleratorString(binding.mAccelerator,display); cell.textField.stringValue=WideString(display.c_str()); }
	}
	return cell;
}
-(void)tableViewSelectionDidChange:(NSNotification *)notification {
	if(notification.object==mpBoundTable) [self updateCaptureFromSelection];
	[self updateAddEnabled];
}
-(void)tableView:(NSTableView *)tableView didClickTableColumn:(NSTableColumn *)column {
	if(tableView!=mpBoundTable) return;
	const NSInteger row=mpBoundTable.selectedRow;
	NSUInteger index=[mpBoundTable.tableColumns indexOfObjectIdenticalTo:column];
	mModel.CycleSortColumn((uint32)index); [self refreshBindingsSelecting:row];
}
-(void)refreshBindingsSelecting:(NSInteger)index {
	[mpBoundTable reloadData];
	if(index>=0 && index<mpBoundTable.numberOfRows) [mpBoundTable selectRowIndexes:[NSIndexSet indexSetWithIndex:index] byExtendingSelection:NO];
	[self updateCaptureFromSelection]; [self updateAddEnabled];
}
-(void)updateCaptureFromSelection {
	NSInteger row=mpBoundTable.selectedRow;
	if(row<0 || (size_t)row>=mModel.GetBindings().size()) { mpCapture.string=@"Press a key"; mpCapture->mbTextCapture=NO; mHasCapturedAccelerator=NO; mpKeyUp.state=NSControlStateValueOff; [mpRemove setEnabled:NO]; [self updateAddEnabled]; return; }
	const auto& binding=mModel.GetBindings()[row];
	NSInteger commandRow=-1;
	for(size_t i=0;i<mFilteredCommands.size();++i)
		if(!vdstricmp(mModel.GetCommands()[mFilteredCommands[i]].mName.c_str(),binding.mCommand.c_str())) { commandRow=(NSInteger)i; break; }
	if(commandRow>=0) [mpAvailableTable selectRowIndexes:[NSIndexSet indexSetWithIndex:commandRow] byExtendingSelection:NO];
	else [mpAvailableTable deselectAll:nil];
	const VDUIAccelerator accel=binding.mAccelerator;
	mCapturedAccelerator=accel; mHasCapturedAccelerator=YES;
	VDStringW text; VDUIGetAcceleratorString(accel,text); mpCapture.string=WideString(text.c_str());
	mpCapture->mbTextCapture=(accel.mModifiers&VDUIAccelerator::kModCooked)!=0;
	mpKeyUp.state=(accel.mModifiers&VDUIAccelerator::kModUp)?NSControlStateValueOn:NSControlStateValueOff;
	if(mModel.GetBindings()[row].mContext<mTableCount) [mpContext selectItemAtIndex:mModel.GetBindings()[row].mContext];
	[mpRemove setEnabled:YES]; [self updateAddEnabled];
}
-(void)updateAddEnabled {
	const NSInteger selected=mpAvailableTable.selectedRow;
	[mpAdd setEnabled:selected>=0 && (size_t)selected<mFilteredCommands.size() && mTableCount && !mbFinishing && mHasCapturedAccelerator];
}
-(void)captureKeyEvent:(NSEvent *)event {
	if(event.modifierFlags&NSEventModifierFlagCommand) { mHasCapturedAccelerator=NO; mpCapture.string=@""; mpStatus.stringValue=@"Command shortcuts are reserved for native menu commands."; [self updateAddEnabled]; return; }
	bool extended=false;
	const uint32 virtualKey=VDUIGetVirtualKeyForMacKey(event.keyCode,extended);
	if(!virtualKey) { mHasCapturedAccelerator=NO; mpCapture.string=@""; mpCapture->mbTextCapture=NO; mpStatus.stringValue=@"This host key has no supported virtual-key mapping."; [self updateAddEnabled]; return; }
	if(event.keyCode==0x30 && !mbNextKeyArmed) { [mpWindow selectNextKeyView:mpCapture]; return; }
	VDUIAccelerator accel { virtualKey, AcceleratorModifiers(event.modifierFlags) | (extended ? VDUIAccelerator::kModExtended : 0) };
	if(mpKeyUp.state==NSControlStateValueOn) accel.mModifiers|=VDUIAccelerator::kModUp;
	mCapturedAccelerator=accel; mHasCapturedAccelerator=YES;
	VDStringW display; VDUIGetAcceleratorString(accel,display);
	mpCapture->mbTextCapture=NO; mpCapture.string=WideString(display.c_str());
	mpStatus.stringValue=@""; mbNextKeyArmed=NO; [mpNextKey setTitle:@"Next key…"]; [self updateAddEnabled];
}
-(void)captureText:(NSString *)text {
	if(text.length!=1 || ([text characterAtIndex:0]>=0xD800 && [text characterAtIndex:0]<=0xDFFF)) { mHasCapturedAccelerator=NO; mpCapture.string=@""; mpStatus.stringValue=@"Enter one supported BMP character for a cooked shortcut."; [self updateAddEnabled]; return; }
	const unichar c=[text characterAtIndex:0];
	VDUIAccelerator accel { c,VDUIAccelerator::kModCooked };
	if(mpKeyUp.state==NSControlStateValueOn) accel.mModifiers|=VDUIAccelerator::kModUp;
	mCapturedAccelerator=accel; mHasCapturedAccelerator=YES;
	VDStringW display; VDUIGetAcceleratorString(accel,display); mpCapture.string=WideString(display.c_str()); mpCapture->mbTextCapture=YES; mpStatus.stringValue=@""; mbNextKeyArmed=NO; [self updateAddEnabled];
}
-(void)toggleKeyUp:(id)sender {
	if(!mHasCapturedAccelerator) return;
	if(mpKeyUp.state==NSControlStateValueOn) mCapturedAccelerator.mModifiers|=VDUIAccelerator::kModUp;
	else mCapturedAccelerator.mModifiers&=~VDUIAccelerator::kModUp;
	VDStringW display; VDUIGetAcceleratorString(mCapturedAccelerator,display); mpCapture.string=WideString(display.c_str());
}
-(void)armNextKey:(id)sender { mbNextKeyArmed=YES; mpCapture->mbTextCapture=NO; [mpNextKey setTitle:@"Press next key…"]; mpStatus.stringValue=@"The next key, including Tab, will be captured."; [mpWindow makeFirstResponder:mpCapture]; }
-(void)addBinding:(id)sender {
	NSInteger commandRow=mpAvailableTable.selectedRow;
	if(commandRow<0 || (size_t)commandRow>=mFilteredCommands.size()) return;
	const auto& command=mModel.GetCommands()[mFilteredCommands[commandRow]];
	// Captured state is retained as a real accelerator alongside the rendered text.
	if(!mHasCapturedAccelerator) { mpStatus.stringValue=@"Capture a key before adding a shortcut."; return; }
	mPendingCommand=command.mName.c_str(); mPendingCommandId=command.mId; mPendingAccel=mCapturedAccelerator; mPendingContext=(uint32)std::max<NSInteger>(0,mpContext.indexOfSelectedItem);
	const size_t conflict=mModel.FindConflict(mPendingAccel);
	if(conflict!=size_t(-1)) [self startBindConfirmation]; else [self commitPendingBinding];
}
-(void)commitPendingBinding {
	const size_t index=mModel.Bind(mPendingCommand.c_str(),mPendingCommandId,mPendingAccel,mPendingContext);
	if(index==size_t(-1)) return;
	[self refreshBindingsSelecting:(NSInteger)index]; mpStatus.stringValue=@"";
}
-(void)startBindConfirmation {
	const size_t conflict=mModel.FindConflict(mPendingAccel);
	if(conflict==size_t(-1)) { [self commitPendingBinding]; return; }
	const std::string previous=mModel.GetBindings()[conflict].mCommand.c_str();
	VDStringW key; VDUIGetAcceleratorString(mPendingAccel,key);
	NSAlert *alert=[[[NSAlert alloc] init] autorelease]; alert.messageText=@"Shortcut Already Bound"; alert.informativeText=[NSString stringWithFormat:@"The shortcut %@ is already assigned to %@. Reassign it to %@?",WideString(key.c_str()),Utf8String(previous.c_str()),Utf8String(mPendingCommand.c_str())]; [alert addButtonWithTitle:@"Reassign"]; [alert addButtonWithTitle:@"Cancel"];
	const uint64 token=++mSheetToken; ATMacAcceleratorEditorController *pin=[self retain];
	[alert beginSheetModalForWindow:mpWindow completionHandler:^(NSModalResponse response) { if(pin->mSheetToken==token && !pin->mbFinishing && pin->mpWindow.isVisible && response==NSAlertFirstButtonReturn) [pin commitPendingBinding]; [pin release]; }];
}
-(void)removeBinding:(id)sender {
	NSInteger row=mpBoundTable.selectedRow; if(row<0) return;
	if(mModel.Remove((size_t)row)) [self refreshBindingsSelecting:std::min<NSInteger>(row,(NSInteger)mModel.GetBindings().size()-1)];
}
-(void)resetBindings:(id)sender { [self startResetConfirmation]; }
-(void)startResetConfirmation {
	NSAlert *alert=[[[NSAlert alloc] init] autorelease]; alert.messageText=@"Reset Keyboard Shortcuts?"; alert.informativeText=@"Restore all keyboard shortcuts to their defaults?"; [alert addButtonWithTitle:@"Reset"]; [alert addButtonWithTitle:@"Cancel"];
	const uint64 token=++mSheetToken; ATMacAcceleratorEditorController *pin=[self retain];
	[alert beginSheetModalForWindow:mpWindow completionHandler:^(NSModalResponse response) { if(pin->mSheetToken==token && !pin->mbFinishing && pin->mpWindow.isVisible && response==NSAlertFirstButtonReturn && pin->mModel.LoadTables(pin->mDefaults.data(),pin->mTableCount)) [pin refreshBindingsSelecting:-1]; [pin release]; }];
}
@end

bool ATUIShowDialogEditAccelerators(VDGUIHandle parent,const VDAccelToCommandEntry *commands,uint32 commandCount,VDAccelTableDefinition *tables,const VDAccelTableDefinition *defaults,uint32 tableCount,const wchar_t *const *contextNames,const char *preSelectedCommand) {
	if(!tables || !defaults || !tableCount || !contextNames) return false;
	@autoreleasepool {
		ATMacAcceleratorEditorController *controller=[[ATMacAcceleratorEditorController alloc] init];
		if(![controller initializeWithCommands:commands commandCount:commandCount tables:tables defaults:defaults tableCount:tableCount contexts:contextNames preselected:preSelectedCommand]) { [controller release]; return false; }
		[controller runWithParent:(NSWindow *)parent];
		const bool accepted=controller->mbAccepted;
		if(accepted) controller->mModel.CopyTables(tables,tableCount);
		[controller release];
		return accepted;
	}
}
