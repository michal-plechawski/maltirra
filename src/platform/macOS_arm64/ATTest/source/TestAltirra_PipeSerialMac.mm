#include <application_macos.h>
#include <devicemanager.h>
#include <rverter.h>
#include <at/atcore/deviceparent.h>
#include <pipeserial.h>
#include <at/atcore/propertyset.h>
#include <at/atcore/asyncdispatcherimpl.h>
#include <at/attest/portabletest.h>
#include <vd2/system/error.h>
#include <vd2/system/function.h>
#include <vd2/system/registrymemory.h>
#include <vd2/system/strutil.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>
#include <cerrno>
#include <chrono>
#include <cwchar>
#include <cstring>
#include <string>
#include <thread>

namespace {
struct Fixture {
	IVDRegistryProvider *previous = VDGetRegistryProvider();
	VDStringA previousKey { VDRegistryAppKey::getDefaultKey() };
	VDRegistryProviderMemory registry;
	vdrefptr<ATMacApplication> app = ATCreateMacApplication();
	Fixture() { VDSetRegistryProvider(&registry); VDRegistryAppKey::setDefaultKey("NativePipeSerialTests"); }
	~Fixture() { if (app) app->Destroy(); VDRegistryAppKey::setDefaultKey(previousKey.c_str()); VDSetRegistryProvider(previous); }
	void Create() {
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible = false; options.runTimer = false; options.persistPreferences = false;
		options.muted = true; options.allowFilePanels = false;
		app->Create(options);
	}
};

struct LocalClient {
	int fd = -1;
	~LocalClient() { if (fd >= 0) close(fd); }
	bool Connect(const std::string& path,const vdfunction<void()>& advance) {
		sockaddr_un address {};
		if (path.size() >= sizeof address.sun_path) return false;
		const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
		while (std::chrono::steady_clock::now() < deadline) {
			fd = socket(AF_UNIX, SOCK_STREAM, 0);
			if (fd < 0) return false;
			const int flags = fcntl(fd, F_GETFL, 0);
			if (flags < 0 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) { close(fd); fd = -1; return false; }
			address = {};
			address.sun_family = AF_UNIX;
			std::memcpy(address.sun_path, path.c_str(), path.size() + 1);
			if (connect(fd, reinterpret_cast<sockaddr *>(&address), sizeof address) == 0) return true;
			if (errno == EINPROGRESS || errno == EAGAIN || errno == EALREADY) {
				pollfd item { fd, POLLOUT, 0 };
				if (poll(&item, 1, 25) > 0) {
					int socketError = 0; socklen_t errorSize = sizeof socketError;
					if (!getsockopt(fd, SOL_SOCKET, SO_ERROR, &socketError, &errorSize) && !socketError) return true;
				}
			}
			close(fd); fd = -1;
			advance();
			ATPortableTestPumpMessages();
			std::this_thread::sleep_for(std::chrono::milliseconds(2));
		}
		return false;
	}
};
}

bool ATTestAltirraPipeSerialMacLifecycleAndSettings(ATPortableTestContext& context) {
	Fixture f; f.Create();
	auto& manager=*f.app->GetSimulator().GetDeviceManager();
	auto *unrelatedAdapter=manager.AddDevice(&g_ATDeviceDefRVerter,{});
	AT_PORTABLE_TEST_ASSERT(context, unrelatedAdapter != nullptr);
	AT_PORTABLE_TEST_ASSERT(context, f.app->GetPipeSerialDeviceCount() == 0);
	bool rejected = false;
	try { f.app->AddPipeSerialDevice(L"", 9600); }
	catch (const MyError&) { rejected = true; }
	AT_PORTABLE_TEST_ASSERT(context, rejected && f.app->GetPipeSerialDeviceCount() == 0);
	rejected = false;
	try { f.app->AddPipeSerialDevice(L"Bad/Name", 9600); }
	catch (const MyError&) { rejected = true; }
	AT_PORTABLE_TEST_ASSERT(context, rejected && f.app->GetPipeSerialDeviceCount() == 0);
	rejected = false;
	try { f.app->AddPipeSerialDevice(L"InvalidBaud", 0); }
	catch (const MyError&) { rejected = true; }
	AT_PORTABLE_TEST_ASSERT(context, rejected && f.app->GetPipeSerialDeviceCount() == 0);
	rejected = false;
	try { f.app->AddPipeSerialDevice(L"InvalidBaud", 1000001); }
	catch (const MyError&) { rejected = true; }
	AT_PORTABLE_TEST_ASSERT(context, rejected && f.app->GetPipeSerialDeviceCount() == 0);
	const auto uniqueStamp = std::chrono::steady_clock::now().time_since_epoch().count();
	const std::string uniqueName = "AltirraSerialTest_" + std::to_string((unsigned long)getpid()) + "_" + std::to_string((unsigned long long)uniqueStamp);
	const VDStringW logicalName = VDTextU8ToW(uniqueName.c_str(), -1);
	f.app->AddPipeSerialDevice(logicalName.c_str(), 9600);
	AT_PORTABLE_TEST_ASSERT(context, f.app->GetPipeSerialDeviceCount() == 1);
	AT_PORTABLE_TEST_ASSERT(context, manager.GetDeviceByTag("rverter",0) == unrelatedAdapter && manager.GetDeviceByTag("rverter",1) != nullptr && !manager.GetDeviceByTag("rverter",2));
	rejected = false;
	try { f.app->AddPipeSerialDevice(logicalName.c_str(), 19200); }
	catch (const MyError&) { rejected = true; }
	AT_PORTABLE_TEST_ASSERT(context, rejected && f.app->GetPipeSerialDeviceCount() == 1);
	auto *device = manager.GetDeviceByTag("pipeserial");
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	auto *adapter = manager.GetDeviceByTag("rverter",1);
	auto *parent = adapter ? vdpoly_cast<IATDeviceParent *>(adapter) : nullptr;
	auto *serialBus = parent ? parent->GetDeviceBus(0) : nullptr;
	const char *supportedType = serialBus ? serialBus->GetSupportedType(0) : nullptr;
	AT_PORTABLE_TEST_ASSERT(context, serialBus && serialBus->GetBusTag() && !std::strcmp(serialBus->GetBusTag(),"serial") && supportedType && !std::strcmp(supportedType,"serial"));
	AT_PORTABLE_TEST_ASSERT(context, device->GetParent() == parent && device->GetParentBusIndex() == 0);
	ATPropertySet settings; device->GetSettings(settings);
	const wchar_t *storedName = settings.GetString("pipe_name");
	AT_PORTABLE_TEST_ASSERT(context, settings.GetUint32("baud_rate") == 9600 && storedName && !std::wcscmp(storedName, logicalName.c_str()));
	const auto widePath = ATGetPipeSerialPath(logicalName.c_str());
	const std::string path = VDTextWToU8(widePath).c_str();
	AT_PORTABLE_TEST_ASSERT(context, !path.empty() && path.find(uniqueName) != std::string::npos);
	LocalClient client;
	AT_PORTABLE_TEST_ASSERT(context, client.Connect(path,[&] { f.app->Advance(1.0/60); }));
	VDStringW error;
	const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
	bool ready = false;
	while (std::chrono::steady_clock::now() < deadline) {
		f.app->Advance(1.0/60);
		ATPortableTestPumpMessages();
		if (!device->GetErrorStatus(0, error)) { ready = true; break; }
		std::this_thread::sleep_for(std::chrono::milliseconds(2));
	}
	AT_PORTABLE_TEST_ASSERT(context, ready);
	close(client.fd); client.fd = -1;

	f.app->RemovePipeSerialDevices();
	AT_PORTABLE_TEST_ASSERT(context, f.app->GetPipeSerialDeviceCount() == 0 && !manager.GetDeviceByTag("pipeserial"));
	AT_PORTABLE_TEST_ASSERT(context, manager.GetDeviceByTag("rverter",0) == unrelatedAdapter && !manager.GetDeviceByTag("rverter",1));
	return true;
}

bool ATTestAltirraPipeSerialMacOccupiedEndpointRollback(ATPortableTestContext& context) {
	Fixture f; f.Create();
	const auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();
	VDStringW name;
	name.sprintf(L"ATPipeOwner_%u_%llu",unsigned(getpid()),static_cast<unsigned long long>(stamp));
	const auto path=ATGetPipeSerialPath(name.c_str());
	ATAsyncDispatcher dispatcher;
	auto owner=ATCreatePipeSerialEngine();
	AT_PORTABLE_TEST_ASSERT(context, owner->Init(path.c_str(),dispatcher,[] {}));
	bool rejected=false;
	try { f.app->AddPipeSerialDevice(name.c_str(),9600); }
	catch(const MyError&) { rejected=true; }
	auto& manager=*f.app->GetSimulator().GetDeviceManager();
	AT_PORTABLE_TEST_ASSERT(context, rejected && f.app->GetPipeSerialDeviceCount()==0);
	AT_PORTABLE_TEST_ASSERT(context, !manager.GetDeviceByTag("pipeserial") && !manager.GetDeviceByTag("rverter"));
	// A failed attempt must leave the existing listener usable.
	LocalClient client;
	AT_PORTABLE_TEST_ASSERT(context, client.Connect(VDTextWToU8(path).c_str(),[&] { dispatcher.RunCallbacks(); }));
	owner->Shutdown();
	return true;
}
