#import <AppKit/AppKit.h>
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <uiconfgeneric.h>
#include <cwchar>

bool ATUIConfDevPipeSerial(VDGUIHandle, ATPropertySet&);

namespace {
NSView *FindView(NSView *view, NSString *identifier) {
	if ([view.identifier isEqualToString:identifier]) return view;
	for (NSView *child in view.subviews) if (NSView *found=FindView(child,identifier)) return found;
	return nil;
}
NSButton *FindButton(NSView *view, NSString *title) {
	if ([view isKindOfClass:[NSButton class]] && [((NSButton *)view).title isEqualToString:title]) return (NSButton *)view;
	for (NSView *child in view.subviews) if (NSButton *found=FindButton(child,title)) return found;
	return nil;
}
}
@interface ATGenericConfigDialogAutomation : NSObject { @public NSString *pipeName; NSString *baud; NSString *toggleIdentifier; BOOL toggleOff; BOOL cancel; NSInteger phase; NSInteger observedBaud; }
-(void)run:(NSTimer *)timer;
-(void)runInvalid:(NSTimer *)timer;
@end
@implementation ATGenericConfigDialogAutomation
-(void)runInvalid:(NSTimer *)timer {
	NSWindow *window=NSApp.modalWindow ?: NSApp.keyWindow;
	if(phase==0){NSTextField *field=(NSTextField *)FindView(window.contentView,@"bounded");if(field)field.stringValue=@"99";[FindButton(window.contentView,@"OK") performClick:nil];phase=1;return;}
	if(phase==1){[FindButton(window.contentView,@"OK") performClick:nil];phase=2;return;}
	if(phase==2){NSTextField *field=(NSTextField *)FindView(window.contentView,@"bounded");if(field)field.stringValue=@"7";[FindButton(window.contentView,@"OK") performClick:nil];phase=3;[timer invalidate];}
}
-(void)run:(NSTimer *)timer {
	NSWindow *window=NSApp.modalWindow ?: NSApp.keyWindow;
	NSTextField *name=(NSTextField *)FindView(window.contentView,@"pipe_name");
	NSTextField *rate=(NSTextField *)FindView(window.contentView,@"baud_rate");
	if(rate) observedBaud=rate.integerValue;
	if(name&&pipeName)name.stringValue=pipeName;
	if(rate&&baud)rate.stringValue=baud;
	if(toggleOff&&toggleIdentifier)if(NSButton *toggle=(NSButton *)FindView(window.contentView,toggleIdentifier))toggle.state=NSControlStateValueOff;
	NSButton *button=FindButton(window.contentView,cancel?@"Cancel":@"OK");
	if(button) {
		[timer invalidate];
		[button performClick:nil];
	}
}
@end

bool ATTestAltirraGenericConfigMacCommit(ATPortableTestContext& context) {
	@autoreleasepool {
		[NSApplication sharedApplication];
		ATPropertySet properties;
		properties.SetString("pipe_name",L"Original");
		properties.SetInt32("baud_rate",9600);
		ATGenericConfigDialogAutomation *automation=[[ATGenericConfigDialogAutomation alloc]init];
		automation->pipeName=@"serial-🚀";automation->baud=@"115200";
		NSTimer *timer=[NSTimer timerWithTimeInterval:0.1 target:automation selector:@selector(run:) userInfo:nil repeats:YES];[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
		[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSModalPanelRunLoopMode];
		bool accepted=ATUIConfDevPipeSerial(nullptr,properties);
		AT_PORTABLE_TEST_ASSERT(context,accepted);
		AT_PORTABLE_TEST_ASSERT(context,!wcscmp(properties.GetString("pipe_name"),L"serial-🚀")&&properties.GetInt32("baud_rate")==115200);
		[automation release];
	}
	return true;
}

bool ATTestAltirraGenericConfigMacCancelIsTransactional(ATPortableTestContext& context) {
	@autoreleasepool {
		[NSApplication sharedApplication];
		ATPropertySet properties;
		properties.SetString("pipe_name",L"KeepMe");
		properties.SetInt32("baud_rate",38400);
		ATGenericConfigDialogAutomation *automation=[[ATGenericConfigDialogAutomation alloc]init];
		automation->pipeName=@"DiscardMe";automation->baud=@"57600";automation->cancel=YES;
		NSTimer *timer=[NSTimer timerWithTimeInterval:0.1 target:automation selector:@selector(run:) userInfo:nil repeats:YES];[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
		[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSModalPanelRunLoopMode];
		bool accepted=ATUIConfDevPipeSerial(nullptr,properties);
		AT_PORTABLE_TEST_ASSERT(context,!accepted);
		AT_PORTABLE_TEST_ASSERT(context,!wcscmp(properties.GetString("pipe_name"),L"KeepMe")&&properties.GetInt32("baud_rate")==38400);
		[automation release];
	}
	return true;
}

bool ATTestAltirraGenericConfigMacDefaultRemoval(ATPortableTestContext& context) {
	@autoreleasepool {
		[NSApplication sharedApplication];
		ATPropertySet properties;
		properties.SetBool("enabled",true);
		properties.SetString("unbound",L"preserved");
		ATGenericConfigDialogAutomation *automation=[[ATGenericConfigDialogAutomation alloc]init];
		automation->toggleIdentifier=@"enabled";automation->toggleOff=YES;
		NSTimer *timer=[NSTimer timerWithTimeInterval:0.1 target:automation selector:@selector(run:) userInfo:nil repeats:YES];
		[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
		[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSModalPanelRunLoopMode];
		bool accepted=ATUIShowDialogGenericConfig(nullptr,properties,L"Defaults",[](IATUIConfigView& view) {
			view.AddCheckbox().SetText(L"Enabled").SetDefault(false).SetTag("enabled");
		});
		AT_PORTABLE_TEST_ASSERT(context,accepted);
		bool enabled=true;
		AT_PORTABLE_TEST_ASSERT(context,!properties.TryGetBool("enabled",enabled)&&!properties.GetBool("enabled",false));
		AT_PORTABLE_TEST_ASSERT(context,!wcscmp(properties.GetString("unbound"),L"preserved"));
		[automation release];
	}
	return true;
}

bool ATTestAltirraGenericConfigMacValidationStaysOpen(ATPortableTestContext& context) {
	@autoreleasepool {
		[NSApplication sharedApplication];
		ATPropertySet properties;
		properties.SetInt32("bounded",5);
		ATGenericConfigDialogAutomation *automation=[[ATGenericConfigDialogAutomation alloc]init];
		NSTimer *timer=[NSTimer timerWithTimeInterval:0.1 target:automation selector:@selector(runInvalid:) userInfo:nil repeats:YES];
		[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
		[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSModalPanelRunLoopMode];
		bool accepted=ATUIShowDialogGenericConfig(nullptr,properties,L"Bounded integer",[](IATUIConfigView& view) {
			view.AddIntEdit().SetRange(1,10).SetDefault(5).SetLabel(L"Value").SetTag("bounded");
		});
		AT_PORTABLE_TEST_ASSERT(context,accepted&&automation->phase==3&&properties.GetInt32("bounded")==7);
		[automation release];
	}
	return true;
}

bool ATTestAltirraGenericConfigMacControllerInitialValues(ATPortableTestContext& context) {
	@autoreleasepool {
		[NSApplication sharedApplication];
		struct Controller final : IATUIConfigController {
			IATUIConfigIntEditView *field=nullptr;
			void BuildDialog(IATUIConfigView& view) override {
				field=&view.AddIntEdit();
				field->SetRange(1,100).SetDefault(5).SetValue(23).SetTag("baud_rate");
			}
		} controller;
		ATGenericConfigDialogAutomation *automation=[[ATGenericConfigDialogAutomation alloc]init];
		NSTimer *timer=[NSTimer timerWithTimeInterval:0.1 target:automation selector:@selector(run:) userInfo:nil repeats:YES];
		[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
		[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSModalPanelRunLoopMode];
		bool accepted=ATUIShowDialogGenericConfig(nullptr,controller);
		const NSInteger initialValue=automation->observedBaud;
		[automation release];
		AT_PORTABLE_TEST_ASSERT(context,accepted && initialValue==23);
	}
	return true;
}
