#include <at/attest/portabletest.h>
#include "sx212portablefixture.h"
using namespace SX212Portable;
bool ATTestAltirraSX212SIOEcho(ATPortableTestContext& context) {
	for (uint32 rate:{1491U,5966U}) { Machine f; f.device->SetSettings(Settings(0,2)); f.Motor(true); f.ReceiveClock(rate); f.Raw('A',rate); AT_PORTABLE_TEST_ASSERT(context,f.Collect(150000)==Bytes{'A'}); } return true;
}
bool ATTestAltirraSX212SIORateBounds(ATPortableTestContext& context) {
	for (uint32 rate:{1416U,1417U,1566U,1567U,5666U,5667U,6265U,6266U}) { Machine f; f.device->SetSettings(Settings(0,2)); f.Motor(true); f.ReceiveClock(rate<2000 ? 1491 : 5966); f.Raw('A',rate); const bool valid=(rate>1416 && rate<1567)||(rate>5666 && rate<6266); AT_PORTABLE_TEST_ASSERT(context,f.Collect(150000)==(valid ? Bytes{'A'} : Bytes{})); } return true;
}
bool ATTestAltirraSX212SIOMotor(ATPortableTestContext& context) {
	Machine f; f.device->SetSettings(Settings(0,2)); f.ReceiveClock(); f.Raw('A'); AT_PORTABLE_TEST_ASSERT(context,f.Collect(100000).empty()); f.Motor(true); f.Raw('A'); AT_PORTABLE_TEST_ASSERT(context,f.Collect(100000)==Bytes{'A'}); f.Motor(false); f.Raw('T'); AT_PORTABLE_TEST_ASSERT(context,f.Collect(100000).empty()); return true;
}
bool ATTestAltirraSX212SIOInitialMotor(ATPortableTestContext& context) {
	Machine f(Settings(0,2),false); f.Motor(true); f.device->SetManager(&f.manager); f.Bind(*f.device); f.device->Init(); f.device->ColdReset(); f.ReceiveClock(); f.Raw('A'); AT_PORTABLE_TEST_ASSERT(context,f.Collect(100000)==Bytes{'A'}); return true;
}
bool ATTestAltirraSX212SIOSpeedLine(ATPortableTestContext& context) {
	Machine f; f.device->SetSettings(Settings(0,2)); f.Motor(true); AT_PORTABLE_TEST_ASSERT(context,!f.LineHigh(false)); f.Raw('A',5966); AT_PORTABLE_TEST_ASSERT(context,f.LineHigh(false)); f.Raw('A',1491); AT_PORTABLE_TEST_ASSERT(context,!f.LineHigh(false)); f.device->ColdReset(); AT_PORTABLE_TEST_ASSERT(context,!f.LineHigh(false) && f.LineHigh(true)); return true;
}
bool ATTestAltirraSX212SIOCommandLine(ATPortableTestContext& context) {
	Machine f; f.device->SetSettings(Settings(0,2)); f.Motor(true); f.ReceiveClock(); f.Raw('A',1491,true); AT_PORTABLE_TEST_ASSERT(context,f.Collect(100000)==Bytes{'A'}); return true;
}
bool ATTestAltirraSX212SIOModeIsolation(ATPortableTestContext& context) {
	Machine f; f.Motor(true); f.ReceiveClock(); f.Raw('A'); AT_PORTABLE_TEST_ASSERT(context,f.Collect(100000).empty()); f.device->SetSettings(Settings(0,2)); f.Raw('A'); AT_PORTABLE_TEST_ASSERT(context,f.Collect(100000)==Bytes{'A'}); f.device->SetSettings(Settings()); f.Raw('T'); AT_PORTABLE_TEST_ASSERT(context,f.Collect(100000).empty()); return true;
}
bool ATTestAltirraSX212SIORebind(ATPortableTestContext& context) {
	Machine other(Settings(),false); Machine f; f.device->SetSettings(Settings(0,2)); static_cast<IATDeviceSIO *>(f.device->AsInterface(IATDeviceSIO::kTypeID))->InitSIO(&other.host->mManager); f.Motor(true); other.Motor(true); other.ReceiveClock(); f.Raw('A'); AT_PORTABLE_TEST_ASSERT(context,other.Collect(100000).empty()); other.Raw('A'); f.Run(100000); AT_PORTABLE_TEST_ASSERT(context,other.Collect(100000)==Bytes{'A'}); return true;
}
