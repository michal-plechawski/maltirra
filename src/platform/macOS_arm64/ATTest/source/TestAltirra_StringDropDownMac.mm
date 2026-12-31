#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <devicemanager.h>
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <cwchar>
#include <string>

bool ATUIConfDevPocketModem(VDGUIHandle, ATPropertySet&);

namespace {
struct StringDropFixture {
	vdrefptr<ATMacApplication> app=ATCreateMacApplication();
	StringDropFixture() {
		[NSApplication sharedApplication];
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible=false;
		options.runTimer=false;
		options.persistPreferences=false;
		options.muted=true;
		options.allowFilePanels=false;
		app->Create(options);
	}
	~StringDropFixture() { if(app) app->Destroy(); }
	ATDeviceManager& Manager() { return *app->GetSimulator().GetDeviceManager(); }
};

NSView *FindStringDropView(NSView *view, NSString *identifier) {
	if([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(NSView *found=FindStringDropView(child,identifier)) return found;
	return nil;
}
NSButton *FindStringDropButton(NSView *view, NSString *title) {
	if([view isKindOfClass:NSButton.class] && [((NSButton *)view).title isEqualToString:title]) return (NSButton *)view;
	for(NSView *child in view.subviews) if(NSButton *found=FindStringDropButton(child,title)) return found;
	return nil;
}
void AddStringDropTimer(NSTimer *timer) {
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSModalPanelRunLoopMode];
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSDefaultRunLoopMode];
}
bool ConfigurePocket(StringDropFixture& fixture, ATPropertySet& properties, id target, SEL selector) {
	const ATDeviceConfigureFn configure=fixture.Manager().GetDeviceConfigureFn("pocketmodem");
	if(!configure) return false;
	NSTimer *timer=[NSTimer timerWithTimeInterval:0.01 target:target selector:selector userInfo:nil repeats:YES];
	AddStringDropTimer(timer);
	const bool result=configure(nullptr,properties);
	[timer invalidate];
	return result;
}
}

@interface ATStringDropDownAutomation : NSObject {
@public
	NSInteger mMode;
	NSInteger mTicks;
	NSInteger mPhase;
	NSInteger mInitialCount;
	NSInteger mInitialIndex;
	NSInteger mSelectedKnownIndex;
	NSInteger mIndexAfterTyping;
	BOOL mOpened;
	BOOL mTimedOut;
	BOOL mFieldFound;
	BOOL mCancel;
	NSString *mTypedValue;
}
-(void)run:(NSTimer *)timer;
-(void)dealloc;
@end

@implementation ATStringDropDownAutomation
-(void)run:(NSTimer *)timer {
	++mTicks;
	NSWindow *window=NSApp.modalWindow;
	if(!window) {
		if(mTicks>500) { mTimedOut=YES; [timer invalidate]; }
		return;
	}
	mOpened=YES;
	NSComboBox *combo=(NSComboBox *)FindStringDropView(window.contentView,@"termtype");
	if(!combo) {
		if(mTicks>500) {
			mTimedOut=YES;
			[FindStringDropButton(window.contentView,@"Cancel") performClick:nil];
			[timer invalidate];
		}
		return;
	}
	mFieldFound=YES;
	if(mPhase) return;
	mInitialCount=combo.numberOfItems;
	mInitialIndex=combo.indexOfSelectedItem;
	if(mMode==0) {
		if(combo.numberOfItems>0) [combo selectItemAtIndex:0];
	} else if(mMode==1) {
		if(combo.numberOfItems>2) [combo selectItemAtIndex:2];
		mSelectedKnownIndex=combo.indexOfSelectedItem;
		combo.stringValue=mTypedValue ?: @"custom-terminal";
		mIndexAfterTyping=combo.indexOfSelectedItem;
	} else if(mMode==2) {
		if(combo.numberOfItems>2) [combo selectItemAtIndex:2];
		mSelectedKnownIndex=combo.indexOfSelectedItem;
		combo.stringValue=@"(None)";
		mIndexAfterTyping=combo.indexOfSelectedItem;
	} else if(mMode==3) {
		combo.stringValue=mTypedValue ?: @"custom-terminal";
		mIndexAfterTyping=combo.indexOfSelectedItem;
	}
	mPhase=1;
	NSButton *ok=FindStringDropButton(window.contentView,mCancel?@"Cancel":@"OK");
	if(ok) {
		[timer invalidate];
		[ok performClick:nil];
		mPhase=2;
	}
}
-(void)dealloc { [mTypedValue release]; [super dealloc]; }
@end

bool ATTestAltirraStringDropDownMacTermsAndCustomValues(ATPortableTestContext& context) {
	@autoreleasepool {
		StringDropFixture fixture;
		static const wchar_t *const terms[]={L"ansi",L"dec-vt52",L"dec-vt100",L"vt52",L"vt100",L"vt102",L"vt320"};
		ATPropertySet properties;
		ATStringDropDownAutomation *automation=[[ATStringDropDownAutomation alloc] init];
		const bool acceptedNone=ConfigurePocket(fixture,properties,automation,@selector(run:));
		AT_PORTABLE_TEST_ASSERT(context,acceptedNone&&automation->mOpened&&!automation->mTimedOut&&automation->mFieldFound&&automation->mInitialCount==8&&automation->mInitialIndex==0);
		const wchar_t *term=nullptr;
		AT_PORTABLE_TEST_ASSERT(context,!properties.TryGetString("termtype",term));
		for(size_t i=0;i<sizeof(terms)/sizeof(terms[0]);++i) {
			ATPropertySet selected;
			selected.SetString("termtype",terms[i]);
			ATStringDropDownAutomation *each=[[ATStringDropDownAutomation alloc] init];
			each->mMode=4;
			const bool accepted=ConfigurePocket(fixture,selected,each,@selector(run:));
			AT_PORTABLE_TEST_ASSERT(context,accepted&&each->mOpened&&!each->mTimedOut&&each->mInitialCount==8&&each->mInitialIndex==(NSInteger)i+1);
			AT_PORTABLE_TEST_ASSERT(context,!wcscmp(selected.GetString("termtype",L""),terms[i]));
			if(i==sizeof(terms)/sizeof(terms[0])-1) {
				auto device=fixture.app->GetDevicesUI().AddDevice("pocketmodem",selected);
				AT_PORTABLE_TEST_ASSERT(context,device);
				ATPropertySet actual;
				device->GetSettings(actual);
				AT_PORTABLE_TEST_ASSERT(context,!wcscmp(actual.GetString("termtype",L""),terms[i]));
			}
			[each release];
		}
		[automation release];
	}
	return true;
}

bool ATTestAltirraStringDropDownMacEditableAndTransactional(ATPortableTestContext& context) {
	@autoreleasepool {
		StringDropFixture fixture;
		ATPropertySet imported;
		imported.SetString("termtype",L"x-custom-terminal");
		imported.SetString("unrelated",L"keep-me");
		ATStringDropDownAutomation *custom=[[ATStringDropDownAutomation alloc] init];
		custom->mMode=3;
		custom->mTypedValue=[@"edited-custom-terminal" copy];
		const bool accepted=ConfigurePocket(fixture,imported,custom,@selector(run:));
		AT_PORTABLE_TEST_ASSERT(context,accepted&&custom->mOpened&&!custom->mTimedOut&&custom->mInitialCount==8&&custom->mInitialIndex==-1);
		AT_PORTABLE_TEST_ASSERT(context,!wcscmp(imported.GetString("termtype",L""),L"edited-custom-terminal")&&!wcscmp(imported.GetString("unrelated",L""),L"keep-me"));
		[custom release];

		ATPropertySet knownThenCustom;
		ATStringDropDownAutomation *editKnown=[[ATStringDropDownAutomation alloc] init];
		editKnown->mMode=1;
		editKnown->mTypedValue=[@"typed-after-known" copy];
		const bool acceptedEditedKnown=ConfigurePocket(fixture,knownThenCustom,editKnown,@selector(run:));
		AT_PORTABLE_TEST_ASSERT(context,acceptedEditedKnown&&editKnown->mOpened&&!editKnown->mTimedOut&&editKnown->mInitialIndex==0&&editKnown->mSelectedKnownIndex==2);
		AT_PORTABLE_TEST_ASSERT(context,!wcscmp(knownThenCustom.GetString("termtype",L""),L"typed-after-known"));
		[editKnown release];

		ATPropertySet literalNone;
		ATStringDropDownAutomation *literal=[[ATStringDropDownAutomation alloc] init];
		literal->mMode=2;
		const bool acceptedLiteral=ConfigurePocket(fixture,literalNone,literal,@selector(run:));
		AT_PORTABLE_TEST_ASSERT(context,acceptedLiteral&&literal->mOpened&&!literal->mTimedOut&&literal->mSelectedKnownIndex==2);
		AT_PORTABLE_TEST_ASSERT(context,!wcscmp(literalNone.GetString("termtype",L""),L"(None)"));
		[literal release];

		ATPropertySet cancelled;
		cancelled.SetString("termtype",L"vt100");
		cancelled.SetString("unrelated",L"untouched");
		ATStringDropDownAutomation *discard=[[ATStringDropDownAutomation alloc] init];
		discard->mMode=1;
		discard->mTypedValue=[@"discarded-terminal" copy];
		discard->mCancel=YES;
		const wchar_t *before=cancelled.GetString("termtype",L"");
		const std::wstring original(before);
		const bool cancelResult=ConfigurePocket(fixture,cancelled,discard,@selector(run:));
		AT_PORTABLE_TEST_ASSERT(context,!cancelResult&&discard->mOpened&&!discard->mTimedOut);
		AT_PORTABLE_TEST_ASSERT(context,!wcscmp(cancelled.GetString("termtype",L""),original.c_str())&&!wcscmp(cancelled.GetString("unrelated",L""),L"untouched"));
		[discard release];
	}
	return true;
}
