// Native AppKit presentation of the shared machine. GPL v2 or later.
#import <AppKit/AppKit.h>
#include <uirender_macos.h>
#include <uipresentation.h>
#include <vd2/system/error.h>
#include <vd2/system/strutil.h>
#include <at/atcore/notifylist.h>
#include <algorithm>
#include <array>
#include <cmath>

class ATMacRenderer;
@interface ATHUDRoot : NSView
@end
@implementation ATHUDRoot
-(BOOL)isFlipped { return YES; }
-(NSView *)hitTest:(NSPoint)point { NSView *hit=[super hitTest:point]; return hit==self ? nil : hit; }
@end
@interface ATHUDPad : NSView
@end
@interface ATHUDLabel : NSTextField
@end
@implementation ATHUDLabel
-(NSView *)hitTest:(NSPoint)point { return self.isSelectable ? [super hitTest:point] : nil; }
@end
@implementation ATHUDPad
-(void)drawRect:(NSRect)dirty { [[NSColor colorWithCalibratedWhite:0.6 alpha:0.25] setFill]; [[NSBezierPath bezierPathWithRoundedRect:self.bounds xRadius:8 yRadius:8] fill]; }
-(NSView *)hitTest:(NSPoint)point { return nil; }
@end
@interface ATHUDActions : NSObject<NSWindowDelegate> { @public ATMacRenderer *owner; }
-(void)changeLayout:(id)sender;
-(void)resetLayout:(id)sender;
@end

namespace {
NSString *Text(const VDStringW& text) { const auto utf8=VDTextWToU8(text); return [NSString stringWithUTF8String:utf8.c_str()]; }
bool HasStatus(const ATUIStatusSnapshot& s) {
	return s.messagePriority>=0 || !s.errors.empty() || s.host.visible || s.pcLink.visible || s.ideVisible || s.flashVisible
		|| s.cassetteActive || s.cassetteVisible || s.recordingVisible || s.cartridgeColors[0]>=0 || s.cartridgeColors[1]>=0
		|| std::any_of(s.disks.begin(),s.disks.end(),[](const auto& disk) { return disk.visible; });
}
}
class ATMacRenderer final : public vdrefcounted<ATUIRendererMac> {
public:
	~ATMacRenderer() override { Detach(false); }
	void Attach(VDGUIHandle handle,bool persist) override {
		vdrefptr<ATMacRenderer> pin(this); Detach(); if(!handle) return;
		mbPersist=persist;
		if(persist) {
			NSUserDefaults *d=NSUserDefaults.standardUserDefaults;
			if([d objectForKey:@"Altirra.HUD.StatusHeight"]) mStatusHeight=std::clamp(int([d integerForKey:@"Altirra.HUD.StatusHeight"]),40,180);
			if([d objectForKey:@"Altirra.HUD.PadWidth"]) mPadWidth=std::clamp(int([d integerForKey:@"Altirra.HUD.PadWidth"]),100,500);
		}
		mpParent=[reinterpret_cast<NSView *>(handle) retain];
		mpRoot=[[ATHUDRoot alloc] initWithFrame:mpParent.bounds]; mpRoot.identifier=@"altirra.hud";
		[mpRoot setAutoresizingMask:NSViewWidthSizable|NSViewHeightSizable]; [mpParent addSubview:mpRoot];
		for(unsigned i=0;i<8;++i) mpWatch[i]=Label([NSString stringWithFormat:@"altirra.watch.%u",i]);
		mpInfo=Label(@"altirra.info"); mpPending=Label(@"altirra.pending"); mpFPS=Label(@"altirra.fps"); mpTrace=Label(@"altirra.trace"); mpPaused=Label(@"altirra.paused");
		mpPad=[[ATHUDPad alloc] initWithFrame:NSZeroRect]; mpPad.identifier=@"altirra.pad"; [mpRoot addSubview:mpPad]; [mpPad release];
		if(!mStatus->CreateChild(reinterpret_cast<VDGUIHandle>(mpRoot),81,0,0,1,1,false)) { Detach(); throw MyError("Cannot attach native status indicators."); }
		Relayout(int(mpRoot.bounds.size.width),int(mpRoot.bounds.size.height));
	}
	void Destroy() override { vdrefptr<ATMacRenderer> pin(this); Detach(); }
	VDGUIHandle GetView() const override { return reinterpret_cast<VDGUIHandle>(mpRoot); }
	ATUIStatusWindowMac& GetStatusWindow() override { return *mStatus; }
	ATUIAudioWindowMac& GetAudioWindow() override { return *mAudio; }
	bool IsVisible() const override { return mbVisible; }
	void SetVisible(bool v) override { mbVisible=v; Refresh(); if(mAudio->IsValid()) mAudio->SetVisible(v && mbAudioWanted); }
	void SetCyclesPerSecond(double v) override { mAudio->SetCyclesPerSecond(v); }
	void SetLedStatus(uint8 v) override { mLEDs=v; }
	void SetHeldButtonStatus(uint8 v) override { mHeld=v; }
	void SetPendingHoldMode(bool v) override { mbHold=v; }
	void SetPendingHeldKey(int v) override { mKey=v; }
	void SetPendingHeldButtons(uint8 v) override { mPending=v; }
	void ClearWatchedValue(int i) override { if(i>=0 && i<8) mWatches[i].clear(); }
	void SetWatchedValue(int i,uint32 v,WatchFormat f) override { if(i>=0 && i<8) mWatches[i]=ATUIFormatWatchValue(v,f); }
	void SetTracingSize(sint64 v) override { mTrace=ATUIFormatTraceSize(v); }
	void SetAudioStatus(const ATUIAudioStatus *v) override { mAudio->SetAudioStatus(v); }
	void SetAudioMonitor(bool second,ATAudioMonitor *v) override { mAudio->SetAudioMonitor(second,v); }
	void SetAudioDisplayEnabled(bool second,bool v) override { mAudio->SetAudioDisplayEnabled(second,v); }
	void SetAudioScopeEnabled(bool v) override { mAudio->SetAudioScopeEnabled(v); }
	void SetSlightSID(ATSlightSIDEmulator *v) override { mAudio->SetSlightSID(v); }
	vdrect32 GetPadArea() const override { return mbPad && mbVisible ? mPadArea : vdrect32(); }
	void SetPadInputEnabled(bool v) override { mbPad=v; Refresh(); }
	void SetFpsIndicator(float v) override { mFPS=ATUIFormatFPS(v); }
	void SetMessage(StatusPriority p,const wchar_t *v) override { Status().SetMessage(p,v); }
	void ClearMessage(StatusPriority p) override { Status().ClearMessage(p); }
	void SetHoverTip(int x,int y,const wchar_t *v) override {
		if(!mpRoot) return;
		[mpRoot removeAllToolTips];
		[mpTooltip release]; mpTooltip=nil;
		if(v && *v) { mpTooltip=[Text(VDStringW(v)) copy]; [mpRoot addToolTipRect:NSMakeRect(x-2,y-2,20,20) owner:mpTooltip userData:nullptr]; }
	}
	void SetPaused(bool v) override { mbPaused=v; }
	void SetUIManager(ATUIManager *manager) override {
		if(manager) throw MyError("An AppKit renderer attaches to a native view, not an ATUIManager.");
		Destroy();
	}
	void Relayout(int w,int h) override {
		if(!mpRoot) return;
		[mpRoot setFrame:NSMakeRect(0,0,std::max(0,w),std::max(0,h))]; Refresh();
	}
	void Update() override { vdrefptr<ATMacRenderer> pin(this); mStatus->Update(); mAudio->Update(); Refresh(); }
	sint32 GetIndicatorSafeHeight() const override { return mSafeHeight; }
	void AddIndicatorSafeHeightChangedHandler(const vdfunction<void()> *fn) override { mHeightChanged.Add(fn); }
	void RemoveIndicatorSafeHeightChangedHandler(const vdfunction<void()> *fn) override { mHeightChanged.Remove(fn); }
	void ShowAudioWindow(bool visible) override {
		mbAudioWanted=visible;
		if(visible && !mAudio->IsValid() && !mAudio->CreateWindow({120,100,940,850},L"Altirra Audio",false)) throw MyError("Cannot create audio monitor window.");
		if(mAudio->IsValid()) { mAudio->SetVisible(visible && mbVisible); if(visible) mAudio->Activate(); }
	}
	void Refresh() override {
		if(!mpRoot || mbRefreshing) return;
		vdrefptr<ATMacRenderer> pin(this); mbRefreshing=true;
		struct Guard { bool& flag; NSView *view; ~Guard() { [view release]; flag=false; } } guard{mbRefreshing,[mpRoot retain]};
		mStatus->Refresh(); if(!mpRoot) return;
		[mpRoot setHidden:!mbVisible];
		const int w=std::max(0,int(mpRoot.bounds.size.width)),h=std::max(0,int(mpRoot.bounds.size.height));
		const int height=mbVisible && (mbCustomizing || HasStatus(Status().GetSnapshot())) ? std::min(mStatusHeight,h/2) : 0;
		mStatus->SetVisible(height>0); mStatus->SetArea({0,h-height,w,h});
		for(unsigned i=0;i<8 && mpRoot;++i) Set(mpWatch[i],mWatches[i],NSMakeRect(8,66+i*22,120,21));
		VDStringW info;
		if(mLEDs&1) info+=L"L1 "; if(mLEDs&2) info+=L"L2 ";
		if(mHeld&1) info+=L"START "; if(mHeld&2) info+=L"SELECT "; if(mHeld&4) info+=L"OPTION";
		Set(mpInfo,info,NSMakeRect(8,8,300,21));
		Set(mpPending,ATUIFormatPendingHeldInput(mbHold,mKey,mPending),NSMakeRect(8,32,std::max(0,w-16),21));
		Set(mpFPS,mFPS,NSMakeRect(std::max(0,w-160),8,152,21)); Set(mpTrace,mTrace,NSMakeRect(std::max(0,w-180),32,172,21));
		Set(mpPaused,mbPaused ? VDStringW(L"Paused") : VDStringW(),NSMakeRect(std::max(0,w/2-50),8,100,21));
		if(!mpRoot) return;
		const int pw=std::max(0,std::min(mPadWidth,w-16)),ph=std::max(0,std::min(pw/2,h-80-height));
		mPadArea={w-pw-8,h-height-ph-8,w-8,h-height-8};
		[mpPad setFrame:NSMakeRect(mPadArea.left,mPadArea.top,pw,ph)]; [mpPad setHidden:!mbPad];
		if(mSafeHeight!=height) { mSafeHeight=height; NotifyHeight(); }
	}
	void BeginCustomization() override {
		if(!mpRoot) throw MyError("Attach the native renderer before customizing it.");
		vdrefptr<ATMacRenderer> pin(this);
		if(!mpPanel) {
			mpActions=[[ATHUDActions alloc] init]; mpActions->owner=this;
			mpPanel=[[NSPanel alloc] initWithContentRect:NSMakeRect(160,160,360,170) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO];
			mpPanel.title=@"Indicator layout"; mpPanel.releasedWhenClosed=NO; mpPanel.delegate=mpActions;
			NSView *content=mpPanel.contentView;
			NSTextField *label=[NSTextField labelWithString:@"Status area height"]; label.frame=NSMakeRect(16,123,220,22); [content addSubview:label];
			mpHeight=[NSSlider sliderWithValue:mStatusHeight minValue:40 maxValue:180 target:mpActions action:@selector(changeLayout:)]; mpHeight.identifier=@"altirra.custom.statusHeight"; mpHeight.frame=NSMakeRect(16,90,328,24); [content addSubview:mpHeight];
			mpPadWidth=[NSSlider sliderWithValue:mPadWidth minValue:100 maxValue:500 target:mpActions action:@selector(changeLayout:)]; mpPadWidth.identifier=@"altirra.custom.padWidth"; mpPadWidth.frame=NSMakeRect(16,52,328,24); [content addSubview:mpPadWidth];
			NSButton *reset=[NSButton buttonWithTitle:@"Reset layout" target:mpActions action:@selector(resetLayout:)]; reset.frame=NSMakeRect(220,12,124,30); [content addSubview:reset];
		}
		[mpPadWidth setHidden:!mbPad]; mbCustomizing=true; Refresh(); [mpPanel makeKeyAndOrderFront:nil];
	}
	void ChangeLayout() {
		mStatusHeight=std::clamp(int(mpHeight.doubleValue),40,180); mPadWidth=std::clamp(int(mpPadWidth.doubleValue),100,500);
		if(mbPersist) { [NSUserDefaults.standardUserDefaults setInteger:mStatusHeight forKey:@"Altirra.HUD.StatusHeight"]; [NSUserDefaults.standardUserDefaults setInteger:mPadWidth forKey:@"Altirra.HUD.PadWidth"]; }
		Refresh();
	}
	void ResetLayout() { mpHeight.doubleValue=80; mpPadWidth.doubleValue=240; ChangeLayout(); }
	void EndCustomization() { mbCustomizing=false; Refresh(); }
	void SetStatusFlags(uint32 v) override { Status().SetStatusFlags(v); }
	void ResetStatusFlags(uint32 v,uint32 hold) override { Status().ResetStatusFlags(v,hold); }
	void PulseStatusFlags(uint32 v) override { Status().PulseStatusFlags(v); }
	void SetStatusCounter(uint32 i,uint32 v) override { Status().SetStatusCounter(i,v); }
	void SetDiskLEDState(uint32 i,sint32 v) override { Status().SetDiskLEDState(i,v); }
	void SetDiskMotorActivity(uint32 i,bool v) override { Status().SetDiskMotorActivity(i,v); }
	void SetDiskErrorState(uint32 i,bool v) override { Status().SetDiskErrorState(i,v); }
	void SetHActivity(bool v) override { Status().SetHActivity(v); }
	void SetIDEActivity(bool v,uint32 lba) override { Status().SetIDEActivity(v,lba); }
	void SetPCLinkActivity(bool v) override { Status().SetPCLinkActivity(v); }
	void SetFlashWriteActivity() override { Status().SetFlashWriteActivity(); }
	void SetCartridgeActivity(sint32 a,sint32 b) override { Status().SetCartridgeActivity(a,b); }
	void SetCassetteIndicatorVisible(bool v) override { Status().SetCassetteIndicatorVisible(v); }
	void SetCassettePosition(float p,float l,bool r,bool f) override { Status().SetCassettePosition(p,l,r,f); }
	void SetRecordingPosition() override { Status().SetRecordingPosition(); }
	void SetRecordingPositionPaused() override { Status().SetRecordingPositionPaused(); }
	void SetRecordingPosition(float t,sint64 bytes,bool p) override { Status().SetRecordingPosition(t,bytes,p); }
	void SetModemConnection(const char *v) override { Status().SetModemConnection(v); }
	void SetStatusMessage(const wchar_t *v) override { Status().SetStatusMessage(v); }
	uint32 AllocateErrorSourceId() override { return Status().AllocateErrorSourceId(); }
	void ClearErrors(uint32 v) override { Status().ClearErrors(v); }
	void ReportError(uint32 i,const wchar_t *v) override { Status().ReportError(i,v); }
private:
	ATUIStatusModel& Status() { return mStatus->GetStatus(); }
	void NotifyHeight() { mHeightChanged.NotifyAll([](const auto *fn) { (*fn)(); }); }
	void Detach(bool notify=true) {
		if(mpActions) mpActions->owner=nullptr;
		mpPanel.delegate=nil; [mpPanel close]; [mpPanel release]; mpPanel=nil; [mpActions release]; mpActions=nil; mpHeight=mpPadWidth=nil;
		mStatus->Destroy(); mAudio->Destroy();
		[mpRoot removeAllToolTips]; [mpTooltip release]; mpTooltip=nil;
		[mpRoot removeFromSuperview]; [mpRoot release]; mpRoot=nil; [mpParent release]; mpParent=nil;
		for(auto& p:mpWatch) p=nil; mpInfo=mpPending=mpFPS=mpTrace=mpPaused=nil; mpPad=nil; mbCustomizing=false;
		mPadArea={}; if(mSafeHeight) { mSafeHeight=0; if(notify) NotifyHeight(); }
	}
	NSTextField *Label(NSString *identifier) {
		NSTextField *label=[[ATHUDLabel alloc] initWithFrame:NSZeroRect]; label.identifier=identifier;
		[label setEditable:NO]; [label setSelectable:[identifier hasPrefix:@"altirra.watch."]]; [label setBezeled:NO]; [label setDrawsBackground:YES];
		[label setBackgroundColor:[NSColor.windowBackgroundColor colorWithAlphaComponent:0.9]]; [label setFont:[NSFont monospacedSystemFontOfSize:12 weight:NSFontWeightRegular]];
		[mpRoot addSubview:label]; [label release]; return label;
	}
	void Set(NSTextField *label,const VDStringW& text,NSRect frame) {
		if(!mpRoot || !label) return;
		[label setStringValue:Text(text)]; if(!mpRoot) return;
		[label setFrame:frame]; [label setHidden:text.empty()];
	}
	vdrefptr<ATUIStatusWindowMac> mStatus=ATCreateStatusWindowMac();
	vdrefptr<ATUIAudioWindowMac> mAudio=ATCreateAudioWindowMac();
	ATNotifyList<const vdfunction<void()> *> mHeightChanged;
	std::array<VDStringW,8> mWatches;
	VDStringW mFPS,mTrace;
	bool mbVisible=true,mbPaused=false,mbPad=false,mbHold=false,mbRefreshing=false,mbAudioWanted=false,mbPersist=true,mbCustomizing=false;
	uint8 mLEDs=0,mHeld=0,mPending=0;
	int mKey=-1,mSafeHeight=0,mStatusHeight=80,mPadWidth=240;
	vdrect32 mPadArea {};
	NSView *mpParent=nil,*mpRoot=nil,*mpPad=nil;
	NSTextField *mpWatch[8] {},*mpInfo=nil,*mpPending=nil,*mpFPS=nil,*mpTrace=nil,*mpPaused=nil;
	NSPanel *mpPanel=nil; ATHUDActions *mpActions=nil; NSSlider *mpHeight=nil,*mpPadWidth=nil;
	NSString *mpTooltip=nil;
};
@implementation ATHUDActions
-(void)changeLayout:(id)sender { if(owner) { vdrefptr<ATMacRenderer> pin(owner); pin->ChangeLayout(); } }
-(void)resetLayout:(id)sender { if(owner) { vdrefptr<ATMacRenderer> pin(owner); pin->ResetLayout(); } }
-(void)windowWillClose:(NSNotification *)notification { if(owner) { vdrefptr<ATMacRenderer> pin(owner); pin->EndCustomization(); } }
@end
vdrefptr<ATUIRendererMac> ATCreateUIRendererMac() { return vdmakerefptr(new ATMacRenderer); }
void ATCreateUIRenderer(IATUIRenderer **out) { *out=ATCreateUIRendererMac().release(); }
