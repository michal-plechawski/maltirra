//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2024 Avery Lee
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
//	You should have received a copy of the GNU General Public License along
//	with this program. If not, see <http://www.gnu.org/licenses/>.

#include <algorithm>
#include <deque>
#include <memory>
#include <utility>
#include <vd2/system/error.h>
#include <at/atcore/devicesnapshot.h>
#include <at/atcore/serialization.h>
#include "autosavemanager.h"
#include "savestatetypes.h"
#include "antic.h"
#include "cpu.h"
#include "simeventmanager.h"

class ATAutoSaveManager;

class ATAutoSaveEntry : public vdrefcounted<IATAutoSaveView> {
public:
	ATAutoSaveEntry(const std::shared_ptr<ATAutoSaveManager *>& parent) : mpParent(parent) {}

	const IATSerializable& GetSaveState() { return *mpSaveState; }

	void SetSaveData(vdrefptr<IATSerializable> save, vdrefptr<IATSerializable> saveInfo);
	void SetRealTimestamp(const VDDate& date) { mTimestamp = date; }
	void SetRealTimeSeconds(double t) { mRealRunTime = t; }
	void SetSimulatedTimeSeconds(double t) { mSimulatedRunTime = t; }
	void SetColdResetId(uint32 id) { mColdStartId = id; }

public:
	void *AsInterface(uint32) override { return nullptr; }

	VDDate GetTimestamp() const override { return mTimestamp; }
	double GetRealTimeSeconds() const override { return mRealRunTime; }
	double GetSimulatedTimeSeconds() const override { return mSimulatedRunTime; }
	uint32 GetColdStartId() const override { return mColdStartId; }
	const VDPixmap *GetImage() const override;
	float GetImagePAR() const override;
	vdrect32f GetImageBeamRect() const override;

	void ApplyState() override;

private:
	friend class ATAutoSaveManager;

	std::weak_ptr<ATAutoSaveManager *> mpParent;
	VDDate mTimestamp {};
	double mRealRunTime = 0;
	double mSimulatedRunTime = 0;
	uint32 mColdStartId = 0;
	bool mbIsNearSave = true;
	vdrefptr<IATSerializable> mpSaveState;
	vdrefptr<IATSerializable> mpSaveStateInfo;
};

////////////////////////////////////////////////////////////////////////////////

class ATAutoSaveManager : public vdrefcounted<IATAutoSaveManager> {
	ATAutoSaveManager(const ATAutoSaveManager&) = delete;
	ATAutoSaveManager& operator=(const ATAutoSaveManager&) = delete;

public:
	ATAutoSaveManager(ATAutoSaveConnections connections);
	~ATAutoSaveManager();

	double GetCurrentRunTimeSeconds() const override;
	uint32 GetCurrentColdStartId() const override;

	bool GetRewindEnabled() const override;
	void SetRewindEnabled(bool enable) override;

	void Rewind() override;
	void GetRewindStates(vdvector<vdrefptr<IATAutoSaveView>>& stateViews) override;

private:
	friend class ATAutoSaveEntry;

	void ClearRewindSaves();
	void OnReset();
	void OnVBLANK();
	ATCPUStepResult OnNMIExecuted();
	void DoSave();
	void ApplyState(ATAutoSaveEntry& entry);
	struct OperationScope {
		bool& mBusy;
		OperationScope(bool& busy) : mBusy(busy) { mBusy = true; }
		~OperationScope() { mBusy = false; }
	};

	ATAutoSaveConnections mConnections;
	std::shared_ptr<ATAutoSaveManager *> mpViewOwner = std::make_shared<ATAutoSaveManager *>(this);
	std::deque<vdrefptr<ATAutoSaveEntry>> mAutoSaveQueue;
	vdfastvector<uint8> mFarSaveCounters;
	bool mbSavePending = false;
	bool mbRewindEnabled = false;
	bool mbOperationInProgress = false;
	uint32 mGeneration = 0;

	VDDate mLastDate {};
	uint32 mLastFrame = 0;

	uint32 mNumNearSaves = 0;
	uint32 mMaxNearSaves = 5;
	uint32 mMaxFarSaves = 20;
	uint32 mFarSaveNumerator = 1;
	uint32 mFarSaveDenominator = 3;

	ATCPUStepCondition mStepCondition;

	uint32 mEventRegVBLANK = 0;
	uint32 mEventRegWarmReset = 0;
	uint32 mEventRegColdReset = 0;
};

////////////////////////////////////////////////////////////////////////////////

void ATAutoSaveEntry::SetSaveData(vdrefptr<IATSerializable> save, vdrefptr<IATSerializable> saveInfo) {
	mpSaveState = std::move(save);
	mpSaveStateInfo = std::move(saveInfo);
}

const VDPixmap *ATAutoSaveEntry::GetImage() const {
	ATSaveStateInfo *info = atser_cast<ATSaveStateInfo *>(mpSaveStateInfo);

	return info ? &info->mImage : nullptr;
}

float ATAutoSaveEntry::GetImagePAR() const {
	ATSaveStateInfo *info = atser_cast<ATSaveStateInfo *>(mpSaveStateInfo);

	return info ? std::clamp<float>(info->mImagePAR, 0.1f, 10.0f) : 1.0f;
}

vdrect32f ATAutoSaveEntry::GetImageBeamRect() const {
	ATSaveStateInfo *info = atser_cast<ATSaveStateInfo *>(mpSaveStateInfo);

	if (!info)
		return {};

	return vdrect32f(
		info->mImageX1,
		info->mImageY1,
		info->mImageX2,
		info->mImageY2
	);
}

void ATAutoSaveEntry::ApplyState() {
	if (const auto owner = mpParent.lock()) {
		// Applying a snapshot may close its native view and release the host's
		// last manager reference. Keep both objects alive for this operation.
		vdrefptr<ATAutoSaveManager> parent(*owner);
		vdrefptr<ATAutoSaveEntry> entry(this);
		parent->ApplyState(*this);
	}
}

////////////////////////////////////////////////////////////////////////////////

ATAutoSaveManager::ATAutoSaveManager(ATAutoSaveConnections connections)
	: mConnections(std::move(connections))
{
	if (!mConnections.mpIsVideo50Hz || !mConnections.mpIsInDiskTransfer
		|| !mConnections.mpCreateSnapshot || !mConnections.mpApplySnapshot
		|| !mConnections.mpRealSecondsSinceColdReset || !mConnections.mpSimulatedSecondsSinceColdReset
		|| !mConnections.mpGetColdStartId)
		throw MyError("Incomplete auto-save machine connections.");

	if (!mConnections.mpGetCurrentDate)
		mConnections.mpGetCurrentDate = [] { return VDGetCurrentDate(); };

	mStepCondition.mbWaitForNMI = true;
	mStepCondition.mpCallback = [](ATCPUEmulator *cpu, uint32 pc, bool call, void *data) -> ATCPUStepResult {
		auto *thisptr = (ATAutoSaveManager *)data;
		vdrefptr<ATAutoSaveManager> keepAlive(thisptr);

		return thisptr->OnNMIExecuted();
	};
	mStepCondition.mpCallbackData = this;

	mEventRegVBLANK = mConnections.mEvents.AddEventCallback(kATSimEvent_VBLANK, [this] { OnVBLANK(); });
	mEventRegWarmReset = mConnections.mEvents.AddEventCallback(kATSimEvent_WarmReset, [this] { OnReset(); });
	mEventRegColdReset = mConnections.mEvents.AddEventCallback(kATSimEvent_ColdReset, [this] { OnReset(); });

	mFarSaveCounters.resize(mMaxFarSaves, 0);
}

ATAutoSaveManager::~ATAutoSaveManager() {
	mpViewOwner.reset();
	mConnections.mEvents.RemoveEventCallback(mEventRegVBLANK);
	mConnections.mEvents.RemoveEventCallback(mEventRegWarmReset);
	mConnections.mEvents.RemoveEventCallback(mEventRegColdReset);

	mConnections.mCPU.RemoveStepCondition(mStepCondition);
}

double ATAutoSaveManager::GetCurrentRunTimeSeconds() const {
	auto query = mConnections.mpSimulatedSecondsSinceColdReset;
	return query();
}

uint32 ATAutoSaveManager::GetCurrentColdStartId() const {
	auto query = mConnections.mpGetColdStartId;
	return query();
}

bool ATAutoSaveManager::GetRewindEnabled() const {
	return mbRewindEnabled;
}

void ATAutoSaveManager::SetRewindEnabled(bool enable) {
	if (mbRewindEnabled != enable) {
		++mGeneration;
		mbRewindEnabled = enable;

		if (!enable) {
			ClearRewindSaves();
			mConnections.mCPU.RemoveStepCondition(mStepCondition);
			mbSavePending = false;
		}
	}
}

void ATAutoSaveManager::Rewind() {
	vdrefptr<ATAutoSaveManager> keepAlive(this);
	if (mAutoSaveQueue.empty() || mbOperationInProgress)
		return;

	vdrefptr<ATAutoSaveEntry> save = mAutoSaveQueue.back();

	// If we are within half a second of the last rewind, rewind two back if possible.
	if (mAutoSaveQueue.size() > 1) {
		// A host time query may clear the queue. Retain the candidate before
		// querying; ApplyState will verify that it still belongs to the queue.
		vdrefptr<ATAutoSaveEntry> previous = mAutoSaveQueue.end()[-2];
		if (mConnections.mpRealSecondsSinceColdReset() - save->GetRealTimeSeconds() < 0.5)
			save = std::move(previous);
	}

	ApplyState(*save);
}

void ATAutoSaveManager::GetRewindStates(vdvector<vdrefptr<IATAutoSaveView>>& stateViews) {
	for(const auto& save : mAutoSaveQueue)
		stateViews.push_back(save);
}

void ATAutoSaveManager::ClearRewindSaves() {
	mAutoSaveQueue.clear();
	mNumNearSaves = 0;
}

void ATAutoSaveManager::OnReset() {
	++mGeneration;
	mbSavePending = false;
	mConnections.mCPU.RemoveStepCondition(mStepCondition);
	mLastFrame = mConnections.mAntic.GetRawFrameCounter();
}

void ATAutoSaveManager::OnVBLANK() {
	vdrefptr<ATAutoSaveManager> keepAlive(this);
	if (!mbRewindEnabled || mbOperationInProgress)
		return;
	const uint32 generation = mGeneration;

	if (!mbSavePending) {
		static constexpr VDDateInterval kOneSecond = VDDateInterval::FromSeconds(1.0f);
		VDDateInterval realTimePassed = (mConnections.mpGetCurrentDate() - mLastDate).Abs();

		const uint32 frame = mConnections.mAntic.GetRawFrameCounter();
		const uint32 framesPassed = (uint32)(frame - mLastFrame);

		if (realTimePassed < kOneSecond || framesPassed < (mConnections.mpIsVideo50Hz() ? 49U : 59U)) {
			mConnections.mCPU.RemoveStepCondition(mStepCondition);
			return;
		}
		if (generation != mGeneration || !mbRewindEnabled)
			return;

		mbSavePending = true;
	}

	if (mConnections.mAntic.IsVBIEnabled()) {
		mConnections.mCPU.RemoveStepCondition(mStepCondition);
		mStepCondition.mbWaitForNMI = true;
		mConnections.mCPU.AddStepCondition(mStepCondition);
	} else
		DoSave();
}

ATCPUStepResult ATAutoSaveManager::OnNMIExecuted() {
	mConnections.mCPU.RemoveStepCondition(mStepCondition);

	if (mbSavePending && mConnections.mAntic.GetBeamY() == 248)
		DoSave();

	return kATCPUStepResult_Continue;
}

void ATAutoSaveManager::DoSave() {
	if (mbOperationInProgress)
		return;

	OperationScope operation(mbOperationInProgress);
	const uint32 generation = mGeneration;
	mbSavePending = false;
	mConnections.mCPU.RemoveStepCondition(mStepCondition);

	// Do not capture a partially transferred disk sector.
	if (!mbRewindEnabled || mConnections.mpIsInDiskTransfer())
		return;

	const VDDate date = mConnections.mpGetCurrentDate();
	const uint32 frame = mConnections.mAntic.GetRawFrameCounter();
	if (generation != mGeneration || !mbRewindEnabled)
		return;

	vdrefptr<IATSerializable> state;
	vdrefptr<IATSerializable> stateInfo;
	mConnections.mpCreateSnapshot(~state, ~stateInfo);

	const auto *info = atser_cast<ATSaveStateInfo *>(stateInfo);
	if (!state || !info)
		throw MyError("Auto-save requires a snapshot and valid snapshot information.");

	vdrefptr save(new ATAutoSaveEntry(mpViewOwner));
	save->SetRealTimestamp(date);
	save->SetSimulatedTimeSeconds(info->mSimRunTimeSeconds);
	save->SetRealTimeSeconds(mConnections.mpRealSecondsSinceColdReset());
	save->SetColdResetId(info->mColdStartId);
	save->SetSaveData(std::move(state), std::move(stateInfo));

	// Reset, disable, or disable/re-enable from a host callback cancels the
	// capture. It must not resurrect history that the host has just cleared.
	if (generation != mGeneration || !mbRewindEnabled)
		return;

	// Prepare changes before committing so a failed capture/allocation cannot
	// evict earlier saves or advance their retention counters.
	auto queue = mAutoSaveQueue;
	auto farCounters = mFarSaveCounters;
	uint32 numNearSaves = mNumNearSaves;
	ATAutoSaveEntry *promoted = nullptr;

	// Keep the original five recent saves and progressively spaced older saves.
	if (numNearSaves >= mMaxNearSaves) {
		size_t idx = mMaxFarSaves;

		while (idx) {
			if ((farCounters[idx - 1] += mFarSaveNumerator) >= mFarSaveDenominator) {
				farCounters[idx - 1] = 0;
				break;
			}
			--idx;
		}

		const size_t numFarSaves = queue.size() - mMaxNearSaves;
		const size_t missingFarSaves = mMaxFarSaves - numFarSaves;

		if (idx < missingFarSaves)
			idx = 0;
		else
			idx -= missingFarSaves;

		if (idx == 0 && queue.size() >= mMaxNearSaves + mMaxFarSaves)
			idx = 1;

		if (idx)
			queue.erase(queue.begin() + (idx - 1));

		if (mMaxFarSaves > 0)
			promoted = queue.end()[-(ptrdiff_t)mMaxNearSaves];
	} else {
		++numNearSaves;
	}

	queue.emplace_back(std::move(save));
	mAutoSaveQueue.swap(queue);
	mFarSaveCounters.swap(farCounters);
	mNumNearSaves = numNearSaves;
	if (promoted)
		promoted->mbIsNearSave = false;
	mLastDate = date;
	mLastFrame = frame;
}

void ATAutoSaveManager::ApplyState(ATAutoSaveEntry& entry) {
	vdrefptr<ATAutoSaveManager> keepAlive(this);
	if (mbOperationInProgress)
		return;

	const auto it = std::find_if(
		mAutoSaveQueue.begin(),
		mAutoSaveQueue.end(),
		[&entry](const vdrefptr<ATAutoSaveEntry>& ase) { return ase == &entry; }
	);

	if (it == mAutoSaveQueue.end())
		return;

	OperationScope operation(mbOperationInProgress);
	const uint32 generation = mGeneration;
	auto queue = mAutoSaveQueue;
	uint32 numNearSaves = mNumNearSaves;
	const size_t retained = size_t(it - mAutoSaveQueue.begin()) + 1;
	while (queue.size() > retained) {
		if (queue.back()->mbIsNearSave) {
			VDASSERT(numNearSaves > 0);
			--numNearSaves;
		}
		queue.pop_back();
	}

	mbSavePending = false;
	mConnections.mCPU.RemoveStepCondition(mStepCondition);
	mConnections.mpApplySnapshot(entry.GetSaveState());

	const VDDate date = mConnections.mpGetCurrentDate();
	const uint32 frame = mConnections.mAntic.GetRawFrameCounter();
	if (generation != mGeneration || !mbRewindEnabled)
		return;

	mAutoSaveQueue.swap(queue);
	mNumNearSaves = numNearSaves;
	// Do not immediately resave the state that was just restored.
	mLastDate = date;
	mLastFrame = frame;
}

////////////////////////////////////////////////////////////////////////////////

vdrefptr<IATAutoSaveManager> ATCreateAutoSaveManager(ATAutoSaveConnections connections) {
	return vdmakerefptr(new ATAutoSaveManager(std::move(connections)));
}
