#include <at/attest/portabletest.h>
#include <browser_macos.h>
#include <browser.h>

bool ATTestAltirraBrowserMacPresentation(ATPortableTestContext& context) {
	@autoreleasepool {
		NSAlert *alert = ATCreateMacBrowserRequestAlert("https://example.test/atari", "example.test");
		AT_PORTABLE_TEST_ASSERT(context, [alert.messageText isEqualToString:@"Browser request"]);
		AT_PORTABLE_TEST_ASSERT(context, [alert.informativeText containsString:@"example.test"]);
		AT_PORTABLE_TEST_ASSERT(context, [alert.informativeText containsString:@"https://example.test/atari"]);
		AT_PORTABLE_TEST_ASSERT(context, alert.buttons.count == 2);
		AT_PORTABLE_TEST_ASSERT(context, [alert.buttons[0].title isEqualToString:@"Deny"]);
		AT_PORTABLE_TEST_ASSERT(context, [alert.buttons[1].title isEqualToString:@"Open Website"]);
		AT_PORTABLE_TEST_ASSERT(context, [alert.buttons[0].keyEquivalent isEqualToString:@"\r"]);
	}
	return true;
}

bool ATTestAltirraBrowserMacDeny(ATPortableTestContext& context) {
	@autoreleasepool {
		[NSApplication sharedApplication];
		NSTimer *timer = [NSTimer timerWithTimeInterval:0.02 repeats:NO block:^(NSTimer *) {
			[NSApp stopModalWithCode:NSAlertFirstButtonReturn];
		}];
		[[NSRunLoop currentRunLoop] addTimer:timer forMode:NSModalPanelRunLoopMode];
		const bool allowed = ATBrowserRequestOpenURL("https://example.test/atari", "example.test");
		[timer invalidate];
		AT_PORTABLE_TEST_ASSERT(context, !allowed);
	}
	return true;
}
