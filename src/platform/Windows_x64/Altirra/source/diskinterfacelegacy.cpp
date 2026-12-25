// Preserve the legacy Windows entry point for callers bound to the main machine.
#include <stdafx.h>
#include "diskinterface.h"
#include "simulator.h"
extern ATSimulator g_sim;
void ATDiskInterface::Init(uint32 index, IATUIRenderer *renderer) { Init(index,renderer,g_sim); }
