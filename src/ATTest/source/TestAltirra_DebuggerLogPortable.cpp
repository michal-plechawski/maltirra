#include <at/attest/portabletest.h>
#include "debuggerlogportablefixture.h"
#include "hostdeviceportablefixture.h"
using namespace DebuggerLogPortable;
bool ATTestAltirraDebuggerLogPlain(ATPortableTestContext& context) {
	Fixture f; Channel()<<="hello\n";
	AT_PORTABLE_TEST_ASSERT(context,(f.console==std::vector<std::string>{"LOG: hello\n"}) && f.secondary==f.console && f.shows==1 && f.requested.empty());
	Channel()<<="";
	AT_PORTABLE_TEST_ASSERT(context,f.console.back()=="LOG: " && f.secondary.back()=="LOG: ");
	return true;
}
bool ATTestAltirraDebuggerLogFormatted(ATPortableTestContext& context) {
	Fixture f; Channel()("%s/%d/%04X/%.3f %%\n","value",-37,0xA6,1.25);
	AT_PORTABLE_TEST_ASSERT(context,f.console.back()=="LOG: value/-37/00A6/1.250 %\n" && f.secondary==f.console);
	return true;
}
bool ATTestAltirraDebuggerLogTags(ATPortableTestContext& context) {
	Fixture f; const char *parts[]={"( 12: 34, 56) ","(  1:02.125) ","(23.250000) ","89ABCDEF | "};
	for (uint32 flags=0;flags<16;++flags) {
		Channel().SetTagFlags(flags); std::string expected;
		for(unsigned bit=0;bit<4;++bit) if(flags&(1U<<bit)) expected+=parts[bit];
		expected+="LOG: value=37"; Channel()("value=%d",37);
		AT_PORTABLE_TEST_ASSERT(context,f.console.back()==expected && f.secondary.back()==expected);
		if(flags) AT_PORTABLE_TEST_ASSERT(context,f.requested.back()==flags);
	}
	AT_PORTABLE_TEST_ASSERT(context,f.requested.size()==15);
	return true;
}
bool ATTestAltirraDebuggerLogUnsignedTicks(ATPortableTestContext& context) {
	Fixture f; Channel().SetTagFlags(kATLogFlags_TimestampRaw);
	for (const auto& test : {std::pair{0U,"00000000 | LOG: x"},std::pair{0x80000000U,"80000000 | LOG: x"},std::pair{0xFFFFFFFFU,"FFFFFFFF | LOG: x"}}) {
		f.data.mRawTick=test.first; Channel()<<="x"; AT_PORTABLE_TEST_ASSERT(context,f.console.back()==test.second);
	}
	// Retain the original signed frame-tag representation across 32-bit wrap.
	Channel().SetTagFlags(kATLogFlags_Timestamp); f.data.mFrame=0xFFFFFFFFU; f.data.mVPos=0x80000000U; f.data.mHPos=0x7FFFFFFFU; Channel()<<="x";
	AT_PORTABLE_TEST_ASSERT(context,f.console.back()=="( -1:-2147483648,2147483647) LOG: x");
	return true;
}
bool ATTestAltirraDebuggerLogTapeTimes(ATPortableTestContext& context) {
	Fixture f; Channel().SetTagFlags(kATLogFlags_CassettePos);
	for (const auto& test : {std::pair{0.0f,"(  0:00.000) LOG: x"},std::pair{59.5f,"(  0:59.500) LOG: x"},std::pair{60.0f,"(  1:00.000) LOG: x"},std::pair{3599.875f,"( 59:59.875) LOG: x"},std::pair{3600.25f,"( 60:00.250) LOG: x"}}) {
		f.data.mCassettePosition=test.first; Channel()<<="x"; AT_PORTABLE_TEST_ASSERT(context,f.console.back()==test.second);
	}
	f.data.mbCassetteLoaded=false; Channel()<<="x";
	AT_PORTABLE_TEST_ASSERT(context,f.console.back()=="(---:--.---) LOG: x");
	return true;
}
bool ATTestAltirraDebuggerLogElapsedTimes(ATPortableTestContext& context) {
	Fixture f; Channel().SetTagFlags(kATLogFlags_TimestampUs);
	for (const auto& test : {std::pair{0.0,"( 0.000000) LOG: x"},std::pair{0.125,"( 0.125000) LOG: x"},std::pair{99.999,"(99.999000) LOG: x"},std::pair{100.0,"( 0.000000) LOG: x"},std::pair{123.25,"(23.250000) LOG: x"},std::pair{-0.25,"(-0.250000) LOG: x"},std::pair{1000000000.5,"( 0.500000) LOG: x"}}) {
		f.data.mSimulatedSeconds=test.first; Channel()<<="x"; AT_PORTABLE_TEST_ASSERT(context,f.console.back()==test.second);
	}
	return true;
}
bool ATTestAltirraDebuggerLogUnavailableContext(ATPortableTestContext& context) {
	Fixture f; Channel().SetTagFlags(15); f.available=kATLogFlags_TimestampRaw; Channel()<<="x";
	AT_PORTABLE_TEST_ASSERT(context,f.console.back()=="89ABCDEF | LOG: x" && f.requested.back()==15);
	ATInitDebuggerLogging({}); Channel()<<="x";
	AT_PORTABLE_TEST_ASSERT(context,f.console.back()=="LOG: x" && f.requested.size()==1);
	return true;
}
bool ATTestAltirraDebuggerLogDisabledAndUnknown(ATPortableTestContext& context) {
	Fixture f; Channel().SetEnabled(false); Channel()<<="literal"; Channel()("formatted %d",1);
	AT_PORTABLE_TEST_ASSERT(context,f.console.empty() && f.secondary.empty() && f.requested.empty());
	Channel().SetEnabled(true); Channel().SetTagFlags(0xFFFFFFF0U); Channel()<<="x";
	AT_PORTABLE_TEST_ASSERT(context,f.console.back()=="LOG: x" && f.requested.empty());
	return true;
}
bool ATTestAltirraDebuggerLogLongMessages(ATPortableTestContext& context) {
	Fixture f; const std::string text(10000,'x'); Channel()("[%s]/%d",text.c_str(),37);
	AT_PORTABLE_TEST_ASSERT(context,f.console.back()=="LOG: ["+text+"]/37" && f.secondary.back()==f.console.back());
	const std::string unicode="\xCE\xA9\xF0\x9F\x8E\xAE"; Channel()("%s",unicode.c_str());
	AT_PORTABLE_TEST_ASSERT(context,f.console.back()=="LOG: "+unicode && f.secondary.back()==f.console.back());
	return true;
}
bool ATTestAltirraDebuggerLogConsoleReentry(ATPortableTestContext& context) {
	Fixture f; f.consoleHook=[&](const char *) { if(f.console.size()==1) Channel()<<="inner"; };
	Channel()<<="outer";
	AT_PORTABLE_TEST_ASSERT(context,(f.console==std::vector<std::string>{"LOG: outer","LOG: inner"}) && (f.secondary==std::vector<std::string>{"LOG: inner","LOG: outer"}));
	return true;
}
bool ATTestAltirraDebuggerLogSecondaryReentry(ATPortableTestContext& context) {
	Fixture f; bool retained=false;
	f.secondaryHook=[&](const char *s) { if(f.secondary.size()==1) { Channel()("inner=%d",37); retained=std::string(s)=="LOG: outer=59"; } };
	Channel()("outer=%d",59);
	AT_PORTABLE_TEST_ASSERT(context,retained && (f.secondary==std::vector<std::string>{"LOG: outer=59","LOG: inner=37"}));
	return true;
}
bool ATTestAltirraDebuggerLogProviderReentry(ATPortableTestContext& context) {
	Fixture f; Channel().SetTagFlags(kATLogFlags_Timestamp); bool inside=false;
	ATInitDebuggerLogging([&](const char *s) { f.secondary.emplace_back(s); },[&](uint32 flags,ATDebuggerLogContext& out) {
		out=f.data; if(!inside) { inside=true; Channel()<<="inner"; inside=false; } return flags;
	});
	Channel()<<="outer";
	AT_PORTABLE_TEST_ASSERT(context,(f.console==std::vector<std::string>{"( 12: 34, 56) LOG: inner","( 12: 34, 56) LOG: outer"}) && f.secondary==f.console);
	return true;
}
bool ATTestAltirraDebuggerLogShutdownDuringConsole(ATPortableTestContext& context) {
	Fixture f; auto token=std::make_shared<int>(37); std::weak_ptr<int> weak=token; bool alive=false; unsigned called=0;
	ATInitDebuggerLogging([token,&called](const char *) { ++called; }); token.reset();
	f.consoleHook=[&](const char *) { ATShutdownDebuggerLogging(); alive=!weak.expired(); };
	Channel()<<="outer";
	AT_PORTABLE_TEST_ASSERT(context,alive && weak.expired() && !called && f.console.size()==1);
	return true;
}
bool ATTestAltirraDebuggerLogRebindDuringConsole(ATPortableTestContext& context) {
	Fixture f; std::vector<std::string> next;
	f.consoleHook=[&](const char *) { if(f.console.size()==1) ATInitDebuggerLogging([&](const char *s) { next.emplace_back(s); }); };
	Channel()<<="old";
	AT_PORTABLE_TEST_ASSERT(context,f.secondary.empty() && next.empty());
	Channel()<<="new";
	AT_PORTABLE_TEST_ASSERT(context,(next==std::vector<std::string>{"LOG: new"}));
	return true;
}
bool ATTestAltirraDebuggerLogRebindDuringProvider(ATPortableTestContext& context) {
	Fixture f; Channel().SetTagFlags(kATLogFlags_Timestamp);
	ATInitDebuggerLogging({},[&](uint32 flags,ATDebuggerLogContext& out) { out=f.data; f.Start(); return flags; });
	Channel()<<="old"; AT_PORTABLE_TEST_ASSERT(context,f.console.empty() && f.secondary.empty());
	Channel()<<="new";
	AT_PORTABLE_TEST_ASSERT(context,f.console.back()=="( 12: 34, 56) LOG: new" && f.secondary==f.console);
	return true;
}
bool ATTestAltirraDebuggerLogShutdownRestart(ATPortableTestContext& context) {
	Fixture f; ATShutdownDebuggerLogging(); ATShutdownDebuggerLogging(); Channel()<<="off"; Channel()("off %d",1);
	AT_PORTABLE_TEST_ASSERT(context,f.console.empty() && f.secondary.empty() && f.requested.empty());
	f.Start(); Channel()<<="on";
	AT_PORTABLE_TEST_ASSERT(context,f.console.back()=="LOG: on" && f.secondary==f.console);
	return true;
}
bool ATTestAltirraDebuggerLogFileOutput(ATPortableTestContext& context) {
	Fixture f; HostDevicePortable::Sandbox files; const auto path=files.File(L"debugger.log");
	struct Close { ~Close() { ATConsoleCloseLogFileNT(); } } close;
	ATConsoleSetTextOutput(nullptr); ATConsoleOpenLogFile(path.c_str()); ATInitDebuggerLogging({});
	Channel()<<="line1\nline2\n"; ATConsoleCloseLogFile();
	VDFile input(path.c_str()); std::string bytes(size_t(input.size()),'\0'); input.read(bytes.data(),long(bytes.size())); input.close();
	AT_PORTABLE_TEST_ASSERT(context,bytes=="LOG: line1\r\nline2\r\n");
	return true;
}
