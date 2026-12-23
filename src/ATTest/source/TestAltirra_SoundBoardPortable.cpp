#include <at/attest/portabletest.h>
#include "soundboardportablefixture.h"
using namespace SoundBoardPortable;
bool ATTestAltirraSoundBoardInterfaces(ATPortableTestContext& context) {
	Machine f; ATDeviceInfo info {}; f.device->GetDeviceInfo(info); AT_PORTABLE_TEST_ASSERT(context,info.mpDef==&g_ATDeviceDefSoundBoard && f.device->RequiresStereoMixingNow());
	for (uint32 id:{uint32(IATDeviceScheduling::kTypeID),uint32(IATDeviceAudioOutput::kTypeID),uint32(IATDeviceMemMap::kTypeID),uint32(IATDeviceU1MBControllable::kTypeID)}) AT_PORTABLE_TEST_ASSERT(context,f.device->AsInterface(id)); AT_PORTABLE_TEST_ASSERT(context,!f.device->AsInterface(0x12345678)); return true;
}
bool ATTestAltirraSoundBoardFactorySettings(ATPortableTestContext& context) {
	for (uint32 v:{110U,120U,200U}) { Machine f(v,0xD700,false); ATPropertySet p; f.device->GetSettings(p); AT_PORTABLE_TEST_ASSERT(context,p.GetUint32("version")==v && p.GetUint32("base")==0xD700); } return true;
}
bool ATTestAltirraSoundBoardIdentity(ATPortableTestContext& context) {
	for (uint32 v:{110U,120U,200U}) { Machine f(v); const uint8 r=v==200 ? 0x1D : 0; AT_PORTABLE_TEST_ASSERT(context,f.Read(r)==0x53 && f.Read(r+1)==0x42 && f.Read(r+2)==(v==200 ? 0x20 : 1)); if (v!=200) AT_PORTABLE_TEST_ASSERT(context,f.Read(3)==(v==110 ? 1 : 2)); VDStringW text; f.device->GetSettingsBlurb(text); AT_PORTABLE_TEST_ASSERT(context,std::wstring(text.c_str()).find(L"$D2C0")!=std::wstring::npos); } return true;
}
bool ATTestAltirraSoundBoardMappings(ATPortableTestContext& context) {
	for (uint32 v:{110U,120U,200U}) for (uint32 base:{0xD280U,0xD2C0U,0xD500U,0xD600U,0xD700U}) { Machine f(v,base); uint32 lo=0,hi=0; const uint8 r=v==200 ? 0x1D : 0; AT_PORTABLE_TEST_ASSERT(context,f.Read(r)==0x53 && f.device->GetMappedRange(0,lo,hi) && lo==base && hi>=base+(v==200 ? 0x20 : 0x40) && hi<=((base&0xFF00)+0x100) && !f.device->GetMappedRange(1,lo,hi)); const unsigned range=v==200 ? 0x20 : 0x40; AT_PORTABLE_TEST_ASSERT(context,f.Mem(base-1)==0xEA && f.Mem(base+range)==0xEA); f.Mem(base-1,0xA6); f.Mem(base+range,0x37); AT_PORTABLE_TEST_ASSERT(context,f.Mem(base-1)==0xA6 && f.Mem(base+range)==0x37); } return true;
}
bool ATTestAltirraSoundBoardDisabledMapping(ATPortableTestContext& context) {
	Machine f; f.device->SetMemBase(0); uint32 lo=0,hi=0; AT_PORTABLE_TEST_ASSERT(context,!f.device->GetMappedRange(0,lo,hi) && f.Mem(0xD2C0)==0xEA); f.device->SetMemBase(0xD700); f.address=0xD700; AT_PORTABLE_TEST_ASSERT(context,f.Read(0)==0x53); return true;
}
bool ATTestAltirraSoundBoardU1MBMapping(ATPortableTestContext& context) {
	for (uint32 v:{110U,120U}) { Machine f(v); f.device->SetU1MBControl(kATU1MBControl_SoundBoardBase,0xD280); f.address=0xD280; uint32 lo=0,hi=0; AT_PORTABLE_TEST_ASSERT(context,f.Read(0)==0x53 && f.Mem(0xD2C0)==0xEA && f.device->GetMappedRange(0,lo,hi) && lo==0xD280); ATPropertySet p; f.device->GetSettings(p); AT_PORTABLE_TEST_ASSERT(context,p.GetUint32("base")==0xD2C0); f.device->SetU1MBControl(kATU1MBControl_SoundBoardBase,0); AT_PORTABLE_TEST_ASSERT(context,f.Read(0)==0xEA && !f.device->GetMappedRange(0,lo,hi)); f.device->SetU1MBControl(kATU1MBControl_SoundBoardBase,-1); f.address=0xD2C0; AT_PORTABLE_TEST_ASSERT(context,f.Read(0)==0x53); } return true;
}
bool ATTestAltirraSoundBoardV2U1MB(ATPortableTestContext& context) {
	Machine f(200); f.device->SetU1MBControl(kATU1MBControl_SoundBoardBase,0); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x1D)==0x53); f.device->SetU1MBControl(kATU1MBControl_SoundBoardBase,0xD280); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x1D)==0x53 && f.Mem(0xD29D)==0xEA); return true;
}
bool ATTestAltirraSoundBoardSRAM(ATPortableTestContext& context) {
	for (uint32 v:{110U,120U,200U}) { Machine f(v); const uint32 mask=v==200 ? 0x1FFFFF : 0x7FFFF; AT_PORTABLE_TEST_ASSERT(context,f.Dump(0,4)==Bytes(4,0)); f.Load(mask,{0xA6,0xFF,0x37}); AT_PORTABLE_TEST_ASSERT(context,f.Dump(mask,3)==Bytes({0xA6,0xFF,0x37}) && f.Dump(0,2)==Bytes({0xFF,0x37})); f.Load(0x12345,{0x19,0xA7}); f.LoadAddress(0x12345); AT_PORTABLE_TEST_ASSERT(context,f.Debug(0x13)==0x19 && f.Debug(0x13)==0x19 && f.Read(0x13)==0x19 && f.Read(0x13)==0xA7); } return true;
}
bool ATTestAltirraSoundBoardWarmColdReset(ATPortableTestContext& context) {
	for (uint32 v:{110U,120U,200U}) { Machine f(v); f.Load(0x100,{0xA6,0x37}); f.Voice(0); f.Run(100); f.device->WarmReset(); AT_PORTABLE_TEST_ASSERT(context,f.Dump(0x100,2)==Bytes({0xA6,0x37}) && !f.target.level); if (v==200) AT_PORTABLE_TEST_ASSERT(context,f.Read(15)==0); f.device->ColdReset(); AT_PORTABLE_TEST_ASSERT(context,f.Dump(0x100,2)==Bytes(2,0)); } return true;
}
bool ATTestAltirraSoundBoardRegistersV2(ATPortableTestContext& context) {
	Machine f(200); for (uint8 ch=0;ch<32;++ch) { f.Voice(ch,0x10000+ch*17,uint16(ch*13+1),uint16(ch*7),uint16(ch*811+1),uint8(ch*3),uint8(ch*5),0); f.Word(11,uint16(ch*19)); f.Word(13,uint16(ch*23)); }
	for (uint8 ch=0;ch<32;++ch) { f.Select(ch); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x14)==ch && f.Read(0)==uint8(ch*17) && f.Read(2)==1 && f.Read(3)==uint8(ch*13+1) && f.Read(5)==uint8(ch*7) && f.Read(9)==ch*3 && f.Read(10)==ch*5 && f.Read(11)==uint8(ch*19) && f.Read(13)==uint8(ch*23)); } f.Select(255); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x14)==31); return true;
}
bool ATTestAltirraSoundBoardChannelCount(ATPortableTestContext& context) {
	Machine f(200); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x16)==5); for (uint8 n:{uint8(0),uint8(7),uint8(8),uint8(16),uint8(31),uint8(32),uint8(255)}) { f.Write(0x16,n); AT_PORTABLE_TEST_ASSERT(context,f.Read(0x16)==std::min<uint8>(n,31)); } return true;
}
bool ATTestAltirraSoundBoardVersionRAM(ATPortableTestContext& context) {
	Machine f(120); f.Load(0,{0xA6}); f.Version(200); AT_PORTABLE_TEST_ASSERT(context,f.Dump(0x80000,1)==Bytes{0xA6}); f.Load(0x180000,{0x37}); f.Select(31); f.Version(110); f.Version(200); AT_PORTABLE_TEST_ASSERT(context,f.Dump(0x180000,1)==Bytes{0x37} && f.Read(0x14)==7); return true;
}
bool ATTestAltirraSoundBoardMultiplier(ATPortableTestContext& context) {
	Machine f(120); AT_PORTABLE_TEST_ASSERT(context,f.Multiply(0,0x8000,0x8000)==0x40000000 && f.Multiply(0,0xFFFF,2)==0xFFFFFFFE && f.Multiply(0,0x7FFF,0x7FFF)==0x3FFF0001 && f.Multiply(0,0,0x1234)==0); return true;
}
bool ATTestAltirraSoundBoardAccumulatorWrap(ATPortableTestContext& context) {
	Machine f(120); AT_PORTABLE_TEST_ASSERT(context,f.Multiply(0,0x8000,0x8000)==0x40000000); for (uint32 expected:{0x80000000U,0xC0000000U,0U}) AT_PORTABLE_TEST_ASSERT(context,f.Multiply(1,0x8000,0x8000)==expected); return true;
}
bool ATTestAltirraSoundBoardSignedDivision(ATPortableTestContext& context) {
	Machine f(120); AT_PORTABLE_TEST_ASSERT(context,f.Multiply(2,0xFFFF,2)==0xFFFF8000 && f.Multiply(2,1,2)==0x8000 && f.Multiply(2,0x8000,1)==0x80000000 && f.Multiply(2,0x8000,0xFFFF)==0x7FFFFFFF && f.Multiply(2,1,0)==0x7FFFFFFF && f.Multiply(2,0xFFFF,0)==0x80000000); return true;
}
bool ATTestAltirraSoundBoardUnsignedDivision(ATPortableTestContext& context) {
	Machine f(120); AT_PORTABLE_TEST_ASSERT(context,f.Multiply(4,0xFFFF,1)==0xFFFF0000 && f.Multiply(4,0xFFFF,0xFFFF)==0x10000 && f.Multiply(4,0x8000,0xFFFF)==0x8000 && f.Multiply(4,0x1234,0)==0xFFFFFFFF); return true;
}
bool ATTestAltirraSoundBoardLegacyMultiplierAbsent(ATPortableTestContext& context) {
	Machine f(110); AT_PORTABLE_TEST_ASSERT(context,f.Multiply(0,2,3)==0xFFFFFFFF); return true;
}
bool ATTestAltirraSoundBoardInitIdempotent(ATPortableTestContext& context) {
	Machine f; f.Load(0,{0xA6}); f.device->Init(); AT_PORTABLE_TEST_ASSERT(context,f.Dump(0,1)==Bytes{0xA6}); f.Stop(); const auto bit=f.irq.AllocateIRQ(); f.irq.FreeIRQ(bit); AT_PORTABLE_TEST_ASSERT(context,bit==(1U<<16)); return true;
}
bool ATTestAltirraSoundBoardUninitialized(ATPortableTestContext& context) {
	Machine f(120,0xD2C0,false); f.device->ColdReset(); f.device->WarmReset(); f.device->Shutdown(); f.device->Shutdown(); ATSyncAudioMixInfo m {}; f.device->WriteAudio(m); AT_PORTABLE_TEST_ASSERT(context,!f.host.mAudio.mpSource && !f.target.level); return true;
}
bool ATTestAltirraSoundBoardMissingServices(ATPortableTestContext& context) {
	for (unsigned missing=0;missing<4;++missing) { Machine f(120,0xD2C0,false); f.device->SetManager(&f.manager); f.Bind(*f.device); if (missing==0) f.manager.RegisterService<ATIRQController>(nullptr); if (missing==1) f.device->InitScheduling(nullptr,nullptr); if (missing==2) f.device->InitMemMap(nullptr); if (missing==3) f.device->InitAudioOutput(nullptr); bool rejected=false; try { f.device->Init(); } catch (const MyError&) { rejected=true; } AT_PORTABLE_TEST_ASSERT(context,rejected); } return true;
}
bool ATTestAltirraSoundBoardAudioRebind(ATPortableTestContext& context) {
	CovoxAudioHost other; Machine f; f.device->InitAudioOutput(&other); AT_PORTABLE_TEST_ASSERT(context,!f.host.mAudio.mpSource && other.mpSource==static_cast<IATSyncAudioSource *>(f.device.get()) && f.host.mAudio.mRemoves==1 && other.mAdds==1); f.Stop(); AT_PORTABLE_TEST_ASSERT(context,!other.mpSource && other.mRemoves==1); return true;
}
bool ATTestAltirraSoundBoardMemoryRebind(ATPortableTestContext& context) {
	auto other=std::make_unique<CovoxPortableHost>(); Machine f; f.device->InitMemMap(&other->mMemory); AT_PORTABLE_TEST_ASSERT(context,f.Read(0)==0xEA && other->mMemory.ReadByte(0xD2C0)==0x53); f.Stop(); AT_PORTABLE_TEST_ASSERT(context,other->mMemory.ReadByte(0xD2C0)==0xEA); return true;
}
bool ATTestAltirraSoundBoardServicesIdempotent(ATPortableTestContext& context) {
	Machine f; f.Bind(*f.device); AT_PORTABLE_TEST_ASSERT(context,f.host.mAudio.mAdds==1 && f.Read(0)==0x53); return true;
}
bool ATTestAltirraSoundBoardReinitialize(ATPortableTestContext& context) {
	Machine f(200,0xD700); f.Stop(); f.Restart(); ATPropertySet p; f.device->GetSettings(p); AT_PORTABLE_TEST_ASSERT(context,p.GetUint32("version")==200 && p.GetUint32("base")==0xD700 && f.Read(0x1D)==0x53 && f.host.mAudio.mAdds==2 && f.host.mAudio.mRemoves==1); f.Load(0,{0xA6}); AT_PORTABLE_TEST_ASSERT(context,f.Dump(0,1)==Bytes{0xA6}); return true;
}
bool ATTestAltirraSoundBoardDirectDestruction(ATPortableTestContext& context) {
	Machine f; f.Stop(); vdrefptr<IATDevice> d; g_ATDeviceDefSoundBoard.mpFactoryFn(Settings(200),~d); f.device=static_cast<ATSoundBoardEmulator *>(d.get()); d=nullptr; f.device->SetManager(&f.manager); f.Bind(*f.device); f.device->Init(); f.Write(0x15,0x40); f.Voice(0,0,2,0,0x8000,0,0,0x41); f.device=nullptr; f.Run(100); AT_PORTABLE_TEST_ASSERT(context,!f.target.level && !f.host.mAudio.mpSource && f.Read(0x1D)==0xEA); const auto bit=f.irq.AllocateIRQ(); f.irq.FreeIRQ(bit); AT_PORTABLE_TEST_ASSERT(context,bit==(1U<<16)); return true;
}
bool ATTestAltirraSoundBoardClockRebind(ATPortableTestContext& context) {
	ATScheduler other; Machine f(200); f.Write(0x15,0x40); f.Voice(0,0,2,0,0x8000,0,0,0x41); f.Run(6);
	f.device->InitScheduling(&other,nullptr); f.device->InitScheduling(&other,nullptr); f.Run(100);
	AT_PORTABLE_TEST_ASSERT(context,!f.target.level);
	for(unsigned i=0;i<17;++i) ATSCHEDULER_ADVANCE(&other);
	AT_PORTABLE_TEST_ASSERT(context,!f.target.level); ATSCHEDULER_ADVANCE(&other);
	AT_PORTABLE_TEST_ASSERT(context,f.target.level); f.Stop();
	for(unsigned i=0;i<100;++i) ATSCHEDULER_ADVANCE(&other);
	AT_PORTABLE_TEST_ASSERT(context,!f.target.level); return true;
}
bool ATTestAltirraSoundBoardClockRequired(ATPortableTestContext& context) {
	Machine f; bool rejected=false; try { f.device->InitScheduling(nullptr,nullptr); } catch(const MyError&) { rejected=true; }
	AT_PORTABLE_TEST_ASSERT(context,rejected); f.Run(12); AT_PORTABLE_TEST_ASSERT(context,f.Read(0)==0x53); return true;
}
