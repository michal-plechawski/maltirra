// Host services for the original interactive debugger assembler.
#ifndef f_AT_ASSEMBLER_H
#define f_AT_ASSEMBLER_H
#include <vd2/system/function.h>
#include <vd2/system/vdtypes.h>
class IATDebuggerActiveCommand;
struct ATDebuggerAssemblerServices {
	// Callables are copied into the command. Name/data pointers are borrowed
	// for the duration of a callback; captures own or otherwise protect hosts.
	vdfunction<void(uint32 address,const char *name)> mpDefineSymbol;
	vdfunction<sint32(const char *name)> mpResolveSymbol;
	vdfunction<void(uint32 address,const void *data,uint32 length)> mpWriteMemory;
};
// The legacy entry binds its services in BeginCommand(IATDebugger*).
void ATCreateDebuggerCmdAssemble(uint32 address,IATDebuggerActiveCommand **command);
// Native/embedded hosts can bind the same implementation directly.
void ATCreateDebuggerCmdAssemble(uint32 address,const ATDebuggerAssemblerServices& services,IATDebuggerActiveCommand **command);
#endif
