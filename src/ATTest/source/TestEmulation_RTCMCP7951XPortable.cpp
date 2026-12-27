// SPI memory contracts from Microchip DS20002300, sections 5.2 and 6.
// https://ww1.microchip.com/downloads/aemDocuments/documents/MPD/ProductDocuments/DataSheets/MCP7951X-MCP7952X-Battery-Backed-SPI-RTCC-DS20002300.pdf
#include <algorithm>
#include <array>
#include <cstring>
#include <initializer_list>
#include <at/attest/portabletest.h>
#include <at/atemulation/rtcmcp7951x.h>

namespace {
void Command(ATRTCMCP7951XEmulator& rtc, std::initializer_list<uint8> bytes) {
	rtc.Reselect();
	for (uint8 byte : bytes)
		rtc.Transfer(byte);
}
uint8 Status(ATRTCMCP7951XEmulator& rtc) {
	Command(rtc, {0x05});
	return rtc.Transfer(0);
}
}

bool ATTestEmulationRTCMCP7951XSRAM(ATPortableTestContext& context) {
	ATRTCMCP7951XEmulator rtc;
	rtc.Init();
	Command(rtc, {0x12, 0x5E, 0x11, 0x22, 0x33});
	Command(rtc, {0x13, 0x5E});
	AT_PORTABLE_TEST_ASSERT(context, rtc.Transfer(0) == 0x11);
	AT_PORTABLE_TEST_ASSERT(context, rtc.Transfer(0) == 0x22);
	AT_PORTABLE_TEST_ASSERT(context, rtc.Transfer(0) == 0x33);
	Command(rtc, {0x54, 0});
	Command(rtc, {0x13, 0x20});
	for (unsigned i = 0; i < 64; ++i)
		AT_PORTABLE_TEST_ASSERT(context, rtc.Transfer(0) == 0);
	return true;
}

bool ATTestEmulationRTCMCP7951XPersistence(ATPortableTestContext& context) {
	ATRTCMCP7951XEmulator original;
	original.Init();
	ATRTCMCP7951XEmulator::NVState stored {};
	for (size_t i = 0; i < sizeof stored.mRAM; ++i) stored.mRAM[i] = uint8(i * 3);
	for (size_t i = 0; i < sizeof stored.mEEPROM; ++i) stored.mEEPROM[i] = uint8(i ^ 0xA7);
	for (size_t i = 0; i < sizeof stored.mIDEEPROM; ++i) stored.mIDEEPROM[i] = uint8(i + 0x30);
	original.Load(stored);
	original.ColdReset();
	ATRTCMCP7951XEmulator::NVState saved {};
	original.Save(saved);
	AT_PORTABLE_TEST_ASSERT(context, !std::memcmp(&saved, &stored, sizeof saved));
	Command(original, {0x03, 0xFF});
	AT_PORTABLE_TEST_ASSERT(context, original.Transfer(0) == stored.mEEPROM[0xFF]);
	AT_PORTABLE_TEST_ASSERT(context, original.Transfer(0) == stored.mEEPROM[0]);
	Command(original, {0x33, 0x0F});
	AT_PORTABLE_TEST_ASSERT(context, original.Transfer(0) == stored.mIDEEPROM[0x0F]);
	AT_PORTABLE_TEST_ASSERT(context, original.Transfer(0) == stored.mIDEEPROM[0]);
	return true;
}

bool ATTestEmulationRTCMCP7951XEEPROM(ATPortableTestContext& context) {
	ATRTCMCP7951XEmulator rtc;
	rtc.Init();
	Command(rtc, {0x06});
	Command(rtc, {0x02, 0x0F, 0x19, 0x28});
	Command(rtc, {0x03, 0x0F});
	AT_PORTABLE_TEST_ASSERT(context, rtc.Transfer(0) == 0x19);
	Command(rtc, {0x03, 0x08});
	AT_PORTABLE_TEST_ASSERT(context, rtc.Transfer(0) == 0x28);
	Command(rtc, {0x02, 0x0F, 0x77});
	Command(rtc, {0x03, 0x0F});
	AT_PORTABLE_TEST_ASSERT(context, rtc.Transfer(0) == 0x19);
	return true;
}

bool ATTestEmulationRTCMCP7951XStatus(ATPortableTestContext& context) {
	ATRTCMCP7951XEmulator rtc;
	rtc.Init();
	AT_PORTABLE_TEST_ASSERT(context, Status(rtc) == 0);
	Command(rtc, {0x06});
	AT_PORTABLE_TEST_ASSERT(context, Status(rtc) == 2);
	Command(rtc, {0x04});
	AT_PORTABLE_TEST_ASSERT(context, Status(rtc) == 0);
	Command(rtc, {0x01, 0xFF});
	AT_PORTABLE_TEST_ASSERT(context, Status(rtc) == 0);
	Command(rtc, {0x06});
	Command(rtc, {0x01, 0x04});
	AT_PORTABLE_TEST_ASSERT(context, Status(rtc) == 0x04);
	return true;
}

bool ATTestEmulationRTCMCP7951XIDMemory(ATPortableTestContext& context) {
	ATRTCMCP7951XEmulator rtc;
	rtc.Init();
	Command(rtc, {0x06});
	Command(rtc, {0x14, 0x55});
	Command(rtc, {0x14, 0xAA});
	Command(rtc, {0x32, 0x0F, 0x71, 0x82});
	Command(rtc, {0x33, 0x0F});
	AT_PORTABLE_TEST_ASSERT(context, rtc.Transfer(0) == 0x71);
	Command(rtc, {0x33, 0x08});
	AT_PORTABLE_TEST_ASSERT(context, rtc.Transfer(0) == 0x82);
	Command(rtc, {0x03, 0x0F});
	AT_PORTABLE_TEST_ASSERT(context, rtc.Transfer(0) == 0);
	Command(rtc, {0x32, 0x0F, 0x44});
	Command(rtc, {0x33, 0x0F});
	AT_PORTABLE_TEST_ASSERT(context, rtc.Transfer(0) == 0x71);
	return true;
}

bool ATTestEmulationRTCMCP7951XClock(ATPortableTestContext& context) {
	ATRTCMCP7951XEmulator rtc;
	rtc.Init();
	Command(rtc, {0x13, 0});
	std::array<uint8, 8> registers {};
	for (auto& byte : registers) byte = rtc.Transfer(0);
	const auto bcd = [](uint8 byte) { return (byte >> 4) * 10 + (byte & 15); };
	AT_PORTABLE_TEST_ASSERT(context, bcd(registers[0]) < 100 && (registers[1] & 0x80));
	AT_PORTABLE_TEST_ASSERT(context, bcd(registers[1] & 0x7F) < 60 && bcd(registers[2]) < 60);
	AT_PORTABLE_TEST_ASSERT(context, bcd(registers[3]) < 24 && bcd(registers[5]) >= 1 && bcd(registers[5]) <= 31);
	AT_PORTABLE_TEST_ASSERT(context, bcd(registers[6] & 0x1F) >= 1 && bcd(registers[6] & 0x1F) <= 12);
	return true;
}
