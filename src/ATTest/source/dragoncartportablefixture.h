// Test-only hosts using production memory, scheduler, sockets and device manager.
#ifndef f_ATTEST_DRAGONCARTPORTABLEFIXTURE_H
#define f_ATTEST_DRAGONCARTPORTABLEFIXTURE_H
#include <dragoncart.h>
#include <memorymanager.h>
#include <devicemanager.h>
#include <at/atcore/asyncdispatcherimpl.h>
#include <at/atcore/consoleoutput.h>
#include <at/atcore/propertyset.h>
#include <at/atcore/scheduler.h>
#include <at/atnetworksockets/nativesockets.h>
#include <at/atnetwork/ethernetframe.h>
#include <at/attest/portabletest.h>
#include <vd2/system/error.h>
#include <vd2/system/filesys.h>
#include <vd2/system/thread.h>
#include <vd2/system/time.h>
#include <algorithm>
#include <memory>
#include <string>
#include <vector>
#include "cs8900aportablefixture.h"
extern const ATDeviceDefinition g_ATDeviceDefDragonCart;

namespace ATDragonCartTest {
using Frame=ATCS8900ATest::Frame;
struct SocketScope {
	SocketScope() { if(!ATSocketInit()) throw MyError("Cannot initialize native test sockets."); }
	~SocketScope() { ATSocketShutdown(); }
};
struct Status final : ATConsoleOutput { std::string text; void WriteLine(const char *s) override { text+=s; text+='\n'; } };
struct Sandbox {
	VDStringW path;
	std::vector<VDStringW> files;
	Sandbox() {
		static uint32 sequence=0; VDStringW name;
		name.sprintf(L"altirra-dragoncart-%u-%llu-%u",unsigned(VDGetCurrentProcessId()),static_cast<unsigned long long>(VDGetCurrentTick64()),++sequence);
		path=VDGetFullPath(name.c_str()); VDCreateDirectory(path.c_str());
	}
	~Sandbox() { for(const auto& p:files) VDRemoveFile(p.c_str()); try { VDRemoveDirectory(path.c_str()); } catch(...) {} }
	VDStringW File(const wchar_t *name) { auto p=VDMakePath(path.c_str(),name); files.push_back(p); return p; }
	std::vector<uint8> Read(const VDStringW& p) { VDFile file(p.c_str(),nsVDFile::kRead|nsVDFile::kOpenExisting); std::vector<uint8> bytes(size_t(file.size())); if(!bytes.empty()) file.read(bytes.data(),uint32(bytes.size())); return bytes; }
};
struct Fixture {
	SocketScope sockets;
	VDSignal signal;
	ATAsyncDispatcher dispatcher;
	std::vector<uint8> ram=std::vector<uint8>(65536,0xea);
	ATMemoryManager memory;
	ATScheduler scheduler;
	ATDragonCartSettings settings;
	ATDragonCartEmulator cart;
	ATMemoryLayer *base=nullptr;
	explicit Fixture(ATDragonCartSettings::AccessMode mode=ATDragonCartSettings::kAccessMode_None) {
		dispatcher.SetWakeCallback([this] { signal.signal(); }); memory.Init();
		base=memory.CreateLayer(kATMemoryPri_BaseRAM,ram.data(),0,0x100,false); memory.EnableLayer(base,true);
		settings.SetDefault(); settings.mAccessMode=mode; cart.Init(&memory,&scheduler,&dispatcher,settings);
	}
	~Fixture() { cart.Shutdown(); dispatcher.RunCallbacks(); memory.DeleteLayer(base); }
	bool Advance(uint32 ticks) {
		while(ticks) { const uint32 step=std::min(ticks,ATSCHEDULER_GETTIMETONEXT(&scheduler)); if(!step) return false; ATSCHEDULER_ADVANCE_N(&scheduler,step); ticks-=step; }
		return true;
	}
	void Reconfigure(const ATDragonCartSettings& s) { cart.Shutdown(); settings=s; cart.Init(&memory,&scheduler,&dispatcher,settings); }
	void W(uint8 port,uint8 value) { memory.WriteByte(0xd500+port,value); }
	uint8 R(uint8 port) { return memory.ReadByte(0xd500+port); }
	uint8 D(uint8 port) { return memory.DebugReadByte(0xd500+port); }
	void Select(uint16 page) { W(10,uint8(page)); W(11,uint8(page>>8)); }
	uint8 Peek(uint16 page) { Select(page); return D(12); }
	void Write(uint16 page,uint8 value) { Select(page); W(12,value); }
	void MAC(const ATEthernetAddr& addr) { for(unsigned i=0;i<6;++i) Write(uint16(0x158+i),addr.mAddr[i]); }
	bool Pending() { return (Peek(0x125)&1)!=0; }
	void Send(const std::vector<uint8>& bytes) { W(4,0); W(5,0); W(6,uint8(bytes.size())); W(7,uint8(bytes.size()>>8)); for(size_t i=0;i<bytes.size();++i) W(uint8(i&3),bytes[i]); }
	uint16 Header() { const uint8 hi=R(1); return uint16(R(0) | uint16(hi)<<8); }
	std::vector<uint8> TakeFrame() {
		Header(); const unsigned length=Header(); if(length>0x5fc) return {};
		std::vector<uint8> result; for(unsigned i=0;i<length;i+=2) { result.push_back(R(0)); const uint8 hi=R(1); if(i+1<length) result.push_back(hi); } return result;
	}
	template<typename P> bool Wait(P&& predicate,uint32 timeout=5000) {
		const uint32 deadline=VDGetCurrentTick()+timeout;
		for(;;) { ATPortableTestPumpMessages(); dispatcher.RunCallbacks(); if(!Advance(100)) return false; if(predicate()) return true; const uint32 now=VDGetCurrentTick(); if(sint32(deadline-now)<=0) return false; signal.tryWait(std::min<uint32>(deadline-now,10)); }
	}
};
struct DeviceFixture : Fixture {
	ATDeviceManager manager;
	DeviceFixture() {
		cart.Shutdown(); manager.Init(); manager.RegisterService<IATAsyncDispatcher>(&dispatcher); manager.AddDeviceDefinition(&g_ATDeviceDefDragonCart);
		manager.AddInitCallback([this](IATDevice& d) { if(auto *p=vdpoly_cast<IATDeviceMemMap *>(&d)) p->InitMemMap(&memory); if(auto *p=vdpoly_cast<IATDeviceScheduling *>(&d)) p->InitScheduling(&scheduler,&scheduler); });
	}
	~DeviceFixture() { manager.RemoveAllDevices(true); }
	IATDevice *Add() { ATPropertySet p; p.SetString("access",L"none"); return manager.AddDevice("dragoncart",p); }
};
}
#endif
