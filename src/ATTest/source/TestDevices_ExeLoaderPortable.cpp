#include <array>
#include <algorithm>
#include <memory>
#include <string>
#include <vector>
#include <at/attest/portabletest.h>
#include <at/atcore/device.h>
#include <at/atcore/devicesio.h>
#include <at/atcore/propertyset.h>
#include <devicemanager.h>
#include "hostdeviceportablefixture.h"
#include "siomanagerportablefixture.h"
#include "simulatorportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefExeLoader;

namespace {
using Bytes = std::vector<uint8>;
void Word(Bytes& data, uint16 value) { data.push_back(uint8(value)); data.push_back(uint8(value >> 8)); }
void Segment(Bytes& data, uint16 start, const Bytes& payload) {
	Word(data, start);
	Word(data, uint16(start + payload.size() - 1));
	data.insert(data.end(), payload.begin(), payload.end());
}
struct ExeLoaderFixture {
	ExeLoaderFixture() : host(std::make_unique<SIOPortableFixture>()) {}
	~ExeLoaderFixture() { if (device) device->Shutdown(); }
	void Load(const VDStringW& path, bool noBasic = false) {
		ATPropertySet settings;
		settings.SetString("path", path.c_str());
		settings.SetBool("nobasic", noBasic);
		g_ATDeviceDefExeLoader.mpFactoryFn(settings, ~device);
		device->SetSettings(settings);
		sio = static_cast<IATDeviceSIO *>(device->AsInterface(IATDeviceSIO::kTypeID));
		sio->InitSIO(&host->mManager);
	}
	std::vector<uint8> Wire(uint8 deviceId, uint8 command, uint8 aux1, uint8 aux2, uint32 cycles = 300000) {
		host->ReceiveClock();
		host->Command(deviceId, command, aux1, aux2);
		return host->Collect(cycles);
	}
	std::unique_ptr<SIOPortableFixture> host;
	vdrefptr<IATDevice> device;
	IATDeviceSIO *sio = nullptr;
};
std::vector<uint8> ReadSegment(ExeLoaderFixture& f, uint8 sequence) {
	return f.Wire(0xFE, 0x52, sequence, 0, 30000);
}
uint16 ReplyWord(const std::vector<uint8>& reply, size_t offset) {
	return uint16(reply[offset]) | uint16(reply[offset + 1] << 8);
}
}

bool ATTestAltirraExeLoaderFirmwareAndStatus(ATPortableTestContext& context) {
	HostDevicePortable::Sandbox files;
	const auto path = files.File(L"simple.xex");
	Bytes xex {0xFF, 0xFF};
	Segment(xex, 0x2000, Bytes {0xA9, 0x42, 0x60});
	files.Write(L"simple.xex", xex);
	ExeLoaderFixture f;
	f.Load(path);
	ATPropertySet settings;
	f.device->GetSettings(settings);
	ATDeviceInfo info {};
	f.device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef != nullptr && std::wstring(settings.GetString("path", L"")) == path.c_str());
	auto status = f.Wire(0x31, 0x53, 0, 0);
	AT_PORTABLE_TEST_ASSERT(context, status.size() == 7 && status[0] == 'A' && status[1] == 'C');
	AT_PORTABLE_TEST_ASSERT(context, status[2] == 0 && status[3] == 0xFF && status[4] == 0xE0 && status[5] == 0 && status[6] == ATComputeSIOChecksum(status.data() + 2, 4));
	auto firmware = f.Wire(0x31, 0x52, 1, 0);
	AT_PORTABLE_TEST_ASSERT(context, firmware.size() == 131 && firmware[0] == 'A' && firmware[1] == 'C');
	AT_PORTABLE_TEST_ASSERT(context, firmware[2] == 0 && firmware[3] == 4 && firmware[4] == 0 && firmware[5] == 7);
	AT_PORTABLE_TEST_ASSERT(context, firmware.back() == ATComputeSIOChecksum(firmware.data() + 2, 128));
	auto patchSector = f.Wire(0x31, 0x52, 4, 0);
	AT_PORTABLE_TEST_ASSERT(context, patchSector.size() == 131 && patchSector[0] == 'A' && patchSector[1] == 'C');
	AT_PORTABLE_TEST_ASSERT(context, patchSector[129] == uint8(f.host->mManager.GetHighSpeedIndex()));
	AT_PORTABLE_TEST_ASSERT(context, patchSector.back() == ATComputeSIOChecksum(patchSector.data() + 2, 128));
	return true;
}

bool ATTestAltirraExeLoaderSegmentSequenceAndRunAddress(ATPortableTestContext& context) {
	HostDevicePortable::Sandbox files;
	const auto path = files.File(L"segment.xex");
	Bytes xex {0xFF, 0xFF};
	Segment(xex, 0x2000, Bytes {0xA9, 0x42, 0x60});
	files.Write(L"segment.xex", xex);
	ExeLoaderFixture f;
	f.Load(path);
	auto memlo = ReadSegment(f, 0);
	AT_PORTABLE_TEST_ASSERT(context, memlo.size() == 11 && memlo[0] == 'A' && memlo[1] == 'C');
	AT_PORTABLE_TEST_ASSERT(context, ReplyWord(memlo, 2) == 0x02E7 && ReplyWord(memlo, 6) == 2 && ReplyWord(memlo, 8) == 1);
	AT_PORTABLE_TEST_ASSERT(context, memlo.back() == ATComputeSIOChecksum(memlo.data() + 2, 8));
	AT_PORTABLE_TEST_ASSERT(context, ReadSegment(f, 1) == std::vector<uint8>({'A','C',0,9,9}));
	AT_PORTABLE_TEST_ASSERT(context, ReadSegment(f, 1) == std::vector<uint8>({'A','C',0,9,9})); // retry last data block
	auto runad = ReadSegment(f, 0);
	AT_PORTABLE_TEST_ASSERT(context, runad.size() == 11 && ReplyWord(runad, 2) == 0x02E0 && ReplyWord(runad, 6) == 2 && ReplyWord(runad, 8) == 3);
	AT_PORTABLE_TEST_ASSERT(context, ReadSegment(f, 1) == std::vector<uint8>({'A','C',0,0x20,0x20}));
	auto code = ReadSegment(f, 0);
	AT_PORTABLE_TEST_ASSERT(context, code.size() == 11 && ReplyWord(code, 2) == 0x2000 && ReplyWord(code, 6) == 3 && ReplyWord(code, 8) == 5);
	AT_PORTABLE_TEST_ASSERT(context, ReadSegment(f, 1) == std::vector<uint8>({'A','C',0xA9,0x42,0x60,ATComputeSIOChecksum(xex.data() + 6, 3)}));
	return true;
}

bool ATTestAltirraExeLoaderChunkingAndNoBasicPreload(ATPortableTestContext& context) {
	HostDevicePortable::Sandbox files;
	const auto path = files.File(L"large.xex");
	Bytes xex {0xFF, 0xFF};
	Segment(xex, 0x3000, Bytes(4097, 0xA6));
	files.Write(L"large.xex", xex);
	ExeLoaderFixture f;
	f.Load(path, true);
	ATPropertySet settings;
	f.device->GetSettings(settings);
	AT_PORTABLE_TEST_ASSERT(context, settings.GetBool("nobasic"));
	// The BASIC-disable preload is an assembled XEX segment at $0680.
	auto basicDisable = ReadSegment(f, 0);
	AT_PORTABLE_TEST_ASSERT(context, basicDisable.size() == 11 && ReplyWord(basicDisable, 2) == 0x0680 && ReplyWord(basicDisable, 6) == 104);
	// Its code and INITAD payloads precede the MEMLO preload at $02E7.
	auto firstData = f.Wire(0xFE, 0x52, 1, 0, 300000);
	AT_PORTABLE_TEST_ASSERT(context, firstData.size() == 107 && firstData[0] == 'A' && firstData[1] == 'C');
	AT_PORTABLE_TEST_ASSERT(context, firstData[2] == 0xAD && firstData[3] == 0x03); // first bytes from $0680 code
	auto memlo = ReadSegment(f, 0);
	AT_PORTABLE_TEST_ASSERT(context, memlo.size() == 11 && ReplyWord(memlo, 2) == 0x02E2 && ReplyWord(memlo, 6) == 2);
	static constexpr uint8 initAD[] {0x80, 0x06};
	AT_PORTABLE_TEST_ASSERT(context, ReadSegment(f, 1) == std::vector<uint8>({'A','C',initAD[0],initAD[1],ATComputeSIOChecksum(initAD, sizeof initAD)}));
	memlo = ReadSegment(f, 0);
	AT_PORTABLE_TEST_ASSERT(context, memlo.size() == 11 && ReplyWord(memlo, 2) == 0x02E7 && ReplyWord(memlo, 6) == 2);
	ReadSegment(f, 1);
	auto runad = ReadSegment(f, 0);
	AT_PORTABLE_TEST_ASSERT(context, runad.size() == 11 && ReplyWord(runad, 2) == 0x02E0 && ReplyWord(runad, 6) == 2);
	AT_PORTABLE_TEST_ASSERT(context, ReadSegment(f, 1) == std::vector<uint8>({'A','C',0,0x30,0x30}));
	auto chunk = ReadSegment(f, 0);
	AT_PORTABLE_TEST_ASSERT(context, chunk.size() == 11 && ReplyWord(chunk, 2) == 0x3000 && ReplyWord(chunk, 6) == 4096 && ReplyWord(chunk, 8) == 9);
	const auto chunkData = f.Wire(0xFE, 0x52, 1, 0, 5000000);
	AT_PORTABLE_TEST_ASSERT(context, chunkData.size() == 4099 && chunkData[0] == 'A' && chunkData[1] == 'C');
	AT_PORTABLE_TEST_ASSERT(context, std::all_of(chunkData.begin() + 2, chunkData.end() - 1, [](uint8 b) { return b == 0xA6; }));
	AT_PORTABLE_TEST_ASSERT(context, chunkData.back() == ATComputeSIOChecksum(chunkData.data() + 2, 4096));
	const auto tail = ReadSegment(f, 0);
	AT_PORTABLE_TEST_ASSERT(context, tail.size() == 11 && ReplyWord(tail, 2) == 0x4000 && ReplyWord(tail, 6) == 1 && ReplyWord(tail, 8) == 11);
	AT_PORTABLE_TEST_ASSERT(context, (ReadSegment(f, 1) == Bytes {'A', 'C', 0xA6, 0xA6}));
	return true;
}

bool ATTestAltirraExeLoaderMalformedAndShutdown(ATPortableTestContext& context) {
	HostDevicePortable::Sandbox files;
	const auto path = files.File(L"truncated.xex");
	Bytes xex {0xFF, 0xFF, 0x00, 0x30, 0x05, 0x30, 0x71, 0x72};
	files.Write(L"truncated.xex", xex);
	ExeLoaderFixture f;
	f.Load(path);
	auto memlo = ReadSegment(f, 0);
	AT_PORTABLE_TEST_ASSERT(context, memlo.size() == 11 && ReplyWord(memlo, 2) == 0x02E7);
	ReadSegment(f, 1);
	auto runad = ReadSegment(f, 0);
	AT_PORTABLE_TEST_ASSERT(context, runad.size() == 11 && ReplyWord(runad, 2) == 0x02E0 && ReplyWord(runad, 6) == 2);
	ReadSegment(f, 1);
	auto partial = ReadSegment(f, 0);
	AT_PORTABLE_TEST_ASSERT(context, partial.size() == 11 && ReplyWord(partial, 2) == 0x3000 && ReplyWord(partial, 6) == 2);
	AT_PORTABLE_TEST_ASSERT(context, ReadSegment(f, 1) == std::vector<uint8>({'A','C',0x71,0x72,ATComputeSIOChecksum(xex.data() + 6, 2)}));
	f.device->Shutdown();
	AT_PORTABLE_TEST_ASSERT(context, f.sio->OnSerialBeginCommand({}) == IATDeviceSIO::kCmdResponse_NotHandled);
	AT_PORTABLE_TEST_ASSERT(context, f.Wire(0x31, 0x53, 0, 0).empty());
	for (const Bytes& invalid : {Bytes {}, Bytes {0xFF,0xFF,0x00,0x30,0x00,0x20}}) {
		files.Write(L"invalid.xex", invalid);
		ExeLoaderFixture rejected;
		rejected.Load(files.File(L"invalid.xex"));
		AT_PORTABLE_TEST_ASSERT(context, rejected.Wire(0x31, 0x53, 0, 0).empty());
	}
	return true;
}

bool ATTestAltirraExeLoaderExplicitRunAddressAndEOF(ATPortableTestContext& context) {
	HostDevicePortable::Sandbox files;
	const auto path = files.File(L"explicit-runad.xex");
	Bytes xex {0xFF, 0xFF};
	Segment(xex, 0x02E0, Bytes {0x56, 0x34});
	Segment(xex, 0x02E2, Bytes {0x78, 0x56});
	Segment(xex, 0x2000, Bytes {0x60});
	files.Write(L"explicit-runad.xex", xex);
	ExeLoaderFixture f;
	f.Load(path);
	ReadSegment(f, 0); ReadSegment(f, 1); // MEMLO preload
	auto runad = ReadSegment(f, 0);
	AT_PORTABLE_TEST_ASSERT(context, runad.size() == 11 && ReplyWord(runad, 2) == 0x02E0 && ReplyWord(runad, 6) == 2);
	AT_PORTABLE_TEST_ASSERT(context, ReadSegment(f, 1) == std::vector<uint8>({'A','C',0x56,0x34,ATComputeSIOChecksum(xex.data() + 6, 2)}));
	auto initad = ReadSegment(f, 0);
	AT_PORTABLE_TEST_ASSERT(context, initad.size() == 11 && ReplyWord(initad, 2) == 0x02E2 && ReplyWord(initad, 6) == 2);
	AT_PORTABLE_TEST_ASSERT(context, ReadSegment(f, 1) == std::vector<uint8>({'A','C',0x78,0x56,ATComputeSIOChecksum(xex.data() + 12, 2)}));
	auto code = ReadSegment(f, 0);
	AT_PORTABLE_TEST_ASSERT(context, code.size() == 11 && ReplyWord(code, 2) == 0x2000 && ReplyWord(code, 6) == 1);
	AT_PORTABLE_TEST_ASSERT(context, ReadSegment(f, 1) == std::vector<uint8>({'A','C',0x60,ATComputeSIOChecksum(xex.data() + 18, 1)}));
	const auto eof = ReadSegment(f, 0);
	AT_PORTABLE_TEST_ASSERT(context, eof.size() == 11 && eof[0] == 'A' && eof[1] == 'C');
	AT_PORTABLE_TEST_ASSERT(context, std::all_of(eof.begin() + 2, eof.begin() + 10, [](uint8 b) { return b == 0; }) && eof[10] == 0);
	return true;
}

bool ATTestAltirraExeLoaderBootsXEXWithoutRUNAD(ATPortableTestContext& context) {
	HostDevicePortable::Sandbox files;
	const auto path = files.File(L"boot-no-runad.xex");
	Bytes xex {0xFF, 0xFF};
	// LDA #$5A; STA $7000; JMP $2005. No RUNAD segment: loader must synthesize it.
	Segment(xex, 0x2000, Bytes {0xA9,0x5A,0x8D,0x00,0x70,0x4C,0x05,0x20});
	files.Write(L"boot-no-runad.xex", xex);
	ATSimulatorTest::Machine machine;
	ATPropertySet settings;
	settings.SetString("path", path.c_str());
	auto *device = machine.sim->GetDeviceManager()->AddDevice(&g_ATDeviceDefExeLoader, settings);
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	machine.sim->SetSIOPatchEnabled(false);
	machine.Boot();
	for (unsigned i = 0; i < 300 && machine.sim->DebugReadByte(0x7000) != 0x5A; ++i)
		AT_PORTABLE_TEST_ASSERT(context, machine.Frames(1));
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->DebugReadByte(0x7000) == 0x5A);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetCPU().GetInsnPC() == 0x2005);
	return true;
}

bool ATTestAltirraExeLoaderNoBasicInitExecution(ATPortableTestContext& context) {
	HostDevicePortable::Sandbox files;
	Bytes xex {0xFF, 0xFF};
	// The main program overlaps BASIC ROM and copies the INITAD routine's
	// result. It can execute only after both firmware stages have succeeded.
	Segment(xex, 0xA000, Bytes {0xAD,1,0x70,0x8D,0,0x70,0x4C,6,0xA0});
	Segment(xex, 0x3000, Bytes {0xA9,0x5A,0x8D,1,0x70,0x60});
	Segment(xex, 0x02E2, Bytes {0,0x30});
	files.Write(L"nobasic-init.xex", xex);
	ATSimulatorTest::Machine machine;
	ATPropertySet settings;
	settings.SetString("path", files.File(L"nobasic-init.xex").c_str());
	settings.SetBool("nobasic", true);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->GetDeviceManager()->AddDevice(&g_ATDeviceDefExeLoader, settings));
	machine.sim->SetSIOPatchEnabled(false);
	machine.Boot();
	for (unsigned i = 0; i < 300 && machine.sim->DebugReadByte(0x7000) != 0x5A; ++i)
		AT_PORTABLE_TEST_ASSERT(context, machine.Frames(1));
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->DebugReadByte(0x7000) == 0x5A && machine.sim->DebugReadByte(0x7001) == 0x5A);
	AT_PORTABLE_TEST_ASSERT(context, machine.sim->DebugReadByte(0xA000) == 0xAD && machine.sim->GetCPU().GetInsnPC() == 0xA006);
	return true;
}
