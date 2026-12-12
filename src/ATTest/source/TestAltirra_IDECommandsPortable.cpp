#include <at/attest/portabletest.h>
#include "ideportablefixture.h"
using namespace IDEPortable;
bool ATTestAltirraIDEReadWrite(ATPortableTestContext& context) {
	for(bool eight:{false,true}) { Machine f; if(eight) f.Feature(1); f.LBA(3);
		AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&kDRQ); AT_PORTABLE_TEST_ASSERT(context,f.Data(512,eight)==Pattern(3));
		f.LBA(5); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x30)&kDRQ); auto data=Output(); f.Data(data,eight); f.Wait();
		AT_PORTABLE_TEST_ASSERT(context,!(f.Status()&(kError|kDRQ|kBusy)) && f.Stored(5)==data && f.ide.ReadByte(2)==0);
	}
	return true;
}
bool ATTestAltirraIDECount256(ATPortableTestContext& context) {
	Machine f; f.LBA(1,0); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&kDRQ);
	AT_PORTABLE_TEST_ASSERT(context,f.Data(256*512)==Pattern(1,256)); f.LBA(1,0);
	AT_PORTABLE_TEST_ASSERT(context,f.Command(0x30)&kDRQ); auto data=Output(256); f.Data(data); f.Wait();
	AT_PORTABLE_TEST_ASSERT(context,!(f.Status()&kError) && f.Stored(1,256)==data); f.LBA(1,0);
	AT_PORTABLE_TEST_ASSERT(context,!(f.Command(0x40)&kError)); return true;
}
bool ATTestAltirraIDEMultiSector(ATPortableTestContext& context) {
	for(unsigned n:{2,3,255}) { Machine f; f.LBA(1,uint8(n)); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x30)&kDRQ); auto data=Output(n); f.Data(data); f.Wait();
		AT_PORTABLE_TEST_ASSERT(context,f.Stored(1,n)==data && f.ide.ReadByte(3)==uint8(n)); f.LBA(1,uint8(n)); f.Command(0x20);
		AT_PORTABLE_TEST_ASSERT(context,f.Data(n*512)==data);
	}
	return true;
}
bool ATTestAltirraIDEReadOnly(ATPortableTestContext& context) {
	Config c; c.readOnly=true; Machine f(c); const auto before=f.Stored(0);
	for(uint8 cmd:{uint8(0x30),uint8(0x31),uint8(0xC5)}) { f.LBA(0); auto s=f.Command(cmd);
		AT_PORTABLE_TEST_ASSERT(context,(s&(kError|kDRQ|kBusy))==kError && (f.ide.ReadByte(1)&4)); f.Data(Output());
	}
	AT_PORTABLE_TEST_ASSERT(context,f.disk->writes==0 && f.Stored(0)==before); return true;
}
bool ATTestAltirraIDEOutOfRange(ATPortableTestContext& context) {
	for(uint8 cmd:{uint8(0x20),uint8(0x30),uint8(0x40)}) { Machine f; f.LBA(1023,2);
		AT_PORTABLE_TEST_ASSERT(context,(f.Command(cmd)&(kError|kDRQ))==kError && f.disk->reads==0 && f.disk->writes==0);
	}
	return true;
}
bool ATTestAltirraIDEReadFailure(ATPortableTestContext& context) {
	Machine f; f.disk->failRead=true; f.LBA(1);
	AT_PORTABLE_TEST_ASSERT(context,(f.Command(0x20)&(kError|kDRQ))==kError && (f.ide.ReadByte(1)&0x44)==0x44); return true;
}
bool ATTestAltirraIDEWriteFailure(ATPortableTestContext& context) {
	Machine f; f.disk->failWrite=true; f.LBA(1); f.Command(0x30); f.Data(Output()); f.Wait();
	AT_PORTABLE_TEST_ASSERT(context,(f.Status()&(kError|kDRQ))==kError && (f.ide.ReadByte(1)&0x44)==0x44 && f.Stored(1)==Pattern(1)); return true;
}
bool ATTestAltirraIDECHS(ATPortableTestContext& context) {
	Machine f; f.ide.WriteByte(6,2); f.ide.WriteByte(2,13); AT_PORTABLE_TEST_ASSERT(context,!(f.Command(0x91)&kError));
	f.ide.WriteByte(2,1); f.ide.WriteByte(3,3); f.ide.WriteByte(4,1); f.ide.WriteByte(5,0); f.ide.WriteByte(6,2);
	AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&kDRQ); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Pattern(67));
	auto b=f.Identify(); AT_PORTABLE_TEST_ASSERT(context,Word(b,54)==26 && Word(b,55)==3 && Word(b,56)==13 && DWord(b,57)==1014); return true;
}
bool ATTestAltirraIDECHSInvalid(ATPortableTestContext& context) {
	for(uint8 sector:{uint8(0),uint8(9)}) { Machine f; f.ide.WriteByte(3,sector); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&kError); }
	Machine f; f.ide.WriteByte(6,4); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&kError); return true;
}
bool ATTestAltirraIDEMultipleMode(ATPortableTestContext& context) {
	Machine f;
	for(uint8 count:{uint8(2),uint8(4),uint8(32),uint8(128)}) { f.ide.WriteByte(2,count); AT_PORTABLE_TEST_ASSERT(context,!(f.Command(0xC6)&kError)); auto b=f.Identify(); AT_PORTABLE_TEST_ASSERT(context,Word(b,59)==0x100+count); }
	f.ide.WriteByte(2,3); AT_PORTABLE_TEST_ASSERT(context,f.Command(0xC6)&kError);
	f.LBA(2,3); f.Command(0xC5); auto data=Output(3); f.Data(data); f.Wait(); f.LBA(2,3); f.Command(0xC4);
	AT_PORTABLE_TEST_ASSERT(context,f.Data(3*512)==data); return true;
}
bool ATTestAltirraIDEFeatures(ATPortableTestContext& context) {
	for(bool fast:{false,true}) { Config c; c.fast=fast; Machine f(c);
		for(uint8 mode:{uint8(0),uint8(1),uint8(8),uint8(0x0C),uint8(0x20),uint8(0x22)}) AT_PORTABLE_TEST_ASSERT(context,!(f.Feature(3,mode)&kError));
		AT_PORTABLE_TEST_ASSERT(context,bool(f.Feature(3,0x0E)&kError)==!fast);
		AT_PORTABLE_TEST_ASSERT(context,f.Feature(0xFE)&kError); f.Feature(1); f.LBA(1); f.Command(0x20);
		AT_PORTABLE_TEST_ASSERT(context,f.Data(512,true)==Pattern(1)); f.Feature(0x81); f.LBA(1); f.Command(0x20);
		AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Pattern(1));
	}
	return true;
}
bool ATTestAltirraIDEDiagnostics(ATPortableTestContext& context) {
	Machine f; f.ide.WriteByte(7,0); AT_PORTABLE_TEST_ASSERT(context,f.Status()&kError);
	AT_PORTABLE_TEST_ASSERT(context,!(f.Command(0x90)&kError) && f.ide.ReadByte(1)==1 && f.ide.ReadByte(2)==1 && f.ide.ReadByte(3)==1);
	AT_PORTABLE_TEST_ASSERT(context,!(f.Command(0x70)&(kBusy|kError)) && (f.Status()&0x10));
	AT_PORTABLE_TEST_ASSERT(context,!(f.Command(0x10)&kError)); return true;
}
bool ATTestAltirraIDEDebugSectors(ATPortableTestContext& context) {
	Machine f; auto bytes=Output(); f.ide.DebugWriteSector(3,bytes.data(),512); Bytes read(512); f.ide.DebugReadSector(3,read.data(),512);
	AT_PORTABLE_TEST_ASSERT(context,read==bytes); bool bad=false; try { f.ide.DebugReadSector(1024,read.data(),512); } catch(const MyError&) { bad=true; }
	AT_PORTABLE_TEST_ASSERT(context,bad); bad=false; try { f.ide.DebugReadSector(0,read.data(),511); } catch(const MyError&) { bad=true; }
	AT_PORTABLE_TEST_ASSERT(context,bad); return true;
}
bool ATTestAltirraIDEFlushTimer(ATPortableTestContext& context) {
	Machine f; f.LBA(1); f.Command(0x30); f.Data(Output()); f.Wait(); AT_PORTABLE_TEST_ASSERT(context,f.disk->flushes==0);
	Machine::Pump(3200); AT_PORTABLE_TEST_ASSERT(context,f.disk->flushes==1); f.ide.CloseImage();
	AT_PORTABLE_TEST_ASSERT(context,f.disk->flushes==1); return true;
}
