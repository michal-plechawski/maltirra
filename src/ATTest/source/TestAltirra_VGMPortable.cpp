// Portable tests for the production VGM player and machine services.

#include <algorithm>
#include <memory>
#include <vector>

#include <vd2/system/binary.h>
#include <vd2/system/file.h>
#include <vd2/system/zip.h>
#include <at/atio/blobimage.h>
#include <at/attest/portabletest.h>
#include <at/atcore/deviceimpl.h>
#include <at/atcore/scheduler.h>
#include <at/ataudio/pokey.h>
#include <at/ataudio/pokeytables.h>
#include <devicemanager.h>
#include <memorymanager.h>
#include <vgmplayer.h>
#include "maincpuportablefixture.h"

namespace {
	using Bytes = std::vector<uint8>;

	class Connections final : public IATPokeyEmulatorConnections {
	public:
		void PokeyAssertIRQ(bool) override { ++mIRQAsserts; }
		void PokeyNegateIRQ(bool) override { ++mIRQNegates; }
		void PokeyBreak() override {}
		bool PokeyIsInInterrupt() const override { return false; }
		bool PokeyIsKeyPushOK(uint8, bool) const override { return true; }
		uint32 mIRQAsserts = 0;
		uint32 mIRQNegates = 0;
	};

	class Scheduling final : public IATDeviceSchedulingService {
	public:
		explicit Scheduling(ATScheduler& scheduler) : mScheduler(scheduler) {}
		ATScheduler *GetMachineScheduler() const override { return &mScheduler; }
		ATScheduler *GetSlowScheduler() const override { return &mScheduler; }
		ATScheduler& mScheduler;
	};

	struct Machine {
		Machine()
			: mCore(std::make_unique<MainCPUPortableFixture>())
			, mScheduling(mCore->mFastScheduler)
			, mPlayer(new ATDeviceVGMPlayer)
		{
			mCore->mFastScheduler.SetRate(VDFraction(1789772, 1));
			mPokey.Init(&mConnections, &mCore->mFastScheduler, nullptr, &mTables);
			mPokey.ColdReset();
			mSlave.Init(&mConnections, &mCore->mFastScheduler, nullptr, &mTables);
			mSlave.ColdReset();
			mPokey.SetSlave(&mSlave);
			mManager.RegisterService(&mCore->mMemory);
			mManager.RegisterService<IATDeviceSchedulingService>(&mScheduling);
			mPlayer->SetManager(&mManager);
			mPlayer->Init();
		}
		~Machine() {
			if (mPlayer) {
				mPlayer->Shutdown();
				mPlayer->SetManager(nullptr);
			}
			mPokey.ColdReset();
			mSlave.ColdReset();
		}
		void Load(const Bytes& data, double clock = 1789772.0) {
			VDMemoryStream stream(data.data(), static_cast<uint32>(data.size()));
			mPlayer->Load(mPokey, clock, stream);
		}
		void Tick(uint32 count) {
			while (count--)
				ATSCHEDULER_ADVANCE(&mCore->mFastScheduler);
		}
		uint8 Read(uint16 address) { return mCore->mMemory.ReadByte(address); }
		void Write(uint16 address, uint8 value) { mCore->mMemory.WriteByte(address, value); }

		std::unique_ptr<MainCPUPortableFixture> mCore;
		Connections mConnections;
		ATPokeyTables mTables;
		ATPokeyEmulator mPokey { false };
		ATPokeyEmulator mSlave { true };
		Scheduling mScheduling;
		ATDeviceManager mManager;
		vdrefptr<ATDeviceVGMPlayer> mPlayer;
	};

	Bytes MakeVGM(const Bytes& commands, uint32 clock = 1789772, bool stereo = false, uint32 version = 0x0161) {
		// VGM 1.50+ data begins at 0x34 + dataOffset. Keep the POKEY clock field
		// at absolute offset 0xB0 and place the command stream immediately after it.
		Bytes data(0xC0, 0);
		VDWriteUnalignedLEU32(data.data(), 0x206D6756);
		VDWriteUnalignedLEU32(data.data() + 8, version);
		VDWriteUnalignedLEU32(data.data() + 0x34, 0x8C);
		VDWriteUnalignedLEU32(data.data() + 0xB0, (clock & 0x3FFFFFFF) | (stereo ? 0x40000000 : 0));
		data.insert(data.end(), commands.begin(), commands.end());
		VDWriteUnalignedLEU32(data.data() + 4, static_cast<uint32>(data.size() - 4));
		return data;
	}

	bool ThrowsLoad(const Bytes& data) {
		try {
			auto machine = std::make_unique<Machine>();
			machine->Load(data);
		} catch (...) {
			return true;
		}
		return false;
	}
}

bool ATTestAltirraVGMHeaderAndClock(ATPortableTestContext& context) {
	auto machine = std::make_unique<Machine>();
	machine->Load(MakeVGM({ 0x66 }, 1773447, true));
	AT_PORTABLE_TEST_ASSERT(context, machine->mPlayer->IsPAL());
	AT_PORTABLE_TEST_ASSERT(context, machine->mPlayer->IsStereo());

	auto ntsc = std::make_unique<Machine>();
	ntsc->Load(MakeVGM({ 0x66 }));
	AT_PORTABLE_TEST_ASSERT(context, !ntsc->mPlayer->IsPAL() && !ntsc->mPlayer->IsStereo());
	return true;
}

bool ATTestAltirraVGMRejectsInvalidHeader(ATPortableTestContext& context) {
	Bytes shortHeader(32, 0);
	AT_PORTABLE_TEST_ASSERT(context, ThrowsLoad(shortHeader));

	Bytes badSignature = MakeVGM({ 0x66 });
	badSignature[0] = 'X';
	AT_PORTABLE_TEST_ASSERT(context, ThrowsLoad(badSignature));
	AT_PORTABLE_TEST_ASSERT(context, ThrowsLoad(MakeVGM({ 0x66 }, 0)));
	AT_PORTABLE_TEST_ASSERT(context, ThrowsLoad(MakeVGM({ 0x66 }, 1000000)));
	return true;
}

bool ATTestAltirraVGMPlaybackTiming(ATPortableTestContext& context) {
	auto machine = std::make_unique<Machine>();
	machine->Load(MakeVGM({ 0xBB, 0x00, 0x35, 0x61, 0x01, 0x00, 0xBB, 0x01, 0xA6, 0x66 }));
	machine->Write(0xD240, 0xA2);
	AT_PORTABLE_TEST_ASSERT(context, (machine->Read(0xD240) & 0x80) != 0);
	machine->Tick(1);
	AT_PORTABLE_TEST_ASSERT(context, machine->mPokey.ReadBackWriteRegister(0) == 0x35);
	AT_PORTABLE_TEST_ASSERT(context, machine->mPokey.ReadBackWriteRegister(1) != 0xA6);
	machine->Tick(40);
	AT_PORTABLE_TEST_ASSERT(context, machine->mPokey.ReadBackWriteRegister(1) == 0xA6);
	machine->Tick(2);
	AT_PORTABLE_TEST_ASSERT(context, (machine->Read(0xD240) & 0x80) == 0);
	return true;
}

bool ATTestAltirraVGMStereoTiming(ATPortableTestContext& context) {
	auto machine = std::make_unique<Machine>();
	machine->Load(MakeVGM({ 0xBB, 0x80, 0x67, 0x66 }, 1789772, true));
	machine->Write(0xD240, 0xA2);
	machine->Tick(1);
	AT_PORTABLE_TEST_ASSERT(context, machine->mPokey.ReadBackWriteRegister(0) != 0x67);
	AT_PORTABLE_TEST_ASSERT(context, machine->mSlave.ReadBackWriteRegister(0) != 0x67);
	machine->Tick(20);
	AT_PORTABLE_TEST_ASSERT(context, machine->mSlave.ReadBackWriteRegister(0) == 0x67);
	return true;
}

bool ATTestAltirraVGMControlAndDuration(ATPortableTestContext& context) {
	auto machine = std::make_unique<Machine>();
	machine->Load(MakeVGM({ 0xBB, 0x00, 0x55, 0x61, 0x44, 0xAC, 0xBB, 0x01, 0x66, 0x66 }));
	machine->Write(0xD240, 0xA0);
	AT_PORTABLE_TEST_ASSERT(context, machine->Read(0xD240) == 0x7F);
	AT_PORTABLE_TEST_ASSERT(context, machine->Read(0xD241) == 'V');
	AT_PORTABLE_TEST_ASSERT(context, machine->Read(0xD241) == 'G');
	AT_PORTABLE_TEST_ASSERT(context, machine->Read(0xD241) == 'M');
	AT_PORTABLE_TEST_ASSERT(context, machine->Read(0xD241) == ' ');
	machine->Write(0xD240, 0xA4);
	AT_PORTABLE_TEST_ASSERT(context, machine->Read(0xD241) == 0);
	AT_PORTABLE_TEST_ASSERT(context, machine->Read(0xD241) == 0);
	AT_PORTABLE_TEST_ASSERT(context, machine->Read(0xD241) == 1);
	AT_PORTABLE_TEST_ASSERT(context, machine->Read(0xD241) == 0);
	machine->Write(0xD240, 0xA2);
	AT_PORTABLE_TEST_ASSERT(context, machine->Read(0xD240) & 0x80);
	machine->Write(0xD240, 0xA1);
	AT_PORTABLE_TEST_ASSERT(context, !(machine->Read(0xD240) & 0x80));
	return true;
}

bool ATTestAltirraVGMTruncatedCommand(ATPortableTestContext& context) {
	auto machine = std::make_unique<Machine>();
	const Bytes data = MakeVGM({ 0xBB, 0x00 });
	machine->Load(data);
	machine->Write(0xD240, 0xA2);
	machine->Tick(2);
	AT_PORTABLE_TEST_ASSERT(context, !(machine->Read(0xD240) & 0x80));
	AT_PORTABLE_TEST_ASSERT(context, machine->mPokey.ReadBackWriteRegister(0) == 0);
	return true;
}

bool ATTestAltirraVGMWaitCodesAndSkippedCommands(ATPortableTestContext& context) {
	auto machine = std::make_unique<Machine>();
	Bytes commands {
		0xBB, 0x00, 0x12,
		0x62, 0x63, 0x70, 0x7F,
		0x67, 0x66, 0x00, 0x03, 0x00, 0x00, 0x00, 0xA1, 0xB2, 0xC3,
		0x51, 0x00, 0x7E,
		0xBB, 0x01, 0x56,
		0x66
	};
	machine->Load(MakeVGM(commands));
	machine->Write(0xD240, 0xA2);
	machine->Tick(1);
	AT_PORTABLE_TEST_ASSERT(context, machine->mPokey.ReadBackWriteRegister(0) == 0x12);
	machine->Tick(66200);
	AT_PORTABLE_TEST_ASSERT(context, machine->mPokey.ReadBackWriteRegister(1) != 0x56);
	machine->Tick(200);
	AT_PORTABLE_TEST_ASSERT(context, machine->mPokey.ReadBackWriteRegister(1) == 0x56);
	return true;
}

bool ATTestAltirraVGMPCMRAMSkip(ATPortableTestContext& context) {
	auto machine = std::make_unique<Machine>();
	machine->Load(MakeVGM({
		0x68, 0x66, 0x01, 0, 0, 0, 0, 0, 0, 4, 0, 0,
		0xBB, 0, 0x5C, 0x66
	}));
	machine->Write(0xD240, 0xA2);
	machine->Tick(1);
	AT_PORTABLE_TEST_ASSERT(context, machine->mPokey.ReadBackWriteRegister(0) == 0x5C);
	return true;
}

bool ATTestAltirraVGMDACWait(ATPortableTestContext& context) {
	auto machine = std::make_unique<Machine>();
	machine->Load(MakeVGM({ 0xBB, 0, 0x11, 0x8F, 0xBB, 1, 0x55, 0x66 }));
	machine->Write(0xD240, 0xA2);
	machine->Tick(60);
	AT_PORTABLE_TEST_ASSERT(context, machine->mPokey.ReadBackWriteRegister(1) != 0x55);
	machine->Tick(600);
	AT_PORTABLE_TEST_ASSERT(context, machine->mPokey.ReadBackWriteRegister(1) == 0x55);
	return true;
}

bool ATTestAltirraVGMReservedCommands(ATPortableTestContext& context) {
	auto machine = std::make_unique<Machine>();
	machine->Load(MakeVGM({ 0xA1, 0xBB, 0x66, 0xAF, 0xBB, 0x66, 0xBB, 0, 0xAA, 0x66 }));
	machine->Write(0xD240, 0xA2);
	machine->Tick(4);
	AT_PORTABLE_TEST_ASSERT(context, machine->mPokey.ReadBackWriteRegister(0) == 0xAA);
	AT_PORTABLE_TEST_ASSERT(context, machine->mPokey.ReadBackWriteRegister(6) == 0);
	return true;
}

bool ATTestAltirraVGMReloadResetAndShutdown(ATPortableTestContext& context) {
	auto machine = std::make_unique<Machine>();
	machine->Load(MakeVGM({ 0xBB, 0x00, 0x11, 0x61, 0x0A, 0x00, 0xBB, 0x00, 0x22, 0x66 }));
	machine->Load(MakeVGM({ 0xBB, 0x00, 0x33, 0x66 }));
	machine->Write(0xD240, 0xA2);
	machine->Tick(1);
	AT_PORTABLE_TEST_ASSERT(context, machine->mPokey.ReadBackWriteRegister(0) == 0x33);
	machine->Tick(500);
	AT_PORTABLE_TEST_ASSERT(context, machine->mPokey.ReadBackWriteRegister(0) == 0x33);
	machine->mPlayer->WarmReset();
	AT_PORTABLE_TEST_ASSERT(context, !(machine->Read(0xD240) & 0x80));
	machine->Write(0xD240, 0xA2);
	machine->Tick(1);
	AT_PORTABLE_TEST_ASSERT(context, machine->mPokey.ReadBackWriteRegister(0) == 0x33);
	machine->mPlayer->Shutdown();
	AT_PORTABLE_TEST_ASSERT(context, machine->Read(0xD240) == 0xEA);
	return true;
}

bool ATTestAltirraVGMEqualTimeOrder(ATPortableTestContext& context) {
	auto machine = std::make_unique<Machine>();
	Bytes commands;
	for (uint8 i = 0; i < 64; ++i)
		commands.insert(commands.end(), { 0xBB, 0x00, i });
	commands.push_back(0x66);
	machine->Load(MakeVGM(commands));
	machine->Write(0xD240, 0xA2);
	for (int i = 0; i < 64; ++i) {
		machine->Tick(1);
		AT_PORTABLE_TEST_ASSERT(context, machine->mPokey.ReadBackWriteRegister(0) == i);
	}
	return true;
}

bool ATTestAltirraVGMDurationHours(ATPortableTestContext& context) {
	auto machine = std::make_unique<Machine>();
	Bytes commands;
	uint32 remaining = 366123u * 441u; // 01:01:01.23, in 44.1kHz samples.
	while (remaining) {
		const uint32 wait = std::min(remaining, 65535u);
		commands.insert(commands.end(), { 0x61, uint8(wait), uint8(wait >> 8) });
		remaining -= wait;
	}
	commands.insert(commands.end(), { 0xBB, 0x00, 0x25, 0x66 });
	machine->Load(MakeVGM(commands));
	machine->Write(0xD240, 0xA4);
	const uint8 expected[] = { 0x01, 0x01, 0x01, 0x23 };
	for (uint8 value : expected)
		AT_PORTABLE_TEST_ASSERT(context, machine->Read(0xD241) == value);
	return true;
}

bool ATTestAltirraVGMLongDuration(ATPortableTestContext& context) {
	auto machine = std::make_unique<Machine>();
	Bytes commands;
	uint64 remaining = UINT64_C(100000) * 44100; // More than 2^32 samples.
	while (remaining) {
		const uint32 wait = (uint32)std::min(remaining, UINT64_C(65535));
		commands.insert(commands.end(), { 0x61, uint8(wait), uint8(wait >> 8) });
		remaining -= wait;
	}
	commands.insert(commands.end(), { 0xBB, 0, 0x25, 0x66 });
	machine->Load(MakeVGM(commands));
	machine->Write(0xD240, 0xA4);
	const uint8 expected[] = { 0x27, 0x46, 0x40, 0 };
	for (uint8 value : expected)
		AT_PORTABLE_TEST_ASSERT(context, machine->Read(0xD241) == value);
	return true;
}

bool ATTestAltirraVGMTrailingWait(ATPortableTestContext& context) {
	auto machine = std::make_unique<Machine>();
	machine->Load(MakeVGM({ 0xBB, 0, 0x55, 0x61, 0x44, 0xAC, 0x66 }));
	machine->Write(0xD240, 0xA4);
	const uint8 expected[] = { 0, 0, 1, 0 };
	for (uint8 value : expected)
		AT_PORTABLE_TEST_ASSERT(context, machine->Read(0xD241) == value);
	machine->Write(0xD240, 0xA2);
	machine->Tick(100);
	AT_PORTABLE_TEST_ASSERT(context, machine->Read(0xD240) & 0x80);
	machine->Tick(1789772 - 100);
	AT_PORTABLE_TEST_ASSERT(context, !(machine->Read(0xD240) & 0x80));
	return true;
}

bool ATTestAltirraVGMReloadWhilePlaying(ATPortableTestContext& context) {
	auto machine = std::make_unique<Machine>();
	machine->Load(MakeVGM({ 0x61, 0x44, 0xAC, 0xBB, 0, 0x11, 0x66 }));
	machine->Write(0xD240, 0xA2);
	machine->Tick(10);
	machine->Load(MakeVGM({ 0xBB, 0, 0x33, 0x66 }));
	AT_PORTABLE_TEST_ASSERT(context, !(machine->Read(0xD240) & 0x80));
	machine->Write(0xD240, 0xA2);
	machine->Tick(1);
	AT_PORTABLE_TEST_ASSERT(context, machine->mPokey.ReadBackWriteRegister(0) == 0x33);
	return true;
}

bool ATTestAltirraVGMFailedLoad(ATPortableTestContext& context) {
	auto machine = std::make_unique<Machine>();
	machine->Load(MakeVGM({ 0xBB, 0, 0x35, 0x66 }));
	// This stream has a valid PAL/stereo header, but is physically truncated
	// after a valid event. A failed parse must leave the previous song intact.
	Bytes invalid = MakeVGM({ 0xBB, 0, 0x77, 0x61, 0xFF, 0xFF }, 1773447, true);
	VDWriteUnalignedLEU32(invalid.data() + 4, uint32(invalid.size() + 64));
	bool threw = false;
	try { machine->Load(invalid); } catch (...) { threw = true; }
	AT_PORTABLE_TEST_ASSERT(context, threw);
	AT_PORTABLE_TEST_ASSERT(context, !machine->mPlayer->IsPAL() && !machine->mPlayer->IsStereo());
	machine->Write(0xD240, 0xA2);
	machine->Tick(1);
	AT_PORTABLE_TEST_ASSERT(context, machine->mPokey.ReadBackWriteRegister(0) == 0x35);
	return true;
}

bool ATTestAltirraVGMDestruction(ATPortableTestContext& context) {
	auto machine = std::make_unique<Machine>();
	machine->Load(MakeVGM({ 0x61, 1, 0, 0xBB, 0, 0x77, 0x66 }));
	machine->Write(0xD240, 0xA2);
	machine->Tick(1);
	machine->mPlayer = nullptr;
	// Destroying a playing device must release both its bus and timer callbacks.
	AT_PORTABLE_TEST_ASSERT(context, machine->Read(0xD240) == 0xEA);
	machine->Tick(100);
	AT_PORTABLE_TEST_ASSERT(context, machine->mPokey.ReadBackWriteRegister(0) != 0x77);
	return true;
}

bool ATTestAltirraVGMUninitialized(ATPortableTestContext& context) {
	ATDeviceVGMPlayer player;
	player.ColdReset();
	player.WarmReset();
	player.Shutdown();
	player.Shutdown();
	AT_PORTABLE_TEST_ASSERT(context, !player.IsPAL() && !player.IsStereo());
	return true;
}

bool ATTestAltirraVGMControlCPU(ATPortableTestContext& context) {
	auto machine = std::make_unique<Machine>();
	machine->Load(MakeVGM({ 0x66 }));
	machine->mCore->Load(0x2000, {
		0xA9, 0xA0, 0x8D, 0x40, 0xD2, 0xA2, 0,
		0xAD, 0x41, 0xD2, 0x9D, 0, 0x30, 0xE8, 0xE0, 4, 0xD0, 0xF5,
		0x4C, 0x12, 0x20
	});
	machine->mCore->Prepare();
	AT_PORTABLE_TEST_ASSERT(context, machine->mCore->RunCycles(150));
	const uint8 expected[] = { 'V', 'G', 'M', ' ' };
	AT_PORTABLE_TEST_ASSERT(context, std::equal(expected, expected + 4, machine->mCore->mRAM.data() + 0x3000));
	AT_PORTABLE_TEST_ASSERT(context, machine->Read(0xD240) == 0x3F);
	return true;
}

bool ATTestAltirraVGMCompressedMedia(ATPortableTestContext& context) {
	auto machine = std::make_unique<Machine>();
	const Bytes song = MakeVGM({ 0xBB, 0, 0x71, 0x66 });
	VDMemoryBufferStream compressed;
	const uint8 header[] = { 0x1F, 0x8B, 8, 0, 0, 0, 0, 0, 0, 0xFF };
	compressed.Write(header, sizeof header);
	{
		auto encoder = std::make_unique<VDDeflateStream>(compressed);
		encoder->Write(song.data(), (sint32)song.size());
		encoder->Finalize();
		uint8 trailer[8];
		VDWriteUnalignedLEU32(trailer, encoder->GetCRC());
		VDWriteUnalignedLEU32(trailer + 4, (uint32)song.size());
		compressed.Write(trailer, sizeof trailer);
	}
	compressed.Seek(0);
	ATImageLoadContext loadContext;
	vdrefptr<IATImage> image;
	AT_PORTABLE_TEST_ASSERT(context, ATImageLoadAuto(L"memory.vgz", L"memory.vgz", compressed,
		&loadContext, nullptr, nullptr, ~image));
	AT_PORTABLE_TEST_ASSERT(context, image && image->GetImageType() == kATImageType_VGM);
	const auto *blob = vdpoly_cast<IATBlobImage *>(image);
	AT_PORTABLE_TEST_ASSERT(context, blob && blob->GetSize() == song.size());
	VDMemoryStream decoded(blob->GetBuffer(), blob->GetSize());
	machine->mPlayer->Load(machine->mPokey, 1789772.0, decoded);
	machine->Write(0xD240, 0xA2);
	machine->Tick(1);
	AT_PORTABLE_TEST_ASSERT(context, machine->mPokey.ReadBackWriteRegister(0) == 0x71);
	return true;
}
