// Test guest calls the real Atari OS SIOV entry through the production machine.
#ifndef f_ATTEST_SIOGUESTPORTABLEFIXTURE_H
#define f_ATTEST_SIOGUESTPORTABLEFIXTURE_H
#include <at/atcore/ksyms.h>
#include "simulatorportablefixture.h"
namespace ATSIOGuestTest {
inline bool GuestSIO(ATSimulatorTest::Machine& machine,uint8 device,uint8 command,uint8 mode,uint16 length,uint8 aux1=0,uint8 aux2=0) {
	auto& sim=*machine.sim; sim.Suspend(); sim.SetSIOPatchEnabled(false);
	const std::array<uint8,12> dcb {device,1,command,mode,0,0x40,2,0,uint8(length),uint8(length>>8),aux1,aux2};
	for(size_t i=0;i<dcb.size();++i) sim.DebugGlobalWriteByte(ATKernelSymbols::DDEVIC+uint32(i),dcb[i]);
	const uint16 entry=ATKernelSymbols::SIOV;
	const uint8 code[] {0x20,uint8(entry),uint8(entry>>8),0x98,0x8d,0x01,0x70,0xa9,0xa5,0x8d,0x00,0x70,0x4c,0x0c,0x20};
	for(size_t i=0;i<sizeof code;++i) sim.DebugGlobalWriteByte(0x2000+uint32(i),code[i]);
	sim.DebugGlobalWriteByte(0x7000,0); sim.DebugGlobalWriteByte(0x7001,0); sim.DebugGlobalWriteByte(ATKernelSymbols::BRKKEY,0xff);
	sim.GetCPU().SetS(0xfd); sim.GetCPU().SetP(0x20); sim.GetCPU().SetPC(0x2000); sim.Resume();
	for(unsigned i=0;i<240 && sim.DebugReadByte(0x7000)!=0xa5;++i) if(!machine.Frames(1)) { sim.Suspend(); return false; }
	sim.Suspend(); return sim.DebugReadByte(0x7000)==0xa5 && sim.DebugReadByte(0x7001)==1;
}
}
#endif
