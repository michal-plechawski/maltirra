//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2022 Avery Lee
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

#include <quickstate.h>
#include <at/atcore/serializable.h>
#include <simulator.h>
#include <utility>

ATQuickState::ATQuickState() = default;
ATQuickState::~ATQuickState() = default;

bool ATQuickState::HasSnapshot() const {
	return (bool)mpSnapshot;
}

void ATQuickState::Clear() {
	mpSnapshot = nullptr;
}

void ATQuickState::Save(ATSimulator& simulator) {
	vdrefptr<IATSerializable> snapshot;
	vdrefptr<IATSerializable> snapshotInfo;
	simulator.CreateSnapshot(~snapshot, ~snapshotInfo);
	mpSnapshot = std::move(snapshot);
}

bool ATQuickState::Load(ATSimulator& simulator) const {
	const vdrefptr<IATSerializable> snapshot(mpSnapshot);
	return snapshot && simulator.ApplySnapshot(*snapshot, nullptr);
}
