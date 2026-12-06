// Digital pin-level fixture for the production VIA and production scheduler.
#ifndef f_ATTEST_VIAPORTABLEFIXTURE_H
#define f_ATTEST_VIAPORTABLEFIXTURE_H
#include <functional>
#include <memory>
#include <vector>
#include <vd2/system/file.h>
#include <vd2/system/refcount.h>
#include <at/atcore/savestate.h>
#include <at/atcore/snapshot.h>
#include <at/atemulation/via.h>
#include <savestateio.h>

namespace VIAPortable {

// CB1 is exposed only when the serial engine owns it as an output. Existing
// GPIO users retain the original packed CA2/CB2/PB/PA word in mode zero.
constexpr uint32 kCB1 = 0x40000;

struct Edge {
	uint64 tick;
	uint32 pins;
};

struct Machine {
	Machine() {
		scheduler.SetRate(VDFraction(1000000, 1));
		via.SetInterruptFn([this](bool v) { irq = v; });
		via.SetPortOutputFn([](void *p, uint32 pins) {
			auto& f = *static_cast<Machine *>(p);
			f.edges.push_back({f.scheduler.GetTick64(), pins});
			if (f.onOutput) f.onOutput(pins);
		}, this);
		via.Init(&scheduler);
	}
	~Machine() { via.Shutdown(); }
	void Tick(unsigned n) { while (n--) { ATSCHEDULER_ADVANCE(&scheduler); } }
	uint16 Counter() const { return via.DebugReadByte(8) | uint16(via.DebugReadByte(9)) << 8; }
	void Timer(uint16 n) { via.WriteByte(8, uint8(n)); via.WriteByte(9, uint8(n >> 8)); }
	void Pulse() { via.SetPortBInput(0x40, 0x40); via.SetPortBInput(0, 0x40); }
	void ExternalBit(bool data) {
		via.SetCB2Input(data);
		via.SetCB1Input(false);
		Tick(1);
		via.SetCB1Input(true);
		Tick(1);
	}
	ATScheduler scheduler;
	bool irq = false;
	std::vector<Edge> edges;
	std::function<void(uint32)> onOutput;
	ATVIA6522Emulator via;
};

inline vdrefptr<IATObjectState> RoundTrip(IATObjectState& state) {
	VDMemoryBufferStream stream;
	std::unique_ptr<IATSaveStateSerializer> writer(ATCreateSaveStateSerializer());
	writer->Serialize(stream, state, L"VIA timer and serial state");
	stream.Seek(0);
	std::unique_ptr<IATSaveStateDeserializer> reader(ATCreateSaveStateDeserializer());
	vdrefptr<IATSerializable> result;
	reader->Deserialize(stream, ~result);
	return vdrefptr<IATObjectState>(static_cast<IATObjectState *>(result.get()));
}
}
#endif
