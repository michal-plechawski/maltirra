// Portable contracts for the complete production SuperSALT device.

#include <at/atcore/device.h>
#include <at/atcore/deviceparent.h>
#include <at/atcore/devicesio.h>
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <at/atcore/deviceport.h>
#include <at/ataudio/audiooutput.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <vector>
#include <devicemanager.h>
#include <pia.h>
#include <simulator.h>
#include "simulatorportablefixture.h"
#include "siomanagerportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefSuperSALT;

namespace {

IATDevice *AddSuperSALT(ATDeviceManager& manager) {
	return manager.AddDevice(&g_ATDeviceDefSuperSALT, ATPropertySet {});
}

void ConfigurePIA(ATPIAEmulator& pia, uint8 ddra, uint8 ddrb, uint8 ora, uint8 orb) {
	const uint8 controlA = pia.ReadByte(2) & 0x3F;
	const uint8 controlB = pia.ReadByte(3) & 0x3F;
	pia.WriteByte(2, uint8(controlA & ~4)); // preserve CA2 motor control
	pia.WriteByte(0, ddra);
	pia.WriteByte(3, uint8(controlB & ~4));
	pia.WriteByte(1, ddrb);
	pia.WriteByte(2, uint8(controlA | 4));
	pia.WriteByte(0, ora);
	pia.WriteByte(3, uint8(controlB | 4));
	pia.WriteByte(1, orb);
}

// Test-only host adapter. SIO, PIA, POKEY, port wiring, scheduler, mixer and
// system traits are production implementations; the tap observes mixed audio.
struct SuperSALTFixture final : IATDeviceSchedulingService, IATAudioTap {
	SuperSALTFixture(ATHardwareMode mode = kATHardwareMode_800) {
		model.sim->SetHardwareMode(mode);
		auto *info = model.sim->GetDeviceManager()->GetService<IATDeviceSystemInfo>();
		io->mMachine.mChips.mPorts.SetPorts34Enabled(info->GetSystemInfo().mbHasPort34);
		audio->Init(*GetMachineScheduler());
		audio->SetMute(true);
		audio->SetAudioTap(this);
		manager.Init();
		manager.RegisterService<IATDevicePortManager>(&io->mMachine.mChips.mPorts);
		manager.RegisterService<IATDeviceSIOManager>(&io->mManager);
		manager.RegisterService<IATDeviceSchedulingService>(this);
		manager.RegisterService<IATDeviceSystemInfo>(info);
		manager.RegisterService<IATAudioMixer>(&audio->AsMixer());
		device = AddSuperSALT(manager);
	}
	~SuperSALTFixture() { manager.RemoveAllDevices(true); audio->SetAudioTap(nullptr); }
	ATScheduler *GetMachineScheduler() const override { return &io->mMachine.mChips.mVideo.mScheduler; }
	ATScheduler *GetSlowScheduler() const override { return &io->mMachine.mSlowScheduler; }
	ATPIAEmulator& PIA() { return io->mMachine.mChips.mPIA; }
	ATPokeyEmulator& Pokey() { return io->mMachine.mChips.mPOKEY; }
	void Bus(uint8 value) { ConfigurePIA(PIA(), 0xFF, 0, value, 0xFF); }
	void Motor(bool on) { PIA().WriteByte(2, on ? 0x34 : 0x3C); }
	uint8 ADC(uint8 channel) {
		ConfigurePIA(PIA(), 0x0F, 0, channel, 0xFF);
		Pokey().WriteByte(0x0F, 0x83);
		Pokey().WriteByte(0x0F, 0x03); // physical BREAK release starts conversion
		Pokey().SetCommandLine(true); // COMMAND gates the latched ADC onto the bus
		const uint8 control = PIA().ReadByte(2) & 0x3F;
		PIA().WriteByte(2, uint8(control & ~4));
		PIA().WriteByte(0, 0);
		PIA().WriteByte(2, uint8(control | 4));
		const uint8 value = PIA().ReadByte(0);
		Pokey().SetCommandLine(false);
		return value;
	}
	void Serial(bool bclk) {
		Pokey().WriteByte(8, 0x28); Pokey().WriteByte(4, 40); Pokey().WriteByte(6, 0);
		Pokey().WriteByte(0x0F, bclk ? 0x23 : 0x03);
		io->Tick(114);
	}
	std::vector<float> Render(uint32 count = 1024) {
		if (!nativeAudio) { audio->InitNativeAudio(); nativeAudio = true; }
		const uint64 start = GetMachineScheduler()->GetTick64();
		io->Tick(count * 28);
		mixed.clear();
		const std::vector<float> silence(count, 0);
		audio->WriteAudio(silence.data(), nullptr, count, false, false, start);
		return mixed;
	}
	void WriteRawAudio(const float *left, const float *, uint32 count, uint32) override {
		mixed.insert(mixed.end(), left, left + count);
	}
	ATSimulatorTest::Machine model;
	std::unique_ptr<SIOPortableFixture> io = std::make_unique<SIOPortableFixture>();
	std::unique_ptr<IATAudioOutput> audio {ATCreateAudioOutput()};
	ATDeviceManager manager;
	IATDevice *device = nullptr;
	std::vector<float> mixed;
	bool nativeAudio = false;
};

double Energy(const std::vector<float>& data) {
	if (data.empty()) return 0;
	double mean = 0, sum = 0;
	for (float sample : data) mean += sample;
	mean /= data.size();
	for (float sample : data) sum += (sample - mean) * (sample - mean);
	return sum / data.size();
}

unsigned Crossings(const std::vector<float>& data) {
	if (data.empty()) return 0;
	double mean = 0;
	for (float value : data) mean += value;
	mean /= data.size();
	unsigned count = 0;
	for (size_t i = 1; i < data.size(); ++i)
		count += (data[i] > mean) != (data[i - 1] > mean);
	return count;
}

}

bool ATTestAltirraSuperSALTFactoryAndLifecycle(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.BootReady());
	auto& manager = *machine.sim->GetDeviceManager();
	manager.AddDeviceDefinition(&g_ATDeviceDefSuperSALT);
	IATDevice *device = AddSuperSALT(manager);
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	ATDeviceInfo info {};
	device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef == &g_ATDeviceDefSuperSALT);
	AT_PORTABLE_TEST_ASSERT(context, device->AsInterface(IATDeviceRawSIO::kTypeID) != nullptr);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetDeviceManager()->GetService<IATDevicePortManager>() != nullptr);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetDeviceSIOManager() != nullptr);

	// Removal runs the real Shutdown path: its controller inputs detach from the PIA.
	manager.RemoveDevice(device);
	return true;
}

bool ATTestAltirraSuperSALTGPIOBusMux(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.BootReady());
	machine.sim->Suspend();
	machine.sim->SetHardwareMode(kATHardwareMode_800);
	auto& manager = *machine.sim->GetDeviceManager();
	manager.AddDeviceDefinition(&g_ATDeviceDefSuperSALT);
	auto& pia = machine.sim->GetPIA();
	// PA3 (P0 direction) and PA7 (P1 direction) are inputs; PB3/PB7
	// (their paired P2/P3 signals) are outputs controlled by the test.
	ConfigurePIA(pia, 0x00, 0x88, 0x00, 0x88);
	IATDevice *device = AddSuperSALT(manager);
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);

	// P0&P2 and P1&P3 are wired pairs. Both high bits appear at the PA
	// input nibble from the output on their matching PB nibble.
	AT_PORTABLE_TEST_ASSERT(context, (pia.ReadByte(0) & 0x88) == 0x88);
	ConfigurePIA(pia, 0x00, 0x88, 0x00, 0x00);
	AT_PORTABLE_TEST_ASSERT(context, (pia.ReadByte(0) & 0x88) == 0x00);
	ConfigurePIA(pia, 0x00, 0x88, 0x00, 0x80);
	AT_PORTABLE_TEST_ASSERT(context, (pia.ReadByte(0) & 0x88) == 0x80);
	manager.RemoveDevice(device);
	return true;
}

bool ATTestAltirraSuperSALTADCVoltages(ATPortableTestContext& context) {
	for (ATHardwareMode mode : {kATHardwareMode_800, kATHardwareMode_800XL}) {
		SuperSALTFixture f(mode);
		const std::array<uint8, 16> expected = mode == kATHardwareMode_800
			? std::array<uint8, 16> {213,213,213,213,213,213,0,0,0,0,0,8,213,106,106,0}
			: std::array<uint8, 16> {213,213,213,213,0,0,0,0,0,213,213,8,0,31,31,0};
		for (uint8 channel = 0; channel < 16; ++channel)
			AT_PORTABLE_TEST_ASSERT(context, f.ADC(channel) == expected[channel]);
		f.Motor(true);
		AT_PORTABLE_TEST_ASSERT(context, f.ADC(11) == 213);
	}
	return true;
}

bool ATTestAltirraSuperSALTPotsAndMotor(ATPortableTestContext& context) {
	SuperSALTFixture f;
	f.Bus(0xF5);
	f.Pokey().WriteByte(0x0B, 0);
	f.io->Tick(230 * 114);
	const uint8 expected[] {228,50,50,50,228,50,50,50};
	for (unsigned i = 0; i < 8; ++i)
		AT_PORTABLE_TEST_ASSERT(context, f.Pokey().ReadByte(i) == expected[i]);
	for (bool motor : {false, true, false}) {
		f.Motor(motor);
		for (unsigned port = 0; port < 4; ++port)
			AT_PORTABLE_TEST_ASSERT(context, f.io->mMachine.mChips.Trigger(port) == uint8(motor));
	}
	return true;
}

bool ATTestAltirraSuperSALTControlLinesAndRemoval(ATPortableTestContext& context) {
	SuperSALTFixture f;
	f.PIA().WriteByte(2, 0x3C); f.PIA().ReadByte(0);
	f.Motor(true);
	f.Motor(false);
	AT_PORTABLE_TEST_ASSERT(context, f.PIA().ReadByte(2) & 0x80);
	f.PIA().WriteByte(3, 0x3C); f.PIA().ReadByte(1);
	f.Pokey().SetCommandLine(true);
	AT_PORTABLE_TEST_ASSERT(context, f.PIA().ReadByte(3) & 0x80);
	f.PIA().ReadByte(1);
	f.PIA().WriteByte(3, 0x3E); // CB1 rising-edge selection is bit 1
	f.manager.RemoveDevice(f.device);
	AT_PORTABLE_TEST_ASSERT(context, f.PIA().ReadByte(3) & 0x80);
	for (unsigned port = 0; port < 4; ++port)
		AT_PORTABLE_TEST_ASSERT(context, f.io->mMachine.mChips.Trigger(port) == 1);
	f.io->Tick(10000);
	return true;
}

bool ATTestAltirraSuperSALTSerialGenerator(ATPortableTestContext& context) {
	for (uint8 rate = 0; rate < 16; ++rate) {
		SuperSALTFixture f;
		f.Bus(uint8(rate << 4));
		f.Pokey().WriteByte(0x0F, 3);
		f.Pokey().WriteByte(0x0E, 0x20);
		const auto received = f.io->Collect(120000);
		if (rate == 7 || rate == 15)
			AT_PORTABLE_TEST_ASSERT(context, received.empty());
		else
			AT_PORTABLE_TEST_ASSERT(context, !received.empty() && std::all_of(received.begin(), received.end(), [](uint8 c) { return c == 0x55; }));
	}
	return true;
}

bool ATTestAltirraSuperSALTSerialLoopback(ATPortableTestContext& context) {
	for (uint8 clock : {uint8(0), uint8(1)}) {
		SuperSALTFixture f;
		f.io->ReceiveClock();
		// External TX + asynchronous RX, or timer-4 TX + synchronous RX.
		f.Pokey().WriteByte(0x0F, clock ? 0x23 : 0x13);
		f.Bus(uint8(0x32 | clock));
		f.Pokey().WriteByte(0x0D, 0xA6);
		const auto received = f.io->Collect(10000);
		if (received != std::vector<uint8> {0xA6}) {
			std::fprintf(stderr, "SuperSALT loopback clock=%u tx=%u rx=%u bytes:", clock, f.io->mManager.GetCyclesPerBitSend(), f.io->mManager.GetCyclesPerBitRecv());
			for (uint8 c : received) std::fprintf(stderr, " %02X", unsigned(c));
			std::fprintf(stderr, "\n");
		}
		AT_PORTABLE_TEST_ASSERT(context, (received == std::vector<uint8> {0xA6}));
		f.Bus(0x70); // generator stopped, loopback disabled
		f.Pokey().WriteByte(0x0D, 0x5C);
		AT_PORTABLE_TEST_ASSERT(context, f.io->Collect(10000).empty());
	}
	return true;
}

bool ATTestAltirraSuperSALTAudioMixing(ATPortableTestContext& context) {
	for (unsigned clocks : {1U, 2U, 3U}) {
		SuperSALTFixture f;
		f.Serial((clocks & 2) != 0);
		f.Bus(uint8((clocks & 1 ? 0x30 : 0x70) | 6));
		f.Motor(true);
		f.Render();
		const auto mixed = f.Render();
		AT_PORTABLE_TEST_ASSERT(context, mixed.size() == 1024 && Energy(mixed) > 1e-5 && Crossings(mixed) > 10);
		AT_PORTABLE_TEST_ASSERT(context, std::all_of(mixed.begin(), mixed.end(), [](float v) { return std::isfinite(v); }));
		f.Motor(false);
		for (unsigned i = 0; i < 4; ++i) f.Render();
		const auto gated = f.Render();
		// No periodic transitions remain; the output filter can retain a
		// decaying DC offset after the physical clock source is gated off.
		if (!(Crossings(gated) < 3 && Energy(gated) < Energy(mixed) * 0.01))
			std::fprintf(stderr, "SuperSALT audio clocks=%u active=%g gated=%g crossings=%u\n", clocks, Energy(mixed), Energy(gated), Crossings(gated));
		AT_PORTABLE_TEST_ASSERT(context, Crossings(gated) < 3 && Energy(gated) < Energy(mixed) * 0.01);
	}
	return true;
}

bool ATTestAltirraSuperSALTReinitClockNotification(ATPortableTestContext& context) {
	SuperSALTFixture f;
	f.Serial(true); f.Bus(0x76); f.Motor(true);
	AT_PORTABLE_TEST_ASSERT(context, f.io->mManager.GetCyclesPerBitBiClock() != 0);
	f.Render();
	const auto before = f.Render();
	f.device->Shutdown();
	f.io->Tick(10000);
	f.device->Init();
	f.Pokey().WriteByte(4, 80);
	f.Render();
	const auto after = f.Render();
	if (!(Crossings(before) > 10 && Crossings(after) > 10 && Crossings(after) < Crossings(before) * 0.7))
		std::fprintf(stderr, "SuperSALT reinit clock crossings before=%u after=%u current period=%u\n", Crossings(before), Crossings(after), f.io->mManager.GetCyclesPerBitBiClock());
	AT_PORTABLE_TEST_ASSERT(context, Crossings(before) > 10 && Crossings(after) > 10 && Crossings(after) < Crossings(before) * 0.7);
	return true;
}

bool ATTestAltirraSuperSALTFullMachine6502(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.BootReady());
	auto& sim = *machine.sim;
	sim.Suspend(); sim.SetHardwareMode(kATHardwareMode_800);
	auto *device = AddSuperSALT(*sim.GetDeviceManager());
	AT_PORTABLE_TEST_ASSERT(context, device);
	const uint8 code[] {
		0xA9,0,0x8D,2,0xD3,0x8D,0,0xD3,0x8D,3,0xD3,
		0xA9,0x80,0x8D,1,0xD3,0xA9,4,0x8D,2,0xD3,0x8D,3,0xD3,
		0xA9,0,0x8D,1,0xD3,0xAD,0,0xD3,0x29,0x80,0x8D,0,0x70,
		0xA9,0xA5,0x8D,1,0x70,0x4C,42,0x20
	};
	for (size_t i = 0; i < sizeof code; ++i)
		sim.DebugGlobalWriteByte(0x2000 + uint32(i), code[i]);
	auto run = [&] {
		sim.DebugGlobalWriteByte(0x7001, 0); sim.DebugGlobalWriteByte(0xD40E, 0);
		sim.GetCPU().WarmReset(); sim.GetCPU().SetS(0xFD); sim.GetCPU().SetP(0x24); sim.GetCPU().SetPC(0x2000); sim.Resume();
		for (unsigned i = 0; i < 10 && sim.DebugReadByte(0x7001) != 0xA5; ++i)
			if (!machine.Frames(1)) return false;
		sim.Suspend(); return sim.DebugReadByte(0x7001) == 0xA5;
	};
	AT_PORTABLE_TEST_ASSERT(context, run() && sim.DebugReadByte(0x7000) == 0);
	sim.GetDeviceManager()->RemoveDevice(device);
	AT_PORTABLE_TEST_ASSERT(context, run() && sim.DebugReadByte(0x7000) == 0x80);
	return true;
}
