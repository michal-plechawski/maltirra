//	Altirra - Atari 800/800XL/5200 emulator
//	POKEY audio monitor
//	Copyright (C) 2008-2011 Avery Lee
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

#include "audiomonitor.h"
#include <cstring>
#include <utility>

ATAudioMonitor::ATAudioMonitor()
	: mpPokey(NULL)
	, mbSecondary(false)
{
}

ATAudioMonitor::~ATAudioMonitor() {
	Shutdown();
}

void ATAudioMonitor::Init(ATPokeyEmulator *pokey, PublishFn publish, bool secondary) {
	Shutdown();

	mpPokey = pokey;
	mpPublish = std::move(publish);
	mbSecondary = secondary;

	std::memset(mAudioStates, 0, sizeof mAudioStates);

	mLog = {};
	mLog.mpStates = mAudioStates;
	mLog.mMaxSamples = vdcountof(mAudioStates);
	mLog.mCyclesPerSample = 114;
	SetMixedSampleCount((uint32)mMixedSampleBuffer.size());

	pokey->SetAudioLog(&mLog);
	if (mpPublish)
		mpPublish(mbSecondary, this);
}

void ATAudioMonitor::Shutdown() {
	// Clear ownership before notifying the view: detachment may reenter Shutdown
	// and the Windows scope releases its mixed-sample buffer from this callback.
	auto publish = std::move(mpPublish);
	const bool secondary = mbSecondary;

	if (mpPokey) {
		mpPokey->SetAudioLog(NULL);
		mpPokey = NULL;
	}

	if (publish)
		publish(secondary, nullptr);
}

void ATAudioMonitor::SetMixedSampleCount(uint32 len) {
	mMixedSampleBuffer.resize(len);

	mLog.mpMixedSamples = mMixedSampleBuffer.data();

	if (mLog.mNumMixedSamples > len)
		mLog.mNumMixedSamples = len;

	mLog.mMaxMixedSamples = len;
}

uint8 ATAudioMonitor::Update(ATPokeyAudioLog **log, ATPokeyRegisterState **rstate) {
	*log = &mLog;
	*rstate = &mRegisterState;

	if (!mpPokey)
		return 0;

	mpPokey->GetRegisterState(mRegisterState);

	uint8 chanMask = 0;

	for(int i=0; i<4; ++i) {
		if (mpPokey->IsChannelEnabled(i))
			chanMask |= (1 << i);
	}

	return chanMask;
}
