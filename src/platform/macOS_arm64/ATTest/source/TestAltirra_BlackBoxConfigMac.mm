#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <devicemanager.h>
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <cstdint>
#include <cwchar>
#include <cstring>

namespace {
bool IsBlackBoxUint32(const ATPropertySet& props, const char *tag, uint32 expected) {
	bool found=false;
	props.EnumProperties([&](const char *name,const ATPropertyValue& value) {
		if(!std::strcmp(name,tag)) found=value.mType==kATPropertyType_Uint32&&value.mValU32==expected;
	});
	return found;
}
struct BlackBoxConfigFixture {
	vdrefptr<ATMacApplication> app=ATCreateMacApplication();
	BlackBoxConfigFixture() {
		[NSApplication sharedApplication];
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible=false;
		options.runTimer=false;
		options.persistPreferences=false;
		options.muted=true;
		options.allowFilePanels=false;
		app->Create(options);
	}
	~BlackBoxConfigFixture() { if(app) app->Destroy(); }
	ATDeviceManager& Manager() { return *app->GetSimulator().GetDeviceManager(); }
};

NSView *FindBlackBoxView(NSView *view,NSString *identifier) {
	if([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(NSView *found=FindBlackBoxView(child,identifier)) return found;
	return nil;
}
NSButton *FindBlackBoxButton(NSView *view,NSString *title) {
	if([view isKindOfClass:NSButton.class] && [((NSButton *)view).title isEqualToString:title]) return (NSButton *)view;
	for(NSView *child in view.subviews) if(NSButton *found=FindBlackBoxButton(child,title)) return found;
	return nil;
}
bool SelectBlackBoxChoice(NSPopUpButton *popup,NSString *token) {
	if(![popup isKindOfClass:NSPopUpButton.class]) return false;
	for(NSInteger i=0;i<popup.numberOfItems;++i) {
		if([[[popup itemAtIndex:i] title] rangeOfString:token].location!=NSNotFound) {
			[popup selectItemAtIndex:i];
			[NSApp sendAction:popup.action to:popup.target from:popup];
			return true;
		}
	}
	return false;
}
void AddBlackBoxTimer(NSTimer *timer) {
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSModalPanelRunLoopMode];
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSDefaultRunLoopMode];
}
bool ConfigureBlackBox(ATDeviceManager& manager,ATPropertySet& properties,id target,SEL selector) {
	const ATDeviceConfigureFn configure=manager.GetDeviceConfigureFn("blackbox");
	if(!configure) return false;
	NSTimer *timer=[NSTimer timerWithTimeInterval:0.01 target:target selector:selector userInfo:nil repeats:YES];
	AddBlackBoxTimer(timer);
	const bool result=configure(nullptr,properties);
	[timer invalidate];
	return result;
}
}

@interface ATBlackBoxConfigAutomation : NSObject {
@public
	uint32_t mDesiredDips;
	uint32_t mInitialDips;
	NSInteger mTicks;
	NSInteger mPhase;
	BOOL mCancel;
	BOOL mOpened;
	BOOL mTimedOut;
	BOOL mFoundControls;
	BOOL mFoundBlockChoice;
	BOOL mFoundRamChoice;
	BOOL mInitialBlock512;
	BOOL mInitialRam8;
}
-(void)run:(NSTimer *)timer;
@end

@implementation ATBlackBoxConfigAutomation
-(void)run:(NSTimer *)timer {
	++mTicks;
	NSWindow *window=NSApp.modalWindow;
	if(mTicks>500) {
		mTimedOut=YES;
		[timer invalidate];
		NSButton *cancel=FindBlackBoxButton(window.contentView,@"Cancel");
		if(cancel) [cancel performClick:nil];
		else [NSApp abortModal];
		return;
	}
	if(!window) return;
	mOpened=YES;
	if(mPhase) return;
	bool found=true;
	uint32_t initialDips=0;
	for(unsigned i=0;i<8;++i) {
		NSString *identifier=[NSString stringWithFormat:@"dip%u",i+1];
		NSButton *dip=(NSButton *)FindBlackBoxView(window.contentView,identifier);
		if(!dip || ![dip isKindOfClass:NSButton.class]) { found=false; continue; }
		if(dip.state==NSControlStateValueOn) initialDips|=1u<<i;
		const BOOL enabled=(mDesiredDips&(1u<<i))!=0;
		if((dip.state==NSControlStateValueOn)!=enabled) {
			dip.state=enabled?NSControlStateValueOn:NSControlStateValueOff;
			[NSApp sendAction:dip.action to:dip.target from:dip];
		}
	}
	NSPopUpButton *block=(NSPopUpButton *)FindBlackBoxView(window.contentView,@"blksize");
	NSPopUpButton *ram=(NSPopUpButton *)FindBlackBoxView(window.contentView,@"ramsize");
	if(!block || ![block isKindOfClass:NSPopUpButton.class] || !ram || ![ram isKindOfClass:NSPopUpButton.class]) found=false;
	mFoundControls=found;
	mInitialDips=initialDips;
	if(block && [block isKindOfClass:NSPopUpButton.class]) mInitialBlock512=[block.titleOfSelectedItem rangeOfString:@"512"].location!=NSNotFound;
	if(ram && [ram isKindOfClass:NSPopUpButton.class]) mInitialRam8=[ram.titleOfSelectedItem rangeOfString:@"8"].location!=NSNotFound;
	mFoundBlockChoice=SelectBlackBoxChoice(block,@"256");
	mFoundRamChoice=SelectBlackBoxChoice(ram,@"64");
	if(!found || !mFoundBlockChoice || !mFoundRamChoice) {
		return;
	}
	NSButton *button=FindBlackBoxButton(window.contentView,mCancel?@"Cancel":@"OK");
	if(button) {
		mPhase=1;
		[timer invalidate];
		[button performClick:nil];
	}
}
@end

bool ATTestAltirraBlackBoxMacOptionsAndSettings(ATPortableTestContext& context) {
	@autoreleasepool {
		BlackBoxConfigFixture fixture;
		ATPropertySet props;
		props.SetString("unrelated",L"preserved");
		ATBlackBoxConfigAutomation *automation=[[ATBlackBoxConfigAutomation alloc] init];
		automation->mDesiredDips=0xA5;
		const bool accepted=ConfigureBlackBox(fixture.Manager(),props,automation,@selector(run:));
		AT_PORTABLE_TEST_ASSERT(context,accepted&&automation->mOpened&&!automation->mTimedOut&&automation->mFoundControls);
		AT_PORTABLE_TEST_ASSERT(context,automation->mInitialDips==0x0F&&automation->mInitialBlock512&&automation->mInitialRam8&&automation->mFoundBlockChoice&&automation->mFoundRamChoice);
		AT_PORTABLE_TEST_ASSERT(context,IsBlackBoxUint32(props,"dipsw",0xA5));
		AT_PORTABLE_TEST_ASSERT(context,IsBlackBoxUint32(props,"blksize",256));
		AT_PORTABLE_TEST_ASSERT(context,IsBlackBoxUint32(props,"ramsize",64)&&!wcscmp(props.GetString("unrelated",L""),L"preserved"));
		auto device=fixture.app->GetDevicesUI().AddDevice("blackbox",props);
		AT_PORTABLE_TEST_ASSERT(context,device);
		ATPropertySet actual;
		device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context,actual.GetUint32("dipsw")==0xA5&&actual.GetUint32("blksize")==256&&actual.GetUint32("ramsize")==64);
		[automation release];

		BlackBoxConfigFixture cancelFixture;
		ATPropertySet cancelled;
		cancelled.SetUint32("dipsw",0x5A);
		cancelled.SetUint32("blksize",512);
		cancelled.SetUint32("ramsize",32);
		cancelled.SetString("unrelated",L"keep-exact");
		ATBlackBoxConfigAutomation *cancelAutomation=[[ATBlackBoxConfigAutomation alloc] init];
		cancelAutomation->mDesiredDips=0xA5;
		cancelAutomation->mCancel=YES;
		const bool acceptedCancel=ConfigureBlackBox(cancelFixture.Manager(),cancelled,cancelAutomation,@selector(run:));
		AT_PORTABLE_TEST_ASSERT(context,!acceptedCancel&&cancelAutomation->mOpened&&!cancelAutomation->mTimedOut&&cancelAutomation->mFoundControls);
		AT_PORTABLE_TEST_ASSERT(context,cancelAutomation->mInitialDips==0x5A);
		AT_PORTABLE_TEST_ASSERT(context,IsBlackBoxUint32(cancelled,"dipsw",0x5A));
		AT_PORTABLE_TEST_ASSERT(context,IsBlackBoxUint32(cancelled,"blksize",512));
		AT_PORTABLE_TEST_ASSERT(context,IsBlackBoxUint32(cancelled,"ramsize",32)&&!wcscmp(cancelled.GetString("unrelated",L""),L"keep-exact"));
		[cancelAutomation release];
	}
	return true;
}
