// Bind the shared full machine to the existing Windows application services.
#include <stdafx.h>
#include "simulator.h"
#include "debugger.h"
#include "uirender.h"
#include "trace.h"

vdrefptr<IVDRefCount> ATCreateNativeTracer(ATTraceContext&, const ATNativeTraceSettings&);

void ATSimulator::Init() {
	ATSimulatorHostServices host;
	host.mpCreateUIRenderer = [] {
		vdrefptr<IATUIRenderer> renderer;
		ATCreateUIRenderer(~renderer);
		return renderer;
	};
	host.mpGetDebugger = [] { return ATGetDebugger(); };
	host.mpCreateNativeTracer = [](ATTraceContext& context, const ATNativeTraceSettings& settings) { return ATCreateNativeTracer(context, settings); };
	Init(host);
}
