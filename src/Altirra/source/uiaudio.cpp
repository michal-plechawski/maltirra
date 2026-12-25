// Derived from uirender.cpp, Copyright (C) 2008-2011 Avery Lee. GPL v2 or later.
#include <uiaudio.h>
#include <audiomonitor.h>
#include <slightsid.h>
#include <at/ataudio/audiooutput.h>
#include <algorithm>
#include <cmath>
#include <iterator>

VDStringW ATUIFormatAudioStatusLine(unsigned line, const ATUIAudioStatus& status) {
	VDStringW text;
	switch(line) {
	case 0: text.sprintf(L"Underflow count: %d", status.mUnderflowCount); break;
	case 1: text.sprintf(L"Overflow count: %d", status.mOverflowCount); break;
	case 2: text.sprintf(L"Drop count: %d", status.mDropCount); break;
	case 3:
		if (status.mSamplingRate > 0 && std::isfinite(status.mSamplingRate))
			text.sprintf(L"Measured range: %5d-%5d (%.1f ms)", status.mMeasuredMin, status.mMeasuredMax,
				(float)status.mMeasuredMin * 1000.0f / (status.mSamplingRate * 4.0f));
		else
			text.sprintf(L"Measured range: %5d-%5d (unavailable)", status.mMeasuredMin, status.mMeasuredMax);
		break;
	case 4: text.sprintf(L"Target range: %5d-%5d", status.mTargetMin, status.mTargetMax); break;
	case 5: text.sprintf(L"Incoming data rate: %.2f samples/sec", status.mIncomingRate); break;
	case 6: text.sprintf(L"Expected data rate: %.2f samples/sec", status.mExpectedRate); break;
	case 7: text.sprintf(L"Mixing mode: %ls", status.mbStereoMixing ? L"stereo" : L"mono"); break;
	}
	return text;
}

ATUIPokeyView ATUIBuildPokeyView(const ATPokeyRegisterState& registers,
	uint8 channelMask, double cyclesPerSecond, const ATPokeyAudioLog *log) {
	ATUIPokeyView view;
	view.attached = true;
	const auto& reg = registers.mReg;
	const uint8 audctl = reg[8], skctl = reg[15];
	const uint32 slowRate = (audctl & 1) ? 114 : 28;
	const uint32 borrow = (skctl & 8) ? 6 : 4;
	const uint32 divisors[] = {
		(audctl & 0x40) ? reg[0] + borrow : (reg[0] + 1) * slowRate,
		(audctl & 0x10) ? ((audctl & 0x40) ? reg[0] + (reg[2] << 8) + borrow + 3 : (reg[0] + (reg[2] << 8) + 1) * slowRate) : (reg[2] + 1) * slowRate,
		(audctl & 0x20) ? reg[4] + borrow : (reg[4] + 1) * slowRate,
		(audctl & 0x08) ? ((audctl & 0x20) ? reg[4] + (reg[6] << 8) + 7U : (reg[4] + (reg[6] << 8) + 1) * slowRate) : (reg[6] + 1) * slowRate
	};
	const uint32 n = log && log->mpStates && log->mFullScaleValue
		? std::min(log->mLastFrameSampleCount, log->mMaxSamples) : 0;
	for(unsigned ch = 0; ch < 4; ++ch) {
		auto& channel = view.channels[ch];
		channel.divisor = divisors[ch];
		channel.enabled = (channelMask & (1U << ch)) != 0;
		if (std::isfinite(cyclesPerSecond) && cyclesPerSecond > 0) {
			channel.frequency = (cyclesPerSecond * 0.5) / divisors[ch];
			channel.frequencyText.sprintf(L"%.1f", channel.frequency);
		} else channel.frequencyText = L"\u2014";
		channel.linked = (ch == 1 && (audctl & 0x10)) || (ch == 3 && (audctl & 8));
		channel.clock = channel.linked ? L"16" : ((ch == 0 && (audctl & 0x40)) || (ch == 2 && (audctl & 0x20))) ? L"1.79" : (audctl & 1) ? L" 15K" : L" 64K";
		channel.highPass = (ch == 0 && (audctl & 4)) || (ch == 1 && (audctl & 2));
		const uint8 ctl = reg[ch * 2 + 1];
		channel.volume = ctl & 15;
		if (ctl & 0x10) channel.mode = L"V";
		else {
			wchar_t mode[] = { (ctl & 0x80) ? L'L' : L'5',
				ch < 2 ? ((skctl & 8) ? L'2' : L' ') : ((skctl & 16) ? L'A' : L' '), L' ', L' ', 0 };
			if (ctl & 0x20) mode[2] = L'T';
			else if (ctl & 0x40) mode[2] = L'4';
			else if (audctl & 0x80) mode[2] = L'9';
			else { mode[2] = L'1'; mode[3] = L'7'; }
			channel.mode = mode;
		}
		// Preserve the legacy frame-readiness threshold and stored sample order.
		if (n > 248) {
			channel.waveform.resize(n);
			for(uint32 i = 0; i < n; ++i)
				channel.waveform[i] = float(log->mpStates[i].mChannelOutputs[ch]) / float(log->mFullScaleValue);
		}
	}
	return view;
}

ATUIPokeyView ATUICapturePokeyView(ATAudioMonitor *monitor, double cyclesPerSecond) {
	if (!monitor || !monitor->IsAttached()) return {};
	ATPokeyAudioLog *log;
	ATPokeyRegisterState *registers;
	const uint8 mask = monitor->Update(&log, &registers);
	return ATUIBuildPokeyView(*registers, mask, cyclesPerSecond, log);
}

std::vector<ATUIAudioPoint> ATUIPokeyWaveformPoints(const ATUIPokeyChannelView& channel,
	int x, int y, int width, int height) {
	std::vector<ATUIAudioPoint> points;
	if (width <= 0 || height <= 0 || channel.waveform.empty()) return points;
	const float step = float(width) / float(channel.waveform.size());
	float px = float(x) + 0.5f;
	for(float sample : channel.waveform) {
		points.push_back({px, float(y) + float(height) + 0.5f - sample * float(height)});
		px += step;
	}
	return points;
}

ATUISIDView ATUIBuildSIDView(const uint8 (&registers)[32], const uint8 (&envelopes)[3], const int (&modes)[3]) {
	ATUISIDView view;
	view.attached = true;
	for(unsigned ch = 0; ch < 3; ++ch) {
		auto& channel = view.channels[ch];
		const uint8 *reg = registers + ch * 7;
		channel.frequencyRegister = uint16(reg[0] + reg[1] * 256);
		channel.frequency = float(channel.frequencyRegister) * (985248.0f / 16777216.0f);
		channel.frequencyText.sprintf(L"%.1f", channel.frequency);
		channel.enabled = ch != 2 || !(registers[24] & 0x80);
		wchar_t text[9];
		static constexpr wchar_t letters[] = L"NPSTERSG";
		for(unsigned bit = 0; bit < 8; ++bit) text[bit] = (reg[4] & (0x80 >> bit)) ? letters[bit] : L' ';
		text[8] = 0;
		channel.modes = text;
		channel.duty.sprintf(L"%3.0f%%", (reg[2] + (reg[3] & 15) * 256) * 100.0f / 4096.0f);
		float note = std::clamp(69.0f + std::log(channel.frequency + 0.0001f) * 17.312340490667560888319096172023f - 105.37631656229591524883618971458f, 0.0f, 140.0f);
		const unsigned nearest = unsigned(0.5f + note);
		channel.rawFrequency.sprintf(L"%04X", unsigned(channel.frequencyRegister));
		channel.note.sprintf(L"%3u%+1.0f", nearest, (note - nearest) * 10.0f);
		channel.envelope = float(envelopes[ch] >> 4) / 15.0f;
		const unsigned sustain = reg[6] >> 4;
		channel.sustain = float(sustain) / 15.0f;
		channel.envelopeStage = modes[ch] == 0 ? L'A' : modes[ch] == 1 ? (envelopes[ch] <= sustain * 17 ? L'S' : L'D') : modes[ch] == 2 ? L'R' : L' ';
		channel.adsr.sprintf(L"%02X%02X", reg[5], reg[6]);
	}
	view.filter.sprintf(L"%ls %ls %ls @ $%04X [%X] -> CH%lc%lc%lc",
		registers[24] & 0x10 ? L"LP" : L"  ", registers[24] & 0x20 ? L"BP" : L"  ", registers[24] & 0x40 ? L"HP" : L"  ",
		(registers[21] & 7) + 8 * registers[22], registers[23] >> 4,
		registers[23] & 1 ? L'1' : L' ', registers[23] & 2 ? L'2' : L' ', registers[23] & 4 ? L'3' : L' ');
	return view;
}

ATUISIDView ATUICaptureSIDView(const ATSlightSIDEmulator *sid) {
	if (!sid) return {};
	uint8 registers[32], envelopes[3];
	int modes[3];
	std::copy_n(sid->GetRegisters(), 32, registers);
	for(int ch = 0; ch < 3; ++ch) { envelopes[ch] = sid->GetEnvelopeValue(ch); modes[ch] = sid->GetEnvelopeMode(ch); }
	return ATUIBuildSIDView(registers, envelopes, modes);
}

namespace {
	constexpr float kUsPerDiv[] = {100, 200, 500, 1000, 2000, 5000, 10000, 20000, 50000, 100000, 200000};
}

ATUIAudioScopeModel::~ATUIAudioScopeModel() { Stop(); }

float ATUIAudioScopeModel::GetSamplesPerView() const {
	// This is the original monitor's timebase, independent of the host device's
	// output sample rate. Keep its float evaluation order for existing captures.
	return 63920.8f * (kUsPerDiv[mRateIndex] * 10.0f / 1000000.0f);
}
uint32 ATUIAudioScopeModel::GetSamplesRequested() const { return uint32(std::ceil(GetSamplesPerView())); }
VDStringW ATUIAudioScopeModel::GetRateLabel() const {
	VDStringW label;
	label.sprintf(kUsPerDiv[mRateIndex] < 1000 ? L"%.1f ms/div" : L"%.0f ms/div", kUsPerDiv[mRateIndex] / 1000.0f);
	return label;
}

void ATUIAudioScopeModel::SetAudioMonitor(bool secondary, ATAudioMonitor *monitor) {
	const unsigned i = secondary ? 1 : 0;
	if (mpMonitors[i] == monitor) return;
	ATAudioMonitor *old = mpMonitors[i];
	mpMonitors[i] = monitor;
	if (old && old != mpMonitors[1 - i]) old->SetMixedSampleCount(0);
	for(auto& waveform : mWaveforms) waveform.clear();
	for(unsigned j = 0; j < 2; ++j) if (mpMonitors[j] && (!j || mpMonitors[j] != mpMonitors[0])) {
		mpMonitors[j]->SetMixedSampleCount(GetSamplesRequested());
		ATPokeyAudioLog *log; ATPokeyRegisterState *registers;
		mpMonitors[j]->Update(&log, &registers);
		log->mNumMixedSamples = 0;
	}
}

void ATUIAudioScopeModel::Stop() {
	for(unsigned i = 0; i < 2; ++i)
		if (mpMonitors[i] && (!i || mpMonitors[i] != mpMonitors[0])) mpMonitors[i]->SetMixedSampleCount(0);
	mpMonitors = {};
	for(auto& waveform : mWaveforms) waveform.clear();
}

void ATUIAudioScopeModel::AdjustRate(int delta) {
	const auto rate = uint32(std::clamp<sint64>(sint64(mRateIndex) + delta, 0, std::size(kUsPerDiv) - 1));
	if (mRateIndex == rate) return;
	mRateIndex = rate;
	for(auto& waveform : mWaveforms) waveform.clear();
	for(unsigned i = 0; i < 2; ++i) if (mpMonitors[i] && (!i || mpMonitors[i] != mpMonitors[0])) {
		mpMonitors[i]->SetMixedSampleCount(GetSamplesRequested());
		ATPokeyAudioLog *log; ATPokeyRegisterState *registers;
		mpMonitors[i]->Update(&log, &registers);
		log->mNumMixedSamples = 0;
	}
}

bool ATUIAudioScopeModel::Update() {
	if (mWidth <= 0) return false;
	ATPokeyAudioLog *logs[2] {};
	const uint32 requested = GetSamplesRequested();
	bool any = false;
	for(unsigned i = 0; i < 2; ++i) if (mpMonitors[i]) {
		if (!mpMonitors[i]->IsAttached()) return false;
		ATPokeyRegisterState *registers;
		mpMonitors[i]->Update(&logs[i], &registers);
		const auto& log = *logs[i];
		if (!log.mpMixedSamples || log.mMaxMixedSamples < requested || log.mNumMixedSamples < requested) return false;
		any = true;
	}
	if (!any) return false;
	uint32 n = requested, scale = 1;
	while(scale < 64 && uint64(n) > uint64(mWidth) * 2) { scale *= 2; n >>= 1; }
	std::array<std::vector<float>, 2> waveforms;
	for(unsigned i = 0; i < 2; ++i) if (logs[i]) {
		auto& waveform = waveforms[i];
		waveform.resize(n);
		const float *src = logs[i]->mpMixedSamples;
		for(uint32 j = 0; j < n; ++j) {
			float sum = 0;
			for(uint32 k = 0; k < scale; ++k) sum += *src++;
			waveform[j] = sum * (1.0f / float(scale));
			if (!std::isfinite(waveform[j])) return false;
		}
	}
	mWaveforms.swap(waveforms);
	mSampleScale = scale;
	for(auto *log : logs) if (log) log->mNumMixedSamples = 0;
	return true;
}

std::vector<ATUIAudioPoint> ATUIAudioScopePoints(const std::vector<float>& waveform,
	int width, int height, float samplesPerView, uint32 sampleScale) {
	std::vector<ATUIAudioPoint> points;
	if (width <= 0 || height <= 0 || samplesPerView <= 0 || !std::isfinite(samplesPerView) || !sampleScale) return points;
	const float ymid = float((height - 1) >> 1);
	const float xscale = float(width) / samplesPerView * float(sampleScale);
	points.reserve(waveform.size());
	for(size_t i = 0; i < waveform.size(); ++i) {
		const float x = float(i) * xscale + xscale * 0.5f;
		const float y = waveform[i] * -ymid + ymid + 0.5f;
		if (!std::isfinite(x) || !std::isfinite(y)) return {};
		points.push_back({x, y});
	}
	return points;
}
