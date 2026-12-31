// Real AppKit controls connected to the complete debugger and native application.
#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <debugger.h>
#include <debuggerhost.h>
#include <devicemanager.h>
#include <at/atcore/propertyset.h>
#include <at/atdebugger/target.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>
#include <vd2/system/strutil.h>
#include <cstring>
#include <cstdio>
#include <string>
extern const ATDeviceDefinition g_ATDeviceDefDiskDriveIndusGT;

namespace {
NSView *Find(NSView *view,NSString *identifier) {
	if([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(auto *found=Find(child,identifier)) return found;
	if([view isKindOfClass:NSTabView.class]) for(NSTabViewItem *tab in [(NSTabView *)view tabViewItems]) if(auto *found=Find(tab.view,identifier)) return found;
	return nil;
}
struct Fixture {
	IVDRegistryProvider *previous=VDGetRegistryProvider(); VDStringA previousKey {VDRegistryAppKey::getDefaultKey()}; VDRegistryProviderMemory registry;
	vdrefptr<ATMacApplication> app=ATCreateMacApplication();
	Fixture() { VDSetRegistryProvider(&registry); VDRegistryAppKey::setDefaultKey("NativeDebuggerTests"); }
	~Fixture() { if(app) app->Destroy(); VDRegistryAppKey::setDefaultKey(previousKey.c_str()); VDSetRegistryProvider(previous); }
	bool Boot() {
		ATMacApplicationOptions options; options.observeApplicationActivity=false; options.visible=false; options.runTimer=false; options.persistPreferences=false; options.muted=true; options.allowFilePanels=false; app->Create(options);
		for(unsigned i=0;i<900;++i) {
			auto& sim=app->GetSimulator(); const uint16 base=sim.DebugReadWord(0x58); std::string text;
			for(unsigned j=0;j<960;++j) { const uint8 c=sim.DebugReadByte(uint16(base+j))&127; text+=char(c<64 ? c+32 : c<96 ? c-64 : c); }
			if(text.find("Altirra 8K BASIC")!=std::string::npos && text.find("Ready")!=std::string::npos) return true;
			app->Advance(1.0/60); CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false);
		}
		return false;
	}
	NSWindow *Window() { return reinterpret_cast<NSWindow *>(app->GetDebuggerUI().GetWindowHandle()); }
	NSView *View(NSString *identifier) { return Find(Window().contentView,identifier); }
	NSTextField *Command() { return (NSTextField *)View(@"altirra.debugger.command"); }
	NSString *Console() { return [(NSTextView *)View(@"altirra.debugger.console") string]; }
	void Send(NSString *text) { NSTextField *field=Command(); field.stringValue=text; [field sendAction:field.action to:field.target]; }
	void Button(unsigned tag) { NSButton *button=(NSButton *)View([NSString stringWithFormat:@"altirra.debugger.action.%u",tag]); [button performClick:nil]; }
	void Program() { Send(@"e $2000 $A9 $5A $8D $00 $70 $4C $00 $20"); Send(@"e $7000 $00"); Send(@"r pc $2000"); }
	bool UntilStopped() { for(unsigned i=0;i<300;++i) { if(!app->GetSimulator().IsRunning()) return true; app->Advance(1.0/60); } return !app->GetSimulator().IsRunning(); }
};
struct SourceFiles {
	NSString *directory,*source,*listing;
	SourceFiles() {
		directory=[[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString] copy]; [NSFileManager.defaultManager createDirectoryAtPath:directory withIntermediateDirectories:YES attributes:nil error:nil];
		source=[[directory stringByAppendingPathComponent:@"źródło.asm"] copy]; listing=[[directory stringByAppendingPathComponent:@"navigation.lst"] copy];
	}
	~SourceFiles() { [NSFileManager.defaultManager removeItemAtPath:directory error:nil]; [source release]; [listing release]; [directory release]; }
	bool Write(bool relative) {
		if(![@"; source line one\nSTA $7000\nJMP $2000\n" writeToFile:source atomically:YES encoding:NSUTF8StringEncoding error:nil]) return false;
		NSString *mapping=[NSString stringWithFormat:@"mads 2.0\nSource: %@\n    2 2002 8D 00 70  STA $7000\n    3 2005 4C 00 20  JMP $2000\n",relative ? source.lastPathComponent : source];
		return [mapping writeToFile:listing atomically:YES encoding:NSUTF8StringEncoding error:nil];
	}
};
bool CheckSource(ATPortableTestContext& context,bool relative) {
	Fixture f; SourceFiles files; AT_PORTABLE_TEST_ASSERT(context,files.Write(relative) && f.Boot()); f.app->ShowDebugger(); f.Program();
	auto session=f.app->GetDebuggerUI().GetSession(); session->GetDebugger().LoadSymbols(VDTextU8ToW(files.listing.UTF8String,-1).c_str(),true,nullptr,true);
	f.Send(@"bp $2002"); session->GetDebugger().Run(kATDebugSrcMode_Source);
	AT_PORTABLE_TEST_ASSERT(context,f.UntilStopped());
	NSTextView *source=(NSTextView *)f.View(@"altirra.debugger.source"); NSTabView *tabs=(NSTabView *)f.View(@"altirra.debugger.tabs");
	AT_PORTABLE_TEST_ASSERT(context,[tabs.selectedTabViewItem.identifier isEqual:@"source"] && [source.string containsString:@"; source line one"] && [[source.string substringWithRange:source.selectedRange] isEqualToString:@"STA $7000"]);
	AT_PORTABLE_TEST_ASSERT(context,[[(NSTextField *)f.View(@"altirra.debugger.source.path") stringValue] isEqualToString:files.source]);
	f.Button(2); AT_PORTABLE_TEST_ASSERT(context,f.UntilStopped() && [tabs.selectedTabViewItem.identifier isEqual:@"source"] && [[source.string substringWithRange:source.selectedRange] isEqualToString:@"JMP $2000"]);
	return true;
}
}

@interface ATDebuggerAppCloseObserver : NSObject { @public ATMacApplication *app; vdrefptr<ATMacApplication> *holder; unsigned notifications; }
-(void)edited:(NSNotification *)notification;
@end
@implementation ATDebuggerAppCloseObserver
-(void)edited:(NSNotification *)notification { ++notifications; if(app) app->Destroy(); if(holder) *holder=nullptr; }
-(void)observeValueForKeyPath:(NSString *)path ofObject:(id)object change:(NSDictionary *)change context:(void *)context { ++notifications; if(app) app->Destroy(); }
@end

bool ATTestAltirraDebuggerMacBindingAndCommands(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot() && !f.app->GetDebuggerUI().IsVisible() && f.app->GetSimulator().GetDebugger()==&f.app->GetDebuggerUI().GetDebugger());
		f.app->ShowDebugger(); AT_PORTABLE_TEST_ASSERT(context,f.Window() && f.app->GetDebuggerUI().IsVisible() && !f.app->GetSimulator().IsRunning() && f.Command());
		for(const auto size:{NSMakeSize(1200,780),NSMakeSize(800,520),NSMakeSize(1024,640)}) {
			[f.Window() setContentSize:size]; [f.Window().contentView layoutSubtreeIfNeeded]; NSButton *pause=(NSButton *)f.View(@"altirra.debugger.action.0");
			const NSRect buttonRect=[pause convertRect:pause.bounds toView:f.Window().contentView];
			const bool valid=pause.frame.size.width>24 && pause.frame.size.height>10 && NSContainsRect(f.Window().contentView.bounds,buttonRect) && !pause.hiddenOrHasHiddenAncestor;
			if(!valid) std::fprintf(stderr,"Debugger toolbar layout: content=%s button=%s present=%d hidden=%d\n",NSStringFromRect(f.Window().contentView.bounds).UTF8String,NSStringFromRect(buttonRect).UTF8String,pause!=nil,pause.hiddenOrHasHiddenAncestor);
			AT_PORTABLE_TEST_ASSERT(context,valid);
			for(NSString *identifier in @[@"altirra.debugger.registers",@"altirra.debugger.command",@"altirra.debugger.target"]) {
				NSView *view=f.View(identifier); const NSRect rect=[view convertRect:view.bounds toView:f.Window().contentView];
				const bool contained=view && rect.size.width>0 && rect.size.height>0 && NSContainsRect(f.Window().contentView.bounds,rect);
				if(!contained) std::fprintf(stderr,"Debugger toolbar layout: view=%s content=%s rect=%s\n",identifier.UTF8String,NSStringFromRect(f.Window().contentView.bounds).UTF8String,NSStringFromRect(rect).UTF8String);
				AT_PORTABLE_TEST_ASSERT(context,contained);
			}
		}
		f.Send(@"e $7000 $A5"); f.Send(@"r a $42"); f.Send(@"r pc $2000");
		AT_PORTABLE_TEST_ASSERT(context,f.app->GetSimulator().DebugReadByte(0x7000)==0xa5 && f.app->GetSimulator().GetCPU().GetA()==0x42 && [[(NSTextField *)f.View(@"altirra.debugger.registers") stringValue] containsString:@"PC=2000  A=42"]);
		AT_PORTABLE_TEST_ASSERT(context,[f.Console() containsString:@"Altirra Debugger"] && [f.Console() containsString:@"e $7000 $A5"] && [(NSTextView *)f.View(@"altirra.debugger.disassembly") string].length>0);
		f.Send(@"e $7000 invalid_value"); AT_PORTABLE_TEST_ASSERT(context,f.app->GetSimulator().DebugReadByte(0x7000)==0xa5 && [f.Console() containsString:@"ERROR:"]);
	}
	return true;
}
bool ATTestAltirraDebuggerMacAssemblerAndHistory(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot()); f.app->ShowDebugger();
		f.Send(@"a $2000"); NSString *assemblyPrompt=[[(NSTextField *)f.View(@"altirra.debugger.prompt") stringValue] copy];
		f.Send(@"LDA #$17"); f.Send(@"STA $7000"); f.Send(@"");
		AT_PORTABLE_TEST_ASSERT(context,f.app->GetSimulator().DebugReadByte(0x2000)==0xa9 && f.app->GetSimulator().DebugReadByte(0x2001)==0x17 && f.app->GetSimulator().DebugReadByte(0x2002)==0x8d && ![assemblyPrompt isEqualToString:[(NSTextField *)f.View(@"altirra.debugger.prompt") stringValue]]); [assemblyPrompt release];
		NSTextField *command=f.Command(); command.stringValue=@"draft";
		[command.delegate control:command textView:(NSTextView *)command.currentEditor doCommandBySelector:@selector(moveUp:)]; AT_PORTABLE_TEST_ASSERT(context,[command.stringValue isEqualToString:@"STA $7000"]);
		[command.delegate control:command textView:(NSTextView *)command.currentEditor doCommandBySelector:@selector(moveDown:)]; AT_PORTABLE_TEST_ASSERT(context,[command.stringValue isEqualToString:@"draft"]);
	}
	return true;
}
bool ATTestAltirraDebuggerMacBreakpointAndStep(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot()); f.app->ShowDebugger(); f.Program(); f.Send(@"bp $2002"); f.Button(1);
		AT_PORTABLE_TEST_ASSERT(context,f.UntilStopped() && f.app->GetDebuggerUI().GetDebugger().GetPC()==0x2002 && f.app->GetSimulator().DebugReadByte(0x7000)==0 && [f.Console() containsString:@"Breakpoint"]);
		AT_PORTABLE_TEST_ASSERT(context,[[(NSTextView *)f.View(@"altirra.debugger.disassembly") string] containsString:@"STA"] && [[(NSTextView *)f.View(@"altirra.debugger.breakpoints") string] containsString:@"00002002"]);
		f.Button(2); AT_PORTABLE_TEST_ASSERT(context,f.UntilStopped() && f.app->GetDebuggerUI().GetDebugger().GetPC()==0x2005 && f.app->GetSimulator().DebugReadByte(0x7000)==0x5a);
	}
	return true;
}
bool ATTestAltirraDebuggerMacMemoryAndWatch(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot()); f.app->ShowDebugger(); f.Send(@"e $7000 $A5 $5A");
		NSTextField *address=(NSTextField *)f.View(@"altirra.debugger.memory.address"); address.stringValue=@"$7000"; [address sendAction:address.action to:address.target];
		AT_PORTABLE_TEST_ASSERT(context,[[(NSTextView *)f.View(@"altirra.debugger.memory") string] containsString:@"00007000: A5 5A"]);
		auto session=f.app->GetDebuggerUI().GetSession(); AT_PORTABLE_TEST_ASSERT(context,session->GetDebugger().AddWatch(0x7000,2)==0); f.app->GetDebuggerUI().Show();
		AT_PORTABLE_TEST_ASSERT(context,[[(NSTextView *)f.View(@"altirra.debugger.watches") string] containsString:@"$00005AA5"]);
		f.Button(5); vdfastvector<uint32> ids; session->GetDebugger().GetBreakpointList(ids,nullptr); AT_PORTABLE_TEST_ASSERT(context,ids.size()==1);
		f.Button(5); ids.clear(); session->GetDebugger().GetBreakpointList(ids,nullptr); AT_PORTABLE_TEST_ASSERT(context,ids.empty());
	}
	return true;
}
bool ATTestAltirraDebuggerMacSourceAbsolute(ATPortableTestContext& context) { @autoreleasepool { return CheckSource(context,false); } }
bool ATTestAltirraDebuggerMacSourceRelative(ATPortableTestContext& context) { @autoreleasepool { return CheckSource(context,true); } }
bool ATTestAltirraDebuggerMacHiddenBreakpoint(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot()); auto& ui=f.app->GetDebuggerUI();
		auto session=ui.GetSession(); session->GetDebugger().Stop();
		ui.Execute("e $2000 $A9 $5A $8D $00 $70 $4C $00 $20"); ui.Execute("r pc $2000"); ui.Execute("bp $2002"); ui.Execute("g");
		AT_PORTABLE_TEST_ASSERT(context,!ui.IsVisible());
		AT_PORTABLE_TEST_ASSERT(context,f.UntilStopped());
		AT_PORTABLE_TEST_ASSERT(context,ui.IsVisible() && [f.Console() containsString:@"Breakpoint"]);
	}
	return true;
}
bool ATTestAltirraDebuggerMacHideAndReopen(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot()); f.app->ShowDebugger(); NSWindow *window=f.Window(); f.Send(@"bp $2002");
		[window performClose:nil]; AT_PORTABLE_TEST_ASSERT(context,!f.app->GetDebuggerUI().IsVisible() && f.app->GetWindow().IsValid());
		f.app->ShowDebugger(); vdfastvector<uint32> ids; f.app->GetDebuggerUI().GetDebugger().GetBreakpointList(ids,nullptr);
		AT_PORTABLE_TEST_ASSERT(context,f.Window()==window && ids.size()==1 && f.app->GetDebuggerUI().IsVisible());
	}
	return true;
}
bool ATTestAltirraDebuggerMacTwoMachines(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture a; AT_PORTABLE_TEST_ASSERT(context,a.Boot()); Fixture b; AT_PORTABLE_TEST_ASSERT(context,b.Boot()); a.app->ShowDebugger(); b.app->ShowDebugger();
		a.Send(@"e $7000 $11"); b.Send(@"e $7000 $22");
		AT_PORTABLE_TEST_ASSERT(context,a.Window()!=b.Window() && a.app->GetSimulator().DebugReadByte(0x7000)==0x11 && b.app->GetSimulator().DebugReadByte(0x7000)==0x22);
		AT_PORTABLE_TEST_ASSERT(context,[a.Console() containsString:@"$11"] && ![a.Console() containsString:@"$22"] && [b.Console() containsString:@"$22"] && ![b.Console() containsString:@"$11"]);
	}
	return true;
}
bool ATTestAltirraDebuggerMacDestroyDuringOutput(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot()); f.app->ShowDebugger(); auto session=f.app->GetDebuggerUI().GetSession();
		NSTextStorage *storage=[[(NSTextView *)f.View(@"altirra.debugger.console") textStorage] retain];
		ATDebuggerAppCloseObserver *observer=[[ATDebuggerAppCloseObserver alloc] init]; observer->app=f.app;
		[NSNotificationCenter.defaultCenter addObserver:observer selector:@selector(edited:) name:NSTextStorageDidProcessEditingNotification object:storage];
		f.Send(@"e $7000 $A5"); [NSNotificationCenter.defaultCenter removeObserver:observer]; [storage release];
		AT_PORTABLE_TEST_ASSERT(context,observer->notifications>0 && !f.app->GetWindow().IsValid() && !session->IsAttached()); [observer release];
		AT_PORTABLE_TEST_ASSERT(context,f.Boot());
	}
	return true;
}
bool ATTestAltirraDebuggerMacDestroyDuringRefresh(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot()); f.app->ShowDebugger(); auto session=f.app->GetDebuggerUI().GetSession();
		NSTextField *label=[(NSTextField *)f.View(@"altirra.debugger.registers") retain]; ATDebuggerAppCloseObserver *observer=[[ATDebuggerAppCloseObserver alloc] init]; observer->app=f.app;
		[label addObserver:observer forKeyPath:@"stringValue" options:0 context:nullptr]; f.Send(@"r a $42"); [label removeObserver:observer forKeyPath:@"stringValue"]; [label release];
		AT_PORTABLE_TEST_ASSERT(context,observer->notifications>0 && !f.app->GetWindow().IsValid() && !session->IsAttached()); [observer release];
	}
	return true;
}
bool ATTestAltirraDebuggerMacReleaseDuringOutput(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot()); f.app->ShowDebugger(); auto session=f.app->GetDebuggerUI().GetSession();
		NSTextStorage *storage=[[(NSTextView *)f.View(@"altirra.debugger.console") textStorage] retain];
		ATDebuggerAppCloseObserver *observer=[[ATDebuggerAppCloseObserver alloc] init]; observer->holder=&f.app;
		[NSNotificationCenter.defaultCenter addObserver:observer selector:@selector(edited:) name:NSTextStorageDidProcessEditingNotification object:storage];
		f.Send(@"e $7000 $A5"); [NSNotificationCenter.defaultCenter removeObserver:observer]; [storage release];
		AT_PORTABLE_TEST_ASSERT(context,observer->notifications>0 && !f.app && !session->IsAttached()); [observer release];
	}
	return true;
}
bool ATTestAltirraDebuggerMacStepOverOut(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot()); f.app->ShowDebugger();
		f.Send(@"e $2000 $20 $00 $21 $EA $4C $03 $20"); f.Send(@"e $2100 $A9 $6C $60"); f.Send(@"r pc $2000"); f.Button(3);
		AT_PORTABLE_TEST_ASSERT(context,f.UntilStopped() && f.app->GetDebuggerUI().GetDebugger().GetPC()==0x2003 && f.app->GetSimulator().GetCPU().GetA()==0x6c);
		f.Send(@"r pc $2000"); f.Button(2); AT_PORTABLE_TEST_ASSERT(context,f.UntilStopped() && f.app->GetDebuggerUI().GetDebugger().GetPC()==0x2100);
		f.Button(4); AT_PORTABLE_TEST_ASSERT(context,f.UntilStopped() && f.app->GetDebuggerUI().GetDebugger().GetPC()==0x2003);
	}
	return true;
}
bool ATTestAltirraDebuggerMacHiddenTranscript(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot()); f.app->ShowDebugger(); NSString *before=[f.Console() copy];
		f.app->GetDebuggerUI().Hide(); f.app->GetDebuggerUI().Execute("e $7000 $A5");
		AT_PORTABLE_TEST_ASSERT(context,[f.Console() isEqualToString:before] && f.app->GetSimulator().DebugReadByte(0x7000)==0xa5); [before release];
		f.app->GetDebuggerUI().Show(); AT_PORTABLE_TEST_ASSERT(context,[f.Console() containsString:@"e $7000 $A5"]);
	}
	return true;
}
bool ATTestAltirraDebuggerMacMemoryWrap(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot()); f.app->ShowDebugger(); f.app->GetSimulator().DebugGlobalWriteByte(0,0xa5);
		NSTextField *address=(NSTextField *)f.View(@"altirra.debugger.memory.address"); address.stringValue=@"$00FFFFF0"; [address sendAction:address.action to:address.target];
		AT_PORTABLE_TEST_ASSERT(context,[[(NSTextView *)f.View(@"altirra.debugger.memory") string] containsString:@"00000000: A5"] && ![[(NSTextView *)f.View(@"altirra.debugger.memory") string] containsString:@"01000000:"]);
	}
	return true;
}
bool ATTestAltirraDebuggerMacSparseTargets(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot()); f.app->ShowDebugger(); auto& manager=*f.app->GetSimulator().GetDeviceManager(); ATPropertySet settings;
		auto *first=manager.AddDevice(&g_ATDeviceDefDiskDriveIndusGT,settings); settings.SetUint32("id",1); auto *second=manager.AddDevice(&g_ATDeviceDefDiskDriveIndusGT,settings);
		auto session=f.app->GetDebuggerUI().GetSession(); AT_PORTABLE_TEST_ASSERT(context,session->GetDebugger().SetTarget(2)); manager.RemoveDevice(first); f.app->GetDebuggerUI().Tick();
		NSPopUpButton *targets=(NSPopUpButton *)f.View(@"altirra.debugger.target");
		AT_PORTABLE_TEST_ASSERT(context,targets.numberOfItems==2 && [(NSNumber *)targets.selectedItem.representedObject unsignedIntValue]==2);
		[targets selectItemAtIndex:0]; [targets sendAction:targets.action to:targets.target]; AT_PORTABLE_TEST_ASSERT(context,session->GetDebugger().GetTargetIndex()==0);
		[targets selectItemAtIndex:1]; [targets sendAction:targets.action to:targets.target]; AT_PORTABLE_TEST_ASSERT(context,session->GetDebugger().GetTargetIndex()==2 && session->GetDebugger().GetTarget()->GetDisasmMode()==kATDebugDisasmMode_Z80);
		manager.RemoveDevice(second); f.app->GetDebuggerUI().Tick(); AT_PORTABLE_TEST_ASSERT(context,session->GetDebugger().GetTargetIndex()==0 && targets.numberOfItems==1);
	}
	return true;
}
