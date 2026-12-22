// Serial contracts for the full modem emulator with production host services.
#include <at/attest/portabletest.h>
#include "modemportablefixture.h"
#include "devicemanagerportablefixture.h"
using namespace ModemPortable;

bool ATTestAltirraModemRegisters(ATPortableTestContext& context) {
	ATModemRegisters r;
	AT_PORTABLE_TEST_ASSERT(context, r.mAutoAnswerRings == 0 && r.mEscapeChar == '+' && r.mLineTermChar == 13 && r.mRespFormatChar == 10 && r.mCommandEditChar == 8);
	AT_PORTABLE_TEST_ASSERT(context, r.mDialToneWaitTime == 2 && r.mDialCarrierWaitTime == 50 && r.mDialPauseTime == 2 && r.mLostCarrierWaitTime == 14 && r.mDTMFToneDuration == 95 && r.mEscapePromptDelay == 50);
	AT_PORTABLE_TEST_ASSERT(context, r.mbEchoMode && !r.mbQuietMode && r.mbToneDialMode && !r.mbShortResponses && r.mExtendedResultCodes == 4 && r.mbReportCarrier && r.mDTRMode == 2);
	return true;
}

bool ATTestAltirraModemInterfaces(ATPortableTestContext& context) {
	Machine f; ATDeviceInfo info {}; f.modem->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef == &g_ATDeviceDefModem && std::string(info.mpDef->mpTag) == "modem");
	AT_PORTABLE_TEST_ASSERT(context, f.modem->AsInterface(IATDeviceSerial::kTypeID) == static_cast<IATDeviceSerial *>(f.modem.get()));
	AT_PORTABLE_TEST_ASSERT(context, f.modem->AsInterface(IATDeviceScheduling::kTypeID) && f.modem->AsInterface(IATDeviceAudioOutput::kTypeID) && f.modem->AsInterface(IATDeviceDiagnostics::kTypeID));
	const auto state = f.modem->GetStatus();
	AT_PORTABLE_TEST_ASSERT(context, !state.mbCarrierDetect && state.mbClearToSend && state.mbDataSetReady && !state.mbRinging);
	return true;
}

bool ATTestAltirraModemSettings(ATPortableTestContext& context) {
	Machine f; ATPropertySet p;
	p.SetBool("outbound", false); p.SetBool("telnet", false); p.SetBool("ipv6", false);
	p.SetBool("check_rate", true); p.SetBool("unthrottled", true); p.SetUint32("connect_rate", 19200);
	p.SetString("termtype", L"VT100"); p.SetString("dialaddr", L"127.0.0.1"); p.SetString("dialsvc", L"1234"); p.SetString("netmode", L"minimal");
	AT_PORTABLE_TEST_ASSERT(context, f.modem->SetSettings(p));
	ATPropertySet q; f.modem->GetSettings(q);
	AT_PORTABLE_TEST_ASSERT(context, !q.GetBool("outbound") && !q.GetBool("telnet") && !q.GetBool("ipv6") && q.GetBool("check_rate") && q.GetBool("unthrottled"));
	AT_PORTABLE_TEST_ASSERT(context, q.GetUint32("connect_rate") == 19200 && std::wstring(q.GetString("termtype")) == L"VT100" && std::wstring(q.GetString("dialaddr")) == L"127.0.0.1" && std::wstring(q.GetString("dialsvc")) == L"1234" && std::wstring(q.GetString("netmode")) == L"minimal");
	return true;
}

bool ATTestAltirraModemSettingsClamp(ATPortableTestContext& context) {
	for (uint32 speed : {0U, 1U, 300U, 230400U, 0xFFFFFFFFU}) {
		ATPropertySet p; p.SetUint32("connect_rate", speed); vdrefptr<IATDevice> device;
		g_ATDeviceDefModem.mpFactoryFn(p, ~device);
		ATPropertySet q; device->GetSettings(q);
		AT_PORTABLE_TEST_ASSERT(context, q.GetUint32("connect_rate") == std::clamp(speed, 300U, 230400U));
		device->Shutdown();
	}
	return true;
}

bool ATTestAltirraModemAttention(ATPortableTestContext& context) {
	Machine f;
	AT_PORTABLE_TEST_ASSERT(context, f.Command("") == "AT\r\r\nOK\r\n");
	f.Write("at\r"); f.Advance(Machine::kCommandDelay);
	AT_PORTABLE_TEST_ASSERT(context, f.Drain() == "at\r\r\nOK\r\n");
	f.Write(std::string({char(0xC1), char(0xD4), char(0x8D)})); f.Advance(Machine::kCommandDelay);
	AT_PORTABLE_TEST_ASSERT(context, f.Drain() == "AT\r\r\nOK\r\n");
	return true;
}

bool ATTestAltirraModemCommandDeadline(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho());
	f.modem->Write(9600, 'A'); f.modem->Write(9600, 'T'); f.modem->Write(9600, '\r');
	f.Advance(223720);
	AT_PORTABLE_TEST_ASSERT(context, f.Drain().empty());
	f.Advance(1);
	AT_PORTABLE_TEST_ASSERT(context, f.Drain() == "\r\nOK\r\n");
	return true;
}

bool ATTestAltirraModemEchoAndEditing(ATPortableTestContext& context) {
	Machine f;
	AT_PORTABLE_TEST_ASSERT(context, f.Command("E1\b0") == "ATE1\b \b0\r\r\nOK\r\n");
	AT_PORTABLE_TEST_ASSERT(context, f.Command("") == "\r\nOK\r\n");
	AT_PORTABLE_TEST_ASSERT(context, f.Command("E1") == "\r\nOK\r\n");
	AT_PORTABLE_TEST_ASSERT(context, f.Command("\bE0") == "ATE0\r\r\nOK\r\n");
	return true;
}

bool ATTestAltirraModemQuietAndNumeric(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho());
	AT_PORTABLE_TEST_ASSERT(context, f.Command("V0") == "0\r");
	AT_PORTABLE_TEST_ASSERT(context, f.Command("Q1").empty());
	AT_PORTABLE_TEST_ASSERT(context, f.Command("").empty());
	AT_PORTABLE_TEST_ASSERT(context, f.Command("Q0") == "0\r");
	AT_PORTABLE_TEST_ASSERT(context, f.Command("V1") == "\r\nOK\r\n");
	return true;
}

bool ATTestAltirraModemErrors(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho());
	for (const auto command : {"E2", "V2", "X5", "&K2", "&D3", "&C2", "S99?", "S15=1", "F0", "D"})
		AT_PORTABLE_TEST_ASSERT(context, f.Command(command) == "\r\nERROR\r\n");
	AT_PORTABLE_TEST_ASSERT(context, f.Command("A") == "\r\nNO CARRIER\r\n");
	return true;
}

bool ATTestAltirraModemRegisterQueries(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho());
	for (const auto [reg, value] : {std::pair{0,0}, {2,43}, {3,13}, {4,10}, {5,8}, {6,2}, {7,50}, {8,2}, {10,14}, {11,95}, {12,50}, {15,59}})
		AT_PORTABLE_TEST_ASSERT(context, f.Command("S" + std::to_string(reg) + "?") == QueryResult(value));
	return true;
}

bool ATTestAltirraModemRegisterWrites(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho());
	for (unsigned reg : {0U, 2U, 6U, 7U, 8U, 10U, 11U, 12U}) {
		AT_PORTABLE_TEST_ASSERT(context, f.Command("S" + std::to_string(reg) + "=255") == "\r\nOK\r\n");
		AT_PORTABLE_TEST_ASSERT(context, f.Command("S" + std::to_string(reg) + "?") == QueryResult(255));
	}
	AT_PORTABLE_TEST_ASSERT(context, f.Command("S11=49") == "\r\nERROR\r\n");
	AT_PORTABLE_TEST_ASSERT(context, f.Command("S11=50") == "\r\nOK\r\n");
	return true;
}

bool ATTestAltirraModemRegisterFormatting(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho());
	AT_PORTABLE_TEST_ASSERT(context, f.Command("S3=59") == ";\nOK;\n");
	AT_PORTABLE_TEST_ASSERT(context, f.Command("S4=33", 9600, ';') == ";!OK;!");
	AT_PORTABLE_TEST_ASSERT(context, f.Command("S0?", 9600, ';') == ";!000;!;!OK;!");
	return true;
}

bool ATTestAltirraModemInvalidRegisterValues(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho());
	f.Command("S0=7");
	for (const auto value : {"", "A", "-1", "256", "4294967296", "999999999999999999999999"}) {
		AT_PORTABLE_TEST_ASSERT(context, f.Command(std::string("S0=") + value) == "\r\nERROR\r\n");
		AT_PORTABLE_TEST_ASSERT(context, f.Command("S0?") == QueryResult(7));
	}
	return true;
}

bool ATTestAltirraModemNumericOverflow(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho());
	for (const auto command : {"E4294967296", "Q4294967296", "&C4294967296", "V4294967296"})
		AT_PORTABLE_TEST_ASSERT(context, f.Command(command) == "\r\nERROR\r\n");
	return true;
}

bool ATTestAltirraModemCommandCapacity(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho());
	AT_PORTABLE_TEST_ASSERT(context, f.Command(std::string(128, ' ')) == "\r\nOK\r\n");
	AT_PORTABLE_TEST_ASSERT(context, f.Command(std::string(129, ' ')) == "\r\nERROR\r\n");
	AT_PORTABLE_TEST_ASSERT(context, f.Command("") == "\r\nOK\r\n");
	return true;
}

bool ATTestAltirraModemRepeatCommand(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho());
	f.Command("S0=7"); f.Write("A/"); f.Advance(Machine::kCommandDelay);
	AT_PORTABLE_TEST_ASSERT(context, f.Drain() == "\r\nOK\r\n");
	f.Command("E2"); f.Write("A/"); f.Advance(Machine::kCommandDelay);
	AT_PORTABLE_TEST_ASSERT(context, f.Drain() == "\r\nERROR\r\n");
	return true;
}

bool ATTestAltirraModemSavedProfile(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho());
	f.Command("S0=9&W"); f.Command("S0=2");
	AT_PORTABLE_TEST_ASSERT(context, f.Command("Z") == "\r\nOK\r\n");
	AT_PORTABLE_TEST_ASSERT(context, f.Command("S0?") == QueryResult(9));
	f.Command("&F"); AT_PORTABLE_TEST_ASSERT(context, f.NoEcho());
	AT_PORTABLE_TEST_ASSERT(context, f.Command("S0?") == QueryResult(0));
	f.Command("Z");
	AT_PORTABLE_TEST_ASSERT(context, f.Command("S0?") == QueryResult(9));
	return true;
}

bool ATTestAltirraModemProfileReport(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho()); f.Command("S0=7&W");
	const auto report = f.Command("&V");
	AT_PORTABLE_TEST_ASSERT(context, report.find("ACTIVE PROFILE:") != std::string::npos && report.find("STORED PROFILE 0:") != std::string::npos);
	AT_PORTABLE_TEST_ASSERT(context, report.find("S00:007") != std::string::npos && report.ends_with("\r\nOK\r\n"));
	return true;
}

bool ATTestAltirraModemColdReset(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho()); f.Command("S0=7&W");
	f.Write("ATI\r"); f.Advance(Machine::kCommandDelay); f.modem->ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, f.Drain().empty());
	AT_PORTABLE_TEST_ASSERT(context, f.Command("S0?") == "ATS0?\r" + QueryResult(0));
	return true;
}

bool ATTestAltirraModemWarmReset(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho()); f.Command("S0=7"); f.modem->WarmReset();
	AT_PORTABLE_TEST_ASSERT(context, f.Command("S0?") == QueryResult(7));
	return true;
}

bool ATTestAltirraModemCommandTimeout(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho()); f.Write("ATS0="); f.Advance(54000000);
	AT_PORTABLE_TEST_ASSERT(context, f.Drain() == "\r\nERROR\r\n");
	AT_PORTABLE_TEST_ASSERT(context, f.Command("") == "\r\nOK\r\n");
	return true;
}

bool ATTestAltirraModemCarrierControl(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho());
	AT_PORTABLE_TEST_ASSERT(context, f.Command("&C0") == "\r\nOK\r\n" && f.modem->GetStatus().mbCarrierDetect);
	AT_PORTABLE_TEST_ASSERT(context, f.Command("&C1") == "\r\nOK\r\n" && !f.modem->GetStatus().mbCarrierDetect);
	AT_PORTABLE_TEST_ASSERT(context, f.statuses.size() == 2 && !f.wrongThread && !f.indicators.wrongThread);
	return true;
}

bool ATTestAltirraModemRTSFlowControl(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho()); f.Command("&K3");
	ATDeviceSerialTerminalState terminal; terminal.mbRequestToSend = false; f.modem->SetTerminalState(terminal);
	f.Write("AT\r"); f.Advance(Machine::kCommandDelay);
	AT_PORTABLE_TEST_ASSERT(context, f.Drain().empty());
	const auto ready = f.ready; terminal.mbRequestToSend = true; f.modem->SetTerminalState(terminal);
	AT_PORTABLE_TEST_ASSERT(context, f.ready == ready + 1 && f.Drain() == "\r\nOK\r\n");
	f.Command("&K0"); terminal.mbRequestToSend = false; f.modem->SetTerminalState(terminal);
	AT_PORTABLE_TEST_ASSERT(context, f.Command("") == "\r\nOK\r\n");
	return true;
}

bool ATTestAltirraModemFlush(ATPortableTestContext& context) {
	Machine f; f.Write("AT\r"); f.Advance(Machine::kCommandDelay); f.modem->FlushBuffers();
	AT_PORTABLE_TEST_ASSERT(context, f.Drain().empty());
	const auto ready = f.ready;
	AT_PORTABLE_TEST_ASSERT(context, f.Command("") == "AT\r\r\nOK\r\n");
	AT_PORTABLE_TEST_ASSERT(context, f.ready == ready + 1);
	return true;
}

bool ATTestAltirraModemReadReady(ATPortableTestContext& context) {
	Machine f; const unsigned before = f.ready; f.Write("AT");
	AT_PORTABLE_TEST_ASSERT(context, f.ready == before + 1);
	uint8 byte; uint32 rate;
	AT_PORTABLE_TEST_ASSERT(context, f.modem->Read(rate, byte) && byte == 'A' && rate == 9600);
	f.Write("E0\r"); f.Advance(Machine::kCommandDelay);
	AT_PORTABLE_TEST_ASSERT(context, f.ready == before + 2 && !f.wrongThread);
	AT_PORTABLE_TEST_ASSERT(context, f.Drain() == "TE0\r\r\nOK\r\n");
	return true;
}

bool ATTestAltirraModemFraming(ATPortableTestContext& context) {
	Machine f; f.config.mbRequireMatchedDTERate = true; f.modem->SetConfig(f.config);
	AT_PORTABLE_TEST_ASSERT(context, f.NoEcho()); f.Write("AT\r"); f.Advance(Machine::kCommandDelay);
	for (const uint32 rate : {9120U, 10080U, 10081U, 0U, 0xFFFFFFFFU, 0x7FFFFFFFU}) {
		uint8 byte = 0; bool framing = false;
		AT_PORTABLE_TEST_ASSERT(context, f.modem->Read(rate, byte, framing));
		AT_PORTABLE_TEST_ASSERT(context, framing == (rate != 9120 && rate != 10080));
		if (framing) AT_PORTABLE_TEST_ASSERT(context, byte == 'U');
	}
	return true;
}

bool ATTestAltirraModemSX212(ATPortableTestContext& context) {
	Machine f(kATRS232DeviceMode_SX212); AT_PORTABLE_TEST_ASSERT(context, f.NoEcho());
	for (const auto [reg, value] : {std::pair{8,2}, {9,6}, {11,70}, {13,16}, {14,106}, {16,0}})
		AT_PORTABLE_TEST_ASSERT(context, f.Command("S" + std::to_string(reg) + "?") == QueryResult(value));
	AT_PORTABLE_TEST_ASSERT(context, f.Command("&C0") == "\r\nERROR\r\n");
	AT_PORTABLE_TEST_ASSERT(context, f.Command("S15?", 300) == QueryResult(42) && !f.modem->GetStatus().mbHighSpeed);
	AT_PORTABLE_TEST_ASSERT(context, f.Command("S15?", 1200) == QueryResult(59) && f.modem->GetStatus().mbHighSpeed);
	AT_PORTABLE_TEST_ASSERT(context, f.Command("F0") == "\r\nOK\r\n" && f.Command("S15?") == QueryResult(51));
	return true;
}

bool ATTestAltirraModem1030(ATPortableTestContext& context) {
	Machine f(kATRS232DeviceMode_1030);
	AT_PORTABLE_TEST_ASSERT(context, f.Command("").empty());
	f.modem->SetAudioToPhoneEnabled(true); f.modem->OffHook();
	AT_PORTABLE_TEST_ASSERT(context, f.audio.tap && f.audio.adds == 1);
	f.modem->OnHook();
	AT_PORTABLE_TEST_ASSERT(context, !f.audio.tap && f.audio.removes == 1);
	return true;
}

bool ATTestAltirraModem1030Audio(ATPortableTestContext& context) {
	Machine f(kATRS232DeviceMode_1030); f.modem->OffHook();
	AT_PORTABLE_TEST_ASSERT(context, ModemSoundPortable::Matches(f.AudioFrame(), {{350, .5}, {440, .5}}));
	f.modem->SetPhoneToAudioEnabled(false);
	AT_PORTABLE_TEST_ASSERT(context, ModemSoundPortable::Matches(f.AudioFrame(), {}));
	return true;
}

bool ATTestAltirraModem1030AudioRebind(ATPortableTestContext& context) {
	ATScheduler clock; ModemSoundPortable::Mixer samples(clock); AudioHost audio(samples);
	Machine f(kATRS232DeviceMode_1030);
	f.modem->SetAudioToPhoneEnabled(true); f.modem->OffHook();
	AT_PORTABLE_TEST_ASSERT(context, f.audio.tap);
	f.modem->InitAudioOutput(&audio);
	AT_PORTABLE_TEST_ASSERT(context, !f.audio.tap && audio.tap && f.audio.removes == 1 && audio.adds == 1);
	f.Stop();
	AT_PORTABLE_TEST_ASSERT(context, !audio.tap && audio.removes == 1);
	return true;
}

bool ATTestAltirraModemLifecycle(ATPortableTestContext& context) {
	Machine f; f.Write("ATS0="); f.Stop();
	const auto updates = f.indicators.updates, ready = f.ready;
	f.Advance(54000000);
	AT_PORTABLE_TEST_ASSERT(context, f.indicators.cleared && f.indicators.updates == updates && f.ready == ready);
	f.Stop();
	return true;
}

bool ATTestAltirraModemReinitialize(ATPortableTestContext& context) {
	Machine f; f.Stop(); f.Start();
	AT_PORTABLE_TEST_ASSERT(context, f.Command("") == "AT\r\r\nOK\r\n");
	return true;
}

bool ATTestAltirraModemDiagnostics(ATPortableTestContext& context) {
	Machine f; Console output; f.modem->DumpStatus(output);
	AT_PORTABLE_TEST_ASSERT(context, output.text.find("not connected") != std::string::npos && output.text.find("Command mode:     yes") != std::string::npos);
	return true;
}

bool ATTestAltirraModemInitIdempotent(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho()); f.Command("S0=7");
	f.modem->Init();
	AT_PORTABLE_TEST_ASSERT(context, f.Command("S0?") == QueryResult(7));
	f.Stop(); f.Advance(1000000);
	return true;
}

bool ATTestAltirraModemFactoryServices(ATPortableTestContext& context) {
	for (const bool mode1030 : {false, true}) {
		DeviceManagerPortable::Registry registry;
		Machine host; host.Stop();
		ATDeviceManager manager; manager.Init(); manager.RegisterService<IATAsyncDispatcher>(&host.dispatcher);
		manager.AddInitCallback([&](IATDevice& device) {
			static_cast<IATDeviceScheduling *>(device.AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(&host.fast, &host.slow);
			static_cast<IATDeviceIndicators *>(device.AsInterface(IATDeviceIndicators::kTypeID))->InitIndicators(&host.indicators);
			static_cast<IATDeviceAudioOutput *>(device.AsInterface(IATDeviceAudioOutput::kTypeID))->InitAudioOutput(&host.audio);
		});
		vdrefptr<ATModemEmulator> modem;
		if (mode1030) {
			modem = new ATModemEmulator; modem->Set1030Mode(); manager.AddDevice(modem);
			modem->SetAudioToPhoneEnabled(true); modem->OffHook();
			AT_PORTABLE_TEST_ASSERT(context, host.audio.tap);
		} else {
			modem = static_cast<ATModemEmulator *>(manager.AddDevice(&g_ATDeviceDefModem, ATPropertySet()));
			for (const char byte : std::string("AT\r")) modem->Write(9600, byte);
			host.Advance(Machine::kCommandDelay);
			std::string output; uint8 byte; uint32 rate;
			while (modem->Read(rate, byte)) output += char(byte);
			AT_PORTABLE_TEST_ASSERT(context, output == "AT\r\r\nOK\r\n");
		}
		manager.RemoveAllDevices(true); host.Advance(1000000);
		AT_PORTABLE_TEST_ASSERT(context, !host.audio.tap && host.indicators.cleared);
	}
	return true;
}
