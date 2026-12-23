#include <at/attest/portabletest.h>
#include "sideportablefixture.h"
using namespace SIDEPortable;
bool ATTestAltirraSIDERTCSerial(ATPortableTestContext& context) {
	for(bool v2:{false,true}) for(bool idle:{false,true}) { Machine f(v2); const Bytes data={0xA6,0x59,0x37,0xE2}; f.RTCWrite(0x20,data,idle); AT_PORTABLE_TEST_ASSERT(context,f.RTCRead(0x20,4,idle)==data); } return true;
}
bool ATTestAltirraSIDERTCRange(ATPortableTestContext& context) {
	Machine f; Bytes data(0x60); for(unsigned i=0;i<data.size();++i) data[i]=uint8(0x31+i*7); f.RTCWrite(0x20,data); AT_PORTABLE_TEST_ASSERT(context,f.RTCRead(0x20,0x60)==data); f.RTCWrite(0x7F,{0xA6,0x59,0x37}); AT_PORTABLE_TEST_ASSERT(context,f.RTCRead(0x7F,1)==Bytes{0xA6} && f.RTCRead(0x20,2)==Bytes({0x59,0x37})); return true;
}
bool ATTestAltirraSIDERTCAbort(ATPortableTestContext& context) {
	Machine f; f.RTCWrite(0x20,{0xA6}); f.RTCBegin(0xA0); for(unsigned i=0;i<5;++i) { const bool bit=(0x59&(0x80>>i))!=0; f.RTCLine(true,true,bit); f.RTCLine(true,false,bit); } f.RTCLine(false,false,false); AT_PORTABLE_TEST_ASSERT(context,f.RTCRead(0x20,1)==Bytes{0xA6}); return true;
}
bool ATTestAltirraSIDERTCProfile(ATPortableTestContext& context) {
	Machine f; const Bytes stored={0xA6,0x59,0x37,0xE2,0x75}; f.RTCWrite(0x20,stored); VDRegistryAppKey profile("SIDE portable RTC"); f.manager.SaveSettings(profile); Bytes saved(0x72); AT_PORTABLE_TEST_ASSERT(context,profile.getBinaryLength("SIDE clock")==0x72 && profile.getBinary("SIDE clock",reinterpret_cast<char *>(saved.data()),saved.size()) && std::equal(stored.begin(),stored.end(),saved.begin()+0x12)); f.RTCWrite(0x20,Bytes(5,0)); f.manager.LoadSettings(profile); AT_PORTABLE_TEST_ASSERT(context,f.RTCRead(0x20,5)==stored); return true;
}
bool ATTestAltirraSIDERTCInitialNVRAM(ATPortableTestContext& context) {
	Bytes data(0x72,0); data[0x12]=0xA6; data[0x13]=0x59; Machine f(true,true,true,true,data); AT_PORTABLE_TEST_ASSERT(context,f.RTCRead(0x20,2)==Bytes({0xA6,0x59})); return true;
}
bool ATTestAltirraSIDERTCReset(ATPortableTestContext& context) {
	Machine f; f.RTCWrite(0x20,{0xA6,0x59}); f.device->ColdReset(); AT_PORTABLE_TEST_ASSERT(context,f.RTCRead(0x20,2)==Bytes({0xA6,0x59})); f.device->ResetCartBank(); AT_PORTABLE_TEST_ASSERT(context,f.RTCRead(0x20,2)==Bytes({0xA6,0x59})); return true;
}
bool ATTestAltirraSIDERTCRestart(ATPortableTestContext& context) {
	Machine f; f.RTCWrite(0x20,{0xA6,0x59}); VDRegistryAppKey profile("SIDE RTC restart"); f.manager.SaveSettings(profile); f.Stop(); f.Restart(); AT_PORTABLE_TEST_ASSERT(context,f.RTCRead(0x20,2)==Bytes({0xA6,0x59})); return true;
}
bool ATTestAltirraSIDEDiagnostics(ATPortableTestContext& context) {
	Machine f; f.RTCWrite(0x20,{0xA6,0x59}); Text output; f.device->DumpStatus(output); AT_PORTABLE_TEST_ASSERT(context,output.value.find("DS1305 status:")!=std::string::npos && output.value.find("User NVRAM:")!=std::string::npos && output.value.find("20: A6 59")!=std::string::npos); return true;
}
bool ATTestAltirraSIDEStateBanks(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2); f.SDX(0x80); f.Top(0x43); auto s=f.Save(); f.SDX(0); f.Top(0); f.Load(s); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA123)==Machine::Pattern(35*8192+0x123)); if(v2) AT_PORTABLE_TEST_ASSERT(context,f.Read(0x8123)==Machine::Pattern(34*8192+0x123) && f.Read(0xD5E1)==0x80 && f.Read(0xD5E4)==0x43); } return true;
}
bool ATTestAltirraSIDEStateRead(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2); f.Disk(); f.Ready(); f.Format8(); f.LBA(1,2); f.Command(0x20); const auto expected=Machine::Expected(0x37,1,2); AT_PORTABLE_TEST_ASSERT(context,f.Data(37)==Bytes(expected.begin(),expected.begin()+37)); auto s=f.Save(); f.Data(100); f.Load(s); AT_PORTABLE_TEST_ASSERT(context,f.Data(1024-37)==Bytes(expected.begin()+37,expected.end())); f.Load(s); AT_PORTABLE_TEST_ASSERT(context,f.Data(1024-37)==Bytes(expected.begin()+37,expected.end())); } return true;
}
bool ATTestAltirraSIDEStateWrite(ATPortableTestContext& context) {
	for(bool v2:{false,true}) { Machine f(v2); auto d=f.Disk(); f.Ready(); f.Format8(); f.LBA(3); f.Command(0x30); const auto out=Output(); f.Data(Bytes(out.begin(),out.begin()+93)); auto s=f.Save(); f.Data(Bytes(10,0xFF)); f.Load(s); f.Data(Bytes(out.begin()+93,out.end())); f.Wait(); AT_PORTABLE_TEST_ASSERT(context,f.Stored(*d,3)==out); } return true;
}
bool ATTestAltirraSIDEStateControl(ATPortableTestContext& context) {
	Machine f; f.Disk(); f.Write(0xD5F8,0x81); auto s=f.Save(); f.Ready(); f.Load(s); AT_PORTABLE_TEST_ASSERT(context,f.Reg(7)==0xEA); f.Ready(); AT_PORTABLE_TEST_ASSERT(context,f.Reg(7)==0x50); return true;
}
bool ATTestAltirraSIDEStateRemoved(ATPortableTestContext& context) {
	Machine f; auto d=f.Disk(); f.device->ColdReset(); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD5F9)==0); auto s=f.Save(); f.device->RemoveChildDevice(d); f.Load(s); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD5F9)==1 && f.Reg(0)==0xFF); f.device->AddChildDevice(d); f.Write(0xD5F9,1); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD5F9)==0); return true;
}
bool ATTestAltirraSIDEStateDefault(ATPortableTestContext& context) {
	Machine f; f.Load(nullptr); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xD5F9)==1 && f.Read(0xA000)==Machine::Pattern(32*8192)); return true;
}
bool ATTestAltirraSIDEStatePersistentStorage(ATPortableTestContext& context) {
	Machine f; auto s=f.Save(); f.Program(0x123,0x37); f.RTCWrite(0x20,{0xA6,0x59}); f.Load(s); f.device->SetSDXEnabled(true); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA123)==(Machine::Pattern(0x123)&0x37) && f.device->IsWritableFirmwareDirty(0) && f.RTCRead(0x20,2)==Bytes({0xA6,0x59})); return true;
}
bool ATTestAltirraSIDEStatePhysicalSwitch(ATPortableTestContext& context) {
	Machine f; auto s=f.Save(); f.device->SetSDXEnabled(true); f.Load(s); AT_PORTABLE_TEST_ASSERT(context,f.device->IsSDXEnabled() && f.Read(0xA000)==Machine::Pattern(0)); return true;
}
bool ATTestAltirraSIDEStateCartGates(ATPortableTestContext& context) {
	Machine f; f.Top(0x40); auto s=f.Save(); f.port.EnableCarts(false,false,true); f.Load(s); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==0xEA && f.Read(0x8000)==0xEA); f.port.EnableCarts(true,true,true); AT_PORTABLE_TEST_ASSERT(context,f.Read(0xA000)==Machine::Pattern(33*8192) && f.Read(0x8000)==Machine::Pattern(32*8192)); return true;
}
bool ATTestAltirraSIDERTCCallbackManager(ATPortableTestContext& context) {
	Machine f; f.RTCWrite(0x20,{0xA6,0x59}); f.manager.RegisterService<IATDeviceStorageManager>(nullptr); VDRegistryAppKey profile("SIDE RTC callback manager"); f.manager.SaveSettings(profile); f.RTCWrite(0x20,{0,0}); f.manager.LoadSettings(profile); AT_PORTABLE_TEST_ASSERT(context,f.RTCRead(0x20,2)==Bytes({0xA6,0x59})); return true;
}
