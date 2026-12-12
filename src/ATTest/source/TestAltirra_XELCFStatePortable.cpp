#include <at/attest/portabletest.h>
#include "xelcfportablefixture.h"
using namespace XELCFPortable;
bool ATTestAltirraXELCFSnapshotSelection(ATPortableTestContext& context) {
	Machine f; f.Disk(); f.Disk(); f.Format8(1); f.LBA(3,1,1); auto saved=f.Save(); f.Select(0); f.Load(saved); f.Load(saved);
	AT_PORTABLE_TEST_ASSERT(context,(f.Reg(6)&0x10) && f.Reg(3)==3); return true;
}
bool ATTestAltirraXELCFSnapshotRead(ATPortableTestContext& context) {
	Machine a,b; a.Disk(); b.Disk(); a.Format8(); a.LBA(3,3); a.Command(0x20); a.Data(74); auto saved=a.Save(); b.Tick(1234); b.Load(saved); b.Load(saved);
	AT_PORTABLE_TEST_ASSERT(context,a.Data(3*512-74)==b.Data(3*512-74) && a.Reg(7)==b.Reg(7)); return true;
}
bool ATTestAltirraXELCFSnapshotWrite(ATPortableTestContext& context) {
	Machine a,b; auto da=a.Disk(),db=b.Disk(); a.Format8(); a.LBA(3); a.Command(0x30); auto bytes=Output(); a.Data(Bytes(bytes.begin(),bytes.begin()+101)); auto saved=a.Save(); b.Tick(1234); b.Load(saved);
	Bytes tail(bytes.begin()+101,bytes.end()); a.Data(tail); b.Data(tail); a.Wait(); b.Wait();
	AT_PORTABLE_TEST_ASSERT(context,a.Stored(*da,3)==bytes && b.Stored(*db,3)==bytes); return true;
}
bool ATTestAltirraXELCFSnapshotBoth(ATPortableTestContext& context) {
	Machine a,b; a.Disk(0x10); a.Disk(0x40); b.Disk(0x10); b.Disk(0x40); a.Format8(); a.Format8(1);
	a.LBA(1); a.Reg(7,0x20); a.LBA(2,1,1); a.Reg(7,0x20); a.Tick(100); a.Reg(7); a.Select(0); a.Reg(7); auto saved=a.Save(); b.Load(saved);
	b.Select(0); AT_PORTABLE_TEST_ASSERT(context,b.Data(512)==Machine::Expected(0x10,1)); b.Select(1);
	AT_PORTABLE_TEST_ASSERT(context,b.Data(512)==Machine::Expected(0x40,2)); return true;
}
bool ATTestAltirraXELCFSnapshotButton(ATPortableTestContext& context) {
	Machine f; f.device->ActivateButton(kATDeviceButton_XELCFSwap,true); auto saved=f.Save(); f.device->ActivateButton(kATDeviceButton_XELCFSwap,false); f.Write(0xD1C0,1); f.Load(saved); f.Write(0xD1C0,1);
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD1C0)==0x3F && f.device->IsButtonDepressed(kATDeviceButton_XELCFSwap));
	f.device->ActivateButton(kATDeviceButton_XELCFSwap,false); f.Write(0xD1C0,1); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD1C0)==0xBF); return true;
}
bool ATTestAltirraXELCFSnapshotStatus(ATPortableTestContext& context) {
	Machine f; f.Disk(); f.Format8(); f.LBA(1); f.Command(0x20); ATSnapshotStatus status {}; f.device->GetSnapshotStatus(status);
	AT_PORTABLE_TEST_ASSERT(context,status.mbPartialAccuracy && status.mbInDiskTransfer); f.Data(512); status={}; f.device->GetSnapshotStatus(status);
	AT_PORTABLE_TEST_ASSERT(context,!status.mbInDiskTransfer && !status.mbPartialAccuracy); return true;
}
bool ATTestAltirraXELCFSnapshotNull(ATPortableTestContext& context) {
	Machine f; auto d=f.Disk(); f.Format8(); f.LBA(1); f.Command(0x30); f.Data(Bytes(100,0xA6)); f.Load(nullptr); f.Data(Bytes(512,0x69));
	AT_PORTABLE_TEST_ASSERT(context,f.Reg(7)==0x50 && f.Stored(*d,1)==Machine::Expected(0x37,1)); return true;
}
