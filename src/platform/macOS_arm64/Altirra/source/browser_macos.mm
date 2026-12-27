// Native macOS B: request prompt and launch. GPL v2 or later.
#include <browser.h>
#include <browser_macos.h>
#include <oshelper.h>
#include <vd2/system/text.h>
#include <vd2/system/VDString.h>

NSAlert *ATCreateMacBrowserRequestAlert(const char *url, const char *authority) {
	[NSApplication sharedApplication];
	NSAlert *alert = [[[NSAlert alloc] init] autorelease];
	alert.messageText = @"Browser request";
	alert.informativeText = [NSString stringWithFormat:@"The running Atari program would like to open a website on %s:\n\n%s", authority, url];
	alert.alertStyle = NSAlertStyleInformational;
	[alert addButtonWithTitle:@"Deny"].keyEquivalent = @"\r";
	[alert addButtonWithTitle:@"Open Website"].keyEquivalent = @"";
	return alert;
}

bool ATBrowserRequestOpenURL(const char *url, const char *authority) {
	@autoreleasepool {
		NSAlert *alert = ATCreateMacBrowserRequestAlert(url, authority);
		if ([alert runModal] != NSAlertSecondButtonReturn) return false;
		ATLaunchURL(VDTextAToW(url).c_str());
		return true;
	}
}
