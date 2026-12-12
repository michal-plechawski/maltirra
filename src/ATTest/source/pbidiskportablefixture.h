// Real PBI manager/device and firmware around the production CPU, CIO and SIO.
#ifndef f_ATTEST_PBIDISKPORTABLEFIXTURE_H
#define f_ATTEST_PBIDISKPORTABLEFIXTURE_H
#include <pbidisk.h>
#include <pbi.h>
#include "cioportablefixture.h"
#include "devicemanagerportablefixture.h"
#include "siomanagerportablefixture.h"
extern const ATDeviceDefinition g_ATDeviceDefPBIDisk;
namespace PBIDiskPortable {
struct Mount {
	Mount(ATMemoryManager& memory,ATIRQController& irq,IATDeviceCIOManager *cio=nullptr,IATDeviceSIOManager *sio=nullptr) : mem(memory) {
		pbi.Init(&memory,&irq); manager.Init(); if(cio) manager.RegisterService<IATDeviceCIOManager>(cio);
		manager.AddInitCallback([&memory,sio,this](IATDevice& d) {
			static_cast<IATDeviceMemMap *>(d.AsInterface(IATDeviceMemMap::kTypeID))->InitMemMap(&memory);
			static_cast<IATDevicePBIConnection *>(d.AsInterface(IATDevicePBIConnection::kTypeID))->InitPBI(&pbi);
			static_cast<IATDeviceSIO *>(d.AsInterface(IATDeviceSIO::kTypeID))->InitSIO(sio);
		});
		device=static_cast<ATPBIDiskEmulator *>(manager.AddDevice(&g_ATDeviceDefPBIDisk,{}));
	}
	~Mount() { Stop(); pbi.Shutdown(); }
	void Stop() { if(!stopped) { manager.RemoveAllDevices(true); stopped=true; } }
	void Select(uint8 mask=0x80) { mem.WriteByte(0xD1FF,mask); }
	DeviceManagerPortable::Registry registry; ATMemoryManager& mem; ATPBIManager pbi; ATDeviceManager manager;
	vdrefptr<ATPBIDiskEmulator> device; bool stopped=false;
};
struct CioMachine {
	CioMachine() : mount(cio.h.mMemory,cio.h.mIRQ,&cio.Manager()) { cio.hook->SetPBIHookEnabled(true); cio.Establish(); mount.Select(); }
	CIOPortable::Device& Add() { auto& d=cio.Add(); cio.Establish(); return d; }
	void OpenArgs(const char *path="H:TEST") {
		for(unsigned i=0;path[i];++i) cio.Mem(uint16(0x5000+i),uint8(path[i])); cio.Mem(uint16(0x5000+std::strlen(path)),0x9B);
		cio.Word(ATKernelSymbols::ICBALZ,0x5000); cio.Mem(ATKernelSymbols::ICDNOZ,1); cio.Mem(ATKernelSymbols::ICAX1Z,12); cio.Mem(ATKernelSymbols::ICAX2Z,0);
		cio.h.mCPU.SetX(0x10); cio.h.mCPU.SetS(0xFD); cio.h.mCPU.SetP(0x20);
	}
	void Command(unsigned i) { cio.Mem(uint16(0xDCE0+i),0xA6); }
	uint16 Entry(unsigned i) { return uint16(cio.Word(uint16(0xD80D+2*i))+1); }
	bool Run(uint16 address,uint32 cycles=1000) {
		const uint8 code[]={0x20,uint8(address),uint8(address>>8),0x4C,3,0x20};
		for(unsigned i=0;i<sizeof code;++i) cio.Mem(uint16(0x2000+i),code[i]);
		cio.h.mCPU.SetPC(0x2000); cio.h.mCPU.SetS(0xFD);
		return cio.h.RunCycles(cycles) && cio.h.mCPU.GetPC()>=0x2003 && cio.h.mCPU.GetPC()<=0x2006 && cio.h.mCPU.GetS()==0xFD;
	}
	CIOPortable::Machine cio; Mount mount;
};
struct SioMachine {
	SioMachine() {
		irq.Init(&sio.mCPU); mount=std::make_unique<Mount>(sio.mMachine.mMemory,irq,nullptr,&sio.mManager);
		endpoint.InitSIO(&sio.mManager); sio.mManager.SetOtherSIOAccelEnabled(true); sio.mManager.SetSIOPatchEnabled(true); mount->Select();
	}
	~SioMachine() { endpoint.mInterface=nullptr; }
	void Request(bool write=false) {
		const uint8 dcb[]={0x71,1,0x52,uint8(write?0x80:0x40),0,0x40,1,0,4,0,1,0};
		for(unsigned i=0;i<sizeof dcb;++i) sio.Mem(uint16(ATKernelSymbols::DDEVIC+i),dcb[i]);
		sio.mCPU.SetP(0x20); sio.Mem(ATKernelSymbols::BRKKEY,0xFF);
	}
	bool Run(uint16 address,uint32 cycles=1000) {
		const uint8 code[]={0x20,uint8(address),uint8(address>>8),0x4C,3,0x20};
		for(unsigned i=0;i<sizeof code;++i) sio.Mem(uint16(0x2000+i),code[i]);
		sio.mCPU.SetPC(0x2000); sio.mCPU.SetS(0xFD);
		while(cycles--) { sio.mCPU.GetUnusedCycle(); if(sio.mCPU.Advance()) return false; sio.Tick(1); }
		return sio.mCPU.GetPC()>=0x2003 && sio.mCPU.GetPC()<=0x2006 && sio.mCPU.GetS()==0xFD;
	}
	SIOPortableFixture sio; ATIRQController irq; std::unique_ptr<Mount> mount; SIOTestDevice endpoint;
};
}
#endif
