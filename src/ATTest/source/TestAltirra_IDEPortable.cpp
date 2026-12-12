#include <at/attest/portabletest.h>
#include "ideportablefixture.h"
using namespace IDEPortable;
bool ATTestAltirraIDEGeometry(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.ide.IsWriteEnabled() && f.ide.IsFastDevice());
	AT_PORTABLE_TEST_ASSERT(context,f.ide.GetCylinderCount()==32 && f.ide.GetHeadCount()==4 && f.ide.GetSectorsPerTrack()==8); return true;
}
bool ATTestAltirraIDEIdentify(ATPortableTestContext& context) {
	Machine f; auto b=f.Identify(); AT_PORTABLE_TEST_ASSERT(context,b.size()==512 && Word(b,0)==0x044C);
	AT_PORTABLE_TEST_ASSERT(context,Word(b,1)==32 && Word(b,3)==4 && Word(b,6)==8);
	AT_PORTABLE_TEST_ASSERT(context,Word(b,54)==32 && Word(b,55)==4 && Word(b,56)==8 && DWord(b,57)==1024 && DWord(b,60)==1024);
	AT_PORTABLE_TEST_ASSERT(context,!(f.Status()&kDRQ)); return true;
}
bool ATTestAltirraIDEIdentifyStrings(ATPortableTestContext& context) {
	Machine f; auto b=f.Identify(); std::string serial,model;
	for(unsigned i=20;i<40;++i) serial+=char(b[i^1]); for(unsigned i=54;i<94;++i) model+=char(b[i^1]);
	AT_PORTABLE_TEST_ASSERT(context,serial=="1234567890          " && model.find("GENERIC 0M SSD")==0); return true;
}
bool ATTestAltirraIDEGeometryLarge(ATPortableTestContext& context) {
	Config c; c.logicalSectors=20000000; Machine f(c); auto b=f.Identify();
	AT_PORTABLE_TEST_ASSERT(context,Word(b,1)==16383 && Word(b,3)==15 && Word(b,6)==63 && DWord(b,60)==20000000); return true;
}
bool ATTestAltirraIDEResetSignature(ATPortableTestContext& context) {
	Machine f; const uint8 expected[]={0,1,1,1,0,0,0,0x50};
	for(unsigned i=1;i<8;++i) AT_PORTABLE_TEST_ASSERT(context,f.ide.ReadByte(uint8(i))==expected[i]);
	f.ide.WriteByte(6,0); AT_PORTABLE_TEST_ASSERT(context,f.ide.ReadByte(6)==0xA0);
	AT_PORTABLE_TEST_ASSERT(context,f.ide.ReadByte(8)==0xFF && f.ide.ReadByteAlt(0)==0xFF); return true;
}
bool ATTestAltirraIDEHardwareReset(ATPortableTestContext& context) {
	Machine f; f.LBA(2); f.Command(0x20); f.ide.ReadDataLatch(true); f.ide.SetReset(true);
	AT_PORTABLE_TEST_ASSERT(context,f.ide.GetReset() && f.ide.ReadByte(7)==0xD0 && f.ide.ReadDataLatch(true)==0xFFFF);
	f.ide.SetReset(false); AT_PORTABLE_TEST_ASSERT(context,f.Status()==0x50 && f.ide.ReadByte(2)==1);
	f.LBA(3); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&kDRQ); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Pattern(3)); return true;
}
bool ATTestAltirraIDESoftwareReset(ATPortableTestContext& context) {
	Machine f; f.Feature(1); f.ide.WriteByteAlt(6,4); AT_PORTABLE_TEST_ASSERT(context,f.ide.ReadByte(7)==0xD0);
	f.ide.WriteByteAlt(6,0); f.LBA(1); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&kDRQ);
	AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Pattern(1)); return true;
}
bool ATTestAltirraIDEBusyRegisters(ATPortableTestContext& context) {
	Machine f; f.LBA(1); f.ide.WriteByte(7,0x20); const auto status=f.Status();
	AT_PORTABLE_TEST_ASSERT(context,status&kBusy);
	for(unsigned i=0;i<8;++i) AT_PORTABLE_TEST_ASSERT(context,f.ide.ReadByte(uint8(i))==status);
	f.ide.WriteByte(3,0x69); f.ide.WriteByte(7,0xEC); f.Wait();
	AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Pattern(1)); return true;
}
bool ATTestAltirraIDEReadTiming(ATPortableTestContext& context) {
	for(bool fast:{false,true}) { Config c; c.fast=fast; Machine f(c); f.LBA(1); f.ide.WriteByte(7,0x20); f.Advance(fast?99:9999);
		AT_PORTABLE_TEST_ASSERT(context,f.Status()&kBusy); f.Advance(1); AT_PORTABLE_TEST_ASSERT(context,(f.Status()&(kBusy|kDRQ))==kDRQ);
	}
	return true;
}
bool ATTestAltirraIDEMasterSlave(ATPortableTestContext& context) {
	Machine f; f.ide.WriteByte(6,0xF0); AT_PORTABLE_TEST_ASSERT(context,f.ide.ReadByte(7)==0 && f.ide.ReadByteAlt(6)==0);
	f.ide.WriteByte(7,0xEC); AT_PORTABLE_TEST_ASSERT(context,!(f.ide.ReadByte(7)&kBusy));
	f.ide.WriteByte(6,0xE0); AT_PORTABLE_TEST_ASSERT(context,f.Identify().size()==512);
	Config c; c.single=false; c.slave=true; Machine s(c); s.LBA(1); AT_PORTABLE_TEST_ASSERT(context,s.Command(0x20)&kDRQ);
	AT_PORTABLE_TEST_ASSERT(context,s.Data(512)==Pattern(1)); return true;
}
bool ATTestAltirraIDESoloSlave(ATPortableTestContext& context) {
	Config c; c.slave=true; Machine f(c); f.LBA(1); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&kDRQ);
	AT_PORTABLE_TEST_ASSERT(context,(f.ide.DebugReadByte(7)&kDRQ) && (f.ide.ReadByteAlt(6)&kDRQ) && f.Data(512)==Pattern(1)); return true;
}
bool ATTestAltirraIDEDataPeek(ATPortableTestContext& context) {
	Machine f; f.LBA(1); f.Command(0x20); const auto word=f.ide.ReadDataLatch(false);
	for(unsigned i=0;i<10;++i) AT_PORTABLE_TEST_ASSERT(context,f.ide.ReadDataLatch(false)==word && f.ide.DebugReadByte(0)==uint8(word));
	AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Pattern(1)); return true;
}
bool ATTestAltirraIDEClose(ATPortableTestContext& context) {
	Machine f; f.LBA(1); f.Command(0x30); f.Data(Output()); f.Wait(); f.ide.CloseImage();
	AT_PORTABLE_TEST_ASSERT(context,f.disk->flushes==1 && f.ide.ReadByte(7)==0xD0 && f.ide.ReadDataLatch(true)==0xFFFF);
	f.ide.OpenImage(f.disk); AT_PORTABLE_TEST_ASSERT(context,f.Stored(1)==Output()); return true;
}
bool ATTestAltirraIDENoIndicators(ATPortableTestContext& context) {
	Config c; c.indicators=false; Machine f(c); f.LBA(1); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&kDRQ);
	AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Pattern(1)); return true;
}
bool ATTestAltirraIDEUninitialized(ATPortableTestContext& context) {
	ATIDEEmulator ide; ide.ColdReset(); ide.Shutdown(); ide.Shutdown();
	AT_PORTABLE_TEST_ASSERT(context,!ide.IsWriteEnabled() && !ide.IsFastDevice() && ide.ReadByte(7)==0xD0 && ide.ReadDataLatch(true)==0xFFFF); return true;
}
