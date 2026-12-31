// Exercise the production application controller and real NSTextInputClient.
#import <AppKit/AppKit.h>
#include <Carbon/Carbon.h>
#include <application_macos.h>
#include <devicemanager.h>
#include <at/atcore/deviceserial.h>
#include <at/atcore/propertyset.h>
#include <at/atnetworksockets/nativesockets.h>
#include <at/attest/portabletest.h>
#include <vd2/system/registrymemory.h>
#include <vd2/system/strutil.h>
#include <chrono>
#include <cstdio>

extern const ATDeviceDefinition g_ATDeviceDefNetSerial;

namespace {
struct Fixture {
	IVDRegistryProvider *previous=VDGetRegistryProvider();
	VDStringA previousKey {VDRegistryAppKey::getDefaultKey()};
	VDRegistryProviderMemory registry;
	vdrefptr<ATMacApplication> app=ATCreateMacApplication();
	Fixture() { VDSetRegistryProvider(&registry); VDRegistryAppKey::setDefaultKey("NativeApplicationTests"); }
	~Fixture() { app->Destroy(); VDRegistryAppKey::setDefaultKey(previousKey.c_str()); VDSetRegistryProvider(previous); }
	void Create(bool timer=false) { ATMacApplicationOptions o; o.observeApplicationActivity=false; o.visible=false; o.runTimer=timer; o.persistPreferences=false; o.muted=true; app->Create(o); }
	std::string Screen() {
		auto& sim=app->GetSimulator(); const uint16 base=sim.DebugReadWord(0x58); std::string text;
		for(unsigned i=0;i<960;++i) { const uint8 c=sim.DebugReadByte(uint16(base+i))&127; text.push_back(char(c<64 ? c+32 : c<96 ? c-64 : c)); } return text;
	}
	bool Until(const vdfunction<bool()>& ready) {
		for(unsigned i=0;i<900;++i) { if(ready()) return true; app->Advance(1.0/60); CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false); } return ready();
	}
	bool Boot() {
		Create(); const bool ready=Until([&] { const auto s=Screen(); return s.find("Altirra 8K BASIC")!=std::string::npos && s.find("Ready")!=std::string::npos; });
		if(!ready) std::fprintf(stderr,"Boot failed: PC=%04X tick=%llu running=%d powered=%d screen=%s\n",app->GetSimulator().GetCPU().GetPC(),(unsigned long long)app->GetSimulator().GetScheduler()->GetTick64(),app->GetSimulator().IsRunning(),app->GetSimulator().IsPowered(),Screen().c_str());
		return ready;
	}
};
struct TempFile {
	NSString *path;
	TempFile(NSString *suffix) { path=[[[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString] stringByAppendingPathExtension:suffix] copy]; }
	~TempFile() { [NSFileManager.defaultManager removeItemAtPath:path error:nil]; [path release]; }
	VDStringW Wide() const { return VDTextU8ToW(path.fileSystemRepresentation,-1); }
	bool Write(const uint8 *bytes,size_t n) { return [[NSData dataWithBytes:bytes length:n] writeToFile:path atomically:YES]; }
};
NSView *Find(NSView *view,NSString *identifier) {
	if([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(auto *found=Find(child,identifier)) return found;
	return nil;
}
}
@interface ATApplicationCloseObserver : NSObject { @public ATMacApplication *app; }
@end
@implementation ATApplicationCloseObserver
-(void)observeValueForKeyPath:(NSString *)path ofObject:(id)object change:(NSDictionary *)change context:(void *)context { if(app) app->Destroy(); }
@end

bool ATTestAltirraApplicationMacBootAndInput(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot());
		NSWindow *window=reinterpret_cast<NSWindow *>(f.app->GetWindow().GetWindowHandle());
		[window makeFirstResponder:reinterpret_cast<NSView *>(f.app->GetWindow().GetClientViewHandle())];
		AT_PORTABLE_TEST_ASSERT(context,[window.firstResponder respondsToSelector:@selector(insertText:replacementRange:)]);
		[(id<NSTextInputClient>)window.firstResponder insertText:@"PRINT 2+2\r\n" replacementRange:NSMakeRange(NSNotFound,0)];
		AT_PORTABLE_TEST_ASSERT(context,f.Until([&] { const auto s=f.Screen(); const auto cmd=s.find("PRINT 2+2"); if(cmd==std::string::npos) return false; const auto value=s.find('4',cmd+9); return value!=std::string::npos && s.find("Ready",value)!=std::string::npos; }));
		ATNativeInputEvent key; key.mType=ATNativeInputType::KeyDown; key.mNativeKeyCode=kVK_F2;
		AT_PORTABLE_TEST_ASSERT(context,f.app->HandleInput(key) && !(f.app->GetSimulator().GetGTIA().ReadConsoleSwitchInputs()&1));
		key.mType=ATNativeInputType::KeyUp; AT_PORTABLE_TEST_ASSERT(context,f.app->HandleInput(key) && (f.app->GetSimulator().GetGTIA().ReadConsoleSwitchInputs()&1));
		key.mType=ATNativeInputType::KeyDown; key.mModifiers=kATNativeInputCommand; key.mCodePoint='q';
		AT_PORTABLE_TEST_ASSERT(context,!f.app->HandleInput(key));
	}
	return true;
}
bool ATTestAltirraApplicationMacControls(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot()); auto& sim=f.app->GetSimulator();
		f.app->Pause(true); const auto tick=sim.GetScheduler()->GetTick64(); f.app->Advance(0.1);
		AT_PORTABLE_TEST_ASSERT(context,sim.IsPaused() && sim.GetScheduler()->GetTick64()==tick);
		f.app->Pause(false); f.app->Advance(0.02); AT_PORTABLE_TEST_ASSERT(context,sim.GetScheduler()->GetTick64()>tick);
		f.app->SetVideoStandard(kATVideoStandard_PAL); AT_PORTABLE_TEST_ASSERT(context,sim.IsVideo50Hz());
		f.app->SetVideoStandard(kATVideoStandard_NTSC); AT_PORTABLE_TEST_ASSERT(context,!sim.IsVideo50Hz());
		f.app->SetBASIC(false); AT_PORTABLE_TEST_ASSERT(context,!sim.IsBASICEnabled()); f.app->SetBASIC(true);
		AT_PORTABLE_TEST_ASSERT(context,f.Until([&] { return f.Screen().find("Ready")!=std::string::npos; }));
		f.app->ShowAudio(true); AT_PORTABLE_TEST_ASSERT(context,f.app->GetRenderer().GetAudioWindow().IsVisible());
		f.app->Advance(0.02); f.app->ShowAudio(false); AT_PORTABLE_TEST_ASSERT(context,!f.app->GetRenderer().GetAudioWindow().IsVisible());
		f.app->Reset(false); AT_PORTABLE_TEST_ASSERT(context,sim.IsRunning());
	}
	return true;
}
bool ATTestAltirraApplicationMacFiles(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot());
		const uint8 program[]={0xff,0xff,0x00,0x20,0x07,0x20,0xa9,0x5a,0x8d,0x00,0x70,0x4c,0x05,0x20,0xe0,0x02,0xe1,0x02,0x00,0x20};
		TempFile xex(@"xex"); AT_PORTABLE_TEST_ASSERT(context,xex.Write(program,sizeof program));
		AT_PORTABLE_TEST_ASSERT(context,f.app->OpenFile(xex.Wide().c_str())==ATMacMediaResult::Loaded);
		AT_PORTABLE_TEST_ASSERT(context,f.Until([&] { return f.app->GetSimulator().DebugReadByte(0x7000)==0x5a; }));
		f.app->Pause(true); TempFile snapshot(@"atstate"); f.app->SaveSnapshot(snapshot.Wide().c_str());
		const auto pc=f.app->GetSimulator().GetCPU().GetPC(); f.app->GetSimulator().DebugGlobalWriteByte(0x7000,0xa5);
		AT_PORTABLE_TEST_ASSERT(context,f.app->OpenFile(snapshot.Wide().c_str())==ATMacMediaResult::Loaded);
		AT_PORTABLE_TEST_ASSERT(context,f.app->GetSimulator().DebugReadByte(0x7000)==0x5a && f.app->GetSimulator().GetCPU().GetPC()==pc);
		const uint8 overlap[]={0xff,0xff,0,0xa0,0,0xa0,0x60}; TempFile conflicting(@"xex");
		AT_PORTABLE_TEST_ASSERT(context,conflicting.Write(overlap,sizeof overlap));
		AT_PORTABLE_TEST_ASSERT(context,f.app->OpenFile(conflicting.Wide().c_str())==ATMacMediaResult::NeedsBasicDisabled && f.app->GetSimulator().IsBASICEnabled());
		AT_PORTABLE_TEST_ASSERT(context,f.app->OpenFile(conflicting.Wide().c_str(),true)==ATMacMediaResult::Loaded && !f.app->GetSimulator().IsBASICEnabled());
	}
	return true;
}
bool ATTestAltirraApplicationMacCloseDuringAdvance(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.Boot());
		NSTextField *label=[(NSTextField *)Find(reinterpret_cast<NSView *>(f.app->GetRenderer().GetView()),@"altirra.watch.0") retain];
		ATApplicationCloseObserver *observer=[[ATApplicationCloseObserver alloc] init]; observer->app=f.app;
		[label addObserver:observer forKeyPath:@"stringValue" options:0 context:nullptr];
		f.app->GetRenderer().SetWatchedValue(0,42,IATUIRenderer::WatchFormat::Dec); f.app->Advance(0.02);
		[label removeObserver:observer forKeyPath:@"stringValue"]; [label release]; [observer release];
		AT_PORTABLE_TEST_ASSERT(context,!f.app->GetWindow().IsValid());
		f.app->Destroy(); f.Create(); AT_PORTABLE_TEST_ASSERT(context,f.app->GetWindow().IsValid());
	}
	return true;
}
bool ATTestAltirraApplicationMacTimer(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(true); const auto start=std::chrono::steady_clock::now();
		while(!f.app->GetSimulator().GetScheduler()->GetTick64() && std::chrono::steady_clock::now()-start<std::chrono::seconds(2)) CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.01,false);
		AT_PORTABLE_TEST_ASSERT(context,f.app->GetSimulator().GetScheduler()->GetTick64()>0);
		bool closed=false; f.app->SetOnClosed([&] { closed=true; }); f.app->GetWindow().Close();
		AT_PORTABLE_TEST_ASSERT(context,closed && !f.app->GetWindow().IsValid());
		CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.02,false);
	}
	return true;
}

bool ATTestAltirraApplicationMacSocketLifetime(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture first, second;
		struct Connections {
			vdrefptr<IATListenSocket> listener;
			vdrefptr<IATStreamSocket> server;
			void Close() {
				if (server) { server->CloseSocket(true); server = nullptr; }
				if (listener) { listener->CloseSocket(true); listener = nullptr; }
			}
			~Connections() { Close(); }
		} sockets;
		// The application owns the native workers; no test SocketInit scope.
		first.Create();
		sockets.listener = ATNetListen(ATSocketAddress::CreateLocalhostIPv4(0));
		AT_PORTABLE_TEST_ASSERT(context, sockets.listener);
		AT_PORTABLE_TEST_ASSERT(context, first.Until([&] { return sockets.listener->GetLocalAddress().mPort != 0; }));
		const uint16 port = sockets.listener->GetLocalAddress().mPort;
		second.Create();
		first.app->Destroy();
		// Closing one controller must leave the other machine's socket and
		// dispatcher services working, including a new outgoing connection.
		ATPropertySet settings;
		settings.SetString("connect_addr", L"127.0.0.1");
		settings.SetUint32("port", port);
		settings.SetUint32("baud_rate", 9600);
		auto *device = second.app->GetSimulator().GetDeviceManager()->AddDevice(&g_ATDeviceDefNetSerial, settings);
		auto *serial = static_cast<IATDeviceSerial *>(device->AsInterface(IATDeviceSerial::kTypeID));
		AT_PORTABLE_TEST_ASSERT(context, serial);
		AT_PORTABLE_TEST_ASSERT(context, second.Until([&] { sockets.server = sockets.listener->Accept(); return sockets.server != nullptr; }));
		VDStringW error;
		AT_PORTABLE_TEST_ASSERT(context, second.Until([&] { return !device->GetErrorStatus(0, error) && sockets.server->GetLocalAddress().mPort != 0; }));
		serial->Write(0, 0x5A);
		uint8 byte = 0;
		AT_PORTABLE_TEST_ASSERT(context, second.Until([&] { return sockets.server->Recv(&byte, 1) == 1; }) && byte == 0x5A);
		byte = 0xA6;
		AT_PORTABLE_TEST_ASSERT(context, sockets.server->Send(&byte, 1) == 1);
		uint32 baud = 0;
		AT_PORTABLE_TEST_ASSERT(context, second.Until([&] { return serial->Read(baud, byte); }) && byte == 0xA6 && baud == 9600);
		sockets.Close();
		second.app->Destroy();
		sockets.listener = ATNetListen(ATSocketAddress::CreateLocalhostIPv4(0));
		AT_PORTABLE_TEST_ASSERT(context, !sockets.listener);
		// Workers can also be started again after the last controller closes.
		first.Create();
		sockets.listener = ATNetListen(ATSocketAddress::CreateLocalhostIPv4(0));
		AT_PORTABLE_TEST_ASSERT(context, sockets.listener && first.Until([&] { return sockets.listener->GetLocalAddress().mPort != 0; }));
		sockets.Close();
		first.app->Destroy();
	}
	return true;
}
