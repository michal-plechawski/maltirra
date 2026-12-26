// Portable contracts for the original generated-video and ComputerEyes devices.

#include <string>

#include <at/attest/portabletest.h>
#include <at/atcore/device.h>
#include <at/atcore/deviceparent.h>
#include <at/atcore/devicepia.h>
#include <at/atcore/devicevideosource.h>
#include <at/atcore/propertyset.h>
#include <at/atcore/scheduler.h>
#include <devicemanager.h>
#include "simulatorportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefComputerEyes;
extern const ATDeviceDefinition g_ATDeviceDefVideoGenerator;

namespace {
	IATDevice *AddVideoGenerator(ATDeviceManager& manager) {
		return manager.AddDevice(&g_ATDeviceDefVideoGenerator, {});
	}

	IATDevice *AddComputerEyes(ATDeviceManager& manager, const ATPropertySet& settings = {}) {
		return manager.AddDevice(&g_ATDeviceDefComputerEyes, settings);
	}

	IATDeviceBus *VideoInputBus(IATDevice *device) {
		auto *parent = static_cast<IATDeviceParent *>(device->AsInterface(IATDeviceParent::kTypeID));
		return parent ? parent->GetDeviceBus(0) : nullptr;
	}

	void ConfigurePortAOutput(ATPIAEmulator& pia, uint8 value) {
		pia.WriteByte(2, 0x00); // DDRA
		pia.WriteByte(0, 0x2F); // PA0-3 and PA5 output; PA6 input
		pia.WriteByte(2, 0x04); // select port A data
		pia.WriteByte(0, value);
	}

	// Host service adapter around the production scheduler and PIA. Keeping
	// their clock independent of CPU execution allows exact composite timing.
	struct VideoPins final : IATDeviceSchedulingService {
		VideoPins() {
			pia.Init(&scheduler);
			pia.ColdReset();
			manager.Init();
			manager.RegisterService<IATDevicePIA>(&pia);
			manager.RegisterService<IATDeviceSchedulingService>(this);
		}
		ATScheduler *GetMachineScheduler() const override { return const_cast<ATScheduler *>(&scheduler); }
		ATScheduler *GetSlowScheduler() const override { return const_cast<ATScheduler *>(&slow); }
		void Tick(uint64 count) { while (count--) { ATSCHEDULER_ADVANCE(&scheduler); } }
		void ToSample(uint32 frame, uint32 y = 140, uint32 x = 200) {
			const uint64 target = (uint64(frame) * 238875 + uint64(y) * 910 + x + 7) / 8;
			Tick(target - elapsed);
			elapsed = target;
		}
		ATScheduler scheduler, slow;
		ATPIAEmulator pia;
		ATDeviceManager manager;
		uint64 elapsed = 0;
	};
}

bool ATTestAltirraVideoGeneratorFrameContract(ATPortableTestContext& context) {
	ATDeviceManager manager;
	manager.Init();
	manager.AddDeviceDefinition(&g_ATDeviceDefVideoGenerator);
	IATDevice *device = AddVideoGenerator(manager);
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	auto *source = static_cast<IATDeviceVideoSource *>(device->AsInterface(IATDeviceVideoSource::kTypeID));
	AT_PORTABLE_TEST_ASSERT(context, source != nullptr);
	ATDeviceInfo info {};
	device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef == &g_ATDeviceDefVideoGenerator && device->IsSaveStateAgnostic());
	AT_PORTABLE_TEST_ASSERT(context, source->ReadVideoSample(360.0f, 240) == 0xFFFFFF);
	AT_PORTABLE_TEST_ASSERT(context, source->ReadVideoSample(100.0f, 240) == 0);
	AT_PORTABLE_TEST_ASSERT(context, source->ReadVideoSample(360.0f, -1) == 0 && source->ReadVideoSample(360.0f, 480) == 0);
	AT_PORTABLE_TEST_ASSERT(context, source->ReadVideoSample(0.0f, 240) == 0 && source->ReadVideoSample(720.0f, 240) == 0);
	manager.RemoveDevice(device);
	return true;
}

bool ATTestAltirraComputerEyesBrightnessSettings(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	ATDeviceManager& manager = *machine.sim->GetDeviceManager();
	manager.AddDeviceDefinition(&g_ATDeviceDefComputerEyes);
	IATDevice *eyes = AddComputerEyes(manager);
	AT_PORTABLE_TEST_ASSERT(context, eyes != nullptr);
	ATPropertySet settings;
	eyes->GetSettings(settings);
	AT_PORTABLE_TEST_ASSERT(context, settings.GetUint32("brightness", 0) == 50);
	settings.SetUint32("brightness", 0);
	AT_PORTABLE_TEST_ASSERT(context, eyes->SetSettings(settings));
	eyes->GetSettings(settings);
	AT_PORTABLE_TEST_ASSERT(context, settings.GetUint32("brightness", 100) == 0);
	settings.SetUint32("brightness", 1000);
	AT_PORTABLE_TEST_ASSERT(context, eyes->SetSettings(settings));
	eyes->GetSettings(settings);
	AT_PORTABLE_TEST_ASSERT(context, settings.GetUint32("brightness", 0) == 100);
	manager.RemoveDevice(eyes);
	return true;
}

bool ATTestAltirraComputerEyesInitialPIAOutputState(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.BootReady());
	ATDeviceManager& manager = *machine.sim->GetDeviceManager();
	manager.AddDeviceDefinition(&g_ATDeviceDefComputerEyes);
	manager.AddDeviceDefinition(&g_ATDeviceDefVideoGenerator);
	IATDevice *generator = AddVideoGenerator(manager);
	AT_PORTABLE_TEST_ASSERT(context, generator != nullptr);
	auto& pia = machine.sim->GetPIA();

	// Configure scan before the first device is added. AllocOutput does not send an initial callback.
	ConfigurePortAOutput(pia, 0x00);
	ConfigurePortAOutput(pia, 0x20);
	IATDevice *eyes = AddComputerEyes(manager);
	AT_PORTABLE_TEST_ASSERT(context, eyes != nullptr && VideoInputBus(eyes));
	VideoInputBus(eyes)->AddChildDevice(generator);
	AT_PORTABLE_TEST_ASSERT(context, (pia.ReadByte(0) & 0x40) == 0);
	VideoInputBus(eyes)->RemoveChildDevice(generator);
	manager.RemoveDevice(eyes);

	// With the device attached first, the same final PA value arrives via its output callback.
	pia.WriteByte(0, 0x00);
	eyes = AddComputerEyes(manager);
	AT_PORTABLE_TEST_ASSERT(context, eyes != nullptr && VideoInputBus(eyes));
	VideoInputBus(eyes)->AddChildDevice(generator);
	pia.WriteByte(0, 0x20);
	AT_PORTABLE_TEST_ASSERT(context, (pia.ReadByte(0) & 0x40) == 0);
	VideoInputBus(eyes)->RemoveChildDevice(generator);
	manager.RemoveDevice(eyes);
	manager.RemoveDevice(generator);
	return true;
}

bool ATTestAltirraComputerEyesTimedAcquisitionAndLiveBrightness(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.BootReady());
	ATDeviceManager& manager = *machine.sim->GetDeviceManager();
	manager.AddDeviceDefinition(&g_ATDeviceDefComputerEyes);
	manager.AddDeviceDefinition(&g_ATDeviceDefVideoGenerator);
	ATPropertySet settings;
	settings.SetUint32("brightness", 0);
	IATDevice *eyes = AddComputerEyes(manager, settings);
	IATDevice *generator = AddVideoGenerator(manager);
	AT_PORTABLE_TEST_ASSERT(context, eyes && generator);
	IATDeviceBus *bus = VideoInputBus(eyes);
	AT_PORTABLE_TEST_ASSERT(context, bus && std::string(bus->GetBusTag()) == "videoin" && std::string(bus->GetSupportedType(0)) == "videosource" && !bus->GetSupportedType(1));
	bus->AddChildDevice(generator);

	auto& pia = machine.sim->GetPIA();
	ConfigurePortAOutput(pia, 0x00);
	pia.WriteByte(0, 0x20); // PA5 starts a new ComputerEyes scan; threshold remains at its lowest raw setting.
	AT_PORTABLE_TEST_ASSERT(context, (pia.ReadByte(0) & 0x40) == 0); // initial scan blanking interval
	eyes->ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, (pia.ReadByte(0) & 0x40) == 0);
	AT_PORTABLE_TEST_ASSERT(context, machine.Frames(55));
	AT_PORTABLE_TEST_ASSERT(context, (pia.ReadByte(0) & 0x40) == 0); // generated black sample is below brightness-0 threshold
	settings.SetUint32("brightness", 100);
	AT_PORTABLE_TEST_ASSERT(context, eyes->SetSettings(settings));
	AT_PORTABLE_TEST_ASSERT(context, (pia.ReadByte(0) & 0x40) != 0); // live threshold update releases PA6 at the same sample
	bus->RemoveChildDevice(generator);
	manager.RemoveDevice(eyes);
	manager.RemoveDevice(generator);
	return true;
}

bool ATTestAltirraComputerEyesDetachShutdownAndReinit(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.BootReady());
	ATDeviceManager& manager = *machine.sim->GetDeviceManager();
	manager.AddDeviceDefinition(&g_ATDeviceDefComputerEyes);
	manager.AddDeviceDefinition(&g_ATDeviceDefVideoGenerator);
	IATDevice *eyes = AddComputerEyes(manager);
	IATDevice *generator = AddVideoGenerator(manager);
	AT_PORTABLE_TEST_ASSERT(context, eyes && generator);
	IATDeviceBus *bus = VideoInputBus(eyes);
	AT_PORTABLE_TEST_ASSERT(context, bus != nullptr);
	bus->AddChildDevice(generator);
	auto& pia = machine.sim->GetPIA();
	ConfigurePortAOutput(pia, 0x00);
	pia.WriteByte(0, 0x20);
	AT_PORTABLE_TEST_ASSERT(context, (pia.ReadByte(0) & 0x40) == 0);
	eyes->ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, (pia.ReadByte(0) & 0x40) == 0);

	bus->RemoveChildDevice(generator);
	AT_PORTABLE_TEST_ASSERT(context, generator->GetParent() == nullptr && (pia.ReadByte(0) & 0x40) != 0);
	manager.RemoveDevice(eyes);
	AT_PORTABLE_TEST_ASSERT(context, (pia.ReadByte(0) & 0x40) != 0);

	// Recreate the device against the same PIA and re-attach the real source.
	eyes = AddComputerEyes(manager);
	AT_PORTABLE_TEST_ASSERT(context, eyes && VideoInputBus(eyes));
	VideoInputBus(eyes)->AddChildDevice(generator);
	AT_PORTABLE_TEST_ASSERT(context, (pia.ReadByte(0) & 0x40) == 0);
	pia.WriteByte(0, 0x00);
	pia.WriteByte(0, 0x20);
	AT_PORTABLE_TEST_ASSERT(context, (pia.ReadByte(0) & 0x40) == 0);
	VideoInputBus(eyes)->RemoveChildDevice(generator);
	manager.RemoveDevice(eyes);
	manager.RemoveDevice(generator);
	return true;
}

bool ATTestAltirraComputerEyesExactTimingAndReset(ATPortableTestContext& context) {
	VideoPins f;
	ConfigurePortAOutput(f.pia, 0);
	auto *eyes = AddComputerEyes(f.manager);
	auto *generator = AddVideoGenerator(f.manager);
	AT_PORTABLE_TEST_ASSERT(context, eyes && generator && VideoInputBus(eyes));
	VideoInputBus(eyes)->AddChildDevice(generator);
	f.pia.WriteByte(0, 0x20);
	// Stretched vertical serration and horizontal sync reach PA7 independently
	// of the digitized video on PA6.
	f.ToSample(0, 3, 0);
	AT_PORTABLE_TEST_ASSERT(context, !(f.pia.ReadByte(0) & 0x80));
	f.ToSample(0, 3, 900);
	AT_PORTABLE_TEST_ASSERT(context, f.pia.ReadByte(0) & 0x80);
	f.ToSample(0, 20, 0);
	AT_PORTABLE_TEST_ASSERT(context, !(f.pia.ReadByte(0) & 0x80));
	f.ToSample(0, 20, 200);
	AT_PORTABLE_TEST_ASSERT(context, f.pia.ReadByte(0) & 0x80);
	f.ToSample(49);
	AT_PORTABLE_TEST_ASSERT(context, !(f.pia.ReadByte(0) & 0x40));
	f.ToSample(50); // left edge of the generated image is black
	AT_PORTABLE_TEST_ASSERT(context, !(f.pia.ReadByte(0) & 0x40));
	f.ToSample(210); // the middle of the generated image is white
	AT_PORTABLE_TEST_ASSERT(context, f.pia.ReadByte(0) & 0x40);
	f.ToSample(370); // scan window finished
	AT_PORTABLE_TEST_ASSERT(context, !(f.pia.ReadByte(0) & 0x40));
	ATPropertySet settings;
	settings.SetUint32("brightness", 100);
	AT_PORTABLE_TEST_ASSERT(context, eyes->SetSettings(settings));
	f.pia.WriteByte(0, 0);
	f.pia.WriteByte(0, 0x20); // a new scan starts at a nonzero frame
	f.ToSample(425);
	AT_PORTABLE_TEST_ASSERT(context, f.pia.ReadByte(0) & 0x40);
	eyes->ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, !(f.pia.ReadByte(0) & 0x40));
	f.Tick((uint64(55) * 238875 + 7) / 8);
	AT_PORTABLE_TEST_ASSERT(context, f.pia.ReadByte(0) & 0x40);
	return true;
}

bool ATTestAltirraComputerEyesFullMachine6502(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	AT_PORTABLE_TEST_ASSERT(context, machine.BootReady());
	auto& sim = *machine.sim;
	sim.Suspend();
	auto *eyes = AddComputerEyes(*sim.GetDeviceManager());
	auto *generator = AddVideoGenerator(*sim.GetDeviceManager());
	AT_PORTABLE_TEST_ASSERT(context, eyes && generator && VideoInputBus(eyes));
	VideoInputBus(eyes)->AddChildDevice(generator);
	const uint8 code[] {
		0xA9,0,0x8D,2,0xD3,0xA9,0x2F,0x8D,0,0xD3,0xA9,4,0x8D,2,0xD3,
		0xA9,0,0x8D,0,0xD3,0xA9,0x20,0x8D,0,0xD3,
		0xAD,0,0xD3,0x29,0x40,0x8D,0,0x70,0xA9,0xA5,0x8D,1,0x70,0x4C,38,0x20
	};
	for (size_t i = 0; i < sizeof code; ++i)
		sim.DebugGlobalWriteByte(0x2000 + uint32(i), code[i]);
	auto run = [&] {
		sim.DebugGlobalWriteByte(0x7001, 0);
		sim.DebugGlobalWriteByte(0xD40E, 0);
		sim.GetCPU().WarmReset();
		sim.GetCPU().SetS(0xFD); sim.GetCPU().SetP(0x24); sim.GetCPU().SetPC(0x2000);
		sim.Resume();
		for (unsigned i = 0; i < 10 && sim.DebugReadByte(0x7001) != 0xA5; ++i)
			if (!machine.Frames(1)) return false;
		sim.Suspend();
		return sim.DebugReadByte(0x7001) == 0xA5;
	};
	AT_PORTABLE_TEST_ASSERT(context, run() && sim.DebugReadByte(0x7000) == 0);
	VideoInputBus(eyes)->RemoveChildDevice(generator);
	AT_PORTABLE_TEST_ASSERT(context, run() && sim.DebugReadByte(0x7000) == 0x40);
	sim.GetDeviceManager()->RemoveDevice(eyes);
	AT_PORTABLE_TEST_ASSERT(context, run() && sim.DebugReadByte(0x7000) == 0x40);
	return true;
}
