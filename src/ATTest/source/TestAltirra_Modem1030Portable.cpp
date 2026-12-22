#include <at/attest/portabletest.h>
#include "modem1030portablefixture.h"
using namespace Modem1030Portable;
bool ATTestAltirraModem1030Interfaces(ATPortableTestContext& context) {
	for (unsigned type:{0U,1U,2U}) { Machine f(type); ATDeviceInfo info {}; f.device->GetDeviceInfo(info); AT_PORTABLE_TEST_ASSERT(context,info.mpDef==Definition(type));
		for (uint32 id:{uint32(IATDeviceFirmware::kTypeID),uint32(IATDeviceScheduling::kTypeID),uint32(IATDeviceIndicators::kTypeID),uint32(IATDeviceAudioOutput::kTypeID),uint32(IATDeviceCIO::kTypeID),uint32(IATDeviceSIO::kTypeID),uint32(IATDeviceRawSIO::kTypeID)}) AT_PORTABLE_TEST_ASSERT(context,f.device->AsInterface(id));
		AT_PORTABLE_TEST_ASSERT(context,!f.device->AsInterface(0x12345678));
	} return true;
}
bool ATTestAltirraModem1030FactorySettings(ATPortableTestContext& context) {
	for (unsigned type:{0U,1U,2U}) { auto settings=Settings(0,1); settings.SetString("dialaddr",L"127.0.0.1"); settings.SetBool("unthrottled",true); Machine f(type,settings,false); ATPropertySet actual; f.device->GetSettings(actual);
		AT_PORTABLE_TEST_ASSERT(context,actual.GetBool("unthrottled") && std::wstring(actual.GetString("dialaddr",L""))==L"127.0.0.1");
	} return true;
}
bool ATTestAltirraModem1030Firmware(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.Firmware().GetFirmwareStatus()==ATDeviceFirmwareStatus::OK && !f.Reload()); f.rom[7]^=1; AT_PORTABLE_TEST_ASSERT(context,f.Reload() && !f.Reload()); return true;
}
bool ATTestAltirraModem1030FirmwareTruncated(ATPortableTestContext& context) {
	Machine f; f.rom.resize(0x2880-1); f.Reload(); AT_PORTABLE_TEST_ASSERT(context,f.Firmware().GetFirmwareStatus()!=ATDeviceFirmwareStatus::OK); return true;
}
bool ATTestAltirraModem1030CIORegistration(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.FindT()>=0); AT_PORTABLE_TEST_ASSERT(context,f.OpenHLE()==0x60 && f.host->mCPU.GetY()==1);
	AT_PORTABLE_TEST_ASSERT(context,f.Open(2)==kATCIOStat_UnkDevice); uint8 aux[6] {}; AT_PORTABLE_TEST_ASSERT(context,f.CIO().OnCIOSpecial(1,1,0xFF,0,0,aux)==kATCIOStat_NotSupported); return true;
}
bool ATTestAltirraModem1030CIOOpenState(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.Open()==1); const auto result=f.Put({'?'}); AT_PORTABLE_TEST_ASSERT(context,result.first==1 && result.second==1 && f.Status()[3]==1); return true;
}
bool ATTestAltirraModem1030CIOBufferCounters(ATPortableTestContext& context) {
	Machine f; f.Open(); f.Loopback(); AT_PORTABLE_TEST_ASSERT(context,f.Cmd('E')); const auto result=f.Put({'A','B'}); AT_PORTABLE_TEST_ASSERT(context,result.first==1 && result.second==2 && f.Mem(0x401)==2); f.Run(130000); AT_PORTABLE_TEST_ASSERT(context,f.Mem(0x401)==0 && f.Mem(0x400)==2); return true;
}
bool ATTestAltirraModem1030CIOLoopback(ATPortableTestContext& context) {
	Machine f; f.Open(); f.Loopback(); AT_PORTABLE_TEST_ASSERT(context,f.Cmd('E') && f.Put({'A','B',0x9B}).first==1); f.Run(200000); const auto received=f.Get(3); AT_PORTABLE_TEST_ASSERT(context,received.first==1 && received.second==Bytes({'A','B',0x9B})); return true;
}
bool ATTestAltirraModem1030CIOInputTranslation(ATPortableTestContext& context) {
	Machine f; f.Open(); f.Loopback(); for (uint8 c:{uint8(0x0D),uint8(0xC1),uint8(0x1F)}) f.Raw(c,false); AT_PORTABLE_TEST_ASSERT(context,f.Get(3).second==Bytes({0x9B,'A',0x1F}));
	AT_PORTABLE_TEST_ASSERT(context,f.Cmd('A',{0x10,'?'})); for (uint8 c:{uint8(0x0D),uint8(0xC1),uint8(0x1F),uint8('a')}) f.Raw(c,false); AT_PORTABLE_TEST_ASSERT(context,f.Get(4).second==Bytes({0x9B,'?','?','a'})); return true;
}
bool ATTestAltirraModem1030CIOBinary(ATPortableTestContext& context) {
	Machine f; f.Open(); f.Loopback(); AT_PORTABLE_TEST_ASSERT(context,f.Cmd('A',{0x20,0})); for (uint8 c:{uint8(0),uint8(0xA6),uint8(0xFF)}) f.Raw(c,false); AT_PORTABLE_TEST_ASSERT(context,f.Get(3).second==Bytes({0,0xA6,0xFF})); return true;
}
bool ATTestAltirraModem1030CIOInputParity(ATPortableTestContext& context) {
	for (unsigned parity:{1U,2U,3U}) { Machine f; f.Open(); f.Loopback(); AT_PORTABLE_TEST_ASSERT(context,f.Cmd('A',{0x20,0}) && f.Cmd('C',{uint8(parity<<2)})); f.Raw(0x81,false); f.Raw(0x01,false); AT_PORTABLE_TEST_ASSERT(context,f.Get(2).second==Bytes({1,1})); const auto status=f.Status(); AT_PORTABLE_TEST_ASSERT(context,bool(status[0]&0x20)==(parity!=3) && f.Status()[0]==0); } return true;
}
bool ATTestAltirraModem1030CIOOutputParity(ATPortableTestContext& context) {
	for (unsigned parity:{0U,1U,2U,3U}) { Machine f; f.Open(); f.Loopback(); AT_PORTABLE_TEST_ASSERT(context,f.Cmd('A',{0x20,0}) && f.Cmd('C',{uint8(parity)})); AT_PORTABLE_TEST_ASSERT(context,f.Put({1,3}).first==1); f.Run(130000); const Bytes expected=parity==0 ? Bytes({1,3}) : parity==1 ? Bytes({1,0x83}) : parity==2 ? Bytes({0x81,3}) : Bytes({0x81,0x83}); AT_PORTABLE_TEST_ASSERT(context,f.Get(2).second==expected); } return true;
}
bool ATTestAltirraModem1030CIOBackpressure(ATPortableTestContext& context) {
	Machine f; f.Open(); AT_PORTABLE_TEST_ASSERT(context,f.Cmd('E')); Bytes payload(33,'a'); const auto result=f.Put(payload); AT_PORTABLE_TEST_ASSERT(context,result.first<0 && result.second==32 && f.Status()[3]==32 && f.CIO().OnCIOClose(1,1)<0); return true;
}
bool ATTestAltirraModem1030CIOLFBackpressure(ATPortableTestContext& context) {
	Machine f; f.Open(); f.Loopback(); AT_PORTABLE_TEST_ASSERT(context,f.Cmd('A',{0x40,0}) && f.Put(Bytes(31,'a')).second==31); const auto first=f.Put({0x9B}); AT_PORTABLE_TEST_ASSERT(context,first.first<0 && first.second==0); f.Run(61000); AT_PORTABLE_TEST_ASSERT(context,f.Put({0x9B}).second==1); f.Run(2100000); const auto data=f.Get(33); Bytes expected(31,'a'); expected.insert(expected.end(),{0x9B,0x0A}); AT_PORTABLE_TEST_ASSERT(context,data.second==expected); return true;
}
bool ATTestAltirraModem1030CIOOverflow(ATPortableTestContext& context) {
	Machine f; f.Open(); f.Loopback(); AT_PORTABLE_TEST_ASSERT(context,f.Cmd('A',{0x20,0})); for (unsigned i=0;i<300;++i) f.Raw(uint8(i),false); AT_PORTABLE_TEST_ASSERT(context,f.Status()[0]&0x10); const auto data=f.Get(256); AT_PORTABLE_TEST_ASSERT(context,data.second.size()==255); for (unsigned i=0;i<data.second.size();++i) AT_PORTABLE_TEST_ASSERT(context,data.second[i]==uint8(i)); return true;
}
bool ATTestAltirraModem1030CIOIllegalCommand(ATPortableTestContext& context) {
	Machine f; f.Open(); f.Mem(7,1); auto result=f.Put({0x1B,'?'}); AT_PORTABLE_TEST_ASSERT(context,result.first==kATCIOStat_InvalidCmd && result.second==2 && (f.Status()[0]&1) && f.Status()[0]==0); return true;
}
bool ATTestAltirraModem1030CIOReopen(ATPortableTestContext& context) {
	Machine f; f.Open(); f.Loopback(); f.Mem(7,1); f.Put({0x1B,'A'}); AT_PORTABLE_TEST_ASSERT(context,f.CIO().OnCIOClose(1,1)==1 && f.Open()==1); AT_PORTABLE_TEST_ASSERT(context,f.Put({'?'}).first==1 && f.Status()[3]==1); return true;
}
bool ATTestAltirraModem1030CIOBreak(ATPortableTestContext& context) {
	Machine f; f.Open(); f.Mem(ATKernelSymbols::BRKKEY,0); AT_PORTABLE_TEST_ASSERT(context,f.Put({'a'}).first==kATCIOStat_Break && f.Get().first==kATCIOStat_Break); f.Mem(ATKernelSymbols::BRKKEY,0xFF); AT_PORTABLE_TEST_ASSERT(context,f.Get().first<0); return true;
}
bool ATTestAltirraModem1030Reinitialize(ATPortableTestContext& context) {
	for (unsigned type:{0U,1U,2U}) { auto settings=Settings(); settings.SetString("dialaddr",L"127.0.0.1"); Machine f(type,settings); f.Loopback(); f.Stop(); f.Restart(); ATPropertySet actual; f.device->GetSettings(actual); AT_PORTABLE_TEST_ASSERT(context,std::wstring(actual.GetString("dialaddr",L""))==L"127.0.0.1"); f.ClearProceed(); f.Raw('Y'); AT_PORTABLE_TEST_ASSERT(context,f.Proceed()); } return true;
}
bool ATTestAltirraModem1030CIOStatusFlags(ATPortableTestContext& context) {
	Machine f; f.Open(); for (const auto& pair:std::array<std::pair<uint8,uint8>,6>{{{'O',4},{'N',0},{'J',0x10},{'I',0},{'W',0xA0},{'X',0}}}) { AT_PORTABLE_TEST_ASSERT(context,f.Cmd(pair.first)); AT_PORTABLE_TEST_ASSERT(context,(f.Status()[1]&0xB4)==pair.second); } return true;
}
bool ATTestAltirraModem1030CIOHeavyOutput(ATPortableTestContext& context) {
	Machine f; f.Open(); f.Loopback(); AT_PORTABLE_TEST_ASSERT(context,f.Cmd('A',{0x10,'?'})); AT_PORTABLE_TEST_ASSERT(context,f.Put({0x1F,'a',0xFF,0x9B}).second==4); f.Run(130000); AT_PORTABLE_TEST_ASSERT(context,f.Get(2).second==Bytes({'a',0x9B})); return true;
}
bool ATTestAltirraModem1030CIOReset(ATPortableTestContext& context) {
	Machine f; f.Open(); f.Loopback(); f.Raw(0xA6,false); f.Put({'a'}); f.device->ColdReset(); AT_PORTABLE_TEST_ASSERT(context,f.Mem(0x400)==0 && f.Mem(0x401)==0 && f.Status()[0]==0 && !(f.Status()[1]&0x80)); f.Run(200000); AT_PORTABLE_TEST_ASSERT(context,f.Status()[2]==0 && f.Status()[3]==0); return true;
}
bool ATTestAltirraModem1030CIOClose(ATPortableTestContext& context) {
	Machine f; f.Open(); f.Loopback(); AT_PORTABLE_TEST_ASSERT(context,f.CIO().OnCIOClose(1,1)==1); f.ClearProceed(); f.Raw('W'); AT_PORTABLE_TEST_ASSERT(context,!f.Proceed()); return true;
}
bool ATTestAltirraModem1030InitIdempotent(ATPortableTestContext& context) {
	Machine f; f.device->Init(); f.Bind(*f.device); f.ClearProceed(); f.Raw('Y'); AT_PORTABLE_TEST_ASSERT(context,f.Proceed()); return true;
}
bool ATTestAltirraModem1030MissingServices(ATPortableTestContext& context) {
	for (unsigned type:{0U,1U,2U}) { vdrefptr<IATDevice> device; Definition(type)->mpFactoryFn(Settings(),~device); bool rejected=false; try { device->Init(); } catch (const MyError&) { rejected=true; } AT_PORTABLE_TEST_ASSERT(context,rejected); device->ColdReset(); device->Shutdown(); device->Shutdown(); } return true;
}
bool ATTestAltirraModem1030DirectDestruction(ATPortableTestContext& context) {
	for (unsigned type:{0U,1U,2U}) { Machine f(type); f.Stop(); vdrefptr<IATDevice> device; Definition(type)->mpFactoryFn(Settings(),~device); device->SetManager(&f.manager); f.Bind(*device); device->Init(); device->ColdReset(); auto *raw=static_cast<IATDeviceRawSIO *>(device->AsInterface(IATDeviceRawSIO::kTypeID)); raw->OnReceiveByte('Y',true,5966); raw->OnReceiveByte('O',true,5966); raw->OnReceiveByte('K',true,5966); device=nullptr; f.Run(1000000); f.host->mMachine.mChips.mPOKEY.SetCommandLine(true); AT_PORTABLE_TEST_ASSERT(context,!f.audio.tap && f.indicators.cleared); } return true;
}
bool ATTestAltirraModem1030CIOCarrierTimeout(ATPortableTestContext& context) {
	Machine f; f.Open(); f.Mem(7,1); AT_PORTABLE_TEST_ASSERT(context,f.Put({0x1B,'K',1,0x0B}).second==4); const auto waiting=f.Put({'a'}); AT_PORTABLE_TEST_ASSERT(context,waiting.first<0 && waiting.second==0); f.Run(470993*114); AT_PORTABLE_TEST_ASSERT(context,f.Cmd('E') && f.Put({'a'}).second==1 && !(f.Status()[1]&1)); return true;
}
bool ATTestAltirraModem1030ServiceRebind(ATPortableTestContext& context) {
	Machine replacement(1,Settings(),false); Machine f; AT_PORTABLE_TEST_ASSERT(context,f.FindT()>=0); f.CIO().InitCIO(replacement.hook->AsDeviceCIOManager()); AT_PORTABLE_TEST_ASSERT(context,f.FindT()<0 && replacement.FindT()>=0);
	f.Mem(0x401,0xA6); replacement.Mem(0x401,0x5A); AT_PORTABLE_TEST_ASSERT(context,f.Open()==1 && f.Put({'a'}).second==1 && f.Mem(0x401)==0xA6 && replacement.Mem(0x401)==1);
	static_cast<IATDeviceSIO *>(f.device->AsInterface(IATDeviceSIO::kTypeID))->InitSIO(&replacement.host->mManager); replacement.ClearProceed(); f.Raw('Y'); AT_PORTABLE_TEST_ASSERT(context,!replacement.Proceed()); replacement.Raw('Y'); AT_PORTABLE_TEST_ASSERT(context,replacement.Proceed()); return true;
}
