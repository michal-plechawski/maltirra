#include <uiaudio.h>
#include <at/ataudio/audiooutput.h>
#include <at/attest/portabletest.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include "uiaudioportablefixture.h"
#include "slightsidportablefixture.h"

namespace {
using ATUIAudioTest::Fixture;
void Fill(ATPokeyAudioLog& log, float value) {
	std::fill_n(log.mpMixedSamples, log.mMaxMixedSamples, value);
	log.mNumMixedSamples = log.mMaxMixedSamples;
}
}

bool ATTestAltirraUIAudioStatusLines(ATPortableTestContext& context) {
	ATUIAudioStatus status {2,3,4,960,1920,1024,4096,63920.8,64000,48000,true};
	const wchar_t *expected[] = {L"Underflow count: 2",L"Overflow count: 3",L"Drop count: 4",
		L"Measured range:   960- 1920 (5.0 ms)",L"Target range:  1024- 4096",
		L"Incoming data rate: 63920.80 samples/sec",L"Expected data rate: 64000.00 samples/sec",L"Mixing mode: stereo"};
	for(unsigned i = 0; i < 8; ++i) AT_PORTABLE_TEST_ASSERT(context, ATUIFormatAudioStatusLine(i,status) == expected[i]);
	status.mbStereoMixing = false;
	AT_PORTABLE_TEST_ASSERT(context, ATUIFormatAudioStatusLine(7,status) == L"Mixing mode: mono" && ATUIFormatAudioStatusLine(8,status).empty());
	return true;
}
bool ATTestAltirraUIAudioStatusInvalidRate(ATPortableTestContext& context) {
	ATUIAudioStatus status {};
	for(double rate : {0.0, -1.0, std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN()}) {
		status.mSamplingRate = rate;
		AT_PORTABLE_TEST_ASSERT(context, ATUIFormatAudioStatusLine(3,status) == L"Measured range:     0-    0 (unavailable)");
	}
	return true;
}
bool ATTestAltirraUIAudioPokeyDividers(ATPortableTestContext& context) {
	ATPokeyRegisterState registers {};
	registers.mReg[0]=0x12; registers.mReg[2]=0x34; registers.mReg[4]=0x56; registers.mReg[6]=0x78;
	struct Row { uint8 audctl, skctl; uint32 divisor[4]; };
	const Row rows[] = {
		{0,0,{532,1484,2436,3388}}, {1,0,{2166,6042,9918,13794}},
		{0x40,0,{22,1484,2436,3388}}, {0x40,8,{24,1484,2436,3388}},
		{0x10,0,{532,373268,2436,3388}}, {0x50,0,{22,13337,2436,3388}},
		{0x50,8,{24,13339,2436,3388}}, {0x08,0,{532,1484,2436,862596}},
		{0x28,0,{532,1484,90,30813}}, {0x28,8,{532,1484,92,30813}}
	};
	for(const auto& row : rows) {
		registers.mReg[8]=row.audctl; registers.mReg[15]=row.skctl;
		const auto view=ATUIBuildPokeyView(registers,15,1789772.5);
		for(unsigned ch=0;ch<4;++ch) {
			AT_PORTABLE_TEST_ASSERT(context, view.channels[ch].divisor==row.divisor[ch]);
			AT_PORTABLE_TEST_ASSERT(context, std::abs(view.channels[ch].frequency*row.divisor[ch]-894886.25)<1e-8);
		}
	}
	return true;
}
bool ATTestAltirraUIAudioPokeyClocks(ATPortableTestContext& context) {
	ATPokeyRegisterState registers {}; registers.mReg[8]=0x7e;
	const auto view=ATUIBuildPokeyView(registers,15,1773447);
	AT_PORTABLE_TEST_ASSERT(context, view.channels[0].clock==L"1.79" && view.channels[1].clock==L"16" && view.channels[2].clock==L"1.79" && view.channels[3].clock==L"16");
	AT_PORTABLE_TEST_ASSERT(context, view.channels[0].highPass && view.channels[1].highPass && !view.channels[2].highPass && !view.channels[3].highPass);
	registers.mReg[8]=1;
	const auto slow=ATUIBuildPokeyView(registers,0,1773447);
	for(const auto& channel:slow.channels) AT_PORTABLE_TEST_ASSERT(context, channel.clock==L" 15K" && !channel.enabled && !channel.linked);
	return true;
}
bool ATTestAltirraUIAudioPokeyModes(ATPortableTestContext& context) {
	const uint8 controls[]={0,0x20,0x40,0x60,0x80,0xa0,0xc0,0xe0,0x10,0xff};
	const wchar_t *modes[]={L"5 17",L"5 T ",L"5 4 ",L"5 T ",L"L 17",L"L T ",L"L 4 ",L"L T ",L"V",L"V"};
	for(unsigned i=0;i<std::size(controls);++i) {
		ATPokeyRegisterState r {}; r.mReg[1]=controls[i];
		AT_PORTABLE_TEST_ASSERT(context, ATUIBuildPokeyView(r,15,1).channels[0].mode==modes[i]);
	}
	ATPokeyRegisterState r {}; r.mReg[8]=0x80; r.mReg[15]=0x18;
	const auto view=ATUIBuildPokeyView(r,15,1);
	AT_PORTABLE_TEST_ASSERT(context, view.channels[0].mode==L"529 " && view.channels[1].mode==L"529 " && view.channels[2].mode==L"5A9 " && view.channels[3].mode==L"5A9 ");
	return true;
}
bool ATTestAltirraUIAudioPokeyMasks(ATPortableTestContext& context) {
	ATPokeyRegisterState r {}; for(unsigned ch=0;ch<4;++ch) r.mReg[ch*2+1]=uint8(ch*5);
	for(unsigned mask=0;mask<16;++mask) {
		const auto view=ATUIBuildPokeyView(r,uint8(mask),1789772.5);
		for(unsigned ch=0;ch<4;++ch) AT_PORTABLE_TEST_ASSERT(context, view.channels[ch].enabled==bool(mask&(1U<<ch)) && view.channels[ch].volume==ch*5);
	}
	return true;
}
bool ATTestAltirraUIAudioPokeyWaveformBounds(ATPortableTestContext& context) {
	ATPokeyRegisterState r {}; ATPokeyAudioState samples[249] {}; ATPokeyAudioLog log {};
	log.mpStates=samples; log.mMaxSamples=249; log.mFullScaleValue=100; log.mLastFrameSampleCount=248;
	AT_PORTABLE_TEST_ASSERT(context, ATUIBuildPokeyView(r,15,1,&log).channels[0].waveform.empty());
	log.mLastFrameSampleCount=UINT32_MAX;
	AT_PORTABLE_TEST_ASSERT(context, ATUIBuildPokeyView(r,15,1,&log).channels[0].waveform.size()==249);
	log.mFullScaleValue=0;
	AT_PORTABLE_TEST_ASSERT(context, ATUIBuildPokeyView(r,15,1,&log).channels[0].waveform.empty());
	log.mpStates=nullptr; log.mFullScaleValue=100;
	AT_PORTABLE_TEST_ASSERT(context, ATUIBuildPokeyView(r,15,1,&log).channels[0].waveform.empty());
	return true;
}
bool ATTestAltirraUIAudioPokeyWaveformOrder(ATPortableTestContext& context) {
	ATPokeyRegisterState r {}; ATPokeyAudioState samples[262] {}; ATPokeyAudioLog log {};
	log.mpStates=samples; log.mMaxSamples=262; log.mFullScaleValue=100; log.mLastFrameSampleCount=262;
	for(unsigned i=0;i<262;++i) for(unsigned ch=0;ch<4;++ch) samples[i].mChannelOutputs[ch]=int(i+ch);
	const auto view=ATUIBuildPokeyView(r,15,1,&log);
	// Constant and run-time normalization can round differently under MSVC.
	// Compare to an independent double reference; the 0.01 step still makes
	// sample rotation/reordering fail by orders of magnitude above tolerance.
	for(unsigned ch=0;ch<4;++ch) for(unsigned i=0;i<262;++i)
		AT_PORTABLE_TEST_ASSERT(context, std::abs(double(view.channels[ch].waveform[i])-double(i+ch)/100.0)<0.000001);
	samples[0].mChannelOutputs[0]=999;
	AT_PORTABLE_TEST_ASSERT(context, view.channels[0].waveform[0]==0);
	return true;
}
bool ATTestAltirraUIAudioPokeyPoints(ATPortableTestContext& context) {
	ATUIPokeyChannelView channel; channel.waveform={0,0.5f,1};
	const auto points=ATUIPokeyWaveformPoints(channel,2,3,30,20);
	AT_PORTABLE_TEST_ASSERT(context, points.size()==3 && points[0].x==2.5f && points[2].x==22.5f && points[0].y==23.5f && points[1].y==13.5f && points[2].y==3.5f);
	AT_PORTABLE_TEST_ASSERT(context, ATUIPokeyWaveformPoints(channel,0,0,0,20).empty());
	return true;
}
bool ATTestAltirraUIAudioPokeyActual(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Attach(); f->Sound(f->pokey); f->Frame();
	const auto view=ATUICapturePokeyView(&f->monitor,1789772.5);
	AT_PORTABLE_TEST_ASSERT(context, view.attached && view.channels[0].divisor==9 && view.channels[0].mode==L"V" && view.channels[0].volume==15);
	AT_PORTABLE_TEST_ASSERT(context, view.channels[0].waveform.size()==262 && std::any_of(view.channels[0].waveform.begin(),view.channels[0].waveform.end(),[](float v) { return v>0; }));
	for(unsigned ch=1;ch<4;++ch) for(float v:view.channels[ch].waveform) AT_PORTABLE_TEST_ASSERT(context, v==0);
	f->pokey.SetChannelEnabled(0,false);
	AT_PORTABLE_TEST_ASSERT(context, !ATUICapturePokeyView(&f->monitor,1789772.5).channels[0].enabled && view.channels[0].enabled);
	return true;
}
bool ATTestAltirraUIAudioPokeyDetached(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>();
	AT_PORTABLE_TEST_ASSERT(context, !ATUICapturePokeyView(nullptr,1).attached && !ATUICapturePokeyView(&f->monitor,1).attached);
	f->Attach(); for(unsigned ch=0;ch<4;++ch) f->pokey.SetChannelEnabled(ch,false);
	AT_PORTABLE_TEST_ASSERT(context, ATUICapturePokeyView(&f->monitor,1).attached);
	f->monitor.Shutdown(); AT_PORTABLE_TEST_ASSERT(context, !ATUICapturePokeyView(&f->monitor,1).attached);
	ATPokeyRegisterState r {};
	AT_PORTABLE_TEST_ASSERT(context, ATUIBuildPokeyView(r,15,std::numeric_limits<double>::quiet_NaN()).channels[0].frequencyText==L"\u2014");
	return true;
}
bool ATTestAltirraUIAudioSIDRegisters(ATPortableTestContext& context) {
	uint8 registers[32] {}, envelopes[3] {255,128,0}; int modes[3] {0,1,2};
	registers[0]=0x44; registers[1]=0x1d; registers[2]=0; registers[3]=8;
	registers[4]=0xff; registers[5]=0xab; registers[6]=0x7c;
	registers[21]=0xff; registers[22]=0x42; registers[23]=0xa5; registers[24]=0xf0;
	const auto view=ATUIBuildSIDView(registers,envelopes,modes); const auto& channel=view.channels[0];
	AT_PORTABLE_TEST_ASSERT(context, view.attached && channel.frequencyRegister==0x1d44 && channel.rawFrequency==L"1D44" && channel.frequencyText==L"440.0");
	AT_PORTABLE_TEST_ASSERT(context, channel.modes==L"NPSTERSG" && channel.duty==L" 50%" && channel.adsr==L"AB7C" && channel.note==L" 69-0");
	AT_PORTABLE_TEST_ASSERT(context, view.channels[0].enabled && view.channels[1].enabled && !view.channels[2].enabled);
	AT_PORTABLE_TEST_ASSERT(context, view.filter==L"LP BP HP @ $0217 [A] -> CH1 3");
	return true;
}
bool ATTestAltirraUIAudioSIDEnvelopes(ATPortableTestContext& context) {
	uint8 registers[32] {}, envelopes[3] {255,255,255}; int modes[3] {0,1,2};
	for(unsigned ch=0;ch<3;++ch) registers[ch*7+6]=0x80;
	const auto view=ATUIBuildSIDView(registers,envelopes,modes);
	AT_PORTABLE_TEST_ASSERT(context, view.channels[0].envelopeStage==L'A' && view.channels[1].envelopeStage==L'D' && view.channels[2].envelopeStage==L'R');
	AT_PORTABLE_TEST_ASSERT(context, view.channels[0].envelope==1 && view.channels[0].sustain==8.0f/15);
	envelopes[1]=136;
	AT_PORTABLE_TEST_ASSERT(context, ATUIBuildSIDView(registers,envelopes,modes).channels[1].envelopeStage==L'S');
	envelopes[1]=137;
	AT_PORTABLE_TEST_ASSERT(context, ATUIBuildSIDView(registers,envelopes,modes).channels[1].envelopeStage==L'D');
	return true;
}
bool ATTestAltirraUIAudioSIDActual(ATPortableTestContext& context) {
	auto f=std::make_unique<SlightSIDPortableFixture>();
	f->Voice(0,0x1d44,0x21,0x800,0x34,0x87); f->Write(24,0x1f);
	const auto view=ATUICaptureSIDView(&f->mSID);
	AT_PORTABLE_TEST_ASSERT(context, view.attached && view.channels[0].frequencyRegister==0x1d44 && view.channels[0].modes==L"  S    G" && view.channels[0].adsr==L"3487");
	f->Voice(0,0x1000,0x10);
	AT_PORTABLE_TEST_ASSERT(context, view.channels[0].frequencyRegister==0x1d44 && ATUICaptureSIDView(&f->mSID).channels[0].frequencyRegister==0x1000 && !ATUICaptureSIDView(nullptr).attached);
	return true;
}
bool ATTestAltirraUIAudioScopeRates(ATPortableTestContext& context) {
	ATUIAudioScopeModel scope;
	AT_PORTABLE_TEST_ASSERT(context, scope.GetRateIndex()==3 && scope.GetRateLabel()==L"1 ms/div" && scope.GetSamplesRequested()==640);
	scope.AdjustRate(INT32_MIN); AT_PORTABLE_TEST_ASSERT(context, scope.GetRateIndex()==0 && scope.GetRateLabel()==L"0.1 ms/div" && scope.GetSamplesRequested()==64);
	scope.AdjustRate(1); AT_PORTABLE_TEST_ASSERT(context, scope.GetRateLabel()==L"0.2 ms/div" && scope.GetSamplesRequested()==128);
	scope.AdjustRate(1); AT_PORTABLE_TEST_ASSERT(context, scope.GetRateLabel()==L"0.5 ms/div" && scope.GetSamplesRequested()==320);
	scope.AdjustRate(INT32_MAX); AT_PORTABLE_TEST_ASSERT(context, scope.GetRateIndex()==10 && scope.GetRateLabel()==L"200 ms/div" && scope.GetSamplesRequested()==127842);
	return true;
}
bool ATTestAltirraUIAudioScopeLifecycle(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Attach();
	{ ATUIAudioScopeModel scope; scope.SetAudioMonitor(false,&f->monitor); AT_PORTABLE_TEST_ASSERT(context, f->Log().mMaxMixedSamples==640);
		Fill(f->Log(),0.25f); scope.SetAudioMonitor(false,&f->monitor); AT_PORTABLE_TEST_ASSERT(context, f->Log().mNumMixedSamples==640); }
	AT_PORTABLE_TEST_ASSERT(context, !f->Log().mMaxMixedSamples && !f->Log().mNumMixedSamples);
	return true;
}
bool ATTestAltirraUIAudioScopeActual(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Attach(); ATUIAudioScopeModel scope; scope.SetAudioMonitor(false,&f->monitor);
	f->Sound(f->pokey); f->Frame();
	AT_PORTABLE_TEST_ASSERT(context, f->Log().mNumMixedSamples==640 && scope.Update());
	const auto waveform=scope.GetWaveforms()[0];
	AT_PORTABLE_TEST_ASSERT(context, waveform.size()==640 && !f->Log().mNumMixedSamples && std::any_of(waveform.begin(),waveform.end(),[](float v){return v!=0;}));
	AT_PORTABLE_TEST_ASSERT(context, !scope.Update() && scope.GetWaveforms()[0]==waveform);
	return true;
}
bool ATTestAltirraUIAudioScopeStereoWait(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Attach(); f->secondMonitor.Init(&f->secondPokey,{},true);
	ATUIAudioScopeModel scope; scope.SetAudioMonitor(false,&f->monitor); scope.SetAudioMonitor(true,&f->secondMonitor);
	Fill(f->Log(),0.25f); Fill(f->Log(true),-0.5f); f->Log(true).mNumMixedSamples=639;
	AT_PORTABLE_TEST_ASSERT(context, !scope.Update() && f->Log().mNumMixedSamples==640 && f->Log(true).mNumMixedSamples==639 && scope.GetWaveforms()[0].empty());
	f->Log(true).mNumMixedSamples=640;
	AT_PORTABLE_TEST_ASSERT(context, scope.Update() && scope.GetWaveforms()[0].size()==640 && scope.GetWaveforms()[1].size()==640 && !f->Log().mNumMixedSamples && !f->Log(true).mNumMixedSamples);
	AT_PORTABLE_TEST_ASSERT(context, scope.GetWaveforms()[0][0]==0.25f && scope.GetWaveforms()[1][0]==-0.5f);
	return true;
}
bool ATTestAltirraUIAudioScopeDownsample(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Attach(); ATUIAudioScopeModel scope; scope.SetAudioMonitor(false,&f->monitor);
	for(const int width:{512,160,40,1}) {
		scope.SetWidth(width); auto& log=f->Log();
		for(uint32 i=0;i<log.mMaxMixedSamples;++i) log.mpMixedSamples[i]=float(i);
		log.mNumMixedSamples=log.mMaxMixedSamples; AT_PORTABLE_TEST_ASSERT(context, scope.Update());
		const unsigned step=width==512?1:width==160?2:width==40?8:64;
		AT_PORTABLE_TEST_ASSERT(context, scope.GetSampleScale()==step && scope.GetWaveforms()[0].size()==640/step);
		for(unsigned i=0;i<640/step;++i) AT_PORTABLE_TEST_ASSERT(context, scope.GetWaveforms()[0][i]==float(i*step)+float(step-1)*0.5f);
	}
	return true;
}
bool ATTestAltirraUIAudioScopeWidths(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Attach(); ATUIAudioScopeModel scope; scope.SetAudioMonitor(false,&f->monitor); Fill(f->Log(),1);
	for(int width:{0,-1,INT32_MIN}) { scope.SetWidth(width); AT_PORTABLE_TEST_ASSERT(context, !scope.Update() && f->Log().mNumMixedSamples==640); }
	scope.SetWidth(INT32_MAX); AT_PORTABLE_TEST_ASSERT(context, scope.Update() && scope.GetSampleScale()==1);
	return true;
}
bool ATTestAltirraUIAudioScopeSharedMonitor(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Attach(); ATUIAudioScopeModel scope; scope.SetAudioMonitor(false,&f->monitor); scope.SetAudioMonitor(true,&f->monitor); Fill(f->Log(),0.25f);
	AT_PORTABLE_TEST_ASSERT(context, scope.Update() && scope.GetWaveforms()[0]==scope.GetWaveforms()[1]);
	scope.SetAudioMonitor(false,nullptr); AT_PORTABLE_TEST_ASSERT(context, f->Log().mMaxMixedSamples==640);
	Fill(f->Log(),0.5f); AT_PORTABLE_TEST_ASSERT(context, scope.Update() && scope.GetWaveforms()[0].empty() && scope.GetWaveforms()[1][0]==0.5f);
	scope.Stop(); AT_PORTABLE_TEST_ASSERT(context, !f->Log().mMaxMixedSamples);
	return true;
}
bool ATTestAltirraUIAudioScopeRebind(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Attach(); f->secondMonitor.Init(&f->secondPokey,{},true); ATUIAudioScopeModel scope;
	scope.SetAudioMonitor(false,&f->monitor); Fill(f->Log(),1); AT_PORTABLE_TEST_ASSERT(context, scope.Update());
	scope.SetAudioMonitor(false,&f->secondMonitor);
	AT_PORTABLE_TEST_ASSERT(context, !f->Log().mMaxMixedSamples && f->Log(true).mMaxMixedSamples==640 && scope.GetWaveforms()[0].empty());
	return true;
}
bool ATTestAltirraUIAudioScopeRateChange(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Attach(); ATUIAudioScopeModel scope; scope.SetAudioMonitor(false,&f->monitor); Fill(f->Log(),1); AT_PORTABLE_TEST_ASSERT(context, scope.Update());
	Fill(f->Log(),2); scope.AdjustRate(-1);
	AT_PORTABLE_TEST_ASSERT(context, scope.GetWaveforms()[0].empty() && f->Log().mMaxMixedSamples==320 && !f->Log().mNumMixedSamples && !scope.Update());
	return true;
}
bool ATTestAltirraUIAudioScopeDetached(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); ATUIAudioScopeModel scope; scope.SetAudioMonitor(false,&f->monitor); Fill(f->Log(),1);
	AT_PORTABLE_TEST_ASSERT(context, !scope.Update());
	f->Attach(); f->Frame(); AT_PORTABLE_TEST_ASSERT(context, scope.Update());
	return true;
}
bool ATTestAltirraUIAudioScopeInvalidBuffer(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); f->Attach(); ATUIAudioScopeModel scope; scope.SetAudioMonitor(false,&f->monitor);
	f->monitor.SetMixedSampleCount(64); Fill(f->Log(),1);
	AT_PORTABLE_TEST_ASSERT(context, !scope.Update() && f->Log().mNumMixedSamples==64);
	f->monitor.SetMixedSampleCount(640); Fill(f->Log(),1); f->Log().mpMixedSamples[50]=std::numeric_limits<float>::quiet_NaN();
	AT_PORTABLE_TEST_ASSERT(context, !scope.Update() && f->Log().mNumMixedSamples==640 && scope.GetWaveforms()[0].empty());
	return true;
}
bool ATTestAltirraUIAudioScopePoints(ATPortableTestContext& context) {
	const auto points=ATUIAudioScopePoints({-1,0,1},200,101,100,2);
	AT_PORTABLE_TEST_ASSERT(context, points.size()==3 && points[0].x==2 && points[2].x==10 && points[0].y==100.5f && points[1].y==50.5f && points[2].y==0.5f);
	AT_PORTABLE_TEST_ASSERT(context, ATUIAudioScopePoints({1},0,10,100,1).empty() && ATUIAudioScopePoints({1},10,0,100,1).empty() && ATUIAudioScopePoints({1},10,10,0,1).empty());
	AT_PORTABLE_TEST_ASSERT(context, ATUIAudioScopePoints({std::numeric_limits<float>::infinity()},10,10,100,1).empty());
	return true;
}
bool ATTestAltirraUIAudioScopePublisher(ATPortableTestContext& context) {
	auto f=std::make_unique<Fixture>(); ATUIAudioScopeModel scope;
	f->Attach([&](bool secondary,ATAudioMonitor *monitor){scope.SetAudioMonitor(secondary,monitor);});
	AT_PORTABLE_TEST_ASSERT(context, f->Log().mMaxMixedSamples==640);
	f->monitor.Shutdown(); AT_PORTABLE_TEST_ASSERT(context, !f->Log().mMaxMixedSamples && !scope.Update());
	f.reset(); AT_PORTABLE_TEST_ASSERT(context, !scope.Update());
	return true;
}
