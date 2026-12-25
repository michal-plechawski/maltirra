// Altirra audio presentation, shared by the Windows and native macOS views.
// Derived from uirender.cpp, Copyright (C) 2008-2011 Avery Lee. GPL v2 or later.
#ifndef f_AT_UIAUDIO_H
#define f_AT_UIAUDIO_H

#include <array>
#include <vector>
#include <vd2/system/VDString.h>
#include <at/ataudio/pokey.h>

class ATAudioMonitor;
class ATSlightSIDEmulator;
struct ATUIAudioStatus;

VDStringW ATUIFormatAudioStatusLine(unsigned line, const ATUIAudioStatus& status);

struct ATUIAudioPoint { float x, y; };
struct ATUIPokeyChannelView {
	uint32 divisor = 0;
	double frequency = 0;
	uint8 volume = 0;
	bool enabled = false, highPass = false, linked = false;
	VDStringW frequencyText, clock, mode;
	std::vector<float> waveform;
};
struct ATUIPokeyView {
	bool attached = false;
	std::array<ATUIPokeyChannelView, 4> channels;
};
// All returned strings/samples are owned by the snapshot. No borrowed log data
// survives capture; drawing a snapshot never updates or consumes a monitor.
ATUIPokeyView ATUIBuildPokeyView(const ATPokeyRegisterState& registers,
	uint8 channelMask, double cyclesPerSecond, const ATPokeyAudioLog *log = nullptr);
ATUIPokeyView ATUICapturePokeyView(ATAudioMonitor *monitor, double cyclesPerSecond);
std::vector<ATUIAudioPoint> ATUIPokeyWaveformPoints(const ATUIPokeyChannelView& channel,
	int x, int y, int width, int height);

struct ATUISIDChannelView {
	uint16 frequencyRegister = 0;
	float frequency = 0, envelope = 0, sustain = 0;
	bool enabled = false;
	wchar_t envelopeStage = L' ';
	VDStringW frequencyText, modes, duty, note, rawFrequency, adsr;
};
struct ATUISIDView {
	bool attached = false;
	std::array<ATUISIDChannelView, 3> channels;
	VDStringW filter;
};
ATUISIDView ATUIBuildSIDView(const uint8 (&registers)[32], const uint8 (&envelopes)[3], const int (&modes)[3]);
ATUISIDView ATUICaptureSIDView(const ATSlightSIDEmulator *sid);

class ATUIAudioScopeModel {
public:
	ATUIAudioScopeModel() = default;
	~ATUIAudioScopeModel();
	ATUIAudioScopeModel(const ATUIAudioScopeModel&) = delete;
	ATUIAudioScopeModel& operator=(const ATUIAudioScopeModel&) = delete;

	// Monitors must outlive attachment. Bind their real publication callback to
	// this method so Shutdown() detaches them before their storage is destroyed.
	void SetAudioMonitor(bool secondary, ATAudioMonitor *monitor);
	void Stop();
	void SetWidth(int width) { mWidth = width; }
	void AdjustRate(int delta);
	// Capture only at machine-frame updates, not from drawing/timers. A stereo
	// capture consumes neither source until both complete buffers are available.
	bool Update();

	uint32 GetRateIndex() const { return mRateIndex; }
	uint32 GetSamplesRequested() const;
	float GetSamplesPerView() const;
	uint32 GetSampleScale() const { return mSampleScale; }
	VDStringW GetRateLabel() const;
	const std::array<std::vector<float>, 2>& GetWaveforms() const { return mWaveforms; }

private:
	std::array<ATAudioMonitor *, 2> mpMonitors {};
	std::array<std::vector<float>, 2> mWaveforms;
	uint32 mRateIndex = 3, mSampleScale = 1;
	int mWidth = 512;
};

std::vector<ATUIAudioPoint> ATUIAudioScopePoints(const std::vector<float>& waveform,
	int width, int height, float samplesPerView, uint32 sampleScale);
#endif
