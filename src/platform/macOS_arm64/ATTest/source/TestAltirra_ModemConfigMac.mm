#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <devicemanager.h>
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <at/atcore/device.h>
#include <rs232.h>
#include <cstdio>
#include <cwchar>

namespace {
struct ModemConfigFixture {
	vdrefptr<ATMacApplication> app=ATCreateMacApplication();
	ModemConfigFixture() {
		[NSApplication sharedApplication];
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible=false;
		options.runTimer=false;
		options.persistPreferences=false;
		options.muted=true;
		options.allowFilePanels=false;
		app->Create(options);
	}
	~ModemConfigFixture() { if(app) app->Destroy(); }
	ATDeviceManager& Manager() { return *app->GetSimulator().GetDeviceManager(); }
};

NSView *FindModemView(NSView *view, NSString *identifier) {
	if([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(NSView *found=FindModemView(child,identifier)) return found;
	return nil;
}
NSButton *FindModemButton(NSView *view, NSString *title) {
	if([view isKindOfClass:NSButton.class] && [((NSButton *)view).title isEqualToString:title]) return (NSButton *)view;
	for(NSView *child in view.subviews) if(NSButton *found=FindModemButton(child,title)) return found;
	return nil;
}
NSButton *FindModemButtonContaining(NSView *view, NSString *text) {
	if([view isKindOfClass:NSButton.class] && [((NSButton *)view).title rangeOfString:text].location!=NSNotFound) return (NSButton *)view;
	for(NSView *child in view.subviews) if(NSButton *found=FindModemButtonContaining(child,text)) return found;
	return nil;
}
BOOL ModemViewContainsText(NSView *view,NSString *text) {
	if([view isKindOfClass:NSTextField.class] && [((NSTextField *)view).stringValue rangeOfString:text].location!=NSNotFound) return YES;
	if([view isKindOfClass:NSButton.class] && [((NSButton *)view).title rangeOfString:text].location!=NSNotFound) return YES;
	for(NSView *child in view.subviews) if(ModemViewContainsText(child,text)) return YES;
	return NO;
}
void AddModemTimer(NSTimer *timer) {
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSModalPanelRunLoopMode];
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSDefaultRunLoopMode];
}
bool ConfigureModem(ModemConfigFixture& fixture,const char *tag,ATPropertySet& properties,id target,SEL selector) {
	const ATDeviceConfigureFn configure=fixture.Manager().GetDeviceConfigureFn(tag);
	if(!configure) return false;
	NSTimer *timer=[NSTimer timerWithTimeInterval:0.01 target:target selector:selector userInfo:nil repeats:YES];
	AddModemTimer(timer);
	const bool result=configure(nullptr,properties);
	[timer invalidate];
	return result;
}
vdrefptr<IATDevice> AddModemDevice(ModemConfigFixture& fixture,const char *tag,const ATPropertySet& properties) {
	ATDeviceManager *manager=fixture.app->GetSimulator().GetDeviceManager();
	const ATDeviceDefinition *definition=manager->GetDeviceDefinition(tag);
	if(definition && (definition->mFlags&(kATDeviceDefFlag_Internal|kATDeviceDefFlag_Hidden)))
		return vdrefptr<IATDevice>(manager->AddDevice(tag,properties));
	return fixture.app->GetDevicesUI().AddDevice(tag,properties);
}
void SetCheck(NSView *root,NSString *identifier,BOOL on) {
	NSButton *button=(NSButton *)FindModemView(root,identifier);
	if(!button || ![button isKindOfClass:NSButton.class]) return;
	button.state=on?NSControlStateValueOn:NSControlStateValueOff;
	[NSApp sendAction:button.action to:button.target from:button];
}
}

@interface ATModemConfigAutomation : NSObject {
@public
	NSInteger mMode;
	NSInteger mTicks;
	NSInteger mPhase;
	BOOL mOpened;
	BOOL mTimedOut;
	BOOL mFoundCommonControls;
	BOOL mInitialTelnetLFEnabled;
	BOOL mInitialTermTypeEnabled;
	BOOL mInitialPortEnabled;
	BOOL mTelnetDisabledLF;
	BOOL mOutboundDisabledTermType;
	BOOL mRestoredLFEnabled;
	BOOL mRestoredTermTypeEnabled;
	BOOL mValidationSeen;
	BOOL mValidationWindowObserved;
	BOOL mValidationTitleSeen;
	BOOL mValidationDetailSeen;
	BOOL mHasEmulation;
	BOOL mHasUnthrottled;
	BOOL mCancel;
	NSInteger mInitialNetMode;
	NSInteger mInitialEmulation;
	NSInteger mInitialRate;
	NSString *mTag;
	NSTimer *mTimer;
}
-(void)run:(NSTimer *)timer;
-(void)clickValidationAlert:(id)sender;
-(void)clickParentAndContinue:(id)sender;
-(void)clickParentAction:(id)sender;
-(void)dealloc;
@end

@implementation ATModemConfigAutomation
-(void)run:(NSTimer *)timer {
	++mTicks;
	mTimer=timer;
	NSWindow *window=NSApp.modalWindow;
	if(!window) {
		if(mTicks>650) { mTimedOut=YES; [timer invalidate]; }
		return;
	}
	mOpened=YES;
	NSTextField *term=(NSTextField *)FindModemView(window.contentView,@"termtype");
	// A validation alert is nested above the original config window. Dismiss it,
	// then the listener-port scenario returns to the still-open parent form.
	if(!term || ![term isKindOfClass:NSComboBox.class]) {
		if(mMode==1 && mPhase==1) {
			NSButton *ok=FindModemButton(window.contentView,@"OK");
			if(ok) {
				mValidationWindowObserved=YES;
				mValidationTitleSeen=ModemViewContainsText(window.contentView,@"Check the entered values");
				mValidationDetailSeen=ModemViewContainsText(window.contentView,@"Listen port: enter a whole number between 1 and 65535.");
				mValidationSeen=mValidationTitleSeen&&mValidationDetailSeen;
				mPhase=2;
				[self performSelector:@selector(clickValidationAlert:) withObject:nil afterDelay:0.01 inModes:@[NSRunLoopCommonModes,NSModalPanelRunLoopMode,NSDefaultRunLoopMode]];
			}
		}
		if(mTicks>650) {
			mTimedOut=YES;
			NSButton *cancel=FindModemButton(window.contentView,@"Cancel");
			if(cancel) {
				[timer invalidate];
				[self performSelector:@selector(clickParentAction:) withObject:cancel afterDelay:0.01 inModes:@[NSRunLoopCommonModes,NSModalPanelRunLoopMode,NSDefaultRunLoopMode]];
			}
			[timer invalidate];
		}
		return;
	}
	if(mMode==1 && (mPhase==1 || mPhase==3)) return;
	if(mPhase==2 && mMode==1) {
		NSButton *action=FindModemButton(window.contentView,mCancel?@"Cancel":@"OK");
		if(mCancel) {
			mPhase=3;
			if(action) [self performSelector:@selector(clickParentAction:) withObject:action afterDelay:0.01 inModes:@[NSRunLoopCommonModes,NSModalPanelRunLoopMode,NSDefaultRunLoopMode]];
		} else {
			NSButton *accept=FindModemButtonContaining(window.contentView,@"Accept incoming connections");
			NSTextField *port=(NSTextField *)FindModemView(window.contentView,@"port");
			if(!accept || !port) { mTimedOut=YES; [timer invalidate]; return; }
			port.stringValue=@"not-a-number";
			accept.state=NSControlStateValueOff;
			[NSApp sendAction:accept.action to:accept.target from:accept];
			mPhase=3;
			if(action) [self performSelector:@selector(clickParentAction:) withObject:action afterDelay:0.01 inModes:@[NSRunLoopCommonModes,NSModalPanelRunLoopMode,NSDefaultRunLoopMode]];
		}
		return;
	}
	if(mPhase) return;
	NSButton *telnet=(NSButton *)FindModemView(window.contentView,@"telnet");
	NSButton *telnetLF=(NSButton *)FindModemView(window.contentView,@"telnetlf");
	NSButton *outbound=(NSButton *)FindModemView(window.contentView,@"outbound");
	NSComboBox *termCombo=(NSComboBox *)term;
	NSView *portView=FindModemView(window.contentView,@"port");
	if(telnet && telnetLF && outbound && portView && [portView isKindOfClass:NSTextField.class]) {
		mFoundCommonControls=YES;
		mInitialTelnetLFEnabled=telnetLF.enabled;
		mInitialTermTypeEnabled=termCombo.enabled;
		mInitialPortEnabled=((NSControl *)portView).enabled;
	}
	mHasEmulation=FindModemView(window.contentView,@"emulevel")!=nil;
	mHasUnthrottled=FindModemView(window.contentView,@"unthrottled")!=nil;
	if(mMode==1) {
		NSButton *accept=FindModemButtonContaining(window.contentView,@"Accept incoming connections");
		NSTextField *port=(NSTextField *)FindModemView(window.contentView,@"port");
		if(!accept || !port) { mTimedOut=YES; [timer invalidate]; return; }
		accept.state=NSControlStateValueOn;
		[NSApp sendAction:accept.action to:accept.target from:accept];
		port.stringValue=@"0";
		mPhase=1;
		NSButton *ok=FindModemButton(window.contentView,@"OK");
		if(ok) [self performSelector:@selector(clickParentAndContinue:) withObject:ok afterDelay:0.01 inModes:@[NSRunLoopCommonModes,NSModalPanelRunLoopMode,NSDefaultRunLoopMode]];
		return;
	}
	if(telnet && telnetLF && outbound) {
		telnet.state=NSControlStateValueOff;
		[NSApp sendAction:telnet.action to:telnet.target from:telnet];
		mTelnetDisabledLF=!telnetLF.enabled;
		outbound.state=NSControlStateValueOff;
		[NSApp sendAction:outbound.action to:outbound.target from:outbound];
		mOutboundDisabledTermType=!termCombo.enabled;
		outbound.state=NSControlStateValueOn;
		[NSApp sendAction:outbound.action to:outbound.target from:outbound];
		telnet.state=NSControlStateValueOn;
		[NSApp sendAction:telnet.action to:telnet.target from:telnet];
		mRestoredLFEnabled=telnetLF.enabled;
		mRestoredTermTypeEnabled=termCombo.enabled;
	}
	termCombo.stringValue=@"vt100";
	NSComboBox *dialAddress=(NSComboBox *)FindModemView(window.contentView,@"dialaddr");
	(void)dialAddress;
	NSTextField *address=(NSTextField *)FindModemView(window.contentView,@"dialaddr");
	if(address) address.stringValue=@"dial.example";
	NSTextField *service=(NSTextField *)FindModemView(window.contentView,@"dialsvc");
	if(service) service.stringValue=@"2323";
	if(NSPopUpButton *netmode=(NSPopUpButton *)FindModemView(window.contentView,@"netmode")) {
		mInitialNetMode=netmode.indexOfSelectedItem;
		[netmode selectItemAtIndex:0];
		[NSApp sendAction:netmode.action to:netmode.target from:netmode];
	}
	if(NSPopUpButton *emulevel=(NSPopUpButton *)FindModemView(window.contentView,@"emulevel")) {
		mInitialEmulation=emulevel.indexOfSelectedItem;
		[emulevel selectItemAtIndex:emulevel.numberOfItems-1];
		[NSApp sendAction:emulevel.action to:emulevel.target from:emulevel];
	}
	if(NSView *rate=FindModemView(window.contentView,@"connect_rate")) {
		if([rate isKindOfClass:NSPopUpButton.class]) {
			NSPopUpButton *popup=(NSPopUpButton *)rate;
			mInitialRate=popup.indexOfSelectedItem;
			[popup selectItemAtIndex:2];
			[NSApp sendAction:popup.action to:popup.target from:popup];
		} else if([rate isKindOfClass:NSButton.class]) {
			NSButton *check=(NSButton *)rate;
			mInitialRate=check.state==NSControlStateValueOn?1:0;
			check.state=NSControlStateValueOn;
			[NSApp sendAction:check.action to:check.target from:check];
		}
	}
	SetCheck(window.contentView,@"check_rate",YES);
	SetCheck(window.contentView,@"unthrottled",YES);
	NSButton *button=FindModemButton(window.contentView,mCancel?@"Cancel":@"OK");
	if(button) { [timer invalidate]; [button performClick:nil]; mPhase=5; }
}
-(void)clickValidationAlert:(id)sender {
	NSWindow *window=NSApp.modalWindow;
	NSButton *ok=window?FindModemButton(window.contentView,@"OK"):nil;
	if(ok) [ok performClick:nil];
}
-(void)clickParentAndContinue:(id)sender {
	NSButton *button=(NSButton *)sender;
	if(button) [button performClick:nil];
}
-(void)clickParentAction:(id)sender {
	if(mTimer) [mTimer invalidate];
	NSButton *button=(NSButton *)sender;
	if(button) [button performClick:nil];
}
-(void)dealloc { [mTag release]; [super dealloc]; }
@end

bool ATTestAltirraModemMacCommonSettingsAndDependencies(ATPortableTestContext& context) {
	@autoreleasepool {
		ModemConfigFixture fixture;
		ATPropertySet props;
		props.SetString("unrelated",L"preserved");
		ATModemConfigAutomation *automation=[[ATModemConfigAutomation alloc] init];
		const bool accepted=ConfigureModem(fixture,"modem",props,automation,@selector(run:));
		AT_PORTABLE_TEST_ASSERT(context,accepted&&automation->mOpened&&!automation->mTimedOut&&automation->mFoundCommonControls);
		AT_PORTABLE_TEST_ASSERT(context,automation->mInitialTelnetLFEnabled&&automation->mInitialTermTypeEnabled&&!automation->mInitialPortEnabled);
		AT_PORTABLE_TEST_ASSERT(context,automation->mTelnetDisabledLF&&automation->mOutboundDisabledTermType&&automation->mRestoredLFEnabled&&automation->mRestoredTermTypeEnabled);
		AT_PORTABLE_TEST_ASSERT(context,!wcscmp(props.GetString("termtype",L""),L"vt100")&&!wcscmp(props.GetString("dialaddr",L""),L"dial.example")&&!wcscmp(props.GetString("dialsvc",L""),L"2323"));
		AT_PORTABLE_TEST_ASSERT(context,!wcscmp(props.GetString("netmode",L""),L"none")&&props.GetUint32("connect_rate")==1200&&props.GetBool("check_rate")&&props.GetBool("unthrottled"));
		uint32 port=0;
		AT_PORTABLE_TEST_ASSERT(context,!props.TryGetUint32("port",port)&&!wcscmp(props.GetString("unrelated",L""),L"preserved"));
		auto device=fixture.app->GetDevicesUI().AddDevice("modem",props);
		AT_PORTABLE_TEST_ASSERT(context,device);
		ATPropertySet actual;
		device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context,!wcscmp(actual.GetString("termtype",L""),L"vt100")&&!wcscmp(actual.GetString("dialaddr",L""),L"dial.example")&&!wcscmp(actual.GetString("dialsvc",L""),L"2323"));
		AT_PORTABLE_TEST_ASSERT(context,!wcscmp(actual.GetString("netmode",L""),L"none")&&actual.GetUint32("connect_rate")==1200&&actual.GetBool("check_rate")&&actual.GetBool("unthrottled"));
		[automation release];
	}
	return true;
}

bool ATTestAltirraModemMacListenerValidationAndCancel(ATPortableTestContext& context) {
	@autoreleasepool {
		static char diagnostic[512];
		{
			ModemConfigFixture fixture;
			ATPropertySet props;
			props.SetUint32("port",4567);
			props.SetString("dialaddr",L"keep.example");
			props.SetString("unrelated",L"keep");
			ATModemConfigAutomation *automation=[[ATModemConfigAutomation alloc] init];
			automation->mMode=1;
			automation->mCancel=YES;
			const bool accepted=ConfigureModem(fixture,"modem",props,automation,@selector(run:));
			if(accepted||!automation->mOpened||automation->mTimedOut||!automation->mValidationSeen) {
				std::snprintf(diagnostic,sizeof(diagnostic),"cancel-invalid: accepted=%d opened=%d timeout=%d validation=%d modal=%d title=%d detail=%d phase=%ld ticks=%ld",
					(int)accepted,(int)automation->mOpened,(int)automation->mTimedOut,(int)automation->mValidationSeen,(int)automation->mValidationWindowObserved,
					(int)automation->mValidationTitleSeen,(int)automation->mValidationDetailSeen,(long)automation->mPhase,(long)automation->mTicks);
				context.mpFile=__FILE__; context.mpExpression=diagnostic; context.mLine=__LINE__; [automation release]; return false;
			}
			AT_PORTABLE_TEST_ASSERT(context,props.GetUint32("port")==4567&&!wcscmp(props.GetString("dialaddr",L""),L"keep.example")&&!wcscmp(props.GetString("unrelated",L""),L"keep"));
			[automation release];
		}
		{
			ModemConfigFixture fixture;
			ATPropertySet props;
			props.SetUint32("port",4567);
			props.SetString("unrelated",L"kept");
			ATModemConfigAutomation *automation=[[ATModemConfigAutomation alloc] init];
			automation->mMode=1;
			const bool accepted=ConfigureModem(fixture,"modem",props,automation,@selector(run:));
			uint32 port=0;
			if(!accepted||!automation->mOpened||automation->mTimedOut||!automation->mValidationSeen) {
				std::snprintf(diagnostic,sizeof(diagnostic),"disable-listener-invalid: accepted=%d opened=%d timeout=%d validation=%d modal=%d title=%d detail=%d phase=%ld ticks=%ld",
					(int)accepted,(int)automation->mOpened,(int)automation->mTimedOut,(int)automation->mValidationSeen,(int)automation->mValidationWindowObserved,
					(int)automation->mValidationTitleSeen,(int)automation->mValidationDetailSeen,(long)automation->mPhase,(long)automation->mTicks);
				context.mpFile=__FILE__; context.mpExpression=diagnostic; context.mLine=__LINE__; [automation release]; return false;
			}
			AT_PORTABLE_TEST_ASSERT(context,!props.TryGetUint32("port",port)&&!wcscmp(props.GetString("unrelated",L""),L"kept"));
			[automation release];
		}
	}
	return true;
}

bool ATTestAltirraModemMacModelControlsAndSettings(ATPortableTestContext& context) {
	@autoreleasepool {
		struct Case { const char *tag; bool hasSio; bool hasUnthrottled; };
		static const Case cases[]={
			{"1030",true,true}, {"1030full",false,false}, {"835",false,true}, {"835full",false,false},
			{"1400xl",false,true}, {"pocketmodem",false,false},
		};
		for(const Case& item:cases) {
			ModemConfigFixture fixture;
			ATPropertySet props;
			ATModemConfigAutomation *automation=[[ATModemConfigAutomation alloc] init];
			const bool accepted=ConfigureModem(fixture,item.tag,props,automation,@selector(run:));
			AT_PORTABLE_TEST_ASSERT(context,accepted&&automation->mOpened&&!automation->mTimedOut);
			AT_PORTABLE_TEST_ASSERT(context,(automation->mHasEmulation!=0)==item.hasSio);
			AT_PORTABLE_TEST_ASSERT(context,(automation->mHasUnthrottled!=0)==item.hasUnthrottled);
			if(item.hasSio) AT_PORTABLE_TEST_ASSERT(context,props.GetUint32("emulevel")==2);
			if(item.hasUnthrottled) AT_PORTABLE_TEST_ASSERT(context,props.GetBool("unthrottled"));
			auto device=AddModemDevice(fixture,item.tag,props);
			AT_PORTABLE_TEST_ASSERT(context,device);
			ATPropertySet actual;
			device->GetSettings(actual);
			if(item.hasSio) AT_PORTABLE_TEST_ASSERT(context,actual.GetUint32("emulevel")==2);
			if(item.hasUnthrottled) AT_PORTABLE_TEST_ASSERT(context,actual.GetBool("unthrottled"));
			[automation release];
		}
		ModemConfigFixture cancelFixture;
		ATPropertySet cancelled;
		cancelled.SetString("termtype",L"ansi");
		cancelled.SetString("dialaddr",L"original.example");
		cancelled.SetString("dialsvc",L"9000");
		cancelled.SetString("netmode",L"minimal");
		cancelled.SetString("unrelated",L"preserved");
		ATModemConfigAutomation *discard=[[ATModemConfigAutomation alloc] init];
		discard->mCancel=YES;
		const bool acceptedCancel=ConfigureModem(cancelFixture,"1030full",cancelled,discard,@selector(run:));
		AT_PORTABLE_TEST_ASSERT(context,!acceptedCancel&&discard->mOpened&&!discard->mTimedOut);
		AT_PORTABLE_TEST_ASSERT(context,!wcscmp(cancelled.GetString("termtype",L""),L"ansi")&&!wcscmp(cancelled.GetString("dialaddr",L""),L"original.example"));
		AT_PORTABLE_TEST_ASSERT(context,!wcscmp(cancelled.GetString("dialsvc",L""),L"9000")&&!wcscmp(cancelled.GetString("netmode",L""),L"minimal")&&!wcscmp(cancelled.GetString("unrelated",L""),L"preserved"));
		[discard release];
	}
	return true;
}

bool ATTestAltirraSX212MacRatesAndCancellation(ATPortableTestContext& context) {
	@autoreleasepool {
		ModemConfigFixture fixture;
		ATPropertySet props;
		props.SetUint32("connect_rate",300);
		props.SetUint32("emulevel",0);
		props.SetString("netmode",L"unknown");
		ATModemConfigAutomation *automation=[[ATModemConfigAutomation alloc] init];
		const bool accepted=ConfigureModem(fixture,"sx212",props,automation,@selector(run:));
		AT_PORTABLE_TEST_ASSERT(context,accepted&&automation->mOpened&&!automation->mTimedOut&&automation->mInitialNetMode==2&&automation->mInitialEmulation==kAT850SIOEmulationLevel_None&&automation->mInitialRate==0);
		AT_PORTABLE_TEST_ASSERT(context,props.GetUint32("connect_rate")==1200&&props.GetUint32("emulevel")==kAT850SIOEmulationLevel_Full&&props.GetBool("unthrottled")&&!wcscmp(props.GetString("netmode",L""),L"none"));
		auto device=fixture.app->GetDevicesUI().AddDevice("sx212",props);
		AT_PORTABLE_TEST_ASSERT(context,device);
		ATPropertySet actual;
		device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context,actual.GetUint32("connect_rate")==1200&&actual.GetUint32("emulevel")==kAT850SIOEmulationLevel_Full&&actual.GetBool("unthrottled")&&!wcscmp(actual.GetString("netmode",L""),L"none"));
		[automation release];
	}
	return true;
}
