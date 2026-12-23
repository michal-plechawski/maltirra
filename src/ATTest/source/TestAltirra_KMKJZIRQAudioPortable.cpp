// KMK/JZ IDE+ IRQ and revision S Covox portable tests.
#include <at/attest/portabletest.h>
#include "kmkjzportablefixture.h"

using namespace KMKJZPortable;

bool ATTestAltirraKMKJZIRQEnableById(ATPortableTestContext& context) {
	for (unsigned id = 0; id < 8; ++id) {
		Machine m(true, L"d", id);
		m.Select();
		m.Write(0xD1F8, uint8(1U << id));
		AT_PORTABLE_TEST_ASSERT(context, m.device->GetSupportedButtons() != 0 && m.target.level == false);
		m.device->ActivateButton(kATDeviceButton_IDEPlus2SwitchDisks, true);
		AT_PORTABLE_TEST_ASSERT(context, m.target.level);
	}
	return true;
}

bool ATTestAltirraKMKJZIRQRegisterByRevision(ATPortableTestContext& context) {
	Machine d(true, L"d", 3); d.Select(); d.Write(0xD1F8, 8);
	AT_PORTABLE_TEST_ASSERT(context, d.Debug(0xD1FD) == 0xFF);
	Machine e(true, L"e", 3); e.Select(); e.Write(0xD1F8, 8);
	AT_PORTABLE_TEST_ASSERT(context, e.Debug(0xD1F8) == 0xFF);
	Machine s(true, L"s", 3); s.Select(); s.Write(0xD1F8, 8);
	AT_PORTABLE_TEST_ASSERT(context, s.Debug(0xD1FD) == 0xFF);
	return true;
}

bool ATTestAltirraKMKJZIRQEnableDisable(ATPortableTestContext& context) {
	Machine m; m.Select(); m.Write(0xD1F8, 1);
	m.device->ActivateButton(kATDeviceButton_IDEPlus2SwitchDisks, true);
	AT_PORTABLE_TEST_ASSERT(context, m.target.level);
	m.Write(0xD1F8, 0);
	AT_PORTABLE_TEST_ASSERT(context, !m.target.level);
	return true;
}

bool ATTestAltirraKMKJZIRQWarmReset(ATPortableTestContext& context) {
	Machine m; m.Select(); m.Write(0xD1F8, 1);
	m.device->ActivateButton(kATDeviceButton_IDEPlus2SwitchDisks, true);
	m.device->WarmReset();
	AT_PORTABLE_TEST_ASSERT(context, !m.target.level);
	return true;
}

bool ATTestAltirraKMKJZIRQStatusAllIds(ATPortableTestContext& context) {
	for (unsigned id = 0; id < 8; ++id) {
		Machine m(true, L"d", id); m.Select(); m.Write(0xD1F8, uint8(1U << id));
		m.device->ActivateButton(kATDeviceButton_IDEPlus2SwitchDisks, true);
		AT_PORTABLE_TEST_ASSERT(context, (m.Read(0xD1FF) & (1U << id)) != 0);
	}
	return true;
}

bool ATTestAltirraKMKJZIRQOtherOwnerSurvives(ATPortableTestContext& context) {
	Machine m;
	auto other = m.irq.AllocateIRQ();
	m.irq.Assert(other, false);
	m.Stop();
	AT_PORTABLE_TEST_ASSERT(context, m.target.level);
	m.irq.Negate(other, false);
	AT_PORTABLE_TEST_ASSERT(context, !m.target.level);
	m.irq.FreeIRQ(other);
	return true;
}

bool ATTestAltirraKMKJZRevisionButtons(ATPortableTestContext& context) {
	Machine c(true, L"c");
	Machine d(true, L"d");
	Machine e(true, L"e");
	AT_PORTABLE_TEST_ASSERT(context, c.device->GetSupportedButtons() == 0);
	AT_PORTABLE_TEST_ASSERT(context, d.device->GetSupportedButtons() != 0 && e.device->GetSupportedButtons() != 0);
	d.device->ActivateButton(kATDeviceButton_IDEPlus2WriteProtect, true);
	AT_PORTABLE_TEST_ASSERT(context, d.device->IsButtonDepressed(kATDeviceButton_IDEPlus2WriteProtect));
	return true;
}

bool ATTestAltirraKMKJZCovoxRevisionAndLifecycle(ATPortableTestContext& context) {
	Machine d(true, L"d");
	AT_PORTABLE_TEST_ASSERT(context, d.audio.mpSource == nullptr);
	Machine s(true, L"s");
	AT_PORTABLE_TEST_ASSERT(context, s.audio.mpSource != nullptr && s.audio.mAdds == 1);
	s.Stop();
	AT_PORTABLE_TEST_ASSERT(context, s.audio.mpSource == nullptr && s.audio.mRemoves == 1);
	return true;
}

bool ATTestAltirraKMKJZCovoxMonoOutput(ATPortableTestContext& context) {
	Machine m(true, L"s");
	m.Deselect();
	const auto start = m.core->mFastScheduler.GetTick();
	m.Tick(28);
	m.Write(0xD1FB, 0xA0);
	auto output = m.audio.Render(start);
	AT_PORTABLE_TEST_ASSERT(context, output.mLeft[1] == 0.25f && output.mRight[1] == 0.25f);
	return true;
}

bool ATTestAltirraKMKJZCovoxRevisionSwitchNoDuplicate(ATPortableTestContext& context) {
	Machine m(true, L"d");
	auto settings = Settings(true, L"s");
	m.device->SetSettings(settings);
	AT_PORTABLE_TEST_ASSERT(context, m.audio.mAdds == 1 && m.audio.mpSource != nullptr);
	settings = Settings(true, L"d");
	m.device->SetSettings(settings);
	settings = Settings(true, L"s");
	m.device->SetSettings(settings);
	AT_PORTABLE_TEST_ASSERT(context, m.audio.mAdds == 2 && m.audio.mRemoves == 1);
	m.Stop();
	AT_PORTABLE_TEST_ASSERT(context, m.audio.mpSource == nullptr && m.audio.mRemoves == 2);
	return true;
}
bool ATTestAltirraKMKJZIRQMaskAndSticky(ATPortableTestContext& context) {
	for (const wchar_t *rev : {L"d",L"s",L"e"}) for (unsigned id=0; id<8; ++id) {
		Machine m(true,rev,id); m.Select(); const auto mask=uint8(1U<<id);
		m.Write(0xD1F8,uint8(~mask));
		m.device->ActivateButton(kATDeviceButton_IDEPlus2SwitchDisks,true);
		AT_PORTABLE_TEST_ASSERT(context,!m.target.level && (m.Read(0xD1FF)&mask)==0);
		m.Write(0xD1F8,mask); m.device->ActivateButton(kATDeviceButton_IDEPlus2SwitchDisks,false);
		AT_PORTABLE_TEST_ASSERT(context,!m.target.level);
		m.device->ActivateButton(kATDeviceButton_IDEPlus2SwitchDisks,true);
		const auto assertions=m.target.assertions;
		m.device->ActivateButton(kATDeviceButton_IDEPlus2SwitchDisks,false);
		m.device->ActivateButton(kATDeviceButton_IDEPlus2SwitchDisks,true);
		m.Deselect();
		AT_PORTABLE_TEST_ASSERT(context,m.target.level && m.target.assertions==assertions && (m.Debug(0xD1FF)&mask)==mask && (m.Read(0xD1FF)&mask)==mask);
		m.Select(); m.Write(0xD1F8,0);
		AT_PORTABLE_TEST_ASSERT(context,!m.target.level && !(m.Read(0xD1FF)&mask));
	}
	return true;
}
bool ATTestAltirraKMKJZNoIRQOnLegacy(ATPortableTestContext& context) {
	for (bool v2 : {false,true}) {
		Machine m(v2,L"c"); m.Select(); m.Write(0xD1F8,0xFF);
		m.device->ActivateButton(kATDeviceButton_IDEPlus2SwitchDisks,true);
		AT_PORTABLE_TEST_ASSERT(context,!m.target.level && !m.device->GetSupportedButtons());
	}
	Machine m; m.Select(); m.Write(0xD1F8,1);
	m.device->ActivateButton(kATDeviceButton_IDEPlus2SwitchDisks,true);
	AT_PORTABLE_TEST_ASSERT(context,m.target.level);
	m.device->SetSettings(Settings(true,L"c"));
	AT_PORTABLE_TEST_ASSERT(context,!m.target.level && !(m.Read(0xD1FF)&1));
	return true;
}
bool ATTestAltirraKMKJZCovoxAudioRebind(ATPortableTestContext& context) {
	Machine m(true,L"s"); CovoxAudioHost replacement;
	m.device->InitAudioOutput(&m.audio);
	AT_PORTABLE_TEST_ASSERT(context,m.audio.mAdds==1 && m.audio.mRemoves==0);
	m.device->InitAudioOutput(&replacement);
	AT_PORTABLE_TEST_ASSERT(context,!m.audio.mpSource && m.audio.mRemoves==1 && replacement.mpSource && replacement.mAdds==1);
	const auto start=m.core->mFastScheduler.GetTick(); m.Tick(28); m.Write(0xD1FB,0xA0);
	const auto output=replacement.Render(start);
	AT_PORTABLE_TEST_ASSERT(context,output.mLeft[1]==0.25f && output.mRight[1]==0.25f);
	m.Stop();
	AT_PORTABLE_TEST_ASSERT(context,!replacement.mpSource && replacement.mRemoves==1);
	return true;
}
bool ATTestAltirraKMKJZCovoxResetAndGating(ATPortableTestContext& context) {
	Machine m(true,L"s"); const auto start=m.core->mFastScheduler.GetTick();
	m.Tick(28); m.Write(0xD1FB,0xA0); m.device->WarmReset();
	m.Write(0xD1FB,0xA0);
	const auto empty=m.audio.Render(start);
	for (float x : empty.mLeft) AT_PORTABLE_TEST_ASSERT(context,x==0);
	for (float x : empty.mRight) AT_PORTABLE_TEST_ASSERT(context,x==0);
	m.Tick(CovoxAudioHost::kSamples*28); m.Write(0xD1FB,0x80);
	const auto output=m.audio.Render(start+CovoxAudioHost::kSamples*28);
	AT_PORTABLE_TEST_ASSERT(context,output.mLeft[1]==-0.25f && output.mRight[1]==-0.25f);
	return true;
}
