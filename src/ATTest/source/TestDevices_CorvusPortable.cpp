#include <algorithm>
#include <array>
#include <memory>
#include <string>
#include <vector>
#include <at/attest/portabletest.h>
#include <at/atcore/deviceindicators.h>
#include <at/atcore/deviceport.h>
#include <at/atcore/propertyset.h>
#include <at/atdevices/corvus.h>
#include <devicemanager.h>
#include <iderawimage.h>
#include <vd2/system/file.h>
#include "hostdeviceportablefixture.h"
#include "portmanagerportablefixture.h"
#include "simulatorportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefCorvus;

namespace {
using Bytes = std::vector<uint8>;
struct CorvusIndicators final : IATDeviceIndicatorManager {
	void SetStatusFlags(uint32) override {}
	void ResetStatusFlags(uint32, uint32) override {}
	void PulseStatusFlags(uint32) override {}
	void SetStatusCounter(uint32, uint32) override {}
	void SetDiskLEDState(uint32, sint32) override {}
	void SetDiskMotorActivity(uint32, bool) override {}
	void SetDiskErrorState(uint32, bool) override {}
	void SetHActivity(bool) override {}
	void SetIDEActivity(bool write, uint32 lba) override { ideEvents.emplace_back(write, lba); }
	void SetPCLinkActivity(bool) override {}
	void SetFlashWriteActivity() override {}
	void SetCartridgeActivity(sint32, sint32) override {}
	void SetCassetteIndicatorVisible(bool) override {}
	void SetCassettePosition(float, float, bool, bool) override {}
	void SetRecordingPosition() override {}
	void SetRecordingPositionPaused() override {}
	void SetRecordingPosition(float, sint64, bool) override {}
	void SetModemConnection(const char *) override {}
	void SetStatusMessage(const wchar_t *) override {}
	uint32 AllocateErrorSourceId() override { return 1; }
	void ClearErrors(uint32) override {}
	void ReportError(uint32, const wchar_t *) override {}
	std::vector<std::pair<bool, uint32>> ideEvents;
};

struct CorvusDisk {
	CorvusDisk(bool writable, uint32 sectors = 12240) : image(new ATIDERawImage) {
		path = files.File(L"corvus.raw");
		Bytes bytes(static_cast<size_t>(sectors) * 512);
		for (uint32 lba = 0; lba < sectors; ++lba)
			for (uint32 i = 0; i < 512; ++i)
				bytes[static_cast<size_t>(lba) * 512 + i] = uint8(lba * 13 + i * 7 + 0x35);
		{ VDFile file(path.c_str(), nsVDFile::kWrite | nsVDFile::kCreateAlways); file.write(bytes.data(), static_cast<uint32>(bytes.size())); }
		image->Init(path.c_str(), writable, true, 0, 0, 0, 0);
	}
	~CorvusDisk() { image->Shutdown(); }
	std::array<uint8, 512> Read(uint32 lba) {
		std::array<uint8, 512> result {};
		image->ReadSectors(result.data(), lba, 1);
		return result;
	}
	HostDevicePortable::Sandbox files;
	VDStringW path;
	vdrefptr<ATIDERawImage> image;
};

struct CorvusCore {
	CorvusCore(CorvusDisk *disk, CorvusIndicators& indicators) { emulator.Init(&indicators); emulator.SetAttachedDevice(disk ? disk->image.get() : nullptr); emulator.ColdReset(); }
	void Send(const Bytes& data) {
		for (uint8 c : data)
			emulator.SendByte(++tick, c);
	}
	Bytes Receive(uint32 count) {
		Bytes data;
		for (uint32 i = 0; i < count; ++i)
			data.push_back(emulator.ReceiveByte(++tick));
		return data;
	}
	void Command(uint8 command, uint8 drive, uint16 sector = 0) {
		Send({command, drive, uint8(sector), uint8(sector >> 8)});
	}
	ATCorvusEmulator emulator;
	uint64 tick = 1;
};

struct CorvusDeviceFixture {
	CorvusDeviceFixture(bool alt = false, bool clockLow = false) {
		if (clockLow) {
			auto& pia = ports->mPIA;
			pia.WriteByte(2, 4);
			pia.WriteByte(0, 0x7F);
			pia.WriteByte(2, 0);
			pia.WriteByte(0, 0xC0);
			pia.WriteByte(2, 4);
		}
		manager.Init();
		manager.RegisterService<IATDevicePortManager>(&ports->mPorts);
		manager.AddDeviceDefinition(&g_ATDeviceDefCorvus);
		manager.AddInitCallback([this](IATDevice& dev) {
			static_cast<IATDeviceScheduling *>(dev.AsInterface(IATDeviceScheduling::kTypeID))->InitScheduling(&ports->mVideo.mScheduler,nullptr);
			static_cast<IATDeviceIndicators *>(dev.AsInterface(IATDeviceIndicators::kTypeID))->InitIndicators(&indicators);
		});
		ATPropertySet settings;
		settings.SetBool("altports", alt);
		device = manager.AddDevice("corvus", settings);
	}
	void Pulse(uint8 mode, uint8 nibble, bool alt) {
		auto& pia = ports->mPIA;
		const uint8 dataReg = alt ? 0 : 1;
		const uint8 controlReg = alt ? 2 : 3;
		pia.WriteByte(controlReg, 4);
		pia.WriteByte(dataReg, uint8(0x80 | (mode << 4) | (nibble & 15)));
		pia.WriteByte(controlReg, 0);
		pia.WriteByte(dataReg, 0xFF);
		pia.WriteByte(controlReg, 4);
		pia.WriteByte(dataReg, uint8((mode << 4) | (nibble & 15)));
		pia.WriteByte(controlReg, 0);
		pia.WriteByte(dataReg, 0);
		pia.WriteByte(controlReg, 4);
		ports->mVideo.Tick(2);
	}
	void Send(uint8 value, bool alt) {
		Pulse(0, value & 15, alt);
		Pulse(1, value >> 4, alt);
	}
	uint8 Receive(bool alt) {
		Pulse(2, 0, alt);
		const uint8 lo = alt ? (ports->mPIA.ReadByte(0) & 15) : (ports->mPIA.ReadByte(1) & 15);
		Pulse(3, 0, alt);
		const uint8 hi = alt ? (ports->mPIA.ReadByte(0) & 15) : (ports->mPIA.ReadByte(1) & 15);
		return uint8(lo | (hi << 4));
	}
	std::unique_ptr<PortManagerPortableFixture> ports = std::make_unique<PortManagerPortableFixture>();
	CorvusIndicators indicators;
	ATDeviceManager manager;
	IATDevice *device = nullptr;
};
}

bool ATTestAltirraCorvusParametersAndReset(ATPortableTestContext& context) {
	CorvusDisk disk(true);
	CorvusIndicators indicators;
	CorvusCore core(&disk, indicators);
	core.Command(0x10, 1);
	AT_PORTABLE_TEST_ASSERT(context, core.emulator.IsWaitingForReceive());
	auto reply = core.Receive(129);
	AT_PORTABLE_TEST_ASSERT(context, reply[0] == 0 && std::string(reply.begin() + 1, reply.begin() + 33) == "V17.3 CORVUS SYSTEMS 20-NOV-81  ");
	AT_PORTABLE_TEST_ASSERT(context, reply[33] == 1 && reply[34] == 20 && reply[35] == 2 && reply[36] == 0x32 && reply[37] == 0x01);
	AT_PORTABLE_TEST_ASSERT(context, reply[38] == 0x14 && reply[39] == 0x2D && reply[40] == 0 && reply[107] == 0xD0 && reply[108] == 0x2F);
	AT_PORTABLE_TEST_ASSERT(context, !core.emulator.IsWaitingForReceive() && core.emulator.ReceiveByte(++core.tick) == 0xFF);
	core.Command(0x10, 2);
	AT_PORTABLE_TEST_ASSERT(context, core.Receive(1)[0] == 0x87);
	core.Command(0x10, 1);
	core.emulator.ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, !core.emulator.IsWaitingForReceive());
	return true;
}

bool ATTestAltirraCorvusReadWriteSectorAndBounds(ATPortableTestContext& context) {
	CorvusDisk disk(true);
	CorvusIndicators indicators;
	CorvusCore core(&disk, indicators);
	core.Command(0x12, 1, 1);
	auto subSector = core.Receive(129);
	const auto original = disk.Read(80);
	AT_PORTABLE_TEST_ASSERT(context, subSector[0] == 0 && std::equal(subSector.begin() + 1, subSector.end(), original.begin() + 128));
	AT_PORTABLE_TEST_ASSERT(context, !indicators.ideEvents.empty() && !indicators.ideEvents.back().first && indicators.ideEvents.back().second == 80);
	Bytes payload(128);
	for (uint32 i = 0; i < payload.size(); ++i) payload[i] = uint8(0xA1 + i * 3);
	core.Command(0x13, 1, 1);
	core.Send(payload);
	AT_PORTABLE_TEST_ASSERT(context, core.Receive(1)[0] == 0);
	const auto changed = disk.Read(80);
	AT_PORTABLE_TEST_ASSERT(context, std::equal(changed.begin(), changed.begin() + 128, original.begin()) && std::equal(payload.begin(), payload.end(), changed.begin() + 128) && std::equal(changed.begin() + 256, changed.end(), original.begin() + 256));
	AT_PORTABLE_TEST_ASSERT(context, !indicators.ideEvents.empty() && indicators.ideEvents.back().first && indicators.ideEvents.back().second == 80);
	for (uint8 command : {0x02, 0x22}) {
		const auto block = disk.Read(81);
		core.Command(command, 1, 3);
		const auto half = core.Receive(257);
		AT_PORTABLE_TEST_ASSERT(context, half[0] == 0 && std::equal(half.begin() + 1, half.end(), block.begin() + 256));
		AT_PORTABLE_TEST_ASSERT(context, !indicators.ideEvents.back().first && indicators.ideEvents.back().second == 81);
		payload.assign(256, uint8(command ^ 0xA5));
		core.Command(uint8(command + 1), 1, 3);
		core.Send(payload);
		AT_PORTABLE_TEST_ASSERT(context, core.Receive(1)[0] == 0);
		const auto result = disk.Read(81);
		AT_PORTABLE_TEST_ASSERT(context, std::equal(block.begin(), block.begin() + 256, result.begin()) && std::equal(payload.begin(), payload.end(), result.begin() + 256));
	}
	const auto lastOriginal = disk.Read(11619);
	core.Command(0x32, 1, 11539);
	const auto last = core.Receive(513);
	AT_PORTABLE_TEST_ASSERT(context, last[0] == 0 && std::equal(last.begin() + 1, last.end(), lastOriginal.begin()));
	payload.assign(512, 0x96);
	core.Command(0x33, 1, 11539);
	core.Send(payload);
	AT_PORTABLE_TEST_ASSERT(context, core.Receive(1)[0] == 0);
	const auto lastWritten = disk.Read(11619);
	AT_PORTABLE_TEST_ASSERT(context, std::equal(payload.begin(), payload.end(), lastWritten.begin()));
	core.Command(0x12, 1, 46160);
	AT_PORTABLE_TEST_ASSERT(context, core.Receive(1)[0] == 0x8E);
	core.Command(0x02, 1, 23080);
	AT_PORTABLE_TEST_ASSERT(context, core.Receive(1)[0] == 0x8E);
	core.Command(0x32, 1, 11540);
	AT_PORTABLE_TEST_ASSERT(context, core.Receive(1)[0] == 0x8E);
	core.Command(0x12, 0, 0);
	AT_PORTABLE_TEST_ASSERT(context, core.Receive(1)[0] == 0x87);
	return true;
}

bool ATTestAltirraCorvusReadOnlyFailureAndPrepFirmware(ATPortableTestContext& context) {
	CorvusDisk disk(false);
	CorvusIndicators indicators;
	CorvusCore core(&disk, indicators);
	Bytes payload(512, 0x5A);
	core.Command(0x33, 1, 0);
	core.Send(payload);
	AT_PORTABLE_TEST_ASSERT(context, core.Receive(1)[0] == 0x33);
	core.Send(Bytes {0x11});
	Bytes prepData(513, 0);
	prepData[0] = 1;
	core.Send(prepData);
	AT_PORTABLE_TEST_ASSERT(context, core.Receive(1)[0] == 0);
	core.Send(Bytes {0x32, 0x00});
	auto firmware = core.Receive(513);
	AT_PORTABLE_TEST_ASSERT(context, firmware[0] == 0 && firmware[1] == disk.Read(0)[0]);
	core.Send(Bytes {0x32, 0x14});
	AT_PORTABLE_TEST_ASSERT(context, core.Receive(1)[0] == 0x8E);
	core.Send(Bytes {0x00});
	AT_PORTABLE_TEST_ASSERT(context, core.Receive(1)[0] == 0);
	return true;
}

bool ATTestAltirraCorvusActualPIAAndBus(ATPortableTestContext& context) {
	CorvusDisk disk(true);
	CorvusDeviceFixture f;
	auto *parent = static_cast<IATDeviceParent *>(f.device->AsInterface(IATDeviceParent::kTypeID));
	AT_PORTABLE_TEST_ASSERT(context, parent && parent->GetDeviceBus(0) && !parent->GetDeviceBus(1));
	auto *bus = parent->GetDeviceBus(0);
	AT_PORTABLE_TEST_ASSERT(context, std::string(bus->GetBusTag()) == "hdbus" && std::string(bus->GetSupportedType(0)) == "harddisk");
	bus->AddChildDevice(disk.image.get());
	const uint8 getParams[] {0x10, 1};
	for (uint8 c : getParams) f.Send(c, false);
	AT_PORTABLE_TEST_ASSERT(context, f.Receive(false) == 0 && f.Receive(false) == 'V');
	for(unsigned i=0;i<127;++i) f.Receive(false);
	ATPropertySet settings;
	f.device->GetSettings(settings);
	AT_PORTABLE_TEST_ASSERT(context, !settings.GetBool("altports"));
	settings.SetBool("altports", true);
	AT_PORTABLE_TEST_ASSERT(context, f.device->SetSettings(settings));
	ATPropertySet changed;
	f.device->GetSettings(changed);
	AT_PORTABLE_TEST_ASSERT(context, changed.GetBool("altports"));
	for (uint8 c : getParams) f.Send(c, true);
	AT_PORTABLE_TEST_ASSERT(context, f.Receive(true) == 0 && f.Receive(true) == 'V');
	bus->RemoveChildDevice(disk.image.get());
	AT_PORTABLE_TEST_ASSERT(context, !disk.image->GetParent());
	return true;
}

bool ATTestAltirraCorvusNoMediaAndCommandTimeout(ATPortableTestContext& context) {
	CorvusIndicators indicators;
	CorvusCore core(nullptr, indicators);
	core.Send({0x10, 1});
	AT_PORTABLE_TEST_ASSERT(context, core.Receive(1)[0] == 0x87);
	core.Send({0xFF});
	AT_PORTABLE_TEST_ASSERT(context, core.Receive(1)[0] == 0x8F);
	CorvusDisk disk(true);
	core.emulator.SetAttachedDevice(disk.image.get());
	core.Send({0x12, 1});
	AT_PORTABLE_TEST_ASSERT(context, !core.emulator.IsWaitingForReceive());
	core.tick += 7000001;
	core.Send({0x10, 1});
	const auto reply = core.Receive(129);
	AT_PORTABLE_TEST_ASSERT(context, reply[0] == 0 && reply[1] == 'V' && reply[107] == 0xD0 && reply[108] == 0x2F);
	AT_PORTABLE_TEST_ASSERT(context, indicators.ideEvents.empty());
	return true;
}

bool ATTestAltirraCorvusPrepFirmwareWriteAndVerify(ATPortableTestContext& context) {
	CorvusDisk disk(true);
	const auto before = disk.Read(38), after = disk.Read(40);
	CorvusIndicators indicators;
	CorvusCore core(&disk, indicators);
	core.Send({0x11, 1});
	core.Send(Bytes(512, 0));
	AT_PORTABLE_TEST_ASSERT(context, core.Receive(1)[0] == 0);
	Bytes data(512);
	for (size_t i = 0; i < data.size(); ++i)
		data[i] = uint8(i * 19 + 0x63);
	// Head 1, sector 19 is the final firmware sector (physical LBA 39).
	core.Send({0x33, 0x33});
	core.Send(data);
	AT_PORTABLE_TEST_ASSERT(context, core.Receive(1)[0] == 0);
	const auto written = disk.Read(39);
	AT_PORTABLE_TEST_ASSERT(context, std::equal(data.begin(), data.end(), written.begin()) && disk.Read(38) == before && disk.Read(40) == after);
	core.Send({0x32, 0x33});
	const auto reply = core.Receive(513);
	AT_PORTABLE_TEST_ASSERT(context, reply[0] == 0 && std::equal(data.begin(), data.end(), reply.begin() + 1));
	core.Send({0x07});
	AT_PORTABLE_TEST_ASSERT(context, (core.Receive(2) == Bytes {0, 0}));
	core.Send({0});
	AT_PORTABLE_TEST_ASSERT(context, core.Receive(1)[0] == 0);
	core.Send({0x10, 1});
	AT_PORTABLE_TEST_ASSERT(context, core.Receive(129)[1] == 'V');
	return true;
}

bool ATTestAltirraCorvusAltPortInitialClock(ATPortableTestContext& context) {
	for (bool altInitially : {false, true}) {
		CorvusDeviceFixture f(altInitially, true);
		if (!altInitially) {
			ATPropertySet settings;
			settings.SetBool("altports", true);
			AT_PORTABLE_TEST_ASSERT(context, f.device->SetSettings(settings));
		}
		// Only bit 6 changes. A clock that was already low must not execute a
		// status command and pull the low input bits down during init/rebind.
		f.ports->mPIA.WriteByte(0, 0x3F);
		AT_PORTABLE_TEST_ASSERT(context, (f.ports->mPIA.ReadByte(0) & 3) == 3);
		f.manager.RemoveDevice(f.device);
		AT_PORTABLE_TEST_ASSERT(context, (f.ports->mPIA.ReadByte(0) & 15) == 15);
	}
	return true;
}

bool ATTestAltirraCorvusFullMachinePIA(ATPortableTestContext& context) {
	CorvusDisk disk(false);
	auto machine = std::make_unique<ATSimulatorTest::Machine>();
	AT_PORTABLE_TEST_ASSERT(context, machine->BootReady());
	auto& sim = *machine->sim;
	sim.Suspend();
	ATPropertySet settings;
	settings.SetBool("altports", true);
	auto *device = sim.GetDeviceManager()->AddDevice(&g_ATDeviceDefCorvus, settings);
	auto *parent = static_cast<IATDeviceParent *>(device->AsInterface(IATDeviceParent::kTypeID));
	AT_PORTABLE_TEST_ASSERT(context, parent && parent->GetDeviceBus(0));
	parent->GetDeviceBus(0)->AddChildDevice(disk.image.get());
	// The guest drives PORTA nibble/clock lines and switches the real PIA's
	// DDR between sending and receiving. PORTB remains available to the XL MMU.
	const uint8 pulse[] {
		0x85,0xD0, 0xA9,4,0x8D,2,0xD3, 0xA5,0xD0,0x09,0x80,0x8D,0,0xD3,
		0xA9,0,0x8D,2,0xD3, 0xA9,0xFF,0x8D,0,0xD3,
		0xA9,4,0x8D,2,0xD3, 0xA5,0xD0,0x8D,0,0xD3,
		0xA9,0,0x8D,2,0xD3,0x8D,0,0xD3, 0xA9,4,0x8D,2,0xD3,0x60
	};
	Bytes code;
	auto pulseCall = [&](uint8 value) { code.insert(code.end(), {0xA9,value,0x20,0,0x30}); };
	for (uint8 value : {0x00,0x11,0x01,0x10})
		pulseCall(value); // Command $10 (parameters), drive 1.
	code.insert(code.end(), {0xA2,0});
	const size_t loop = code.size();
	pulseCall(0x20);
	code.insert(code.end(), {0xAD,0,0xD3,0x29,15,0x85,0xD1});
	pulseCall(0x30);
	code.insert(code.end(), {0xAD,0,0xD3,0x29,15,0x0A,0x0A,0x0A,0x0A,0x05,0xD1,0x9D,0,0x40,0xE8,0xE0,129});
	const auto branchOffset = int(loop) - int(code.size() + 2);
	AT_PORTABLE_TEST_ASSERT(context, branchOffset >= -128);
	code.insert(code.end(), {0xD0,uint8(branchOffset),0xA9,0xA5,0x8D,0,0x70});
	const uint16 stop = uint16(0x2000 + code.size());
	code.insert(code.end(), {0x4C,uint8(stop),uint8(stop >> 8)});
	for (size_t i = 0; i < code.size(); ++i)
		sim.DebugGlobalWriteByte(0x2000 + uint32(i), code[i]);
	for (size_t i = 0; i < sizeof pulse; ++i)
		sim.DebugGlobalWriteByte(0x3000 + uint32(i), pulse[i]);
	sim.DebugGlobalWriteByte(0x7000, 0);
	sim.DebugGlobalWriteByte(0xD40E, 0);
	sim.GetCPU().WarmReset();
	sim.GetCPU().SetS(0xFD);
	sim.GetCPU().SetP(0x24);
	sim.GetCPU().SetPC(0x2000);
	sim.Resume();
	for (unsigned i = 0; i < 30 && sim.DebugReadByte(0x7000) != 0xA5; ++i)
		AT_PORTABLE_TEST_ASSERT(context, machine->Frames(1));
	sim.Suspend();
	AT_PORTABLE_TEST_ASSERT(context, sim.DebugReadByte(0x7000) == 0xA5 && sim.DebugReadByte(0x4000) == 0);
	const std::string version = "V17.3 CORVUS SYSTEMS 20-NOV-81  ";
	for (size_t i = 0; i < version.size(); ++i)
		AT_PORTABLE_TEST_ASSERT(context, sim.DebugReadByte(0x4001 + uint32(i)) == uint8(version[i]));
	AT_PORTABLE_TEST_ASSERT(context, sim.DebugReadByte(0x406B) == 0xD0 && sim.DebugReadByte(0x406C) == 0x2F);
	return true;
}
