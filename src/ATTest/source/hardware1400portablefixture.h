// Complete 1400XL V:/T: board on the production memory bus, PBI and serial modem.
#ifndef f_ATTEST_HARDWARE1400PORTABLEFIXTURE_H
#define f_ATTEST_HARDWARE1400PORTABLEFIXTURE_H
#include <thread>
#include <1400xl.h>
#include <firmwaremanager.h>
#include <pbi.h>
#include "mmuportablefixture.h"
#include "devicemanagerportablefixture.h"
#include "hostdeviceportablefixture.h"
#include "modemportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDef1400XL;
namespace Hardware1400Portable {
using Bytes = std::vector<uint8>;
struct Scheduling final : IATDeviceSchedulingService {
	Scheduling(ATScheduler& machine, ATScheduler& slow) : fast(machine), slowClock(slow) {}
	ATScheduler *GetMachineScheduler() const override { return &fast; }
	ATScheduler *GetSlowScheduler() const override { return &slowClock; }
	ATScheduler& fast;
	ATScheduler& slowClock;
};
struct IRQ final : ATIRQController {
	bool Asserted() const { return mActiveIRQs != 0; }
};
struct Machine {
	explicit Machine(bool withFirmware = true, uint8 preselect = 0, const ATPropertySet& settings = {})
		: core(std::make_unique<MMUPortableFixture>()), samples(core->mScheduler), audio(samples),
		  scheduling(core->mScheduler, slow), rom(4096) {
		slow.SetRate(VDFraction(17897725, 1140));
		dispatcher.SetWakeCallback([this] { wake.signal(); });
		for (unsigned i = 0; i < rom.size(); ++i) rom[i] = uint8(0x37 + i * 13 + (i >> 8) * 19);
		rom[3] = 0x80; rom[11] = 0x91;
		if (withFirmware) {
			files.Write(L"1400XL.ROM", rom);
			ATFirmwareInfo info {}; info.mPath = files.File(L"1400XL.ROM");
			info.mName = L"Portable 1400XL test ROM"; info.mType = kATFirmwareType_1400XLHandler;
			firmware.AddFirmware(info); firmware.SetDefaultFirmware(info.mType, ATGetFirmwareIdFromPath(info.mPath.c_str()));
		}
		irq.Init(&core->mCPU); pbi.Init(&core->mMemory, &irq); pbi.Select(preselect);
		manager.Init(); manager.RegisterService<IATDeviceSchedulingService>(&scheduling);
		manager.RegisterService<IATDevicePBIManager>(&pbi); manager.RegisterService<IATAudioMixer>(&audio);
		manager.RegisterService<IATDeviceIndicatorManager>(&indicators); manager.RegisterService<IATAsyncDispatcher>(&dispatcher);
		manager.AddInitCallback([this](IATDevice& d) {
			static_cast<IATDeviceMemMap *>(d.AsInterface(IATDeviceMemMap::kTypeID))->InitMemMap(&core->mMemory);
			static_cast<IATDeviceFirmware *>(d.AsInterface(IATDeviceFirmware::kTypeID))->InitFirmware(&firmware);
		});
		device = static_cast<AT1400XLDevice *>(manager.AddDevice(&g_ATDeviceDef1400XL, settings));
	}
	~Machine() { Stop(); pbi.Shutdown(); }
	void Stop() { if (!stopped) { manager.RemoveAllDevices(true); stopped = true; dispatcher.RunCallbacks(); } }
	uint8 Read(uint16 address) { return core->mMemory.ReadByte(address); }
	uint8 Debug(uint16 address) { return core->mMemory.DebugReadByte(address); }
	void Write(uint16 address, uint8 value) { core->mMemory.WriteByte(address, value); }
	void Select(uint8 value = 0x80) { Write(0xD1FF, value); }
	uint8 Status() { return Debug(0xD1FF) & 0x82; }
	void Strobe(uint8 phoneme, bool interrupt = true) { Write(0xD100, uint8(phoneme | (interrupt ? 0x80 : 0))); Write(0xD104, 0); }
	bool Reload() { files.Write(L"1400XL.ROM", rom); return device->ReloadFirmware(); }
	void Advance(uint32 ticks) {
		auto& fast = core->mScheduler;
		while (ticks) {
			const uint32 step = std::min({ticks, uint32(114 - phase), fast.GetTicksToNextEvent()});
			if (!step) std::abort();
			ATSCHEDULER_ADVANCE_N(&fast, step); fast.UpdateTick64();
			phase += step; ticks -= step;
			if (phase == 114) { phase = 0; ATSCHEDULER_ADVANCE(&slow); slow.UpdateTick64(); }
			dispatcher.RunCallbacks();
		}
	}
	template<class Predicate> bool Wait(Predicate predicate, uint32 timeout = 3000, uint32 quantum = 114000, uint32 waitMs = 1) {
		const uint32 deadline = VDGetCurrentTick() + timeout;
		for (;;) {
			dispatcher.RunCallbacks();
			if (predicate()) return true;
			if ((sint32)(deadline - VDGetCurrentTick()) <= 0) return false;
			Advance(quantum);
			if (waitMs) wake.tryWait(waitMs); else std::this_thread::yield();
		}
	}
	void Serial(uint8 command = 9, uint8 control = 0x16) { Select(2); Write(0xD10F, control); Write(0xD10E, command); }
	std::vector<float> AudioFrame(uint32 count = 512) {
		const uint64 start = core->mScheduler.GetTick64(); Advance(count * 28);
		std::vector<float> output(count); std::array<float, kATAudioMixCount> levels; levels.fill(1);
		ATSyncAudioMixInfo info {}; info.mStartTime = start; info.mNumCycles = count * 28; info.mCount = count;
		info.mMixingRate = ModemSoundPortable::Mixer::kRate; info.mpLeft = output.data(); info.mpMixLevels = levels.data();
		samples.player.WriteAudio(info); return output;
	}
	DeviceManagerPortable::Registry registry;
	HostDevicePortable::Sandbox files;
	ATFirmwareManager firmware;
	std::unique_ptr<MMUPortableFixture> core;
	ATScheduler slow;
	ModemSoundPortable::Mixer samples;
	ModemPortable::AudioHost audio;
	ModemPortable::Indicators indicators;
	VDSignal wake;
	ATAsyncDispatcher dispatcher;
	Scheduling scheduling;
	IRQ irq;
	ATPBIManager pbi;
	ATDeviceManager manager;
	vdrefptr<AT1400XLDevice> device;
	Bytes rom;
	unsigned phase = 0;
	bool stopped = false;
};
// SC-01 datasheet durations, converted independently to NTSC machine cycles.
inline uint32 PhonemeCycles(unsigned phoneme) {
	static constexpr unsigned milliseconds[64] = {
		59,71,121,47,47,71,103,90,71,55,80,121,103,70,71,71,
		71,121,71,146,121,146,103,185,103,80,47,71,71,103,55,90,
		185,65,80,47,250,103,185,185,185,103,71,90,185,80,185,103,
		90,71,103,185,80,121,59,90,80,71,146,185,121,250,185,47
	};
	return uint32((uint64(milliseconds[phoneme]) * 7159090 + 2000) / 4000);
}
}
#endif
