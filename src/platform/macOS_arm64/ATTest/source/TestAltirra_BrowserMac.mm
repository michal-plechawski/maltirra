#include <at/attest/portabletest.h>
#include <browser_macos.h>
#include <browser.h>
#include <application_macos.h>
#include <devicemanager.h>
#include <at/atcore/cio.h>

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

bool ATTestAltirraBrowserMacApplicationToggle(ATPortableTestContext& context) {
	@autoreleasepool {
		ATMacApplicationOptions options; options.observeApplicationActivity=false; options.visible=false; options.runTimer=false;
		options.persistPreferences=false; options.muted=true; options.allowFilePanels=false;
		auto app=ATCreateMacApplication(); app->Create(options);
		AT_PORTABLE_TEST_ASSERT(context, !app->IsBrowserEnabled());
		app->SetBrowserEnabled(true);
		AT_PORTABLE_TEST_ASSERT(context, app->IsBrowserEnabled());
		auto *device=app->GetSimulator().GetDeviceManager()->GetDeviceByTag("browser");
		AT_PORTABLE_TEST_ASSERT(context, device && device->AsInterface(IATDeviceCIO::kTypeID));
		app->SetBrowserEnabled(true);
		AT_PORTABLE_TEST_ASSERT(context, app->GetSimulator().GetDeviceManager()->GetDeviceByTag("browser")==device);
		app->Reset(true);
		AT_PORTABLE_TEST_ASSERT(context, app->IsBrowserEnabled());
		app->SetBrowserEnabled(false);
		AT_PORTABLE_TEST_ASSERT(context, !app->IsBrowserEnabled());
		app->SetBrowserEnabled(false); app->SetBrowserEnabled(true); app->Destroy();
		AT_PORTABLE_TEST_ASSERT(context, !app->IsBrowserEnabled());
	}
	return true;
}

bool ATTestAltirraBrowserMacApplicationRequest(ATPortableTestContext& context) {
	@autoreleasepool {
		ATMacApplicationOptions options; options.observeApplicationActivity=false; options.visible=false; options.runTimer=false;
		options.persistPreferences=false; options.muted=true; options.allowFilePanels=false;
		auto app=ATCreateMacApplication(); app->Create(options); app->SetBrowserEnabled(true);
		auto *device=app->GetSimulator().GetDeviceManager()->GetDeviceByTag("browser");
		auto *cio=vdpoly_cast<IATDeviceCIO *>(device);
		AT_PORTABLE_TEST_ASSERT(context, cio && cio->OnCIOOpen(0, 1, 8, 0, (const uint8 *)"B:")==kATCIOStat_Success);
		NSTimer *timer=[NSTimer timerWithTimeInterval:0.02 repeats:NO block:^(NSTimer *) { [NSApp stopModalWithCode:NSAlertFirstButtonReturn]; }];
		[[NSRunLoop currentRunLoop] addTimer:timer forMode:NSModalPanelRunLoopMode];
		const uint8 url[]="https://example.test/atari\x9B";
		uint32 actual=0;
		const auto result=cio->OnCIOPutBytes(0,1,url,sizeof(url)-1,actual);
		[timer invalidate];
		AT_PORTABLE_TEST_ASSERT(context, result==kATCIOStat_Success && actual==sizeof(url)-1);
		actual=99;
		AT_PORTABLE_TEST_ASSERT(context, cio->OnCIOPutBytes(0,1,url,sizeof(url)-1,actual)==-1 && actual==0);
		app->SetBrowserEnabled(false); app->Destroy();
	}
	return true;
}
