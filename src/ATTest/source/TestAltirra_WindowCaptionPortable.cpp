#include <at/attest/portabletest.h>
#include "simulatorportablefixture.h"
#include "uicaptionupdater.h"
#include "settings.h"
#include <utility>
#include <vd2/system/Error.h>

using ATSimulatorTest::Machine;

namespace {
struct ProfileScope {
	uint32 oldId=ATSettingsGetCurrentProfileId();
	bool oldTemporary=ATSettingsGetTemporaryProfileMode(),oldBootstrap=ATSettingsGetBootstrapProfileMode();
	ATSettingsHostServices previous=ATSettingsSetHostServices({});
	~ProfileScope() {
		ATSettingsLoadProfile(oldId,kATSettingsCategory_None);
		ATSettingsSetTemporaryProfileMode(oldTemporary); ATSettingsSetBootstrapProfileMode(oldBootstrap);
		ATSettingsSetHostServices(std::move(previous));
	}
};
struct CaptionHarness {
	Machine machine;
	vdrefptr<IATUIWindowCaptionUpdater> updater;
	std::wstring caption;
	bool debugging = false;
	bool gotMMBRelease = false;
	VDStringW mouseText {L"mouse captured - Escape to release"};
	ATUIWindowCaptionHostServices host;

	CaptionHarness() {
		machine.sim->SetHardwareMode(kATHardwareMode_800XL);
		machine.sim->SetMemoryMode(kATMemoryMode_64K);
		host.mMainTitle = L"Portable Altirra";
		host.mpIsDebugging = [this] { return debugging; };
		host.mpGetMouseCaptureText = [this](bool mmbRelease) { gotMMBRelease = mmbRelease; return VDStringW(mouseText); };
		ATUICreateWindowCaptionUpdater(~updater, host);
		updater->Init([this](const wchar_t *s) { caption = s ? s : L""; });
		updater->InitMonitoring(machine.sim.get());
		updater->Update(false, 0, 0.0f, 0.0f);
	}
	void Set(const char *s, bool running = false) {
		uint32 error=0;
		if(!updater->SetTemplate(s,&error)) throw MyError("Caption test format rejected at byte %u: %s",error,s);
		updater->CheckForStateChange(true); updater->Update(running, 0, 0.0f, 0.0f);
	}
};
}

bool ATTestAltirraWindowCaptionGrammar(ATPortableTestContext& context) {
	AT_PORTABLE_TEST_ASSERT(context, ATUIParseWindowCaptionFormat("mainTitle") == -1);
	AT_PORTABLE_TEST_ASSERT(context, ATUIParseWindowCaptionFormat("\"hello\" // comment\n hardwareType") == -1);
	AT_PORTABLE_TEST_ASSERT(context, ATUIParseWindowCaptionFormat("\"escaped \\\" quote\"") == -1);
	AT_PORTABLE_TEST_ASSERT(context, ATUIParseWindowCaptionFormat("\"h\xC3\xA9llo \xE4\xB8\x96\xE7\x95\x8C\"") == -1);
	AT_PORTABLE_TEST_ASSERT(context, ATUIParseWindowCaptionFormat("unknownVariable") == 0);
	return true;
}

bool ATTestAltirraWindowCaptionConditionalRopes(ATPortableTestContext& context) {
	CaptionHarness h;
	h.Set("isRunning ? \"go\" : \"halt\"");
	AT_PORTABLE_TEST_ASSERT(context, h.caption == L"halt");
	h.updater->Update(true, 0, 0, 0);
	AT_PORTABLE_TEST_ASSERT(context, h.caption == L"go");
	h.Set("!isRunning ? \"off\" : \"on\"", true);
	AT_PORTABLE_TEST_ASSERT(context, h.caption == L"on");
	return true;
}

bool ATTestAltirraWindowCaptionInterpolation(ATPortableTestContext& context) {
	CaptionHarness h;
	h.Set("~\"prefix ${mainTitle} suffix\"");
	AT_PORTABLE_TEST_ASSERT(context, h.caption == L"prefix Portable Altirra suffix");
	h.Set("~\"${hardwareType}${u1mb}\"");
	AT_PORTABLE_TEST_ASSERT(context, h.caption == L"XL");
	h.Set("~\"prefix ${isRunning} suffix\"");
	AT_PORTABLE_TEST_ASSERT(context, h.caption.empty());
	h.updater->Update(true, 0, 0, 0);
	AT_PORTABLE_TEST_ASSERT(context, h.caption == L"prefix 1 suffix");
	h.Set("\"h\xC3\xA9llo \xE4\xB8\x96\xE7\x95\x8C\"");
	AT_PORTABLE_TEST_ASSERT(context, h.caption == L"h\u00E9llo \u4E16\u754C");
	h.Set("\"prefix ${isRunning ? \\\"\xC5\x9Bnieg\\\" : \\\"\xE9\x9B\xAA\\\"} end\"", true);
	AT_PORTABLE_TEST_ASSERT(context, h.caption == L"prefix \u015Bnieg end");
	h.Set("\"prefix ${isRunning ? \\\"\xC5\x9Bnieg\\\" : \\\"\xE9\x9B\xAA\\\"} end\"", false);
	AT_PORTABLE_TEST_ASSERT(context, h.caption == L"prefix \u96EA end");
	return true;
}

bool ATTestAltirraWindowCaptionInvalidAndErrorPositions(ATPortableTestContext& context) {
	AT_PORTABLE_TEST_ASSERT(context, ATUIParseWindowCaptionFormat("\"unterminated") == 0);
	AT_PORTABLE_TEST_ASSERT(context, ATUIParseWindowCaptionFormat("\"bad\\q\"") == 0);
	AT_PORTABLE_TEST_ASSERT(context, ATUIParseWindowCaptionFormat("(mainTitle") >= 0);
	AT_PORTABLE_TEST_ASSERT(context, ATUIParseWindowCaptionFormat("\"prefix ${unknownVariable} suffix\"") == 0);
	AT_PORTABLE_TEST_ASSERT(context, ATUIParseWindowCaptionFormat("mainTitle ? \"x\" :") >= 0);
	return true;
}

bool ATTestAltirraWindowCaptionLiteralAndBranchLimits(ATPortableTestContext& context) {
	std::string literal(700, 'L');
	std::string format = "\"" + literal + "\"";
	CaptionHarness h;
	h.Set(format.c_str());
	AT_PORTABLE_TEST_ASSERT(context, h.caption == std::wstring(700, L'L'));
	std::string branch;
	for (unsigned i = 0; i < 130; ++i) branch += "mainTitle ";
	format = "isRunning ? " + branch + ": \"z\"";
	AT_PORTABLE_TEST_ASSERT(context, ATUIParseWindowCaptionFormat(format.c_str()) >= 0);
	return true;
}

bool ATTestAltirraWindowCaptionDefaultsAndFallback(ATPortableTestContext& context) {
	CaptionHarness h;
	AT_PORTABLE_TEST_ASSERT(context, h.caption.find(L"Portable Altirra") != std::wstring::npos);
	AT_PORTABLE_TEST_ASSERT(context, ATUIGetDefaultWindowCaptionTemplate() && ATUIParseWindowCaptionFormat(ATUIGetDefaultWindowCaptionTemplate()) == -1);
	uint32 errorPos = 999;
	AT_PORTABLE_TEST_ASSERT(context, !h.updater->SetTemplate("unknown", &errorPos) && errorPos == 0);
	h.updater->CheckForStateChange(true); h.updater->Update(false, 0, 0, 0);
	AT_PORTABLE_TEST_ASSERT(context, h.caption.find(L"Portable Altirra") != std::wstring::npos);
	return true;
}

bool ATTestAltirraWindowCaptionHostServices(ATPortableTestContext& context) {
	CaptionHarness h;
	h.Set("isDebugging ? \"debug\" : \"normal\"");
	AT_PORTABLE_TEST_ASSERT(context, h.caption == L"normal");
	h.debugging = true; h.updater->CheckForStateChange(false); h.updater->Update(false, 0, 0, 0);
	AT_PORTABLE_TEST_ASSERT(context, h.caption == L"debug");
	h.Set("mouseCapture"); h.updater->SetMouseCaptured(true, true); h.updater->CheckForStateChange(false); h.updater->Update(false, 0, 0, 0);
	AT_PORTABLE_TEST_ASSERT(context, h.caption == h.mouseText.c_str() && h.gotMMBRelease);
	ATUIWindowCaptionHostServices fallbackHost;
	vdrefptr<IATUIWindowCaptionUpdater> fallback;
	ATUICreateWindowCaptionUpdater(~fallback, fallbackHost);
	std::wstring fallbackCaption;
	fallback->Init([&](const wchar_t *s) { fallbackCaption = s ? s : L""; });
	fallback->InitMonitoring(h.machine.sim.get());
	fallback->SetTemplate("mouseCapture"); fallback->SetMouseCaptured(true, true);
	fallback->CheckForStateChange(true); fallback->Update(false, 0, 0, 0);
	AT_PORTABLE_TEST_ASSERT(context, fallbackCaption == L"mouse captured - right Alt or MMB to release");
	return true;
}

bool ATTestAltirraWindowCaptionRealSimulatorMetadata(ATPortableTestContext& context) {
	CaptionHarness h;
	h.machine.Boot();
	h.updater->CheckForStateChange(true);
	h.updater->Update(false, 0, 0, 0);
	h.Set("hardwareType \"/\" videoType \"/\" memoryType \"/\" basic");
	AT_PORTABLE_TEST_ASSERT(context, h.caption.find(L"XL/NTSC/64K/BASIC") == 0);
	ProfileScope profile;
	ATSettingsProfileSetName(17, L"Caption profile \u03A9");
	ATSettingsLoadProfile(17,kATSettingsCategory_None);
	h.Set("profileName");
	AT_PORTABLE_TEST_ASSERT(context, h.caption == L"Caption profile \u03A9");
	h.Set("kernelType");
	ATFirmwareInfo info {};
	AT_PORTABLE_TEST_ASSERT(context, h.machine.sim->GetFirmwareManager()->GetFirmwareInfo(h.machine.sim->GetActualKernelId(), info));
	AT_PORTABLE_TEST_ASSERT(context, h.caption == L"ATOS");
	return true;
}

bool ATTestAltirraWindowCaptionPeriodicAndSuppression(ATPortableTestContext& context) {
	CaptionHarness h;
	h.Set("\"tick=\" frame \" fps=\" fps \" cpu=\" hostCpu");
	h.updater->Update(true, 17, 59.94f, 12.5f);
	AT_PORTABLE_TEST_ASSERT(context, h.caption == L"tick=17 fps=59.940 cpu=12.5%");
	h.updater->SetFullScreen(true);
	h.updater->Update(true, 18, 60.0f, 13.0f);
	AT_PORTABLE_TEST_ASSERT(context, h.caption == L"tick=18 fps=60.000 cpu=13.0%");
	h.updater->Update(false, 19, 0, 0);
	AT_PORTABLE_TEST_ASSERT(context, h.caption == L"tick=19 fps=0.000 cpu=0.0%");
	h.updater->Update(false, 20, 0, 0);
	AT_PORTABLE_TEST_ASSERT(context, h.caption == L"tick=19 fps=0.000 cpu=0.0%");
	return true;
}

bool ATTestAltirraWindowCaptionNoSimulationMutation(ATPortableTestContext& context) {
	CaptionHarness h;
	const auto mode = h.machine.sim->GetHardwareMode();
	const auto video = h.machine.sim->GetVideoStandard();
	const uint32 changes = h.machine.sim->GetConfigChangeCounter();
	const uint64 tick = h.machine.sim->GetScheduler()->GetTick64(), coldStart = h.machine.sim->GetColdStartId();
	h.Set("hardwareType videoType frame fps hostCpu");
	h.updater->CheckForStateChange(true);
	AT_PORTABLE_TEST_ASSERT(context, h.machine.sim->GetHardwareMode() == mode);
	AT_PORTABLE_TEST_ASSERT(context, h.machine.sim->GetVideoStandard() == video);
	AT_PORTABLE_TEST_ASSERT(context, h.machine.sim->GetConfigChangeCounter() == changes);
	AT_PORTABLE_TEST_ASSERT(context, h.machine.sim->GetScheduler()->GetTick64() == tick && h.machine.sim->GetColdStartId() == coldStart);
	return true;
}
