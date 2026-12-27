// Native Windows MIDI mapper output. GPL v2 or later.
#include <windows.h>
#include <mmsystem.h>
#include <midioutput.h>

namespace {
class ATWinMidiOutput final : public vdrefcounted<IATNativeMidiOutput> {
public:
	ATWinMidiOutput() { midiOutOpen(&mOutput, MIDI_MAPPER, 0, 0, CALLBACK_NULL); }
	~ATWinMidiOutput() {
		if (mOutput) { midiOutReset(mOutput); midiOutClose(mOutput); }
	}
	void Reset() override { if (mOutput) midiOutReset(mOutput); }
	void WriteShort(uint32 message) override { if (mOutput) midiOutShortMsg(mOutput, message); }
private:
	HMIDIOUT mOutput {};
};
}

vdrefptr<IATNativeMidiOutput> ATCreateNativeMidiOutput() {
	return vdmakerefptr(new ATWinMidiOutput);
}
