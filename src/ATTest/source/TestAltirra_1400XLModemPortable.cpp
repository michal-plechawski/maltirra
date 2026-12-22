// Register-level 1400XL integration with the real ACIA, modem and localhost TCP.
#include <at/attest/portabletest.h>
#include "hardware1400portablefixture.h"
#include "modemtcptestpeer.h"
using namespace Hardware1400Portable;
using namespace ModemTCPPortable;
namespace {
	ATPropertySet Settings(uint16 port = 0) {
		ATPropertySet settings; settings.SetUint32("port", port); settings.SetBool("ipv6", false);
		settings.SetBool("telnet", false); settings.SetString("netmode", L"none"); return settings;
	}
	bool Ring(Machine& machine, NativePeer& peer, uint16 port) {
		machine.Serial();
		if (!machine.Wait([&] { return peer.Connect(ATSocketAddressType::IPv4, port, 100); })) return false;
		return machine.Wait([&] { return (machine.Debug(0xD10D) & 0xC0) == 0x80 && (machine.Status() & 2); });
	}
	bool Answer(Machine& machine) {
		machine.Read(0xD10D); machine.Write(0xD108, 0x10);
		// DCD and the end of ringing can latch successive modem IRQs. Service
		// both so a later hang-up is visible through the ACIA's frozen status.
		return machine.Wait([&] { return !(machine.Read(0xD10D) & 0x20) && !(machine.Debug(0xD10D) & 0x80); });
	}
}
bool ATTestAltirra1400XLModemIncoming(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	const uint16 port = ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context, port);
	Machine f(true, 0, Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, Ring(f, peer, port) && f.irq.Asserted());
	AT_PORTABLE_TEST_ASSERT(context, Answer(f));
	f.Write(0xD108, 0); AT_PORTABLE_TEST_ASSERT(context, f.Wait([&] { return (f.Debug(0xD10D) & 0xA0) == 0xA0; }));
	AT_PORTABLE_TEST_ASSERT(context, f.Status() & 2); f.Read(0xD10D);
	AT_PORTABLE_TEST_ASSERT(context, !(f.Status() & 2) && !f.irq.Asserted()); return true;
}
bool ATTestAltirra1400XLModemSerialTransfer(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	const uint16 port = ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context, port);
	Machine f(true, 0, Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, Ring(f, peer, port) && Answer(f));
	const uint8 data[] = {0,0x80,0xFF,0x0D,0x0A,0x55,0xA6};
	for (uint8 byte : data) { f.Write(0xD10C, byte); f.Advance(60000); }
	std::array<uint8, sizeof data> sent {};
	AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, false, sent.data(), uint32(sent.size())) && std::equal(sent.begin(), sent.end(), std::begin(data)));
	AT_PORTABLE_TEST_ASSERT(context, peer.SendClient(data, sizeof data));
	Bytes received; bool valid = true;
	const uint64 start = f.core->mScheduler.GetTick64();
	const bool complete = f.Wait([&] {
		const uint8 status = f.Debug(0xD10D);
		if (status & 8) {
			valid &= !(status & 7) && (status & 0x80) && (f.Status() & 2) && f.irq.Asserted();
			const uint8 debug = f.Debug(0xD10C); valid &= (f.Debug(0xD10D) & 8) != 0;
			received.push_back(f.Read(0xD10C)); valid &= received.back() == debug && !(f.Debug(0xD10D) & 8);
			f.Read(0xD10D); valid &= !(f.Status() & 2) && !f.irq.Asserted();
		}
		return received.size() >= sizeof data;
	}, 3000, 10000, 0); // Five polls per character; yield to TCP without sleeping during each frame.
	if (!complete) std::fprintf(stderr, "FAILED: 1400XL receive: %zu/%zu bytes, status $%02X, emulated cycles %llu\n", received.size(), sizeof data, unsigned(f.Debug(0xD10D)), (unsigned long long)(f.core->mScheduler.GetTick64()-start));
	AT_PORTABLE_TEST_ASSERT(context, complete);
	AT_PORTABLE_TEST_ASSERT(context, valid && received == Bytes(std::begin(data), std::end(data)));
	return true;
}
bool ATTestAltirra1400XLModemPulseDial(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	NativePeer peer; AT_PORTABLE_TEST_ASSERT(context, peer.MakeListener());
	auto settings = Settings(); const auto service = std::to_wstring(peer.mpListener->GetLocalAddress().mPort);
	settings.SetString("dialaddr", L"127.0.0.1"); settings.SetString("dialsvc", service.c_str());
	Machine f(true, 0, settings); f.Serial(); f.Write(0xD108, 0x13);
	for (unsigned pulse = 0; pulse < 2; ++pulse) { f.Write(0xD108, 3); f.Advance(107386); f.Write(0xD108, 0x13); f.Advance(71591); }
	f.Write(0xD108, 0x33); f.Advance(7159090);
	AT_PORTABLE_TEST_ASSERT(context, f.Wait([&] { return !(f.Read(0xD10D) & 0x20); }) && peer.EnsureServer());
	f.Write(0xD10C, 0xA6); f.Advance(60000); uint8 byte = 0;
	AT_PORTABLE_TEST_ASSERT(context, ReadNativeExact(peer, true, &byte, 1) && byte == 0xA6 && f.audio.tap); return true;
}
bool ATTestAltirra1400XLModemQueuedShutdown(ATPortableTestContext& context) {
	SocketSystemScope sockets; AT_PORTABLE_TEST_ASSERT(context, sockets.mbInitialized);
	const uint16 port = ReserveLocalPort(ATSocketAddressType::IPv4); AT_PORTABLE_TEST_ASSERT(context, port);
	Machine f(true, 0, Settings(port)); NativePeer peer;
	AT_PORTABLE_TEST_ASSERT(context, Ring(f, peer, port) && Answer(f));
	AT_PORTABLE_TEST_ASSERT(context, peer.SendClient("queued", 6) && f.wake.tryWait(3000));
	f.Stop(); f.device = nullptr; f.dispatcher.RunCallbacks(); f.Advance(1000000);
	AT_PORTABLE_TEST_ASSERT(context, !f.irq.Asserted() && !f.pbi.IsROMOverlayActive() && !f.audio.tap && !f.audio.blocks); return true;
}
