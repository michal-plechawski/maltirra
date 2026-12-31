#import <AppKit/AppKit.h>
#include <captionsettings_macos.h>
#include <application_macos.h>
#include <uicaptionupdater.h>
#include <string>
#include <algorithm>
#include <cstring>

namespace {
NSString *CaptionString(const char *text) {
	return text ? [NSString stringWithUTF8String:text] : @"";
}

NSString *CaptionErrorLocation(const char *text, uint32 errorPos) {
	const size_t length=text ? std::min<size_t>(std::strlen(text),errorPos) : 0;
	NSString *prefix=[[[NSString alloc] initWithBytes:text ? text : "" length:length encoding:NSUTF8StringEncoding] autorelease] ?: @"";
	prefix=[[prefix stringByReplacingOccurrencesOfString:@"\r\n" withString:@"\n"] stringByReplacingOccurrencesOfString:@"\r" withString:@"\n"];
	NSArray<NSString *> *lines=[prefix componentsSeparatedByString:@"\n"];
	const NSUInteger line=lines.count;
	__block NSUInteger column=1;
	NSString *last=lines.lastObject;
	[last enumerateSubstringsInRange:NSMakeRange(0,last.length) options:NSStringEnumerationByComposedCharacterSequences
		usingBlock:^(NSString *,NSRange,NSRange,BOOL *) { ++column; }];
	return [NSString stringWithFormat:@"Invalid title template at line %lu, column %lu.",(unsigned long)line,(unsigned long)column];
}
}

bool ATUIShowMacCaptionTemplateDialog(ATMacApplication& application) {
	vdrefptr<ATMacApplication> pin(&application);
	if(!pin->GetWindow().IsValid()) return false;
	std::string draft=pin->GetWindowCaptionTemplate();
	if(draft.empty()) draft=ATUIGetDefaultWindowCaptionTemplate();
	for(;;) {
		if(!pin || !pin->GetWindow().IsValid()) return false;
		NSAlert *alert=[[[NSAlert alloc] init] autorelease];
		alert.messageText=@"Window Title Template";
		alert.informativeText=@"Use expressions and quoted strings. Variables include mainTitle, hardwareType, videoType, memorytype, frame, fps, and hostCpu.";
		[alert addButtonWithTitle:@"Apply"];
		[alert addButtonWithTitle:@"Cancel"];
		[alert addButtonWithTitle:@"Restore Default"];
		NSScrollView *scroll=[[[NSScrollView alloc] initWithFrame:NSMakeRect(0,0,480,132)] autorelease];
		scroll.hasVerticalScroller=YES; scroll.borderType=NSBezelBorder; scroll.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
		NSTextView *editor=[[[NSTextView alloc] initWithFrame:NSMakeRect(0,0,480,132)] autorelease];
		editor.identifier=@"altirra.caption.template"; editor.minSize=NSMakeSize(0,132); editor.maxSize=NSMakeSize(CGFLOAT_MAX,CGFLOAT_MAX); editor.verticallyResizable=YES; editor.horizontallyResizable=NO; editor.autoresizingMask=NSViewWidthSizable; editor.textContainer.widthTracksTextView=YES; editor.font=[NSFont fontWithName:@"Menlo" size:12]; editor.string=CaptionString(draft.c_str());
		editor.richText=NO; editor.allowsUndo=YES;
		editor.automaticQuoteSubstitutionEnabled=NO; editor.automaticDashSubstitutionEnabled=NO;
		editor.automaticTextReplacementEnabled=NO; editor.continuousSpellCheckingEnabled=NO;
		scroll.documentView=editor; alert.accessoryView=scroll;
		[alert.window makeFirstResponder:editor];
		const NSModalResponse response=[alert runModal];
		if(!pin || !pin->GetWindow().IsValid()) return false;
		const char *candidate=editor.string.UTF8String;
		if(response==NSAlertSecondButtonReturn) return false;
		if(response==NSAlertThirdButtonReturn) { draft=ATUIGetDefaultWindowCaptionTemplate(); continue; }
		if(response!=NSAlertFirstButtonReturn) return false;
		uint32 errorPos=0;
		const bool defaultTemplate=candidate && std::string(candidate)==ATUIGetDefaultWindowCaptionTemplate();
		if(!pin->SetWindowCaptionTemplate(defaultTemplate ? nullptr : candidate,&errorPos)) {
			NSString *location=CaptionErrorLocation(candidate,errorPos);
			NSAlert *error=[[[NSAlert alloc] init] autorelease];
			error.messageText=@"Invalid Window Title Template";
			error.informativeText=[NSString stringWithFormat:@"%@ Check the supported tokens and try again.",location];
			[error addButtonWithTitle:@"Continue Editing"];
			[error runModal];
			draft=candidate ? candidate : "";
			continue;
		}
		return true;
	}
}
