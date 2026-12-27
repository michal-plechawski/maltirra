// Shared MIDI serial decoder and native output boundary. GPL v2 or later.
#ifndef f_AT_MIDIOUTPUT_H
#define f_AT_MIDIOUTPUT_H
#include <vd2/system/refcount.h>
#include <at/atcore/deviceserial.h>

class IATNativeMidiOutput : public IVDRefCount {
public:
	virtual void Reset() = 0;
	virtual void WriteShort(uint32 message) = 0;
};

vdrefptr<IATNativeMidiOutput> ATCreateNativeMidiOutput();

class ATMidiOutput final : public vdrefcounted<IATDeviceSerial> {
public:
	explicit ATMidiOutput(vdrefptr<IATNativeMidiOutput> output);
	~ATMidiOutput();
	void Reset();
	void *AsInterface(uint32 id) override;
	void SetOnStatusChange(const vdfunction<void(const ATDeviceSerialStatus&)>& fn) override;
	void SetTerminalState(const ATDeviceSerialTerminalState&) override;
	ATDeviceSerialStatus GetStatus() override;
	void SetOnReadReady(vdfunction<void()> fn) override;
	bool Read(uint32 baudRate, uint8& c, bool& framingError) override;
	bool Read(uint32& baudRate, uint8& c) override;
	void Write(uint32 baudRate, uint8 c) override;
	void FlushBuffers() override;
private:
	void ResetState();
	void ProcessMessageByte(uint8 c);
	void ProcessVoiceMessageStatus(uint8 c);
	void ProcessSystemCommonMessageStatus(uint8 c);
	void ProcessDataByte(uint8 c);
	bool mbInSysEx {};
	uint32 mState {};
	uint8 mMsgStatus {}, mMsgData1 {}, mMsgData2 {};
	vdrefptr<IATNativeMidiOutput> mpOutput;
};
#endif
