//	Altirra - Atari 800/800XL/5200 emulator
//	Device emulation library - modem sound synthesis engine
//	Copyright (C) 2009-2018 Avery Lee
//
//	This program is free software; you can redistribute it and/or modify
//	it under the terms of the GNU General Public License as published by
//	the Free Software Foundation; either version 2 of the License, or
//	(at your option) any later version.
//
//	This program is distributed in the hope that it will be useful,
//	but WITHOUT ANY WARRANTY; without even the implied warranty of
//	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//	GNU General Public License for more details.
//
//	You should have received a copy of the GNU General Public License
//	along with this program; if not, write to the Free Software
//	Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

#include "stdafx.h"
#include <cmath>
#include <vd2/system/refcount.h>
#include <vd2/system/math.h>
#include <at/atcore/audiomixer.h>
#include <at/atcore/configvar.h>
#include <at/atdevices/modemsound.h>

ATConfigVarFloat g_ATCVModem1030RelayVolume("modem.audio.volumes.1030relay", 0.15f);

///////////////////////////////////////////////////////////////////////////

class ATSoundSourceSingleTone final : public IATAudioSampleSource, public vdrefcounted<IVDRefCount> {
public:
	void SetTone(float p1) {
		mPitch1 = p1;
	}

	void MixAudio(float *dst, uint32 len, float volume, uint64 offset, float mixingRate);

private:
	float mPitch1 = 1;
};

void ATSoundSourceSingleTone::MixAudio(float *dst, uint32 len, float volume, uint64 offset, float mixingRate) {
	// compute phase offsets
	const double invMixingRate2PI = nsVDMath::krTwoPi / (double)mixingRate;
	const double offsetSeconds2PI = (double)offset * invMixingRate2PI;
	const double phase1 = mPitch1 * offsetSeconds2PI;

	// compute initial vectors and phase shifts
	const float shift1R = cos(mPitch1 * invMixingRate2PI);
	const float shift1I = sin(mPitch1 * invMixingRate2PI);

	volume *= 0.5f;
	float vec1R = cos(phase1) * volume;
	float vec1I = sin(phase1) * volume;

	// generate samples
	while(len--) {
		*dst++ += vec1R;

		float vec1RNext = vec1R * shift1R - vec1I * shift1I;
		float vec1INext = vec1R * shift1I + vec1I * shift1R; 
		vec1R = vec1RNext;
		vec1I = vec1INext;
	}
}

///////////////////////////////////////////////////////////////////////////

class ATSoundSourceDualTone final : public IATAudioSampleSource, public vdrefcounted<IVDRefCount> {
public:
	void SetTones(float p1, float p2) {
		mPitch1 = p1;
		mPitch2 = p2;
	}

	void MixAudio(float *dst, uint32 len, float volume, uint64 offset, float mixingRate);

private:
	float mPitch1 = 1;
	float mPitch2 = 1;
};

void ATSoundSourceDualTone::MixAudio(float *dst, uint32 len, float volume, uint64 offset, float mixingRate) {
	// compute phase offsets
	const double invMixingRate2PI = nsVDMath::krTwoPi / (double)mixingRate;
	const double offsetSeconds2PI = (double)offset * invMixingRate2PI;
	const double phase1 = mPitch1 * offsetSeconds2PI;
	const double phase2 = mPitch2 * offsetSeconds2PI;

	// compute initial vectors and phase shifts
	const float shift1R = cos(mPitch1 * invMixingRate2PI);
	const float shift1I = sin(mPitch1 * invMixingRate2PI);
	const float shift2R = cos(mPitch2 * invMixingRate2PI);
	const float shift2I = sin(mPitch2 * invMixingRate2PI);

	volume *= 0.5f;
	float vec1R = cos(phase1) * volume;
	float vec1I = sin(phase1) * volume;
	float vec2R = cos(phase2) * volume;
	float vec2I = sin(phase2) * volume;

	// generate samples
	while(len--) {
		*dst++ += vec1R + vec2R;

		float vec1RNext = vec1R * shift1R - vec1I * shift1I;
		float vec1INext = vec1R * shift1I + vec1I * shift1R; 
		float vec2RNext = vec2R * shift2R - vec2I * shift2I;
		float vec2INext = vec2R * shift2I + vec2I * shift2R; 
		vec1R = vec1RNext;
		vec1I = vec1INext;
		vec2R = vec2RNext;
		vec2I = vec2INext;
	}
}

///////////////////////////////////////////////////////////////////////////

// PSK sample sources use absolute sample offsets. The audio player may ask
// twice for a window (left/right) or skip a window, so modulation state cannot
// depend on how many MixAudio calls have occurred.
class ATModemSoundPSKSequence {
public:
	explicit ATModemSoundPSKSequence(bool v22) : mbV22(v22) {}

	void SetScrambled(bool scrambled) {
		mInitialLFSR = scrambled ? 1 : 0;
		mState = {};
		mState.mLFSR = mInitialLFSR;
		mNextOffset = 0;
		mbLastValid = false;
	}

	void MixAudio(float *dst, uint32 len, float volume, uint64 offset, float mixingRate, float pitch, float baud) {
		if (!len || !std::isfinite(mixingRate) || mixingRate <= baud)
			return;

		const uint32 increment = (uint32)(0.5 + double(baud) / mixingRate * 2147483648.0);
		if (increment != mIncrement) {
			mIncrement = increment;
			mState = {};
			mState.mLFSR = mInitialLFSR;
			mNextOffset = 0;
			mbLastValid = false;
		}

		Position(offset);
		mLastOffset = offset;
		mLastState = mState;
		mbLastValid = true;

		const double angleStep = nsVDMath::krTwoPi * pitch / mixingRate;
		const double angle = double(offset) * angleStep
			+ ((mState.mPhase + (mbV22 ? 3 : 0)) & 3) * (nsVDMath::krTwoPi * 0.25);
		const float shiftR = (float)cos(angleStep);
		const float shiftI = (float)sin(angleStep);
		volume *= 0.5f;
		float vecR = (float)cos(angle) * volume;
		float vecI = (float)sin(angle) * volume;

		static constexpr float kStepR[4] = {1, 0, -1, 0};
		static constexpr float kStepI[4] = {0, 1, 0, -1};
		for (uint32 i = 0; i < len; ++i) {
			dst[i] += vecR;
			float nextR = vecR * shiftR - vecI * shiftI;
			vecI = vecR * shiftI + vecI * shiftR;
			vecR = nextR;

			mState.mFraction += mIncrement;
			if (mState.mFraction >= 0x80000000U) {
				mState.mFraction &= 0x7FFFFFFFU;
				const uint32 step = AdvanceSymbol();
				nextR = vecR * kStepR[step] - vecI * kStepI[step];
				vecI = vecR * kStepI[step] + vecI * kStepR[step];
				vecR = nextR;
			}
		}
		mNextOffset = offset + len;
	}

private:
	struct State {
		uint32 mPhase = 0;
		uint32 mFraction = 0;
		uint32 mLFSR = 1;
	};

	uint32 AdvanceSymbol() {
		const uint32 bits = mState.mLFSR & (mbV22 ? 3U : 31U);
		mState.mLFSR ^= bits << (mbV22 ? 14 : 18);
		mState.mLFSR ^= bits << (mbV22 ? 17 : 23);
		mState.mLFSR >>= mbV22 ? 2 : 5;
		// In V.22 an unscrambled dibit of ones has a 270-degree shift.
		const uint32 step = ((bits & 3) + (mbV22 ? 3 : 0)) & 3;
		mState.mPhase = (mState.mPhase + step) & 3;
		return step;
	}

	void Position(uint64 offset) {
		if (mbLastValid && offset == mLastOffset) {
			mState = mLastState;
			mNextOffset = offset;
			return;
		}
		if (offset < mNextOffset) {
			mState = {};
			mState.mLFSR = mInitialLFSR;
			mNextOffset = 0;
		}

		const uint64 delta = offset - mNextOffset;
		// Split the multiplication so a 64-bit sample offset cannot overflow
		// before the fixed-point division by 2^31.
		const uint64 fraction = uint64(mState.mFraction) + (delta & 0x7FFFFFFFULL) * mIncrement;
		uint64 symbols = (delta >> 31) * mIncrement + (fraction >> 31);
		mState.mFraction = (uint32)fraction & 0x7FFFFFFFU;
		while (symbols--)
			AdvanceSymbol();
		mNextOffset = offset;
	}

	const bool mbV22;
	uint32 mInitialLFSR = 1;
	uint32 mIncrement = 0;
	State mState, mLastState;
	uint64 mNextOffset = 0, mLastOffset = 0;
	bool mbLastValid = false;
};

// V.22: 600 symbols/s, with 1200Hz originating and 2400Hz answering carriers.
class ATSoundSourceModemDataV22 final : public IATAudioSampleSource, public vdrefcounted<IVDRefCount> {
public:
	void SetPitch(float pitch) { mPitch = pitch; }
	void SetScrambled(bool scrambled) { mSequence.SetScrambled(scrambled); }
	void MixAudio(float *dst, uint32 len, float volume, uint64 offset, float mixingRate) override {
		mSequence.MixAudio(dst, len, volume, offset, mixingRate, mPitch, 600);
	}
private:
	float mPitch = 1;
	ATModemSoundPSKSequence mSequence {true};
};

class ATSoundSourceModemData final : public IATAudioSampleSource, public vdrefcounted<IVDRefCount> {
public:
	void MixAudio(float *dst, uint32 len, float volume, uint64 offset, float mixingRate) override {
		mSequence.MixAudio(dst, len, volume, offset, mixingRate, 1800, 2400);
	}
private:
	ATModemSoundPSKSequence mSequence {false};
};

///////////////////////////////////////////////////////////////////////////

class ATSoundSourceOnOffHook final : public IATAudioSampleSource, public vdrefcounted<IVDRefCount> {
public:
	void MixAudio(float *dst, uint32 len, float volume, uint64 offset, float mixingRate);
};

void ATSoundSourceOnOffHook::MixAudio(float *dst, uint32 len, float volume, uint64 offset, float mixingRate) {
	// generate samples
	while(len--) {
		*dst++ += volume * sinf((float)offset++ * nsVDMath::kfPi / 100.0f);
	}
}

///////////////////////////////////////////////////////////////////////////

ATModemSoundEngine::ATModemSoundEngine() {
	mpSingleToneSource = new ATSoundSourceSingleTone;
	mpOnOffHookSource = new ATSoundSourceOnOffHook;
}

ATModemSoundEngine::~ATModemSoundEngine() {
	Shutdown();
}

void ATModemSoundEngine::Reset() {
	Stop();
}

void ATModemSoundEngine::Shutdown() {
	Reset();

	mpSoundGroup = nullptr;
	mpAudioMixer = nullptr;
	mbAudioEnabled = false;
}

void ATModemSoundEngine::SetAudioEnabledByPhase(bool enabled) {
	if (mbAudioEnabledByPhase != enabled) {
		mbAudioEnabledByPhase = enabled;

		UpdateAudioEnabled();
	}
}

void ATModemSoundEngine::SetSpeakerEnabled(bool enabled) {
	if (mbSpeakerEnabled != enabled) {
		mbSpeakerEnabled = enabled;

		UpdateAudioEnabled();
	}
}

void ATModemSoundEngine::PlayOnOffHookSound() {
	if (mpAudioMixer)
		mpAudioMixer->GetSamplePlayer().AddSound(*mpSoundGroup, 0, mpOnOffHookSource, mpOnOffHookSource, 100, 1.0f);
}

void ATModemSoundEngine::Play1030RelaySound() {
	if (mpAudioMixer)
		mpAudioMixer->GetSamplePlayer().AddSound(*mpSoundGroup, 0, kATAudioSampleId_1030Relay, g_ATCVModem1030RelayVolume);
}

void ATModemSoundEngine::PlayDialTone() {
	if (!mbAudioEnabled)
		return;

	Stop();

	// Earlier ranges can still be queued for mixing; keep their pitches intact.
	mpDualToneSource = new ATSoundSourceDualTone;
	mpDualToneSource->SetTones(350.0f, 440.0f);
	mSoundId = mpAudioMixer->GetSamplePlayer().AddLoopingSound(*mpSoundGroup, 0, mpDualToneSource, mpDualToneSource, 1.0f);
}

void ATModemSoundEngine::PlayDTMFTone(uint32 index) {
	if (!mbAudioEnabled || index >= 12)
		return;

	Stop();

	static const float kTones[12][2] = {
		{ 941.0f, 1336.0f },
		{ 697.0f, 1209.0f },
		{ 697.0f, 1336.0f },
		{ 697.0f, 1477.0f },
		{ 770.0f, 1209.0f },
		{ 770.0f, 1336.0f },
		{ 770.0f, 1477.0f },
		{ 852.0f, 1209.0f },
		{ 852.0f, 1336.0f },
		{ 852.0f, 1477.0f },

		// star
		{ 941.0f, 1209.0f },

		// pound
		{ 941.0f, 1477.0f },
	};

	mpDualToneSource = new ATSoundSourceDualTone;
	mpDualToneSource->SetTones(kTones[index][0], kTones[index][1]);
	mSoundId = mpAudioMixer->GetSamplePlayer().AddLoopingSound(*mpSoundGroup, 0, mpDualToneSource, mpDualToneSource, 1.0f);
}

void ATModemSoundEngine::PlayRingingTone() {
	if (!mbAudioEnabled)
		return;

	Stop();

	mpDualToneSource = new ATSoundSourceDualTone;
	mpDualToneSource->SetTones(440.0f, 480.0f);
	mSoundId = mpAudioMixer->GetSamplePlayer().AddLoopingSound(*mpSoundGroup, 0, mpDualToneSource, mpDualToneSource, 1.0f);
}

void ATModemSoundEngine::PlayModemData(float volume) {
	if (!mbAudioEnabled)
		return;

	Stop();

	vdrefptr<ATSoundSourceModemData> src { new ATSoundSourceModemData };
	mSoundId = mpAudioMixer->GetSamplePlayer().AddLoopingSound(*mpSoundGroup, 0, src, src, volume);
}

void ATModemSoundEngine::PlayModemDataV22(bool answering, bool scrambled) {
	if (!mbAudioEnabled)
		return;

	ATSoundId& sid = answering ? mSoundId2 : mSoundId;
	if (sid != ATSoundId::Invalid) {
		mpAudioMixer->GetSamplePlayer().StopSound(sid);
		sid = ATSoundId::Invalid;
	}

	vdrefptr<ATSoundSourceModemDataV22> src { new ATSoundSourceModemDataV22 };
	src->SetPitch(answering ? 2400.0f : 1200.0f);
	src->SetScrambled(scrambled);
	sid = mpAudioMixer->GetSamplePlayer().AddLoopingSound(*mpSoundGroup, 0, src, src, 0.5f);
}

void ATModemSoundEngine::PlayOriginatingToneBell103() {
	if (!mbAudioEnabled)
		return;

	if (mSoundId != ATSoundId::Invalid) {
		mpAudioMixer->GetSamplePlayer().StopSound(mSoundId);
		mSoundId = ATSoundId::Invalid;
	}

	vdrefptr<ATSoundSourceSingleTone> src { new ATSoundSourceSingleTone };
	src->SetTone(1270.0f);
	mSoundId = mpAudioMixer->GetSamplePlayer().AddLoopingSound(*mpSoundGroup, 0, src, src, 0.5f);
}

void ATModemSoundEngine::PlayOriginatingToneV32() {
	if (!mbAudioEnabled)
		return;

	if (mSoundId2 != ATSoundId::Invalid) {
		mpAudioMixer->GetSamplePlayer().StopSound(mSoundId2);
		mSoundId2 = ATSoundId::Invalid;
	}

	vdrefptr<ATSoundSourceSingleTone> src { new ATSoundSourceSingleTone };
	src->SetTone(1800.0f);
	mSoundId2 = mpAudioMixer->GetSamplePlayer().AddLoopingSound(*mpSoundGroup, 0, src, src, 0.5f);
}

void ATModemSoundEngine::PlayTrainingToneV32() {
	if (!mbAudioEnabled)
		return;

	Stop();

	vdrefptr<ATSoundSourceSingleTone> src1 { new ATSoundSourceSingleTone };
	src1->SetTone(1800.0f);
	mSoundId = mpAudioMixer->GetSamplePlayer().AddLoopingSound(*mpSoundGroup, 0, src1, src1, 0.5f);

	vdrefptr<ATSoundSourceDualTone> src2 { new ATSoundSourceDualTone };
	src2->SetTones(600.0f, 3000.0f);
	mSoundId2 = mpAudioMixer->GetSamplePlayer().AddLoopingSound(*mpSoundGroup, 0, src2, src2, 0.5f);
}

void ATModemSoundEngine::PlayAnswerTone(bool bell212a) {
	if (!mbAudioEnabled)
		return;

	Stop();

	vdrefptr<ATSoundSourceSingleTone> src { new ATSoundSourceSingleTone };

	static constexpr float kAnswerToneV22 = 2100.0f;
	static constexpr float kAnswerToneBell212A = 2225.0f;

	src->SetTone(bell212a ? kAnswerToneBell212A : kAnswerToneV22);
	mSoundId2 = mpAudioMixer->GetSamplePlayer().AddLoopingSound(*mpSoundGroup, 0, src, src, 0.5f);
}

void ATModemSoundEngine::PlayEchoSuppressionTone() {
	if (!mbAudioEnabled)
		return;

	if (mSoundId != ATSoundId::Invalid) {
		mpAudioMixer->GetSamplePlayer().StopSound(mSoundId);
		mSoundId = ATSoundId::Invalid;
	}

	mpSingleToneSource->SetTone(2100.0f);
	mSoundId = mpAudioMixer->GetSamplePlayer().AddLoopingSound(*mpSoundGroup, 0, mpSingleToneSource, mpSingleToneSource, 1.0f);
}

void ATModemSoundEngine::Stop() {
	Stop1();

	if (mSoundId2 != ATSoundId::Invalid) {
		mpAudioMixer->GetSamplePlayer().StopSound(mSoundId2);
		mSoundId2 = ATSoundId::Invalid;
	}
}

void ATModemSoundEngine::Stop1() {
	if (mSoundId != ATSoundId::Invalid) {
		mpAudioMixer->GetSamplePlayer().StopSound(mSoundId);
		mSoundId = ATSoundId::Invalid;
	}
}

bool ATModemSoundEngine::RequiresStereoMixingNow() const {
	return false;
}

void ATModemSoundEngine::WriteAudio(const ATSyncAudioMixInfo& mixInfo) {
}

void ATModemSoundEngine::InitAudioOutput(IATAudioMixer *mixer) {
	// Retire old IDs through the mixer that created them before rebinding.
	Shutdown();
	mpAudioMixer = mixer;

	if (mixer)
		mpSoundGroup = mixer->GetSamplePlayer().CreateGroup(ATAudioGroupDesc().Mix(kATAudioMix_Modem));
	else
		mpSoundGroup = nullptr;

	UpdateAudioEnabled();
}

void ATModemSoundEngine::UpdateAudioEnabled() {
	mbAudioEnabled = mpAudioMixer && mbSpeakerEnabled && mbAudioEnabledByPhase;

	if (!mbAudioEnabled)
		Stop();
}
