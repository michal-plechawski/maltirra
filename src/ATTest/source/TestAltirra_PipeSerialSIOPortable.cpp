// PipeSerial to R-Verter integration through the emulated raw SIO signal path.
#include <atomic>
#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

#include <at/atcore/asyncdispatcherimpl.h>
#include <at/atcore/deviceimpl.h>
#include <at/atcore/deviceparent.h>
#include <at/atcore/deviceserial.h>
#include <at/atcore/devicesio.h>
#include <at/atcore/propertyset.h>
#include <at/atcore/scheduler.h>
#include <at/attest/portabletest.h>
#include <vd2/system/time.h>
#include <devicemanager.h>
#include <pipeserial.h>
#include <rverter.h>
#include "pipeserialportablepeer.h"

extern const ATDeviceDefinition g_ATDeviceDefPipeSerial;

namespace {
class SchedulingService final : public IATDeviceSchedulingService {
public:
	explicit SchedulingService(ATScheduler& scheduler) : mScheduler(scheduler) {}
	ATScheduler *GetMachineScheduler() const override { return &mScheduler; }
	ATScheduler *GetSlowScheduler() const override { return &mScheduler; }
	ATScheduler& mScheduler;
};

class SIOManager final : public IATDeviceSIOManager {
public:
	vdrefptr<IATDeviceSIOInterface> AddDevice(IATDeviceSIO *) override { return nullptr; }
	sint32 GetHighSpeedIndex() const override { return -1; }
	uint32 GetCyclesPerBitRecv() const override { return 0; }
	uint32 GetRecvResetCounter() const override { return 0; }
	uint32 GetCyclesPerBitSend() const override { return 0; }
	uint32 GetCyclesPerBitBiClock() const override { return 0; }
	void AddRawDevice(IATDeviceRawSIO *dev) override { mpRawDevice = dev; }
	void RemoveRawDevice(IATDeviceRawSIO *dev) override { if (mpRawDevice == dev) mpRawDevice = nullptr; }
	void SendRawByte(uint8 byte, uint32 cyclesPerBit, bool, bool, bool) override {
		mBytes.emplace_back(cyclesPerBit, byte);
	}
	void SetRawInput(bool) override {}
	bool IsSIOCommandAsserted() const override { return false; }
	bool IsSIOMotorAsserted() const override { return false; }
	bool IsSIOReadyAsserted() const override { return true; }
	bool IsSIOForceBreakAsserted() const override { return false; }
	void SetSIOInterrupt(IATDeviceRawSIO *, bool) override {}
	void SetSIOProceed(IATDeviceRawSIO *, bool) override {}
	void SetBiClockNotifyEnabled(IATDeviceRawSIO *, bool) override {}
	void SetExternalClock(IATDeviceRawSIO *, uint32, uint32) override {}

	IATDeviceRawSIO *mpRawDevice = nullptr;
	std::vector<std::pair<uint32, uint8>> mBytes;
};

struct Fixture {
	Fixture()
		: scheduling(scheduler)
	{
		scheduler.SetRate(VDFraction(1790000, 1));
		dispatcher.SetWakeCallback([this] { wake.signal(); });
		manager.Init();
		manager.RegisterService<IATAsyncDispatcher>(&dispatcher);
		manager.RegisterService<IATDeviceSchedulingService>(&scheduling);

		ATPropertySet settings;
		rverter = manager.AddDevice(&g_ATDeviceDefRVerter, settings);
		if (rverter) {
			parent = static_cast<IATDeviceParent *>(rverter->AsInterface(IATDeviceParent::kTypeID));
			rawSIO = static_cast<IATDeviceRawSIO *>(rverter->AsInterface(IATDeviceRawSIO::kTypeID));
			static_cast<IATDeviceSIO *>(rverter->AsInterface(IATDeviceSIO::kTypeID))->InitSIO(&sioManager);
		}

		pipeName.sprintf(L"ATTestRVerterPipe_%u_%llu_%u", unsigned(VDGetCurrentProcessId()),
			static_cast<unsigned long long>(VDGetCurrentTick64()), ++sSequence);
		settings.SetString("pipe_name", pipeName.c_str());
		settings.SetUint32("baud_rate", 9600);
		if (parent)
			serialDevice = manager.AddDevice(&g_ATDeviceDefPipeSerial, settings, true);
		if (serialDevice && parent->GetDeviceBus(0))
			parent->GetDeviceBus(0)->AddChildDevice(serialDevice);
		serial = serialDevice ? static_cast<IATDeviceSerial *>(serialDevice->AsInterface(IATDeviceSerial::kTypeID)) : nullptr;
	}

	~Fixture() {
		manager.RemoveAllDevices(true);
		serial = nullptr;
		serialDevice = nullptr;
		rverter = nullptr;
		dispatcher.RunCallbacks();
	}

	void RunNextEvent() {
		scheduler.mNextEventCounter += scheduler.GetTicksToNextEvent();
		scheduler.ProcessNextEvent();
	}

	VDSignal wake;
	ATAsyncDispatcher dispatcher;
	ATScheduler scheduler;
	SchedulingService scheduling;
	SIOManager sioManager;
	ATDeviceManager manager;
	vdrefptr<IATDevice> rverter;
	vdrefptr<IATDevice> serialDevice;
	IATDeviceParent *parent = nullptr;
	IATDeviceRawSIO *rawSIO = nullptr;
	IATDeviceSerial *serial = nullptr;
	VDStringW pipeName;
	static std::atomic<uint32> sSequence;
};

std::atomic<uint32> Fixture::sSequence { 0 };

template<class Predicate>
bool WaitFor(Fixture& fixture, Predicate&& predicate, uint32 timeoutMs = 3000) {
	const uint32 deadline = VDGetCurrentTick() + timeoutMs;
	for(;;) {
		fixture.dispatcher.RunCallbacks();
		if (predicate())
			return true;
		const uint32 now = VDGetCurrentTick();
		if ((sint32)(deadline - now) <= 0)
			return false;
		fixture.wake.tryWait(std::min<uint32>(deadline - now, 10));
	}
}

bool WaitForSIOByte(Fixture& fixture, size_t count) {
	const uint32 deadline = VDGetCurrentTick() + 3000;
	while (fixture.sioManager.mBytes.size() < count) {
		fixture.dispatcher.RunCallbacks();
		if (fixture.scheduler.GetTicksToNextEvent() <= 1)
			fixture.RunNextEvent();
		if (fixture.sioManager.mBytes.size() >= count)
			return true;
		const uint32 now = VDGetCurrentTick();
		if ((sint32)(deadline - now) <= 0)
			return false;
		fixture.wake.tryWait(1);
	}
	return true;
}
}

bool ATTestAltirraPipeSerialRVerterSIOBridge(ATPortableTestContext& context) {
	Fixture fixture;
	AT_PORTABLE_TEST_ASSERT(context, fixture.parent && fixture.rawSIO && fixture.serial);
	AT_PORTABLE_TEST_ASSERT(context, fixture.parent->GetDeviceBus(0) && fixture.serialDevice->GetParent() == fixture.parent);
	AT_PORTABLE_TEST_ASSERT(context, fixture.sioManager.mpRawDevice == fixture.rawSIO);

	PipeSerialPortable::Peer peer;
	AT_PORTABLE_TEST_ASSERT(context, peer.Connect(fixture.pipeName.c_str()));
	AT_PORTABLE_TEST_ASSERT(context, WaitFor(fixture, [&] {
		VDStringW error;
		return !fixture.serialDevice->GetErrorStatus(0, error);
	}));

	// Consume R-Verter's initial empty poll so PipeSerial arms its read-ready callback.
	fixture.RunNextEvent();
	fixture.rawSIO->OnMotorStateChanged(true);
	const uint8 hostByte = 0xA6;
	AT_PORTABLE_TEST_ASSERT(context, peer.Send(&hostByte, 1));
	AT_PORTABLE_TEST_ASSERT(context, WaitForSIOByte(fixture, 1));
	AT_PORTABLE_TEST_ASSERT(context, fixture.sioManager.mBytes[0] == std::make_pair(uint32(186), hostByte));

	// Exercise the reverse direction through R-Verter's raw SIO receive callback.
	const uint8 sioByte = 0x5C;
	fixture.rawSIO->OnReceiveByte(sioByte, false, 186);
	uint8 peerByte = 0;
	AT_PORTABLE_TEST_ASSERT(context, peer.Receive(&peerByte, 1));
	AT_PORTABLE_TEST_ASSERT(context, peerByte == sioByte);

	fixture.rawSIO->OnMotorStateChanged(false);
	return true;
}
