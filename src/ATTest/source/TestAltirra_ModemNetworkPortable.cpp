// Complete modem state machine with real localhost peers and serial/audio hosts.
#include <at/attest/portabletest.h>
#include "modemportablefixture.h"
#include "modemtcptestpeer.h"
using namespace ModemPortable;
using namespace ModemTCPPortable;

namespace {
	bool WaitResponse(Machine& machine, std::string& output, const std::string& token = "CONNECT") {
		return machine.Wait([&] { output += machine.Drain(); return output.find(token) != std::string::npos; });
	}
	bool Outbound(Machine& machine, NativePeer& peer, std::string& banner) {
		const auto service = std::to_string(peer.mpListener->GetLocalAddress().mPort);
		machine.modem->Dial("127.0.0.1", service.c_str(), "portable peer");
		return WaitResponse(machine, banner) && machine.modem->GetStatus().mbCarrierDetect && peer.EnsureServer();
	}
	bool StartListener(Machine& machine, NativePeer& peer, uint16& port, ATSocketAddressType type = ATSocketAddressType::IPv4) {
		port = ReserveLocalPort(ATSocketAddressType::IPv4);
		if (!port) return false;
		machine.config.mListenPort = port;
		machine.config.mbListenForIPv6 = type == ATSocketAddressType::IPv6;
		machine.modem->SetConfig(machine.config);
		return machine.Wait([&] { return peer.Connect(type, port, 100); });
	}
}

bool ATTestAltirraModemNetworkBinaryTransfer(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer; AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho()); std::string banner;
	AT_PORTABLE_TEST_ASSERT(context, Outbound(f, peer, banner) && banner == "\r\nCONNECT 9600\r\n");
	std::string payload; for (unsigned i = 0; i < 5000; ++i) payload += char((i * 37 + 7) & 255);
	f.Write(payload);
	std::vector<uint8> wire(payload.size());
	AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, true, wire.data(), (uint32)wire.size()));
	AT_PORTABLE_TEST_ASSERT(context, std::equal(wire.begin(), wire.end(), payload.begin(), [](uint8 a, char b) { return a == (uint8)b; }));
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(payload.data(), (uint32)payload.size()));
	std::string received; std::vector<uint32> rates;
	AT_PORTABLE_TEST_ASSERT(context, f.Wait([&] { received += f.Drain(&rates); return received.size() >= payload.size(); }));
	AT_PORTABLE_TEST_ASSERT(context, received == payload && std::all_of(rates.begin(), rates.end(), [](auto rate) { return rate == 9600; }));
	AT_PORTABLE_TEST_ASSERT(context, !f.wrongThread && !f.indicators.wrongThread);
	return true;
}

bool ATTestAltirraModemNetworkBaudBanners(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	for (uint32 rate : {300U, 600U, 1200U, 2400U, 4800U, 7200U, 9600U, 12000U, 14400U, 19200U, 38400U, 57600U, 115200U, 230400U}) {
		NativePeer peer; AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
		Machine f; f.config.mConnectionSpeed = rate; f.modem->SetConfig(f.config);
		AT_PORTABLE_TEST_ASSERT(context, f.NoEcho()); std::string banner;
		AT_PORTABLE_TEST_ASSERT(context, Outbound(f, peer, banner));
		const auto expected = std::string("\r\nCONNECT") + (rate == 300 ? "" : " " + std::to_string(rate)) + "\r\n";
		AT_PORTABLE_TEST_ASSERT(context, banner == expected);
		const uint8 value = 0xA6; AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(&value, 1));
		std::string received; std::vector<uint32> rates;
		AT_PORTABLE_TEST_ASSERT(context, f.Wait([&] { received += f.Drain(&rates); return !received.empty(); }));
		AT_PORTABLE_TEST_ASSERT(context, received == std::string(1, char(value)) && rates == std::vector<uint32>{rate});
	}
	return true;
}

bool ATTestAltirraModemNetworkNumericBanner(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	for (const auto [rate, response] : {std::pair{300U,1U}, {1200U,5U}, {9600U,12U}, {230400U,20U}}) {
		NativePeer peer; AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
		Machine f; f.config.mConnectionSpeed = rate; f.modem->SetConfig(f.config);
		AT_PORTABLE_TEST_ASSERT(context, f.NoEcho() && f.Command("V0") == "0\r");
		const auto service = std::to_string(peer.mpListener->GetLocalAddress().mPort);
		f.modem->Dial("127.0.0.1", service.c_str()); std::string output;
		AT_PORTABLE_TEST_ASSERT(context, f.Wait([&] { output += f.Drain(); return !output.empty(); }));
		AT_PORTABLE_TEST_ASSERT(context, output == std::to_string(response) + "\r" && f.modem->GetStatus().mbCarrierDetect);
	}
	return true;
}

bool ATTestAltirraModemNetworkIPCommand(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer; AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho());
	std::string output = f.Command("DI127.0.0.1 " + std::to_string(peer.mpListener->GetLocalAddress().mPort));
	AT_PORTABLE_TEST_ASSERT(context, WaitResponse(f, output) && output == "\r\nCONNECT 9600\r\n");
	AT_PORTABLE_TEST_ASSERT(context, peer.EnsureServer() && f.modem->GetStatus().mbCarrierDetect);
	return true;
}

bool ATTestAltirraModemNetworkOutboundDisabled(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer; AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho()); f.config.mbAllowOutbound = false; f.modem->SetConfig(f.config);
	const auto service = std::to_string(peer.mpListener->GetLocalAddress().mPort);
	AT_PORTABLE_TEST_ASSERT(context, f.Command("DI127.0.0.1 " + service) == "\r\nNO DIALTONE\r\n");
	f.modem->Dial("127.0.0.1", service.c_str()); f.Advance(10000000);
	AT_PORTABLE_TEST_ASSERT(context, f.Drain() == "\r\nNO DIALTONE\r\n" && !f.modem->GetStatus().mbCarrierDetect);
	peer.mDispatcher.RunCallbacks();
	AT_PORTABLE_TEST_ASSERT(context, !peer.mListenerStatus.mbCanAccept);
	return true;
}

bool ATTestAltirraModemNetworkRefusal(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	const uint16 port = ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context, port);
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho());
	const auto service = std::to_string(port); f.modem->Dial("127.0.0.1", service.c_str()); std::string output;
	AT_PORTABLE_TEST_ASSERT(context, WaitResponse(f, output, "NO ANSWER") && output == "\r\nNO ANSWER\r\n");
	AT_PORTABLE_TEST_ASSERT(context, !f.modem->GetStatus().mbCarrierDetect && f.Command("") == "\r\nOK\r\n");
	return true;
}

bool ATTestAltirraModemNetworkEscapeAndResume(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer; AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho()); std::string output;
	AT_PORTABLE_TEST_ASSERT(context, Outbound(f, peer, output));
	f.Advance(1800000); f.Write("+++"); f.Advance(1800000);
	AT_PORTABLE_TEST_ASSERT(context, f.Drain() == "\r\nOK\r\n" && f.indicators.value.find("(in command mode)") != std::string::npos);
	AT_PORTABLE_TEST_ASSERT(context, f.Command("O") == "\r\nCONNECT 9600\r\n");
	f.Write("resume"); uint8 data[16] {};
	AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, true, data, 9));
	AT_PORTABLE_TEST_ASSERT(context, std::string((const char *)data, 9) == "+++resume");
	return true;
}

bool ATTestAltirraModemNetworkInterruptedEscape(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer; AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho()); std::string output;
	AT_PORTABLE_TEST_ASSERT(context, Outbound(f, peer, output));
	f.Advance(1800000); f.Write("+++x"); f.Advance(1800000);
	AT_PORTABLE_TEST_ASSERT(context, f.Drain().empty());
	f.Write("data"); uint8 wire[8] {};
	AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, true, wire, 8) && std::string((const char *)wire, 8) == "+++xdata");
	return true;
}

bool ATTestAltirraModemNetworkDTRHangup(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer; AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho()); std::string output;
	AT_PORTABLE_TEST_ASSERT(context, Outbound(f, peer, output));
	ATDeviceSerialTerminalState terminal; terminal.mbDataTerminalReady = false; f.modem->SetTerminalState(terminal);
	AT_PORTABLE_TEST_ASSERT(context, !f.modem->GetStatus().mbCarrierDetect && peer.WaitForServerClosed());
	AT_PORTABLE_TEST_ASSERT(context, f.Drain() == "\r\nOK\r\n");
	AT_PORTABLE_TEST_ASSERT(context, f.Command("") == "\r\nOK\r\n");
	return true;
}

bool ATTestAltirraModemNetworkIncomingAnswer(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer; Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho()); uint16 port;
	AT_PORTABLE_TEST_ASSERT(context, StartListener(f, peer, port));
	std::string output; AT_PORTABLE_TEST_ASSERT(context, WaitResponse(f, output, "RING"));
	AT_PORTABLE_TEST_ASSERT(context, !f.modem->GetStatus().mbCarrierDetect && std::any_of(f.statuses.begin(), f.statuses.end(), [](const auto& status) { return status.mbRinging; }));
	output = f.Command("A");
	AT_PORTABLE_TEST_ASSERT(context, WaitResponse(f, output) && f.modem->GetStatus().mbCarrierDetect);
	AT_PORTABLE_TEST_ASSERT(context, peer.SendClient("incoming", 8)); std::string data;
	AT_PORTABLE_TEST_ASSERT(context, f.Wait([&] { data += f.Drain(); return data.size() == 8; }) && data == "incoming");
	f.modem->HangUp();
	AT_PORTABLE_TEST_ASSERT(context, !f.modem->GetStatus().mbCarrierDetect && f.Command("") == "\r\nOK\r\n");
	return true;
}
bool ATTestAltirraModemNetworkInitialRingDuration(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context,sockets.mbInitialized); NativePeer peer; Machine f; uint16 port;
	AT_PORTABLE_TEST_ASSERT(context,f.NoEcho() && StartListener(f,peer,port) && f.Wait([&] { return f.modem->GetStatus().mbRinging; }));
	f.Advance(1789772); AT_PORTABLE_TEST_ASSERT(context,f.modem->GetStatus().mbRinging);
	f.Advance(1789773+11400); AT_PORTABLE_TEST_ASSERT(context,!f.modem->GetStatus().mbRinging && f.Drain()=="\r\nRING\r\n"); return true;
}

bool ATTestAltirraModemNetworkAutoAnswerDTR(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer; Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho()); f.Command("S0=1");
	ATDeviceSerialTerminalState terminal; terminal.mbDataTerminalReady = false; f.modem->SetTerminalState(terminal);
	uint16 port; AT_PORTABLE_TEST_ASSERT(context, StartListener(f, peer, port));
	std::string output; AT_PORTABLE_TEST_ASSERT(context, WaitResponse(f, output, "RING"));
	f.Advance(5400000);
	AT_PORTABLE_TEST_ASSERT(context, !f.modem->GetStatus().mbCarrierDetect && f.Drain().find("CONNECT") == std::string::npos);
	terminal.mbDataTerminalReady = true; f.modem->SetTerminalState(terminal); output.clear();
	AT_PORTABLE_TEST_ASSERT(context, WaitResponse(f, output) && f.modem->GetStatus().mbCarrierDetect);
	return true;
}

bool ATTestAltirraModemNetworkIncomingIPv6(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer; Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho()); uint16 port;
	AT_PORTABLE_TEST_ASSERT(context, StartListener(f, peer, port, ATSocketAddressType::IPv6));
	std::string output; AT_PORTABLE_TEST_ASSERT(context, WaitResponse(f, output, "RING"));
	AT_PORTABLE_TEST_ASSERT(context, f.indicators.value.find('[') != std::string::npos && f.indicators.value.find("]:") != std::string::npos);
	return true;
}

bool ATTestAltirraModemNetworkDrainOnClose(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer; AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho()); f.Command("S10=1"); std::string banner;
	AT_PORTABLE_TEST_ASSERT(context, Outbound(f, peer, banner));
	const std::string payload(5000, 'd'); AT_PORTABLE_TEST_ASSERT(context, peer.SendServer(payload.data(), (uint32)payload.size()));
	peer.mpServer->ShutdownSocket(true, false); std::string output;
	AT_PORTABLE_TEST_ASSERT(context, f.Wait([&] { output += f.Drain(); return output.find("NO CARRIER") != std::string::npos; }));
	AT_PORTABLE_TEST_ASSERT(context, output == payload + "\r\nNO CARRIER\r\n" && !f.modem->GetStatus().mbCarrierDetect);
	f.Advance(1000000); AT_PORTABLE_TEST_ASSERT(context, f.Drain().empty());
	return true;
}

bool ATTestAltirraModemNetworkQueuedShutdown(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer; AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho()); std::string banner;
	AT_PORTABLE_TEST_ASSERT(context, Outbound(f, peer, banner)); const auto ready = f.ready;
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer("queued", 6) && f.wake.tryWait(3000));
	f.modem->Shutdown(); f.modem = nullptr; f.dispatcher.RunCallbacks(); f.Advance(1000000);
	AT_PORTABLE_TEST_ASSERT(context, f.ready == ready && f.indicators.cleared);
	return true;
}

bool ATTestAltirraModemNetworkReadReadyOwner(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer; AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho()); std::string banner;
	AT_PORTABLE_TEST_ASSERT(context, Outbound(f, peer, banner)); const auto ready = f.ready;
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer("ready", 5) && f.wake.tryWait(3000));
	f.dispatcher.RunCallbacks();
	AT_PORTABLE_TEST_ASSERT(context, f.ready == ready + 1 && !f.wrongThread && f.Drain() == "ready");
	return true;
}

bool ATTestAltirraModemNetworkReadReadyShutdown(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer; AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho()); std::string banner;
	AT_PORTABLE_TEST_ASSERT(context, Outbound(f, peer, banner)); unsigned calls = 0;
	f.modem->SetOnReadReady([&] { ++calls; f.modem->Shutdown(); f.modem = nullptr; });
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer("stop", 4) && f.wake.tryWait(3000));
	f.dispatcher.RunCallbacks(); f.Advance(1000000);
	AT_PORTABLE_TEST_ASSERT(context, calls == 1 && f.indicators.cleared);
	return true;
}

bool ATTestAltirraModemNetworkListenBeforeInit(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer; Machine f(kATRS232DeviceMode_850, false);
	const uint16 port = ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context, port);
	f.config.mListenPort = port; f.modem->SetConfig(f.config);
	AT_PORTABLE_TEST_ASSERT(context, !peer.Connect(ATSocketAddressType::IPv4, port, 250));
	f.Start();
	AT_PORTABLE_TEST_ASSERT(context, f.Wait([&] { return peer.Connect(ATSocketAddressType::IPv4, port, 100); }));
	return true;
}

bool ATTestAltirraModemNetworkListenerRebind(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho());
	const uint16 first = ReserveLocalPort(ATSocketAddressType::IPv4);
	uint16 second = first;
	for (unsigned attempt = 0; attempt < 8 && second == first; ++attempt) second = ReserveLocalPort(ATSocketAddressType::IPv4);
	AT_PORTABLE_TEST_ASSERT(context, first && second && first != second);
	f.config.mListenPort = first; f.modem->SetConfig(f.config); f.Advance(11400);
	f.config.mListenPort = second; f.modem->SetConfig(f.config);
	NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, f.Wait([&] { return peer.Connect(ATSocketAddressType::IPv4, second, 100); }));
	std::string output; AT_PORTABLE_TEST_ASSERT(context, WaitResponse(f, output, "RING"));
	return true;
}

bool ATTestAltirraModemNetworkResumeQueuedRead(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer; AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	Machine f; AT_PORTABLE_TEST_ASSERT(context, f.NoEcho()); std::string banner;
	AT_PORTABLE_TEST_ASSERT(context, Outbound(f, peer, banner));
	f.Advance(1800000); f.Write("+++"); f.Advance(1800000); f.Drain();
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer("held", 4) && f.wake.tryWait(3000));
	f.dispatcher.RunCallbacks(); AT_PORTABLE_TEST_ASSERT(context, f.Drain().empty());
	std::string output; f.modem->SetOnReadReady([&] { output += f.Drain(); });
	f.Command("O");
	AT_PORTABLE_TEST_ASSERT(context, output == "\r\nCONNECT 9600\r\nheld");
	return true;
}

bool ATTestAltirraModemNetwork1030EarlyRead(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer; AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	Machine f(kATRS232DeviceMode_1030); std::string output; unsigned callbacks = 0;
	f.modem->SetOnReadReady([&] { ++callbacks; output += f.Drain(); });
	const auto service = std::to_string(peer.mpListener->GetLocalAddress().mPort);
	f.modem->Dial("127.0.0.1", service.c_str()); f.Advance(1000);
	AT_PORTABLE_TEST_ASSERT(context, peer.EnsureServer() && peer.SendServer("early", 5) && f.wake.tryWait(3000));
	f.dispatcher.RunCallbacks();
	AT_PORTABLE_TEST_ASSERT(context, output.empty() && callbacks == 1);
	AT_PORTABLE_TEST_ASSERT(context, f.Wait([&] { return output == "early"; }) && callbacks >= 2 && f.modem->GetStatus().mbCarrierDetect);
	return true;
}

bool ATTestAltirraModemNetwork1030Pulse(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer; AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	Machine f(kATRS232DeviceMode_1030);
	f.config.mDialAddress = "127.0.0.1"; f.config.mDialService = std::to_string(peer.mpListener->GetLocalAddress().mPort).c_str(); f.modem->SetConfig(f.config);
	f.modem->OffHook();
	for (unsigned pulse = 0; pulse < 2; ++pulse) {
		f.modem->OnHook(); f.Advance(107386); f.modem->OffHook();
		if (!pulse) f.Advance(71591);
	}
	f.Advance(2684659);
	AT_PORTABLE_TEST_ASSERT(context, f.Wait([&] { return f.modem->GetStatus().mbCarrierDetect; }) && peer.EnsureServer());
	AT_PORTABLE_TEST_ASSERT(context, f.indicators.value.find("2 (") != std::string::npos);
	AT_PORTABLE_TEST_ASSERT(context, peer.SendServer("pulse", 5)); std::string output;
	AT_PORTABLE_TEST_ASSERT(context, f.Wait([&] { output += f.Drain(); return output == "pulse"; }));
	return true;
}

bool ATTestAltirraModemNetwork1030Tone(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer; AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	Machine f(kATRS232DeviceMode_1030); ModemSoundPortable::Rig generator;
	f.config.mDialAddress = "127.0.0.1"; f.config.mDialService = std::to_string(peer.mpListener->GetLocalAddress().mPort).c_str(); f.modem->SetConfig(f.config);
	f.modem->SetAudioToPhoneEnabled(true); f.modem->OffHook();
	AT_PORTABLE_TEST_ASSERT(context, f.audio.tap);
	for (unsigned key : {1U, 2U, 11U}) {
		generator.engine.PlayDTMFTone(key);
		for (unsigned segment = 0; segment < 2; ++segment) {
			if (segment) generator.engine.Stop();
			for (unsigned block = 0; block < 12; ++block) {
				const auto samples = generator.mixer.Render(512);
				if (f.audio.tap) f.audio.tap->WriteInternalAudio(samples.data(), (uint32)samples.size(), f.fast.GetTick());
				f.Advance((uint32)samples.size() * 28);
			}
		}
	}
	AT_PORTABLE_TEST_ASSERT(context, f.Wait([&] { return f.modem->GetStatus().mbCarrierDetect; }) && peer.EnsureServer());
	AT_PORTABLE_TEST_ASSERT(context, f.indicators.value.find("12 (") != std::string::npos);
	return true;
}

bool ATTestAltirraModemNetwork1030AnswerCancelsDial(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	for (bool tone : {false, true}) {
		NativePeer peer; Machine f(kATRS232DeviceMode_1030); uint16 port;
		f.modem->OffHook();
		if (tone) {
			ModemSoundPortable::Rig generator;
			f.modem->SetAudioToPhoneEnabled(true);
			AT_PORTABLE_TEST_ASSERT(context, f.audio.tap);
			generator.engine.PlayDTMFTone(1);
			for (unsigned segment = 0; segment < 2; ++segment) {
				if (segment) generator.engine.Stop();
				for (unsigned block = 0; block < 12; ++block) {
					const auto samples = generator.mixer.Render(512);
					f.audio.tap->WriteInternalAudio(samples.data(), (uint32)samples.size(), f.fast.GetTick());
					f.Advance((uint32)samples.size() * 28);
				}
			}
		} else {
			f.modem->OnHook(); f.Advance(107386); f.modem->OffHook();
		}
		// Answer before the pending pulse/tone digit's timeout can dial out.
		AT_PORTABLE_TEST_ASSERT(context, StartListener(f, peer, port));
		AT_PORTABLE_TEST_ASSERT(context, f.Wait([&] { return f.modem->GetStatus().mbCarrierDetect; }));
		f.Advance(7159090);
		AT_PORTABLE_TEST_ASSERT(context, f.modem->GetStatus().mbCarrierDetect);
		AT_PORTABLE_TEST_ASSERT(context, peer.SendClient("answered", 8)); std::string output;
		AT_PORTABLE_TEST_ASSERT(context, f.Wait([&] { output += f.Drain(); return output.size() == 8; }) && output == "answered");
	}
	return true;
}

bool ATTestAltirraModemNetworkFullHandshake(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	for (const auto mode : {ATModemNetworkMode::None, ATModemNetworkMode::Minimal, ATModemNetworkMode::Full}) {
		NativePeer peer; AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
		Machine f; f.config.mNetworkMode = mode; f.modem->SetConfig(f.config); AT_PORTABLE_TEST_ASSERT(context, f.NoEcho());
		const auto service = std::to_string(peer.mpListener->GetLocalAddress().mPort);
		f.modem->Dial("127.0.0.1", service.c_str()); f.Advance(1000000);
		const auto audio = f.AudioFrame();
		AT_PORTABLE_TEST_ASSERT(context, mode == ATModemNetworkMode::None ? ModemSoundPortable::Matches(audio, {}) : ModemSoundPortable::Audible(audio));
		std::string output;
		AT_PORTABLE_TEST_ASSERT(context, f.Wait([&] { output += f.Drain(); return output.find("CONNECT") != std::string::npos; }, 10000));
		AT_PORTABLE_TEST_ASSERT(context, output == "\r\nCONNECT 9600\r\n" && f.modem->GetStatus().mbCarrierDetect);
		AT_PORTABLE_TEST_ASSERT(context, ModemSoundPortable::Matches(f.AudioFrame(), {}));
	}
	return true;
}
