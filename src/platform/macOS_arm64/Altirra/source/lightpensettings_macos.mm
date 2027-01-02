#import <AppKit/AppKit.h>
#include <lightpensettings_macos.h>
#include <application_macos.h>
#include <lightpensettings.h>
#include <vd2/system/strutil.h>
#include <algorithm>
#include <cstdint>

namespace {
NSString *WideString(const wchar_t *text) {
	const VDStringA utf8=VDTextWToU8(text ? text : L"",-1);
	return [NSString stringWithUTF8String:utf8.c_str()] ?: @"";
}
VDStringW FieldText(NSTextField *field) {
	const char *utf8=field.stringValue.UTF8String;
	return VDTextU8ToW(utf8 ? utf8 : "",-1);
}
void ParseFields(NSTextField **fields,int noiseIndex,ATLightPenSettings& settings,unsigned *invalidField) {
	const VDStringW gunX=FieldText(fields[0]);
	const VDStringW gunY=FieldText(fields[1]);
	const VDStringW penX=FieldText(fields[2]);
	const VDStringW penY=FieldText(fields[3]);
	ATParseLightPenSettings(gunX.c_str(),gunY.c_str(),penX.c_str(),penY.c_str(),noiseIndex,settings,invalidField);
}
bool ParseField(NSTextField *field,unsigned index,int32& value) {
	const VDStringW text=FieldText(field);
	const wchar_t *values[]={L"0",L"0",L"0",L"0"};
	values[index]=text.c_str();
	ATLightPenSettings settings {};
	if(!ATParseLightPenSettings(values[0],values[1],values[2],values[3],0,settings)) return false;
	value=index==0 ? settings.mGunAdjust.x : index==1 ? settings.mGunAdjust.y : index==2 ? settings.mPenAdjust.x : settings.mPenAdjust.y;
	return true;
}

const wchar_t *const kFieldNames[]={L"Light gun horizontal",L"Light gun vertical",L"Light pen horizontal",L"Light pen vertical"};
NSString *ValidationText(unsigned field) {
	if(field<4) return [NSString stringWithFormat:@"%s must be a signed 32-bit integer.",WideString(kFieldNames[field]).UTF8String];
	if(field==4) return @"Choose a valid noise mode.";
	return @"The settings could not be applied.";
}
}

@interface ATLightPenSettingsDialogController : NSObject <NSWindowDelegate> {
@public
	vdrefptr<ATMacApplication> mpApplication;
	NSWindow *mpWindow;
	NSStackView *mpStack;
	NSTextField *mpFields[4];
	NSStepper *mpSteppers[4];
	double mStepperValues[4];
	NSPopUpButton *mpNoiseMode;
	NSTextField *mpValidation;
	BOOL mbAccepted;
}
-(void)resizeToFit;
-(void)fieldEdited:(id)sender;
-(void)stepperChanged:(id)sender;
-(void)accept:(id)sender;
-(void)cancel:(id)sender;
-(void)checkLifetime:(NSTimer *)timer;
-(void)parentWindowWillClose:(NSNotification *)notification;
@end

@implementation ATLightPenSettingsDialogController
-(BOOL)applicationIsLive { return mpApplication && mpApplication->GetWindow().IsValid(); }
-(void)resizeToFit {
	[mpWindow.contentView layoutSubtreeIfNeeded];
	const CGFloat height=std::max<CGFloat>(330,mpStack.fittingSize.height+36);
	if(mpWindow.contentView.bounds.size.height<height) [mpWindow setContentSize:NSMakeSize(470,height)];
	[mpWindow.contentView layoutSubtreeIfNeeded];
}
-(void)showValidation:(unsigned)field {
	mpValidation.stringValue=ValidationText(field);
	[self resizeToFit];
	if(field<4) { [mpWindow makeFirstResponder:mpFields[field]]; [mpFields[field] selectText:nil]; }
	else if(field==4) [mpWindow makeFirstResponder:mpNoiseMode];
}
-(void)fieldEdited:(id)sender {
	for(unsigned i=0;i<4;++i) {
		if(sender!=mpFields[i]) continue;
		int32 value=0;
		if(ParseField(mpFields[i],i,value)) {
			const double shown=(i==1 || i==3) ? -(double)value : (double)value;
			mpSteppers[i].doubleValue=std::clamp<double>(shown,-64.0,64.0);
			mStepperValues[i]=mpSteppers[i].doubleValue;
		}
		return;
	}
}
-(void)stepperChanged:(id)sender {
	for(unsigned i=0;i<4;++i) {
		if(sender!=mpSteppers[i]) continue;
		const double requested=mpSteppers[i].doubleValue;
		const double prior=mStepperValues[i];
		mStepperValues[i]=requested;
		if(requested==prior) return;
		int32 value=0;
		ParseField(mpFields[i],i,value);
		int delta=requested>prior ? 1 : -1;
		if(i==1 || i==3) delta=-delta;
		const int32 adjusted=(int32)std::clamp<int64>((int64)value+delta,-64,64);
		mpFields[i].stringValue=[NSString stringWithFormat:@"%d",adjusted];
		const double shown=(i==1 || i==3) ? -(double)adjusted : (double)adjusted;
		mpSteppers[i].doubleValue=shown;
		mStepperValues[i]=shown;
		return;
	}
}
-(void)accept:(id)sender {
	if(![self applicationIsLive]) { [self cancel:nil]; return; }
	[mpWindow makeFirstResponder:nil];
	ATLightPenSettings settings {};
	unsigned invalid=0xFFFFFFFFU;
	ParseFields(mpFields,(int)mpNoiseMode.indexOfSelectedItem,settings,&invalid);
	if(invalid!=0xFFFFFFFFU) { [self showValidation:invalid]; return; }
	if(!mpApplication->SetLightPenSettings(settings)) { [self showValidation:5]; return; }
	mpValidation.stringValue=@"";
	mbAccepted=YES;
	if(NSApp.modalWindow==mpWindow) [NSApp stopModalWithCode:NSModalResponseOK];
	[mpWindow orderOut:nil];
}
-(void)cancel:(id)sender {
	mbAccepted=NO;
	if(NSApp.modalWindow==mpWindow) [NSApp stopModalWithCode:NSModalResponseCancel];
	[mpWindow orderOut:nil];
}
-(BOOL)windowShouldClose:(id)sender { [self cancel:nil]; return YES; }
-(void)checkLifetime:(NSTimer *)timer {
	if(![self applicationIsLive]) { [self cancel:nil]; [timer invalidate]; }
}
-(void)parentWindowWillClose:(NSNotification *)notification { [self cancel:nil]; }
-(void)windowWillClose:(NSNotification *)notification { if(notification.object==mpWindow) [self cancel:nil]; }
@end

bool ATUIShowMacLightPenSettingsDialog(ATMacApplication& application) {
	vdrefptr<ATMacApplication> pin(&application);
	if(!pin->GetWindow().IsValid() || !pin->AreFilePanelsAllowed()) return false;
	@autoreleasepool {
		NSWindow *parent=(NSWindow *)pin->GetWindow().GetWindowHandle();
		if(!parent || !parent.visible) return false;
		ATLightPenSettingsDialogController *controller=[[[ATLightPenSettingsDialogController alloc] init] autorelease];
		controller->mpApplication=pin;
		NSWindow *window=[[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,470,330)
			styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO] autorelease];
		controller->mpWindow=window; window.delegate=controller; window.releasedWhenClosed=NO;
		window.title=@"Light Pen/Gun Configuration"; window.identifier=@"altirra.lightpen.settings";
		id parentObserver=[[NSNotificationCenter defaultCenter] addObserverForName:NSWindowWillCloseNotification object:parent
			queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification *) { [controller parentWindowWillClose:nil]; }];
		NSView *content=window.contentView;
		NSStackView *stack=[NSStackView stackViewWithViews:@[]]; stack.orientation=NSUserInterfaceLayoutOrientationVertical;
		stack.alignment=NSLayoutAttributeLeading; stack.spacing=12; stack.translatesAutoresizingMaskIntoConstraints=NO;
		controller->mpStack=stack; [content addSubview:stack];
		[NSLayoutConstraint activateConstraints:@[[stack.leadingAnchor constraintEqualToAnchor:content.leadingAnchor constant:20],
			[stack.trailingAnchor constraintEqualToAnchor:content.trailingAnchor constant:-20],
			[stack.topAnchor constraintEqualToAnchor:content.topAnchor constant:18]]];
		NSTextField *description=[NSTextField wrappingLabelWithString:@"Different hardware and games vary in light pen/gun positioning. Tweak adjustment values so that the emulation cursor matches target indicators in the game. You can also use the Recalibrate option to do this interactively."];
		description.maximumNumberOfLines=0; description.preferredMaxLayoutWidth=425; [stack addArrangedSubview:description];
		const ATLightPenSettings initial=pin->GetLightPenSettings();
		auto makeField=[&](unsigned index,int32 value,NSString *identifier,NSString *stepperIdentifier) {
			NSStackView *group=[NSStackView stackViewWithViews:@[]]; group.orientation=NSUserInterfaceLayoutOrientationHorizontal; group.spacing=5;
			NSTextField *field=[NSTextField textFieldWithString:[NSString stringWithFormat:@"%d",value]];
			field.identifier=identifier; field.accessibilityLabel=WideString(kFieldNames[index]); field.alignment=NSTextAlignmentRight; field.target=controller; field.action=@selector(fieldEdited:);
			NSLayoutConstraint *fieldWidth=[field.widthAnchor constraintEqualToConstant:106]; fieldWidth.active=YES;
			NSStepper *stepper=[[[NSStepper alloc] initWithFrame:NSZeroRect] autorelease]; stepper.identifier=stepperIdentifier; stepper.accessibilityLabel=WideString(kFieldNames[index]);
			stepper.minValue=-64; stepper.maxValue=64; stepper.increment=1; stepper.valueWraps=NO; stepper.target=controller; stepper.action=@selector(stepperChanged:);
			const double shown=(index==1 || index==3) ? -(double)value : (double)value;
			controller->mpFields[index]=field; controller->mpSteppers[index]=stepper; controller->mStepperValues[index]=std::clamp<double>(shown,-64.0,64.0); stepper.doubleValue=controller->mStepperValues[index];
			[group addArrangedSubview:field]; [group addArrangedSubview:stepper];
			return group;
		};
		NSGridView *grid=[NSGridView gridViewWithViews:@[
			@[[NSTextField labelWithString:@""],[NSTextField labelWithString:@"Horizontal"],[NSTextField labelWithString:@"Vertical"]],
			@[[NSTextField labelWithString:@"Light gun"],makeField(0,initial.mGunAdjust.x,@"altirra.lightpen.gunX",@"altirra.lightpen.gunX.Stepper"),makeField(1,initial.mGunAdjust.y,@"altirra.lightpen.gunY",@"altirra.lightpen.gunY.Stepper")],
			@[[NSTextField labelWithString:@"Light pen"],makeField(2,initial.mPenAdjust.x,@"altirra.lightpen.penX",@"altirra.lightpen.penX.Stepper"),makeField(3,initial.mPenAdjust.y,@"altirra.lightpen.penY",@"altirra.lightpen.penY.Stepper")]
		]];
		grid.rowSpacing=9; grid.columnSpacing=12; grid.translatesAutoresizingMaskIntoConstraints=NO; [stack addArrangedSubview:grid];
		NSStackView *noiseRow=[NSStackView stackViewWithViews:@[]]; noiseRow.orientation=NSUserInterfaceLayoutOrientationHorizontal; noiseRow.alignment= NSLayoutAttributeCenterY; noiseRow.spacing=12;
		[noiseRow addArrangedSubview:[NSTextField labelWithString:@"Noise mode"]];
		NSPopUpButton *noise=[[[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO] autorelease]; noise.identifier=@"altirra.lightpen.noiseMode";
		for(int i=0;i<3;++i) [noise addItemWithTitle:WideString(ATGetLightPenNoiseModeLabel(i))];
		const int initialNoise=(int)initial.mNoiseMode;
		[noise selectItemAtIndex:initialNoise>=0 && initialNoise<noise.numberOfItems ? initialNoise : 0];
		controller->mpNoiseMode=noise; [noiseRow addArrangedSubview:noise]; [stack addArrangedSubview:noiseRow];
		NSTextField *validation=[NSTextField wrappingLabelWithString:@""]; validation.identifier=@"altirra.lightpen.validation"; validation.textColor=NSColor.systemRedColor; validation.maximumNumberOfLines=0; validation.preferredMaxLayoutWidth=420; controller->mpValidation=validation; [stack addArrangedSubview:validation];
		NSStackView *buttons=[NSStackView stackViewWithViews:@[]]; buttons.orientation=NSUserInterfaceLayoutOrientationHorizontal; buttons.alignment=NSLayoutAttributeCenterY; buttons.spacing=8;
		NSButton *ok=[NSButton buttonWithTitle:@"OK" target:controller action:@selector(accept:)]; ok.identifier=@"altirra.lightpen.ok"; ok.keyEquivalent=@"\r";
		NSButton *cancel=[NSButton buttonWithTitle:@"Cancel" target:controller action:@selector(cancel:)]; cancel.identifier=@"altirra.lightpen.cancel"; cancel.keyEquivalent=@"\e";
		[buttons addArrangedSubview:ok]; [buttons addArrangedSubview:cancel]; [stack addArrangedSubview:buttons];
		[controller resizeToFit];
		[window center]; [window makeKeyAndOrderFront:nil]; [window makeFirstResponder:controller->mpFields[0]];
		NSTimer *timer=[NSTimer timerWithTimeInterval:0.05 target:controller selector:@selector(checkLifetime:) userInfo:nil repeats:YES];
		for(NSRunLoopMode mode in @[NSRunLoopCommonModes,NSModalPanelRunLoopMode,NSDefaultRunLoopMode]) [NSRunLoop.mainRunLoop addTimer:timer forMode:mode];
		const NSInteger response=[NSApp runModalForWindow:window];
		[timer invalidate]; [[NSNotificationCenter defaultCenter] removeObserver:parentObserver];
		if(window.visible) [window close];
		return response==NSModalResponseOK && controller->mbAccepted && pin && pin->GetWindow().IsValid();
	}
}
