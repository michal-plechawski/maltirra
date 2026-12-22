// Production serial modem, real clocks/dispatcher and real audio sample player.
#ifndef f_ATTEST_MODEMPORTABLEFIXTURE_H
#define f_ATTEST_MODEMPORTABLEFIXTURE_H
#include <algorithm>
#include <cstdio>
#include <string>
#include <thread>
#include <utility>
#include <vector>
#include <vd2/system/time.h>
#include <at/atcore/asyncdispatcherimpl.h>
#include <at/atcore/consoleoutput.h>
#include <at/atcore/deviceindicators.h>
#include <at/atcore/propertyset.h>
#include <modem.h>
#include "modemsoundportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefModem;

namespace ModemPortable {

struct Indicators final : IATDeviceIndicatorManager {
	void SetStatusFlags(uint32) override { std::abort(); }
	void ResetStatusFlags(uint32, uint32) override { std::abort(); }
	void PulseStatusFlags(uint32) override { std::abort(); }
	void SetStatusCounter(uint32, uint32) override { std::abort(); }
	void SetDiskLEDState(uint32, sint32) override { std::abort(); }
	void SetDiskMotorActivity(uint32, bool) override { std::abort(); }
	void SetDiskErrorState(uint32, bool) override { std::abort(); }
	void SetHActivity(bool) override { std::abort(); }
	void SetIDEActivity(bool, uint32) override { std::abort(); }
	void SetPCLinkActivity(bool) override { std::abort(); }
	void SetFlashWriteActivity() override { std::abort(); }
	void SetCartridgeActivity(sint32, sint32) override { std::abort(); }
	void SetCassetteIndicatorVisible(bool) override { std::abort(); }
	void SetCassettePosition(float, float, bool, bool) override { std::abort(); }
	void SetRecordingPosition() override { std::abort(); }
	void SetRecordingPositionPaused() override { std::abort(); }
	void SetRecordingPosition(float, sint64, bool) override { std::abort(); }
	void SetModemConnection(const char *text) override {
		value = text ? text : ""; cleared = !text; ++updates;
		wrongThread |= std::this_thread::get_id() != owner;
	}
	void SetStatusMessage(const wchar_t *) override { std::abort(); }
	uint32 AllocateErrorSourceId() override { std::abort(); }
	void ClearErrors(uint32) override { std::abort(); }
	void ReportError(uint32, const wchar_t *) override { std::abort(); }
	std::string value;
	unsigned updates = 0;
	bool cleared = false, wrongThread = false;
	const std::thread::id owner = std::this_thread::get_id();
};

struct AudioHost final : IATAudioMixer {
	explicit AudioHost(ModemSoundPortable::Mixer& output) : actual(output) {}
	void AddSyncAudioSource(IATSyncAudioSource *) override { std::abort(); }
	void RemoveSyncAudioSource(IATSyncAudioSource *) override { std::abort(); }
	void AddAsyncAudioSource(IATAudioAsyncSource&) override { std::abort(); }
	void RemoveAsyncAudioSource(IATAudioAsyncSource&) override { std::abort(); }
	IATSyncAudioSamplePlayer& GetSamplePlayer() override { return actual.GetSamplePlayer(); }
	IATSyncAudioSamplePlayer& GetEdgeSamplePlayer() override { std::abort(); }
	IATSyncAudioSamplePlayer& GetAsyncSamplePlayer() override { std::abort(); }
	IATSyncAudioEdgePlayer& GetEdgePlayer() override { std::abort(); }
	void AddInternalAudioTap(IATInternalAudioTap *p) override {
		if (tap) std::abort();
		tap = p; ++adds;
	}
	void RemoveInternalAudioTap(IATInternalAudioTap *p) override {
		if (tap != p) std::abort();
		tap = nullptr; ++removes;
	}
	void BlockInternalAudio() override { ++blocks; }
	void UnblockInternalAudio() override { if (!blocks) std::abort(); --blocks; }
	ModemSoundPortable::Mixer& actual;
	IATInternalAudioTap *tap = nullptr;
	unsigned adds = 0, removes = 0, blocks = 0;
};

struct Console final : ATConsoleOutput {
	void WriteLine(const char *line) override { text += line; text += '\n'; }
	std::string text;
};

struct Machine {
	static constexpr uint32 kCommandDelay = 223722;
	explicit Machine(ATRS232DeviceMode mode = kATRS232DeviceMode_850, bool start = true) : samples(fast), audio(samples) {
		slow.SetRate(VDFraction(17897725, 1140));
		dispatcher.SetWakeCallback([this] { wake.signal(); });
		config.mDeviceMode = mode; config.mbTelnetEmulation = false;
		config.mbListenForIPv6 = false; config.mNetworkMode = ATModemNetworkMode::None;
		modem = new ATModemEmulator;
		modem->SetConfig(config);
		if (start) Start();
	}
	~Machine() { Stop(); }
	void Start() {
		modem->Init(&fast, &slow, &indicators, &audio, &dispatcher);
		modem->ColdReset();
		modem->SetOnReadReady([this] { ++ready; wrongThread |= std::this_thread::get_id() != owner; });
		modem->SetOnStatusChange([this](const auto& state) { statuses.push_back(state); wrongThread |= std::this_thread::get_id() != owner; });
	}
	void Stop() { if (modem) modem->Shutdown(); dispatcher.RunCallbacks(); }
	void Advance(uint32 ticks) {
		while (ticks) {
			const uint32 step = std::min({ticks, uint32(114 - phase), fast.GetTicksToNextEvent()});
			if (!step) std::abort();
			ATSCHEDULER_ADVANCE_N(&fast, step);
			fast.UpdateTick64();
			phase += step; ticks -= step;
			if (phase == 114) {
				phase = 0; ATSCHEDULER_ADVANCE(&slow); slow.UpdateTick64();
			}
			dispatcher.RunCallbacks();
		}
	}
	void Write(const std::string& bytes, uint32 baud = 9600) {
		for (const unsigned char byte : bytes) {
			modem->Write(baud, byte);
			Advance((uint32)(17897725ULL / baud)); // Ten serial bits per character.
		}
	}
	std::string Drain(std::vector<uint32> *rates = nullptr) {
		std::string output; uint8 byte; uint32 baud;
		while (modem->Read(baud, byte)) {
			if (output.size() == 32768) std::abort();
			output += char(byte);
			if (rates) rates->push_back(baud);
		}
		return output;
	}
	std::string Command(const std::string& body, uint32 baud = 9600, char terminator = '\r') {
		Write("AT" + body + terminator, baud); Advance(kCommandDelay); return Drain();
	}
	bool NoEcho() { return Command("E0") == "ATE0\r\r\nOK\r\n"; }
	std::vector<float> AudioFrame(uint32 count = 512) {
		const uint64 start = fast.GetTick64();
		Advance(count * 28);
		std::vector<float> output(count);
		std::array<float, kATAudioMixCount> levels; levels.fill(1);
		ATSyncAudioMixInfo info {};
		info.mStartTime = start; info.mNumCycles = count * 28; info.mCount = count;
		info.mMixingRate = ModemSoundPortable::Mixer::kRate;
		info.mpLeft = output.data(); info.mpMixLevels = levels.data();
		samples.player.WriteAudio(info);
		return output;
	}
	template<class Predicate> bool Wait(Predicate predicate, uint32 timeout = 3000) {
		const uint32 deadline = VDGetCurrentTick() + timeout;
		for (;;) {
			dispatcher.RunCallbacks();
			if (predicate()) return true;
			if ((sint32)(deadline - VDGetCurrentTick()) <= 0) return false;
			Advance(114000);
			wake.tryWait(1);
		}
	}
	ATScheduler fast, slow;
	ModemSoundPortable::Mixer samples;
	AudioHost audio;
	Indicators indicators;
	VDSignal wake;
	ATAsyncDispatcher dispatcher;
	ATRS232Config config;
	std::vector<ATDeviceSerialStatus> statuses;
	unsigned ready = 0, phase = 0;
	bool wrongThread = false;
	const std::thread::id owner = std::this_thread::get_id();
	vdrefptr<ATModemEmulator> modem;
};

inline std::string QueryResult(unsigned value) {
	char number[8]; snprintf(number, sizeof number, "%03u", value);
	return std::string("\r\n") + number + "\r\n\r\nOK\r\n";
}
}
#endif
