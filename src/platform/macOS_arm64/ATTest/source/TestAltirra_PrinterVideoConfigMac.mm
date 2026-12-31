#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <devicemanager.h>
#include <at/atcore/propertyset.h>
#include <at/atdevices/parfilewriter.h>
#include <at/attest/portabletest.h>
#include <vd2/system/Error.h>
#include <vd2/system/strutil.h>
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
struct TempDirectory {
	NSString *path=nil;
	TempDirectory() {
		path=[[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString] copy];
		[[NSFileManager defaultManager] createDirectoryAtPath:path withIntermediateDirectories:YES attributes:nil error:nil];
	}
	~TempDirectory() { [[NSFileManager defaultManager] removeItemAtPath:path error:nil]; [path release]; }
	// The form preserves typed text; filesystem paths may use decomposed Unicode.
	VDStringW WidePath(NSString *file) const { return VDTextU8ToW(file.UTF8String,-1); }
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
bool ContainsString(NSView *view,NSString *text) {
	if([view isKindOfClass:NSTextField.class] && [((NSTextField *)view).stringValue containsString:text]) return true;
	for(NSView *child in view.subviews) if(ContainsString(child,text)) return true;
	return false;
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

@interface ATPrinterVideoConfigAutomation : NSObject {
@public
	NSInteger mPhase;
	NSInteger mTicks;
	BOOL mCancel;
	BOOL mDidOpen;
	BOOL mTimedOut;
	BOOL mSawBrowseTarget;
	BOOL mSawRequiredPathError;
	NSString *mPath;
	NSString *mInitialValue;
	NSString *mMinValue;
	NSString *mMidValue;
	NSString *mMaxValue;
}
-(void)runSlider:(NSTimer *)timer;
-(void)runRequiredPath:(NSTimer *)timer;
-(void)dealloc;
@end

@implementation ATPrinterVideoConfigAutomation
-(void)runSlider:(NSTimer *)timer {
	++mTicks;
	NSWindow *window=NSApp.modalWindow;
	NSSlider *slider=(NSSlider *)FindView(window.contentView,@"brightness");
	NSTextField *value=(NSTextField *)FindView(window.contentView,@"brightness.value");
	if(!slider || !value) {
		if(mTicks>300) {
			mTimedOut=YES;
			if(NSButton *cancel=FindButton(window.contentView,@"Cancel")) [cancel performClick:nil];
			else [NSApp stopModalWithCode:NSModalResponseCancel];
			[timer invalidate];
		}
		return;
	}
	mDidOpen=YES;
	if(mPhase) return;
	mInitialValue=[value.stringValue copy];
	slider.doubleValue=0;
	[NSApp sendAction:slider.action to:slider.target from:slider];
	mMinValue=[value.stringValue copy];
	slider.doubleValue=50;
	[NSApp sendAction:slider.action to:slider.target from:slider];
	mMidValue=[value.stringValue copy];
	slider.doubleValue=100;
	[NSApp sendAction:slider.action to:slider.target from:slider];
	mMaxValue=[value.stringValue copy];
	slider.doubleValue=mCancel?20:73;
	[NSApp sendAction:slider.action to:slider.target from:slider];
	mPhase=1;
	[FindButton(window.contentView,mCancel?@"Cancel":@"OK") performClick:nil];
	mPhase=2;
	[timer invalidate];
}
-(void)runRequiredPath:(NSTimer *)timer {
	++mTicks;
	NSWindow *window=NSApp.modalWindow;
	NSTextField *pathField=(NSTextField *)FindView(window.contentView,@"path");
	NSButton *textMode=(NSButton *)FindView(window.contentView,@"text_mode");
	if(!pathField || !textMode) {
		if(mPhase==1 && ContainsString(window.contentView,@"Output path: enter a value.")) {
			mSawRequiredPathError=YES;
			if(NSButton *ok=FindButton(window.contentView,@"OK")) {
				mPhase=2;
			[ok performClick:nil];
			}
		}
		if(mTicks>300 && !mTimedOut) {
			mTimedOut=YES;
			if(NSButton *cancel=FindButton(window.contentView,@"Cancel")) [cancel performClick:nil];
			else if(NSButton *ok=FindButton(window.contentView,@"OK")) [ok performClick:nil];
			else [NSApp stopModalWithCode:NSModalResponseCancel];
			[timer invalidate];
		}
		return;
	}
	mDidOpen=YES;
	if(mPhase==0) {
		NSButton *browse=FindButton(window.contentView,@"Browse…");
		mSawBrowseTarget=browse && browse.action==@selector(browse:);
		mPhase=1;
		[FindButton(window.contentView,@"OK") performClick:nil];
		return;
	}
	if(mPhase==2) {
		pathField.stringValue=mPath ?: @"";
		textMode.state=NSControlStateValueOn;
		mPhase=3;
		[FindButton(window.contentView,@"OK") performClick:nil];
		mPhase=4;
		[timer invalidate];
	}
}
-(void)dealloc {
	[mPath release];
	[mInitialValue release];
	[mMinValue release];
	[mMidValue release];
	[mMaxValue release];
	[super dealloc];
}
@end

bool ATTestAltirraComputerEyesMacSliderCommitAndCancel(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f;
		ATPropertySet properties;
		ATPrinterVideoConfigAutomation *automation=[[ATPrinterVideoConfigAutomation alloc] init];
		const bool accepted=Configure(f.Manager(),"computereyes",properties,automation,@selector(runSlider:));
		AT_PORTABLE_TEST_ASSERT(context,accepted&&automation->mDidOpen&&!automation->mTimedOut&&automation->mInitialValue&&[automation->mInitialValue isEqualToString:@"0"]&&[automation->mMinValue isEqualToString:@"-50"]&&[automation->mMidValue isEqualToString:@"0"]&&[automation->mMaxValue isEqualToString:@"50"]&&properties.GetUint32("brightness")==73);
		auto device=f.app->GetDevicesUI().AddDevice("computereyes",properties);
		AT_PORTABLE_TEST_ASSERT(context,device);
		ATPropertySet actual;
		device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context,actual.GetUint32("brightness")==73);
		[automation release];
		automation=[[ATPrinterVideoConfigAutomation alloc] init];
		automation->mCancel=YES;
		ATPropertySet unchanged;
		unchanged.SetUint32("brightness",20);
		const bool cancelled=Configure(f.Manager(),"computereyes",unchanged,automation,@selector(runSlider:));
		AT_PORTABLE_TEST_ASSERT(context,!cancelled&&unchanged.GetUint32("brightness")==20);
		[automation release];
		automation=[[ATPrinterVideoConfigAutomation alloc] init];
		automation->mCancel=YES;
		ATPropertySet outOfRange;
		outOfRange.SetUint32("brightness",UINT32_MAX);
		const bool cancelledOutOfRange=Configure(f.Manager(),"computereyes",outOfRange,automation,@selector(runSlider:));
		AT_PORTABLE_TEST_ASSERT(context,!cancelledOutOfRange&&automation->mInitialValue&&[automation->mInitialValue isEqualToString:@"50"]&&outOfRange.GetUint32("brightness")==UINT32_MAX);
		[automation release];
	}
	return true;
}

bool ATTestAltirraParFileWriterMacRequiredPathAndOutput(ATPortableTestContext& context) {
	@autoreleasepool {
		TempDirectory files;
		Fixture f;
		NSString *path=[files.path stringByAppendingPathComponent:@"drukarka-zażółć-🛰.txt"];
		ATPropertySet properties;
		ATPrinterVideoConfigAutomation *automation=[[ATPrinterVideoConfigAutomation alloc] init];
		automation->mPath=[path copy];
		const bool accepted=Configure(f.Manager(),"parfilewriter",properties,automation,@selector(runRequiredPath:));
		AT_PORTABLE_TEST_ASSERT(context,accepted&&automation->mDidOpen&&!automation->mTimedOut&&automation->mSawRequiredPathError&&automation->mSawBrowseTarget&&automation->mPhase==4);
		AT_PORTABLE_TEST_ASSERT(context,!std::wcscmp(properties.GetString("path"),files.WidePath(path).c_str()));
		AT_PORTABLE_TEST_ASSERT(context,properties.GetBool("text_mode",false));
		auto device=f.app->GetDevicesUI().AddDevice("parfilewriter",properties);
		AT_PORTABLE_TEST_ASSERT(context,device);
		auto *writer=static_cast<ATDeviceFileWriter *>(device.get());
		static constexpr uint8 raw[]={ 'A','\r','\n','B','\n','C',0x9B,'D' };
		writer->WriteRaw(raw,sizeof raw);
		static constexpr uint8 expected[]={ 'A','\r','\n','B','\r','\n','C','\r','\n','D' };
		NSData *data=[NSData dataWithContentsOfFile:path];
		AT_PORTABLE_TEST_ASSERT(context,data&&data.length==sizeof expected&&!std::memcmp(data.bytes,expected,sizeof expected));
		[automation release];
	}
	return true;
}
