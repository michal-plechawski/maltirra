#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <devicemanager.h>
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <cstdint>

namespace {
struct StorageConfigFixture {
	vdrefptr<ATMacApplication> app=ATCreateMacApplication();
	StorageConfigFixture() {
		[NSApplication sharedApplication];
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible=false;
		options.runTimer=false;
		options.persistPreferences=false;
		options.muted=true;
		options.allowFilePanels=false;
		app->Create(options);
	}
	~StorageConfigFixture() { if(app) app->Destroy(); }
	ATDeviceManager& Manager() { return *app->GetSimulator().GetDeviceManager(); }
};

NSView *FindStorageView(NSView *view,NSString *identifier) {
	if([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(NSView *found=FindStorageView(child,identifier)) return found;
	return nil;
}
NSButton *FindStorageButton(NSView *view,NSString *title) {
	if([view isKindOfClass:NSButton.class] && [((NSButton *)view).title isEqualToString:title]) return (NSButton *)view;
	for(NSView *child in view.subviews) if(NSButton *found=FindStorageButton(child,title)) return found;
	return nil;
}
void AddStorageTimer(NSTimer *timer) {
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSModalPanelRunLoopMode];
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSDefaultRunLoopMode];
}
bool ConfigureStorage(StorageConfigFixture& fixture,const char *tag,ATPropertySet& properties,id target,SEL selector) {
	const ATDeviceConfigureFn configure=fixture.Manager().GetDeviceConfigureFn(tag);
	if(!configure) return false;
	NSTimer *timer=[NSTimer timerWithTimeInterval:0.01 target:target selector:selector userInfo:nil repeats:YES];
	AddStorageTimer(timer);
	const bool result=configure(nullptr,properties);
	[timer invalidate];
	return result;
}
}

@interface ATStorageConfigAutomation : NSObject {
@public
	NSString *mTag;
	NSInteger mSelection;
	NSInteger mInitialSelection;
	NSInteger mChoiceCount;
	NSInteger mTicks;
	NSInteger mPhase;
	BOOL mCancel;
	BOOL mOpened;
	BOOL mTimedOut;
}
-(void)run:(NSTimer *)timer;
-(void)dealloc;
@end

@implementation ATStorageConfigAutomation
-(void)run:(NSTimer *)timer {
	++mTicks;
	NSWindow *window=NSApp.modalWindow;
	if(!window) {
		if(mTicks>500) { mTimedOut=YES; [timer invalidate]; }
		return;
	}
	mOpened=YES;
	NSPopUpButton *popup=(NSPopUpButton *)FindStorageView(window.contentView,mTag ?: @"id");
	if(!popup || ![popup isKindOfClass:NSPopUpButton.class]) {
		if(mTicks>500) {
			mTimedOut=YES;
			[FindStorageButton(window.contentView,@"Cancel") performClick:nil];
			[timer invalidate];
		}
		return;
	}
	if(mPhase) return;
	mInitialSelection=popup.indexOfSelectedItem;
	mChoiceCount=popup.numberOfItems;
	if(mSelection>=0) [popup selectItemAtIndex:mSelection];
	NSButton *button=FindStorageButton(window.contentView,mCancel?@"Cancel":@"OK");
	if(button) { mPhase=1; [timer invalidate]; [button performClick:nil]; }
}
-(void)dealloc { [mTag release]; [super dealloc]; }
@end

bool ATTestAltirraMyIDE2MacVersionAndSettings(ATPortableTestContext& context) {
	@autoreleasepool {
		StorageConfigFixture originalFixture;
		ATPropertySet original;
		original.SetString("unrelated",L"kept");
		ATStorageConfigAutomation *originalAutomation=[[ATStorageConfigAutomation alloc] init];
		originalAutomation->mTag=[@"cpldver" copy];
		originalAutomation->mSelection=0;
		const bool acceptedOriginal=ConfigureStorage(originalFixture,"myide2",original,originalAutomation,@selector(run:));
		AT_PORTABLE_TEST_ASSERT(context,acceptedOriginal&&originalAutomation->mOpened&&!originalAutomation->mTimedOut&&originalAutomation->mInitialSelection==0&&originalAutomation->mChoiceCount==2);
		uint32 cpldVersion=0;
		AT_PORTABLE_TEST_ASSERT(context,!original.TryGetUint32("cpldver",cpldVersion)&&!wcscmp(original.GetString("unrelated",L""),L"kept"));
		auto originalDevice=originalFixture.app->GetDevicesUI().AddDevice("myide2",original);
		AT_PORTABLE_TEST_ASSERT(context,originalDevice);
		ATPropertySet originalActual;
		originalDevice->GetSettings(originalActual);
		AT_PORTABLE_TEST_ASSERT(context,originalActual.GetUint32("cpldver")==1);
		[originalAutomation release];

		StorageConfigFixture updatedFixture;
		ATPropertySet updated;
		updated.SetUint32("cpldver",3);
		updated.SetString("unrelated",L"kept-too");
		ATStorageConfigAutomation *updatedAutomation=[[ATStorageConfigAutomation alloc] init];
		updatedAutomation->mTag=[@"cpldver" copy];
		updatedAutomation->mSelection=1;
		const bool acceptedUpdated=ConfigureStorage(updatedFixture,"myide2",updated,updatedAutomation,@selector(run:));
		AT_PORTABLE_TEST_ASSERT(context,acceptedUpdated&&updatedAutomation->mOpened&&!updatedAutomation->mTimedOut&&updatedAutomation->mInitialSelection==1&&updatedAutomation->mChoiceCount==2);
		AT_PORTABLE_TEST_ASSERT(context,updated.GetUint32("cpldver")==2&&!wcscmp(updated.GetString("unrelated",L""),L"kept-too"));
		auto updatedDevice=updatedFixture.app->GetDevicesUI().AddDevice("myide2",updated);
		AT_PORTABLE_TEST_ASSERT(context,updatedDevice);
		ATPropertySet updatedActual;
		updatedDevice->GetSettings(updatedActual);
		AT_PORTABLE_TEST_ASSERT(context,updatedActual.GetUint32("cpldver")==2);
		[updatedAutomation release];

		StorageConfigFixture cancelFixture;
		ATPropertySet cancelled;
		cancelled.SetUint32("cpldver",1);
		cancelled.SetString("unrelated",L"exact");
		ATStorageConfigAutomation *cancelAutomation=[[ATStorageConfigAutomation alloc] init];
		cancelAutomation->mTag=[@"cpldver" copy];
		cancelAutomation->mSelection=1;
		cancelAutomation->mCancel=YES;
		const bool acceptedCancel=ConfigureStorage(cancelFixture,"myide2",cancelled,cancelAutomation,@selector(run:));
		AT_PORTABLE_TEST_ASSERT(context,!acceptedCancel&&cancelAutomation->mOpened&&!cancelAutomation->mTimedOut&&cancelled.GetUint32("cpldver")==1&&!wcscmp(cancelled.GetString("unrelated",L""),L"exact"));
		[cancelAutomation release];
	}
	return true;
}

bool ATTestAltirraDiskDriveFullMacIdsAndDevices(ATPortableTestContext& context) {
	@autoreleasepool {
		static const char *const tags[]={
			"diskdrive810","diskdrive810archiver","diskdrive1050","diskdriveusdoubler",
			"diskdrivespeedy1050","diskdrivehappy1050","diskdrivesuperarchiver","diskdrivesuperarchiverbw",
			"diskdrivetoms1050","diskdrive1050duplicator","diskdrivetygrys1050","diskdrive1050turbo",
			"diskdrive1050turboii","diskdriveisplate","diskdriveindusgt","diskdrivexf551",
			"diskdrive810turbo","diskdrivespeedyxf"
		};
		for(size_t i=0;i<sizeof(tags)/sizeof(tags[0]);++i) {
			StorageConfigFixture fixture;
			ATPropertySet props;
			props.SetUint32("id",UINT32_MAX);
			ATStorageConfigAutomation *automation=[[ATStorageConfigAutomation alloc] init];
			automation->mTag=[@"id" copy];
			automation->mSelection=(NSInteger)(i&3);
			const bool accepted=ConfigureStorage(fixture,tags[i],props,automation,@selector(run:));
			AT_PORTABLE_TEST_ASSERT(context,accepted&&automation->mOpened&&!automation->mTimedOut&&automation->mInitialSelection==3&&automation->mChoiceCount==4);
			AT_PORTABLE_TEST_ASSERT(context,props.GetUint32("id")==((uint32)i&3));
			[automation release];
		}

		StorageConfigFixture cancelFixture;
		ATPropertySet cancelled;
		cancelled.SetUint32("id",UINT32_MAX);
		cancelled.SetBool("slow",true);
		cancelled.SetBool("wpenable",true);
		cancelled.SetString("unrelated",L"keep");
		ATStorageConfigAutomation *cancelAutomation=[[ATStorageConfigAutomation alloc] init];
		cancelAutomation->mTag=[@"id" copy];
		cancelAutomation->mSelection=1;
		cancelAutomation->mCancel=YES;
		const bool acceptedCancel=ConfigureStorage(cancelFixture,"diskdrivehappy1050",cancelled,cancelAutomation,@selector(run:));
		AT_PORTABLE_TEST_ASSERT(context,!acceptedCancel&&cancelAutomation->mOpened&&!cancelAutomation->mTimedOut&&cancelled.GetUint32("id")==UINT32_MAX&&cancelled.GetBool("slow")&&cancelled.GetBool("wpenable")&&!wcscmp(cancelled.GetString("unrelated",L""),L"keep"));
		[cancelAutomation release];

		StorageConfigFixture actualFixture;
		ATPropertySet actualProps;
		actualProps.SetUint32("id",3);
		actualProps.SetBool("slow",true);
		actualProps.SetBool("wpenable",true);
		actualProps.SetBool("wpdisable",false);
		actualProps.SetString("unrelated",L"preserved");
		ATStorageConfigAutomation *actualAutomation=[[ATStorageConfigAutomation alloc] init];
		actualAutomation->mTag=[@"id" copy];
		actualAutomation->mSelection=3;
		const bool acceptedActual=ConfigureStorage(actualFixture,"diskdrivehappy1050",actualProps,actualAutomation,@selector(run:));
		AT_PORTABLE_TEST_ASSERT(context,acceptedActual&&actualAutomation->mOpened&&!actualAutomation->mTimedOut&&actualProps.GetUint32("id")==3);
		auto device=actualFixture.app->GetDevicesUI().AddDevice("diskdrivehappy1050",actualProps);
		AT_PORTABLE_TEST_ASSERT(context,device);
		ATPropertySet actual;
		device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context,actual.GetUint32("id")==3&&actual.GetBool("slow")&&actual.GetBool("wpenable")&&!actual.GetBool("wpdisable"));
		AT_PORTABLE_TEST_ASSERT(context,!wcscmp(actualProps.GetString("unrelated",L""),L"preserved"));
		[actualAutomation release];
	}
	return true;
}
