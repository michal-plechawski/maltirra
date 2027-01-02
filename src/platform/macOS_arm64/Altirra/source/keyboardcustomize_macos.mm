// Native custom keyboard mapping editor.
#import <AppKit/AppKit.h>
#include <Carbon/Carbon.h>
#include <keyboardcustomize_macos.h>
#include <application_macos.h>
#include <keyboardcustomize.h>
#include <keyboardinput_macos.h>
#include <keyboardmap.h>
#include <vd2/system/strutil.h>
#include <algorithm>
#include <cstdint>

namespace {
constexpr size_t kMaximumKeyboardMappings=0x3FFF;
constexpr uint32 kInvalidScanCode=0xFFFFFFFFU;
NSString *WideString(const wchar_t *text) {
	const VDStringA utf8=VDTextWToU8(text ? text : L"",-1);
	return [NSString stringWithUTF8String:utf8.c_str()] ?: @"";
}
VDStringW WideText(NSString *text) {
	const char *utf8=text.UTF8String;
	return VDTextU8ToW(utf8 ? utf8 : "",-1);
}
NSString *KeyName(uint32 virtualKey) {
	if((virtualKey>='A' && virtualKey<='Z') || (virtualKey>='0' && virtualKey<='9')) return [NSString stringWithFormat:@"%C",(unichar)virtualKey];
	if(virtualKey>=0x70 && virtualKey<=0x87) return [NSString stringWithFormat:@"F%u",(unsigned)(virtualKey-0x6F)];
	switch(virtualKey) {
		case 0x08:return @"Backspace"; case 0x09:return @"Tab"; case 0x0D:return @"Return"; case 0x1B:return @"Escape"; case 0x20:return @"Space";
		case 0x21:return @"Page Up"; case 0x22:return @"Page Down"; case 0x23:return @"End"; case 0x24:return @"Home";
		case 0x25:return @"Left"; case 0x26:return @"Up"; case 0x27:return @"Right"; case 0x28:return @"Down";
		case 0x2D:return @"Insert"; case 0x2E:return @"Delete"; case 0x10:return @"Shift"; case 0x11:return @"Control"; case 0x12:return @"Option";
		default:return [NSString stringWithFormat:@"VK 0x%02X",(unsigned)virtualKey];
	}
}
NSString *HostKeyName(uint32 mappingBase) {
	NSMutableArray<NSString *> *parts=[NSMutableArray array];
	const uint32 modifiers=mappingBase>>25;
	if(modifiers&1) [parts addObject:@"Shift"];
	if(modifiers&2) [parts addObject:@"Control"];
	if(modifiers&4) [parts addObject:@"Option"];
	if(modifiers&8) [parts addObject:@"Extended"];
	const uint32 key=(mappingBase>>9)&0xFFFF;
	if(mappingBase&kATUIKeyboardMappingModifier_Cooked) {
		if(key>=0x20 && key<=0x7E) [parts addObject:[NSString stringWithFormat:@"Character '%C'",(unichar)key]];
		else [parts addObject:[NSString stringWithFormat:@"Character U+%04X",(unsigned)key]];
	} else [parts addObject:[NSString stringWithFormat:@"Virtual %@",KeyName(key)]];
	return [parts componentsJoinedByString:@"+"];
}
bool GetCurrentLayout(const UCKeyboardLayout **layout,TISInputSourceRef *source) {
	*source=TISCopyCurrentKeyboardLayoutInputSource();
	if(!*source) return false;
	CFDataRef data=(CFDataRef)TISGetInputSourceProperty(*source,kTISPropertyUnicodeKeyLayoutData);
	if(!data || !CFDataGetLength(data)) { CFRelease(*source); *source=nullptr; return false; }
	*layout=(const UCKeyboardLayout *)CFDataGetBytePtr(data);
	if(!*layout) { CFRelease(*source); *source=nullptr; return false; }
	return true;
}
UInt32 CarbonModifierState(uint32 modifiers) {
	UInt32 state=0;
	if(modifiers&1) state|=(1u<<shiftKeyBit);
	if(modifiers&2) state|=(1u<<controlKeyBit);
	if(modifiers&4) state|=(1u<<optionKeyBit);
	return state>>8;
}
bool TranslateHostKey(const UCKeyboardLayout *layout,uint16 keyCode,uint32 modifiers,uint16& character) {
	UInt32 deadState=0; UniChar output[8]={}; UniCharCount length=0;
	const OSStatus status=UCKeyTranslate(layout,keyCode,kUCKeyActionDown,CarbonModifierState(modifiers),LMGetKbdType(),kUCKeyTranslateNoDeadKeysMask,&deadState,(UniCharCount)std::size(output),&length,output);
	if(status!=noErr || length!=1 || !output[0] || (output[0]>=0xD800 && output[0]<=0xDFFF)) return false;
	character=output[0]; return true;
}
bool CharacterToVirtualKey(uint16 character,uint32& mappingBase) {
	const UCKeyboardLayout *layout=nullptr; TISInputSourceRef source=nullptr;
	if(!GetCurrentLayout(&layout,&source)) return false;
	bool found=false;
	for(uint32 modifiers=0;modifiers<8 && !found;++modifiers) {
		for(uint16 keyCode=0;keyCode<128;++keyCode) {
			uint16 translated=0;
			if(!TranslateHostKey(layout,keyCode,modifiers,translated) || translated!=character) continue;
			const ATMacKeyboardKey key=ATTranslateMacKeyboardKey(keyCode);
			if(!key.mVirtualKey) continue;
			uint32 packed=0;
			if(modifiers&1) packed|=kATUIKeyboardMappingModifier_Shift;
			if(modifiers&2) packed|=kATUIKeyboardMappingModifier_Ctrl;
			if(modifiers&4) packed|=kATUIKeyboardMappingModifier_Alt;
			if(key.mbExtended) packed|=kATUIKeyboardMappingModifier_Extended;
			mappingBase=ATUIPackKeyboardMapping(0,key.mVirtualKey,packed); found=true; break;
		}
	}
	CFRelease(source); return found;
}
bool VirtualKeyToCharacter(uint32 mappingBase,uint16& character) {
	const uint32 virtualKey=(mappingBase>>9)&0xFFFF;
	const uint32 mappingModifiers=mappingBase>>25;
	const UCKeyboardLayout *layout=nullptr; TISInputSourceRef source=nullptr;
	if(!GetCurrentLayout(&layout,&source)) return false;
	bool found=false;
	for(uint16 keyCode=0;keyCode<128;++keyCode) {
		const ATMacKeyboardKey key=ATTranslateMacKeyboardKey(keyCode);
		if(key.mVirtualKey!=virtualKey || key.mbExtended!=bool(mappingModifiers&8)) continue;
		if(TranslateHostKey(layout,keyCode,mappingModifiers&7,character)) { found=true; break; }
	}
	CFRelease(source); return found;
}
}

@protocol ATMacKeyboardCaptureTarget <NSObject>
-(void)captureCharacterText:(NSString *)text;
-(void)captureVirtualKey:(NSEvent *)event;
@end

@interface ATMacKeyboardCharacterView : NSTextView {
	id<ATMacKeyboardCaptureTarget> mCaptureTarget;
}
@property(nonatomic,assign) id<ATMacKeyboardCaptureTarget> captureTarget;
@end
@implementation ATMacKeyboardCharacterView
@synthesize captureTarget=mCaptureTarget;
-(void)insertText:(id)string replacementRange:(NSRange)replacementRange {
	NSString *text=[string isKindOfClass:NSString.class] ? string : ([string isKindOfClass:NSAttributedString.class] ? [(NSAttributedString *)string string] : nil);
	if(!text) { [mCaptureTarget captureCharacterText:@""]; return; }
	if(NSApp.currentEvent.modifierFlags&NSEventModifierFlagCommand) [mCaptureTarget captureCharacterText:@"Command is reserved for application shortcuts and cannot be stored."];
	else { [self unmarkText]; [mCaptureTarget captureCharacterText:text]; }
}
-(void)doCommandBySelector:(SEL)selector {
	unichar character=0;
	if(selector==@selector(insertTab:)) character='\t';
	else if(selector==@selector(insertNewline:) || selector==@selector(insertLineBreak:)) character='\r';
	else if(selector==@selector(deleteBackward:)) character='\b';
	else if(selector==@selector(cancelOperation:)) character=0x1B;
	if(character) { NSString *text=[NSString stringWithCharacters:&character length:1]; [mCaptureTarget captureCharacterText:text]; return; }
	[super doCommandBySelector:selector];
}
@end

@interface ATMacKeyboardCaptureView : NSView {
	id<ATMacKeyboardCaptureTarget> mCaptureTarget;
	NSString *mStringValue,*mPlaceholderString;
}
@property(nonatomic,assign) id<ATMacKeyboardCaptureTarget> captureTarget;
@property(nonatomic,copy) NSString *stringValue;
@property(nonatomic,copy) NSString *placeholderString;
@end
@implementation ATMacKeyboardCaptureView
@synthesize captureTarget=mCaptureTarget;
@synthesize stringValue=mStringValue,placeholderString=mPlaceholderString;
-(BOOL)acceptsFirstResponder { return YES; }
-(void)dealloc { [mStringValue release]; [mPlaceholderString release]; [super dealloc]; }
-(void)drawRect:(NSRect)dirtyRect {
	[super drawRect:dirtyRect];
	NSBezierPath *path=[NSBezierPath bezierPathWithRoundedRect:NSInsetRect(self.bounds,0.5,0.5) xRadius:3 yRadius:3];
	[NSColor.separatorColor setStroke]; [path stroke];
	NSString *text=mStringValue.length ? mStringValue : (mPlaceholderString ?: @"");
	NSDictionary *attributes=@{NSFontAttributeName:[NSFont systemFontOfSize:NSFont.systemFontSize],NSForegroundColorAttributeName:mStringValue.length ? NSColor.textColor : NSColor.placeholderTextColor};
	[text drawAtPoint:NSMakePoint(7,(self.bounds.size.height-[NSFont systemFontOfSize:NSFont.systemFontSize].pointSize)/2) withAttributes:attributes];
}
-(void)setStringValue:(NSString *)stringValue { if(mStringValue!=stringValue) { [mStringValue release]; mStringValue=[stringValue copy]; [self setNeedsDisplay:YES]; } }
-(void)setPlaceholderString:(NSString *)placeholderString { if(mPlaceholderString!=placeholderString) { [mPlaceholderString release]; mPlaceholderString=[placeholderString copy]; [self setNeedsDisplay:YES]; } }
-(BOOL)becomeFirstResponder { [self setNeedsDisplay:YES]; return YES; }
-(BOOL)resignFirstResponder { [self setNeedsDisplay:YES]; return YES; }
-(void)mouseDown:(NSEvent *)event { [self.window makeFirstResponder:self]; }
-(void)keyDown:(NSEvent *)event { [mCaptureTarget captureVirtualKey:event]; }
-(void)flagsChanged:(NSEvent *)event { [mCaptureTarget captureVirtualKey:event]; }
-(BOOL)performKeyEquivalent:(NSEvent *)event {
	if(self.window.firstResponder!=self || (event.modifierFlags&NSEventModifierFlagCommand)) return NO;
	[mCaptureTarget captureVirtualKey:event]; return YES;
}
-(void)cancelOperation:(id)sender { if(NSApp.currentEvent) [mCaptureTarget captureVirtualKey:NSApp.currentEvent]; }
-(void)insertTab:(id)sender { if(NSApp.currentEvent) [mCaptureTarget captureVirtualKey:NSApp.currentEvent]; }
-(void)insertNewline:(id)sender { if(NSApp.currentEvent) [mCaptureTarget captureVirtualKey:NSApp.currentEvent]; }
@end

@interface ATMacKeyboardCustomizeController : NSObject <ATMacKeyboardCaptureTarget,NSWindowDelegate,NSTableViewDataSource,NSTableViewDelegate,NSTextFieldDelegate> {
@public
	vdrefptr<ATMacApplication> mpApplication;
	NSWindow *mpWindow;
	NSWindow *mpActiveSheet;
	NSTableView *mpEmulatedKeys,*mpMappings;
	NSSearchField *mpSearch;
	NSTextView *mpCharacterCapture;
	NSScrollView *mpCharacterCaptureScroll;
	NSTextField *mpStatus;
	ATMacKeyboardCaptureView *mpVirtualCapture;
	NSButton *mpCharacterMode,*mpVirtualKeyMode,*mpAdd,*mpRemove,*mpClear,*mpExport,*mpOK;
	vdfastvector<uint32> mMappings,mFilteredCodes,mPendingMappings;
	size_t mPendingSelectedIndex;
	uint32 mSelectedScanCode;
	uint32 mCaptureInputBase;
	uint32 mCharacterCaptureInvocationCount,mVirtualCaptureInvocationCount;
	BOOL mbCharacterInput,mbHasCapture,mbAccepted,mbFinishing,mbCancelSheetRequested,mSelectionRecursionLock;
}
-(void)searchChanged:(id)sender;
-(void)selectCharacterMode:(id)sender;
-(void)selectVirtualKeyMode:(id)sender;
-(void)captureCharacterText:(NSString *)text;
-(void)characterEdited:(NSNotification *)notification;
-(void)captureVirtualKey:(NSEvent *)event;
-(void)finishPendingBinding;
-(void)addMapping:(id)sender;
-(NSString *)bindingConflictForMapping:(uint32)mapping;
-(void)removeMapping:(id)sender;
-(void)clearMappings:(id)sender;
-(void)importMappings:(id)sender;
-(void)exportMappings:(id)sender;
-(BOOL)importURL:(NSURL *)url;
-(BOOL)exportURL:(NSURL *)url;
-(void)accept:(id)sender;
-(void)cancel:(id)sender;
-(void)parentWindowWillClose:(NSNotification *)notification;
-(void)checkLifetime:(NSTimer *)timer;
-(void)closeActiveSheet;
-(BOOL)completeSheet:(NSWindow *)sheet;
-(void)updateControls;
-(void)reloadTables;
-(void)showAlert:(NSString *)title message:(NSString *)message;
@end

@implementation ATMacKeyboardCustomizeController
-(BOOL)applicationIsLive { return !mbFinishing && mpWindow && mpApplication && mpApplication->GetWindow().IsValid(); }
-(BOOL)windowShouldClose:(id)sender { [self cancel:nil]; return YES; }
-(void)windowWillClose:(NSNotification *)notification { if(notification.object==mpWindow && !mbFinishing) [self cancel:nil]; }
-(void)parentWindowWillClose:(NSNotification *)notification { [self cancel:nil]; }
-(void)checkLifetime:(NSTimer *)timer { if(!mpApplication || !ATCanShowMacKeyboardCustomizeDialog(*mpApplication)) { [self cancel:nil]; [timer invalidate]; } }
-(void)closeActiveSheet {
	if(!mpActiveSheet) return;
	NSWindow *sheet=[mpActiveSheet retain];
	mbCancelSheetRequested=YES;
	[NSApp endSheet:sheet returnCode:NSModalResponseCancel];
	[sheet orderOut:nil];
	if(mpActiveSheet==sheet) { [mpActiveSheet release]; mpActiveSheet=nil; }
	mbCancelSheetRequested=NO;
	[sheet release];
}
-(BOOL)completeSheet:(NSWindow *)sheet {
	if(!sheet || mpActiveSheet!=sheet) return NO;
	const BOOL permitted=!mbCancelSheetRequested && [self applicationIsLive];
	[mpActiveSheet release]; mpActiveSheet=nil; mbCancelSheetRequested=NO;
	return permitted;
}
-(void)finishWithCode:(NSInteger)code accepted:(BOOL)accepted {
	if(mbFinishing) return;
	mbFinishing=YES; mbAccepted=accepted;
	[self closeActiveSheet];
	if(NSApp.modalWindow==mpWindow) [NSApp stopModalWithCode:code];
	[mpWindow orderOut:nil];
}
-(NSInteger)numberOfRowsInTableView:(NSTableView *)tableView {
	return tableView==mpEmulatedKeys ? (NSInteger)mFilteredCodes.size() : (NSInteger)mMappings.size();
}
-(id)tableView:(NSTableView *)tableView objectValueForTableColumn:(NSTableColumn *)column row:(NSInteger)row {
	if(tableView==mpEmulatedKeys) {
		if(row<0 || (size_t)row>=mFilteredCodes.size()) return @"";
		const auto codes=ATGetKeyboardEditorScanCodes(); const uint32 scan=codes[mFilteredCodes[(size_t)row]];
		const wchar_t *name=ATUIGetNameForKeyCode(scan);
		NSString *label=WideString(name ? name : L"?");
		if(!ATIsKeyboardEditorScanCodeMapped(std::span<const uint32>(mMappings.data(),mMappings.size()),scan)) label=[label stringByAppendingString:@" [not mapped]"];
		return label;
	}
	if(row<0 || (size_t)row>=mMappings.size()) return @"";
	const uint32 mapping=mMappings[(size_t)row];
	if([column.identifier isEqualToString:@"emulation"]) {
		const size_t index=ATGetKeyboardEditorScanCodeIndex(mapping&0x1FF);
		const auto codes=ATGetKeyboardEditorScanCodes();
		const wchar_t *name=index<codes.size() ? ATUIGetNameForKeyCode(codes[index]) : nullptr;
		return WideString(name ? name : L"?");
	}
	return HostKeyName(mapping&0xFFFFFE00U);
}
-(void)tableViewSelectionDidChange:(NSNotification *)notification {
	if(mSelectionRecursionLock) return;
	if(notification.object==mpEmulatedKeys) {
		const NSInteger row=mpEmulatedKeys.selectedRow;
		if(row>=0 && (size_t)row<mFilteredCodes.size()) {
			const auto codes=ATGetKeyboardEditorScanCodes(); mSelectedScanCode=codes[mFilteredCodes[(size_t)row]];
			mSelectionRecursionLock=YES;
			for(size_t i=0;i<mMappings.size();++i) if((mMappings[i]&0x1FF)==mSelectedScanCode) { [mpMappings selectRowIndexes:[NSIndexSet indexSetWithIndex:i] byExtendingSelection:NO]; [mpMappings scrollRowToVisible:(NSInteger)i]; break; }
			mSelectionRecursionLock=NO;
		} else mSelectedScanCode=kInvalidScanCode;
		[self updateControls];
	} else if(notification.object==mpMappings) {
		const NSInteger row=mpMappings.selectedRow;
		if(row>=0 && (size_t)row<mMappings.size()) {
			const uint32 mapping=mMappings[(size_t)row]; mSelectedScanCode=mapping&0x1FF;
			const size_t index=ATGetKeyboardEditorScanCodeIndex(mSelectedScanCode);
			auto it=std::find(mFilteredCodes.begin(),mFilteredCodes.end(),(uint32)index);
			if(it!=mFilteredCodes.end()) {
				mSelectionRecursionLock=YES;
				[mpEmulatedKeys selectRowIndexes:[NSIndexSet indexSetWithIndex:(NSUInteger)(it-mFilteredCodes.begin())] byExtendingSelection:NO];
				mSelectionRecursionLock=NO;
			}
			mbCharacterInput=(mapping&kATUIKeyboardMappingModifier_Cooked)!=0;
			mCaptureInputBase=mapping&0xFFFFFE00U; mbHasCapture=YES;
			if(mbCharacterInput) [self selectCharacterMode:nil]; else [self selectVirtualKeyMode:nil];
		}
		[self updateControls];
	}
}
-(void)searchChanged:(id)sender { const VDStringW search=WideText(mpSearch.stringValue); ATFilterKeyboardEditorScanCodes(search.c_str(),mFilteredCodes); [mpEmulatedKeys reloadData]; }
-(void)selectCharacterMode:(id)sender {
	if(sender) {
		if(!mbCharacterInput && mbHasCapture) {
			uint16 character=0;
			if(!VirtualKeyToCharacter(mCaptureInputBase,character)) { mbHasCapture=NO; mpStatus.stringValue=@"This host key has no single character in the current keyboard layout."; [self updateControls]; return; }
			mCaptureInputBase=ATUIPackKeyboardMapping(0,character,kATUIKeyboardMappingModifier_Cooked); mbHasCapture=YES;
		}
		mbCharacterInput=YES;
	}
	mpCharacterMode.state=NSControlStateValueOn; mpVirtualKeyMode.state=NSControlStateValueOff;
	mpCharacterCapture.hidden=NO; mpCharacterCaptureScroll.hidden=NO; mpVirtualCapture.hidden=YES;
	if(mbHasCapture && (mCaptureInputBase&kATUIKeyboardMappingModifier_Cooked)) mpCharacterCapture.string=[NSString stringWithFormat:@"%C",(unichar)((mCaptureInputBase>>9)&0xFFFF)];
	else if(!mbHasCapture) mpCharacterCapture.string=@"";
	mpStatus.stringValue=@"Type one character using the current keyboard input source.";
	[self updateControls];
}
-(void)selectVirtualKeyMode:(id)sender {
	if(sender) {
		if(mbCharacterInput && mbHasCapture) {
			uint32 virtualKey=0;
			if(!CharacterToVirtualKey((uint16)((mCaptureInputBase>>9)&0xFFFF),virtualKey)) { mbHasCapture=NO; mpStatus.stringValue=@"This character has no matching key in the current keyboard layout."; [self updateControls]; return; }
			mCaptureInputBase=virtualKey; mbHasCapture=YES;
		}
		mbCharacterInput=NO;
	}
	mpCharacterMode.state=NSControlStateValueOff; mpVirtualKeyMode.state=NSControlStateValueOn;
	mpCharacterCapture.hidden=YES; mpCharacterCaptureScroll.hidden=YES; mpVirtualCapture.hidden=NO;
	mpVirtualCapture.stringValue=mbHasCapture ? HostKeyName(mCaptureInputBase) : @"Click here, then press a host key combination";
	mpStatus.stringValue=@"Command is reserved for application shortcuts and cannot be stored.";
	[self updateControls];
}
-(void)captureCharacterText:(NSString *)text {
	++mCharacterCaptureInvocationCount;
	if([text isEqualToString:@"Command is reserved for application shortcuts and cannot be stored."]) { mbHasCapture=NO; mpStatus.stringValue=text; [self updateControls]; return; }
	if(text.length!=1) { mbHasCapture=NO; mpStatus.stringValue=@"Enter exactly one BMP character."; [self updateControls]; return; }
	const unichar character=[text characterAtIndex:0];
	if(!character || (character>=0xD800 && character<=0xDFFF)) { mbHasCapture=NO; mpStatus.stringValue=@"Enter one nonzero BMP character."; [self updateControls]; return; }
	mCaptureInputBase=ATUIPackKeyboardMapping(0,character,kATUIKeyboardMappingModifier_Cooked); mbHasCapture=YES; mpStatus.stringValue=@"";
	mpCharacterCapture.string=[text copy]; [self updateControls];
}
-(void)characterEdited:(NSNotification *)notification { if(notification.object==mpCharacterCapture) [self captureCharacterText:mpCharacterCapture.string]; }
-(void)captureVirtualKey:(NSEvent *)event {
	++mVirtualCaptureInvocationCount;
	if(!event || (event.modifierFlags&NSEventModifierFlagCommand)) { mbHasCapture=NO; mpStatus.stringValue=@"Command is reserved for application shortcuts and cannot be stored."; [self updateControls]; return; }
	const ATMacKeyboardKey key=ATTranslateMacKeyboardKey(event.keyCode);
	if(!key.mVirtualKey) { mbHasCapture=NO; mpStatus.stringValue=@"This host key cannot be mapped."; [self updateControls]; return; }
	uint32 modifiers=0;
	if(event.modifierFlags&NSEventModifierFlagShift) modifiers|=kATUIKeyboardMappingModifier_Shift;
	if(event.modifierFlags&NSEventModifierFlagControl) modifiers|=kATUIKeyboardMappingModifier_Ctrl;
	if(event.modifierFlags&NSEventModifierFlagOption) modifiers|=kATUIKeyboardMappingModifier_Alt;
	if(key.mbExtended) modifiers|=kATUIKeyboardMappingModifier_Extended;
	mCaptureInputBase=ATUIPackKeyboardMapping(0,key.mVirtualKey,modifiers); mbHasCapture=YES; mpVirtualCapture.stringValue=HostKeyName(mCaptureInputBase); mpStatus.stringValue=@""; [self updateControls];
}
-(NSString *)bindingConflictForMapping:(uint32)mapping {
	const uint32 key=(mapping>>9)&0xFFFF,modifiers=mapping>>25;
	if(key==0x74) return modifiers&1 ? @"F5 with Shift is already used for cold reset. Bind it anyway?\n\n(Keyboard shortcuts can be edited in Tools, Keyboard Shortcuts.)" : @"F5 is already used for warm reset. Bind it anyway?\n\n(Keyboard shortcuts can be edited in Tools, Keyboard Shortcuts.)";
	if(key==0x1B && (mpApplication->IsDisplayPanZoomToolActive() || mpApplication->IsLightPenCalibrationActive() || mpApplication->IsMouseCaptured())) return @"Escape is currently used to exit an active tool or release mouse capture. Bind it anyway?\n\n(Keyboard shortcuts can be edited in Tools, Keyboard Shortcuts.)";
	return nil;
}
-(void)addMapping:(id)sender {
	if(mSelectedScanCode==kInvalidScanCode || !mbHasCapture) { mpStatus.stringValue=@"Select an emulated key and capture a host key first."; return; }
	vdfastvector<uint32> candidate=mMappings;
	const size_t index=ATBindKeyboardEditorMapping(candidate,mCaptureInputBase,mSelectedScanCode);
	if(index==size_t(-1)) { mpStatus.stringValue=@"That host key binding is invalid."; return; }
	if(candidate.size()>kMaximumKeyboardMappings) { mpStatus.stringValue=@"The custom layout is full."; return; }
	NSString *conflict=(mCaptureInputBase&kATUIKeyboardMappingModifier_Cooked) ? nil : [self bindingConflictForMapping:mCaptureInputBase];
	if(conflict) {
		NSAlert *alert=[[[NSAlert alloc] init] autorelease]; alert.messageText=@"Keyboard shortcut conflict"; alert.informativeText=conflict; [alert addButtonWithTitle:@"Cancel"]; [alert addButtonWithTitle:@"Bind Anyway"];
		mPendingMappings=candidate; mPendingSelectedIndex=index;
		NSWindow *sheet=[alert.window retain]; mpActiveSheet=[sheet retain]; mbCancelSheetRequested=NO;
		[alert beginSheetModalForWindow:mpWindow completionHandler:^(NSModalResponse response) {
			const BOOL live=[self completeSheet:sheet];
			if(live && response==NSAlertSecondButtonReturn) [self finishPendingBinding];
		}];
		[sheet release];
		return;
	}
	mPendingMappings=candidate; mPendingSelectedIndex=index; [self finishPendingBinding];
}
-(void)finishPendingBinding {
	if(mPendingSelectedIndex>=mPendingMappings.size()) return;
	const uint32 selected=mPendingMappings[mPendingSelectedIndex];
	mMappings=mPendingMappings; ATSortKeyboardEditorMappings(mMappings); [self reloadTables];
	const auto it=std::find(mMappings.begin(),mMappings.end(),selected);
	if(it!=mMappings.end()) [mpMappings selectRowIndexes:[NSIndexSet indexSetWithIndex:(NSUInteger)(it-mMappings.begin())] byExtendingSelection:NO];
}
-(void)removeMapping:(id)sender {
	const NSInteger row=mpMappings.selectedRow;
	if(row<0 || (size_t)row>=mMappings.size()) return;
	ATRemoveKeyboardEditorMapping(mMappings,(size_t)row); [self reloadTables]; [self updateControls];
}
-(void)clearMappings:(id)sender {
	if(mMappings.empty()) return;
	NSAlert *alert=[[[NSAlert alloc] init] autorelease]; alert.messageText=@"Clear all keyboard mappings?"; alert.informativeText=@"Are you sure you want to clear all key mappings?"; [alert addButtonWithTitle:@"Cancel"]; [alert addButtonWithTitle:@"Clear"];
	NSWindow *sheet=[alert.window retain]; mpActiveSheet=[sheet retain]; mbCancelSheetRequested=NO;
	[alert beginSheetModalForWindow:mpWindow completionHandler:^(NSModalResponse response) {
		const BOOL live=[self completeSheet:sheet];
		if(live && response==NSAlertSecondButtonReturn) { mMappings.clear(); mSelectedScanCode=kInvalidScanCode; [self reloadTables]; }
	}];
	[sheet release];
}
-(void)importMappings:(id)sender {
	if(![self applicationIsLive] || !mpApplication->AreFilePanelsAllowed()) { mpStatus.stringValue=@"File panels are disabled by the embedding application."; return; }
	NSOpenPanel *panel=[NSOpenPanel openPanel]; panel.title=@"Load custom keyboard map"; panel.message=@"Choose an Altirra keyboard map (.atkmap)."; panel.canChooseFiles=YES; panel.canChooseDirectories=NO; panel.allowsMultipleSelection=NO; panel.allowedFileTypes=@[@"atkmap"];
	mpActiveSheet=[panel retain]; NSWindow *sheet=mpActiveSheet; mbCancelSheetRequested=NO;
	[panel beginSheetModalForWindow:mpWindow completionHandler:^(NSModalResponse response) {
		NSURL *url=response==NSModalResponseOK ? panel.URL : nil;
		const BOOL live=[self completeSheet:sheet];
		if(live && response==NSModalResponseOK && url) [self importURL:url];
	}];
}
-(void)exportMappings:(id)sender {
	if(![self applicationIsLive] || !mpApplication->AreFilePanelsAllowed()) { mpStatus.stringValue=@"File panels are disabled by the embedding application."; return; }
	NSSavePanel *panel=[NSSavePanel savePanel]; panel.title=@"Save custom keyboard map"; panel.nameFieldStringValue=@"keyboard.atkmap"; panel.allowedFileTypes=@[@"atkmap"];
	mpActiveSheet=[panel retain]; NSWindow *sheet=mpActiveSheet; mbCancelSheetRequested=NO;
	[panel beginSheetModalForWindow:mpWindow completionHandler:^(NSModalResponse response) {
		NSURL *url=response==NSModalResponseOK ? panel.URL : nil;
		const BOOL live=[self completeSheet:sheet];
		if(live && response==NSModalResponseOK && url) [self exportURL:url];
	}];
}
-(BOOL)importURL:(NSURL *)url {
	if(!url || ![self applicationIsLive]) return NO;
	NSError *error=nil; NSData *data=[NSData dataWithContentsOfURL:url options:NSDataReadingMappedIfSafe error:&error];
	vdfastvector<uint32> candidate;
	if(!data || data.length>0x1000000 || !ATReadKeyboardMap((const char *)data.bytes,data.length,candidate) || candidate.size()>kMaximumKeyboardMappings) {
		[self showAlert:@"Invalid keyboard map" message:[NSString stringWithFormat:@"%@ is not a valid keyboard map file.",url.lastPathComponent ?: @"The selected file"]]; return NO;
	}
	mMappings=candidate; ATSortKeyboardEditorMappings(mMappings); [self reloadTables]; mpStatus.stringValue=@""; return YES;
}
-(BOOL)exportURL:(NSURL *)url {
	if(!url || ![self applicationIsLive] || mMappings.size()>kMaximumKeyboardMappings) return NO;
	VDStringW output; ATWriteKeyboardMap(std::span<const uint32>(mMappings.data(),mMappings.size()),output);
	const VDStringA utf8=VDTextWToU8(output.c_str(),-1);
	NSData *data=[NSData dataWithBytes:utf8.data() length:utf8.size()]; NSError *error=nil;
	if(![data writeToURL:url options:NSDataWritingAtomic error:&error]) { [self showAlert:@"Cannot export keyboard map" message:error.localizedDescription ?: @"The keyboard map could not be written."]; return NO; }
	return YES;
}
-(void)showAlert:(NSString *)title message:(NSString *)message {
	if(![self applicationIsLive] || mbFinishing) return;
	NSAlert *alert=[[[NSAlert alloc] init] autorelease]; alert.messageText=title; alert.informativeText=message; [alert addButtonWithTitle:@"OK"];
	NSWindow *sheet=[alert.window retain]; mpActiveSheet=[sheet retain]; mbCancelSheetRequested=NO;
	[alert beginSheetModalForWindow:mpWindow completionHandler:^(NSModalResponse response) { [self completeSheet:sheet]; }];
	[sheet release];
}
-(void)accept:(id)sender {
	if(!ATCanShowMacKeyboardCustomizeDialog(*mpApplication)) { [self cancel:nil]; return; }
	[mpWindow makeFirstResponder:nil];
	if(mMappings.size()>kMaximumKeyboardMappings) { [self showAlert:@"Keyboard layout is full" message:@"Remove one or more mappings before saving this layout."]; return; }
	if(!mpApplication->SetCustomKeyboardMap(mMappings.data(),mMappings.size())) { [self showAlert:@"Cannot apply keyboard layout" message:@"The custom keyboard layout could not be applied."]; return; }
	[self finishWithCode:NSModalResponseOK accepted:YES];
}
-(void)cancel:(id)sender { [self finishWithCode:NSModalResponseCancel accepted:NO]; }
-(void)reloadTables {
	[mpEmulatedKeys reloadData]; [mpMappings reloadData];
	if(mSelectedScanCode!=kInvalidScanCode) {
		const size_t index=ATGetKeyboardEditorScanCodeIndex(mSelectedScanCode); auto it=std::find(mFilteredCodes.begin(),mFilteredCodes.end(),(uint32)index);
		if(it!=mFilteredCodes.end()) [mpEmulatedKeys selectRowIndexes:[NSIndexSet indexSetWithIndex:(NSUInteger)(it-mFilteredCodes.begin())] byExtendingSelection:NO];
	}
	[self updateControls];
}
-(void)updateControls {
	const NSInteger row=mpMappings.selectedRow;
	mpRemove.enabled=row>=0 && (size_t)row<mMappings.size();
	mpAdd.enabled=mSelectedScanCode!=kInvalidScanCode && mbHasCapture;
	mpClear.enabled=!mMappings.empty(); mpExport.enabled=!mMappings.empty(); mpOK.enabled=mMappings.size()<=kMaximumKeyboardMappings;
}
-(NSUInteger)characterCaptureInvocationCount { return mCharacterCaptureInvocationCount; }
-(NSUInteger)virtualCaptureInvocationCount { return mVirtualCaptureInvocationCount; }
-(uint32)capturedInputBase { return mCaptureInputBase; }
-(uint32)selectedEmulatedScanCode { return mSelectedScanCode; }
-(BOOL)hasCapturedInput { return mbHasCapture; }
@end

bool ATCanShowMacKeyboardCustomizeDialog(ATMacApplication& application) {
	if(!application.GetWindow().IsValid() || !application.AreFilePanelsAllowed()) return false;
	NSWindow *parent=(NSWindow *)application.GetWindow().GetWindowHandle();
	return parent && parent.visible && application.GetKeyboardOptions().mLayoutMode==ATUIKeyboardOptions::kLM_Custom;
}

bool ATUIShowMacKeyboardCustomizeDialog(ATMacApplication& application) {
	vdrefptr<ATMacApplication> pin(&application);
	if(!ATCanShowMacKeyboardCustomizeDialog(application)) return false;
	@autoreleasepool {
		NSWindow *parent=(NSWindow *)pin->GetWindow().GetWindowHandle();
		ATMacKeyboardCustomizeController *controller=[[ATMacKeyboardCustomizeController alloc] init];
		controller->mpApplication=pin; controller->mSelectedScanCode=kInvalidScanCode;
		pin->GetCustomKeyboardMap(controller->mMappings); ATSortKeyboardEditorMappings(controller->mMappings);
		NSWindow *window=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,980,650) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable backing:NSBackingStoreBuffered defer:NO];
		controller->mpWindow=window; window.delegate=controller; window.releasedWhenClosed=NO; window.title=@"Customize Keyboard Mappings"; window.identifier=@"altirra.keyboard.customize.window"; window.minSize=NSMakeSize(800,520);
		NSView *content=window.contentView;
		NSStackView *root=[NSStackView stackViewWithViews:@[]]; root.orientation=NSUserInterfaceLayoutOrientationVertical; root.alignment=NSLayoutAttributeWidth; root.spacing=10; root.translatesAutoresizingMaskIntoConstraints=NO; [content addSubview:root];
		[NSLayoutConstraint activateConstraints:@[[root.leadingAnchor constraintEqualToAnchor:content.leadingAnchor constant:14],[root.trailingAnchor constraintEqualToAnchor:content.trailingAnchor constant:-14],[root.topAnchor constraintEqualToAnchor:content.topAnchor constant:12],[root.bottomAnchor constraintEqualToAnchor:content.bottomAnchor constant:-12]]];
		NSStackView *columns=[NSStackView stackViewWithViews:@[]]; columns.orientation=NSUserInterfaceLayoutOrientationHorizontal; columns.alignment=NSLayoutAttributeHeight; columns.spacing=12; [root addArrangedSubview:columns];
		NSBox *leftBox=[[[NSBox alloc] initWithFrame:NSZeroRect] autorelease]; leftBox.title=@"Emulated Key"; leftBox.boxType=NSBoxPrimary; NSView *left=leftBox.contentView; [columns addArrangedSubview:leftBox]; NSLayoutConstraint *leftWidth=[leftBox.widthAnchor constraintEqualToConstant:275]; leftWidth.active=YES;
		NSStackView *leftStack=[NSStackView stackViewWithViews:@[]]; leftStack.orientation=NSUserInterfaceLayoutOrientationVertical; leftStack.alignment=NSLayoutAttributeWidth; leftStack.spacing=6; leftStack.translatesAutoresizingMaskIntoConstraints=NO; [left addSubview:leftStack];
		[NSLayoutConstraint activateConstraints:@[[leftStack.leadingAnchor constraintEqualToAnchor:left.leadingAnchor constant:8],[leftStack.trailingAnchor constraintEqualToAnchor:left.trailingAnchor constant:-8],[leftStack.topAnchor constraintEqualToAnchor:left.topAnchor constant:8],[leftStack.bottomAnchor constraintEqualToAnchor:left.bottomAnchor constant:-8]]];
		NSSearchField *search=[[[NSSearchField alloc] initWithFrame:NSZeroRect] autorelease]; search.identifier=@"altirra.keyboard.customize.search"; search.placeholderString=@"Search"; search.target=controller; search.action=@selector(searchChanged:); controller->mpSearch=search; [leftStack addArrangedSubview:search];
		NSScrollView *keyScroll=[[[NSScrollView alloc] initWithFrame:NSZeroRect] autorelease]; keyScroll.hasVerticalScroller=YES; keyScroll.borderType=NSBezelBorder; [keyScroll.heightAnchor constraintGreaterThanOrEqualToConstant:120].active=YES; NSTableView *keys=[[[NSTableView alloc] initWithFrame:NSZeroRect] autorelease]; keys.identifier=@"altirra.keyboard.customize.emulatedKeys"; NSTableColumn *keyColumn=[[[NSTableColumn alloc] initWithIdentifier:@"key"] autorelease]; keyColumn.title=@"Emulated Key"; [keys addTableColumn:keyColumn]; keys.headerView=nil; keys.allowsMultipleSelection=NO; keys.dataSource=controller; keys.delegate=controller; keyScroll.documentView=keys; controller->mpEmulatedKeys=keys; [leftStack addArrangedSubview:keyScroll];
		NSBox *rightBox=[[[NSBox alloc] initWithFrame:NSZeroRect] autorelease]; rightBox.title=@"Host Key Bindings"; rightBox.boxType=NSBoxPrimary; [columns addArrangedSubview:rightBox]; NSView *right=rightBox.contentView;
		NSStackView *rightStack=[NSStackView stackViewWithViews:@[]]; rightStack.orientation=NSUserInterfaceLayoutOrientationVertical; rightStack.alignment=NSLayoutAttributeWidth; rightStack.spacing=8; rightStack.translatesAutoresizingMaskIntoConstraints=NO; [right addSubview:rightStack];
		[NSLayoutConstraint activateConstraints:@[[rightStack.leadingAnchor constraintEqualToAnchor:right.leadingAnchor constant:8],[rightStack.trailingAnchor constraintEqualToAnchor:right.trailingAnchor constant:-8],[rightStack.topAnchor constraintEqualToAnchor:right.topAnchor constant:8],[rightStack.bottomAnchor constraintEqualToAnchor:right.bottomAnchor constant:-8]]];
		NSScrollView *mapScroll=[[[NSScrollView alloc] initWithFrame:NSZeroRect] autorelease]; mapScroll.hasVerticalScroller=YES; mapScroll.borderType=NSBezelBorder; [mapScroll.heightAnchor constraintGreaterThanOrEqualToConstant:120].active=YES; NSTableView *maps=[[[NSTableView alloc] initWithFrame:NSZeroRect] autorelease]; maps.identifier=@"altirra.keyboard.customize.mappings"; maps.allowsMultipleSelection=NO; maps.dataSource=controller; maps.delegate=controller;
		NSTableColumn *emulationColumn=[[[NSTableColumn alloc] initWithIdentifier:@"emulation"] autorelease]; emulationColumn.title=@"Emulation Key"; emulationColumn.width=220; [maps addTableColumn:emulationColumn]; NSTableColumn *hostColumn=[[[NSTableColumn alloc] initWithIdentifier:@"host"] autorelease]; hostColumn.title=@"Host Key"; hostColumn.width=260; [maps addTableColumn:hostColumn]; mapScroll.documentView=maps; controller->mpMappings=maps; [rightStack addArrangedSubview:mapScroll];
		NSStackView *captureRow=[NSStackView stackViewWithViews:@[]]; captureRow.orientation=NSUserInterfaceLayoutOrientationHorizontal; captureRow.alignment=NSLayoutAttributeCenterY; captureRow.spacing=8;
		[captureRow addArrangedSubview:[NSTextField labelWithString:@"Host key binding"]];
		ATMacKeyboardCharacterView *character=[[[ATMacKeyboardCharacterView alloc] initWithFrame:NSZeroRect] autorelease]; character.identifier=@"altirra.keyboard.customize.character"; character.captureTarget=controller; character.richText=NO; character.importsGraphics=NO; character.drawsBackground=YES; character.backgroundColor=NSColor.textBackgroundColor; character.textColor=NSColor.textColor; character.string=@""; character.verticallyResizable=NO; character.horizontallyResizable=NO; character.textContainerInset=NSZeroSize; character.textContainer.widthTracksTextView=YES; character.font=[NSFont systemFontOfSize:NSFont.systemFontSize];
		NSScrollView *characterScroll=[[[NSScrollView alloc] initWithFrame:NSZeroRect] autorelease]; characterScroll.borderType=NSBezelBorder; characterScroll.hasVerticalScroller=NO; characterScroll.documentView=character; [characterScroll.widthAnchor constraintEqualToConstant:250].active=YES; [characterScroll.heightAnchor constraintEqualToConstant:25].active=YES; controller->mpCharacterCapture=character; controller->mpCharacterCaptureScroll=characterScroll; [captureRow addArrangedSubview:characterScroll];
		ATMacKeyboardCaptureView *virtualCapture=[[[ATMacKeyboardCaptureView alloc] initWithFrame:NSZeroRect] autorelease]; virtualCapture.identifier=@"altirra.keyboard.customize.virtualKey"; virtualCapture.placeholderString=@"Click here, then press a host key combination"; virtualCapture.captureTarget=controller; virtualCapture.stringValue=@""; [virtualCapture.widthAnchor constraintEqualToConstant:250].active=YES; [virtualCapture.heightAnchor constraintEqualToConstant:25].active=YES; controller->mpVirtualCapture=virtualCapture; [captureRow addArrangedSubview:virtualCapture]; [rightStack addArrangedSubview:captureRow];
		NSStackView *modeRow=[NSStackView stackViewWithViews:@[]]; modeRow.orientation=NSUserInterfaceLayoutOrientationHorizontal; modeRow.alignment=NSLayoutAttributeCenterY; modeRow.spacing=10;
		NSButton *charMode=[NSButton radioButtonWithTitle:@"Character" target:controller action:@selector(selectCharacterMode:)]; charMode.identifier=@"altirra.keyboard.customize.characterMode"; NSButton *vkMode=[NSButton radioButtonWithTitle:@"Virtual Key" target:controller action:@selector(selectVirtualKeyMode:)]; vkMode.identifier=@"altirra.keyboard.customize.virtualKeyMode"; controller->mpCharacterMode=charMode; controller->mpVirtualKeyMode=vkMode; [modeRow addArrangedSubview:charMode]; [modeRow addArrangedSubview:vkMode];
		NSButton *add=[NSButton buttonWithTitle:@"Add" target:controller action:@selector(addMapping:)]; add.identifier=@"altirra.keyboard.customize.add"; NSButton *remove=[NSButton buttonWithTitle:@"Remove" target:controller action:@selector(removeMapping:)]; remove.identifier=@"altirra.keyboard.customize.remove"; controller->mpAdd=add; controller->mpRemove=remove; [modeRow addArrangedSubview:add]; [modeRow addArrangedSubview:remove]; [rightStack addArrangedSubview:modeRow];
		NSStackView *bottom=[NSStackView stackViewWithViews:@[]]; bottom.orientation=NSUserInterfaceLayoutOrientationHorizontal; bottom.alignment=NSLayoutAttributeCenterY; bottom.spacing=7;
		NSButton *clear=[NSButton buttonWithTitle:@"Clear" target:controller action:@selector(clearMappings:)]; clear.identifier=@"altirra.keyboard.customize.clear"; NSButton *importButton=[NSButton buttonWithTitle:@"Import…" target:controller action:@selector(importMappings:)]; importButton.identifier=@"altirra.keyboard.customize.import"; NSButton *exportButton=[NSButton buttonWithTitle:@"Export…" target:controller action:@selector(exportMappings:)]; exportButton.identifier=@"altirra.keyboard.customize.export"; NSButton *scan=[NSButton buttonWithTitle:@"Scan for blocked keys" target:nil action:nil]; scan.identifier=@"altirra.keyboard.customize.scanBlocked"; scan.enabled=NO;
		NSView *spacer=[[[NSView alloc] initWithFrame:NSZeroRect] autorelease]; [spacer setContentHuggingPriority:NSLayoutPriorityDefaultLow forOrientation:NSLayoutConstraintOrientationHorizontal];
		NSButton *ok=[NSButton buttonWithTitle:@"OK" target:controller action:@selector(accept:)]; ok.identifier=@"altirra.keyboard.customize.ok"; NSButton *cancel=[NSButton buttonWithTitle:@"Cancel" target:controller action:@selector(cancel:)]; cancel.identifier=@"altirra.keyboard.customize.cancel";
		controller->mpClear=clear; controller->mpExport=exportButton; controller->mpOK=ok;
		for(NSView *view in @[clear,importButton,exportButton,scan,spacer,ok,cancel]) [bottom addArrangedSubview:view]; [root addArrangedSubview:bottom];
		NSTextField *status=[NSTextField wrappingLabelWithString:@""]; status.identifier=@"altirra.keyboard.customize.status"; status.maximumNumberOfLines=2; status.textColor=NSColor.secondaryLabelColor; controller->mpStatus=status; [root insertArrangedSubview:status atIndex:1];
		controller->mbCharacterInput=NO; controller->mbHasCapture=NO; controller->mCaptureInputBase=0;
		const VDStringW empty; ATFilterKeyboardEditorScanCodes(empty.c_str(),controller->mFilteredCodes);
		[controller selectVirtualKeyMode:nil]; [controller reloadTables];
		id retainedController=[controller retain];
		id parentObserver=[[NSNotificationCenter defaultCenter] addObserverForName:NSWindowWillCloseNotification object:parent queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification *) { [retainedController parentWindowWillClose:nil]; }];
		NSTimer *timer=[NSTimer timerWithTimeInterval:0.05 target:controller selector:@selector(checkLifetime:) userInfo:nil repeats:YES];
		for(NSRunLoopMode mode in @[NSRunLoopCommonModes,NSModalPanelRunLoopMode,NSDefaultRunLoopMode]) [NSRunLoop.mainRunLoop addTimer:timer forMode:mode];
		[window center]; [window makeKeyAndOrderFront:nil]; [window makeFirstResponder:virtualCapture];
		const NSInteger response=[NSApp runModalForWindow:window];
		[timer invalidate]; [[NSNotificationCenter defaultCenter] removeObserver:parentObserver];
		if(window.visible) [window close]; window.delegate=nil; controller->mpWindow=nil; [window release];
		const bool accepted=response==NSModalResponseOK && controller->mbAccepted && pin && pin->GetWindow().IsValid();
		[controller release]; [retainedController release];
		return accepted;
	}
}
