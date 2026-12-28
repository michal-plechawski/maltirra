//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2020 Avery Lee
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

#include <condition_variable>
#include <cstring>
#include <mutex>
#include <utility>
#include <vd2/system/VDString.h>
#include <at/atcore/timerservice.h>
#include <at/atnetworksockets/nativesockets.h>
#include "customdevicenetwork.h"

namespace {
class ATDeviceCustomNetworkEngine final : public vdrefcounted<IATDeviceCustomNetworkEngine> {
public:
	ATDeviceCustomNetworkEngine(uint16 port, IATTimerService& timer, vdfunction<void()> notify, ATCustomDeviceConnectFn connect)
		: mPort(port), mTimerService(timer), mReceiveHandler(std::move(notify)), mpConnect(std::move(connect)) {}
	~ATDeviceCustomNetworkEngine() { Shutdown(); }
	void Init() { Connect(); }

	void Shutdown() override {
		vdrefptr<IATStreamSocket> socket;
		{
			std::lock_guard lock(mMutex);
			mbAllowReconnect=false; mbRestoreRequired=true; mbConnectionAttempted=true;
			mbRecvNotifyNeeded=false; mbInitialNotifyNeeded=false;
			++mConnectionGeneration; ++mWakeGeneration;
			socket=std::exchange(mpSocket,nullptr);
		}
		mWake.notify_all();
		mTimerService.Cancel(&mReconnectAsyncToken);
		Retire(socket);
	}

	bool IsConnected() override { std::lock_guard lock(mMutex); return Connected_Locked(); }
	bool WaitForFirstConnectionAttempt() override {
		std::unique_lock lock(mMutex);
		mWake.wait(lock,[&] { return mbConnectionAttempted || !mbAllowReconnect; });
		return Connected_Locked();
	}
	bool Restore() override {
		std::lock_guard lock(mMutex);
		if(!mbRestoreRequired || !Connected_Locked()) return false;
		mbRestoreRequired=false;
		return true;
	}
	bool Send(const void *data,uint32 len) override { return Transfer(const_cast<void *>(data),len,true); }
	bool Recv(void *data,uint32 len) override { return Transfer(data,len,false); }

	bool SetRecvNotifyEnabled() override {
		vdrefptr<IATStreamSocket> socket;
		uint64 generation;
		{
			std::lock_guard lock(mMutex);
			if(!Connected_Locked()) return false;
			mbRecvNotifyNeeded=true; socket=mpSocket; generation=mConnectionGeneration;
		}
		const auto status=socket->GetSocketStatus();
		std::lock_guard lock(mMutex);
		if(generation!=mConnectionGeneration || !Connected_Locked()) return false;
		if(status.mbCanRead) { mbRecvNotifyNeeded=false; return false; }
		return true;
	}
private:
	static void Retire(const vdrefptr<IATStreamSocket>& socket) {
		// Clearing the callback joins any active native callback. Never hold
		// mMutex across this barrier: the callback itself needs that mutex.
		if(socket) { socket->SetOnEvent(nullptr,nullptr,false); socket->CloseSocket(true); }
	}
	bool Connected_Locked() const {
		return mbAllowReconnect && mpSocket && !mStatus.mbConnecting && !mStatus.mbClosed
			&& !mStatus.mbRemoteClosed && mStatus.mError==ATSocketError::None;
	}
	bool Transfer(void *data,uint32 len,bool sending) {
		if(!len) return true;
		vdrefptr<IATStreamSocket> socket;
		uint64 generation;
		{
			std::lock_guard lock(mMutex);
			if(!mbAllowReconnect || mbRestoreRequired || !mpSocket) return false;
			socket=mpSocket; generation=mConnectionGeneration;
		}
		while(len) {
			uint64 wakeGeneration;
			{
				std::lock_guard lock(mMutex);
				if(!mbAllowReconnect || mbRestoreRequired || generation!=mConnectionGeneration) return false;
				wakeGeneration=mWakeGeneration;
			}
			const sint32 actual=sending ? socket->Send(data,len) : socket->Recv(data,len);
			if(actual<0) return false;
			if(actual) { data=(char *)data+actual; len-=actual; continue; }
			const auto status=socket->GetSocketStatus();
			if(status.mbClosed || status.mbRemoteClosed || status.mError!=ATSocketError::None) return false;
			std::unique_lock lock(mMutex);
			mWake.wait(lock,[&] { return !mbAllowReconnect || mbRestoreRequired
				|| generation!=mConnectionGeneration || wakeGeneration!=mWakeGeneration; });
		}
		return true;
	}
	void Connect() {
		vdrefptr<IATStreamSocket> old;
		uint64 generation;
		{
			std::lock_guard lock(mMutex);
			if(!mbAllowReconnect) return;
			generation=++mConnectionGeneration; ++mWakeGeneration;
			mStatus={}; mStatus.mbConnecting=true;
			mbRestoreRequired=true; mbRecvNotifyNeeded=false; mbInitialNotifyNeeded=true;
			// Keep the old socket visible to Shutdown until its callbacks have
			// finished, including when a reconnect and shutdown overlap.
			old=mpSocket;
		}
		mWake.notify_all();
		Retire(old);
		auto socket=mpConnect(ATSocketAddress::CreateLocalhostIPv4(mPort));
		bool installed=false;
		{
			std::lock_guard lock(mMutex);
			if(mbAllowReconnect && generation==mConnectionGeneration) {
				old=std::exchange(mpSocket,socket); installed=true;
				if(!socket) {
					mStatus.mbConnecting=false; mStatus.mbClosed=true;
					mbConnectionAttempted=true; ++mWakeGeneration;
				}
			}
		}
		if(!installed) { Retire(socket); return; }
		if(!socket) { mWake.notify_all(); QueueReconnect(generation); return; }
		socket->SetOnEvent(nullptr,[self=vdrefptr(this),generation](const ATSocketStatus& status) {
			// The receiver can call Shutdown and release its owner reference.
			// Keep this call alive even when Shutdown clears the stored callback.
			auto pin=self;
			pin->OnSocketEvent(generation,status);
		},true);
		bool active;
		{ std::lock_guard lock(mMutex); active=mbAllowReconnect && generation==mConnectionGeneration; }
		if(!active) Retire(socket);
	}
	void OnSocketEvent(uint64 generation,const ATSocketStatus& status) {
		vdfunction<void()> notify;
		bool reconnect=false;
		{
			std::lock_guard lock(mMutex);
			if(!mbAllowReconnect || generation!=mConnectionGeneration) return;
			mStatus=status; ++mWakeGeneration;
			if(!status.mbConnecting || status.mError!=ATSocketError::None) mbConnectionAttempted=true;
			reconnect=status.mbClosed || status.mbRemoteClosed || status.mError!=ATSocketError::None;
			if(status.mbClosed || status.mError!=ATSocketError::None) mbRestoreRequired=true;
			else if((status.mbCanRead && mbRecvNotifyNeeded) || (!status.mbConnecting && mbInitialNotifyNeeded)) {
				mbRecvNotifyNeeded=false; mbInitialNotifyNeeded=false; notify=mReceiveHandler;
			}
		}
		mWake.notify_all();
		if(notify) notify();
		if(reconnect) QueueReconnect(generation);
	}
	void QueueReconnect(uint64 generation) {
		std::lock_guard lock(mMutex);
		if(!mbAllowReconnect || generation!=mConnectionGeneration) return;
		mTimerService.Request(&mReconnectAsyncToken,1.0f,[self=vdrefptr(this),generation] {
			{
				std::lock_guard lock(self->mMutex);
				if(!self->mbAllowReconnect || generation!=self->mConnectionGeneration) return;
			}
			self->Connect();
		});
	}
	const uint16 mPort;
	IATTimerService& mTimerService;
	vdfunction<void()> mReceiveHandler;
	ATCustomDeviceConnectFn mpConnect;
	std::mutex mMutex;
	std::condition_variable mWake;
	vdrefptr<IATStreamSocket> mpSocket;
	ATSocketStatus mStatus {};
	uint64 mReconnectAsyncToken=0,mConnectionGeneration=0,mWakeGeneration=0;
	bool mbConnectionAttempted=false,mbInitialNotifyNeeded=false,mbRecvNotifyNeeded=false;
	bool mbAllowReconnect=true,mbRestoreRequired=true;
};
}

vdrefptr<IATDeviceCustomNetworkEngine> ATCreateDeviceCustomNetworkEngine(uint16 port,IATTimerService& timer,vdfunction<void()> notify) {
	return ATCreateDeviceCustomNetworkEngine(port,timer,std::move(notify),[](const ATSocketAddress& address) { return ATNetConnect(address); });
}
vdrefptr<IATDeviceCustomNetworkEngine> ATCreateDeviceCustomNetworkEngine(uint16 port,IATTimerService& timer,vdfunction<void()> notify,ATCustomDeviceConnectFn connect) {
	vdrefptr engine {new ATDeviceCustomNetworkEngine(port,timer,std::move(notify),std::move(connect))};
	engine->Init();
	return engine;
}
