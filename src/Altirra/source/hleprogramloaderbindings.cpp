#include <utility>
#include "hleprogramloader.h"
#include "cpuheatmap.h"
#include "debugger.h"
#include "simulator.h"

void ATHLEProgramLoader::Init(ATCPUEmulator *cpu, ATSimulatorEventManager *events, ATSimulator *sim, IATDeviceSIOManager *sio) {
	ATHLEProgramLoaderConnections c;
	c.mpGetTick = [sim] { return sim->GetScheduler()->GetTick64(); };
	c.mpIsKernelROMLocation = [sim](uint16 a) { return sim->IsKernelROMLocation(a); };
	c.mpRandomizeRawMemory = [sim](uint16 a, uint32 n, uint32 seed) { return sim->RandomizeRawMemory(a, n, seed); };
	c.mpPresetMemoryRange = [sim](uint32 a, uint32 n) { if (auto *hm = sim->GetHeatMap()) hm->PresetMemoryRange(a, n); };
	c.mpIsSymbolLoadingEnabled = [sim] { auto *d = sim->GetDebugger(); return d && d->IsSymbolLoadingEnabled(); };
	c.mpLoadSymbols = [sim](const wchar_t *path) -> uint32 { const uint32 target = 0; auto *d = sim->GetDebugger(); return d ? d->LoadSymbols(path, false, &target) : 0; };
	c.mpProcessSymbolDirectives = [sim](uint32 id) { if (auto *d = sim->GetDebugger()) d->ProcessSymbolDirectives(id); };
	c.mpQueueAutoLoadBatchFile = [sim](const wchar_t *path) { if (auto *d = sim->GetDebugger()) d->QueueAutoLoadBatchFile(path); };
	c.mpUnloadSymbols = [sim](uint32 id) { if (auto *d = sim->GetDebugger()) d->UnloadSymbols(id); };
	Init(cpu, events, std::move(c), sio);
}
