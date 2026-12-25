// Keyboard and HUD contracts shared by the Windows and AppKit hosts.
#include <at/attest/portabletest.h>
#include <keyboardmap.h>
#include <uipresentation.h>
#include <paletteconfig.h>
#include <gtia.h>
#include <array>
#include <cwchar>
#include <limits>
#include <memory>
#include <cstdio>
#include <vd2/system/registrymemory.h>

namespace {
struct PaletteScope {
	IVDRegistryProvider *previous=VDGetRegistryProvider();
	VDRegistryProviderMemory registry;
	uint32 original=g_ATCVDisplayMonoColorWhite;
	bool overridden=g_ATCVDisplayMonoColorWhite.mbOverridden;
	PaletteScope() { VDSetRegistryProvider(&registry); }
	~PaletteScope() {
		if(overridden) g_ATCVDisplayMonoColorWhite=original; else g_ATCVDisplayMonoColorWhite.Unset();
		VDSetRegistryProvider(previous);
	}
};
}

bool ATTestAltirraKeyboardAlphabet(ATPortableTestContext& context) {
	constexpr uint8 keys[]={0x3f,0x15,0x12,0x3a,0x2a,0x38,0x3d,0x39,0x0d,0x01,0x05,0x00,0x25,0x23,0x08,0x0a,0x2f,0x28,0x3e,0x2d,0x0b,0x10,0x2e,0x16,0x2b,0x17};
	for(unsigned i=0;i<26;++i) {
		uint8 code=0xff;
		AT_PORTABLE_TEST_ASSERT(context,ATUIGetDefaultScanCodeForCharacter('a'+i,code) && code==keys[i]);
		AT_PORTABLE_TEST_ASSERT(context,ATUIGetDefaultScanCodeForCharacter('A'+i,code) && code==(keys[i]|0x40));
		AT_PORTABLE_TEST_ASSERT(context,ATUIGetTextScanCode('a'+i,true,code) && code==(keys[i]|0x80));
		AT_PORTABLE_TEST_ASSERT(context,ATUIGetTextScanCode(i+1,true,code) && code==(keys[i]|0x80));
	}
	std::array<bool,256> seen {};
	for(const auto& entry:ATUIGetDefaultCharacterMappings()) {
		AT_PORTABLE_TEST_ASSERT(context,!seen[entry.character]); seen[entry.character]=true;
		uint8 code=0xff; AT_PORTABLE_TEST_ASSERT(context,ATUIGetDefaultScanCodeForCharacter(entry.character,code) && code==entry.scanCode);
	}
	return true;
}
bool ATTestAltirraKeyboardText(ATPortableTestContext& context) {
	struct Mapping { uint32 character; uint8 code; };
	constexpr Mapping mappings[]={{'0',0x32},{'1',0x1f},{'2',0x1e},{'"',0x5e},{'?',0x66},{' ',0x21},{'\\',0x46},{'\r',0x0c},{'\n',0x0c},{'\t',0x2c},{'\b',0x34},{0x7f,0x34},{0x1b,0x1c},{0x2665,0xa0},{0x2191,0x8e},{0x251c,0xbf},{0x00e1,0xa0}};
	for(auto m:mappings) { uint8 code=0xff; AT_PORTABLE_TEST_ASSERT(context,ATUIGetTextScanCode(m.character,false,code) && code==m.code); }
	uint8 code=0xff;
	AT_PORTABLE_TEST_ASSERT(context,ATUIGetTextScanCode('\t',true,code) && code==0x8d);
	AT_PORTABLE_TEST_ASSERT(context,ATUIGetTextScanCode('\r',true,code) && code==0xa5);
	AT_PORTABLE_TEST_ASSERT(context,ATUIGetTextScanCode('?',true,code) && code==0xe6);
	code=0x5a;
	for(uint32 c:{0U,0x1f680U,0x110000U,0xffffffffU}) AT_PORTABLE_TEST_ASSERT(context,!ATUIGetTextScanCode(c,false,code) && code==0x5a);
	return true;
}
bool ATTestAltirraKeyboardNames(ATPortableTestContext& context) {
	AT_PORTABLE_TEST_ASSERT(context,!std::wcscmp(ATUIGetNameForKeyCode(0x3f),L"A"));
	AT_PORTABLE_TEST_ASSERT(context,!std::wcscmp(ATUIGetNameForKeyCode(0x7f),L"Shift+A"));
	AT_PORTABLE_TEST_ASSERT(context,!std::wcscmp(ATUIGetNameForKeyCode(0xbf),L"Ctrl+A"));
	AT_PORTABLE_TEST_ASSERT(context,!std::wcscmp(ATUIGetNameForKeyCode(kATUIKeyScanCode_Start),L"Start"));
	AT_PORTABLE_TEST_ASSERT(context,!std::wcscmp(ATUIGetNameForKeyCode(kATUIKeyScanCode_Break),L"Break"));
	AT_PORTABLE_TEST_ASSERT(context,ATUIGetNameForKeyCode(0xffff)==nullptr);
	return true;
}
bool ATTestAltirraUIWatchFormatting(ATPortableTestContext& context) {
	using F=IATUIRenderer::WatchFormat;
	AT_PORTABLE_TEST_ASSERT(context,ATUIFormatWatchValue(42,F::None).empty());
	AT_PORTABLE_TEST_ASSERT(context,ATUIFormatWatchValue(0xffffffff,F::Dec)==L"-1");
	AT_PORTABLE_TEST_ASSERT(context,ATUIFormatWatchValue(0x80000000,F::Dec)==L"-2147483648");
	AT_PORTABLE_TEST_ASSERT(context,ATUIFormatWatchValue(10,F::Hex8)==L"0A");
	AT_PORTABLE_TEST_ASSERT(context,ATUIFormatWatchValue(10,F::Hex16)==L"000A");
	AT_PORTABLE_TEST_ASSERT(context,ATUIFormatWatchValue(10,F::Hex32)==L"0000000A");
	AT_PORTABLE_TEST_ASSERT(context,ATUIFormatWatchValue(0x1234,F::Hex8)==L"1234");
	return true;
}
bool ATTestAltirraUIHeldInputFormatting(ATPortableTestContext& context) {
	AT_PORTABLE_TEST_ASSERT(context,ATUIFormatPendingHeldInput(false,-1,0).empty());
	AT_PORTABLE_TEST_ASSERT(context,ATUIFormatPendingHeldInput(true,-1,0)==L"Press keys to hold on next reset: ");
	AT_PORTABLE_TEST_ASSERT(context,ATUIFormatPendingHeldInput(false,-1,7)==L"Start+Select+Option");
	AT_PORTABLE_TEST_ASSERT(context,ATUIFormatPendingHeldInput(true,0x7f,1)==L"Press keys to hold on next reset: Start+Shift+A");
	AT_PORTABLE_TEST_ASSERT(context,ATUIFormatPendingHeldInput(false,0x09,0)==L"[$09]");
	AT_PORTABLE_TEST_ASSERT(context,ATUIFormatPendingHeldInput(false,kATUIKeyScanCode_Start,0)==L"Start");
	return true;
}
bool ATTestAltirraUICounterFormatting(ATPortableTestContext& context) {
	AT_PORTABLE_TEST_ASSERT(context,ATUIFormatFPS(59.94f)==L"59.940 fps" && ATUIFormatFPS(0)==L"0.000 fps");
	AT_PORTABLE_TEST_ASSERT(context,ATUIFormatFPS(-1).empty() && ATUIFormatFPS(std::numeric_limits<float>::infinity()).empty() && ATUIFormatFPS(std::numeric_limits<float>::quiet_NaN()).empty());
	AT_PORTABLE_TEST_ASSERT(context,ATUIFormatTraceSize(-1).empty() && ATUIFormatTraceSize(0)==L"Tracing 0.0M");
	AT_PORTABLE_TEST_ASSERT(context,ATUIFormatTraceSize(1572864)==L"Tracing 1.5M");
	return true;
}
bool ATTestAltirraPaletteConfigHandlers(ATPortableTestContext& context) {
	PaletteScope scope;
	const uint32 original=g_ATCVDisplayMonoColorWhite;
	unsigned first=0,second=0;
	vdfunction<void()> a=[&] { ++first; },b=[&] { ++second; };
	ATAddPaletteConfigChangedHandler(&a); ATAddPaletteConfigChangedHandler(&a); ATAddPaletteConfigChangedHandler(&b);
	g_ATCVDisplayMonoColorWhite=original^0x010000;
	const bool both=first==1 && second==1;
	ATRemovePaletteConfigChangedHandler(&a); g_ATCVDisplayMonoColorWhite=original;
	ATRemovePaletteConfigChangedHandler(&b);
	AT_PORTABLE_TEST_ASSERT(context,both && first==1 && second==2);
	return true;
}
bool ATTestAltirraPaletteConfigLive(ATPortableTestContext& context) {
	PaletteScope scope;
	auto first=std::make_unique<ATGTIAEmulator>(),second=std::make_unique<ATGTIAEmulator>();
	for(auto *gtia:{first.get(),second.get()}) {
		gtia->SetColorSettings(gtia->GetDefaultColorSettings()); gtia->SetMonitorMode(ATMonitorMode::MonoWhite);
	}
	g_ATCVDisplayMonoColorWhite=0xff0000;
	uint32 firstPalette[256],secondPalette[256]; first->GetPalette(firstPalette); second->GetPalette(secondPalette);
	const uint32 red=firstPalette[14];
	AT_PORTABLE_TEST_ASSERT(context,((red>>16)&255)>((red>>8)&255) && ((red>>8)&255)==(red&255) && red==secondPalette[14]);
	first.reset(); g_ATCVDisplayMonoColorWhite=0x00ff00;
	second->GetPalette(secondPalette); const uint32 green=secondPalette[14];
	AT_PORTABLE_TEST_ASSERT(context,((green>>8)&255)>((green>>16)&255) && ((green>>16)&255)==(green&255) && green!=red);
	return true;
}
