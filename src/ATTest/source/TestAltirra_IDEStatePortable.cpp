#include <at/attest/portabletest.h>
#include <at/atcore/savestate.h>
#include "ideportablefixture.h"
using namespace IDEPortable;
bool ATTestAltirraIDESnapshotRegisters(ATPortableTestContext& context) {
	Machine a,b; a.LBA(0x37,3); auto saved=a.Save(); b.LBA(0x69); b.ide.LoadState(saved); b.ide.LoadState(saved);
	for(unsigned i=1;i<8;++i) AT_PORTABLE_TEST_ASSERT(context,a.ide.ReadByte(uint8(i))==b.ide.ReadByte(uint8(i))); return true;
}
bool ATTestAltirraIDESnapshotGeometry(ATPortableTestContext& context) {
	Machine a,b; a.ide.WriteByte(6,2); a.ide.WriteByte(2,13); a.Command(0x91); a.ide.WriteByte(2,4); a.Command(0xC6); a.Feature(1);
	auto saved=a.Save(); b.ide.LoadState(saved); b.Command(0xEC); auto bytes=b.Data(512,true);
	AT_PORTABLE_TEST_ASSERT(context,Word(bytes,54)==26 && Word(bytes,55)==3 && Word(bytes,56)==13 && Word(bytes,59)==0x104); return true;
}
bool ATTestAltirraIDESnapshotReadBuffer(ATPortableTestContext& context) {
	Machine a,b; a.LBA(3,3); a.Command(0x20); a.Data(74); auto saved=a.Save(); b.Advance(1234); b.ide.LoadState(saved); b.ide.LoadState(saved);
	AT_PORTABLE_TEST_ASSERT(context,a.Data(3*512-74)==b.Data(3*512-74) && a.Status()==b.Status()); return true;
}
bool ATTestAltirraIDESnapshotWriteBuffer(ATPortableTestContext& context) {
	Machine a,b; auto output=Output(); a.LBA(3); a.Command(0x30); a.Data(Bytes(output.begin(),output.begin()+100)); auto saved=a.Save();
	b.Advance(1234); b.ide.LoadState(saved); b.ide.LoadState(saved); const Bytes tail(output.begin()+100,output.end());
	a.Data(tail); b.Data(tail); a.Wait(); b.Wait();
	AT_PORTABLE_TEST_ASSERT(context,a.Stored(3)==output && b.Stored(3)==output && a.disk->writes==1 && b.disk->writes==1); return true;
}
bool ATTestAltirraIDESnapshotReadOnly(ATPortableTestContext& context) {
	Machine a; Config c; c.readOnly=true; Machine b(c); auto output=Output();
	a.LBA(3); a.Command(0x30); a.Data(Bytes(output.begin(),output.begin()+100)); auto saved=a.Save(); b.ide.LoadState(saved);
	b.Data(Bytes(output.begin()+100,output.end())); b.Wait();
	AT_PORTABLE_TEST_ASSERT(context,(b.Status()&(kError|kDRQ))==kError && (b.ide.ReadByte(1)&4) && b.disk->writes==0 && b.Stored(3)==Pattern(3)); return true;
}
bool ATTestAltirraIDESnapshotReadBusy(ATPortableTestContext& context) {
	Machine a,b; a.LBA(3); a.ide.WriteByte(7,0x20); a.Advance(40); auto saved=a.Save(); b.Advance(1234); b.ide.LoadState(saved);
	b.Advance(59); AT_PORTABLE_TEST_ASSERT(context,b.Status()&kBusy); b.Advance(1);
	AT_PORTABLE_TEST_ASSERT(context,(b.Status()&(kBusy|kDRQ))==kDRQ && b.Data(512)==Pattern(3)); return true;
}
bool ATTestAltirraIDESnapshotWriteBusy(ATPortableTestContext& context) {
	Machine a,b; a.LBA(3); a.Command(0x30); a.Data(Output()); a.Advance(40); auto saved=a.Save(); b.Advance(1234); b.ide.LoadState(saved);
	AT_PORTABLE_TEST_ASSERT(context,!(b.ide.ReadByteAlt(7)&0x40)); b.Advance(59); AT_PORTABLE_TEST_ASSERT(context,b.Status()&kBusy); b.Advance(1);
	AT_PORTABLE_TEST_ASSERT(context,!(b.Status()&kBusy) && (b.ide.ReadByteAlt(7)&0x40) && b.disk->writes==0); return true;
}
bool ATTestAltirraIDESnapshotStatus(ATPortableTestContext& context) {
	Machine f; f.LBA(3); f.Command(0x20); ATSnapshotStatus status {}; f.ide.GetSnapshotStatus(status);
	AT_PORTABLE_TEST_ASSERT(context,status.mbPartialAccuracy && status.mbInDiskTransfer); f.Data(512);
	status={}; f.ide.GetSnapshotStatus(status); AT_PORTABLE_TEST_ASSERT(context,!status.mbPartialAccuracy && !status.mbInDiskTransfer); return true;
}
bool ATTestAltirraIDESnapshotSoftReset(ATPortableTestContext& context) {
	Machine a,b; a.ide.WriteByteAlt(6,4); auto saved=a.Save(); b.ide.LoadState(saved);
	AT_PORTABLE_TEST_ASSERT(context,b.Status()==0xD0); b.ide.WriteByteAlt(6,0); AT_PORTABLE_TEST_ASSERT(context,b.Status()==0x50); return true;
}
bool ATTestAltirraIDESnapshotHardwareReset(ATPortableTestContext& context) {
	Machine a,b; a.ide.SetReset(true); auto saved=a.Save(); b.ide.LoadState(saved);
	AT_PORTABLE_TEST_ASSERT(context,b.ide.GetReset() && b.Status()==0xD0); b.ide.SetReset(false); AT_PORTABLE_TEST_ASSERT(context,b.Status()==0x50); return true;
}
bool ATTestAltirraIDESnapshotNull(ATPortableTestContext& context) {
	Machine f; f.ide.SetReset(true); f.ide.LoadState(nullptr); AT_PORTABLE_TEST_ASSERT(context,!f.ide.GetReset() && f.Status()==0x50);
	f.LBA(3); AT_PORTABLE_TEST_ASSERT(context,f.Command(0x20)&kDRQ); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Pattern(3)); return true;
}
bool ATTestAltirraIDESnapshotMalformed(ATPortableTestContext& context) {
	Machine a,b; a.LBA(3); a.Command(0x30); a.Data(Bytes(100,0xA6));
	const std::pair<const char *,const char *> cases[]={{"transfer_index","513"},{"transfer_length","131074"},{"transfer_sectors","2"},{"transfer_as_writes","false"},{"current_heads","0"},{"command_delay","100001"},{"full_state_version","2"}};
	for(const auto& item:cases) {
		auto state=a.Save([&](std::string& json) {
			const auto key=json.find(std::string("\"")+item.first+"\""); if(key==std::string::npos) throw MyError("Missing snapshot field");
			const auto begin=json.find_first_not_of(" \t\r\n",json.find(':',key)+1),end=json.find_first_of(",}\r\n",begin);
			json.replace(begin,end-begin,item.second);
		});
		bool rejected=false; try { b.ide.LoadState(state); } catch(const ATInvalidSaveStateException&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && b.disk->writes==0);
	}
	return true;
}
