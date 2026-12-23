#include <at/attest/portabletest.h>
#include "myideportablefixture.h"
using namespace MyIDEPortable;
bool ATTestAltirraMyIDEStateRAM(ATPortableTestContext& context) {
	Machine f; f.Control(0x50); f.Page(false,23); f.Page(true,51); f.Write(0xA123,0xA6); f.Write(0x8124,0x37); f.Key(0xABC); f.Write(0xD580,0x59); auto s=f.Save(); f.device->ColdReset(); f.Load(s);
	AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA123)==0xA6 && f.Read(0x8124)==0x37 && f.Read(0xD580)==0x59); f.Key(0xABC); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD580)==0x59); return true;
}
bool ATTestAltirraMyIDEStateRead(ATPortableTestContext& context) {
	for(unsigned model=0;model<4;++model) { Machine f(model); f.Disk(); f.Power(); f.Format8(); f.LBA(1,2); f.Command(0x20); const auto expected=Machine::Expected(0x37,1,2); const auto prefix=f.Data(37); AT_PORTABLE_TEST_ASSERT(context,Bytes(expected.begin(),expected.begin()+37)==prefix); auto s=f.Save(); f.Data(100); f.Load(s); AT_PORTABLE_TEST_ASSERT(context,f.Data(1024-37)==Bytes(expected.begin()+37,expected.end())); f.Load(s); AT_PORTABLE_TEST_ASSERT(context,f.Data(1024-37)==Bytes(expected.begin()+37,expected.end())); } return true;
}
bool ATTestAltirraMyIDEStateWrite(ATPortableTestContext& context) {
	for(unsigned model=0;model<4;++model) { Machine f(model); auto d=f.Disk(); f.Power(); f.Format8(); f.LBA(3); f.Command(0x30); const auto out=Output(); f.Data(Bytes(out.begin(),out.begin()+93)); auto s=f.Save(); f.Data(Bytes(10,0xFF)); f.Load(s); f.Data(Bytes(out.begin()+93,out.end())); f.Wait(); AT_PORTABLE_TEST_ASSERT(context,f.Stored(*d,3)==out); } return true;
}
bool ATTestAltirraMyIDEStateSlave(ATPortableTestContext& context) {
	for(unsigned model:{0U,1U}) { Machine f(model); f.Disk(0x10); f.Disk(0x40); f.Format8(1); f.LBA(1,1,1); f.Command(0x20); auto s=f.Save(); f.Select(0); f.Load(s); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(0x40,1)); } return true;
}
bool ATTestAltirraMyIDEStateCFLatches(ATPortableTestContext& context) {
	Machine f; auto d=f.Disk(); f.Power(); f.device->RemoveChildDevice(d); auto s=f.Save(); f.Write(0xD50E,0); f.Load(s); f.device->AddChildDevice(d); f.Write(0xD50E,3); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD508)==0x9F); f.Power(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD508)==0xFF); return true;
}
bool ATTestAltirraMyIDEStateAltRegisters(ATPortableTestContext& context) {
	Machine f; f.Disk(); f.Power(); f.Format8(); f.LBA(1); f.Command(0x20); f.Write(0xD50E,2); auto s=f.Save(); f.Write(0xD50E,3); f.Data(100); f.Load(s); AT_PORTABLE_TEST_ASSERT(context,f.Reg(0)==0xFF); f.Write(0xD50E,3); AT_PORTABLE_TEST_ASSERT(context,f.Data(512)==Machine::Expected(0x37,1)); return true;
}
bool ATTestAltirraMyIDEStateDefault(ATPortableTestContext& context) {
	for(unsigned model=0;model<4;++model) { Machine f(model); f.Disk(); f.Load(nullptr); if(model>=2) AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==Machine::Pattern(0) && f.Reg(0)==0xFF); else AT_PORTABLE_TEST_ASSERT(context,!(f.Reg(7)&8)); } return true;
}
bool ATTestAltirraMyIDEStateFlashPersistence(ATPortableTestContext& context) {
	Machine f; auto s=f.Save(); f.Program(0x123,0x37); f.Load(s); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA123)==(Machine::Pattern(0x123)&0x37) && f.device->IsWritableFirmwareDirty(0)); return true;
}
bool ATTestAltirraMyIDECPU(ATPortableTestContext& context) {
	Machine f; f.Disk(); f.Power(); f.Format8(); f.LBA(1); f.core->Load(0x2000,{0xA9,0x20,0x8D,0x07,0xD5,0xAD,0x07,0xD5,0x30,0xFB,0xAD,0x00,0xD5,0x8D,0,0x60,0x4C,0x10,0x20}); f.core->Prepare();
	AT_PORTABLE_TEST_ASSERT(context,f.core->RunCycles(1000) && f.core->mRAM[0x6000]==0x38); return true;
}
bool ATTestAltirraMyIDEStateInvalidPage(ATPortableTestContext& context) {
	for(const char *field:{"arch_keyhole_page","arch_left_page","arch_right_page"}) {
		Machine f; bool found=false; auto s=f.Save([&](std::string& text) {
			auto p=text.find(std::string("\"")+field+"\""); if(p==std::string::npos) return; found=true; p=text.find(':',p); p=text.find_first_not_of(" \t\r\n",p+1); auto q=p; while(q<text.size() && text[q]>='0' && text[q]<='9') ++q; text.replace(p,q-p,field==std::string("arch_keyhole_page") ? "4096" : "64");
		});
		AT_PORTABLE_TEST_ASSERT(context,found); bool rejected=false; try { f.Load(s); } catch(const ATInvalidSaveStateException&) { rejected=true; } AT_PORTABLE_TEST_ASSERT(context,rejected && f.Read(0xA000)==Machine::Pattern(0));
	} return true;
}
bool ATTestAltirraMyIDEStateCartGates(ATPortableTestContext& context) {
	Machine f; f.Control(0); auto s=f.Save(); f.port.EnableCarts(false,false,true); f.Load(s); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==0xEA && f.Read(0x8000)==0xEA); f.port.EnableCarts(true,true,true); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==Machine::Pattern(0) && f.Read(0x8000)==Machine::Pattern(0)); return true;
}
