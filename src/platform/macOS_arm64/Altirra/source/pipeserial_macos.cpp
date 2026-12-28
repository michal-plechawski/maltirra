// Native local byte-stream transport for the PipeSerial device.
#include <pipeserial.h>
#include <at/atcore/asyncdispatcher.h>
#include <vd2/system/filesys.h>
#include <vd2/system/strutil.h>
#include <algorithm>
#include <array>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>
#include <fcntl.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

namespace {
class PipeSerialEngine final : public vdrefcounted<IATPipeSerialEngine> {
public:
	~PipeSerialEngine() { Shutdown(); }

	bool Init(const wchar_t *path, IATAsyncDispatcher& dispatcher, vdfunction<void()> changed) override {
		mPath = VDTextWToU8(path, -1);
		mpDispatcher = &dispatcher;
		mChanged = std::move(changed);
		sockaddr_un address {};
		address.sun_family = AF_UNIX;
		if (mPath.empty() || mPath.size() >= sizeof address.sun_path) {
			SetError(L"The local serial socket path is too long.");
			return false;
		}
		memcpy(address.sun_path, mPath.c_str(), mPath.size() + 1);
		address.sun_len = sizeof address;
		mListen = ::socket(AF_UNIX, SOCK_STREAM, 0);
		if (mListen < 0 || !ConfigureFD(mListen)) return InitError(L"Unable to create local serial socket");
		if (::bind(mListen, reinterpret_cast<sockaddr *>(&address), sizeof address) < 0)
			return InitError(L"Unable to bind local serial socket");
		if (::lstat(mPath.c_str(), &mSocketIdentity) < 0)
			return InitError(L"Unable to inspect local serial socket");
		mbOwnsPath = true;
		if (::listen(mListen, 1) < 0 || ::pipe(mAttention.data()) < 0)
			return InitError(L"Unable to start local serial listener");
		if (!ConfigureFD(mAttention[0]) || !ConfigureFD(mAttention[1]))
			return InitError(L"Unable to create local serial wakeup channel");
		try { mThread = std::thread([this] { ThreadRun(); }); }
		catch (...) { SetError(L"Unable to start local serial worker."); return false; }
		return true;
	}

	void Shutdown() override {
		{
			std::lock_guard lock(mMutex);
			mbExit = true;
		}
		Signal();
		if (mThread.joinable()) mThread.join();
		if (mpDispatcher) mpDispatcher->Cancel(&mCallback);
		mpDispatcher = nullptr;
		mChanged = nullptr;
		CloseFD(mListen);
		for (auto& fd : mAttention) CloseFD(fd);
		if (mbOwnsPath) {
			struct stat current {};
			if (::lstat(mPath.c_str(), &current) == 0 && S_ISSOCK(current.st_mode)
				&& current.st_dev == mSocketIdentity.st_dev && current.st_ino == mSocketIdentity.st_ino)
				::unlink(mPath.c_str());
			mbOwnsPath = false;
		}
		std::lock_guard lock(mMutex);
		mbConnected = false;
		mRecvLevel = mSendLevel = 0;
	}

	ATPipeSerialEngineState GetState() override {
		std::lock_guard lock(mMutex);
		return {mbConnected, mRecvLevel != 0, mError};
	}

	bool Read(uint8& byte) override {
		bool available = false;
		{
			std::lock_guard lock(mMutex);
			if (mRecvLevel) {
				byte = mReadBuffer[mRecvReadOffset];
				mRecvReadOffset = (mRecvReadOffset + 1) % kBufferSize;
				--mRecvLevel;
				available = true;
			}
		}
		if (available) Signal();
		return available;
	}

	void Write(uint8 byte) override {
		bool added = false;
		{
			std::lock_guard lock(mMutex);
			if (mbConnected && mSendLevel < kBufferSize) {
				mWriteBuffer[mSendWriteOffset] = byte;
				mSendWriteOffset = (mSendWriteOffset + 1) % kBufferSize;
				++mSendLevel;
				added = true;
			}
		}
		if (added) Signal();
	}

private:
	static constexpr uint32 kBufferSize = 256;
	static bool ConfigureFD(int fd) {
		return ::fcntl(fd, F_SETFL, O_NONBLOCK) == 0 && ::fcntl(fd, F_SETFD, FD_CLOEXEC) == 0;
	}
	static void CloseFD(int& fd) { if (fd >= 0) { ::close(fd); fd = -1; } }
	static bool WouldBlock() { return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR; }

	bool InitError(const wchar_t *operation) {
		const int error = errno;
		VDStringW message;
		message.sprintf(L"%ls: %ls", operation, VDTextU8ToW(strerror(error), -1).c_str());
		SetError(message.c_str());
		return false;
	}
	void SetError(const wchar_t *error) { std::lock_guard lock(mMutex); mError = error; }
	bool ExitRequested() { std::lock_guard lock(mMutex); return mbExit; }
	void Signal() {
		if (mAttention[1] < 0) return;
		const char byte = 0;
		while (::write(mAttention[1], &byte, 1) < 0 && errno == EINTR) {}
	}
	void Notify() {
		mpDispatcher->Queue(&mCallback, [self = vdrefptr(this)] {
			auto changed = self->mChanged;
			if (changed) changed();
		});
	}
	void ThreadRun() {
		int client = -1;
		uint32 recvWriteOffset = 0, sendReadOffset = 0;
		auto disconnect = [&] {
			CloseFD(client);
			{
				std::lock_guard lock(mMutex);
				mbConnected = false;
				mRecvLevel = mSendLevel = 0;
				recvWriteOffset = mRecvReadOffset;
				sendReadOffset = mSendWriteOffset;
			}
			Notify();
		};
		while (!ExitRequested()) {
			short events = 0;
			{
				std::lock_guard lock(mMutex);
				if (mRecvLevel < kBufferSize) events |= POLLIN;
				if (mSendLevel) events |= POLLOUT;
			}
			pollfd descriptors[] {{mAttention[0], POLLIN, 0}, {mListen, POLLIN, 0}, {client, events, 0}};
			const int ready = ::poll(descriptors, 3, -1);
			if (ready < 0) {
				if (errno == EINTR) continue;
				SetError(L"Local serial worker could not wait for I/O."); Notify(); break;
			}
			if (descriptors[0].revents & POLLIN) {
				char bytes[64];
				while (::read(mAttention[0], bytes, sizeof bytes) > 0) {}
			}
			if (ExitRequested()) break;
			// Retire a closed client before considering its replacement.
			if (client >= 0 && (descriptors[2].revents & (POLLHUP | POLLERR | POLLNVAL))) {
				disconnect();
				continue;
			}
			if (descriptors[1].revents & POLLIN) {
				const int incoming = ::accept(mListen, nullptr, nullptr);
				if (incoming >= 0) {
					const int yes = 1;
					if (client >= 0 || !ConfigureFD(incoming) || ::setsockopt(incoming, SOL_SOCKET, SO_NOSIGPIPE, &yes, sizeof yes) < 0)
						::close(incoming);
					else {
						client = incoming;
						{ std::lock_guard lock(mMutex); mbConnected = true; }
						Notify();
					}
				} else if (!WouldBlock()) { SetError(L"Local serial listener could not accept a client."); Notify(); break; }
			}
			if (client < 0 || descriptors[2].fd != client) continue;
			if (descriptors[2].revents & (POLLERR | POLLNVAL)) { disconnect(); continue; }
			if (descriptors[2].revents & (POLLIN | POLLHUP)) {
				uint32 capacity;
				{ std::lock_guard lock(mMutex); capacity = std::min(kBufferSize - mRecvLevel, kBufferSize - recvWriteOffset); }
				if (capacity) {
					const auto count = ::recv(client, &mReadBuffer[recvWriteOffset], capacity, 0);
					if (count > 0) {
						{ std::lock_guard lock(mMutex); mRecvLevel += (uint32)count; }
						recvWriteOffset = (recvWriteOffset + (uint32)count) % kBufferSize;
						Notify();
					} else if (count == 0 || !WouldBlock()) { disconnect(); continue; }
				}
				if (descriptors[2].revents & POLLHUP) { disconnect(); continue; }
			}
			if (descriptors[2].revents & POLLOUT) {
				uint32 available;
				{ std::lock_guard lock(mMutex); available = std::min(mSendLevel, kBufferSize - sendReadOffset); }
				if (available) {
					const auto count = ::send(client, &mWriteBuffer[sendReadOffset], available, 0);
					if (count > 0) {
						{ std::lock_guard lock(mMutex); mSendLevel -= (uint32)count; }
						sendReadOffset = (sendReadOffset + (uint32)count) % kBufferSize;
					} else if (count < 0 && !WouldBlock()) { disconnect(); continue; }
				}
			}
		}
		CloseFD(client);
		std::lock_guard lock(mMutex);
		mbConnected = false;
		mRecvLevel = mSendLevel = 0;
	}

	VDStringA mPath;
	struct stat mSocketIdentity {};
	bool mbOwnsPath = false;
	int mListen = -1;
	std::array<int, 2> mAttention {-1, -1};
	std::thread mThread;
	std::mutex mMutex;
	bool mbExit = false, mbConnected = false;
	VDStringW mError;
	std::array<uint8, kBufferSize> mReadBuffer {}, mWriteBuffer {};
	uint32 mRecvReadOffset = 0, mRecvLevel = 0, mSendWriteOffset = 0, mSendLevel = 0;
	IATAsyncDispatcher *mpDispatcher = nullptr;
	vdfunction<void()> mChanged;
	uint64 mCallback = 0;
};
}

VDStringW ATGetPipeSerialPath(const wchar_t *name) {
	const char *temporary = std::getenv("TMPDIR");
	if (temporary && *temporary) return VDMakePath(VDTextU8ToW(temporary, -1).c_str(), (VDStringW(name) + L".sock").c_str());
	VDStringW leaf;
	leaf.sprintf(L"altirra-%u-%ls.sock", unsigned(::getuid()), name);
	return VDMakePath(L"/tmp", leaf.c_str());
}

vdrefptr<IATPipeSerialEngine> ATCreatePipeSerialEngine() { return vdrefptr(new PipeSerialEngine); }
