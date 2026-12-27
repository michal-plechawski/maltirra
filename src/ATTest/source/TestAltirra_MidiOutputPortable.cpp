#include <at/attest/portabletest.h>
#include <vector>
#include <at/atcore/deviceserial.h>
#include <midioutput.h>

namespace {
class Sink final : public vdrefcounted<IATNativeMidiOutput> {
public:
	void Reset() override { ++resets; messages.clear(); }
	void WriteShort(uint32 message) override { messages.push_back(message); }
	uint32 resets {};
	std::vector<uint32> messages;
};

uint32 Msg(uint8 status, uint8 d1 = 0, uint8 d2 = 0) { return status | (uint32)d1 << 8 | (uint32)d2 << 16; }
}

bool ATTestAltirraMidiOutputVoiceMessages(ATPortableTestContext& context) {
	auto sink = vdrefptr<Sink>(new Sink);
	ATMidiOutput midi(sink);
	midi.Write(31250, 0x90); midi.Write(31250, 60); midi.Write(31250, 100);
	midi.Write(31250, 0xC2); midi.Write(31250, 7);
	AT_PORTABLE_TEST_ASSERT(context, sink->messages == std::vector<uint32>({Msg(0x90,60,100), Msg(0xC2,7)}));
	return true;
}

bool ATTestAltirraMidiOutputRunningStatusRealtime(ATPortableTestContext& context) {
	auto sink = vdrefptr<Sink>(new Sink); ATMidiOutput midi(sink);
	midi.Write(31250, 0xB0); midi.Write(31250, 1); midi.Write(31250, 2);
	midi.Write(31250, 0xF8); midi.Write(31250, 3); midi.Write(31250, 4);
	AT_PORTABLE_TEST_ASSERT(context, sink->messages == std::vector<uint32>({Msg(0xB0,1,2), Msg(0xF8), Msg(0xB0,3,4)}));
	return true;
}

bool ATTestAltirraMidiOutputSystemCommon(ATPortableTestContext& context) {
	auto sink = vdrefptr<Sink>(new Sink); ATMidiOutput midi(sink);
	midi.Write(31250, 0xF1); midi.Write(31250, 12);
	midi.Write(31250, 0xF2); midi.Write(31250, 34); midi.Write(31250, 56);
	midi.Write(31250, 0xF3); midi.Write(31250, 9);
	midi.Write(31250, 0xF6);
	AT_PORTABLE_TEST_ASSERT(context, sink->messages == std::vector<uint32>({Msg(0xF1,12), Msg(0xF2,34,56), Msg(0xF3,9), Msg(0xF6)}));
	return true;
}

bool ATTestAltirraMidiOutputSysEx(ATPortableTestContext& context) {
	auto sink = vdrefptr<Sink>(new Sink); ATMidiOutput midi(sink);
	midi.Write(31250, 0xF0); midi.Write(31250, 1); midi.Write(31250, 2); midi.Write(31250, 0xF7);
	midi.Write(31250, 0xC0); midi.Write(31250, 5);
	AT_PORTABLE_TEST_ASSERT(context, sink->messages == std::vector<uint32>({Msg(0xC0,5)}));
	return true;
}

bool ATTestAltirraMidiOutputBaudAndReset(ATPortableTestContext& context) {
	auto sink = vdrefptr<Sink>(new Sink); ATMidiOutput midi(sink);
	midi.Write(29687, 0xC0); midi.Write(29687, 3);
	midi.Write(32812, 0xC0); midi.Write(32812, 4);
	midi.Write(29686, 0xC0); midi.Write(29686, 5);
	midi.Write(32813, 0xC0); midi.Write(32813, 6);
	AT_PORTABLE_TEST_ASSERT(context, sink->messages == std::vector<uint32>({Msg(0xC0,3), Msg(0xC0,4)}));
	midi.Write(31250, 0x90); midi.Write(31250, 61);
	const auto previousResets = sink->resets;
	midi.Reset(); midi.Write(31250, 100);
	AT_PORTABLE_TEST_ASSERT(context, sink->resets == previousResets + 1 && sink->messages.empty());
	midi.Write(31250, 0xC1); midi.Write(31250, 8);
	AT_PORTABLE_TEST_ASSERT(context, sink->messages == std::vector<uint32>({Msg(0xC1,8)}));
	return true;
}
