#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <devices_macos.h>
#include <devicemanager.h>
#include <rverter.h>
#include <at/atcore/deviceparent.h>
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <vd2/system/Error.h>
#include <vd2/system/registrymemory.h>
#include <vd2/system/strutil.h>
#include <vd2/system/file.h>
#include <cstring>
#include <string>
#include <thread>
#include <unistd.h>

namespace {
struct Fixture {
	IVDRegistryProvider *previous=VDGetRegistryProvider();
	VDStringA previousKey { VDRegistryAppKey::getDefaultKey() };
	VDRegistryProviderMemory registry;
	vdrefptr<ATMacApplication> app=ATCreateMacApplication();
	Fixture() { VDSetRegistryProvider(&registry); VDRegistryAppKey::setDefaultKey("NativeDeviceTreeTests"); }
	~Fixture() { if(app) app->Destroy(); VDRegistryAppKey::setDefaultKey(previousKey.c_str()); VDSetRegistryProvider(previous); }
	void Create() { ATMacApplicationOptions options; options.observeApplicationActivity=false; options.visible=false; options.runTimer=false; options.persistPreferences=false; options.muted=true; options.allowFilePanels=false; app->Create(options); }
};
struct Files {
	NSString *directory=nil;
	NSString *valid=nil;
	NSString *invalid=nil;
	Files() {
		directory=[[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString] copy];
		[[NSFileManager defaultManager] createDirectoryAtPath:directory withIntermediateDirectories:YES attributes:nil error:nil];
		valid=[[directory stringByAppendingPathComponent:@"devices.json"] copy];
		invalid=[[directory stringByAppendingPathComponent:@"invalid.json"] copy];
	}
	~Files() { [[NSFileManager defaultManager] removeItemAtPath:directory error:nil]; [valid release]; [invalid release]; [directory release]; }
	VDStringW Wide(NSString *path) const { return VDTextU8ToW(path.fileSystemRepresentation,-1); }
	bool WriteInvalid() const { return [@"{ invalid device configuration" writeToFile:invalid atomically:YES encoding:NSUTF8StringEncoding error:nil]; }
};
ATMacDevicesHostServices Host(unsigned& changes) {
	ATMacDevicesHostServices host;
	host.mpRunMachineAction=[](const vdfunction<void()>& action) { action(); };
	host.mpConfigurationChanged=[&changes](bool) { ++changes; };
	host.mbAllowFilePanels=false;
	return host;
}
unsigned Count(ATDeviceManager& manager,const char *tag) {
	unsigned count=0; while(manager.GetDeviceByTag(tag,count)) ++count; return count;
}
VDStringW UniqueName(const char *prefix) {
	const auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();
	const std::string name=std::string(prefix)+"_"+std::to_string((unsigned long)getpid())+"_"+std::to_string((unsigned long long)stamp);
	return VDTextU8ToW(name.c_str(),-1);
}
}

bool ATTestAltirraDevicesMacWindowAndBusMutation(ATPortableTestContext& context) {
	@autoreleasepool {
	Fixture f; f.Create(); auto& manager=*f.app->GetSimulator().GetDeviceManager(); unsigned changes=0;
	auto devices=ATCreateMacDevicesUI(); devices->Attach(manager,Host(changes));
	devices->Show(); AT_PORTABLE_TEST_ASSERT(context,devices->IsVisible()); devices->Hide(); AT_PORTABLE_TEST_ASSERT(context,!devices->IsVisible());
	ATPropertySet adapterSettings;
	auto adapter=devices->AddDevice("rverter",adapterSettings);
	AT_PORTABLE_TEST_ASSERT(context,adapter && Count(manager,"rverter")==1 && changes==1);
	auto *parent=vdpoly_cast<IATDeviceParent *>(adapter.get()); auto *bus=parent ? parent->GetDeviceBus(0) : nullptr;
	AT_PORTABLE_TEST_ASSERT(context,bus && bus->GetBusTag() && !std::strcmp(bus->GetBusTag(),"serial"));
	const VDStringW pipeName=UniqueName("DeviceTreeTest");
	ATPropertySet serialSettings; serialSettings.SetString("pipe_name",pipeName.c_str()); serialSettings.SetUint32("baud_rate",9600);
	auto serial=devices->AddDevice("pipeserial",serialSettings,adapter.get(),0);
	AT_PORTABLE_TEST_ASSERT(context,serial && serial->GetParent()==parent && serial->GetParentBusIndex()==0 && Count(manager,"pipeserial")==1 && changes==2);
	devices->RemoveDevice(*adapter);
	AT_PORTABLE_TEST_ASSERT(context,Count(manager,"rverter")==0 && Count(manager,"pipeserial")==0 && changes==3);
	devices->Detach();
	return true;
	}
}

bool ATTestAltirraDevicesMacConfigurationFiles(ATPortableTestContext& context) {
	@autoreleasepool {
	Fixture f; f.Create(); auto& manager=*f.app->GetSimulator().GetDeviceManager(); unsigned changes=0;
	auto devices=ATCreateMacDevicesUI(); devices->Attach(manager,Host(changes)); Files files;
	ATPropertySet adapterSettings; auto adapter=devices->AddDevice("rverter",adapterSettings);
	const VDStringW pipeName=UniqueName("DeviceTreeFileTest");
	ATPropertySet serialSettings; serialSettings.SetString("pipe_name",pipeName.c_str()); serialSettings.SetUint32("baud_rate",19200);
	auto serial=devices->AddDevice("pipeserial",serialSettings,adapter.get(),0);
	AT_PORTABLE_TEST_ASSERT(context,serial && serial->GetParent()==vdpoly_cast<IATDeviceParent *>(adapter.get()) && serial->GetParentBusIndex()==0);
	devices->SaveConfiguration(files.Wide(files.valid).c_str());
	AT_PORTABLE_TEST_ASSERT(context,[[NSFileManager defaultManager] fileExistsAtPath:files.valid]);
	devices->RemoveDevice(*adapter);
	AT_PORTABLE_TEST_ASSERT(context,Count(manager,"rverter")==0 && Count(manager,"pipeserial")==0);
	ATPropertySet replacementSettings; auto replacement=devices->AddDevice("rverter",replacementSettings);
	AT_PORTABLE_TEST_ASSERT(context,replacement && Count(manager,"rverter")==1 && Count(manager,"pipeserial")==0);
	devices->SaveConfiguration(files.Wide(files.valid).c_str());
	devices->RemoveDevice(*replacement);
	AT_PORTABLE_TEST_ASSERT(context,Count(manager,"rverter")==0);
	devices->LoadConfiguration(files.Wide(files.valid).c_str());
	AT_PORTABLE_TEST_ASSERT(context,Count(manager,"rverter")==1 && Count(manager,"pipeserial")==0);
	auto *restoredAdapter=manager.GetDeviceByTag("rverter");
	AT_PORTABLE_TEST_ASSERT(context,restoredAdapter && vdpoly_cast<IATDeviceParent *>(restoredAdapter));
	AT_PORTABLE_TEST_ASSERT(context,files.WriteInvalid());
	bool rejected=false; try { devices->LoadConfiguration(files.Wide(files.invalid).c_str()); } catch(const MyError&) { rejected=true; }
	AT_PORTABLE_TEST_ASSERT(context,rejected && Count(manager,"rverter")==1 && Count(manager,"pipeserial")==0 && manager.GetDeviceByTag("rverter")==restoredAdapter);
	rejected=false; try { devices->SaveConfiguration(nullptr); } catch(const MyError&) { rejected=true; }
	AT_PORTABLE_TEST_ASSERT(context,rejected);
	devices->Detach();
	return true;
	}
}

bool ATTestAltirraDevicesMacDetachCancelsRefresh(ATPortableTestContext& context) {
	@autoreleasepool {
	Fixture f; f.Create(); auto& manager=*f.app->GetSimulator().GetDeviceManager(); unsigned changes=0;
	auto devices=ATCreateMacDevicesUI(); devices->Attach(manager,Host(changes));
	ATPropertySet settings; auto adapter=devices->AddDevice("rverter",settings);
	AT_PORTABLE_TEST_ASSERT(context,adapter && changes==1);
	devices->Detach(); devices=nullptr;
	for(unsigned i=0;i<4;++i) ATPortableTestPumpMessages();
	AT_PORTABLE_TEST_ASSERT(context,Count(manager,"rverter")==1);
	return true;
	}
}
