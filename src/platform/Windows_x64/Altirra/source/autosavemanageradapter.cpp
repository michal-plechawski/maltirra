// Bind the shared rewind manager to the complete Windows machine.
#include <stdafx.h>
#include <utility>
#include <at/atcore/devicesnapshot.h>
#include "autosavemanager.h"
#include "simulator.h"

vdrefptr<IATAutoSaveManager> ATCreateAutoSaveManager(ATSimulator& parent) {
	ATAutoSaveConnections c { parent.GetCPU(), parent.GetAntic(), *parent.GetEventManager() };
	c.mpIsVideo50Hz = [&parent] { return parent.IsVideo50Hz(); };
	c.mpIsInDiskTransfer = [&parent] { return parent.GetSnapshotStatus().mbInDiskTransfer; };
	c.mpCreateSnapshot = [&parent](IATSerializable **state, IATSerializable **info) { parent.CreateSnapshot(state, info); };
	c.mpApplySnapshot = [&parent](const IATSerializable& state) { parent.ApplySnapshot(state, nullptr); };
	c.mpRealSecondsSinceColdReset = [&parent] { return parent.RealSecondsSinceColdReset(); };
	c.mpSimulatedSecondsSinceColdReset = [&parent] { return parent.SimulatedSecondsSinceColdReset(); };
	c.mpGetColdStartId = [&parent] { return parent.GetColdStartId(); };
	return ATCreateAutoSaveManager(std::move(c));
}
