// Native macOS General MIDI output through AVFAudio. GPL v2 or later.
#import <AVFAudio/AVFAudio.h>
#include <AudioUnit/AudioUnit.h>
#include <algorithm>
#include <midioutput_macos.h>
#include <vd2/system/error.h>

namespace {
class ATMacMidiOutput final : public vdrefcounted<IATMacMidiOutput> {
public:
	~ATMacMidiOutput() {
		[mEngine stop];
		if (mInstrument) [mEngine detachNode:mInstrument];
		[mBuffer release]; [mInstrument release]; [mEngine release];
	}
	void Init(bool manual) {
		@autoreleasepool {
			mbManual = manual;
			mEngine = [[AVAudioEngine alloc] init];
			AudioComponentDescription description {};
			description.componentType = kAudioUnitType_MusicDevice;
			description.componentSubType = kAudioUnitSubType_DLSSynth;
			description.componentManufacturer = kAudioUnitManufacturer_Apple;
			mInstrument = [[AVAudioUnitMIDIInstrument alloc] initWithAudioComponentDescription:description];
			if (!mEngine || !mInstrument) throw MyError("Cannot create the system MIDI synthesizer.");
			[mEngine attachNode:mInstrument];
			AVAudioFormat *format = [[[AVAudioFormat alloc] initStandardFormatWithSampleRate:44100 channels:2] autorelease];
			[mEngine connect:mInstrument to:mEngine.mainMixerNode format:format];
			NSError *error = nil;
			if (manual) {
				if (![mEngine enableManualRenderingMode:AVAudioEngineManualRenderingModeOffline format:format maximumFrameCount:512 error:&error])
					throw MyError("Cannot configure MIDI rendering: %s", error.localizedDescription.UTF8String);
				mBuffer = [[AVAudioPCMBuffer alloc] initWithPCMFormat:format frameCapacity:512];
				if (!mBuffer) throw MyMemoryError();
			}
			[mEngine prepare];
			if (![mEngine startAndReturnError:&error])
				throw MyError("Cannot start MIDI audio: %s", error.localizedDescription.UTF8String);
		}
	}
	void Reset() override {
		for (uint8 channel = 0; channel < 16; ++channel) {
			[mInstrument sendController:120 withValue:0 onChannel:channel];
			[mInstrument sendController:123 withValue:0 onChannel:channel];
		}
		[mEngine reset];
	}
	void WriteShort(uint32 message) override {
		[mInstrument sendMIDIEvent:uint8(message) data1:uint8(message >> 8) data2:uint8(message >> 16)];
	}
	bool Render(float *samples, uint32 frames) override {
		if (!mbManual || (!samples && frames)) return false;
		@autoreleasepool {
			while (frames) {
				const uint32 count = std::min<uint32>(frames, 512);
				NSError *error = nil;
				const auto result = [mEngine renderOffline:count toBuffer:mBuffer error:&error];
				if (result != AVAudioEngineManualRenderingStatusSuccess || mBuffer.frameLength != count) return false;
				const float *left = mBuffer.floatChannelData[0], *right = mBuffer.floatChannelData[1];
				for (uint32 i = 0; i < count; ++i) { *samples++ = left[i]; *samples++ = right[i]; }
				frames -= count;
			}
		}
		return true;
	}
private:
	AVAudioEngine *mEngine = nil;
	AVAudioUnitMIDIInstrument *mInstrument = nil;
	AVAudioPCMBuffer *mBuffer = nil;
	bool mbManual = false;
};
}

vdrefptr<IATMacMidiOutput> ATCreateMacMidiOutput(bool manualRendering) {
	vdrefptr output {new ATMacMidiOutput};
	output->Init(manualRendering);
	return output;
}

vdrefptr<IATNativeMidiOutput> ATCreateNativeMidiOutput() {
	return ATCreateMacMidiOutput(false);
}
