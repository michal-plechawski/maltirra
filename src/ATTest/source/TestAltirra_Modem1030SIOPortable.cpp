#include <at/attest/portabletest.h>
#include "modem1030portablefixture.h"
using namespace Modem1030Portable;
bool ATTestAltirraModem1030SIOResume(ATPortableTestContext& context) {
	for (unsigned type:{0U,1U,2U}) { Machine f(type); f.ClearProceed(); f.Raw('W'); AT_PORTABLE_TEST_ASSERT(context,!f.Proceed()); f.Raw('Y'); AT_PORTABLE_TEST_ASSERT(context,f.Proceed()); f.ClearProceed(); f.Raw('Z'); AT_PORTABLE_TEST_ASSERT(context,f.Proceed()); f.ClearProceed(); f.Raw('W'); AT_PORTABLE_TEST_ASSERT(context,!f.Proceed()); } return true;
}
bool ATTestAltirraModem1030SIORate(ATPortableTestContext& context) {
	for (uint32 rate:{5666U,5667U,5966U,6265U,6266U}) { Machine f; f.ClearProceed(); f.Raw('Y',true,rate); AT_PORTABLE_TEST_ASSERT(context,f.Proceed()==(rate>5666 && rate<6266)); } return true;
}
bool ATTestAltirraModem1030SIOLoopback(ATPortableTestContext& context) {
	for (unsigned type:{0U,1U,2U}) for (uint8 byte:{uint8(0),uint8(0xA6),uint8(0xFF)}) { Machine f(type); f.ReceiveClock(); f.Loopback(); f.Raw(byte,false); AT_PORTABLE_TEST_ASSERT(context,f.host->Collect(150000)==Bytes{byte}); } return true;
}
bool ATTestAltirraModem1030SIOCarrierIRQ(ATPortableTestContext& context) {
	for (unsigned type:{0U,1U,2U}) { Machine f(type); f.Raw('Y'); f.ClearInterrupt(); f.Raw('W'); AT_PORTABLE_TEST_ASSERT(context,f.Interrupt()); f.ClearInterrupt(); f.Raw('X'); AT_PORTABLE_TEST_ASSERT(context,f.Interrupt()); } return true;
}
bool ATTestAltirraModem1030SIOToneModes(ATPortableTestContext& context) {
	for (unsigned type:{0U,1U,2U}) { Machine f(type); f.Raw('Y'); f.Raw('O'); AT_PORTABLE_TEST_ASSERT(context,bool(f.audio.tap)==(type!=0)); f.ClearProceed(); f.Raw('W'); AT_PORTABLE_TEST_ASSERT(context,f.Proceed()==(type==0)); f.Raw('Q'); AT_PORTABLE_TEST_ASSERT(context,!f.audio.tap); } return true;
}
bool ATTestAltirraModem1030SIOColdReset(ATPortableTestContext& context) {
	for (unsigned type:{0U,1U,2U}) { Machine f(type); f.Loopback(); f.Raw(0xA6,false); f.device->ColdReset(); f.ReceiveClock(); AT_PORTABLE_TEST_ASSERT(context,f.host->Collect(200000).empty()); f.ClearProceed(); f.Raw('W'); AT_PORTABLE_TEST_ASSERT(context,!f.Proceed()); } return true;
}
bool ATTestAltirraModem1030EmulationLevels(ATPortableTestContext& context) {
	Machine f; AT_PORTABLE_TEST_ASSERT(context,f.FindT()>=0); auto settings=Settings(0,2); f.device->SetSettings(settings); AT_PORTABLE_TEST_ASSERT(context,f.FindT()<0); settings.SetUint32("emulevel",1); f.device->SetSettings(settings); AT_PORTABLE_TEST_ASSERT(context,f.FindT()>=0); settings.SetUint32("emulevel",0); f.device->SetSettings(settings); AT_PORTABLE_TEST_ASSERT(context,f.FindT()>=0); return true;
}
bool ATTestAltirraModem1030SIOHandlerFull(ATPortableTestContext& context) {
	Machine f(1,Settings(0,2)); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x3C,0xB30) && f.Mem(ATKernelSymbols::DSTATS)==1 && f.Transfer(0xB30)==Bytes(f.rom.begin()+0x1180,f.rom.begin()+0x1CB0)); return true;
}
bool ATTestAltirraModem1030SIOHandlerStub(ATPortableTestContext& context) {
	Machine f(1,Settings(0,1)); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x3C,0xB30) && f.Mem(ATKernelSymbols::DSTATS)==1); Bytes expected(0xB30); expected[0x0C]=0x60; AT_PORTABLE_TEST_ASSERT(context,f.Transfer(0xB30)==expected && !f.Accel(0x3B,0x2800)); return true;
}
bool ATTestAltirraModem1030SIOModemLink(ATPortableTestContext& context) {
	Machine f(1,Settings(0,2)); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x3B,0x2800) && f.Mem(ATKernelSymbols::DSTATS)==1 && f.Transfer(0x2800)==Bytes(f.rom.begin()+0x80,f.rom.end())); return true;
}
bool ATTestAltirraModem1030SIOBootStatus(ATPortableTestContext& context) {
	Machine f(1,Settings(0,2)); for (unsigned i=0;i<13;++i) AT_PORTABLE_TEST_ASSERT(context,!f.Accel(0x53,4,0x31)); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x53,4,0x31) && f.Transfer(4)==Bytes({0,0,0xE0,0})); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x52,128,0x31,1) && f.Transfer(128)==Bytes(f.rom.begin(),f.rom.begin()+128)); return true;
}
bool ATTestAltirraModem1030SIOBootReset(ATPortableTestContext& context) {
	Machine f(1,Settings(0,2)); for (unsigned i=0;i<13;++i) f.Accel(0x53,4,0x31); AT_PORTABLE_TEST_ASSERT(context,!f.Accel(0x50,4,0x31) && !f.Accel(0x52,128,0x31,1)); for (unsigned i=0;i<14;++i) f.Accel(0x53,4,0x31); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x52,128,0x31,2) && f.Mem(ATKernelSymbols::DSTATS)==0x8B); f.device->ColdReset(); AT_PORTABLE_TEST_ASSERT(context,!f.Accel(0x52,128,0x31,1)); return true;
}
bool ATTestAltirraModem1030SIOFirmwareMissing(ATPortableTestContext& context) {
	Machine f(1,Settings(0,2)); f.rom.clear(); f.Reload(); AT_PORTABLE_TEST_ASSERT(context,f.Firmware().GetFirmwareStatus()!=ATDeviceFirmwareStatus::OK); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x3B,0x2800) && f.Mem(ATKernelSymbols::DSTATS)==0x8B); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x3C,0xB30) && f.Mem(ATKernelSymbols::DSTATS)==0x8B); for (unsigned i=0;i<14;++i) f.Accel(0x53,4,0x31); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x52,128,0x31,1) && f.Mem(ATKernelSymbols::DSTATS)==0x8B); return true;
}
bool ATTestAltirraModem1030SIOBootstrapSuspended(ATPortableTestContext& context) {
	Machine f(1,Settings(0,2)); f.Raw('Y'); AT_PORTABLE_TEST_ASSERT(context,!f.Accel(0x3C,0xB30)); f.Raw('Z'); AT_PORTABLE_TEST_ASSERT(context,f.Accel(0x3C,0xB30)); return true;
}
bool ATTestAltirraModem1030SIOROMStream(ATPortableTestContext& context) {
	Machine f(1,Settings(0,2)); f.host->ReceiveClock(); f.host->Command(0x58,0x3C); const auto data=f.host->Collect(3500000); Bytes expected {'A','C'}; expected.insert(expected.end(),f.rom.begin()+0x1180,f.rom.begin()+0x1CB0); expected.push_back(ATComputeSIOChecksum(expected.data()+2,0xB30)); AT_PORTABLE_TEST_ASSERT(context,data==expected); return true;
}
