#include <at/attest/portabletest.h>
#include "soundboardportablefixture.h"
using namespace SoundBoardPortable;

bool ATTestAltirraSoundBoardIRQBoundary(ATPortableTestContext& context) {
	for (bool globalFirst:{false,true}) {
		Machine f(200); if(globalFirst) f.Write(0x15,0x40); f.Voice(0,0,2,0,0x8000,0,0,0x41); if(!globalFirst) f.Write(0x15,0x40);
		f.Run(23); AT_PORTABLE_TEST_ASSERT(context,!f.target.level && !(f.Debug(15)&0x80)); f.Run(1);
		AT_PORTABLE_TEST_ASSERT(context,f.target.level && (f.Debug(15)&0x80) && (f.Debug(0x15)&0x80));
	} return true;
}
bool ATTestAltirraSoundBoardIRQAcknowledge(ATPortableTestContext& context) {
	Machine f(200); f.Write(0x15,0x40); f.Voice(0,0,2,0,0x8000,0,0,0x41); f.Run(24); AT_PORTABLE_TEST_ASSERT(context,f.target.level);
	f.Write(15,0x40); AT_PORTABLE_TEST_ASSERT(context,!f.target.level && !(f.Debug(15)&0x80)); f.Write(15,0x41); f.Run(23); AT_PORTABLE_TEST_ASSERT(context,!f.target.level); f.Run(1); AT_PORTABLE_TEST_ASSERT(context,f.target.level); return true;
}
bool ATTestAltirraSoundBoardIRQSticky(ATPortableTestContext& context) {
	Machine f(200); f.Write(0x15,0x40); f.Voice(0,0,2,0,0x8000,0,0,0x41); f.Run(24); f.Word(3,500); f.Word(7,1);
	AT_PORTABLE_TEST_ASSERT(context,f.target.level && (f.Debug(15)&0x80)); f.Write(15,0); AT_PORTABLE_TEST_ASSERT(context,!f.target.level); return true;
}
bool ATTestAltirraSoundBoardIRQChannelRates(ATPortableTestContext& context) {
	for(uint8 n:{uint8(1),uint8(8),uint8(9),uint8(16),uint8(17),uint8(32)}) {
		Machine f(200); f.Count(n); f.Write(0x15,0x40); f.Voice(0,0,2,0,0x8000,0,0,0x41); const uint32 deadline=n*(n>16 ? 1 : n>8 ? 2 : 4);
		f.Run(deadline-1); AT_PORTABLE_TEST_ASSERT(context,!f.target.level); f.Run(1); AT_PORTABLE_TEST_ASSERT(context,f.target.level);
	} return true;
}
bool ATTestAltirraSoundBoardIRQDoubleLength(ATPortableTestContext& context) {
	Machine f(200); f.Write(0x15,0x40); f.Voice(0,0,2,0,0x8000,0,0,0x49); f.Run(47); AT_PORTABLE_TEST_ASSERT(context,!f.target.level); f.Run(1); AT_PORTABLE_TEST_ASSERT(context,f.target.level); return true;
}
bool ATTestAltirraSoundBoardIRQOffset(ATPortableTestContext& context) {
	Machine f(200); f.Write(0x15,0x40); f.Voice(0,0,4,0,0x8000,0,0,0); f.Word(13,2); f.Write(15,0x48); f.Write(15,0x49); f.Run(47); AT_PORTABLE_TEST_ASSERT(context,!f.target.level); f.Run(1); AT_PORTABLE_TEST_ASSERT(context,f.target.level); return true;
}
bool ATTestAltirraSoundBoardIRQRetime(ATPortableTestContext& context) {
	for(bool slower:{false,true}) {
		Machine f(200); f.Write(0x15,0x40); f.Voice(0,0,2,0,slower ? 0x8000 : 0x4000,0,0,0x41); f.Run(6); f.Word(7,slower ? 0x4000 : 0x8000); const uint32 remaining=slower ? 36 : 24;
		f.Run(remaining-1); AT_PORTABLE_TEST_ASSERT(context,!f.target.level); f.Run(1); AT_PORTABLE_TEST_ASSERT(context,f.target.level);
	} return true;
}
bool ATTestAltirraSoundBoardIRQInactive(ATPortableTestContext& context) {
	Machine f(200); f.Count(8); f.Write(0x15,0x40); f.Voice(7,0,2,0,0x8000,0,0,0x41); f.Count(1); f.Run(100); AT_PORTABLE_TEST_ASSERT(context,!f.target.level && !(f.Debug(15)&0x80)); return true;
}
bool ATTestAltirraSoundBoardIRQReset(ATPortableTestContext& context) {
	for(bool cold:{false,true}) {
		Machine f(200); f.Write(0x15,0x40); f.Voice(0,0,2,0,0x8000,0,0,0x41); f.Run(24); AT_PORTABLE_TEST_ASSERT(context,f.target.level);
		if(cold) f.device->ColdReset(); else f.device->WarmReset(); f.Run(100); AT_PORTABLE_TEST_ASSERT(context,!f.target.level && f.Debug(15)==0 && f.Debug(0x15)==0);
	} return true;
}
bool ATTestAltirraSoundBoardIRQCoreChange(ATPortableTestContext& context) {
	Machine f(200); f.Write(0x15,0x40); f.Voice(0,0,2,0,0x8000,0,0,0x41); f.Version(120); f.Run(100); AT_PORTABLE_TEST_ASSERT(context,!f.target.level); return true;
}
bool ATTestAltirraSoundBoardIRQOwnership(ATPortableTestContext& context) {
	Machine f(200); const auto bit=f.irq.AllocateIRQ(); f.irq.Assert(bit,false); f.Write(0x15,0x40); f.Voice(0,0,2,0,0x8000,0,0,0x41); f.Run(24); f.Stop();
	AT_PORTABLE_TEST_ASSERT(context,f.target.level); f.irq.Negate(bit,false); f.irq.FreeIRQ(bit); f.Run(100); AT_PORTABLE_TEST_ASSERT(context,!f.target.level); return true;
}
bool ATTestAltirraSoundBoardIRQLongDeadline(ATPortableTestContext& context) {
	Machine f(200); f.Count(2); f.Write(0x15,0x40); f.Voice(0,0,0xFFFF,0,1,0,0,0x41); const uint64 deadline=UINT64_C(8589803520);
	f.Run(deadline-1); AT_PORTABLE_TEST_ASSERT(context,!f.target.level); f.Run(1); AT_PORTABLE_TEST_ASSERT(context,f.target.level && (f.Debug(15)&0x80)); return true;
}
bool ATTestAltirraSoundBoardIRQCPU(ATPortableTestContext& context) {
	Machine f(200); const uint8 main[]={0x58,0xEA,0x4C,0x01,0x20}; const uint8 isr[]={0xEE,0x00,0x50,0x40};
	std::copy(std::begin(main),std::end(main),f.host.mRAM.begin()+0x2000); std::copy(std::begin(isr),std::end(isr),f.host.mRAM.begin()+0x4000);
	f.Mem(0xFFFE,0); f.Mem(0xFFFF,0x40); f.Mem(0x5000,0); f.Write(0x15,0x40); f.Voice(0,0,5,0,0x8000,0,0,0x41); f.CPUCycles(100);
	AT_PORTABLE_TEST_ASSERT(context,f.target.level && f.Mem(0x5000)>0); f.Write(15,0); AT_PORTABLE_TEST_ASSERT(context,!f.target.level); return true;
}
bool ATTestAltirraSoundBoardIRQPartialSample(ATPortableTestContext& context) {
	Machine f(200); f.Write(0x15,0x40); f.Voice(0,0,2,0,0x8000,0,0,0x41); f.Run(7); f.Word(7,0x4000);
	f.Run(34); AT_PORTABLE_TEST_ASSERT(context,!f.target.level); f.Run(1); AT_PORTABLE_TEST_ASSERT(context,f.target.level); return true;
}
