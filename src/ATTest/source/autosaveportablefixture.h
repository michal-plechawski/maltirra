// Actual CPU, memory, ANTIC/GTIA, events and component snapshots; deterministic
// host clocks. This is a component machine, not the complete ATSimulator.
#ifndef f_ATTEST_AUTOSAVEPORTABLEFIXTURE_H
#define f_ATTEST_AUTOSAVEPORTABLEFIXTURE_H
#include <algorithm>
#include <array>
#include <memory>
#include <vector>
#include <at/attest/portabletest.h>
#include <at/atcore/serialization.h>
#include <vd2/system/error.h>
#include <autosavemanager.h>
#include <savestatetypes.h>
#include "anticportablefixture.h"
#include "maincpuportablefixture.h"

namespace AutoSavePortable {
struct State final : ATSnapExchangeObject<State, "ATTestAutoSaveState"> {
	template<ATExchanger T> void Exchange(T& ex) {
		ex.Transfer("cpu", &cpu); ex.Transfer("antic", &antic); ex.Transfer("gtia", &gtia);
		ex.Transfer("ram", &ram); ex.Transfer("real", &real); ex.Transfer("simulated", &simulated);
		ex.Transfer("cold_id", &coldId); ex.Transfer("sequence", &sequence);
	}
	vdrefptr<IATObjectState> cpu, antic, gtia;
	vdrefptr<ATSaveStateMemoryBuffer> ram;
	double real=0, simulated=0;
	uint32 coldId=0, sequence=0;
};

struct Fixture {
	Fixture(bool pal=false) : core(std::make_unique<MainCPUPortableFixture>()), video(std::make_unique<ANTICPortableFixture>()), is50Hz(pal) {
		video->mAntic.SetPALMode(pal);
		core->Load(0x2000, {0xEA,0x4C,0,0x20}); core->Load(0x2400,{0x40});
		core->mRAM[0xFFFA]=0; core->mRAM[0xFFFB]=0x24;
		manager=ATCreateAutoSaveManager(Connections());
		video->mEventManager.NotifyEvent(kATSimEvent_ColdReset);
	}
	~Fixture() { manager=nullptr; }
	ATAutoSaveConnections Connections() {
		ATAutoSaveConnections c {core->mCPU,video->mAntic,video->mEventManager};
		c.mpIsVideo50Hz=[this] { return is50Hz; };
		c.mpIsInDiskTransfer=[this] { return inDiskTransfer; };
		c.mpCreateSnapshot=[this](IATSerializable **state,IATSerializable **info) { Capture(state,info); };
		c.mpApplySnapshot=[this](const IATSerializable& state) { Apply(state); };
		c.mpRealSecondsSinceColdReset=[this] { return real; };
		c.mpSimulatedSecondsSinceColdReset=[this] { return simulated; };
		c.mpGetColdStartId=[this] { return coldId; };
		c.mpGetCurrentDate=[this] { return date; };
		return c;
	}
	void Frames(uint32 count) {
		while (count--) {
			const uint32 before=video->mAntic.GetRawFrameCounter();
			uint32 limit=312*114+1;
			while (video->mAntic.GetRawFrameCounter()==before && limit--) video->Tick();
			if (video->mAntic.GetRawFrameCounter()==before) throw MyError("ANTIC did not finish its frame.");
			video->mCallbacks.clear(); video->mBusReads.clear();
		}
	}
	void VBlank() { video->mEventManager.NotifyEvent(kATSimEvent_VBLANK); }
	void CaptureNext() {
		date.mTicks+=10000000; real+=1; simulated+=1;
		Frames(is50Hz ? 49 : 59); VBlank();
	}
	bool NMI(uint32 line=248) {
		if (!video->RunToBeam(line,0)) return false;
		core->mCPU.AssertNMI();
		return core->RunCycles(32);
	}
	vdvector<vdrefptr<IATAutoSaveView>> Views() {
		vdvector<vdrefptr<IATAutoSaveView>> v; manager->GetRewindStates(v); return v;
	}
	std::vector<uint32> Sequences() {
		std::vector<uint32> v; for (const auto& entry:Views()) v.push_back(entry->GetColdStartId()); return v;
	}
	void Capture(IATSerializable **out,IATSerializable **outInfo) {
		++captures;
		if (onCapture) onCapture();
		if (failCapture) throw MyError("Intentional snapshot failure.");
		vdrefptr<State> s(new State);
		core->mCPU.SaveState(~s->cpu); video->mAntic.SaveState(~s->antic); video->mGTIA.SaveState(~s->gtia);
		s->ram=new ATSaveStateMemoryBuffer;
		s->ram->GetWriteBuffer().assign(core->mRAM.begin(),core->mRAM.begin()+65536);
		s->real=real; s->simulated=simulated; s->coldId=coldId; s->sequence=captures;
		vdrefptr<ATSaveStateInfo> info(new ATSaveStateInfo);
		info->mColdStartId=coldId; info->mSimRunTimeSeconds=simulated;
		info->mImage.init(2,1,nsVDPixmap::kPixFormat_XRGB8888);
		static_cast<uint32 *>(info->mImage.data)[0]=0x00123456;
		static_cast<uint32 *>(info->mImage.data)[1]=0x00ABCDEF;
		info->mImagePAR=par; info->mImageX1=8.5f; info->mImageY1=9.25f; info->mImageX2=376; info->mImageY2=248;
		if (invalidInfo==1) info=nullptr;
		if (invalidInfo==2) { *outInfo=s; (*outInfo)->AddRef(); } else { *outInfo=info.release(); }
		if (!missingState) *out=s.release();
	}
	void Apply(const IATSerializable& root) {
		if (onApply) onApply();
		if (failApply) throw MyError("Intentional apply failure.");
		const auto& s=atser_cast<const State&>(root);
		const auto& bytes=s.ram->GetReadBuffer(); std::copy(bytes.begin(),bytes.end(),core->mRAM.begin());
		core->mCPU.LoadState(s.cpu); video->mAntic.LoadState(s.antic); video->mGTIA.LoadState(s.gtia);
		video->mGTIA.PostLoadState(); real=s.real; simulated=s.simulated; coldId=s.coldId;
		applied.push_back(s.sequence);
	}
	std::unique_ptr<MainCPUPortableFixture> core;
	std::unique_ptr<ANTICPortableFixture> video;
	vdrefptr<IATAutoSaveManager> manager;
	VDDate date {1230000000};
	double real=0,simulated=0;
	uint32 coldId=0x12345678, captures=0;
	std::vector<uint32> applied;
	vdfunction<void()> onCapture,onApply;
	bool is50Hz=false,inDiskTransfer=false,failCapture=false,failApply=false,missingState=false;
	int invalidInfo=0;
	float par=1.5f;
};
}
#endif
