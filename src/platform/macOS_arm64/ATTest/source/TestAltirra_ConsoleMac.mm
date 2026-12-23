#import <AppKit/AppKit.h>
#include <console_macos.h>
#include <debuggerlog.h>
#include <at/attest/portabletest.h>
#include <utility>
#include <string>
#include <vector>

namespace {
	struct ConsoleScope {
		IATUIDebuggerConsoleWindow *mpOutput = ATConsoleSetTextOutput(nullptr);
		vdfunction<bool(ATConsoleBeamPosition&)> mBeam = ATConsoleSetBeamPositionProvider({});
		~ConsoleScope() {
			ATCloseConsole();
			ATConsoleSetTextOutput(mpOutput);
			ATConsoleSetBeamPositionProvider(std::move(mBeam));
		}
	};
}

bool ATTestAltirraConsoleMac(ATPortableTestContext& context) {
	@autoreleasepool {
		ConsoleScope scope;
		AT_PORTABLE_TEST_ASSERT(context, !ATIsDebugConsoleActive());
		ATConsoleWrite("no window should be created");
		AT_PORTABLE_TEST_ASSERT(context, !ATConsoleGetWindowHandleMac());
		AT_PORTABLE_TEST_ASSERT(context, ATConsoleCreateMac());
		NSWindow *window = reinterpret_cast<NSWindow *>(ATConsoleGetWindowHandleMac());
		NSTextView *text = reinterpret_cast<NSTextView *>(ATConsoleGetTextViewHandleMac());
		AT_PORTABLE_TEST_ASSERT(context, window && text && ![window isVisible]);
		AT_PORTABLE_TEST_ASSERT(context, ![text isEditable] && [text isSelectable] && ![text isRichText]);
		AT_PORTABLE_TEST_ASSERT(context, [[text font] isFixedPitch]);
		ATConsoleWrite("Zażółć gęślą jaźń 😀\n");
		ATConsolePrintf("value=%d\n", 42);
		ATConsoleTaggedPrintf("untimed\n");
		AT_PORTABLE_TEST_ASSERT(context, [[text string] isEqualToString:@"Zażółć gęślą jaźń 😀\nvalue=42\nuntimed\n"]);
		ATConsoleSetBeamPositionProvider([](ATConsoleBeamPosition& p) { p = {1, 2, 3}; return true; });
		ATConsoleTaggedPrintf("beam");
		AT_PORTABLE_TEST_ASSERT(context, [[text string] hasSuffix:@"(  1:  2,  3) beam"]);
		ATConsoleWrite("\xff");
		AT_PORTABLE_TEST_ASSERT(context, [[text string] hasSuffix:@"beamÿ"]);
		NSScrollView *scroll = [text enclosingScrollView];
		AT_PORTABLE_TEST_ASSERT(context, [scroll hasVerticalScroller] && [scroll hasHorizontalScroller]);
		[window setContentSize:NSMakeSize(600, 240)];
		AT_PORTABLE_TEST_ASSERT(context, NSEqualSizes([scroll frame].size, [[window contentView] bounds].size));
		std::string lines;
		for (int i = 0; i < 100; ++i) lines += "\nscroll test";
		ATConsoleWrite(lines.c_str());
		AT_PORTABLE_TEST_ASSERT(context, [scroll documentVisibleRect].origin.y > 0);
		[window performClose:nil];
		AT_PORTABLE_TEST_ASSERT(context, !ATIsDebugConsoleActive() && !ATConsoleGetNativeTextOutput());
		ATCloseConsole(); ATCloseConsole();
		AT_PORTABLE_TEST_ASSERT(context, ATConsoleCreateMac());
		text = reinterpret_cast<NSTextView *>(ATConsoleGetTextViewHandleMac());
		AT_PORTABLE_TEST_ASSERT(context, [[text string] length] == 0);
		// A native text-storage observer may tear down the console during Write.
		id observer = [[NSNotificationCenter defaultCenter] addObserverForName:NSTextStorageDidProcessEditingNotification
			object:[text textStorage] queue:nil usingBlock:^(NSNotification *) { ATCloseConsole(); }];
		ATConsoleWrite("close in callback");
		[[NSNotificationCenter defaultCenter] removeObserver:observer];
		AT_PORTABLE_TEST_ASSERT(context, !ATIsDebugConsoleActive());
		AT_PORTABLE_TEST_ASSERT(context, ATConsoleCreateMac());
		ATConsoleWrite("reopened");
		text = reinterpret_cast<NSTextView *>(ATConsoleGetTextViewHandleMac());
		AT_PORTABLE_TEST_ASSERT(context, [[text string] isEqualToString:@"reopened"]);
	}
	return true;
}

bool ATTestAltirraDebuggerLogMac(ATPortableTestContext& context) {
	@autoreleasepool {
		ConsoleScope scope;
		static ATLogChannel channel(false,false,"NATIVELOG","Native debugger log output");
		struct LoggingScope { ~LoggingScope() { ATShutdownDebuggerLogging(); } } logging;
		channel.SetEnabled(true); channel.SetTagFlags(15);
		std::vector<std::string> secondary;
		ATInitDebuggerLogging([&](const char *s) { secondary.emplace_back(s); },
			[](uint32 flags,ATDebuggerLogContext& out) {
				out.mFrame=12; out.mVPos=34; out.mHPos=56; out.mRawTick=0x89ABCDEF; out.mSimulatedSeconds=123.25;
				return flags;
			});
		channel<<="no window";
		AT_PORTABLE_TEST_ASSERT(context,!ATConsoleGetWindowHandleMac() && secondary.size()==1);
		AT_PORTABLE_TEST_ASSERT(context,ATConsoleCreateMac());
		channel("value=%d %s\n",37,"\xCE\xA9\xF0\x9F\x8E\xAE");
		NSTextView *text=reinterpret_cast<NSTextView *>(ATConsoleGetTextViewHandleMac());
		AT_PORTABLE_TEST_ASSERT(context,[[text string] isEqualToString:@"( 12: 34, 56) (---:--.---) (23.250000) 89ABCDEF | NATIVELOG: value=37 Ω🎮\n"] && secondary.size()==2);
		id observer=[[NSNotificationCenter defaultCenter] addObserverForName:NSTextStorageDidProcessEditingNotification
			object:[text textStorage] queue:nil usingBlock:^(NSNotification *) { ATShutdownDebuggerLogging(); ATCloseConsole(); }];
		channel<<="close during logging";
		[[NSNotificationCenter defaultCenter] removeObserver:observer];
		AT_PORTABLE_TEST_ASSERT(context,!ATIsDebugConsoleActive() && secondary.size()==2);
		AT_PORTABLE_TEST_ASSERT(context,ATConsoleCreateMac());
		ATInitDebuggerLogging({}); channel<<="reopened";
		text=reinterpret_cast<NSTextView *>(ATConsoleGetTextViewHandleMac());
		AT_PORTABLE_TEST_ASSERT(context,[[text string] isEqualToString:@"NATIVELOG: reopened"]);
		channel.SetEnabled(false); channel.SetTagFlags(0);
	}
	return true;
}
