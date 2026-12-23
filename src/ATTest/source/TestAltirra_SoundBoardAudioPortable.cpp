#include <at/attest/portabletest.h>
#include "soundboardportablefixture.h"
using namespace SoundBoardPortable;

bool ATTestAltirraSoundBoardAudioBoundary(ATPortableTestContext& context) {
	for (uint32 v:{110U,120U,200U}) {
		Machine f(v); f.Load(0,{255}); f.Run(22); f.device->WarmReset(); f.Voice(0,0,1,0,0); f.Run(6);
		const auto pcm=f.Render(); const auto *s=Left(f);
		AT_PORTABLE_TEST_ASSERT(context,pcm.guards && s && s->mEdges.size()==1 && Edge(s->mEdges[0],28,127*65025.0f));
		AT_PORTABLE_TEST_ASSERT(context,Near(pcm.left[1],0.25f));
		for (float x:pcm.right) AT_PORTABLE_TEST_ASSERT(context,Near(x,0));
	} return true;
}
bool ATTestAltirraSoundBoardAudioPan(ATPortableTestContext& context) {
	for (uint32 v:{110U,120U,200U}) for (uint8 pan:{uint8(0),uint8(127),uint8(255)}) for (float scale:{0.0f,0.4f,1.0f}) {
		Machine f(v); f.Load(0,{255}); f.Run(22); f.device->WarmReset(); f.Voice(0,0,1,0,0,255,pan); f.Run(12); const auto p=f.Render(8,0,scale);
		AT_PORTABLE_TEST_ASSERT(context,p.guards && Near(p.left[1],scale*(255-pan)/255.0f/4) && Near(p.right[1],scale*pan/255.0f/4));
	} return true;
}
bool ATTestAltirraSoundBoardAudioWaveform(ATPortableTestContext& context) {
	for (uint32 v:{110U,120U,200U}) {
		Machine f(v); f.Load(0,{0,128,255}); f.Voice(0); f.Run(42); f.Render(); const auto *s=Left(f);
		AT_PORTABLE_TEST_ASSERT(context,s && s->mEdges.size()==4 && Edge(s->mEdges[0],6,-128*65025.0f) && Edge(s->mEdges[1],18,128*65025.0f) && Edge(s->mEdges[2],30,127*65025.0f) && Edge(s->mEdges[3],42,-255*65025.0f));
	} return true;
}
bool ATTestAltirraSoundBoardAudioRenderedSteps(ATPortableTestContext& context) {
	Machine f(200); f.Count(7); f.Load(0,{0,128,255}); f.Run(21); f.device->WarmReset(); f.Voice(0,0,3,0,0x4000); f.Run(63); const auto p=f.Render();
	// The edge renderer produces deltas; the downstream mixer integrates them.
	AT_PORTABLE_TEST_ASSERT(context,p.guards && Near(p.left[1],-128.0f/508) && Near(p.left[2],128.0f/508) && Near(p.left[3],0.25f)); return true;
}
bool ATTestAltirraSoundBoardAudioSigned(ATPortableTestContext& context) {
	Machine f(200); f.Load(0,{0x80,0,0x7F}); f.Voice(0,0,3,0,0x8000,255,0,3); f.Run(36); f.Render(); const auto *s=Left(f);
	AT_PORTABLE_TEST_ASSERT(context,s && s->mEdges.size()==3 && Edge(s->mEdges[0],6,-128*65025.0f) && Edge(s->mEdges[1],18,128*65025.0f) && Edge(s->mEdges[2],30,127*65025.0f)); return true;
}
bool ATTestAltirraSoundBoardAudioMutedPhase(ATPortableTestContext& context) {
	for (uint32 v:{110U,120U,200U}) {
		Machine f(v); f.Load(0,{128,160,192,224}); f.Voice(0,0,4,0,0x8000,0); f.Run(24); f.Write(9,255); f.Run(12); f.Render(); const auto *s=Left(f);
		AT_PORTABLE_TEST_ASSERT(context,s && s->mEdges.size()==1 && Edge(s->mEdges[0],30,64*65025.0f));
	} return true;
}
bool ATTestAltirraSoundBoardAudioRepeat(ATPortableTestContext& context) {
	Machine f(200); f.Load(0,{128,144,160,176,192}); f.Voice(0,0,3,1,0x8000,255,0,5); f.Word(11,5); f.Run(90); f.Render(); const auto *s=Left(f);
	const uint32 times[]={18,30,42,54,66,78,90}; const int deltas[]={16,16,-16,16,16,16,-48};
	AT_PORTABLE_TEST_ASSERT(context,s && s->mEdges.size()==7); for (unsigned i=0;i<7;++i) AT_PORTABLE_TEST_ASSERT(context,Edge(s->mEdges[i],times[i],deltas[i]*65025.0f)); return true;
}
bool ATTestAltirraSoundBoardAudioOffset(ATPortableTestContext& context) {
	for (uint8 mode:{uint8(0),uint8(8)}) {
		Machine f(200); f.Load(0,{128,144,160,176,192,208}); f.Voice(0,0,3,0,0,255,0,0); f.Word(13,1); f.Write(15,mode); f.Write(15,mode|1); f.Run(12); f.Render(); const auto *s=Left(f);
		AT_PORTABLE_TEST_ASSERT(context,s && s->mEdges.size()==1 && Edge(s->mEdges[0],6,(mode ? 32 : 16)*65025.0f));
	} return true;
}
bool ATTestAltirraSoundBoardAudioOneShot(ATPortableTestContext& context) {
	Machine f(200); f.Write(0x15,0x40); f.Load(0,{128,255}); f.Voice(0,0,2,0,0x8000,255,0,0x41); f.Run(48); f.Render(); const auto *s=Left(f);
	AT_PORTABLE_TEST_ASSERT(context,s && s->mEdges.size()==1 && Edge(s->mEdges[0],18,127*65025.0f) && !(f.Read(15)&1)); return true;
}
bool ATTestAltirraSoundBoardAudioOneSample(ATPortableTestContext& context) {
	Machine f(200); f.Count(17); f.Write(0x15,0x40); f.Load(0,{255}); f.Voice(0,0,1,0,0x8000,255,0,0x41); f.Run(34); f.Render(); const auto *s=Left(f);
	AT_PORTABLE_TEST_ASSERT(context,s && s->mEdges.size()==1 && Edge(s->mEdges[0],17,127*65025.0f) && !(f.Read(15)&1)); return true;
}
bool ATTestAltirraSoundBoardAudioChannelRates(ATPortableTestContext& context) {
	for (uint8 n:{uint8(1),uint8(6),uint8(8),uint8(9),uint8(16),uint8(17),uint8(32)}) {
		Machine f(200); f.Count(n); f.Load(0,{128,144,160,176}); f.Voice(0,0,4,0,0x4000); f.Run(n*5); f.Render(); const auto *s=Left(f); const uint32 first=n*(n>16 ? 2 : n>8 ? 3 : 5);
		AT_PORTABLE_TEST_ASSERT(context,s && !s->mEdges.empty() && Edge(s->mEdges[0],first,16*65025.0f));
	} return true;
}
bool ATTestAltirraSoundBoardAudioLiveCount(ATPortableTestContext& context) {
	Machine f(200); f.Load(0,{255}); f.Voice(0,0,1,0,0); f.Run(6); f.Count(8); f.Run(8); f.Render(); const auto *s=Left(f);
	AT_PORTABLE_TEST_ASSERT(context,s && s->mEdges.size()==1 && Edge(s->mEdges[0],6,127*65025.0f)); return true;
}
bool ATTestAltirraSoundBoardAudioSum(ATPortableTestContext& context) {
	Machine f(200); f.Load(0,{255}); f.Run(22); f.device->WarmReset(); for(uint8 ch=0;ch<6;++ch) f.Voice(ch,0,1,0,0); f.Run(12); const auto p=f.Render();
	AT_PORTABLE_TEST_ASSERT(context,p.guards && Near(p.left[1],1.5f) && Near(p.right[1],0)); return true;
}
bool ATTestAltirraSoundBoardAudioWrap(ATPortableTestContext& context) {
	for(uint32 v:{110U,120U,200U}) {
		Machine f(v); f.Run(UINT64_C(0xFFFFFFE0)); f.device->WarmReset(); f.Load(0,{255}); f.Voice(0,0,1,0,0); f.Run(60); const auto p=f.Render(8,0xFFFFFFE0); const auto *s=Left(f);
		AT_PORTABLE_TEST_ASSERT(context,p.guards && s && s->mEdges.size()==1 && Edge(s->mEdges[0],0xFFFFFFE6,127*65025.0f));
	} return true;
}
bool ATTestAltirraSoundBoardAudioSegmented(ATPortableTestContext& context) {
	for(uint32 v:{110U,120U,200U}) {
		Machine whole(v),split(v); for(auto *f:{&whole,&split}) { f->Load(0,{128,255,0,160,192}); f->Voice(0,0,5,1,0x4321,200,91); }
		whole.Run(448); const auto all=whole.Render(16); split.Run(224); const auto first=split.Render(); split.Run(224); const auto last=split.Render(8,224);
		AT_PORTABLE_TEST_ASSERT(context,all.guards && first.guards && last.guards);
		for(unsigned i=0;i<8;++i) AT_PORTABLE_TEST_ASSERT(context,Near(all.left[i],first.left[i]) && Near(all.right[i],first.right[i]) && Near(all.left[i+8],last.left[i]) && Near(all.right[i+8],last.right[i]));
	} return true;
}
bool ATTestAltirraSoundBoardAudioRAMWrap(ATPortableTestContext& context) {
	for(uint32 v:{110U,120U,200U}) {
		Machine f(v); const uint32 end=v==200 ? 0x1FFFFF : 0x7FFFF; f.Load(end,{128,255,0}); f.Voice(0,end,3,0,0x8000); f.Run(36); f.Render(); const auto *s=Left(f);
		AT_PORTABLE_TEST_ASSERT(context,s && s->mEdges.size()==2 && Edge(s->mEdges[0],18,127*65025.0f) && Edge(s->mEdges[1],30,-255*65025.0f));
	} return true;
}
