#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <devicemanager.h>
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <vd2/system/Error.h>
#include <cstring>

namespace {
struct Fixture {
	vdrefptr<ATMacApplication> app=ATCreateMacApplication();
	Fixture() {
		[NSApplication sharedApplication];
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible=false;
		options.runTimer=false;
		options.persistPreferences=false;
		options.muted=true;
		options.allowFilePanels=false;
		app->Create(options);
	}
	~Fixture() { if(app) app->Destroy(); }
	ATDeviceManager& Manager() { return *app->GetSimulator().GetDeviceManager(); }
};
NSView *FindView(NSView *view,NSString *identifier) {
	if([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(NSView *found=FindView(child,identifier)) return found;
	return nil;
}
NSButton *FindButton(NSView *view,NSString *title) {
	if([view isKindOfClass:NSButton.class] && [((NSButton *)view).title isEqualToString:title]) return (NSButton *)view;
	for(NSView *child in view.subviews) if(NSButton *found=FindButton(child,title)) return found;
	return nil;
}
void AddModalTimer(NSTimer *timer) {
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSModalPanelRunLoopMode];
}
bool Configure(ATDeviceManager& manager,const char *tag,ATPropertySet& properties,id target,SEL selector) {
	const ATDeviceConfigureFn configure=manager.GetDeviceConfigureFn(tag);
	if(!configure) return false;
	NSTimer *timer=[NSTimer timerWithTimeInterval:0.01 target:target selector:selector userInfo:nil repeats:YES];
	AddModalTimer(timer);
	const bool result=configure(nullptr,properties);
	[timer invalidate];
	return result;
}
}

@interface ATDeviceOptionsAutomation : NSObject {
@public
	NSString *mPopupTag;
	NSInteger mPopupIndex;
	NSString *mCheckTag;
	BOOL mCheckOn;
	BOOL mCancel;
	NSInteger mPhase;
	NSInteger mTicks;
	NSInteger mInitialPopupIndex;
	BOOL mOpened;
	BOOL mTimedOut;
}
-(void)run:(NSTimer *)timer;
-(void)dealloc;
@end

@implementation ATDeviceOptionsAutomation
-(void)run:(NSTimer *)timer {
	++mTicks;
	NSWindow *window=NSApp.modalWindow;
	if(!window) {
		if(mTicks>400) { mTimedOut=YES; [timer invalidate]; }
		return;
	}
	mOpened=YES;
	if(mPhase) return;
	if(mPopupTag) {
		NSPopUpButton *popup=(NSPopUpButton *)FindView(window.contentView,mPopupTag);
		if(!popup) {
			if(mTicks>400) { mTimedOut=YES; [FindButton(window.contentView,@"Cancel") performClick:nil]; [timer invalidate]; }
			return;
		}
		mInitialPopupIndex=popup.indexOfSelectedItem;
		[popup selectItemAtIndex:mPopupIndex];
		[NSApp sendAction:popup.action to:popup.target from:popup];
	}
	if(mCheckTag) {
		NSView *control=FindView(window.contentView,mCheckTag);
		if([control isKindOfClass:NSPopUpButton.class]) {
			NSPopUpButton *popup=(NSPopUpButton *)control;
			[popup selectItemAtIndex:mCheckOn?1:0];
			[NSApp sendAction:popup.action to:popup.target from:popup];
		} else if([control isKindOfClass:NSButton.class]) {
			NSButton *check=(NSButton *)control;
			check.state=mCheckOn?NSControlStateValueOn:NSControlStateValueOff;
			[NSApp sendAction:check.action to:check.target from:check];
		}
	}
	mPhase=1;
	[FindButton(window.contentView,mCancel?@"Cancel":@"OK") performClick:nil];
	mPhase=2;
	[timer invalidate];
}
-(void)dealloc { [mPopupTag release]; [mCheckTag release]; [super dealloc]; }
@end

bool ATTestAltirraCorvusMacOptionsAndSettings(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f;
		ATPropertySet props;
		ATDeviceOptionsAutomation *automation=[[ATDeviceOptionsAutomation alloc] init];
		automation->mPopupTag=[@"altports" copy]; automation->mPopupIndex=1;
		const bool accepted=Configure(f.Manager(),"corvus",props,automation,@selector(run:));
		AT_PORTABLE_TEST_ASSERT(context,accepted&&automation->mOpened&&!automation->mTimedOut&&automation->mInitialPopupIndex==0&&props.GetBool("altports"));
		ATPropertySet legacy; legacy.SetBool("altports",true);
		automation->mPhase=0; automation->mTicks=0; automation->mInitialPopupIndex=-1; automation->mPopupIndex=0; automation->mCancel=YES;
		const bool cancelled=Configure(f.Manager(),"corvus",legacy,automation,@selector(run:));
		AT_PORTABLE_TEST_ASSERT(context,!cancelled&&automation->mInitialPopupIndex==1&&legacy.GetBool("altports"));
		auto device=f.app->GetDevicesUI().AddDevice("corvus",props);
		AT_PORTABLE_TEST_ASSERT(context,device);
		ATPropertySet actual; device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context,actual.GetBool("altports"));
		[automation release];
	}
	return true;
}

bool ATTestAltirraXEP80MacPortMappingAndSettings(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f;
		ATPropertySet props; props.SetUint32("port",UINT32_MAX);
		ATDeviceOptionsAutomation *automation=[[ATDeviceOptionsAutomation alloc] init];
		automation->mPopupTag=[@"port" copy]; automation->mPopupIndex=2;
		const bool accepted=Configure(f.Manager(),"xep80",props,automation,@selector(run:));
		AT_PORTABLE_TEST_ASSERT(context,accepted&&automation->mOpened&&!automation->mTimedOut&&automation->mInitialPopupIndex==3&&props.GetUint32("port")==3);
		auto device=f.app->GetDevicesUI().AddDevice("xep80",props);
		AT_PORTABLE_TEST_ASSERT(context,device);
		ATPropertySet actual; device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context,actual.GetUint32("port")==3);
		[automation release];
	}
	return true;
}

bool ATTestAltirra815MacDriveAndInvertOptions(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f;
		ATPropertySet props; props.SetUint32("id",UINT32_MAX); props.SetBool("accurate_invert",false);
		ATDeviceOptionsAutomation *automation=[[ATDeviceOptionsAutomation alloc] init];
		automation->mPopupTag=[@"id" copy]; automation->mPopupIndex=2;
		automation->mCheckTag=[@"accurate_invert" copy]; automation->mCheckOn=YES;
		const bool accepted=Configure(f.Manager(),"diskdrive815",props,automation,@selector(run:));
		AT_PORTABLE_TEST_ASSERT(context,accepted&&automation->mOpened&&!automation->mTimedOut&&automation->mInitialPopupIndex==3&&props.GetUint32("id")==4&&props.GetBool("accurate_invert"));
		auto device=f.app->GetDevicesUI().AddDevice("diskdrive815",props);
		AT_PORTABLE_TEST_ASSERT(context,device);
		ATPropertySet actual; device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context,actual.GetUint32("id")==4&&actual.GetBool("accurate_invert"));
		[automation release];
	}
	return true;
}

bool ATTestAltirraSIDE3MacDefaultsAndOptions(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f;
		ATPropertySet props;
		ATDeviceOptionsAutomation *automation=[[ATDeviceOptionsAutomation alloc] init];
		automation->mPopupTag=[@"version" copy]; automation->mPopupIndex=1;
		automation->mCheckTag=[@"recovery" copy]; automation->mCheckOn=YES;
		const bool accepted=Configure(f.Manager(),"side3",props,automation,@selector(run:));
		AT_PORTABLE_TEST_ASSERT(context,accepted&&automation->mOpened&&!automation->mTimedOut&&automation->mInitialPopupIndex==0&&props.GetUint32("version")==14&&props.GetBool("led_enable",true)&&props.GetBool("recovery"));
		auto device=f.app->GetDevicesUI().AddDevice("side3",props);
		AT_PORTABLE_TEST_ASSERT(context,device);
		ATPropertySet actual; device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context,actual.GetUint32("version")==14&&actual.GetBool("led_enable",true)&&actual.GetBool("recovery"));
		[automation release];
	}
	return true;
}

bool ATTestAltirraVBXEMacOptionsAndSettings(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f;
		ATPropertySet props; props.SetUint32("version",125);
		ATDeviceOptionsAutomation *automation=[[ATDeviceOptionsAutomation alloc] init];
		automation->mPopupTag=[@"alt_page" copy]; automation->mPopupIndex=1;
		automation->mCheckTag=[@"shared_mem" copy]; automation->mCheckOn=YES;
		const bool accepted=Configure(f.Manager(),"vbxe",props,automation,@selector(run:));
		AT_PORTABLE_TEST_ASSERT(context,accepted&&automation->mOpened&&!automation->mTimedOut);
		AT_PORTABLE_TEST_ASSERT(context,automation->mInitialPopupIndex==0);
		AT_PORTABLE_TEST_ASSERT(context,props.GetBool("alt_page")&&props.GetBool("shared_mem"));
		AT_PORTABLE_TEST_ASSERT(context,props.GetUint32("version")==124);
		auto device=f.app->GetDevicesUI().AddDevice("vbxe",props);
		AT_PORTABLE_TEST_ASSERT(context,device);
		ATPropertySet actual; device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context,actual.GetBool("alt_page")&&actual.GetBool("shared_mem")&&actual.GetUint32("version")==124);
		[automation release];
	}
	return true;
}
