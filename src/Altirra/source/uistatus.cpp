// Device-indicator timing and formatting extracted from the Windows HUD.
// Copyright (C) 2008-2024 Avery Lee. GPL v2 or later; see COPYING.
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
#include <vd2/system/math.h>
#include <vd2/system/text.h>
#include <vd2/system/time.h>
#include "uistatus.h"

namespace {
	constexpr uint32 kDiskColors[8][2]={{0x91a100,0xffff67},{0xd37040,0xffe7b7},{0xd454cf,0xffcbff},{0x9266ff,0xffddff},{0x4796ec,0xbeffff},{0x35ba61,0xacffd8},{0x6cb200,0xe3ff6f},{0xbb860e,0xfffd85}};
	int Seconds(float value) { return !std::isfinite(value) || value<=0 ? 0 : double(value)>=std::numeric_limits<int>::max() ? std::numeric_limits<int>::max() : VDRoundToInt(value); }
	uint8 Level(uint8 counter) { return counter>=25 ? 2 : counter ? 1 : 0; }
}
ATUIStatusModel::ATUIStatusModel(vdfunction<uint32()> clock) : mClock(std::move(clock)) {
	if(!mClock) mClock=[] { return VDGetCurrentTick(); };
	for(unsigned i=0;i<15;++i) mView.disks[i].counter=i+1;
	RefreshDisks();
}
void ATUIStatusModel::SetStatusFlags(uint32 flags) { mFlags|=flags&kValidFlags; mShownFlags=mFlags|mHoldFlags; RefreshDisks(); }
void ATUIStatusModel::ResetStatusFlags(uint32 flags,uint32 hold) {
	flags&=kValidFlags; mFlags&=~flags;
	if(hold) mHoldFlags|=flags; else mHoldFlags&=~flags;
	for(unsigned i=0;i<17;++i) if(flags&(1U<<i)) mHolds[i]=hold;
	mShownFlags=mFlags|mHoldFlags; RefreshDisks();
}
void ATUIStatusModel::PulseStatusFlags(uint32 flags) { SetStatusFlags(flags); ResetStatusFlags(flags,1); }
void ATUIStatusModel::SetStatusCounter(uint32 i,uint32 value) { if(i<15) mView.disks[i].counter=value; }
void ATUIStatusModel::SetDiskLEDState(uint32 i,sint32 leds) { if(i<15) { mView.disks[i].leds=leds; RefreshDisks(); } }
void ATUIStatusModel::SetDiskMotorActivity(uint32 i,bool on) { if(i<15) { if(on) mMotorFlags|=1U<<i; else mMotorFlags&=~(1U<<i); RefreshDisks(); } }
void ATUIStatusModel::SetDiskErrorState(uint32 i,bool on) { if(i<15) { if(on) mErrorFlags|=1U<<i; else mErrorFlags&=~(1U<<i); RefreshDisks(); } }
void ATUIStatusModel::RefreshDisks() {
	const uint32 errors=mClock()%1000>=500 ? mErrorFlags : 0;
	for(unsigned i=0;i<15;++i) { auto& d=mView.disks[i]; const uint32 bit=1U<<i;
		d.active=((errors|mShownFlags)&bit)!=0; d.counterVisible=((errors|mShownFlags|mMotorFlags)&bit)!=0; d.visible=d.leds>=0 || d.counterVisible; d.color=kDiskColors[i&7][d.active]; }
	mView.cassetteActive=(mShownFlags&0x10000)!=0;
}
void ATUIStatusModel::RefreshActivities() {
	mView.host={bool(mHRead||mHWrite),Level(mHRead),Level(mHWrite)};
	mView.pcLink={bool(mPCRead||mPCWrite),Level(mPCRead),Level(mPCWrite)};
}
void ATUIStatusModel::SetHActivity(bool write) { (write ? mHWrite : mHRead)=30; RefreshActivities(); }
void ATUIStatusModel::SetPCLinkActivity(bool write) { (write ? mPCWrite : mPCRead)=30; RefreshActivities(); }
void ATUIStatusModel::SetIDEActivity(bool write,uint32 lba) {
	if(lba!=mLBA) mIDERead=mIDEWrite=false;
	(write ? mIDEWrite : mIDERead)=true; mIDEHold=3; mLBA=lba; mView.ideVisible=true;
	mView.ideText.sprintf(L"%lc%u",mIDEWrite ? L'W' : L'R',lba);
}
void ATUIStatusModel::SetFlashWriteActivity() { mFlashHold=20; mView.flashVisible=true; }
void ATUIStatusModel::SetCartridgeActivity(sint32 a,sint32 b) { mView.cartridgeColors={a,b}; }
void ATUIStatusModel::SetCassetteIndicatorVisible(bool visible) { mTapeVisible=visible; }
void ATUIStatusModel::SetCassettePosition(float pos,float len,bool record,bool fsk) {
	const int t=Seconds(pos); const double fraction=std::isfinite(pos) && std::isfinite(len) && len>0.01f ? double(pos)/len : 0;
	const int percent=int(std::clamp(fraction*100,0.0,double(std::numeric_limits<int>::max())));
	mView.cassetteRecord=record;
	mView.cassetteText.sprintf(L"%02u:%02u:%02u [%d%%] %ls%ls",unsigned(t/3600),unsigned(t/60%60),unsigned(t%60),percent,fsk ? L"" : L"T-",record ? L"REC" : L"Play");
}
void ATUIStatusModel::SetRecordingPosition() { mView.recordingVisible=false; mRecordingTime=0; mRecordingBytes=0; }
void ATUIStatusModel::SetRecordingPositionPaused() { SetRecordingPosition(mRecordingTime,mRecordingBytes,true); }
void ATUIStatusModel::SetRecordingPosition(float time,sint64 bytes,bool paused) {
	mRecordingTime=time; mRecordingBytes=bytes; const int t=Seconds(time); const uint64 b=uint64(std::max<sint64>(0,bytes));
	uint64 size=b/1024*10+(b%1024)*10/1024;
	const auto *label=paused ? L"Paused " : L"R";
	if(size>=10240) { size&=~UINT64_C(1023); mView.recordingText.sprintf(L"%ls%02u:%02u:%02u (%.1fM)",label,unsigned(t/3600),unsigned(t/60%60),unsigned(t%60),double(size)/10240); }
	else mView.recordingText.sprintf(L"%ls%02u:%02u:%02u (%uK)",label,unsigned(t/3600),unsigned(t/60%60),unsigned(t%60),unsigned(size/10));
	mView.recordingVisible=true;
}
void ATUIStatusModel::SetMessage(IATUIRenderer::StatusPriority priority,const wchar_t *text) {
	const unsigned i=unsigned(priority); if(i>=3) return; mMessages[i]=text ? text : L""; RefreshMessage();
}
void ATUIStatusModel::ClearMessage(IATUIRenderer::StatusPriority priority) { SetMessage(priority,L""); }
void ATUIStatusModel::RefreshMessage() {
	mView.messagePriority=-1; mView.message.clear();
	for(int i=2;i>=0;--i) if(!mMessages[i].empty()) { mView.messagePriority=i; mView.message=mMessages[i]; break; }
}
void ATUIStatusModel::SetModemConnection(const char *text) { SetMessage(IATUIRenderer::StatusPriority::Modem,text ? VDTextAToW(text).c_str() : L""); }
void ATUIStatusModel::SetStatusMessage(const wchar_t *text) { mStatusExpires=mClock()+1500; mStatusTimed=true; SetMessage(IATUIRenderer::StatusPriority::Status,text); }
uint32 ATUIStatusModel::AllocateErrorSourceId() { if(!++mErrorSource) ++mErrorSource; return mErrorSource; }
void ATUIStatusModel::ClearErrors(uint32 source) {
	if(source) std::erase_if(mView.errors,[&](const auto& error) { return error.source==source; });
}
void ATUIStatusModel::ReportError(uint32 source,const wchar_t *text) {
	if(mView.errors.size()>=10) mView.errors.erase(mView.errors.begin());
	mView.errors.push_back({source,mClock()+8000,VDStringW(text ? text : L"")});
}
void ATUIStatusModel::Poll() {
	const uint32 now=mClock();
	if(mStatusTimed && uint32(now-mStatusExpires)<0x80000000U) { mStatusTimed=false; ClearMessage(IATUIRenderer::StatusPriority::Status); }
	std::erase_if(mView.errors,[&](const auto& error) { return uint32(now-error.expires)<0x80000000U; });
	RefreshDisks();
}
void ATUIStatusModel::AdvanceFrame() {
	mShownFlags=mFlags|mHoldFlags;
	for(unsigned i=0;i<17;++i) if(mHoldFlags&(1U<<i)) if(!--mHolds[i]) mHoldFlags&=~(1U<<i);
	if(mShownFlags&0x10000 || mTapeVisible) mTapeHold=60;
	mView.cassetteVisible=mTapeHold!=0; if(mTapeHold) --mTapeHold;
	for(auto *c:{&mHRead,&mHWrite,&mPCRead,&mPCWrite}) if(*c) --*c;
	RefreshActivities();
	if(mIDERead || mIDEWrite) { if(!--mIDEHold) mIDERead=mIDEWrite=false; } else mView.ideVisible=false;
	if(mFlashHold && !--mFlashHold) mView.flashVisible=false;
	Poll();
}
