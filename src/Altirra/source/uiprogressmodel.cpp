// Altirra - Atari 800/800XL/5200 emulator
// Copyright (C) 2009-2016 Avery Lee
// Distributed under the GNU General Public License, version 2 or later.

#include <uiprogressmodel.h>
#include <vd2/system/Error.h>
#include <algorithm>
#include <cmath>

void ATUIProgressState::Begin(uint32 total,const wchar_t *statusFormat,const wchar_t *description) {
	mTotal=total;
	mValue=0;
	mValueShift=0;
	for(uint32 value=total;value>0xFFFF;value>>=1) ++mValueShift;
	mLastUpdateTime=0;
	mbCancelled=false;
	mDescription=description ? description : L"";
	mStatusFormat=statusFormat ? statusFormat : L"";
	mStatus.clear();
}

bool ATUIProgressState::Update(uint32 value,uint32 now) {
	if(mbCancelled) throw MyUserAbortError();
	if((uint32)(now-mLastUpdateTime)<100) return false;
	mLastUpdateTime=now;
	if(value>mTotal) value=mTotal;
	if(mValue!=value) {
		mValue=value;
		if(!mStatusFormat.empty()) mStatus.sprintf(mStatusFormat.c_str(),mValue,mTotal);
	}
	return true;
}

bool ATUIProgressState::CheckForCancellationOrStatus(uint32 now) {
	if(mbCancelled) throw MyUserAbortError();
	if((uint32)(now-mLastUpdateTime)<100) return false;
	mLastUpdateTime=now;
	return true;
}

void ATUIProgressState::UpdateStatus(const wchar_t *message) {
	mStatusFormat.clear();
	mStatus=message ? message : L"";
}

void ATUIProgressState::Cancel() {
	mbCancelled=true;
}

void ATUIProgressTaskState::Reset() {
	{
		std::lock_guard lock(mMutex);
		mbProgressUpdate=false;
		mbStatusUpdate=false;
		mbCallbackPending=false;
		mProgress=-1;
		mStatus.clear();
	}
	mbCancelled.store(false,std::memory_order_release);
	mbUpdateRequested.store(false,std::memory_order_release);
}

vdfunction<void()> ATUIProgressTaskState::QueueCallbackLocked() {
	if(mbCallbackPending || !mOnUpdate) return {};
	mbCallbackPending=true;
	return mOnUpdate;
}

void ATUIProgressTaskState::SetOnUpdate(vdfunction<void()> callback) {
	vdfunction<void()> queued;
	{
		std::lock_guard lock(mMutex);
		mOnUpdate=std::move(callback);
		if(mbProgressUpdate || mbStatusUpdate) queued=QueueCallbackLocked();
	}
	if(queued) queued();
}

void ATUIProgressTaskState::RequestCancellation() {
	mbCancelled.store(true,std::memory_order_release);
}

void ATUIProgressTaskState::RequestStatusUpdate() {
	mbUpdateRequested.store(true,std::memory_order_release);
}

bool ATUIProgressTaskState::CheckForCancellationOrStatus() {
	if(mbCancelled.load(std::memory_order_acquire)) throw MyUserAbortError();
	return mbUpdateRequested.exchange(false,std::memory_order_acq_rel);
}

void ATUIProgressTaskState::SetProgress(double progress) {
	vdfunction<void()> queued;
	{
		std::lock_guard lock(mMutex);
		if(mProgress!=progress) {
			mProgress=progress;
			mbProgressUpdate=true;
			queued=QueueCallbackLocked();
		}
	}
	if(queued) queued();
}

void ATUIProgressTaskState::SetProgressF(double progress,const wchar_t *format,...) {
	va_list arguments;
	va_start(arguments,format);
	SetProgressV(progress,format,arguments);
	va_end(arguments);
}

void ATUIProgressTaskState::SetProgressV(double progress,const wchar_t *format,va_list arguments) {
	vdfunction<void()> queued;
	{
		std::lock_guard lock(mMutex);
		if(mProgress!=progress) {
			mProgress=progress;
			mbProgressUpdate=true;
		}
		mStatus.clear();
		if(format) mStatus.append_vsprintf(format,arguments);
		mbStatusUpdate=true;
		queued=QueueCallbackLocked();
	}
	if(queued) queued();
}

bool ATUIProgressTaskState::TakeUpdate(ATUIProgressTaskSnapshot& snapshot) {
	std::lock_guard lock(mMutex);
	snapshot.mbProgressUpdate=mbProgressUpdate;
	snapshot.mbStatusUpdate=mbStatusUpdate;
	snapshot.mProgress=mProgress;
	snapshot.mStatus=mStatus;
	mbProgressUpdate=false;
	mbStatusUpdate=false;
	mbCallbackPending=false;
	return snapshot.mbProgressUpdate || snapshot.mbStatusUpdate;
}

int ATUIGetProgressPosition(double progress) {
	if(std::isnan(progress) || progress<0.0) return -1;
	return (int)(std::min(progress,1.0)*4096.0+0.5);
}
