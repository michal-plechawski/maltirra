#ifndef f_AT_MIDIOUTPUT_MACOS_H
#define f_AT_MIDIOUTPUT_MACOS_H
#include <midioutput.h>

class IATMacMidiOutput : public IATNativeMidiOutput {
public:
	// Render stereo interleaved Float32 samples in manual mode, without a device.
	virtual bool Render(float *samples, uint32 frames) = 0;
};

vdrefptr<IATMacMidiOutput> ATCreateMacMidiOutput(bool manualRendering);
#endif
