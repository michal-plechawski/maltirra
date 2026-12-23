// Production main CPU and memory bus; record the host's global-memory boundary.
#ifndef f_ATTEST_DEBUGTARGETPORTABLEFIXTURE_H
#define f_ATTEST_DEBUGTARGETPORTABLEFIXTURE_H
#include <algorithm>
#include <array>
#include <cstring>
#include <memory>
#include <vector>
#include <vd2/system/vdtypes.h>
#include <at/atcore/address.h>
#include <at/atcpu/execstate.h>
#include <vd2/system/error.h>
#include <debugtarget.h>
#include "maincpuportablefixture.h"
namespace DebugTargetPortable {
struct Fixture {
	Fixture() : core(std::make_unique<MainCPUPortableFixture>()) {
		target=std::make_unique<ATDebuggerDefaultTarget>(core->mCPU,core->mMemory,core->mFastScheduler,
			[this](uint32 a) { reads.push_back(a); return core->mMemory.DebugExtReadByte(uint16(a),uint8(a>>16)); },
			[this](uint32 a,uint8 v) { writes.push_back({a,v}); core->mMemory.ExtWriteByte(uint16(a),uint8(a>>16),v); });
	}
	~Fixture() { target.reset(); if (io) core->mMemory.DeleteLayer(io); }
	void InstallIO() {
		ATMemoryHandlerTable h {}; h.mpThis=this;
		h.mpDebugReadHandler=[](void *p,uint32)->sint32 { return static_cast<Fixture *>(p)->value; };
		h.mpReadHandler=[](void *p,uint32)->sint32 { auto& f=*static_cast<Fixture *>(p); ++f.ioReads; return f.value++; };
		h.mpWriteHandler=[](void *p,uint32,uint8 v) { auto& f=*static_cast<Fixture *>(p); ++f.ioWrites; f.value=v; return true; };
		io=core->mMemory.CreateLayer(kATMemoryPri_PBI,h,0xD2,1); core->mMemory.EnableLayer(io,true);
	}
	ATCPUExecState State() { ATCPUExecState s {}; target->GetExecState(s); return s; }
	std::unique_ptr<MainCPUPortableFixture> core;
	std::vector<uint32> reads;
	struct Write { uint32 address; uint8 value; };
	std::vector<Write> writes;
	ATMemoryLayer *io=nullptr;
	uint8 value=0x37; unsigned ioReads=0,ioWrites=0;
	std::unique_ptr<ATDebuggerDefaultTarget> target;
};
inline ATCPUExecState NativeState() {
	ATCPUExecState s {}; auto& r=s.m6502;
	r.mPC=0x5678; r.mA=0x37; r.mX=0x59; r.mY=0xA6; r.mS=0xD3; r.mP=0xC4;
	r.mAH=0x75; r.mXH=0x18; r.mYH=0x90; r.mSH=0x2C; r.mB=0x4A; r.mK=0x12; r.mDP=0xBEEF;
	r.mbEmulationFlag=false; return s;
}
inline bool Same(const ATCPUExecState6502& a,const ATCPUExecState6502& b) {
	return a.mPC==b.mPC && a.mA==b.mA && a.mX==b.mX && a.mY==b.mY && a.mS==b.mS && a.mP==b.mP && a.mAH==b.mAH && a.mXH==b.mXH && a.mYH==b.mYH && a.mSH==b.mSH && a.mB==b.mB && a.mK==b.mK && a.mDP==b.mDP && a.mbEmulationFlag==b.mbEmulationFlag;
}
}
#endif
