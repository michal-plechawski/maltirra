// Native AppKit presentation of the shared production audio-monitor models.
#import <AppKit/AppKit.h>
#include <uiaudio_macos.h>
#include <at/ataudio/audiooutput.h>
#include <vd2/system/strutil.h>
#include <algorithm>
#include <cmath>

class ATMacAudioWindow;
@interface ATMacAudioActions : NSObject { @public ATMacAudioWindow *owner; }
-(void)rateDown:(id)sender;
-(void)rateUp:(id)sender;
@end
@interface ATMacAudioDocument : NSView
@end
@implementation ATMacAudioDocument
-(BOOL)isFlipped { return YES; }
@end
@interface ATMacAudioWave : NSView {
@public
	std::vector<ATUIAudioPoint> points[2];
	BOOL grid;
}
@end
@implementation ATMacAudioWave
-(BOOL)isFlipped { return YES; }
-(void)drawRect:(NSRect)dirty {
	[[NSColor colorWithCalibratedWhite:0.08 alpha:1] setFill]; NSRectFill(self.bounds);
	if(grid) {
		[[NSColor colorWithCalibratedWhite:0.5 alpha:0.5] setStroke];
		NSBezierPath *path=[NSBezierPath bezierPath];
		for(int i=1;i<10;++i) {
			CGFloat x=std::floor((self.bounds.size.width*i+5)/10)+0.5;
			[path moveToPoint:NSMakePoint(x,0)]; [path lineToPoint:NSMakePoint(x,self.bounds.size.height)];
		}
		CGFloat y=std::floor((self.bounds.size.height-1)/2)+0.5;
		[path moveToPoint:NSMakePoint(0,y)]; [path lineToPoint:NSMakePoint(self.bounds.size.width,y)]; [path stroke];
	}
	for(unsigned channel=0;channel<2;++channel) {
		const auto& trace=points[channel];
		if(trace.size()<2) continue;
		[[NSColor colorWithCalibratedRed:channel ? 0 : 1 green:channel ? 138.0/255 : 0 blue:0 alpha:1] setStroke];
		NSBezierPath *path=[NSBezierPath bezierPath];
		[path moveToPoint:NSMakePoint(trace[0].x,trace[0].y)];
		for(size_t i=1;i<trace.size();++i) [path lineToPoint:NSMakePoint(trace[i].x,trace[i].y)];
		[path stroke];
	}
}
@end

namespace {
NSString *Text(const VDStringW& text) {
	const auto utf8=VDTextWToU8(text);
	return [NSString stringWithUTF8String:utf8.c_str()];
}
}
class ATMacAudioWindow final : public ATUIAudioWindowMac {
public:
	void SetAudioMonitor(bool secondary,ATAudioMonitor *monitor) override {
		if(mpMonitors[secondary]==monitor) return;
		mpMonitors[secondary]=monitor; mPokey[secondary]={};
		mScope.SetAudioMonitor(secondary,IsValid() && mbScopeEnabled ? monitor : nullptr);
		Refresh();
	}
	void SetCyclesPerSecond(double rate) override { mCyclesPerSecond=rate; }
	void SetAudioStatus(const ATUIAudioStatus *status) override {
		mbHasStatus=status!=nullptr; if(status) mStatus=*status; Refresh();
	}
	void SetSlightSID(ATSlightSIDEmulator *sid) override {
		if(mpSID==sid) return;
		mpSID=sid; mSID={}; Refresh();
	}
	void SetAudioDisplayEnabled(bool secondary,bool enabled) override { mbDisplay[secondary]=enabled; Refresh(); }
	void SetAudioScopeEnabled(bool enabled) override {
		mbScopeEnabled=enabled;
		if(enabled && IsValid()) BindScope(); else mScope.Stop();
		Refresh();
	}
	void AdjustScopeRate(int delta) override { mScope.AdjustRate(delta); Refresh(); }
	void Update() override {
		if(!IsValid()) return;
		vdrefptr<ATMacAudioWindow> pin(this);
		for(unsigned i=0;i<2;++i) mPokey[i]=ATUICapturePokeyView(mpMonitors[i],mCyclesPerSecond);
		mSID=ATUICaptureSIDView(mpSID);
		if(mbScopeEnabled) mScope.Update();
		Refresh();
	}
	ATUIAudioScopeModel& GetScope() override { return mScope; }
	void Refresh() override {
		if(!IsValid() || !mpDocument || mbRefreshing) return;
		vdrefptr<ATMacAudioWindow> pin(this);
		mbRefreshing=true;
		NSView *document=[mpDocument retain];
		Layout();
		// Native observers may close this window or change bindings while text
		// is updated. Retain the document and paint stable, owned snapshots.
		const auto pokey=mPokey; const auto sid=mSID;
		const auto waveforms=mScope.GetWaveforms();
		const auto rateLabel=mScope.GetRateLabel();
		const float samplesPerView=mScope.GetSamplesPerView();
		const uint32 sampleScale=mScope.GetSampleScale();
		for(unsigned unit=0;unit<2 && IsValid();++unit) {
			const bool isSID=unit==0 && mpSID;
			[mpHeading[unit] setHidden:!mbDisplay[unit]];
			[mpHeading[unit] setStringValue:isSID ? @"SlightSID" : unit ? @"Secondary POKEY" : @"Primary POKEY"];
			for(unsigned ch=0;ch<4 && IsValid();++ch) {
				const bool visible=mbDisplay[unit] && (isSID ? sid.attached && ch<3 : pokey[unit].attached);
				[mpFrequency[unit][ch] setHidden:!visible]; [mpDetails[unit][ch] setHidden:!visible]; [mpLevel[unit][ch] setHidden:!visible];
				[mpWave[unit][ch] setHidden:!visible || isSID];
				if(!visible) continue;
				VDStringW detail;
				if(isSID) {
					const auto& channel=sid.channels[ch];
					detail.sprintf(L"$%ls  note %ls  %ls  duty %ls  ADSR %ls [%lc]",
						channel.rawFrequency.c_str(),channel.note.c_str(),channel.modes.c_str(),channel.duty.c_str(),channel.adsr.c_str(),channel.envelopeStage);
					if(!Set(mpFrequency[unit][ch],channel.frequencyText,channel.enabled)) break;
					[mpLevel[unit][ch] setDoubleValue:channel.envelope];
					[mpLevel[unit][ch] setToolTip:Text(VDStringW().sprintf(L"Sustain %.0f%%",channel.sustain*100))];
				} else {
					const auto& channel=pokey[unit].channels[ch];
					detail.sprintf(L"%ls  %ls  %ls  volume %u",channel.clock.c_str(),channel.highPass ? L"H" : L" ",channel.mode.c_str(),unsigned(channel.volume));
					if(!Set(mpFrequency[unit][ch],channel.frequencyText,channel.enabled)) break;
					[mpLevel[unit][ch] setDoubleValue:double(channel.volume)/15];
					auto *wave=mpWave[unit][ch];
					wave->points[0]=ATUIPokeyWaveformPoints(channel,0,1,int(wave.bounds.size.width),std::max(1,int(wave.bounds.size.height)-2));
					[wave setNeedsDisplay:YES];
				}
				if(!Set(mpDetails[unit][ch],detail,true)) break;
			}
		}
		if(IsValid()) {
			[mpFilter setHidden:!mbDisplay[0] || !sid.attached];
			Set(mpFilter,sid.filter,true);
			for(unsigned line=0;line<8 && IsValid();++line) {
				[mpStatus[line] setHidden:!mbHasStatus];
				if(mbHasStatus) Set(mpStatus[line],ATUIFormatAudioStatusLine(line,mStatus),true);
			}
		}
		if(IsValid()) {
			[mpScopeView setHidden:!mbScopeEnabled]; [mpRate setHidden:!mbScopeEnabled];
			[mpMinus setHidden:!mbScopeEnabled]; [mpPlus setHidden:!mbScopeEnabled];
			for(unsigned unit=0;unit<2;++unit)
				mpScopeView->points[unit]=ATUIAudioScopePoints(waveforms[unit],int(mpScopeView.bounds.size.width),int(mpScopeView.bounds.size.height),samplesPerView,sampleScale);
			[mpScopeView setNeedsDisplay:YES];
			Set(mpRate,rateLabel,true);
		}
		[document release]; mbRefreshing=false;
	}
protected:
	bool OnCreate() override {
		NSView *host=reinterpret_cast<NSView *>(GetClientViewHandle());
		mpScroll=[[NSScrollView alloc] initWithFrame:host.bounds];
		[mpScroll setAutoresizingMask:NSViewWidthSizable|NSViewHeightSizable]; [mpScroll setHasVerticalScroller:YES]; [mpScroll setHasHorizontalScroller:YES];
		mpDocument=[[ATMacAudioDocument alloc] initWithFrame:host.bounds]; [mpScroll setDocumentView:mpDocument]; [host addSubview:mpScroll];
		for(unsigned unit=0;unit<2;++unit) {
			mpHeading[unit]=Label([NSString stringWithFormat:@"altirra.audio.heading.%u",unit]);
			for(unsigned ch=0;ch<4;++ch) {
				mpFrequency[unit][ch]=Label([NSString stringWithFormat:@"altirra.audio.%u.frequency.%u",unit,ch]);
				mpDetails[unit][ch]=Label([NSString stringWithFormat:@"altirra.audio.%u.details.%u",unit,ch]);
				NSLevelIndicator *level=[[NSLevelIndicator alloc] initWithFrame:NSZeroRect];
				level.identifier=[NSString stringWithFormat:@"altirra.audio.%u.level.%u",unit,ch];
				[level setLevelIndicatorStyle:NSLevelIndicatorStyleContinuousCapacity]; [level setMinValue:0]; [level setMaxValue:1]; [level setWarningValue:2]; [level setCriticalValue:2];
				[mpDocument addSubview:level]; mpLevel[unit][ch]=level; [level release];
				ATMacAudioWave *wave=[[ATMacAudioWave alloc] initWithFrame:NSZeroRect]; wave.identifier=[NSString stringWithFormat:@"altirra.audio.%u.wave.%u",unit,ch];
				[mpDocument addSubview:wave]; mpWave[unit][ch]=wave; [wave release];
			}
		}
		mpFilter=Label(@"altirra.audio.sid.filter");
		for(unsigned line=0;line<8;++line) mpStatus[line]=Label([NSString stringWithFormat:@"altirra.audio.status.%u",line]);
		mpRate=Label(@"altirra.audio.scope.rate");
		mpActions=[[ATMacAudioActions alloc] init]; mpActions->owner=this;
		mpMinus=[NSButton buttonWithTitle:@"<" target:mpActions action:@selector(rateDown:)];
		mpPlus=[NSButton buttonWithTitle:@">" target:mpActions action:@selector(rateUp:)];
		mpMinus.identifier=@"altirra.audio.scope.minus"; mpPlus.identifier=@"altirra.audio.scope.plus";
		[mpDocument addSubview:mpMinus]; [mpDocument addSubview:mpPlus];
		mpScopeView=[[ATMacAudioWave alloc] initWithFrame:NSZeroRect]; mpScopeView->grid=YES; mpScopeView.identifier=@"altirra.audio.scope.wave";
		[mpDocument addSubview:mpScopeView]; [mpScopeView release];
		Layout(); if(mbScopeEnabled) BindScope(); Refresh(); return true;
	}
	void OnDestroy() override {
		mScope.Stop();
		if(mpActions) mpActions->owner=nullptr;
		[mpMinus setTarget:nil]; [mpPlus setTarget:nil];
		[mpActions release]; mpActions=nil;
		[mpScroll removeFromSuperview]; [mpScroll release]; mpScroll=nil; [mpDocument release]; mpDocument=nil;
		for(auto& p:mpHeading) p=nil;
		for(auto& row:mpFrequency) for(auto& p:row) p=nil;
		for(auto& row:mpDetails) for(auto& p:row) p=nil;
		for(auto& row:mpLevel) for(auto& p:row) p=nil;
		for(auto& row:mpWave) for(auto& p:row) p=nil;
		for(auto& p:mpStatus) p=nil;
		mpScopeView=nil; mpMinus=mpPlus=nil; mpFilter=mpRate=nil;
	}
	void OnSize() override { Layout(); Refresh(); }
private:
	void BindScope() { for(unsigned i=0;i<2;++i) mScope.SetAudioMonitor(i!=0,mpMonitors[i]); }
	NSTextField *Label(NSString *identifier) {
		NSTextField *label=[[NSTextField alloc] initWithFrame:NSZeroRect];
		label.identifier=identifier; [label setEditable:NO]; [label setSelectable:YES]; [label setBezeled:NO]; [label setDrawsBackground:NO];
		[label setFont:[NSFont monospacedSystemFontOfSize:11 weight:NSFontWeightRegular]];
		[mpDocument addSubview:label]; [label release]; return label;
	}
	bool Set(NSTextField *label,const VDStringW& text,bool enabled) {
		if(!IsValid() || !label) return false;
		[label setStringValue:Text(text)];
		if(!IsValid()) return false;
		[label setTextColor:enabled ? NSColor.labelColor : NSColor.secondaryLabelColor];
		return IsValid();
	}
	void Layout() {
		if(!mpDocument || !mpScroll) return;
		const CGFloat width=std::max<CGFloat>(620,mpScroll.contentSize.width);
		CGFloat top=10;
		for(unsigned unit=0;unit<2;++unit) {
			if(!mbDisplay[unit]) continue;
			[mpHeading[unit] setFrame:NSMakeRect(8,top,width-16,20)];
			for(unsigned ch=0;ch<4;++ch) {
				const CGFloat y=top+22+ch*54;
				[mpFrequency[unit][ch] setFrame:NSMakeRect(8,y,112,20)];
				[mpDetails[unit][ch] setFrame:NSMakeRect(126,y,width-134,20)];
				[mpLevel[unit][ch] setFrame:NSMakeRect(8,y+24,110,18)];
				[mpWave[unit][ch] setFrame:NSMakeRect(126,y+24,width-134,24)];
			}
			top+=22+(unit==0 && mpSID ? 3 : 4)*54;
			if(unit==0 && mSID.attached) { [mpFilter setFrame:NSMakeRect(8,top,width-16,20)]; top+=22; }
			top+=10;
		}
		if(mbHasStatus) { for(unsigned line=0;line<8;++line) [mpStatus[line] setFrame:NSMakeRect(8,top+line*19,width-16,18)]; top+=160; }
		[mpMinus setFrame:NSMakeRect(8,top,36,26)]; [mpRate setFrame:NSMakeRect(50,top+3,160,20)]; [mpPlus setFrame:NSMakeRect(212,top,36,26)];
		[mpScopeView setFrame:NSMakeRect(8,top+32,width-16,140)];
		if(mbScopeEnabled) top+=180;
		[mpDocument setFrame:NSMakeRect(0,0,width,top+8)];
		mScope.SetWidth(int(width)-16);
	}
	ATUIAudioScopeModel mScope;
	std::array<ATAudioMonitor *,2> mpMonitors {};
	std::array<ATUIPokeyView,2> mPokey;
	ATSlightSIDEmulator *mpSID=nullptr; ATUISIDView mSID;
	double mCyclesPerSecond=1789772.5;
	bool mbDisplay[2] {}, mbScopeEnabled=false, mbHasStatus=false, mbRefreshing=false;
	ATUIAudioStatus mStatus {};
	NSScrollView *mpScroll=nil; NSView *mpDocument=nil;
	ATMacAudioActions *mpActions=nil; ATMacAudioWave *mpScopeView=nil;
	NSTextField *mpHeading[2] {}, *mpFrequency[2][4] {}, *mpDetails[2][4] {}, *mpStatus[8] {}, *mpFilter=nil, *mpRate=nil;
	NSLevelIndicator *mpLevel[2][4] {}; ATMacAudioWave *mpWave[2][4] {}; NSButton *mpMinus=nil, *mpPlus=nil;
};
@implementation ATMacAudioActions
-(void)rateDown:(id)sender { if(owner) { vdrefptr<ATMacAudioWindow> pin(owner); pin->AdjustScopeRate(-1); } }
-(void)rateUp:(id)sender { if(owner) { vdrefptr<ATMacAudioWindow> pin(owner); pin->AdjustScopeRate(1); } }
@end
vdrefptr<ATUIAudioWindowMac> ATCreateAudioWindowMac() { return vdmakerefptr(new ATMacAudioWindow); }
