#include <at/atnativeui/postedcalls.h>
#include <at/attest/portabletest.h>
#include <vd2/system/thread.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include <future>
#include <vector>

namespace {

struct ReentrantQueueCapture {
	std::list<vdfunction<void()>>& mCalls;
	VDCriticalSection& mMutex;
	std::thread& mWorker;
	std::promise<void>& mPosted;
	bool& mbDestroyed;
	bool& mbReleasedOutsideLock;

	ReentrantQueueCapture(std::list<vdfunction<void()>>& calls,VDCriticalSection& mutex,std::thread& worker,std::promise<void>& posted,bool& destroyed,bool& outside)
		: mCalls(calls),mMutex(mutex),mWorker(worker),mPosted(posted),mbDestroyed(destroyed),mbReleasedOutsideLock(outside) {}
	~ReentrantQueueCapture() {
		auto ready=mPosted.get_future();
		auto *calls=&mCalls; auto *mutex=&mMutex; auto *posted=&mPosted;
		mWorker=std::thread([calls,mutex,posted] {
			VDCriticalSection::AutoLock lock(*mutex);
			calls->emplace_back([] {});
			posted->set_value();
		});
		mbReleasedOutsideLock=ready.wait_for(std::chrono::seconds(5))==std::future_status::ready;
		mbDestroyed=true;
	}
};
struct ThreadJoin {
	std::thread& mThread;
	~ThreadJoin() { if(mThread.joinable()) mThread.join(); }
};
}

bool ATTestNativeUIPostedCallsFIFOAndOwnedCaptures(ATPortableTestContext& context) {
	std::list<vdfunction<void()>> calls;
	VDCriticalSection mutex;
	std::vector<int> invoked;
	std::weak_ptr<int> firstCapture;
	std::weak_ptr<int> secondCapture;

	{
		VDCriticalSection::AutoLock lock(mutex);
		auto first = std::make_shared<int>(10);
		auto second = std::make_shared<int>(20);
		firstCapture = first;
		secondCapture = second;
		calls.emplace_back([first, &invoked] { invoked.push_back(*first); });
		calls.emplace_back([second, &invoked] { invoked.push_back(*second); });
	}

	AT_PORTABLE_TEST_ASSERT(context, !firstCapture.expired() && !secondCapture.expired());
	vdfunction<void()> call;
	AT_PORTABLE_TEST_ASSERT(context, ATUIDequeuePostedCall(calls, mutex, call));
	AT_PORTABLE_TEST_ASSERT(context, !firstCapture.expired() && !secondCapture.expired());
	call();
	AT_PORTABLE_TEST_ASSERT(context, invoked.size() == 1 && invoked[0] == 10);

	AT_PORTABLE_TEST_ASSERT(context, ATUIDequeuePostedCall(calls, mutex, call));
	call();
	AT_PORTABLE_TEST_ASSERT(context, invoked.size() == 2 && invoked[1] == 20);
	AT_PORTABLE_TEST_ASSERT(context, firstCapture.expired() && !secondCapture.expired());
	call = vdfunction<void()>();
	AT_PORTABLE_TEST_ASSERT(context, secondCapture.expired());
	AT_PORTABLE_TEST_ASSERT(context, calls.empty());
	return true;
}

bool ATTestNativeUIPostedCallsEmptyLeavesOutputUntouched(ATPortableTestContext& context) {
	std::list<vdfunction<void()>> calls;
	VDCriticalSection mutex;
	int invoked = 0;
	vdfunction<void()> call = [&invoked] { ++invoked; };

	AT_PORTABLE_TEST_ASSERT(context, !ATUIDequeuePostedCall(calls, mutex, call));
	call();
	AT_PORTABLE_TEST_ASSERT(context, invoked == 1);
	return true;
}

bool ATTestNativeUIPostedCallsReleasePriorCaptureOutsideLock(ATPortableTestContext& context) {
	std::list<vdfunction<void()>> calls;
	VDCriticalSection mutex;
	bool destroyed = false, releasedOutsideLock = false;
	std::promise<void> posted;
	std::thread worker;
	ThreadJoin join{worker};
	vdfunction<void()> call;

	{
		auto capture = std::make_shared<ReentrantQueueCapture>(calls, mutex, worker, posted, destroyed, releasedOutsideLock);
		call = [capture] {};
	}
	AT_PORTABLE_TEST_ASSERT(context, !destroyed);

	{
		VDCriticalSection::AutoLock lock(mutex);
		calls.emplace_back([] {});
	}

	AT_PORTABLE_TEST_ASSERT(context, ATUIDequeuePostedCall(calls, mutex, call));
	if(worker.joinable()) worker.join();
	AT_PORTABLE_TEST_ASSERT(context, destroyed && releasedOutsideLock);
	AT_PORTABLE_TEST_ASSERT(context, calls.size() == 1);
	vdfunction<void()> nextCall;
	AT_PORTABLE_TEST_ASSERT(context, ATUIDequeuePostedCall(calls, mutex, nextCall));
	return true;
}

bool ATTestNativeUIPostedCallsExceptionAndReentrantEnqueue(ATPortableTestContext& context) {
	std::list<vdfunction<void()>> calls;
	VDCriticalSection mutex;
	int invoked = 0;

	{
		VDCriticalSection::AutoLock lock(mutex);
		calls.emplace_back([] { throw 23; });
	}

	vdfunction<void()> call;
	AT_PORTABLE_TEST_ASSERT(context, ATUIDequeuePostedCall(calls, mutex, call));
	try {
		call();
		AT_PORTABLE_TEST_ASSERT(context, false);
	} catch(int value) {
		AT_PORTABLE_TEST_ASSERT(context, value == 23);
	}

	{
		VDCriticalSection::AutoLock lock(mutex);
		calls.emplace_back([&calls, &mutex, &invoked] {
			++invoked;
			VDCriticalSection::AutoLock callbackLock(mutex);
			calls.emplace_back([&invoked] { invoked += 10; });
		});
	}

	AT_PORTABLE_TEST_ASSERT(context, ATUIDequeuePostedCall(calls, mutex, call));
	call();
	AT_PORTABLE_TEST_ASSERT(context, invoked == 1);
	AT_PORTABLE_TEST_ASSERT(context, ATUIDequeuePostedCall(calls, mutex, call));
	call();
	AT_PORTABLE_TEST_ASSERT(context, invoked == 11);
	return true;
}

bool ATTestNativeUIPostedCallsConcurrentProducersDrainExactlyOnceInOrder(ATPortableTestContext& context) {
	constexpr int kProducerCount = 4;
	constexpr int kCallsPerProducer = 96;
	std::list<vdfunction<void()>> calls;
	VDCriticalSection mutex;
	std::vector<std::thread> producers;
	std::vector<std::vector<int>> observed(kProducerCount);
	std::mutex handshakeMutex;
	std::condition_variable handshakeChanged;
	int firstEnqueued = 0;
	int producersFinished = 0;
	uint64 queueGeneration = 0;
	bool consumerDequeued = false;
	bool dequeuedBeforeProducersFinished = false;
	std::atomic<bool> timedOut { false };
	const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
	int total = 0;

	std::thread consumer([&] {
		{
			std::unique_lock<std::mutex> lock(handshakeMutex);
			if (!handshakeChanged.wait_until(lock, deadline, [&] { return firstEnqueued == kProducerCount; }))
				timedOut.store(true, std::memory_order_relaxed);
		}

		vdfunction<void()> call;
		if (ATUIDequeuePostedCall(calls, mutex, call)) {
			call();
			++total;
			std::lock_guard<std::mutex> lock(handshakeMutex);
			dequeuedBeforeProducersFinished = producersFinished < kProducerCount;
		} else {
			timedOut.store(true, std::memory_order_relaxed);
		}

		{
			std::lock_guard<std::mutex> lock(handshakeMutex);
			consumerDequeued = true;
		}
		handshakeChanged.notify_all();

		for(;;) {
			if (ATUIDequeuePostedCall(calls, mutex, call)) {
				call();
				++total;
				continue;
			}

			std::unique_lock<std::mutex> lock(handshakeMutex);
			if (producersFinished == kProducerCount) {
				lock.unlock();
				if (ATUIDequeuePostedCall(calls, mutex, call)) {
					call();
					++total;
					continue;
				}
				break;
			}

			const uint64 previousGeneration = queueGeneration;
			lock.unlock();
			if (ATUIDequeuePostedCall(calls, mutex, call)) {
				call();
				++total;
				continue;
			}
			lock.lock();
			if (queueGeneration != previousGeneration)
				continue;

			if (!handshakeChanged.wait_until(lock, deadline, [&] {
					return queueGeneration != previousGeneration || producersFinished == kProducerCount;
				})) {
				timedOut.store(true, std::memory_order_relaxed);
			}
		}
	});

	for(int producer = 0; producer < kProducerCount; ++producer) {
		producers.emplace_back([producer, &calls, &mutex, &observed, &handshakeMutex, &handshakeChanged,
				&firstEnqueued, &producersFinished, &queueGeneration, &consumerDequeued, &timedOut, deadline] {
			{
				VDCriticalSection::AutoLock lock(mutex);
				calls.emplace_back([producer, &observed] { observed[producer].push_back(0); });
			}
			{
				std::lock_guard<std::mutex> lock(handshakeMutex);
				++firstEnqueued;
				++queueGeneration;
			}
			handshakeChanged.notify_all();

			{
				std::unique_lock<std::mutex> lock(handshakeMutex);
				if (!handshakeChanged.wait_until(lock, deadline, [&] { return consumerDequeued; }))
					timedOut.store(true, std::memory_order_relaxed);
			}

			for(int index = 1; index < kCallsPerProducer; ++index) {
				{
					VDCriticalSection::AutoLock lock(mutex);
					calls.emplace_back([producer, index, &observed] {
						observed[producer].push_back(index);
					});
				}
				{
					std::lock_guard<std::mutex> lock(handshakeMutex);
					++queueGeneration;
				}
				handshakeChanged.notify_all();
			}

			{
				std::lock_guard<std::mutex> lock(handshakeMutex);
				++producersFinished;
				++queueGeneration;
			}
			handshakeChanged.notify_all();
		});
	}

	for(std::thread& producer : producers)
		producer.join();
	consumer.join();

	AT_PORTABLE_TEST_ASSERT(context, total == kProducerCount * kCallsPerProducer);
	AT_PORTABLE_TEST_ASSERT(context, dequeuedBeforeProducersFinished);
	AT_PORTABLE_TEST_ASSERT(context, !timedOut.load(std::memory_order_relaxed));
	AT_PORTABLE_TEST_ASSERT(context, calls.empty());
	for(const auto& producerCalls : observed) {
		AT_PORTABLE_TEST_ASSERT(context, producerCalls.size() == kCallsPerProducer);
		for(int index = 0; index < kCallsPerProducer; ++index)
			AT_PORTABLE_TEST_ASSERT(context, producerCalls[index] == index);
	}
	return true;
}
