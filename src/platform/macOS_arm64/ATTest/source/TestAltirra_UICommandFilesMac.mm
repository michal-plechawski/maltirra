#import <Foundation/Foundation.h>
#include <application_macos.h>
#include <commands_macos.h>
#include <at/atio/diskimage.h>
#include <at/attest/portabletest.h>
#include <vd2/system/error.h>
#include <vd2/system/registrymemory.h>
#include <vd2/system/strutil.h>
#include <string>

namespace {
struct Fixture {
	IVDRegistryProvider *previous = VDGetRegistryProvider();
	VDStringA previousKey { VDRegistryAppKey::getDefaultKey() };
	VDRegistryProviderMemory registry;
	vdrefptr<ATMacApplication> app = ATCreateMacApplication();
	Fixture() { VDSetRegistryProvider(&registry); VDRegistryAppKey::setDefaultKey("NativeUICommandFileTests"); }
	~Fixture() { if (app) app->Destroy(); VDRegistryAppKey::setDefaultKey(previousKey.c_str()); VDSetRegistryProvider(previous); }
	void Create() {
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible = false; options.runTimer = false; options.persistPreferences = false;
		options.muted = true; options.allowFilePanels = false;
		app->Create(options);
	}
};

struct TempFile {
	NSString *path = nil;
	explicit TempFile(NSString *name) {
		NSString *base = [NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString];
		[[NSFileManager defaultManager] createDirectoryAtPath:base withIntermediateDirectories:YES attributes:nil error:nil];
		path = [[base stringByAppendingPathComponent:name] copy];
	}
	~TempFile() {
		if (path) {
			[[NSFileManager defaultManager] removeItemAtPath:path.stringByDeletingLastPathComponent error:nil];
			[path release];
		}
	}
	VDStringW WidePath() const { return VDTextU8ToW(path.fileSystemRepresentation, -1); }
	std::string Command(const char *name) const { return std::string(name) + " \"" + path.fileSystemRepresentation + "\""; }
};

bool CreateATR(const TempFile& file) {
	ATDiskGeometryInfo geometry {};
	geometry.mSectorSize = 128;
	geometry.mBootSectorCount = 3;
	geometry.mTrackCount = 40;
	geometry.mSectorsPerTrack = 18;
	geometry.mSideCount = 1;
	geometry.mTotalSectorCount = geometry.mTrackCount * geometry.mSectorsPerTrack;
	vdrefptr<IATDiskImage> image;
	ATCreateDiskImage(geometry, ~image);
	if (!image) return false;
	image->Save(file.WidePath().c_str(), kATDiskImageFormat_ATR);
	return [[NSFileManager defaultManager] fileExistsAtPath:file.path];
}

void Run(ATMacApplication& app, const std::string& command) {
	ATExecuteMacUICommand(app, command.c_str(), true);
}
}

bool ATTestAltirraUICommandFilesMacOpenAndBoot(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(); TempFile disk(@"disk image.atr");
		AT_PORTABLE_TEST_ASSERT(context, CreateATR(disk));
		auto& sim = f.app->GetSimulator();
		sim.DebugGlobalWriteByte(0x7000, 0xA6);
		f.app->Pause(true);
		Run(*f.app, disk.Command("File.OpenImage"));
		AT_PORTABLE_TEST_ASSERT(context, !sim.IsRunning() && sim.DebugReadByte(0x7000) == 0xA6);
		sim.DebugGlobalWriteByte(0x7000, 0x5B);
		Run(*f.app, disk.Command("File.BootImage"));
		AT_PORTABLE_TEST_ASSERT(context, sim.IsRunning() && sim.DebugReadByte(0x7000) == 0);
	}
	return true;
}

bool ATTestAltirraUICommandFilesMacStateRoundTrip(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(); TempFile state(@"saved state.atstate2");
		auto& sim = f.app->GetSimulator();
		sim.DebugGlobalWriteByte(0x7123, 0xD4);
		Run(*f.app, state.Command("File.SaveState"));
		AT_PORTABLE_TEST_ASSERT(context, [[NSFileManager defaultManager] fileExistsAtPath:state.path]);
		sim.DebugGlobalWriteByte(0x7123, 0x29);
		Run(*f.app, state.Command("File.LoadState"));
		AT_PORTABLE_TEST_ASSERT(context, sim.DebugReadByte(0x7123) == 0xD4);
	}
	return true;
}

bool ATTestAltirraUICommandFilesMacRejectNonState(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(); TempFile disk(@"not a state.atr");
		AT_PORTABLE_TEST_ASSERT(context, CreateATR(disk));
		auto& sim = f.app->GetSimulator();
		sim.DebugGlobalWriteByte(0x7234, 0xA9);
		const uint16 pc = sim.GetCPU().GetPC();
		const bool running = sim.IsRunning();
		bool rejected = false;
		try { Run(*f.app, disk.Command("File.LoadState")); }
		catch (const MyError&) { rejected = true; }
		AT_PORTABLE_TEST_ASSERT(context, rejected && sim.DebugReadByte(0x7234) == 0xA9 && sim.GetCPU().GetPC() == pc && sim.IsRunning() == running);
	}
	return true;
}
