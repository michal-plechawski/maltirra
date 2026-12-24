#import <AppKit/AppKit.h>
#include <uistatus_macos.h>
#include <vd2/system/strutil.h>
#include <algorithm>
#include <utility>

class ATMacStatusWindow;
@interface ATStatusTimerTarget : NSObject { @public ATMacStatusWindow *owner; }
-(void)fire:(NSTimer *)timer;
@end
@interface ATStatusSegments : NSView { @public uint16 segments; }
@end
@interface ATStatusDocument : NSView
@end
@implementation ATStatusDocument
-(BOOL)isFlipped { return YES; }
@end
@implementation ATStatusSegments
-(BOOL)isFlipped { return YES; }
-(void)drawRect:(NSRect)dirty {
	[[NSColor colorWithCalibratedWhite:0.15 alpha:1] setFill]; NSRectFill([self bounds]);
	const NSRect rects[]={{3,1,8,2},{11,3,2,7},{11,12,2,7},{3,20,8,2},{1,12,2,7},{1,3,2,7},{3,10,8,2}};
	for(unsigned digit=0;digit<2;++digit) for(unsigned bit=0;bit<7;++bit) {
		[[NSColor colorWithCalibratedRed:(segments&(1U<<(digit*8+bit))) ? 1 : 0.3 green:0.13 blue:0.08 alpha:1] setFill];
		NSRect rect=rects[bit]; rect.origin.x+=digit*16; NSRectFill(rect);
	}
}
@end

namespace {
NSString *String(const VDStringW& text) { const auto utf8=VDTextWToU8(text); return [NSString stringWithUTF8String:utf8.c_str()]; }
NSColor *Color(uint32 rgb) { return [NSColor colorWithCalibratedRed:double((rgb>>16)&255)/255 green:double((rgb>>8)&255)/255 blue:double(rgb&255)/255 alpha:1]; }
}
class ATMacStatusWindow final : public ATUIStatusWindowMac {
public:
	explicit ATMacStatusWindow(vdfunction<uint32()> clock) : mStatus(std::move(clock)) {}
	ATUIStatusModel& GetStatus() override { return mStatus; }
	void Update() override { vdrefptr<ATMacStatusWindow> pin(this); mStatus.AdvanceFrame(); Refresh(); }
	void Refresh() override {
		if(!IsValid() || !mpScroll) return;
		vdrefptr<ATMacStatusWindow> pin(this);
		NSScrollView *scroll=[mpScroll retain];
		mStatus.Poll(); const auto state=mStatus.GetSnapshot();
		for(unsigned i=0;i<15;++i) {
			const auto& disk=state.disks[i]; VDStringW text;
			if(disk.counterVisible) text.sprintf(L"D%u: %u",i+1,disk.counter); else text.sprintf(L"D%u",i+1);
			Set(mpDisk[i],text,disk.visible,disk.color,0);
			if(!IsValid()) break;
			if(auto *segments=mpSegments[i]) { [segments setHidden:disk.leds<0]; segments->segments=uint16(std::max<sint32>(0,disk.leds)); [segments setNeedsDisplay:YES]; }
			if(!IsValid()) break;
		}
		if(IsValid()) {
			Activity(mpHost,state.host,@"H:"); Activity(mpPCLink,state.pcLink,@"PCL:");
			Set(mpIDE,state.ideText,state.ideVisible,0x91d81d,0);
			Set(mpFlash,VDStringW(L"F"),state.flashVisible,0xd37040,0);
			Set(mpTape,VDStringW(L"C"),state.cassetteActive,0x93e1ff,0);
			Set(mpCassette,state.cassetteText,state.cassetteVisible,0,state.cassetteRecord ? 0xff8040 : 0x93e1ff);
			Set(mpRecording,state.recordingText,state.recordingVisible,0x932f00,0xffffff);
			for(unsigned i=0;i<2;++i) Set(mpCart[i],VDStringW(L" "),state.cartridgeColors[i]>=0,uint32(state.cartridgeColors[i]),0);
			static const uint32 backgrounds[]={0x303850,0x1e00ac,0x0020ac};
			Set(mpMessage,state.message,state.messagePriority>=0,backgrounds[std::max(0,state.messagePriority)],state.messagePriority==1 ? 0x8458ff : 0xffffff);
			for(unsigned i=0;i<10;++i) Set(mpErrors[i],i<state.errors.size() ? state.errors[i].text : VDStringW(),i<state.errors.size(),0x4a0500,0xffc080);
			if(IsValid()) Layout();
		}
		[scroll release];
	}
protected:
	bool OnCreate() override {
		NSView *host=reinterpret_cast<NSView *>(GetClientViewHandle());
		mpScroll=[[NSScrollView alloc] initWithFrame:[host bounds]];
		[mpScroll setAutoresizingMask:NSViewWidthSizable|NSViewHeightSizable]; [mpScroll setHasVerticalScroller:YES];
		mpDocument=[[ATStatusDocument alloc] initWithFrame:[host bounds]]; [mpScroll setDocumentView:mpDocument]; [host addSubview:mpScroll];
		for(unsigned i=0;i<15;++i) { mpDisk[i]=Label([NSString stringWithFormat:@"altirra.disk.%u",i]); mpSegments[i]=[[ATStatusSegments alloc] initWithFrame:NSMakeRect(0,0,32,24)]; [mpSegments[i] setIdentifier:[NSString stringWithFormat:@"altirra.segments.%u",i]]; [mpDocument addSubview:mpSegments[i]]; [mpSegments[i] release]; }
		mpHost=Label(@"altirra.host"); mpPCLink=Label(@"altirra.pclink"); mpIDE=Label(@"altirra.ide"); mpFlash=Label(@"altirra.flash"); mpTape=Label(@"altirra.tape"); mpCassette=Label(@"altirra.cassette"); mpRecording=Label(@"altirra.recording");
		for(unsigned i=0;i<2;++i) mpCart[i]=Label([NSString stringWithFormat:@"altirra.cartridge.%u",i]);
		mpMessage=Label(@"altirra.message"); for(unsigned i=0;i<10;++i) mpErrors[i]=Label([NSString stringWithFormat:@"altirra.error.%u",i]);
		mpTarget=[[ATStatusTimerTarget alloc] init]; mpTarget->owner=this;
		mpTimer=[[NSTimer scheduledTimerWithTimeInterval:0.05 target:mpTarget selector:@selector(fire:) userInfo:nil repeats:YES] retain];
		Refresh(); return true;
	}
	void OnDestroy() override {
		if(mpTarget) mpTarget->owner=nullptr;
		[mpTimer invalidate]; [mpTimer release]; mpTimer=nil; [mpTarget release]; mpTarget=nil;
		[mpScroll removeFromSuperview]; [mpScroll release]; mpScroll=nil; [mpDocument release]; mpDocument=nil;
		for(auto& p:mpDisk) p=nil; for(auto& p:mpSegments) p=nil; for(auto& p:mpCart) p=nil; for(auto& p:mpErrors) p=nil;
		mpHost=mpPCLink=mpIDE=mpFlash=mpTape=mpCassette=mpRecording=mpMessage=nil;
	}
	void OnSize() override { if(mpDocument) Layout(); }
private:
	NSTextField *Label(NSString *identifier) {
		NSTextField *label=[[NSTextField alloc] initWithFrame:NSMakeRect(0,0,1,24)];
		[label setIdentifier:identifier]; [label setEditable:NO]; [label setSelectable:YES]; [label setBezeled:NO]; [label setDrawsBackground:YES];
		[label setFont:[NSFont monospacedSystemFontOfSize:12 weight:NSFontWeightRegular]];
		[label setHidden:YES]; [mpDocument addSubview:label]; [label release]; return label;
	}
	void Set(NSTextField *label,const VDStringW& text,bool visible,uint32 background,uint32 foreground) {
		if(!IsValid() || !label) return;
		[label setStringValue:String(text)]; if(!IsValid()) return;
		[label setBackgroundColor:Color(background)]; [label setTextColor:Color(foreground)]; [label setHidden:!visible];
	}
	void Activity(NSTextField *label,const ATUIStatusSnapshot::Activity& state,NSString *prefix) {
		if(!IsValid() || !label) return;
		NSMutableAttributedString *text=[[[NSMutableAttributedString alloc] initWithString:[prefix stringByAppendingString:@"RW"] attributes:@{NSFontAttributeName:[label font],NSForegroundColorAttributeName:Color(0)}] autorelease];
		const uint32 colors[]={0x007920,0,0xffffff};
		[text addAttribute:NSForegroundColorAttributeName value:Color(colors[state.read]) range:NSMakeRange([prefix length],1)];
		[text addAttribute:NSForegroundColorAttributeName value:Color(colors[state.write]) range:NSMakeRange([prefix length]+1,1)];
		[label setAttributedStringValue:text]; [label setBackgroundColor:Color(0x007920)]; [label setHidden:!state.visible];
	}
	void Layout() {
		if(!IsValid() || !mpDocument) return;
		const CGFloat width=std::max<CGFloat>(160,[mpScroll contentSize].width); CGFloat x=8,y=8;
		auto place=[&](NSView *view) { if(!view || [view isHidden]) return; CGFloat w=32;
			if([view isKindOfClass:[NSTextField class]]) { [(NSTextField *)view sizeToFit]; w=std::max<CGFloat>(24,[view frame].size.width+8); }
			w=std::min(w,width-16); if(x+w>width-8) { x=8; y+=30; }
			[view setFrame:NSMakeRect(x,y,w,24)]; x+=w+6;
		};
		for(unsigned i=0;i<15;++i) { place(mpDisk[i]); place(mpSegments[i]); }
		for(auto *view:{mpHost,mpPCLink,mpIDE,mpFlash,mpTape,mpCassette,mpRecording,mpCart[0],mpCart[1]}) place(view);
		x=8; y+=30; place(mpMessage); for(auto *error:mpErrors) if(![error isHidden]) { x=8; y+=30; place(error); }
		const CGFloat height=std::max<CGFloat>(y+38,[mpScroll contentSize].height); [mpDocument setFrameSize:NSMakeSize(width,height)];
	}
	ATUIStatusModel mStatus;
	NSScrollView *mpScroll=nil;
	NSView *mpDocument=nil;
	std::array<NSTextField *,15> mpDisk {};
	std::array<ATStatusSegments *,15> mpSegments {};
	std::array<NSTextField *,2> mpCart {};
	std::array<NSTextField *,10> mpErrors {};
	NSTextField *mpHost=nil,*mpPCLink=nil,*mpIDE=nil,*mpFlash=nil,*mpTape=nil,*mpCassette=nil,*mpRecording=nil,*mpMessage=nil;
	ATStatusTimerTarget *mpTarget=nil;
	NSTimer *mpTimer=nil;
};
@implementation ATStatusTimerTarget
-(void)fire:(NSTimer *)timer { if(owner) owner->Refresh(); }
@end
vdrefptr<ATUIStatusWindowMac> ATCreateStatusWindowMac(vdfunction<uint32()> clock) { return vdrefptr<ATUIStatusWindowMac>(new ATMacStatusWindow(std::move(clock))); }
