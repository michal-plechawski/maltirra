// Native AppKit debugger panels; commands and execution use the original engine.
#import <AppKit/AppKit.h>
#include <debugger_macos.h>
#include <debugger.h>
#include <debuggerexp.h>
#include <disasm.h>
#include <consoletext.h>
#include <simulator.h>
#include <at/atcore/address.h>
#include <at/atcpu/history.h>
#include <at/atdebugger/symbols.h>
#include <vd2/system/error.h>
#include <vd2/system/strutil.h>
#include <algorithm>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace {
NSString *Native(const char *s) {
	if(!s) return @"";
	NSString *text=[NSString stringWithUTF8String:s];
	return text ?: [[[NSString alloc] initWithBytes:s length:std::strlen(s) encoding:NSISOLatin1StringEncoding] autorelease];
}
NSString *Native(const VDStringW& text) { return Native(VDTextWToU8(text).c_str()); }
VDStringW Wide(NSString *text) { return VDTextU8ToW(text.UTF8String ?: "",-1); }
NSString *HostPath(const VDStringW& text) { return [[Native(text) stringByReplacingOccurrencesOfString:@"\\" withString:@"/"] stringByStandardizingPath]; }
NSTextView *TextPane(NSView *parent,NSRect frame,NSString *identifier) {
	NSScrollView *scroll=[[[NSScrollView alloc] initWithFrame:frame] autorelease]; scroll.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
	scroll.hasVerticalScroller=YES; scroll.hasHorizontalScroller=YES; scroll.borderType=NSBezelBorder;
	NSTextView *text=[[[NSTextView alloc] initWithFrame:NSMakeRect(0,0,frame.size.width,frame.size.height)] autorelease];
	text.editable=NO; text.selectable=YES; text.richText=NO; text.automaticQuoteSubstitutionEnabled=NO; text.automaticDashSubstitutionEnabled=NO;
	text.font=[NSFont monospacedSystemFontOfSize:12 weight:NSFontWeightRegular]; text.identifier=identifier;
	text.textColor=NSColor.textColor; text.backgroundColor=NSColor.textBackgroundColor;
	text.minSize=NSMakeSize(0,0); text.maxSize=NSMakeSize(CGFLOAT_MAX,CGFLOAT_MAX); text.verticallyResizable=YES; text.horizontallyResizable=YES;
	text.textContainer.widthTracksTextView=NO; text.textContainer.containerSize=NSMakeSize(CGFLOAT_MAX,CGFLOAT_MAX);
	scroll.documentView=text; [parent addSubview:scroll]; return text;
}
NSTextField *Label(NSView *parent,NSRect frame,NSString *identifier) {
	NSTextField *label=[NSTextField labelWithString:@""]; label.translatesAutoresizingMaskIntoConstraints=YES; label.frame=frame; label.autoresizingMask=NSViewWidthSizable|NSViewMinYMargin; label.identifier=identifier;
	label.font=[NSFont monospacedSystemFontOfSize:12 weight:NSFontWeightRegular]; label.selectable=YES; [parent addSubview:label]; return label;
}
void SetText(NSTextView *view,NSString *text) { if(![view.string isEqualToString:text]) view.string=text; }
enum Action : NSInteger { Break,Continue,StepInto,StepOver,StepOut,ToggleBreakpoint };
}

class ATMacDebuggerImpl;
@interface ATDebuggerMacActions : NSObject<NSWindowDelegate,NSTextFieldDelegate> { @public ATMacDebuggerImpl *owner; }
-(void)action:(id)sender;
-(void)command:(id)sender;
-(void)memory:(id)sender;
-(void)target:(id)sender;
@end

class ATMacDebuggerImpl final : public vdrefcounted<ATMacDebugger>,public IATUIDebuggerConsoleWindow,public IATDebuggerClient {
public:
	~ATMacDebuggerImpl() override { Detach(); }
	IATDebugger& GetDebugger() override { return mSession->GetDebugger(); }
	vdrefptr<IATDebuggerSession> GetSession() const override { return mSession; }
	VDGUIHandle GetWindowHandle() const override { return reinterpret_cast<VDGUIHandle>(mWindow); }
	bool IsVisible() const override { return mWindow && mWindow.visible; }
	void Attach(ATSimulator& simulator,const ATMacDebuggerHostServices& host) override {
		if(mSimulator) throw MyError("The native debugger is already attached.");
		if(!host.mpRunMachineAction || !host.mpSetFullscreen) throw MyError("The native debugger requires application lifetime and window services.");
		mSimulator=&simulator; mHost=host;
		ATDebuggerHostServices services; services.mpSimulator=&simulator; services.mpConsoleOutput=this;
		services.mpIsConsoleActive=[this] { return IsVisible(); };
		services.mpOpenConsole=[this] { ShowWindow(); };
		services.mpSetFullscreen=host.mpSetFullscreen;
		services.mpCheckBreak=[this] { return CheckBreak(); };
		services.mpActivateDisassembly=[this] { ShowWindow(); [mTabs selectTabViewItemWithIdentifier:@"disassembly"]; };
		services.mpOpenSource=[this](const ATDebuggerSourceFileInfo& file,uint32 line) { return OpenSource(file,line); };
		try {
			mSession->Attach(services); GetDebugger().AddClient(this,true); mRegistered=true;
			GetDebugger().SetOnRequestFile([this](ATDebuggerRequestFileEvent& event) { RequestFile(event); });
		} catch(...) { Detach(); throw; }
	}
	void Detach() override {
		if(mRegistered) { GetDebugger().RemoveClient(this); GetDebugger().SetOnRequestFile({}); mRegistered=false; }
		mSession->Detach(); mSimulator=nullptr; mHost={};
		if(mActions) mActions->owner=nullptr;
		mWindow.delegate=nil; [mWindow orderOut:nil]; [mWindow close]; [mWindow release]; mWindow=nil;
		[mActions release]; mActions=nil;
		mConsole=nil; mCommand=nil; mPrompt=nil; mRegisters=nil; mTargets=nil; mTabs=nil; mMemoryAddress=nil;
		mDisassembly=nil; mMemory=nil; mSource=nil; mSourcePath=nil; mBreakpoints=nil; mWatches=nil; mStack=nil;
		mTranscript.clear(); mSourceOverrides.clear();
	}
	void Show() override { Dispatch([this] { ShowWindow(); }); }
	void Hide() override { Dispatch([this] { [mWindow orderOut:nil]; }); }
	void Break() override { Perform(::Break); }
	void Execute(const char *command) override {
		const std::string text(command ?: "");
		Dispatch([this,text] {
			GetDebugger().SetEnabled(true);
			mSession->ExecuteCommand(text.c_str(),true); mSession->Tick(); Refresh();
		});
	}
	void Tick() override { Dispatch([this] { mSession->Tick(); if(mDirty && IsVisible()) Refresh(); }); }
	void Perform(NSInteger action) {
		Dispatch([this,action] {
			auto& debugger=GetDebugger(); debugger.SetEnabled(true);
			const auto sourceMode=[mTabs.selectedTabViewItem.identifier isEqual:@"source"] ? kATDebugSrcMode_Source : kATDebugSrcMode_Disasm;
			switch(action) {
				case ::Break: ShowWindow(); debugger.Break(); break;
				case Continue: debugger.Run(sourceMode); break;
				case StepInto: debugger.StepInto(sourceMode); break;
				case StepOver: debugger.StepOver(sourceMode); break;
				case StepOut: debugger.StepOut(sourceMode); break;
				case ToggleBreakpoint: debugger.ToggleBreakpoint(debugger.GetFrameExtPC()); break;
			}
			mSession->Tick(); Refresh();
		});
	}
	void SubmitCommand() {
		const std::string text(mCommand.stringValue.UTF8String ?: ""); mCommand.stringValue=@"";
		if(!text.empty() && (mHistory.empty() || mHistory.back()!=text)) { if(mHistory.size()==1000) mHistory.erase(mHistory.begin()); mHistory.push_back(text); }
		mHistoryCursor=mHistory.size(); mDraft.clear();
		Execute(text.c_str());
	}
	void History(bool previous) {
		if(mHistory.empty()) return;
		if(mHistoryCursor==mHistory.size()) mDraft=mCommand.stringValue.UTF8String ?: "";
		if(previous) { if(mHistoryCursor) --mHistoryCursor; } else if(mHistoryCursor<mHistory.size()) ++mHistoryCursor;
		mCommand.stringValue=Native(mHistoryCursor==mHistory.size() ? mDraft.c_str() : mHistory[mHistoryCursor].c_str());
		if(auto *editor=mCommand.currentEditor) [editor setSelectedRange:NSMakeRange(editor.string.length,0)];
	}
	void SelectTarget() { Dispatch([this] { NSNumber *selected=mTargets.selectedItem.representedObject; if(selected) GetDebugger().SetTarget(selected.unsignedIntValue); mSession->Tick(); Refresh(); }); }
	void SelectMemory() {
		const std::string expression(mMemoryAddress.stringValue.UTF8String ?: "");
		Dispatch([this,expression] { mMemoryBase=uint32(GetDebugger().EvaluateThrow(expression.c_str())); Refresh(); });
	}
	void Write(const char *s) override {
		mTranscript+=s;
		if(mTranscript.size()>1048576) { const auto split=mTranscript.find('\n',mTranscript.size()-1048576); if(split!=std::string::npos) mTranscript.erase(0,split+1); }
		if(!mConsole || !IsVisible()) return;
		NSTextStorage *storage=mConsole.textStorage; [storage appendAttributedString:[[[NSAttributedString alloc] initWithString:Native(s) attributes:@{NSFontAttributeName:mConsole.font,NSForegroundColorAttributeName:NSColor.textColor}] autorelease]];
		if(storage.length>1048576) { NSRange boundary=[storage.string rangeOfString:@"\n" options:0 range:NSMakeRange(storage.length-1048576,1048576)]; if(boundary.location!=NSNotFound) [storage deleteCharactersInRange:NSMakeRange(0,NSMaxRange(boundary))]; }
	}
	void ShowEnd() override { if(mConsole) [mConsole scrollRangeToVisible:NSMakeRange(mConsole.string.length,0)]; }
	void OnDebuggerSystemStateUpdate(const ATDebuggerSystemState&) override { mDirty=true; if(IsVisible()) Refresh(); }
	void OnDebuggerEvent(ATDebugEvent) override { mDirty=true; }

private:
	void Dispatch(const vdfunction<void()>& action) {
		vdrefptr<ATMacDebuggerImpl> pin(this); auto run=mHost.mpRunMachineAction;
		if(!mSimulator || !run) return;
		try { run(action); }
		catch(const MyError& error) { Write("ERROR: "); Write(error.c_str()); Write("\n"); ShowEnd(); }
	}
	bool CheckBreak() {
		NSEvent *event=[NSApp nextEventMatchingMask:NSEventMaskKeyDown untilDate:nil inMode:NSDefaultRunLoopMode dequeue:NO];
		if(!event || !([event.charactersIgnoringModifiers isEqualToString:@"."] && (event.modifierFlags&NSEventModifierFlagCommand))) return false;
		[NSApp nextEventMatchingMask:NSEventMaskKeyDown untilDate:nil inMode:NSDefaultRunLoopMode dequeue:YES]; return true;
	}
	void EnsureWindow() {
		if(mWindow) return;
		mActions=[[ATDebuggerMacActions alloc] init]; mActions->owner=this;
		mWindow=[[NSWindow alloc] initWithContentRect:NSMakeRect(120,120,1200,780) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable|NSWindowStyleMaskResizable backing:NSBackingStoreBuffered defer:NO];
		mWindow.releasedWhenClosed=NO; mWindow.title=@"Altirra Debugger"; mWindow.identifier=@"altirra.debugger"; mWindow.delegate=mActions; mWindow.minSize=NSMakeSize(800,520);
		NSView *root=mWindow.contentView;
		NSStackView *toolbar=[NSStackView stackViewWithViews:@[]]; toolbar.translatesAutoresizingMaskIntoConstraints=NO; toolbar.orientation=NSUserInterfaceLayoutOrientationHorizontal; toolbar.spacing=6; toolbar.distribution=NSStackViewDistributionFill;
		NSArray<NSString *> *names=@[@"Break",@"Continue",@"Step Into",@"Step Over",@"Step Out",@"Breakpoint at PC"];
		for(NSInteger i=0;i<NSInteger(names.count);++i) { NSButton *button=[NSButton buttonWithTitle:names[i] target:mActions action:@selector(action:)]; button.tag=i; button.identifier=[@"altirra.debugger.action." stringByAppendingFormat:@"%ld",long(i)]; [button setContentHuggingPriority:NSLayoutPriorityDefaultHigh forOrientation:NSLayoutConstraintOrientationHorizontal]; [toolbar addArrangedSubview:button]; }
		mTargets=[[[NSPopUpButton alloc] initWithFrame:NSMakeRect(0,0,180,28) pullsDown:NO] autorelease]; mTargets.translatesAutoresizingMaskIntoConstraints=NO; mTargets.target=mActions; mTargets.action=@selector(target:); mTargets.identifier=@"altirra.debugger.target"; [toolbar addArrangedSubview:mTargets]; [root addSubview:toolbar];
		[mTargets setContentHuggingPriority:NSLayoutPriorityDefaultLow forOrientation:NSLayoutConstraintOrientationHorizontal];
		[mTargets setContentCompressionResistancePriority:NSLayoutPriorityDefaultLow forOrientation:NSLayoutConstraintOrientationHorizontal];
		[NSLayoutConstraint activateConstraints:@[[toolbar.leadingAnchor constraintEqualToAnchor:root.leadingAnchor constant:8],[toolbar.trailingAnchor constraintEqualToAnchor:root.trailingAnchor constant:-8],[toolbar.topAnchor constraintEqualToAnchor:root.topAnchor constant:8],[toolbar.heightAnchor constraintEqualToConstant:30]]];
		mRegisters=Label(root,NSMakeRect(8,704,1184,30),@"altirra.debugger.registers");
		NSSplitView *split=[[[NSSplitView alloc] initWithFrame:NSMakeRect(8,48,1184,648)] autorelease]; split.vertical=YES; split.dividerStyle=NSSplitViewDividerStyleThin; split.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
		NSView *console=[[[NSView alloc] initWithFrame:NSMakeRect(0,0,560,648)] autorelease]; [split addSubview:console]; mConsole=TextPane(console,console.bounds,@"altirra.debugger.console"); mConsole.string=Native(mTranscript.c_str());
		mTabs=[[[NSTabView alloc] initWithFrame:NSMakeRect(0,0,620,648)] autorelease]; mTabs.identifier=@"altirra.debugger.tabs"; [split addSubview:mTabs]; [root addSubview:split]; [split setPosition:560 ofDividerAtIndex:0];
		mDisassembly=TextTab(@"disassembly",@"Disassembly",@"altirra.debugger.disassembly");
		NSTabViewItem *memory=Tab(@"memory",@"Memory"); NSView *memoryRoot=memory.view;
		mMemoryAddress=[[[NSTextField alloc] initWithFrame:NSMakeRect(0,memoryRoot.bounds.size.height-30,memoryRoot.bounds.size.width,26)] autorelease]; mMemoryAddress.autoresizingMask=NSViewWidthSizable|NSViewMinYMargin; mMemoryAddress.stringValue=@"$0000"; mMemoryAddress.placeholderString=@"Address or expression"; mMemoryAddress.target=mActions; mMemoryAddress.action=@selector(memory:); mMemoryAddress.identifier=@"altirra.debugger.memory.address"; [memoryRoot addSubview:mMemoryAddress];
		mMemory=TextPane(memoryRoot,NSMakeRect(0,0,memoryRoot.bounds.size.width,memoryRoot.bounds.size.height-36),@"altirra.debugger.memory");
		NSTabViewItem *source=Tab(@"source",@"Source"); NSView *sourceRoot=source.view;
		mSourcePath=Label(sourceRoot,NSMakeRect(0,sourceRoot.bounds.size.height-26,sourceRoot.bounds.size.width,22),@"altirra.debugger.source.path");
		mSource=TextPane(sourceRoot,NSMakeRect(0,0,sourceRoot.bounds.size.width,sourceRoot.bounds.size.height-30),@"altirra.debugger.source");
		mBreakpoints=TextTab(@"breakpoints",@"Breakpoints",@"altirra.debugger.breakpoints");
		mWatches=TextTab(@"watches",@"Watches",@"altirra.debugger.watches");
		mStack=TextTab(@"stack",@"Call Stack",@"altirra.debugger.stack");
		mPrompt=Label(root,NSMakeRect(8,10,78,26),@"altirra.debugger.prompt"); mPrompt.autoresizingMask=NSViewMaxYMargin;
		mCommand=[[[NSTextField alloc] initWithFrame:NSMakeRect(88,8,1104,28)] autorelease]; mCommand.autoresizingMask=NSViewWidthSizable|NSViewMaxYMargin;
		mCommand.font=[NSFont monospacedSystemFontOfSize:12 weight:NSFontWeightRegular]; mCommand.placeholderString=@"Debugger command (.help for command reference)"; mCommand.target=mActions; mCommand.action=@selector(command:); mCommand.delegate=mActions; mCommand.identifier=@"altirra.debugger.command"; [root addSubview:mCommand];
	}
	NSTabViewItem *Tab(NSString *identifier,NSString *label) {
		NSTabViewItem *tab=[[[NSTabViewItem alloc] initWithIdentifier:identifier] autorelease]; tab.label=label;
		NSRect frame=mTabs.contentRect; frame.origin=NSZeroPoint; NSView *view=[[[NSView alloc] initWithFrame:frame] autorelease]; tab.view=view; [mTabs addTabViewItem:tab]; return tab;
	}
	NSTextView *TextTab(NSString *identifier,NSString *label,NSString *viewId) { NSView *view=Tab(identifier,label).view; return TextPane(view,view.bounds,viewId); }
	void ShowWindow() {
		EnsureWindow(); [mWindow makeKeyAndOrderFront:nil]; SetText(mConsole,Native(mTranscript.c_str())); GetDebugger().ShowBannerOnce(); [mWindow makeFirstResponder:mCommand]; Refresh();
	}
	void Refresh() {
		if(!IsVisible() || !mSimulator || !mSession->IsAttached() || mRefreshing) return;
		mRefreshing=true; mDirty=false;
		try {
			auto& debugger=GetDebugger(); IATDebugTarget *target=debugger.GetTarget();
			if(target) {
				ATCPUExecState state {}; target->GetExecState(state); const auto mode=target->GetDisasmMode(); VDStringA registers;
				registers.sprintf("%s  %s  ",target->GetName(),debugger.IsRunning() ? "Running" : "Stopped");
				switch(mode) {
					case kATDebugDisasmMode_6502: case kATDebugDisasmMode_65C02: { const auto& r=state.m6502; registers.append_sprintf("PC=%04X  A=%02X X=%02X Y=%02X S=%02X P=%02X",r.mPC,r.mA,r.mX,r.mY,r.mS,r.mP); break; }
					case kATDebugDisasmMode_65C816: { const auto& r=state.m6502; registers.append_sprintf("PC=%02X:%04X A=%04X X=%04X Y=%04X S=%04X P=%02X DB=%02X DP=%04X E=%d",r.mK,r.mPC,r.mA+(r.mAH<<8),r.mX+(r.mXH<<8),r.mY+(r.mYH<<8),r.mS+(r.mSH<<8),r.mP,r.mB,r.mDP,r.mbEmulationFlag); break; }
					case kATDebugDisasmMode_Z80: { const auto& r=state.mZ80; registers.append_sprintf("PC=%04X AF=%02X%02X BC=%02X%02X DE=%02X%02X HL=%02X%02X IX=%04X IY=%04X SP=%04X",r.mPC,r.mA,r.mF,r.mB,r.mC,r.mD,r.mE,r.mH,r.mL,r.mIX,r.mIY,r.mSP); break; }
					case kATDebugDisasmMode_8048: { const auto& r=state.m8048; registers.append_sprintf("PC=%04X A=%02X PSW=%02X P1=%02X P2=%02X",r.mPC,r.mA,r.mPSW,r.mP1,r.mP2); break; }
					case kATDebugDisasmMode_8051: { const auto& r=state.m8051; registers.append_sprintf("PC=%04X A=%02X B=%02X PSW=%02X SP=%02X DPTR=%04X P0=%02X P1=%02X P2=%02X P3=%02X",r.mPC,r.mA,r.mB,r.mPSW,r.mSP,r.mDPTR,r.mP0,r.mP1,r.mP2,r.mP3); break; }
					case kATDebugDisasmMode_6809: { const auto& r=state.m6809; registers.append_sprintf("PC=%04X A=%02X B=%02X X=%04X Y=%04X S=%04X U=%04X CC=%02X DP=%02X",r.mPC,r.mA,r.mB,r.mX,r.mY,r.mS,r.mU,r.mCC,r.mDP); break; }
				}
				mRegisters.stringValue=Native(registers.c_str());
				if(!debugger.IsRunning()) { RefreshDisassembly(*target,state,mode); RefreshMemory(*target); }
			}
			mPrompt.stringValue=Native(debugger.GetPrompt());
			vdfastvector<IATDebugTarget *> targets; debugger.GetTargetList(targets); [mTargets removeAllItems];
			for(uint32 i=0;i<targets.size();++i) {
				if(!targets[i]) continue;
				[mTargets addItemWithTitle:[NSString stringWithFormat:@"%u: %@",i,Native(targets[i]->GetName())]]; NSMenuItem *item=mTargets.lastItem; item.representedObject=@(i);
				if(i==debugger.GetTargetIndex()) [mTargets selectItem:item];
			}
			RefreshBreakpoints(); if(!debugger.IsRunning()) { RefreshWatches(); RefreshStack(); }
		} catch(...) { mRefreshing=false; throw; }
		mRefreshing=false;
	}
	void RefreshDisassembly(IATDebugTarget& target,const ATCPUExecState& state,ATDebugDisasmMode mode) {
		ATDisasmServices services; services.mpLookupSymbol=[this](uint32 address,uint32 flags,ATSymbol& symbol) { return mSession->GetSymbolLookup().LookupSymbol(address,flags,symbol); };
		if(!GetDebugger().GetTargetIndex()) services.mpIsPathStart=[this](uint16 pc) { auto& cpu=mSimulator->GetCPU(); return cpu.IsPathfindingEnabled() && cpu.IsPathStart(pc); };
		ATCPUHistoryEntry entry {}; ATDisassembleCaptureRegisterContext(entry,state,mode);
		uint32 address=GetDebugger().GetFrameExtPC(); VDStringA text;
		for(unsigned i=0;i<32;++i) {
			ATDisassembleCaptureInsnContext(&target,address,entry); text+=GetDebugger().IsBreakpointAtPC(address) ? "* " : "  ";
			const auto result=ATDisassembleInsn(text,services,&target,mode,entry,true,false,true,true,true); text+='\n';
			address=(address&0xFFFF0000U)|result.mNextPC; ATDisassemblePredictContext(entry,mode);
		}
		SetText(mDisassembly,Native(text.c_str()));
	}
	void RefreshMemory(IATDebugTarget& target) {
		uint8 bytes[256]; target.DebugReadMemory(mMemoryBase,bytes,sizeof bytes); VDStringA text;
		for(unsigned i=0;i<256;i+=16) {
			text.append_sprintf("%08X: ",(mMemoryBase&kATAddressSpaceMask)|((mMemoryBase+i)&kATAddressOffsetMask));
			for(unsigned j=0;j<16;++j) text.append_sprintf("%02X ",bytes[i+j]);
			text+=" "; for(unsigned j=0;j<16;++j) text+=bytes[i+j]>=32 && bytes[i+j]<127 ? char(bytes[i+j]) : '.'; text+='\n';
		}
		SetText(mMemory,Native(text.c_str()));
	}
	void RefreshBreakpoints() {
		auto& debugger=GetDebugger(); VDStringA text; const auto groups=debugger.GetBreakpointGroups();
		for(const auto& group:groups) {
			vdfastvector<uint32> ids; debugger.GetBreakpointList(ids,group.c_str());
			for(uint32 id:ids) { ATDebuggerBreakpointInfo bp; const bool resolved=debugger.GetBreakpointInfo(id,bp); if(!resolved && !bp.mbDeferred) continue;
				if(!resolved) { text.append_sprintf("%s%s%d  target %u  deferred\n",group.c_str(),group.empty() ? "" : ".",bp.mNumber,bp.mTargetIndex); continue; }
				text.append_sprintf("%s%s%d  target %u  %s%s%s%s %08X L%X%s%s",group.c_str(),group.empty() ? "" : ".",bp.mNumber,bp.mTargetIndex,bp.mbBreakOnPC ? "PC " : "",bp.mbBreakOnRead ? "R" : "",bp.mbBreakOnWrite ? "W" : "",bp.mbBreakOnInsn ? "instruction " : "",uint32(bp.mAddress),bp.mLength,bp.mbOneShot ? " one-shot" : "",bp.mbDeferred ? " deferred" : "");
				if(bp.mpCondition) { VDStringA condition; bp.mpCondition->ToString(condition); text+=" if "; text+=condition; }
				if(bp.mpCommand) { text+=" : "; text+=bp.mpCommand; } text+='\n';
			}
		}
		SetText(mBreakpoints,Native(text.c_str()));
	}
	void RefreshWatches() {
		auto& debugger=GetDebugger(); VDStringA text;
		for(int i=0;i<8;++i) { ATDebuggerWatchInfo info {}; if(!debugger.GetWatchInfo(i,info)) continue;
			text.append_sprintf("%d  target %u  ",i,info.mTargetIndex);
			if(info.mpExpr) { VDStringA expression; info.mpExpr->ToString(expression); text+=expression; }
			else text.append_sprintf("[%08X]",info.mAddress);
			if(info.mTargetIndex==debugger.GetTargetIndex()) {
				bool valid=true; sint32 value=0;
				if(info.mpExpr) { const auto result=debugger.Evaluate(info.mpExpr); valid=result.first; value=result.second; }
				else { auto *target=debugger.GetTarget(); if(!target) valid=false; else { value=target->DebugReadByte(info.mAddress); if(info.mMode==ATDebuggerWatchMode::WordAtAddress) value+=uint32(target->DebugReadByte(info.mAddress+1))<<8; } }
				if(valid) text.append_sprintf(" = %d ($%08X)",value,uint32(value)); else text+=" = unavailable";
			} else text+=" (select target to evaluate)";
			text+='\n';
		}
		SetText(mWatches,Native(text.c_str()));
	}
	void RefreshStack() {
		ATCallStackFrame frames[32] {}; VDStringA text; const uint32 count=GetDebugger().GetCallStack(frames,32);
		for(uint32 i=0;i<count;++i) text.append_sprintf("%2u  %s  SP=%04X\n",i,GetDebugger().GetAddressText(frames[i].mPC,true,true).c_str(),frames[i].mSP);
		SetText(mStack,Native(text.c_str()));
	}
	bool OpenSource(const ATDebuggerSourceFileInfo& file,uint32 line) {
		const std::pair<std::wstring,std::wstring> key {file.mModulePath.c_str(),file.mSourcePath.c_str()};
		NSString *path=nil; const auto known=mSourceOverrides.find(key);
		if(known!=mSourceOverrides.end()) path=Native(known->second.c_str());
		NSString *source=HostPath(file.mSourcePath),*directory=HostPath(file.mModulePath).stringByDeletingLastPathComponent;
		NSArray<NSString *> *candidates=source.isAbsolutePath ? @[source,[directory stringByAppendingPathComponent:source.lastPathComponent]] : @[[directory stringByAppendingPathComponent:source],[directory stringByAppendingPathComponent:source.lastPathComponent]];
		if(!path || ![NSFileManager.defaultManager fileExistsAtPath:path]) { path=nil; for(NSString *candidate in candidates) { BOOL folder=NO; if([NSFileManager.defaultManager fileExistsAtPath:candidate isDirectory:&folder] && !folder) { path=candidate; break; } } }
		if(!path && mHost.mbAllowFilePanels) {
			NSOpenPanel *panel=NSOpenPanel.openPanel; panel.title=[@"Locate source: " stringByAppendingString:source.lastPathComponent]; panel.directoryURL=[NSURL fileURLWithPath:directory]; panel.canChooseDirectories=NO; panel.allowsMultipleSelection=NO;
			if([panel runModal]==NSModalResponseOK) { path=panel.URL.path; mSourceOverrides[key]=path.UTF8String ?: ""; }
		}
		if(!path) return false;
		NSData *bytes=[NSData dataWithContentsOfFile:path]; if(!bytes) return false;
		NSString *text=[[[NSString alloc] initWithData:bytes encoding:NSUTF8StringEncoding] autorelease]; if(!text) text=[[[NSString alloc] initWithData:bytes encoding:NSISOLatin1StringEncoding] autorelease]; if(!text) return false;
		EnsureWindow(); mSourcePath.stringValue=path; SetText(mSource,text);
		NSUInteger start=0; for(uint32 i=0;i<line && start<text.length;++i) { const auto next=[text rangeOfString:@"\n" options:0 range:NSMakeRange(start,text.length-start)]; start=next.location==NSNotFound ? text.length : NSMaxRange(next); }
		const NSRange ending=[text rangeOfString:@"\n" options:0 range:NSMakeRange(start,text.length-start)]; const NSRange range=NSMakeRange(start,(ending.location==NSNotFound ? text.length : ending.location)-start);
		[mSource.layoutManager removeTemporaryAttribute:NSBackgroundColorAttributeName forCharacterRange:NSMakeRange(0,text.length)];
		if(range.length) [mSource.layoutManager addTemporaryAttribute:NSBackgroundColorAttributeName value:NSColor.selectedTextBackgroundColor forCharacterRange:range];
		[mSource setSelectedRange:range]; [mSource scrollRangeToVisible:range]; [mTabs selectTabViewItemWithIdentifier:@"source"]; [mWindow makeKeyAndOrderFront:nil]; return true;
	}
	void RequestFile(ATDebuggerRequestFileEvent& event) {
		if(!mHost.mbAllowFilePanels) return;
		NSSavePanel *panel=event.mbSave ? NSSavePanel.savePanel : NSOpenPanel.openPanel;
		if([panel runModal]==NSModalResponseOK) event.mPath=Wide(panel.URL.path);
	}
	vdrefptr<IATDebuggerSession> mSession=ATCreateDebuggerSession();
	ATSimulator *mSimulator=nullptr; ATMacDebuggerHostServices mHost;
	bool mRegistered=false,mRefreshing=false,mDirty=true; uint32 mMemoryBase=0;
	std::string mTranscript;
	std::vector<std::string> mHistory; size_t mHistoryCursor=0; std::string mDraft;
	std::map<std::pair<std::wstring,std::wstring>,std::string> mSourceOverrides;
	ATDebuggerMacActions *mActions=nil; NSWindow *mWindow=nil; NSTabView *mTabs=nil; NSPopUpButton *mTargets=nil;
	NSTextField *mCommand=nil,*mPrompt=nil,*mRegisters=nil,*mMemoryAddress=nil,*mSourcePath=nil;
	NSTextView *mConsole=nil,*mDisassembly=nil,*mMemory=nil,*mSource=nil,*mBreakpoints=nil,*mWatches=nil,*mStack=nil;
};

@implementation ATDebuggerMacActions
-(void)action:(id)sender { if(owner) { vdrefptr<ATMacDebuggerImpl> pin(owner); pin->Perform([sender tag]); } }
-(void)command:(id)sender { if(owner) { vdrefptr<ATMacDebuggerImpl> pin(owner); pin->SubmitCommand(); } }
-(void)memory:(id)sender { if(owner) { vdrefptr<ATMacDebuggerImpl> pin(owner); pin->SelectMemory(); } }
-(void)target:(id)sender { if(owner) { vdrefptr<ATMacDebuggerImpl> pin(owner); pin->SelectTarget(); } }
-(BOOL)windowShouldClose:(NSWindow *)window { if(owner) { vdrefptr<ATMacDebuggerImpl> pin(owner); pin->Hide(); } else [window orderOut:nil]; return NO; }
-(BOOL)control:(NSControl *)control textView:(NSTextView *)textView doCommandBySelector:(SEL)selector {
	if(selector==@selector(cancelOperation:) && owner) { vdrefptr<ATMacDebuggerImpl> pin(owner); pin->Break(); return YES; }
	if(selector==@selector(moveUp:) && owner) { vdrefptr<ATMacDebuggerImpl> pin(owner); pin->History(true); return YES; }
	if(selector==@selector(moveDown:) && owner) { vdrefptr<ATMacDebuggerImpl> pin(owner); pin->History(false); return YES; }
	return NO;
}
@end
vdrefptr<ATMacDebugger> ATCreateMacDebugger() { return vdmakerefptr(new ATMacDebuggerImpl); }
