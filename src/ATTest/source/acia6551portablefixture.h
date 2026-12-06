// Byte-level serial peer using the production ACIA and both real schedulers.
#ifndef f_ATTEST_ACIA6551PORTABLEFIXTURE_H
#define f_ATTEST_ACIA6551PORTABLEFIXTURE_H
#include <deque>
#include <functional>
#include <memory>
#include <utility>
#include <vector>
#include <vd2/system/file.h>
#include <vd2/system/refcount.h>
#include <at/atcore/savestate.h>
#include <at/atcore/snapshot.h>
#include <at/atemulation/acia.h>
#include <savestateio.h>
namespace ACIA6551Portable {
struct Transmit { uint8 data; uint32 baud; uint64 tick; };
struct Machine {
	Machine() {
		clock.SetRate(VDFraction(1920000, 1)); slow.SetRate(VDFraction(1920000, 114));
		chip.SetInterruptFn([this](bool v) { irq = v; if (onIRQ) onIRQ(v); });
		chip.SetControlFn([this](bool rts, bool dtr) { controls.emplace_back(rts, dtr); });
		chip.SetTransmitFn([this](uint8 b, uint32 rate) {
			tx.push_back({b, rate, clock.GetTick64()});
			if (onTransmit) onTransmit(b, rate);
		});
		chip.SetReceiveReadyFn([this] {
			ready.push_back(slow.GetTick64());
			if (onReady) onReady();
		});
		chip.Init(&clock, &slow); chip.Reset();
		chip.SetDCD(true, false); chip.SetDSR(true, false);
		controls.clear(); ready.clear();
	}
	~Machine() { chip.Shutdown(); }
	void Fast(unsigned n) { while (n--) { ATSCHEDULER_ADVANCE(&clock); } }
	void Slow(unsigned n) { while (n--) { ATSCHEDULER_ADVANCE(&slow); } }
	void Enable(uint8 command = 9, uint8 control = 0x1F) { chip.WriteByte(2, command); chip.WriteByte(3, control); }
	uint8 Status() const { return chip.DebugReadByte(1); }
	ATScheduler clock, slow;
	bool irq = false;
	std::vector<Transmit> tx;
	std::vector<std::pair<bool, bool>> controls;
	std::vector<uint64> ready;
	std::function<void()> onReady;
	std::function<void(bool)> onIRQ;
	std::function<void(uint8, uint32)> onTransmit;
	ATACIA6551Emulator chip;
};
inline vdrefptr<IATObjectState> RoundTrip(IATObjectState& state) {
	VDMemoryBufferStream stream;
	std::unique_ptr<IATSaveStateSerializer> w(ATCreateSaveStateSerializer());
	w->Serialize(stream, state, L"ACIA6551 portable state"); stream.Seek(0);
	std::unique_ptr<IATSaveStateDeserializer> r(ATCreateSaveStateDeserializer());
	vdrefptr<IATSerializable> result; r->Deserialize(stream, ~result);
	return vdrefptr<IATObjectState>(static_cast<IATObjectState *>(result.get()));
}
}
#endif
