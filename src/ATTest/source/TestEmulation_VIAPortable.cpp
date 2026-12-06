#include <array>
#include <memory>
#include <vector>
#include <vd2/system/refcount.h>
#include <at/attest/portabletest.h>
#include <at/atemulation/via.h>
#include <at/atcore/snapshot.h>
namespace {
	struct Machine {
		Machine() { scheduler.SetRate(VDFraction(1000000,1)); via.SetInterruptFn([this](bool v){irq=v;}); via.Init(&scheduler); }
		~Machine() { via.Shutdown(); }
		void Tick(unsigned n) { while(n--) ATSCHEDULER_ADVANCE(&scheduler); }
		ATScheduler scheduler; bool irq=false; ATVIA6522Emulator via;
	};
}
bool ATTestEmulationVIAPorts(ATPortableTestContext& context) {
	Machine f; for(unsigned d=0;d<256;d+=17) for(unsigned v=0;v<256;v+=13) {
		f.via.SetPortAInput(0xA6); f.via.SetPortBInput(0x37); f.via.WriteByte(3,uint8(d)); f.via.WriteByte(2,uint8(d)); f.via.WriteByte(1,uint8(v)); f.via.WriteByte(0,uint8(v));
		AT_PORTABLE_TEST_ASSERT(context, f.via.ReadByte(1)==uint8((0xA6&~d)|(v&d)) && f.via.ReadByte(0)==uint8((0x37&~d)|(v&d)));
		AT_PORTABLE_TEST_ASSERT(context, (f.via.GetOutput()&0xFFFF)==uint16((v|(~d&255))*0x101));
	} return true;
}
bool ATTestEmulationVIALatches(ATPortableTestContext& context) {
	Machine f; f.via.WriteByte(11,3); f.via.SetPortAInput(0xA6); f.via.SetPortBInput(0x37);
	f.via.SetCA1Input(false); f.via.SetCB1Input(false); f.via.SetCA1Input(true); f.via.SetCB1Input(true);
	f.via.SetPortAInput(0x69); f.via.SetPortBInput(0xC3);
	AT_PORTABLE_TEST_ASSERT(context, f.via.DebugReadByte(1)==0xA6 && f.via.DebugReadByte(0)==0x37);
	f.via.SetCA1Input(false); f.via.SetCB1Input(false);
	AT_PORTABLE_TEST_ASSERT(context, f.via.DebugReadByte(1)==0x69 && f.via.DebugReadByte(0)==0xC3);
	return true;
}
bool ATTestEmulationVIAEdges(ATPortableTestContext& context) {
	for(unsigned positive=0;positive<2;++positive) {
		Machine f; f.via.WriteByte(12,uint8(positive ? 0x11 : 0)); f.via.WriteByte(14,0x92);
		f.via.SetCA1Input(false); f.via.SetCB1Input(false);
		AT_PORTABLE_TEST_ASSERT(context, f.irq==!positive);
		if(positive) { f.via.SetCA1Input(true); f.via.SetCB1Input(true); }
		AT_PORTABLE_TEST_ASSERT(context, (f.via.DebugReadByte(13)&0x92)==0x92);
		f.via.ReadByte(1); AT_PORTABLE_TEST_ASSERT(context, f.irq); f.via.ReadByte(0); AT_PORTABLE_TEST_ASSERT(context, !f.irq);
	}
	// CB1 has its own polarity bit, independent of CA1.
	Machine f; f.via.WriteByte(12,0x10); f.via.SetCB1Input(false); AT_PORTABLE_TEST_ASSERT(context, !(f.via.DebugReadByte(13)&0x10));
	f.via.SetCB1Input(true); AT_PORTABLE_TEST_ASSERT(context, f.via.DebugReadByte(13)&0x10);
	return true;
}
bool ATTestEmulationVIASecondaryEdges(ATPortableTestContext& context) {
	for(unsigned channel=0;channel<2;++channel) for(unsigned mode=0;mode<4;++mode) {
		Machine f; const uint8 mask=channel ? 8 : 1; f.via.WriteByte(12,uint8(mode<<(channel ? 5 : 1))); f.via.WriteByte(14,uint8(0x80|mask));
		if(channel) { f.via.SetCB2Input(false); if(mode&2) f.via.SetCB2Input(true); }
		else { f.via.SetCA2Input(false); if(mode&2) f.via.SetCA2Input(true); }
		AT_PORTABLE_TEST_ASSERT(context, f.irq && (f.via.DebugReadByte(13)&mask));
		f.via.ReadByte(channel ? 0 : 1); AT_PORTABLE_TEST_ASSERT(context, f.irq==bool(mode&1));
		f.via.WriteByte(13,mask); AT_PORTABLE_TEST_ASSERT(context, !f.irq);
	} return true;
}
bool ATTestEmulationVIANoHandshake(ATPortableTestContext& context) {
	Machine f; f.via.WriteByte(3,0xFF); f.via.WriteByte(14,0x82); f.via.SetCA1Input(false); f.via.WriteByte(15,0xA6);
	AT_PORTABLE_TEST_ASSERT(context, f.irq && f.via.ReadByte(15)==0xA6 && f.irq && (f.via.GetOutput()&255)==0xA6);
	f.via.ReadByte(1); AT_PORTABLE_TEST_ASSERT(context, !f.irq); return true;
}
bool ATTestEmulationVIAHandshake(ATPortableTestContext& context) {
	for(unsigned channel=0;channel<2;++channel) for(bool pulse : {false,true}) {
		Machine f; const uint32 bit=channel ? kATVIAOutputBit_CB2 : kATVIAOutputBit_CA2;
		f.via.WriteByte(12,uint8((pulse ? 5 : 4)<<(channel ? 5 : 1))); f.via.WriteByte(channel ? 0 : 1,0x37); f.Tick(1);
		AT_PORTABLE_TEST_ASSERT(context, !(f.via.GetOutput()&bit));
		if(!pulse) { if(channel) f.via.SetCB1Input(false); else f.via.SetCA1Input(false); }
		f.Tick(1); AT_PORTABLE_TEST_ASSERT(context, f.via.GetOutput()&bit);
	}
	for(unsigned channel=0;channel<2;++channel) {
		Machine f; const uint32 bit=channel ? kATVIAOutputBit_CB2 : kATVIAOutputBit_CA2;
		f.via.WriteByte(12,uint8(4<<(channel ? 5 : 1)));
		if(channel) f.via.SetCB1Input(false); else f.via.SetCA1Input(false);
		f.via.WriteByte(channel ? 0 : 1,0x37); f.Tick(1);
		if(channel) f.via.SetCB1Input(true); else f.via.SetCA1Input(true);
		f.Tick(1); AT_PORTABLE_TEST_ASSERT(context, !(f.via.GetOutput()&bit));
		if(channel) f.via.SetCB1Input(false); else f.via.SetCA1Input(false);
		f.Tick(1); AT_PORTABLE_TEST_ASSERT(context, f.via.GetOutput()&bit);
	}
	return true;
}

bool ATTestEmulationVIAInterruptMask(ATPortableTestContext& context) {
	Machine f; f.via.SetCA1Input(false); f.via.SetCB1Input(false);
	AT_PORTABLE_TEST_ASSERT(context, f.via.DebugReadByte(13)==0x12 && f.via.ReadByte(13)==0x12 && f.via.ReadByte(14)==0x80);
	f.via.WriteByte(14,0x82); AT_PORTABLE_TEST_ASSERT(context, f.irq && f.via.DebugReadByte(13)==0x92 && f.via.ReadByte(14)==0x82);
	f.via.WriteByte(14,2); AT_PORTABLE_TEST_ASSERT(context, !f.irq && f.via.ReadByte(13)==0x12 && f.via.DebugReadByte(14)==0x80);
	f.via.WriteByte(14,0x90); f.via.WriteByte(13,0x10); AT_PORTABLE_TEST_ASSERT(context, !f.irq && f.via.ReadByte(13)==2);
	return true;
}
bool ATTestEmulationVIATimer1(ATPortableTestContext& context) {
	for(unsigned n : {0,1,7,255,256,65535}) {
		Machine f; f.via.WriteByte(14,0xC0); f.via.WriteByte(4,uint8(n)); f.via.WriteByte(5,uint8(n>>8));
		if(n) { f.Tick(n); AT_PORTABLE_TEST_ASSERT(context, !f.irq); }
		f.Tick(2); AT_PORTABLE_TEST_ASSERT(context, f.irq && (f.via.DebugReadByte(13)&0x40));
		f.via.ReadByte(4); AT_PORTABLE_TEST_ASSERT(context, !f.irq); f.Tick(131080); AT_PORTABLE_TEST_ASSERT(context, !f.irq);
	} return true;
}
bool ATTestEmulationVIATimer1FreeRun(ATPortableTestContext& context) {
	Machine f; f.via.WriteByte(2,0x80); f.via.WriteByte(11,0xC0); f.via.WriteByte(14,0xC0); f.via.WriteByte(4,4); f.via.WriteByte(5,0);
	AT_PORTABLE_TEST_ASSERT(context, !(f.via.GetOutput()&0x8000)); f.Tick(5);
	AT_PORTABLE_TEST_ASSERT(context, f.irq); f.via.ReadByte(4); const auto output=f.via.GetOutput();
	f.Tick(5); AT_PORTABLE_TEST_ASSERT(context, !f.irq); f.Tick(1);
	AT_PORTABLE_TEST_ASSERT(context, f.irq && ((output^f.via.GetOutput())&0x8000));
	f.via.WriteByte(2,0); AT_PORTABLE_TEST_ASSERT(context, f.via.GetOutput()&0x8000);
	return true;
}
bool ATTestEmulationVIAResetShutdown(ATPortableTestContext& context) {
	Machine f; f.via.WriteByte(14,0xC0); f.via.WriteByte(4,5); f.via.WriteByte(5,0); f.via.WriteByte(12,0x88); f.via.ReadByte(1); f.via.Reset(); f.Tick(100);
	AT_PORTABLE_TEST_ASSERT(context, !f.irq && !f.via.ReadByte(13) && f.via.GetOutput()==0x3FFFF);
	f.via.WriteByte(4,5); f.via.WriteByte(5,0); f.via.Shutdown(); f.via.Shutdown(); f.Tick(100); AT_PORTABLE_TEST_ASSERT(context, !f.irq); return true;
}
bool ATTestEmulationVIASnapshot(ATPortableTestContext& context) {
	Machine f; f.via.SetPortAInput(0xA6); f.via.WriteByte(11,1); f.via.WriteByte(14,0x82); f.via.SetCA1Input(false); auto state=f.via.SaveState();
	f.via.ReadByte(1); f.via.SetPortAInput(0x37); f.via.LoadState(state);
	AT_PORTABLE_TEST_ASSERT(context, f.irq && f.via.ReadByte(1)==0xA6 && !f.irq); f.via.LoadState(nullptr); AT_PORTABLE_TEST_ASSERT(context, !f.irq && f.via.ReadByte(1)==0x37);
	return true;
}

bool ATTestEmulationVIATimerSnapshot(ATPortableTestContext& context) {
	for(unsigned count : {0,1,4,255}) for(unsigned phase=0;phase<8;++phase) {
		Machine a,b; a.via.WriteByte(2,0x80); a.via.WriteByte(11,0xC0); a.via.WriteByte(14,0xC0); a.via.WriteByte(4,uint8(count)); a.via.WriteByte(5,0); a.Tick(phase);
		auto saved=a.via.SaveState(); b.Tick(1234); b.via.LoadState(saved);
		for(unsigned step=0;step<40;++step) {
			AT_PORTABLE_TEST_ASSERT(context, a.irq==b.irq && a.via.GetOutput()==b.via.GetOutput() && a.via.DebugReadByte(4)==b.via.DebugReadByte(4) && a.via.DebugReadByte(5)==b.via.DebugReadByte(5) && a.via.DebugReadByte(13)==b.via.DebugReadByte(13));
			if(a.irq) { a.via.ReadByte(4); b.via.ReadByte(4); }
			a.Tick(1); b.Tick(1);
		}
	}
	return true;
}
