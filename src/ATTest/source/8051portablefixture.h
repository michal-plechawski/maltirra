#ifndef f_ATTEST_8051PORTABLEFIXTURE_H
#define f_ATTEST_8051PORTABLEFIXTURE_H
#include <algorithm>
#include <array>
#include <cstdio>
#include <memory>
#include <vector>
#include <at/attest/portabletest.h>
#include <at/atcpu/co8051.h>
#include <at/atcpu/execstate.h>
namespace MCS51Portable {
	using Bytes=std::vector<uint8>;
	inline uint8 Parity(uint8 v) { unsigned ones=0; for(unsigned bit=0;bit<8;++bit) ones+=(v>>bit)&1; return uint8(ones&1); }
	struct Machine {
		Machine() { cpu.SetProgramROM(rom.data()); cpu.SetT0ReadHandler([this] { return t0; }); cpu.SetT1ReadHandler([this] { return t1; }); cpu.SetPortReadHandler([this](uint8 port,uint8 out) { return out & pins[port]; }); cpu.SetXRAMReadHandler([](uint16 a) { return External(a); }); cpu.SetXRAMWriteHandler([this](uint16 a,uint8 v) { writes.emplace_back(a,v); }); cpu.ColdReset(); }
		static uint8 External(uint16 a) { return uint8((a*29)^(a>>8)^0x69); }
		ATCPUExecState State() const { ATCPUExecState s {}; cpu.GetExecState(s); return s; }
		void Run(unsigned n) { cpu.AddCycles(n); cpu.Run(); }
		void PC(uint16 pc) { auto s=State(); s.m8051.mPC=pc; cpu.SetExecState(s); }
		void Put(uint16 pc,const Bytes& bytes) { for(uint8 v:bytes) rom[pc++]=v; }
		void Program(const Bytes& bytes,uint16 pc=0x100) { Put(pc,bytes); PC(pc); }
		void WriteSFR(uint8 addr,uint8 v) { Program({0x75,addr,v}); Run(2); }
		uint8 ReadSFR(uint8 addr) { Program({0xE5,addr}); Run(1); return State().m8051.mA; }
		void Nops(unsigned cycles) { Program(Bytes(cycles+4,0)); Run(cycles); }
		std::array<uint8,65536> rom {}; ATCoProc8051 cpu; bool t0=true,t1=true; std::array<uint8,4> pins {255,255,255,255}; std::vector<std::pair<uint16,uint8>> writes;
	};
	// Intel classic 12-clock machine-cycle timings and byte lengths, independent of the decoder.
	inline constexpr uint8 Cycles[256]={
		1,2,2,1,1,1,1,1,1,1,1,1,1,1,1,1, 2,2,2,1,1,1,1,1,1,1,1,1,1,1,1,1,
		2,2,2,1,1,1,1,1,1,1,1,1,1,1,1,1, 2,2,2,1,1,1,1,1,1,1,1,1,1,1,1,1,
		2,2,1,2,1,1,1,1,1,1,1,1,1,1,1,1, 2,2,1,2,1,1,1,1,1,1,1,1,1,1,1,1,
		2,2,1,2,1,1,1,1,1,1,1,1,1,1,1,1, 2,2,2,2,1,2,1,1,1,1,1,1,1,1,1,1,
		2,2,2,2,4,2,2,2,2,2,2,2,2,2,2,2, 2,2,2,2,1,1,1,1,1,1,1,1,1,1,1,1,
		2,2,2,2,4,1,2,2,2,2,2,2,2,2,2,2, 2,2,1,1,2,2,2,2,2,2,2,2,2,2,2,2,
		2,2,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 2,2,1,1,1,2,1,1,2,2,2,2,2,2,2,2,
		2,2,2,2,1,1,1,1,1,1,1,1,1,1,1,1, 2,2,2,2,1,1,1,1,1,1,1,1,1,1,1,1
	};
	inline constexpr uint8 Lengths[256]={
		1,2,3,1,1,2,1,1,1,1,1,1,1,1,1,1, 3,2,3,1,1,2,1,1,1,1,1,1,1,1,1,1,
		3,2,1,1,2,2,1,1,1,1,1,1,1,1,1,1, 3,2,1,1,2,2,1,1,1,1,1,1,1,1,1,1,
		2,2,2,3,2,2,1,1,1,1,1,1,1,1,1,1, 2,2,2,3,2,2,1,1,1,1,1,1,1,1,1,1,
		2,2,2,3,2,2,1,1,1,1,1,1,1,1,1,1, 2,2,2,1,2,3,2,2,2,2,2,2,2,2,2,2,
		2,2,2,1,1,3,2,2,2,2,2,2,2,2,2,2, 3,2,2,1,2,2,1,1,1,1,1,1,1,1,1,1,
		2,2,2,1,1,1,2,2,2,2,2,2,2,2,2,2, 2,2,2,1,3,3,3,3,3,3,3,3,3,3,3,3,
		2,2,2,1,1,2,1,1,1,1,1,1,1,1,1,1, 2,2,2,1,1,3,1,1,2,2,2,2,2,2,2,2,
		1,2,1,1,1,2,1,1,1,1,1,1,1,1,1,1, 1,2,1,1,1,2,1,1,1,1,1,1,1,1,1,1
	};
}
#endif
