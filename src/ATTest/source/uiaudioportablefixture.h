// Actual production POKEY chips, clocks and monitor buffers for presentation tests.
#ifndef f_ATTEST_UIAUDIOPORTABLEFIXTURE_H
#define f_ATTEST_UIAUDIOPORTABLEFIXTURE_H
#include <utility>
#include <at/ataudio/pokeytables.h>
#include <at/atcore/scheduler.h>
#include <audiomonitor.h>

namespace ATUIAudioTest {
struct Connections final : IATPokeyEmulatorConnections {
	void PokeyAssertIRQ(bool) override {}
	void PokeyNegateIRQ(bool) override {}
	void PokeyBreak() override {}
	bool PokeyIsInInterrupt() const override { return false; }
	bool PokeyIsKeyPushOK(uint8, bool) const override { return true; }
};
struct Fixture {
	ATScheduler scheduler;
	Connections connections;
	ATPokeyTables tables;
	ATPokeyEmulator pokey {false}, secondPokey {true};
	ATAudioMonitor monitor, secondMonitor;
	Fixture() {
		pokey.Init(&connections, &scheduler, nullptr, &tables);
		secondPokey.Init(&connections, &scheduler, nullptr, &tables);
		pokey.ColdReset(); secondPokey.ColdReset();
	}
	~Fixture() {
		monitor.Shutdown(); secondMonitor.Shutdown(); pokey.SetSlave(nullptr);
		pokey.ColdReset(); secondPokey.ColdReset();
	}
	void Attach(ATAudioMonitor::PublishFn publisher = {}) { monitor.Init(&pokey, std::move(publisher), false); }
	ATPokeyAudioLog& Log(bool secondary = false) {
		ATPokeyAudioLog *log; ATPokeyRegisterState *registers;
		(secondary ? secondMonitor : monitor).Update(&log, &registers);
		return *log;
	}
	void Tick(uint32 cycles) { while(cycles--) ATSCHEDULER_ADVANCE(&scheduler); }
	void Frame(uint32 lines = 262, bool secondary = false) {
		Tick(lines * 114);
		(secondary ? secondPokey : pokey).AdvanceFrame(false, scheduler.GetTick64());
	}
	void Sound(ATPokeyEmulator& chip, uint8 control = 0x1f) {
		chip.WriteByte(15, 3); chip.WriteByte(8, 0x40); chip.WriteByte(0, 5);
		chip.WriteByte(1, control); chip.WriteByte(9, 0);
	}
};
}
#endif
