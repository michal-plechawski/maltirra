//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2017 Avery Lee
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

#include <stdafx.h>
#include <at/atcore/snapshotimpl.h>
#include "xelcf.h"
#include "memorymanager.h"
#include "ide.h"

template<bool V3>
void ATCreateDeviceXELCF(const ATPropertySet& pset, IATDevice **dev) {
	vdrefptr<ATXELCFEmulator> p(new ATXELCFEmulator(V3));

	*dev = p.release();
}

extern const ATDeviceDefinition g_ATDeviceDefXELCF = { "xelcf", nullptr, L"XEL-CF", ATCreateDeviceXELCF<false> };
extern const ATDeviceDefinition g_ATDeviceDefXELCF3 = { "xelcf3", nullptr, L"XEL-CF3", ATCreateDeviceXELCF<true> };

ATXELCFEmulator::ATXELCFEmulator(bool isV3)
	: mbIsV3(isV3)
{
}

ATXELCFEmulator::~ATXELCFEmulator() {
	Shutdown();
}

void *ATXELCFEmulator::AsInterface(uint32 id) {
	switch(id) {
		case IATDeviceScheduling::kTypeID:	return static_cast<IATDeviceScheduling *>(this);
		case IATDeviceMemMap::kTypeID:		return static_cast<IATDeviceMemMap *>(this);
		case IATDeviceIndicators::kTypeID:	return static_cast<IATDeviceIndicators *>(this);
		case IATDeviceParent::kTypeID:		return static_cast<IATDeviceParent *>(this);
		case IATDeviceSnapshot::kTypeID:	return static_cast<IATDeviceSnapshot *>(this);

		case IATDeviceButtons::kTypeID:
			if (mbIsV3)
				return static_cast<IATDeviceButtons *>(this);
			else
				return nullptr;

		case ATIDEEmulator::kTypeID:		return static_cast<ATIDEEmulator *>(&mIDE[0]);
		default:
			return ATDevice::AsInterface(id);
	}
}

void ATXELCFEmulator::Init() {
	ATMemoryHandlerTable handlerTable = {};

	handlerTable.mpThis = this;
	handlerTable.mbPassAnticReads = true;
	handlerTable.mbPassReads = true;
	handlerTable.mbPassWrites = true;
	handlerTable.mpDebugReadHandler = OnDebugReadByte;
	handlerTable.mpReadHandler = OnReadByte;
	handlerTable.mpWriteHandler = OnWriteByte;
	mpMemLayerIDE = mpMemMan->CreateLayer(kATMemoryPri_PBI, handlerTable, 0xD1, 0x01);
	mpMemMan->SetLayerName(mpMemLayerIDE, "XEL-CF registers");
	mpMemMan->EnableLayer(mpMemLayerIDE, true);

	mIDE[0].Init(mpScheduler, mpUIRenderer, mpBlockDevices[1] == nullptr, false);
	mIDE[1].Init(mpScheduler, mpUIRenderer, mpBlockDevices[0] == nullptr, true);
}

void ATXELCFEmulator::Shutdown() {
	for(auto& ide : mIDE)
		ide.Shutdown();

	if (mpMemLayerIDE) {
		mpMemMan->DeleteLayer(mpMemLayerIDE);
		mpMemLayerIDE = NULL;
	}

	for(auto& blockDev : mpBlockDevices) {
		if (blockDev) {
			vdpoly_cast<IATDevice *>(blockDev)->SetParent(nullptr, 0);
			blockDev = nullptr;
		}
	}

	mpScheduler = nullptr;
	mpMemMan = nullptr;
	mpUIRenderer = nullptr;
	mbSelectSlave = mbSwapActive = mbSwapDepressed = false;
}


void ATXELCFEmulator::GetDeviceInfo(ATDeviceInfo& info) {
	info.mpDef = mbIsV3 ? &g_ATDeviceDefXELCF3 : &g_ATDeviceDefXELCF;
}

void ATXELCFEmulator::ColdReset() {
	ResetIDE();
}

void ATXELCFEmulator::ResetIDE() {
	for(size_t i=0; i<2; ++i)
		mIDE[i].ColdReset();

	mbSelectSlave = false;
}

void ATXELCFEmulator::InitScheduling(ATScheduler *sch, ATScheduler *slowsch) {
	mpScheduler = sch;
}

void ATXELCFEmulator::InitMemMap(ATMemoryManager *memmap) {
	mpMemMan = memmap;
}

bool ATXELCFEmulator::GetMappedRange(uint32 index, uint32& lo, uint32& hi) const {
	if (index == 0) {
		lo = 0xD1C0;
		hi = 0xD1C7;
		return true;
	} else if (index == 1) {
		lo = 0xD1E0;
		hi = 0xD1E7;
		return true;
	}

	return false;
}

void ATXELCFEmulator::InitIndicators(IATDeviceIndicatorManager *r) {
	mpUIRenderer = r;
}

IATDeviceBus *ATXELCFEmulator::GetDeviceBus(uint32 index) {
	return index ? 0 : this;
}

uint32 ATXELCFEmulator::GetSupportedButtons() const {
	return mbIsV3 ? UINT32_C(1) << kATDeviceButton_XELCFSwap : 0;
}

bool ATXELCFEmulator::IsButtonDepressed(ATDeviceButton idx) const {
	return mbIsV3 && idx == kATDeviceButton_XELCFSwap && mbSwapDepressed;
}

void ATXELCFEmulator::ActivateButton(ATDeviceButton idx, bool state) {
	if (mbIsV3 && idx == kATDeviceButton_XELCFSwap) {
		if (mbSwapDepressed != state) {
			mbSwapDepressed = state;

			if (state)
				mbSwapActive = true;
		}
	}
}

const wchar_t *ATXELCFEmulator::GetBusName() const {
	return L"IDE/CompactFlash Bus";
}

const char *ATXELCFEmulator::GetBusTag() const {
	return "idebus";
}

const char *ATXELCFEmulator::GetSupportedType(uint32 index) {
	if (index == 0)
		return "harddisk";

	return nullptr;
}

void ATXELCFEmulator::GetChildDevices(vdfastvector<IATDevice *>& devs) {
	for(const auto& blockDev : mpBlockDevices) {
		auto *cdev = blockDev ? vdpoly_cast<IATDevice *>(blockDev.get()) : nullptr;

		if (cdev)
			devs.push_back(cdev);
	}
}

void ATXELCFEmulator::AddChildDevice(IATDevice *dev) {
	if (!dev || dev->GetParent()) return;
	IATBlockDevice *blockDevice = vdpoly_cast<IATBlockDevice *>(dev);

	if (!blockDevice)
		return;

	for(size_t i=0; i<2; ++i) {
		if (!mpBlockDevices[i]) {
			mpBlockDevices[i] = blockDevice;
			dev->SetParent(this, 0);

			mIDE[i].OpenImage(blockDevice);
			mIDE[i^1].SetIsSingle(false);
			break;
		}
	}
}

void ATXELCFEmulator::RemoveChildDevice(IATDevice *dev) {
	if (!dev) return;
	IATBlockDevice *blockDevice = vdpoly_cast<IATBlockDevice *>(dev);

	if (!blockDevice)
		return;

	for(size_t i=0; i<2; ++i) {
		if (mpBlockDevices[i] == blockDevice) {
			mIDE[i].CloseImage();
			mIDE[i^1].SetIsSingle(true);

			dev->SetParent(nullptr, 0);
			mpBlockDevices[i] = nullptr;
		}
	}
}

sint32 ATXELCFEmulator::OnDebugReadByte(void *thisptr0, uint32 addr) {
	ATXELCFEmulator *thisptr = (ATXELCFEmulator *)thisptr0;

	switch(addr & 0xFFF8) {
		case 0xD1C0:
			// The XEL has pull-ups on the data bus, and the XEL-CF requires the MPBI specific to the
			// 1088XEL, so we can safely assume that the data bus is pulled up here. V2 simply doesn't
			// drive the bus, while V3 pulls D6 low as a signature bit and pulls D7 low if the swap
			// latch is set.
			return thisptr->mbIsV3 ? 0x3F + (thisptr->mbSwapActive ? 0x00 : 0x80) : 0xFF;

		case 0xD1E0:
			{
				int selIdx = (thisptr->mbSelectSlave && thisptr->mpBlockDevices[1] ? 1 : 0);

				if (!thisptr->mpBlockDevices[selIdx])
					return 0xFF;

				return (uint8)thisptr->mIDE[selIdx].DebugReadByte((uint8)(addr & 7));
			}
	}

	return OnReadByte(thisptr0, addr);
}

sint32 ATXELCFEmulator::OnReadByte(void *thisptr0, uint32 addr) {
	ATXELCFEmulator *thisptr = (ATXELCFEmulator *)thisptr0;

	switch(addr & 0xFFF8) {
		case 0xD1C0:
			// The decoded reset registers reset XEL-CF2 on reads as well.
			if (!thisptr->mbIsV3) thisptr->ResetIDE();

			return OnDebugReadByte(thisptr0, addr);

		case 0xD1E0:
			{
				int selIdx = (thisptr->mbSelectSlave && thisptr->mpBlockDevices[1] ? 1 : 0);

				if (!thisptr->mpBlockDevices[selIdx])
					return 0xFF;

				return (uint8)thisptr->mIDE[selIdx].ReadByte((uint8)(addr & 7));
			}
			break;
	}

	return -1;
}

bool ATXELCFEmulator::OnWriteByte(void *thisptr0, uint32 addr, uint8 value) {
	ATXELCFEmulator *thisptr = (ATXELCFEmulator *)thisptr0;

	switch(addr & 0xFFF8) {
		case 0xD1C0:
			// XEL-CF2: Always reset device
			// XEL-CF3: Always reset swap latch, also reset device if D0=0
			if (!thisptr->mbIsV3 || !(value & 0x01)) {
				thisptr->ResetIDE();
			}

			// The XEL-CF3's swap latch is a classic S-R latch, with the Q output
			// sensed by the CPU and /Q shown by LED. This means that if both
			// set and reset inputs are asserted, both Q and /Q both temporarily
			// go high and the the last input to deassert wins. Since the CPU
			// can't reset and read the latch at the same time, holding down the
			// button will always win.
			if (!thisptr->mbSwapDepressed)
				thisptr->mbSwapActive = false;
			break;

		case 0xD1E0:
			for(size_t i=0; i<2; ++i) {
				if (thisptr->mpBlockDevices[i])
					thisptr->mIDE[i].WriteByte((uint8)(addr & 7), value);
			}

			// check for a write to drive/head register
			if ((addr & 7) == 6)
				thisptr->mbSelectSlave = (value & 0x10) != 0;
			break;
	}

	return false;
}

struct ATSaveStateXELCF final : ATSnapExchangeObject<ATSaveStateXELCF, "ATSaveStateXELCF"> {
	template<ATExchanger T> void Exchange(T& ex) {
		ex.Transfer("master", &mpIDE[0]);
		ex.Transfer("slave", &mpIDE[1]);
		ex.Transfer("select_slave", &mbSelectSlave);
		ex.Transfer("swap_active", &mbSwapActive);
		ex.Transfer("swap_depressed", &mbSwapDepressed);
	}
	vdrefptr<IATObjectState> mpIDE[2];
	bool mbSelectSlave=false, mbSwapActive=false, mbSwapDepressed=false;
};

void ATXELCFEmulator::GetSnapshotStatus(ATSnapshotStatus& status) const {
	for(const auto& ide : mIDE) ide.GetSnapshotStatus(status);
}

void ATXELCFEmulator::LoadState(const IATObjectState *state, ATSnapshotContext& ctx) {
	if (!state) { ColdReset(); return; }
	const auto& saved = atser_cast<const ATSaveStateXELCF&>(*state);
	for(unsigned i=0; i<2; ++i) mIDE[i].LoadState(saved.mpIDE[i]);
	mbSelectSlave = saved.mbSelectSlave;
	mbSwapActive = mbIsV3 && saved.mbSwapActive;
	mbSwapDepressed = mbIsV3 && saved.mbSwapDepressed;
}

vdrefptr<IATObjectState> ATXELCFEmulator::SaveState(ATSnapshotContext& ctx) const {
	vdrefptr state {new ATSaveStateXELCF};
	for(unsigned i=0; i<2; ++i) state->mpIDE[i] = mIDE[i].SaveState();
	state->mbSelectSlave = mbSelectSlave;
	state->mbSwapActive = mbSwapActive;
	state->mbSwapDepressed = mbSwapDepressed;
	return state;
}
