// Altirra - Atari 800/800XL/5200 emulator
// Copyright (C) 2025 Avery Lee
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.

#include <algorithm>
#include <utility>
#include <at/atcore/asyncdispatcher.h>
#include <at/atcore/deviceimpl.h>
#include <at/atcore/deviceserial.h>
#include <at/atcore/propertyset.h>
#include <pipeserial.h>

extern const ATDeviceDefinition g_ATDeviceDefPipeSerial;

namespace {
constexpr wchar_t kDefaultPipeName[] = L"AltirraSerial";

class ATDevicePipeSerial final : public ATDeviceT<IATDeviceSerial, IATPipeSerialControl> {
public:
	ATDevicePipeSerial();
	~ATDevicePipeSerial() override { Shutdown(); }

	void GetDeviceInfo(ATDeviceInfo& info) override { info.mpDef = &g_ATDeviceDefPipeSerial; }
	void Init() override;
	void Shutdown() override;
	void GetSettingsBlurb(VDStringW& buf) override;
	void GetSettings(ATPropertySet& pset) override;
	bool SetSettings(const ATPropertySet& pset) override;
	void ColdReset() override { FlushBuffers(); }
	bool GetErrorStatus(uint32 idx, VDStringW& error) override;
	bool GetStartupError(VDStringW& error) override;

	void SetOnStatusChange(const vdfunction<void(const ATDeviceSerialStatus&)>&) override {}
	void SetTerminalState(const ATDeviceSerialTerminalState&) override {}
	ATDeviceSerialStatus GetStatus() override { return {}; }
	void SetOnReadReady(vdfunction<void()> fn) override { mpOnReadReady = std::move(fn); }
	bool Read(uint32& baudRate, uint8& c) override;
	bool Read(uint32 baudRate, uint8& c, bool& framingError) override;
	void Write(uint32 baudRate, uint8 c) override;
	void FlushBuffers() override;

private:
	enum class Status : uint8 { NotSet, Error, NotConnected, Connected };

	void OnPipeStatusChanged();
	void UpdatePipe();
	void UpdateStatus();
	bool CheckPipeName() const;

	vdfunction<void()> mpOnReadReady;
	IATAsyncDispatcher *mpAsyncDispatcher = nullptr;
	vdrefptr<IATPipeSerialEngine> mpEngine;

	bool mbInited = false;
	bool mbCanRead = true;
	uint32 mBaudRate = 1;
	Status mStatus = Status::NotSet;
	VDStringW mConfigError;
	VDStringW mPipeName;
	VDStringW mPipePath;
};

ATDevicePipeSerial::ATDevicePipeSerial()
	: mPipeName(kDefaultPipeName)
	, mPipePath(ATGetPipeSerialPath(kDefaultPipeName))
{
}

bool ATDevicePipeSerial::CheckPipeName() const {
	if (mPipeName.empty())
		return false;

	// Retain the original Windows named-pipe name restrictions on every host.
	bool nonPeriod = false;
	for(wchar_t c : mPipeName) {
		if (c < 32)
			return false;

		switch(c) {
			case L'<':
			case L'>':
			case L':':
			case L'"':
			case L'/':
			case L'\\':
			case L'|':
			case L'?':
			case L'*':
				return false;
		}

		if (c != L'.')
			nonPeriod = true;
	}

	return nonPeriod;
}

void ATDevicePipeSerial::Init() {
	if (mbInited)
		return;

	mpAsyncDispatcher = GetService<IATAsyncDispatcher>();
	mbInited = true;
	UpdatePipe();
}

void ATDevicePipeSerial::Shutdown() {
	mbInited = false;
	vdrefptr<IATPipeSerialEngine> engine = std::move(mpEngine);
	if (engine)
		engine->Shutdown();
	mpAsyncDispatcher = nullptr;
}

void ATDevicePipeSerial::GetSettingsBlurb(VDStringW& buf) {
	buf.sprintf(L"listen at %ls at %u baud", mPipePath.c_str(), mBaudRate);
}

void ATDevicePipeSerial::GetSettings(ATPropertySet& pset) {
	pset.Clear();
	if (!mPipeName.empty())
		pset.SetString("pipe_name", mPipeName.c_str());
	pset.SetUint32("baud_rate", mBaudRate);
}

bool ATDevicePipeSerial::SetSettings(const ATPropertySet& pset) {
	mBaudRate = std::clamp<uint32>(pset.GetUint32("baud_rate", 31250), 1, 1000000);

	VDStringW newPipeName(pset.GetString("pipe_name", kDefaultPipeName));
	if (mPipeName != newPipeName) {
		mPipeName = std::move(newPipeName);
		UpdatePipe();
	}

	return true;
}

bool ATDevicePipeSerial::GetErrorStatus(uint32 idx, VDStringW& error) {
	if (idx)
		return false;

	if (mStatus == Status::Connected)
		return false;

	if (GetStartupError(error)) return true;

	if (mStatus == Status::NotSet)
		return true;

	error = L"No incoming connection";
	return true;
}

bool ATDevicePipeSerial::GetStartupError(VDStringW& error) {
	error = mConfigError;
	if (error.empty() && mpEngine) error = mpEngine->GetState().mError;
	return !error.empty();
}

bool ATDevicePipeSerial::Read(uint32& baudRate, uint8& c) {
	baudRate = 0;
	c = 0;

	if (!mpEngine || !mpEngine->Read(c)) {
		mbCanRead = false;
		return false;
	}

	baudRate = mBaudRate;
	return true;
}

bool ATDevicePipeSerial::Read(uint32 baudRate, uint8& c, bool& framingError) {
	framingError = false;

	uint32 transmitRate = 0;
	if (!Read(transmitRate, c))
		return false;

	const uint64 baudDelta = baudRate > transmitRate ? uint64(baudRate - transmitRate) : uint64(transmitRate - baudRate);
	if (baudDelta * 20 > transmitRate) {
		c = 'U';
		framingError = true;
	}

	return true;
}

void ATDevicePipeSerial::Write(uint32 baudRate, uint8 c) {
	if (!mpEngine || !mpEngine->GetState().mbConnected)
		return;

	const uint64 baudDelta = mBaudRate > baudRate ? uint64(mBaudRate - baudRate) : uint64(baudRate - mBaudRate);
	if (baudRate && baudDelta * 20 > mBaudRate)
		return;

	mpEngine->Write(c);
}

void ATDevicePipeSerial::FlushBuffers() {
	uint32 baudRate = 0;
	uint8 c = 0;
	for(uint32 i = 0; i < 256; ++i) {
		if (!Read(baudRate, c))
			break;
	}
}

void ATDevicePipeSerial::OnPipeStatusChanged() {
	vdrefptr<ATDevicePipeSerial> keepAlive(this);
	vdrefptr<IATPipeSerialEngine> engine = mpEngine;
	const ATPipeSerialEngineState state = engine ? engine->GetState() : ATPipeSerialEngineState {};
	const Status newStatus = !mConfigError.empty() || !state.mError.empty()
		? Status::Error
		: state.mbConnected ? Status::Connected : Status::NotConnected;

	if (newStatus != mStatus) {
		mStatus = newStatus;
		NotifyStatusChanged();
	}

	vdfunction<void()> readReadyFn;
	if (mbInited && mpEngine.get() == engine.get() && state.mbReadable && !mbCanRead) {
		mbCanRead = true;
		readReadyFn = mpOnReadReady;
	}
	if (readReadyFn)
		readReadyFn();
}

void ATDevicePipeSerial::UpdatePipe() {
	vdrefptr<IATPipeSerialEngine> oldEngine = std::move(mpEngine);
	if (oldEngine)
		oldEngine->Shutdown();

	mConfigError.clear();
	mPipePath = ATGetPipeSerialPath(mPipeName.c_str());
	if (!CheckPipeName())
		mConfigError = L"Pipe name is reserved and can't be used.";
	else if (mbInited && mpAsyncDispatcher) {
		mpEngine = ATCreatePipeSerialEngine();
		if (!mpEngine->Init(mPipePath.c_str(), *mpAsyncDispatcher, [this] { OnPipeStatusChanged(); }))
			mpEngine->Shutdown();
	}

	UpdateStatus();
}

void ATDevicePipeSerial::UpdateStatus() {
	Status status = Status::NotConnected;
	if (!mConfigError.empty())
		status = Status::Error;
	else if (mpEngine) {
		const auto state = mpEngine->GetState();
		if (!state.mError.empty())
			status = Status::Error;
		else if (state.mbConnected)
			status = Status::Connected;
	}

	if (mStatus != status) {
		mStatus = status;
		NotifyStatusChanged();
	}
}
}

void ATCreateDevicePipeSerial(const ATPropertySet&, IATDevice **dev);

extern const ATDeviceDefinition g_ATDeviceDefPipeSerial {
	"pipeserial", "pipeserial", L"Named pipe serial port", ATCreateDevicePipeSerial
};

void ATCreateDevicePipeSerial(const ATPropertySet&, IATDevice **dev) {
	vdrefptr<ATDevicePipeSerial> p(new ATDevicePipeSerial);
	*dev = p;
	(*dev)->AddRef();
}
