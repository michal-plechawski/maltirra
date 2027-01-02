// Altirra - Atari 800/800XL/5200 emulator
// Portable state for native progress dialogs.
// Copyright (C) 2009-2016 Avery Lee
// Distributed under the GNU General Public License, version 2 or later.

#ifndef f_AT_UIPROGRESSMODEL_H
#define f_AT_UIPROGRESSMODEL_H
#include <at/atcore/progress.h>
#include <vd2/system/VDString.h>
#include <vd2/system/vdtypes.h>
#include <atomic>
#include <mutex>

// State from the Windows synchronous progress dialog. Callers own event pumping.
class ATUIProgressState {
public:
	void Begin(uint32 total,const wchar_t *statusFormat,const wchar_t *description);
	bool Update(uint32 value,uint32 now);
	bool CheckForCancellationOrStatus(uint32 now);
	void UpdateStatus(const wchar_t *message);
	void Cancel();
	bool IsCancelled() const { return mbCancelled; }
	uint32 GetTotal() const { return mTotal; }
	uint32 GetValue() const { return mValue; }
	uint32 GetValueShift() const { return mValueShift; }
	uint32 GetBarRange() const { return mTotal>>mValueShift; }
	uint32 GetBarValue() const { return mValue>>mValueShift; }
	const VDStringW& GetDescription() const { return mDescription; }
	const VDStringW& GetStatus() const { return mStatus; }
private:
	uint32 mTotal=0,mValue=0,mValueShift=0,mLastUpdateTime=0;
	bool mbCancelled=false;
	VDStringW mDescription,mStatusFormat,mStatus;
};

struct ATUIProgressTaskSnapshot {
	bool mbProgressUpdate=false,mbStatusUpdate=false;
	double mProgress=-1;
	VDStringW mStatus;
};

// Worker-to-UI mailbox. Its callback is coalesced and invoked outside the lock.
class ATUIProgressTaskState final : public IATTaskProgressContext {
public:
	void Reset();
	void SetOnUpdate(vdfunction<void()> callback);
	void RequestCancellation();
	void RequestStatusUpdate();
	bool CheckForCancellationOrStatus() override;
	void SetProgress(double progress) override;
	void SetProgressF(double progress,const wchar_t *format,...) override;
	void SetProgressV(double progress,const wchar_t *format,va_list arguments);
	bool TakeUpdate(ATUIProgressTaskSnapshot& snapshot);
private:
	vdfunction<void()> QueueCallbackLocked();
	std::mutex mMutex;
	std::atomic<bool> mbCancelled{false},mbUpdateRequested{false};
	bool mbProgressUpdate=false,mbStatusUpdate=false,mbCallbackPending=false;
	double mProgress=-1;
	VDStringW mStatus;
	vdfunction<void()> mOnUpdate;
};

// Negative/NaN is indeterminate; determinate positions use the Windows 0..4096 range.
int ATUIGetProgressPosition(double progress);
#endif
