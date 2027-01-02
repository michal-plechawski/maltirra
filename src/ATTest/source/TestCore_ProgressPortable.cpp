#include <at/atcore/progress.h>
#include <at/attest/portabletest.h>
#include <vd2/system/Error.h>
#include <cstdarg>
#include <cwchar>
#include <string>

namespace {

class ProgressHandlerScope {
public:
	explicit ProgressHandlerScope(IATProgressHandler *handler)
		: mpPrevious(ATGetProgressHandler()) {
		ATSetProgressHandler(handler);
	}

	~ProgressHandlerScope() {
		ATSetProgressHandler(mpPrevious);
	}

private:
	IATProgressHandler *mpPrevious;
};

class TestTaskContext final : public IATTaskProgressContext {
public:
	bool CheckForCancellationOrStatus() override { return false; }
	void SetProgress(double) override { ++mProgressCalls; }
	void SetProgressF(double, const wchar_t *, ...) override { ++mProgressCalls; }
	uint32 mProgressCalls = 0;
};

class TestProgressHandler final : public IATProgressHandler {
public:
	void Begin(uint32 total, const wchar_t *status, const wchar_t *desc) override {
		++mBeginCalls;
		mTotal = total;
		mStatus = status ? status : L"";
		mDesc = desc ? desc : L"";
	}

	void BeginF(uint32 total, const wchar_t *status, const wchar_t *descFormat, va_list descArgs) override {
		++mBeginFCalls;
		mTotal = total;
		mStatus = status ? status : L"";
		mDescFormat = descFormat ? descFormat : L"";
		mDescValue = va_arg(descArgs, int);
	}

	void Update(uint32 value) override {
		++mUpdateCalls;
		mProgress = value;
	}

	bool CheckForCancellationOrStatus() override {
		++mCheckCalls;
		return mCheckResult;
	}

	void UpdateStatus(const wchar_t *statusMessage) override {
		++mStatusCalls;
		mUpdatedStatus = statusMessage ? statusMessage : L"";
	}

	void End() override { ++mEndCalls; }

	bool RunTask(const wchar_t *desc, const vdfunction<void(IATTaskProgressContext&)>& fn) override {
		++mRunTaskCalls;
		mTaskDesc = desc ? desc : L"";
		if (!mHandleTask)
			return false;

		TestTaskContext context;
		try { fn(context); }
		catch(const MyUserAbortError&) { if (!mHandleCancellation) throw; mCancellationHandled = true; }
		mTaskProgressCalls = context.mProgressCalls;
		return true;
	}

	uint32 mBeginCalls = 0;
	uint32 mBeginFCalls = 0;
	uint32 mUpdateCalls = 0;
	uint32 mCheckCalls = 0;
	uint32 mStatusCalls = 0;
	uint32 mEndCalls = 0;
	uint32 mRunTaskCalls = 0;
	uint32 mTaskProgressCalls = 0;
	uint32 mTotal = 0;
	uint32 mProgress = 0;
	int mDescValue = 0;
	bool mCheckResult = false;
	bool mHandleTask = false;
	bool mHandleCancellation = false;
	bool mCancellationHandled = false;
	std::wstring mStatus;
	std::wstring mDesc;
	std::wstring mDescFormat;
	std::wstring mUpdatedStatus;
	std::wstring mTaskDesc;
};

void CallBeginProgressF(uint32 total, const wchar_t *status, const wchar_t *descFormat, ...) {
	va_list args;
	va_start(args, descFormat);
	ATBeginProgressF(total, status, descFormat, args);
	va_end(args);
}

}

bool ATTestCoreProgressHandlerGetterAndExactForwarding(ATPortableTestContext& context) {
	TestProgressHandler handler;
	ProgressHandlerScope restore(&handler);
	AT_PORTABLE_TEST_ASSERT(context, ATGetProgressHandler() == &handler);

	ATBeginProgress(19, L"Status", L"Description");
	AT_PORTABLE_TEST_ASSERT(context, handler.mBeginCalls == 1 && handler.mTotal == 19);
	AT_PORTABLE_TEST_ASSERT(context, handler.mStatus == L"Status" && handler.mDesc == L"Description");

	CallBeginProgressF(23, L"Formatted status", L"Item %d", 42);
	AT_PORTABLE_TEST_ASSERT(context, handler.mBeginFCalls == 1 && handler.mTotal == 23);
	AT_PORTABLE_TEST_ASSERT(context, handler.mStatus == L"Formatted status" && handler.mDescFormat == L"Item %d" && handler.mDescValue == 42);

	ATUpdateProgress(7);
	AT_PORTABLE_TEST_ASSERT(context, handler.mUpdateCalls == 1 && handler.mProgress == 7);
	handler.mCheckResult = true;
	AT_PORTABLE_TEST_ASSERT(context, ATCheckProgressStatusUpdate());
	ATUpdateProgressStatus(L"Updated");
	AT_PORTABLE_TEST_ASSERT(context, handler.mCheckCalls == 1 && handler.mStatusCalls == 1 && handler.mUpdatedStatus == L"Updated");
	ATEndProgress();
	AT_PORTABLE_TEST_ASSERT(context, handler.mEndCalls == 1);
	return true;
}

bool ATTestCoreProgressRAIIEndsExactlyOnce(ATPortableTestContext& context) {
	TestProgressHandler handler;
	ProgressHandlerScope restore(&handler);
	{
		ATProgress progress;
		progress.Init(5, L"Status", L"Description");
		progress.Update(3);
		progress.Shutdown();
		progress.Shutdown();
		AT_PORTABLE_TEST_ASSERT(context, handler.mEndCalls == 1 && handler.mUpdateCalls == 1);
	}
	AT_PORTABLE_TEST_ASSERT(context, handler.mEndCalls == 1);
	return true;
}

bool ATTestCoreProgressNullHandlerIsSafeAndGetterReflectsNull(ATPortableTestContext& context) {
	ProgressHandlerScope restore(nullptr);
	AT_PORTABLE_TEST_ASSERT(context, ATGetProgressHandler() == nullptr);
	ATBeginProgress(1, L"", L"");
	CallBeginProgressF(1, L"", L"%d", 1);
	ATUpdateProgress(1);
	ATUpdateProgressStatus(L"status");
	ATEndProgress();
	AT_PORTABLE_TEST_ASSERT(context, !ATCheckProgressStatusUpdate());
	return true;
}

bool ATTestCoreRunTaskHandledAndFallbackExecuteOnce(ATPortableTestContext& context) {
	TestProgressHandler handler;
	ProgressHandlerScope restore(&handler);
	uint32 calls = 0;
	vdfunction<void(IATTaskProgressContext&)> task = [&](IATTaskProgressContext& taskContext) {
		++calls;
		taskContext.SetProgress(0.5);
	};

	handler.mHandleTask = true;
	ATRunTaskWithProgress(L"Handled", task);
	AT_PORTABLE_TEST_ASSERT(context, calls == 1 && handler.mRunTaskCalls == 1 && handler.mTaskProgressCalls == 1);

	handler.mHandleTask = false;
	ATRunTaskWithProgress(L"Fallback", task);
	AT_PORTABLE_TEST_ASSERT(context, calls == 2 && handler.mRunTaskCalls == 2 && handler.mTaskDesc == L"Fallback");
	return true;
}

bool ATTestCoreRunTaskFallbackSwallowsCancellationAndPropagatesVisibleErrors(ATPortableTestContext& context) {
	ProgressHandlerScope restore(nullptr);
	uint32 cancelCalls = 0;
	vdfunction<void(IATTaskProgressContext&)> cancelTask = [&](IATTaskProgressContext&) {
		++cancelCalls;
		throw MyUserAbortError();
	};
	ATRunTaskWithProgress(L"Cancel", cancelTask);
	AT_PORTABLE_TEST_ASSERT(context, cancelCalls == 1);

	bool propagated = false;
	vdfunction<void(IATTaskProgressContext&)> visibleErrorTask = [](IATTaskProgressContext&) {
		throw MyError(L"visible failure");
	};
	try {
		ATRunTaskWithProgress(L"Visible failure", visibleErrorTask);
	} catch(const MyError& error) {
		propagated = !std::wcscmp(error.wc_str(), L"visible failure");
	}
	AT_PORTABLE_TEST_ASSERT(context, propagated);
	return true;
}

bool ATTestCoreRunTaskHandledCancellationDoesNotFallback(ATPortableTestContext& context) {
	TestProgressHandler handler;
	handler.mHandleTask = true;
	handler.mHandleCancellation = true;
	ProgressHandlerScope restore(&handler);
	uint32 calls = 0;
	ATRunTaskWithProgress(L"Handled cancellation", [&](IATTaskProgressContext&) {
		++calls;
		throw MyUserAbortError();
	});
	AT_PORTABLE_TEST_ASSERT(context, calls == 1 && handler.mRunTaskCalls == 1 && handler.mCancellationHandled);
	return true;
}
