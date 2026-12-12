#include <at/attest/portabletest.h>
#include "u1mbportablefixture.h"

using namespace U1MBPortable;

bool ATTestAltirraU1MBRTCSerialPolarities(ATPortableTestContext& context) {
	Machine f;
	const Bytes normal { 0xA6, 0x59, 0x37, 0xE2 };
	const Bytes inverted { 0x75, 0xC3, 0x18, 0x90 };
	f.RTCWrite(0x20, normal, false);
	f.RTCWrite(0x24, inverted, true);
	AT_PORTABLE_TEST_ASSERT(context, f.RTCRead(0x20, normal.size(), false) == normal);
	AT_PORTABLE_TEST_ASSERT(context, f.RTCRead(0x24, inverted.size(), true) == inverted);
	return true;
}

bool ATTestAltirraU1MBRTCNVRAMRangeAndWrap(ATPortableTestContext& context) {
	Machine f;
	Bytes data(0x60);
	for(unsigned i = 0; i < data.size(); ++i)
		data[i] = uint8(0x31 + i * 7);

	f.RTCWrite(0x20, data);
	AT_PORTABLE_TEST_ASSERT(context, f.RTCRead(0x20, 0x60) == data);

	const Bytes edge { 0xA6, 0x59, 0x37 };
	f.RTCWrite(0x7F, edge);
	AT_PORTABLE_TEST_ASSERT(context, f.RTCRead(0x7F, 1) == Bytes{ 0xA6 });
	AT_PORTABLE_TEST_ASSERT(context, f.RTCRead(0x20, 2) == Bytes({ 0x59, 0x37 }));
	return true;
}

bool ATTestAltirraU1MBRTCAbortedTransfers(ATPortableTestContext& context) {
	Machine f;
	f.RTCWrite(0x20, Bytes{ 0xA6 });

	// Drop CE partway through the command address.
	f.RTCLine(false, false, false);
	f.RTCLine(true, false, false);
	for(unsigned i = 0; i < 4; ++i) {
		const bool bit = (0xA0 & (0x80 >> i)) != 0;
		f.RTCLine(true, true, bit);
		f.RTCLine(true, false, bit);
	}
	f.RTCLine(false, false, false);
	AT_PORTABLE_TEST_ASSERT(context, f.RTCRead(0x20, 1) == Bytes{ 0xA6 });

	// A partial data byte is discarded when CE falls.
	f.RTCBegin(0xA0);
	for(unsigned i = 0; i < 5; ++i) {
		const bool bit = (0x59 & (0x80 >> i)) != 0;
		f.RTCLine(true, true, bit);
		f.RTCLine(true, false, bit);
	}
	f.RTCLine(false, false, false);
	AT_PORTABLE_TEST_ASSERT(context, f.RTCRead(0x20, 1) == Bytes{ 0xA6 });
	return true;
}

bool ATTestAltirraU1MBRTCAccessAfterConfigLock(ATPortableTestContext& context) {
	Machine f;
	f.UCTL(0x80);
	f.RTCWrite(0x20, Bytes{ 0xC7, 0x5A });
	AT_PORTABLE_TEST_ASSERT(context, f.RTCRead(0x20, 2) == Bytes({ 0xC7, 0x5A }));
	return true;
}

bool ATTestAltirraU1MBRTCProfilePersistence(ATPortableTestContext& context) {
	Machine f;
	const Bytes stored { 0xA6, 0x59, 0x37, 0xE2, 0x75 };
	f.RTCWrite(0x20, stored);
	VDRegistryAppKey profile("U1MBPortableRTC");
	f.manager.SaveSettings(profile);

	Bytes saved(0x72);
	AT_PORTABLE_TEST_ASSERT(context, profile.getBinaryLength("Ultimate1MB clock") == 0x72);
	AT_PORTABLE_TEST_ASSERT(context, profile.getBinary("Ultimate1MB clock", reinterpret_cast<char *>(saved.data()), saved.size()));
	AT_PORTABLE_TEST_ASSERT(context, std::equal(stored.begin(), stored.end(), saved.begin() + 0x12));

	f.RTCWrite(0x20, Bytes{ 0x00, 0x00, 0x00, 0x00, 0x00 });
	f.manager.LoadSettings(profile);
	AT_PORTABLE_TEST_ASSERT(context, f.RTCRead(0x20, stored.size()) == stored);
	return true;
}

bool ATTestAltirraU1MBRTCResetPreservesUserRAM(ATPortableTestContext& context) {
	Machine f;
	const Bytes data { 0xA6, 0x59, 0x37, 0xE2 };
	f.RTCWrite(0x20, data);
	f.device->WarmReset();
	AT_PORTABLE_TEST_ASSERT(context, f.RTCRead(0x20, data.size()) == data);
	f.device->ColdReset();
	AT_PORTABLE_TEST_ASSERT(context, f.RTCRead(0x20, data.size()) == data);
	return true;
}

bool ATTestAltirraU1MBRTCDiagnostics(ATPortableTestContext& context) {
	Machine f;
	f.RTCWrite(0x20, Bytes{ 0xA6, 0x59 });
	Text output;
	f.device->DumpRTCStatus(output);
	AT_PORTABLE_TEST_ASSERT(context, output.value.find("DS1305 status:") != std::string::npos);
	AT_PORTABLE_TEST_ASSERT(context, output.value.find("Clock RAM:") != std::string::npos);
	AT_PORTABLE_TEST_ASSERT(context, output.value.find("User NVRAM:") != std::string::npos);
	AT_PORTABLE_TEST_ASSERT(context, output.value.find("20: A6 59") != std::string::npos);
	return true;
}
