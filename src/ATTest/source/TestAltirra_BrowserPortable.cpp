// CIO B: parser and request pacing, with a deterministic host and clock.
#include <array>
#include <cstring>
#include <string>
#include <vector>
#include <at/atcore/cio.h>
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <browser.h>
#include <devicemanager.h>
#include "simulatorportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefBrowser;

namespace {
struct Request { std::string url, authority; };
struct Fixture {
	uint32 now = 1000;
	bool allow = true;
	std::vector<Request> requests;
	ATDeviceBrowser browser {
		[this](const char *url, const char *authority) {
			requests.push_back({url, authority}); return allow;
		}, [this] { return now; }
	};
	Fixture() { browser.OnCIOOpen(0, 1, 8, 0, (const uint8 *)"B:"); }
	sint32 Put(const std::string& data, uint32& actual) { return browser.OnCIOPutBytes(0, 1, data.data(), (uint32)data.size(), actual); }
	bool Send(const std::string& data) { uint32 actual = 0; return Put(data, actual) == kATCIOStat_Success && actual == data.size(); }
};
const std::string valid = "https://example.test/atari\x9B";
}

bool ATTestAltirraBrowserCIOContract(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	auto& manager = *machine.sim->GetDeviceManager();
	auto *device = manager.AddDevice(&g_ATDeviceDefBrowser, {});
	AT_PORTABLE_TEST_ASSERT(context, device && device->AsInterface(IATDeviceCIO::kTypeID));
	ATDeviceInfo info {}; device->GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef == &g_ATDeviceDefBrowser);
	auto *cio = vdpoly_cast<IATDeviceCIO *>(device);
	uint8 status[4] {0xFF,0xFF,0xFF,0xFF};
	AT_PORTABLE_TEST_ASSERT(context, cio->OnCIOGetStatus(0, 1, status) == kATCIOStat_Success);
	AT_PORTABLE_TEST_ASSERT(context, status[0] == 0 && status[1] == 0 && status[2] == 15 && status[3] == 0);
	uint32 actual = 99; uint8 byte = 0;
	AT_PORTABLE_TEST_ASSERT(context, cio->OnCIOGetBytes(0, 1, &byte, 1, actual) == kATCIOStat_NotSupported && actual == 0);
	uint8 aux[6] {};
	AT_PORTABLE_TEST_ASSERT(context, cio->OnCIOSpecial(0, 1, 0, 0, 0, aux) == kATCIOStat_NotSupported);
	manager.RemoveDevice(device);
	return true;
}

bool ATTestAltirraBrowserFragmentedURL(ATPortableTestContext& context) {
	Fixture f;
	AT_PORTABLE_TEST_ASSERT(context, f.Send("http://exam") && f.requests.empty());
	AT_PORTABLE_TEST_ASSERT(context, f.Send("ple.test:8000/path?q=1") && f.requests.empty());
	AT_PORTABLE_TEST_ASSERT(context, f.Send("\x9B"));
	AT_PORTABLE_TEST_ASSERT(context, f.requests.size() == 1);
	AT_PORTABLE_TEST_ASSERT(context, f.requests[0].url == "http://example.test:8000/path?q=1");
	AT_PORTABLE_TEST_ASSERT(context, f.requests[0].authority == "example.test:8000");
	AT_PORTABLE_TEST_ASSERT(context, f.Send(valid) && f.requests.size() == 2 && f.requests[1].authority == "example.test");
	return true;
}

bool ATTestAltirraBrowserSchemesAndCharacters(ATPortableTestContext& context) {
	Fixture f;
	for (const std::string& input : {std::string("file:///tmp/test\x9B"), std::string("ftp://example.test/\x9B"),
		std::string("https://\x9B"), std::string("http:///path\x9B"), std::string("https://example.test/has space\x9B"),
		std::string("https://example.test/\x80\x9B"), std::string("https://example.test/\n\x9B")}) {
		AT_PORTABLE_TEST_ASSERT(context, f.Send(input) && f.requests.empty());
	}
	AT_PORTABLE_TEST_ASSERT(context, f.Send(valid) && f.requests.size() == 1);
	return true;
}

bool ATTestAltirraBrowserLongURLRecovery(ATPortableTestContext& context) {
	Fixture f;
	const std::string prefix = "https://example.test/";
	const std::string maxURL = prefix + std::string(1023 - prefix.size(), 'a');
	AT_PORTABLE_TEST_ASSERT(context, f.Send(maxURL + '\x9B') && f.requests.size() == 1 && f.requests[0].url == maxURL);
	AT_PORTABLE_TEST_ASSERT(context, f.Send(prefix + std::string(2000, 'b') + '\x9B') && f.requests.size() == 1);
	AT_PORTABLE_TEST_ASSERT(context, f.Send(valid) && f.requests.size() == 2);
	return true;
}

bool ATTestAltirraBrowserOpenCloseDiscard(ATPortableTestContext& context) {
	Fixture f;
	AT_PORTABLE_TEST_ASSERT(context, f.Send("https://discard.test/"));
	AT_PORTABLE_TEST_ASSERT(context, f.browser.OnCIOClose(0, 1) == kATCIOStat_Success && f.requests.empty());
	AT_PORTABLE_TEST_ASSERT(context, f.browser.OnCIOOpen(0, 1, 8, 0, (const uint8 *)"B:") == kATCIOStat_Success);
	AT_PORTABLE_TEST_ASSERT(context, f.Send("\x9B") && f.requests.empty());
	AT_PORTABLE_TEST_ASSERT(context, f.Send(valid) && f.requests.size() == 1);
	AT_PORTABLE_TEST_ASSERT(context, f.Send("https://another.test/"));
	f.browser.OnCIOOpen(0, 1, 8, 0, (const uint8 *)"B:");
	AT_PORTABLE_TEST_ASSERT(context, f.Send("\x9B") && f.requests.size() == 1);
	return true;
}

bool ATTestAltirraBrowserDenyCooldown(ATPortableTestContext& context) {
	Fixture f; f.allow = false;
	AT_PORTABLE_TEST_ASSERT(context, f.Send(valid) && f.requests.size() == 1);
	f.now = 2999;
	uint32 actual = 99;
	AT_PORTABLE_TEST_ASSERT(context, f.Put(valid, actual) == -1 && actual == 0 && f.requests.size() == 1);
	f.now = 3000;
	AT_PORTABLE_TEST_ASSERT(context, f.Send(valid) && f.requests.size() == 2);
	f.now = 6999;
	AT_PORTABLE_TEST_ASSERT(context, f.Put(valid, actual) == -1 && actual == 0);
	f.now = 7000; f.allow = true;
	AT_PORTABLE_TEST_ASSERT(context, f.Send(valid) && f.requests.size() == 3);
	AT_PORTABLE_TEST_ASSERT(context, f.Send(valid) && f.requests.size() == 4);
	return true;
}

bool ATTestAltirraBrowserCooldownClockWrap(ATPortableTestContext& context) {
	Fixture f; f.allow = false; f.now = 0xFFFFFFF0;
	AT_PORTABLE_TEST_ASSERT(context, f.Send(valid));
	f.now = 1983;
	uint32 actual = 99;
	AT_PORTABLE_TEST_ASSERT(context, f.Put(valid, actual) == -1 && actual == 0 && f.requests.size() == 1);
	f.now = 1984;
	AT_PORTABLE_TEST_ASSERT(context, f.Send(valid) && f.requests.size() == 2);
	Fixture zero; zero.allow = false; zero.now = 0;
	AT_PORTABLE_TEST_ASSERT(context, zero.Send(valid));
	zero.now = 1999;
	AT_PORTABLE_TEST_ASSERT(context, zero.Put(valid, actual) == -1 && actual == 0);
	zero.now = 2000;
	AT_PORTABLE_TEST_ASSERT(context, zero.Send(valid) && zero.requests.size() == 2);
	return true;
}

bool ATTestAltirraBrowserMultipleLines(ATPortableTestContext& context) {
	Fixture f;
	AT_PORTABLE_TEST_ASSERT(context, f.Send(valid + "\x9B" + valid) && f.requests.size() == 2);
	AT_PORTABLE_TEST_ASSERT(context, f.requests[0].url == f.requests[1].url);
	f.browser.OnCIOAbortAsync();
	AT_PORTABLE_TEST_ASSERT(context, f.Send(valid) && f.requests.size() == 3);
	return true;
}
