//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2015 Avery Lee
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program. If not, write to the Free Software
// Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

#include <settingssound.h>

#include <at/ataudio/audiooutput.h>
#include <at/ataudio/pokey.h>
#include <cassette.h>
#include <diskinterface.h>
#include <simulator.h>
#include <vd2/system/bitmath.h>
#include <vd2/system/registry.h>

void ATSettingsExchangeAudio(ATSimulator& sim, bool write, VDRegistryKey& key) {
	ATDiskInterface& diskIf = sim.GetDiskInterface(0);
	IATAudioOutput *audioOut = sim.GetAudioOutput();
	ATPokeyEmulator& pokey = sim.GetPokey();

	if (write) {
		key.setInt("Audio: Volume", VDGetFloatAsInt(audioOut->GetVolume()));
		key.setBool("Audio: Mute", audioOut->GetMute());
		key.setInt("Audio: Latency", audioOut->GetLatency());
		key.setInt("Audio: Extra buffer", audioOut->GetExtraBuffer());
		key.setInt("Audio: Api", audioOut->GetApi());
		key.setBool("Audio: Show debug info", sim.IsAudioStatusEnabled());

		key.setBool("Audio: Monitor enabled", sim.IsAudioMonitorEnabled());
		key.setBool("Audio: Scope enabled", sim.IsAudioScopeEnabled());

		key.setBool("Audio: Downmix stereo to mono", pokey.IsStereoAsMonoEnabled());
		key.setBool("Audio: Non-linear mixing", pokey.IsNonlinearMixingEnabled());
		key.setBool("Audio: Speaker filter enabled", pokey.IsSpeakerFilterEnabled());
		key.setBool("Audio: Serial noise enabled", pokey.IsSerialNoiseEnabled());

		key.setBool("Cassette: Load data as audio", sim.GetCassette().IsLoadDataAsAudioEnabled());

		key.setBool("Disk: Drive sounds", diskIf.AreDriveSoundsEnabled());

		key.setInt("Audio: Drive sounds volume", VDGetFloatAsInt(audioOut->GetMixLevel(kATAudioMix_Drive)));
		key.setInt("Audio: Covox volume", VDGetFloatAsInt(audioOut->GetMixLevel(kATAudioMix_Covox)));
	} else {
		float volume = VDGetIntAsFloat(key.getInt("Audio: Volume", VDGetFloatAsInt(0.5f)));
		if (!(volume >= 0.0f && volume <= 1.0f))
			volume = 0.5f;
		audioOut->SetVolume(volume);
		audioOut->SetMute(key.getBool("Audio: Mute", false));

		audioOut->SetLatency(key.getInt("Audio: Latency", 80));
		audioOut->SetExtraBuffer(key.getInt("Audio: Extra buffer", 100));
		audioOut->SetApi((ATAudioApi)key.getEnumInt("Audio: Api", kATAudioApiCount, kATAudioApi_WaveOut));

		sim.SetAudioStatusEnabled(key.getBool("Audio: Show debug info", false));

		sim.SetAudioMonitorEnabled(key.getBool("Audio: Monitor enabled", false));
		sim.SetAudioScopeEnabled(key.getBool("Audio: Scope enabled", false));

		pokey.SetStereoAsMonoEnabled(key.getBool("Audio: Downmix stereo to mono", false));
		pokey.SetNonlinearMixingEnabled(key.getBool("Audio: Non-linear mixing", pokey.IsNonlinearMixingEnabled()));
		pokey.SetSpeakerFilterEnabled(key.getBool("Audio: Speaker filter enabled", false));
		pokey.SetSerialNoiseEnabled(key.getBool("Audio: Serial noise enabled", true));

		sim.GetCassette().SetLoadDataAsAudioEnable(key.getBool("Cassette: Load data as audio", sim.GetCassette().IsLoadDataAsAudioEnabled()));

		bool enableDriveSounds = key.getBool("Disk: Drive sounds", diskIf.AreDriveSoundsEnabled());

		for(int i=0; i<15; ++i)
			sim.GetDiskInterface(i).SetDriveSoundsEnabled(enableDriveSounds);

		audioOut->SetMixLevel(kATAudioMix_Drive, VDGetIntAsFloat(key.getInt("Audio: Drive sounds volume", VDGetFloatAsInt(0.8f))));
		audioOut->SetMixLevel(kATAudioMix_Covox, VDGetIntAsFloat(key.getInt("Audio: Covox volume", VDGetFloatAsInt(1.0f))));
	}
}
