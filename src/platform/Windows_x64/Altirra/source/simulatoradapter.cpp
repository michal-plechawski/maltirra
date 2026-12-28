// Bind the shared full machine to the existing Windows application services.
#include <stdafx.h>
#include "simulator.h"
#include "debugger.h"
#include "uirender.h"
#include "trace.h"
#include "uiaccessors.h"
#include "uiqueue.h"
#include <at/atui/uicommandmanager.h>

vdrefptr<IVDRefCount> ATCreateNativeTracer(ATTraceContext&, const ATNativeTraceSettings&);

void ATSimulator::Init() {
	ATSimulatorHostServices host;
	host.mpCreateUIRenderer = [] {
		vdrefptr<IATUIRenderer> renderer;
		ATCreateUIRenderer(~renderer);
		return renderer;
	};
	host.mpGetDebugger = [] { return ATGetDebugger(); };
	host.mpQueueUICommand = [](vdfunction<void()> step) { ATUIGetQueue().PushStep(step); };
	host.mpExecuteUICommand = [](const char *command, bool quiet) {
		ATUICommandOptions options; options.mbQuiet = quiet;
		ATUIExecuteCommandStringAndShowErrors(command, &options);
	};
	host.mpCreateNativeTracer = [](ATTraceContext& context, const ATNativeTraceSettings& settings) { return ATCreateNativeTracer(context, settings); };
	Init(host);
}
