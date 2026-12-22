#include <at/attest/portabletest.h>
#include "modem1030fullportablefixture.h"
using namespace Modem1030FullPortable;
bool ATTestAltirraModem1030FullSIOIdle(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { Machine f(is835); AT_PORTABLE_TEST_ASSERT(context,f.T(1)); }
	return true;
}
bool ATTestAltirraModem1030FullSIOReceive(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { Machine f(is835); f.Begin(0xA6,2000); const uint64 start=f.Time(); f.Until(start+500); AT_PORTABLE_TEST_ASSERT(context,!f.T(1));
		for (unsigned bit=0;bit<8;++bit) { f.Until(start+3000+bit*2000); AT_PORTABLE_TEST_ASSERT(context,f.T(1)==bool((0xA6>>bit)&1)); }
		f.Until(start+21000); AT_PORTABLE_TEST_ASSERT(context,f.T(1));
	}
	return true;
}
bool ATTestAltirraModem1030FullSIOTruncate(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { Machine f(is835); f.Begin(0); f.Run(500); f.host->mManager.PokeyWriteSIO(0,false,5966,f.Time(),false,true); AT_PORTABLE_TEST_ASSERT(context,f.T(1)); f.Run(60000); AT_PORTABLE_TEST_ASSERT(context,f.T(1)); }
	return true;
}
bool ATTestAltirraModem1030FullSIOReset(ATPortableTestContext& context) {
	for (bool is835:{false,true}) for (unsigned reset=0;reset<3;++reset) { Machine f(is835); f.Begin(0); f.Run(500);
		if (!reset) f.device->WarmReset(); else if (reset==1) f.device->ComputerColdReset(); else f.device->PeripheralColdReset();
		AT_PORTABLE_TEST_ASSERT(context,f.T(1)); f.Run(60000); AT_PORTABLE_TEST_ASSERT(context,f.T(1));
	}
	return true;
}
bool ATTestAltirraModem1030FullSIOTransmit(ATPortableTestContext& context) {
	for (bool is835:{false,true}) for (uint8 byte:{uint8(0),uint8(0xA6),uint8(0xFF)}) { Machine f(is835); f.ReceiveClock(); f.Program(Transmit(is835,true,byte));
		AT_PORTABLE_TEST_ASSERT(context,f.host->Collect(90000)==Bytes{byte});
	}
	return true;
}
bool ATTestAltirraModem1030FullSIOFraming(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { Machine f(is835); f.ReceiveClock(); f.Program(Transmit(is835,true,0xA6,false)); const auto bytes=f.host->Collect(90000);
		AT_PORTABLE_TEST_ASSERT(context,!bytes.empty() && (f.host->mMachine.mChips.mPOKEY.ReadByte(0x0F)&0x80)==0);
	}
	return true;
}
bool ATTestAltirraModem1030Full835DataPin(ATPortableTestContext& context) {
	Machine f(true); f.Begin(0); f.Run(500); AT_PORTABLE_TEST_ASSERT(context,!(f.PinPort(0)&1)); f.device->OnTruncateByte(); AT_PORTABLE_TEST_ASSERT(context,f.PinPort(0)&1); return true;
}
bool ATTestAltirraModem1030FullCommandPin(ATPortableTestContext& context) {
	Machine f(true); for (bool command:{true,false,true}) { f.Command(command); f.Run(1000); AT_PORTABLE_TEST_ASSERT(context,bool(f.PinPort(0)&8)==!command); } return true;
}
bool ATTestAltirraModem1030FullCommandInitial(ATPortableTestContext& context) {
	Machine f(true,true); AT_PORTABLE_TEST_ASSERT(context,!(f.PinPort(0)&8)); f.device->PeripheralColdReset(); f.Run(1000); AT_PORTABLE_TEST_ASSERT(context,!(f.PinPort(0)&8)); return true;
}
bool ATTestAltirraModem1030FullCommandIRQ(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { Machine f(is835); Code code; code.Jump(4,"main"); code.Emit({0}); code.A(0x5A); code.Emit({0xAE,0x93}); code.Label("main"); code.Emit({0x05}); code.Halt(); f.Program(code); f.Run(1000); f.Command(true); f.Run(1000);
		AT_PORTABLE_TEST_ASSERT(context,f.State().m8048.mReg[0][6]==0x5A); f.Command(false); f.Run(1000);
	}
	return true;
}
bool ATTestAltirraModem1030FullSIOControl(ATPortableTestContext& context) {
	for (bool is835:{false,true}) { Machine f(is835); auto& pia=f.host->mMachine.mChips.mPIA; pia.WriteByte(3,0x3C); f.Ports(uint8(f.IdleP1()&~0x20),f.IdleP2()); AT_PORTABLE_TEST_ASSERT(context,pia.ReadByte(3)&0x80); pia.ReadByte(1);
		f.Ports(f.IdleP1(),f.IdleP2()); f.Ports(uint8(f.IdleP1()&~0x20),f.IdleP2()); AT_PORTABLE_TEST_ASSERT(context,pia.ReadByte(3)&0x80);
	}
	return true;
}
