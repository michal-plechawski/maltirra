#include <at/attest/portabletest.h>
#include "rapidusportablefixture.h"
using namespace RapidusPortable;
bool ATTestAltirraRapidusSRAM(ATPortableTestContext& context) {
	Machine f; f.Accelerate(); f.PortB(0xFE); f.Reg(0x80,0xC0);
	for(unsigned a:{0U,0x3FFFU,0x4000U,0x7FFFU,0x8000U,0xBFFFU,0xC000U,0xCFFFU,0xD800U,0xFFFFU}) {
		const uint8 old=f.core->mRAM[a],v=uint8(0x75+(a>>8)); f.Write(a,v); AT_PORTABLE_TEST_ASSERT(context,f.Read(a)==v && f.Debug(a)==v && f.core->mMemory.AnticReadByte(a)==v && f.core->mRAM[a]==old);
	}
	f.Reg(0x80,0xCF); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x2000)==0x20 && f.Read(0x4000)==0x21); f.Reg(0x80,0xC0); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x4000)==0xB5); return true;
}
bool ATTestAltirraRapidusSRAMWriteThrough(ATPortableTestContext& context) {
	Machine f; f.Accelerate(); f.PortB(0xFE);
	// The upper window shadows writes while its fast read mapping is enabled.
	for(unsigned a:{0x2000U,0x4000U,0x8000U,0xC000U,0xD800U}) { f.Reg(0x80,a<0xC000?0xEF:0xE0); f.Write(a,0xA6); AT_PORTABLE_TEST_ASSERT(context,f.Read(a)==0xA6 && f.core->mRAM[a]==0xA6);
		f.Reg(0x80,0xC0); AT_PORTABLE_TEST_ASSERT(context,f.Read(a)==0xA6); f.Write(a,0x59); AT_PORTABLE_TEST_ASSERT(context,f.Read(a)==0x59 && f.core->mRAM[a]==0xA6);
		f.Reg(0x80,0xE0); f.Write(a,0x37); AT_PORTABLE_TEST_ASSERT(context,f.Read(a)==0x37 && f.core->mRAM[a]==0x37);
	}
	return true;
}
bool ATTestAltirraRapidusFastMem0(ATPortableTestContext& context) {
	Machine f; f.Accelerate(); f.Reg(0x80,0xE0); f.Write(0x2000,0xA6); f.Reg(0x81,0x40); f.Write(0x2000,0x59);
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0x2000)==0x59 && f.core->mRAM[0x2000]==0xA6);
	f.Write(0x8000,0x37); AT_PORTABLE_TEST_ASSERT(context,f.core->mRAM[0x8000]==0x37); return true;
}
bool ATTestAltirraRapidusSRAMHardwareWindow(ATPortableTestContext& context) {
	Machine f; f.Accelerate(); f.PortB(0xFE); f.Reg(0x80,0xC0); f.Write(0xD010,0xA6); AT_PORTABLE_TEST_ASSERT(context,f.core->mRAM[0xD010]==0xA6);
	f.Reg(0x80,0x80); f.Write(0xD010,0x59); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD010)==0x59 && f.core->mRAM[0xD010]==0xA6);
	f.Reg(0x80,0xC0); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD010)==0xA6 && f.Read(0xD800)==0); return true;
}
bool ATTestAltirraRapidusSRAMPB4(ATPortableTestContext& context) {
	Machine f; f.Accelerate(); f.PortB(0xFF); f.Reg(0x80,0xC0); f.Write(0x4000,0xA6); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x4000)==0xA6);
	f.PortB(0xEF); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x4000)==f.core->mRAM[0x50000]); f.Write(0x4000,0x59);
	f.PortB(0xFF); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x4000)==0xA6 && f.core->mRAM[0x50000]==0x59); return true;
}
bool ATTestAltirraRapidusSRAMBasic(ATPortableTestContext& context) {
	Machine f; f.Accelerate(); f.PortB(0xFF); f.Reg(0x80,0xC0); f.Write(0xA010,0xA6); f.Write(0x8010,0x59);
	f.PortB(0xFD); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA010)==0xBA && f.Read(0x8010)==0x59);
	f.PortB(0xFF); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA010)==0xA6); return true;
}
bool ATTestAltirraRapidusSRAMSelfTest(ATPortableTestContext& context) {
	Machine f; f.Accelerate(); f.PortB(0xFF); f.Reg(0x80,0xC0); f.Write(0x5010,0xA6); f.Write(0x5810,0x59); f.Write(0x4010,0x37);
	f.PortB(0x7F); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x5010)==0x5E && f.Read(0x5810)==0x59 && f.Read(0x4010)==0x37);
	f.PortB(0xFF); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x5010)==0xA6); return true;
}
bool ATTestAltirraRapidusExtendedSRAM(ATPortableTestContext& context) {
	Machine f; for(unsigned b=1;b<8;++b) { f.Write(b*0x10000,uint8(0x30+b)); f.Write(b*0x10000+0xFFFF,uint8(0x70+b)); }
	for(unsigned b=1;b<8;++b) AT_PORTABLE_TEST_ASSERT(context,f.Read(b*0x10000)==0x30+b && f.Read(b*0x10000+0xFFFF)==0x70+b);
	f.device->ColdReset(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x7FFFF)==0x77 && f.Read(0x10000)==0x31); return true;
}
bool ATTestAltirraRapidusLinearSDRAM(ATPortableTestContext& context) {
	Machine f; f.Reg(0x82,0);
	for(unsigned b=8;b<0xF0;++b) { f.Write(b*0x10000,uint8(b)); f.Write(b*0x10000+0xFFFF,uint8(b^0xA6)); }
	for(unsigned b=8;b<0xF0;++b) AT_PORTABLE_TEST_ASSERT(context,f.Read(b*0x10000)==b && f.Read(b*0x10000+0xFFFF)==uint8(b^0xA6));
	f.device->WarmReset(); f.Reg(0x82,0); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xEFFFFF)==uint8(0xEF^0xA6)); return true;
}
bool ATTestAltirraRapidusBankedSDRAM(ATPortableTestContext& context) {
	Machine f; f.Reg(0x82,0); f.Write(0x800000,0xA6); f.Write(0xBFFFFF,0x59);
	for(unsigned b=0;b<4;++b) { f.Reg(0x82,uint8(4+b)); f.Write(0x800000,uint8(0x30+b)); f.Write(0xBFFFFF,uint8(0x70+b)); }
	for(unsigned b=0;b<4;++b) { f.Reg(0x82,uint8(4+b)); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x800000)==0x30+b && f.Read(0xBFFFFF)==0x70+b); }
	f.Reg(0x82,0); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x800000)==0xA6 && f.Read(0xBFFFFF)==0x59); return true;
}
bool ATTestAltirraRapidusBankZeroWrap(ATPortableTestContext& context) {
	Machine f; f.Write(1,0xA6); f.Write(0x10001,0x59); f.Write(0x10101,0x37); f.Reg(0x81,0x20);
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0x10001)==0xA6 && f.Read(0x10101)==0x37); f.Write(0x10001,0x75); AT_PORTABLE_TEST_ASSERT(context,f.Read(1)==0x75);
	f.device->WarmReset(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x10001)==0x59); return true;
}
bool ATTestAltirraRapidusKernelOverride(ATPortableTestContext& context) {
	Machine f; f.Accelerate(); f.Reg(0x80,0x7F); AT_PORTABLE_TEST_ASSERT(context,f.control.kernel && f.control.highSpeed==1 && f.control.highPriority);
	for(unsigned a:{0xC000U,0xCFFFU,0xD800U,0xFFFFU}) AT_PORTABLE_TEST_ASSERT(context,f.Read(a)==f.flash[a]);
	f.device->WarmReset(); AT_PORTABLE_TEST_ASSERT(context,f.Reg(0x80)==0x7F && f.control.kernel && f.core->mCPU.GetCPUMode()==kATCPUMode_65C816);
	f.Reg(0x80,0xFF); AT_PORTABLE_TEST_ASSERT(context,!f.control.kernel && f.Read(0xC000)==0xC1 && f.Read(0xD800)==0xE2); return true;
}
bool ATTestAltirraRapidusKernelPreLock(ATPortableTestContext& context) {
	Machine f; f.Accelerate(); f.Reg(0x80,0x7F); f.control.preLocked=true; f.device->OnU1MBConfigPreLocked(true);
	AT_PORTABLE_TEST_ASSERT(context,!f.control.kernel && f.Read(0xC000)==0xC1);
	f.control.preLocked=false; f.device->OnU1MBConfigPreLocked(false); AT_PORTABLE_TEST_ASSERT(context,f.control.kernel && f.Read(0xC000)==f.flash[0xC000]);
	f.device->SetROMLayers(nullptr,nullptr,nullptr,nullptr,nullptr,nullptr); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xC000)==f.flash[0xC000]); return true;
}
bool ATTestAltirraRapidusHardwareMirror(ATPortableTestContext& context) {
	Machine f; f.Accelerate(); f.Reg(0x80,0xC0); f.PortB(0xFE); f.core->mRAM[0xD010]=0xA6;
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0xFFD010)==0xA6 && f.Debug(0xFFD010)==0xA6); f.Write(0xFFD010,0x59); AT_PORTABLE_TEST_ASSERT(context,f.core->mRAM[0xD010]==0x59);
	f.Reg(0x80,0x80); f.Write(0xD010,0x37); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD010)==0x37 && f.Read(0xFFD010)==0x59);
	f.Reg(0x90,3); const auto count=f.control.aborts; f.Write(0xFFD010,0x75); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xFFD010)==0x75 && f.control.aborts==count);
	f.Reg(0x80,0xC0); f.PortB(0xFF); f.Write(0xFFD303,4); AT_PORTABLE_TEST_ASSERT(context,f.Debug(0xFFD303)==f.core->mPIA.DebugReadByte(3)); return true;
}
bool ATTestAltirraRapidusHardwareProtect(ATPortableTestContext& context) {
	Machine f; f.Accelerate(); f.core->mRAM[0xD010]=0xA6; f.Reg(0x90,0xFD); AT_PORTABLE_TEST_ASSERT(context,(f.Reg(0x90)&3)==1);
	AT_PORTABLE_TEST_ASSERT(context,f.Debug(0xD010)==0xFF && !f.control.aborts); f.Read(0xD010); AT_PORTABLE_TEST_ASSERT(context,f.control.aborts==1);
	f.Write(0xD010,0x59); AT_PORTABLE_TEST_ASSERT(context,f.core->mRAM[0xD010]==0x59 && f.control.aborts==1);
	f.Reg(0x90,2); f.Write(0xD010,0x37); AT_PORTABLE_TEST_ASSERT(context,f.control.aborts==2 && f.core->mRAM[0xD010]==0x59 && f.Read(0xD010)==0x59);
	f.Reg(0x84,2); f.Reg(0x90,3); f.Read(0xD010); f.Write(0xD010,0x75); AT_PORTABLE_TEST_ASSERT(context,f.control.aborts==2 && f.core->mRAM[0xD010]==0x75); return true;
}
bool ATTestAltirraRapidusCPU6502(ATPortableTestContext& context) {
	Machine f; f.Select(); f.Write(0xD190,0x1F);
	const uint8 code[]={0xAD,0,0x40,0x8D,0,0x30,0x4C,6,0x20}; std::copy(std::begin(code),std::end(code),f.core->mRAM.begin()+0x2000); f.core->mCPU.SetPC(0x2000);
	AT_PORTABLE_TEST_ASSERT(context,f.core->RunCycles(1000) && f.core->mRAM[0x3000]==f.flash[0x7C000]); return true;
}
bool ATTestAltirraRapidusCPU816(ATPortableTestContext& context) {
	Machine f; f.Accelerate();
	const uint8 code[]={0xA9,0xA6,0x8F,0,1,7,0xAF,0,1,7,0x8D,0,0x60,0xAF,3,0,0xFF,0x8D,1,0x60,0x4C,0x14,0x20};
	std::copy(std::begin(code),std::end(code),f.core->mRAM.begin()+0x2000); f.core->mCPU.SetPC(0x2000);
	AT_PORTABLE_TEST_ASSERT(context,f.core->RunCycles(1000) && f.Read(0x70100)==0xA6 && f.core->mRAM[0x6000]==0xA6 && f.core->mRAM[0x6001]=='0'); return true;
}
bool ATTestAltirraRapidusCPUFastSRAM(ATPortableTestContext& context) {
	Machine f; f.Accelerate(); const uint8 code[]={0xA9,0x59,0x8F,0,1,7,0xAF,0,1,7,0x8F,0,2,8,0x4C,0x0E,2};
	for(unsigned i=0;i<sizeof code;++i) f.Write(0x70200+i,code[i]); f.core->mCPU.SetK(7); f.core->mCPU.SetPC(0x200);
	AT_PORTABLE_TEST_ASSERT(context,f.core->RunCycles(1000) && f.Read(0x70100)==0x59 && f.Read(0x80200)==0x59 && f.core->mCPU.GetK()==7); return true;
}
bool ATTestAltirraRapidusCPUAbort(ATPortableTestContext& context) {
	Machine f; f.Accelerate(); f.core->mUpperKernel[0x27F8]=0; f.core->mUpperKernel[0x27F9]=0x30;
	const uint8 code[]={0xAD,0x10,0xD0,0x8D,0,0x60,0x4C,6,0x20},handler[]={0xA9,0x59,0x8D,1,0x60,0x4C,5,0x30};
	std::copy(std::begin(code),std::end(code),f.core->mRAM.begin()+0x2000); std::copy(std::begin(handler),std::end(handler),f.core->mRAM.begin()+0x3000);
	f.Reg(0x90,1); f.core->mCPU.SetPC(0x2000); AT_PORTABLE_TEST_ASSERT(context,f.core->RunCycles(1000) && f.control.aborts==1 && f.core->mRAM[0x6001]==0x59); return true;
}
