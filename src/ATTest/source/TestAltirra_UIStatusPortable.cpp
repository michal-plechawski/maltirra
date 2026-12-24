#include <at/attest/portabletest.h>
#include <uistatus.h>
#include <diskinterface.h>
#include <limits>
namespace {
struct Fixture { uint32 now=0; ATUIStatusModel model{[this] { return now; }}; void Frames(unsigned n) { while(n--) model.AdvanceFrame(); } };
}
bool ATTestAltirraUIStatusDefaults(ATPortableTestContext& context) {
	Fixture f; const auto& s=f.model.GetSnapshot(); for(unsigned i=0;i<15;++i) AT_PORTABLE_TEST_ASSERT(context,!s.disks[i].visible && s.disks[i].counter==i+1 && s.disks[i].leds==-1);
	AT_PORTABLE_TEST_ASSERT(context,!s.host.visible && !s.pcLink.visible && !s.ideVisible && !s.flashVisible && !s.cassetteVisible && !s.recordingVisible && s.errors.empty() && s.messagePriority==-1 && f.model.AllocateErrorSourceId()==1 && f.model.AllocateErrorSourceId()==2); return true;
}
bool ATTestAltirraUIStatusDiskColors(ATPortableTestContext& context) {
	Fixture f; const uint32 idle[]={0x91a100,0xd37040,0xd454cf,0x9266ff,0x4796ec,0x35ba61,0x6cb200,0xbb860e}; const uint32 active[]={0xffff67,0xffe7b7,0xffcbff,0xffddff,0xbeffff,0xacffd8,0xe3ff6f,0xfffd85};
	for(unsigned i=0;i<15;++i) { f.model.SetDiskMotorActivity(i,true); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().disks[i].color==idle[i%8] && !f.model.GetSnapshot().disks[i].active); f.model.SetStatusFlags(1U<<i); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().disks[i].active && f.model.GetSnapshot().disks[i].color==active[i%8]); f.model.SetStatusCounter(i,0xA6593775); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().disks[i].counter==0xA6593775); } return true;
}
bool ATTestAltirraUIStatusFlagHolds(ATPortableTestContext& context) {
	Fixture f; f.model.SetStatusFlags(3); f.model.ResetStatusFlags(1,2); f.model.ResetStatusFlags(2,1);
	f.Frames(1); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().disks[0].visible && f.model.GetSnapshot().disks[1].visible);
	f.Frames(1); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().disks[0].visible && !f.model.GetSnapshot().disks[1].visible);
	f.Frames(1); AT_PORTABLE_TEST_ASSERT(context,!f.model.GetSnapshot().disks[0].visible); return true;
}
bool ATTestAltirraUIStatusPulse(ATPortableTestContext& context) {
	Fixture f; f.model.PulseStatusFlags(0xFFFFFFFF); f.Frames(1); for(const auto& disk:f.model.GetSnapshot().disks) AT_PORTABLE_TEST_ASSERT(context,disk.active);
	f.Frames(1); for(const auto& disk:f.model.GetSnapshot().disks) AT_PORTABLE_TEST_ASSERT(context,!disk.active); AT_PORTABLE_TEST_ASSERT(context,!f.model.GetSnapshot().cassetteActive); return true;
}
bool ATTestAltirraUIStatusHoldCancellation(ATPortableTestContext& context) {
	Fixture f; f.model.PulseStatusFlags(1); f.model.ResetStatusFlags(1,0); f.Frames(3); AT_PORTABLE_TEST_ASSERT(context,!f.model.GetSnapshot().disks[0].visible);
	f.model.ResetStatusFlags(1,0xFFFFFFFF); f.Frames(3); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().disks[0].active); return true;
}
bool ATTestAltirraUIStatusInvalidIndices(ATPortableTestContext& context) {
	Fixture f; for(uint32 i:{15U,16U,31U,32U,0xFFFFFFFFU}) { f.model.SetStatusCounter(i,7); f.model.SetDiskLEDState(i,1); f.model.SetDiskMotorActivity(i,true); f.model.SetDiskErrorState(i,true); }
	f.model.SetStatusFlags(0xFFFE8000); f.Frames(2); for(unsigned i=0;i<15;++i) AT_PORTABLE_TEST_ASSERT(context,!f.model.GetSnapshot().disks[i].visible && f.model.GetSnapshot().disks[i].counter==i+1); return true;
}
bool ATTestAltirraUIStatusDiskErrors(ATPortableTestContext& context) {
	Fixture f; f.model.SetDiskErrorState(0,true); f.now=499; f.model.Poll(); AT_PORTABLE_TEST_ASSERT(context,!f.model.GetSnapshot().disks[0].visible);
	f.now=500; f.model.Poll(); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().disks[0].visible && f.model.GetSnapshot().disks[0].active);
	f.model.SetDiskMotorActivity(0,true); f.now=1000; f.model.Poll(); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().disks[0].visible && !f.model.GetSnapshot().disks[0].active); return true;
}
bool ATTestAltirraUIStatusDiskSegments(ATPortableTestContext& context) {
	Fixture f; f.model.SetDiskLEDState(14,0x3F06); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().disks[14].visible && !f.model.GetSnapshot().disks[14].counterVisible && f.model.GetSnapshot().disks[14].leds==0x3F06);
	f.model.SetDiskMotorActivity(14,true); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().disks[14].counterVisible); f.model.SetDiskMotorActivity(14,false); f.model.SetDiskLEDState(14,-1); AT_PORTABLE_TEST_ASSERT(context,!f.model.GetSnapshot().disks[14].visible); return true;
}
bool ATTestAltirraUIStatusHostActivity(ATPortableTestContext& context) {
	Fixture f; f.model.SetHActivity(false); f.model.SetHActivity(true); f.Frames(5); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().host.read==2 && f.model.GetSnapshot().host.write==2);
	f.Frames(1); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().host.read==1 && f.model.GetSnapshot().host.write==1); f.Frames(24); AT_PORTABLE_TEST_ASSERT(context,!f.model.GetSnapshot().host.visible); return true;
}
bool ATTestAltirraUIStatusPCLink(ATPortableTestContext& context) {
	Fixture f; f.model.SetPCLinkActivity(true); f.Frames(10); f.model.SetPCLinkActivity(false); f.Frames(20); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().pcLink.visible && f.model.GetSnapshot().pcLink.read==1 && !f.model.GetSnapshot().pcLink.write); f.Frames(10); AT_PORTABLE_TEST_ASSERT(context,!f.model.GetSnapshot().pcLink.visible); return true;
}
bool ATTestAltirraUIStatusIDE(ATPortableTestContext& context) {
	Fixture f; f.model.SetIDEActivity(true,123); f.model.SetIDEActivity(false,123); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().ideText==L"W123"); f.Frames(3); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().ideVisible); f.Frames(1); AT_PORTABLE_TEST_ASSERT(context,!f.model.GetSnapshot().ideVisible);
	f.model.SetIDEActivity(false,0xFFFFFFFF); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().ideVisible && f.model.GetSnapshot().ideText==L"R4294967295"); return true;
}
bool ATTestAltirraUIStatusFlashAndCartridge(ATPortableTestContext& context) {
	Fixture f; f.model.SetFlashWriteActivity(); f.Frames(19); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().flashVisible); f.Frames(1); AT_PORTABLE_TEST_ASSERT(context,!f.model.GetSnapshot().flashVisible);
	f.model.SetCartridgeActivity(0x123456,-1); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().cartridgeColors[0]==0x123456 && f.model.GetSnapshot().cartridgeColors[1]==-1); return true;
}
bool ATTestAltirraUIStatusCassetteFormatting(ATPortableTestContext& context) {
	Fixture f; f.model.SetCassettePosition(0,100,false,true); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().cassetteText==L"00:00:00 [0%] Play");
	f.model.SetCassettePosition(3661.6f,7323.2f,true,false); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().cassetteText==L"01:01:02 [50%] T-REC" && f.model.GetSnapshot().cassetteRecord);
	f.model.SetCassettePosition(3661.6f,14646.4f,false,true); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().cassetteText==L"01:01:02 [25%] Play" && !f.model.GetSnapshot().cassetteRecord); return true;
}
bool ATTestAltirraUIStatusCassetteTail(ATPortableTestContext& context) {
	Fixture f; f.model.SetCassetteIndicatorVisible(true); f.Frames(1); f.model.SetCassetteIndicatorVisible(false); f.Frames(59); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().cassetteVisible); f.Frames(1); AT_PORTABLE_TEST_ASSERT(context,!f.model.GetSnapshot().cassetteVisible);
	f.model.PulseStatusFlags(0x10000); f.Frames(1); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().cassetteActive); f.Frames(1); AT_PORTABLE_TEST_ASSERT(context,!f.model.GetSnapshot().cassetteActive && f.model.GetSnapshot().cassetteVisible); return true;
}
bool ATTestAltirraUIStatusRecording(ATPortableTestContext& context) {
	Fixture f; f.model.SetRecordingPosition(3661.6f,1023,false); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().recordingText==L"R01:01:02 (0K)"); f.model.SetRecordingPosition(10,1048575,false); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().recordingText==L"R00:00:10 (1023K)"); f.model.SetRecordingPosition(10,1048576,false); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().recordingText==L"R00:00:10 (1.0M)"); f.model.SetRecordingPosition(); AT_PORTABLE_TEST_ASSERT(context,!f.model.GetSnapshot().recordingVisible); return true;
}
bool ATTestAltirraUIStatusRecordingPause(ATPortableTestContext& context) {
	Fixture f; f.model.SetRecordingPosition(10,2*1048576,false); f.model.SetRecordingPositionPaused(); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().recordingText==L"Paused 00:00:10 (2.0M)"); f.model.SetRecordingPositionPaused(); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().recordingText==L"Paused 00:00:10 (2.0M)"); return true;
}
bool ATTestAltirraUIStatusNumericLimits(ATPortableTestContext& context) {
	Fixture f; f.model.SetCassettePosition(std::numeric_limits<float>::quiet_NaN(),0,false,true); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().cassetteText==L"00:00:00 [0%] Play");
	f.model.SetRecordingPosition(-1,-1,false); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().recordingText==L"R00:00:00 (0K)");
	f.model.SetRecordingPosition(std::numeric_limits<float>::max(),std::numeric_limits<sint64>::max(),false); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().recordingVisible && f.model.GetSnapshot().recordingText.find(L"M)")!=VDStringW::npos); return true;
}
bool ATTestAltirraUIStatusMessagePriority(ATPortableTestContext& context) {
	Fixture f; using P=IATUIRenderer::StatusPriority; f.model.SetStatusMessage(L"status"); f.model.SetModemConnection("modem"); f.model.SetMessage(P::Prompt,L"prompt"); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().message==L"prompt"); f.model.ClearMessage(P::Prompt); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().message==L"modem"); f.model.SetModemConnection(nullptr); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().message==L"status"); f.model.SetMessage(P::Status,nullptr); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().messagePriority==-1); f.model.SetMessage(P(99),L"invalid"); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().message.empty()); return true;
}
bool ATTestAltirraUIStatusMessageExpiry(ATPortableTestContext& context) {
	Fixture f; f.model.SetStatusMessage(L"first"); f.now=1499; f.model.Poll(); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().message==L"first"); f.model.SetStatusMessage(L"second"); f.now=1500; f.model.Poll(); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().message==L"second"); f.now=2999; f.model.Poll(); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().message.empty()); return true;
}
bool ATTestAltirraUIStatusErrorSources(ATPortableTestContext& context) {
	Fixture f; const auto a=f.model.AllocateErrorSourceId(),b=f.model.AllocateErrorSourceId(); f.model.ReportError(a,L"A"); f.model.ReportError(b,L"B"); f.model.ReportError(0,L"unscoped"); f.model.ClearErrors(0); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().errors.size()==3); f.model.ClearErrors(a); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().errors.size()==2 && f.model.GetSnapshot().errors.front().text==L"B"); return true;
}
bool ATTestAltirraUIStatusErrorCapacity(ATPortableTestContext& context) {
	Fixture f; for(unsigned i=1;i<=12;++i) f.model.ReportError(i,VDStringW().sprintf(L"Error %u",i).c_str()); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().errors.size()==10 && f.model.GetSnapshot().errors.front().source==3 && f.model.GetSnapshot().errors.back().source==12); return true;
}
bool ATTestAltirraUIStatusClockWrap(ATPortableTestContext& context) {
	Fixture f; f.now=0xFFFFF000; f.model.ReportError(1,L"wrap"); f.model.SetStatusMessage(L"status"); f.now+=1499; f.model.Poll(); AT_PORTABLE_TEST_ASSERT(context,!f.model.GetSnapshot().message.empty()); ++f.now; f.model.Poll(); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().message.empty()); f.now=0xFFFFF000U+7999U; f.model.Poll(); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().errors.size()==1); ++f.now; f.model.Poll(); AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().errors.empty()); return true;
}
bool ATTestAltirraUIStatusPollDoesNotAdvance(ATPortableTestContext& context) {
	Fixture f; f.model.PulseStatusFlags(1); f.model.SetHActivity(true); f.model.SetFlashWriteActivity(); for(unsigned i=0;i<100;++i) { f.now+=100; f.model.Poll(); } AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().disks[0].active && f.model.GetSnapshot().host.write==2 && f.model.GetSnapshot().flashVisible); f.Frames(30); AT_PORTABLE_TEST_ASSERT(context,!f.model.GetSnapshot().disks[0].visible && !f.model.GetSnapshot().host.visible && !f.model.GetSnapshot().flashVisible); return true;
}
bool ATTestAltirraUIStatusDiskInterface(ATPortableTestContext& context) {
	Fixture f; ATDiskInterface disk; unsigned breaks=0; const uint32 source=f.model.AllocateErrorSourceId();
	ATDiskInterfaceConnections c;
	c.mpSetDiskErrorState=[&](uint32 i,bool v) { f.model.SetDiskErrorState(i,v); };
	c.mpSetDiskMotorActivity=[&](uint32 i,bool v) { f.model.SetDiskMotorActivity(i,v); };
	c.mpSetStatusCounter=[&](uint32 i,uint32 v) { f.model.SetStatusCounter(i,v); };
	c.mpSetStatusFlags=[&](uint32 flags) { f.model.SetStatusFlags(flags); };
	c.mpResetStatusFlags=[&](uint32 flags,uint32 hold) { f.model.ResetStatusFlags(flags,hold); };
	c.mpSetDiskLEDState=[&](uint32 i,sint32 v) { f.model.SetDiskLEDState(i,v); };
	c.mpReportError=[&](const wchar_t *text) { f.model.ReportError(source,text); };
	c.mpOnSectorBreakpoint=[&] { ++breaks; };
	disk.Init(3,std::move(c)); disk.CreateDisk(720,3,128); disk.SetShowSectorCounter(true);
	disk.SetShowMotorActive(true); disk.SetShowActivity(true,720); disk.SetShowLEDReadout(0x3F06);
	AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().disks[3].counter==720 && f.model.GetSnapshot().disks[3].leds==0x3F06 && f.model.GetSnapshot().disks[3].active);
	disk.SetShowActivity(false,0,2); disk.SetShowMotorActive(false); disk.SetShowLEDReadout(-1); f.Frames(2);
	AT_PORTABLE_TEST_ASSERT(context,f.model.GetSnapshot().disks[3].visible); f.Frames(1); AT_PORTABLE_TEST_ASSERT(context,!f.model.GetSnapshot().disks[3].visible);
	disk.SetSectorBreakpoint(7); disk.CheckSectorBreakpoint(7); AT_PORTABLE_TEST_ASSERT(context,breaks==1); return true;
}
