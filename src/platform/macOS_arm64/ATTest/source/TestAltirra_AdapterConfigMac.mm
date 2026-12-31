#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <devicemanager.h>
#include <at/atcore/devicesio.h>
#include <at/atcore/deviceparent.h>
#include <at/atcore/propertyset.h>
#include <at/atnetworksockets/nativesockets.h>
#include <at/attest/portabletest.h>
#include <vd2/system/Error.h>
#include "modemtcptestpeer.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <thread>

namespace {
struct Fixture {
	vdrefptr<ATMacApplication> app=ATCreateMacApplication();
	ModemTCPPortable::SocketSystemScope sockets;
	Fixture() {
		[NSApplication sharedApplication];
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible=false;
		options.runTimer=false;
		options.persistPreferences=false;
		options.muted=true;
		options.allowFilePanels=false;
		app->Create(options);
	}
	~Fixture() { if(app) app->Destroy(); }
	ATDeviceManager& Manager() { return *app->GetSimulator().GetDeviceManager(); }
};

NSView *FindView(NSView *view, NSString *identifier) {
	if([view.identifier isEqualToString:identifier]) return view;
	for(NSView *child in view.subviews) if(NSView *found=FindView(child,identifier)) return found;
	return nil;
}
NSButton *FindButton(NSView *view, NSString *title) {
	if([view isKindOfClass:NSButton.class] && [((NSButton *)view).title isEqualToString:title]) return (NSButton *)view;
	for(NSView *child in view.subviews) if(NSButton *found=FindButton(child,title)) return found;
	return nil;
}
NSWindow *ConfigWindow(NSArray<NSString *> *requiredIdentifiers) {
	NSWindow *window=NSApp.modalWindow;
	if(!window) return nil;
	for(NSString *identifier in requiredIdentifiers) if(!FindView(window.contentView,identifier)) return nil;
	return window;
}
void AddModalTimer(NSTimer *timer) {
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
	[[NSRunLoop mainRunLoop] addTimer:timer forMode:NSModalPanelRunLoopMode];
}
}

@interface ATAdapterConfigAutomation : NSObject {
@public
	NSInteger mPhase;
	NSInteger mPort;
	NSInteger mBaud;
	NSInteger mInitialPort;
	NSInteger mInitialBaud;
	NSInteger mInitialBase;
	NSInteger mInitialVersion;
	BOOL mInitialListen;
	BOOL mCancel;
	BOOL mDidOpen;
	BOOL mActing;
	NSUInteger mTicks;
}
-(void)runNetSerial:(NSTimer *)timer;
-(void)advanceNetSerial:(NSTimer *)timer;
-(void)run850:(NSTimer *)timer;
-(void)run850Full:(NSTimer *)timer;
-(void)runSoundBoard:(NSTimer *)timer;
@end

@implementation ATAdapterConfigAutomation
-(void)runNetSerial:(NSTimer *)timer {
	if(mActing) return;
	mActing=YES;
	[self advanceNetSerial:timer];
	mActing=NO;
}
-(void)advanceNetSerial:(NSTimer *)timer {
	if(++mTicks>2000) {
		fprintf(stderr,"NetSerial dialog automation timed out at phase %ld\n",(long)mPhase);
		[NSApp stopModalWithCode:NSAlertSecondButtonReturn];
		return;
	}
	NSWindow *window=ConfigWindow(@[@"listen",@"connect_addr",@"port",@"baud_rate"]);
	if(!window) {
		if((mPhase==2 || mPhase==4) && NSApp.modalWindow) {
			if(NSButton *ok=FindButton(NSApp.modalWindow.contentView,@"OK")) {
				++mPhase;
				[ok performClick:nil];
			}
		}
		return;
	}
	mDidOpen=YES;
	NSButton *listen=(NSButton *)FindView(window.contentView,@"listen");
	NSTextField *address=(NSTextField *)FindView(window.contentView,@"connect_addr");
	NSTextField *port=(NSTextField *)FindView(window.contentView,@"port");
	NSTextField *baud=(NSTextField *)FindView(window.contentView,@"baud_rate");
	if(!listen || !address || !port || !baud) return;
	if(mPhase==0) {
		mInitialListen=listen.state==NSControlStateValueOn;
		mInitialPort=port.integerValue;
		mInitialBaud=baud.integerValue;
		listen.state=NSControlStateValueOff;
		address.stringValue=@"127.0.0.1";
		port.stringValue=[NSString stringWithFormat:@"%ld",(long)(mCancel?mPort:0)];
		baud.stringValue=[NSString stringWithFormat:@"%ld",(long)mBaud];
		if(mCancel) {
			mPhase=2;
			[timer invalidate];
			[FindButton(window.contentView,@"Cancel") performClick:nil];
			return;
		}
		mPhase=2;
		[FindButton(window.contentView,@"OK") performClick:nil];
		return;
	}
	if(mPhase==3) {
		port.stringValue=[NSString stringWithFormat:@"%ld",(long)mPort];
		baud.stringValue=@"1000001";
		mPhase=4;
		[FindButton(window.contentView,@"OK") performClick:nil];
		return;
	}
	if(mPhase==5) {
		port.stringValue=[NSString stringWithFormat:@"%ld",(long)mPort];
		baud.stringValue=[NSString stringWithFormat:@"%ld",(long)mBaud];
		mPhase=6;
		[FindButton(window.contentView,@"OK") performClick:nil];
	}
}
-(void)run850:(NSTimer *)timer {
	NSWindow *window=ConfigWindow(@[@"emulevel"]);
	if(!window) return;
	mDidOpen=YES;
	NSPopUpButton *level=(NSPopUpButton *)FindView(window.contentView,@"emulevel");
	if(!level) return;
	[level selectItemAtIndex:2];
	if(NSButton *unthrottled=(NSButton *)FindView(window.contentView,@"unthrottled")) unthrottled.state=NSControlStateValueOn;
	if(NSButton *baudex=(NSButton *)FindView(window.contentView,@"baudex")) baudex.state=NSControlStateValueOn;
	mPhase=1;
	[timer invalidate];
	[FindButton(window.contentView,mCancel?@"Cancel":@"OK") performClick:nil];
}
-(void)run850Full:(NSTimer *)timer {
	NSWindow *window=ConfigWindow(@[@"serbaud1",@"serbaud2",@"serbaud3",@"serbaud4"]);
	if(!window) return;
	mDidOpen=YES;
	for(NSString *identifier in @[@"serbaud1",@"serbaud2",@"serbaud3",@"serbaud4"]) {
		NSPopUpButton *rate=(NSPopUpButton *)FindView(window.contentView,identifier);
		if(!rate) return;
		[rate selectItemAtIndex:14];
	}
	mPhase=1;
	[timer invalidate];
	[FindButton(window.contentView,mCancel?@"Cancel":@"OK") performClick:nil];
}
-(void)runSoundBoard:(NSTimer *)timer {
	NSWindow *window=ConfigWindow(@[@"base",@"version"]);
	if(!window) return;
	mDidOpen=YES;
	NSPopUpButton *base=(NSPopUpButton *)FindView(window.contentView,@"base");
	NSPopUpButton *version=(NSPopUpButton *)FindView(window.contentView,@"version");
	if(!base || !version) return;
	mInitialBase=base.indexOfSelectedItem;
	mInitialVersion=version.indexOfSelectedItem;
	[base selectItemAtIndex:1];
	[version selectItemAtIndex:2];
	mPhase=1;
	[timer invalidate];
	[FindButton(window.contentView,mCancel?@"Cancel":@"OK") performClick:nil];
}
@end

namespace {
bool Configure(ATDeviceManager& manager,const char *tag,ATPropertySet& properties,ATAdapterConfigAutomation *automation,SEL selector) {
	const ATDeviceConfigureFn configure=manager.GetDeviceConfigureFn(tag);
	if(!configure) return false;
	NSTimer *timer=[NSTimer timerWithTimeInterval:0.01 target:automation selector:selector userInfo:nil repeats:YES];
	AddModalTimer(timer);
	const bool result=configure(nullptr,properties);
	[timer invalidate];
	return result;
}

bool WaitForNetwork(ATMacApplication& app,ModemTCPPortable::NativePeer& peer,uint32 timeoutMs=3000) {
	const uint32 deadline=VDGetCurrentTick()+timeoutMs;
	while((sint32)(deadline-VDGetCurrentTick())>0) {
		app.Advance(1.0/60.0);
		ATPortableTestPumpMessages();
		peer.mDispatcher.RunCallbacks();
		if(peer.mListenerStatus.mbCanAccept) return peer.EnsureServer();
		std::this_thread::sleep_for(std::chrono::milliseconds(2));
	}
	return false;
}
bool WaitForCPUReceive(ATMacApplication& app,uint32 timeoutMs=3000) {
	const uint32 deadline=VDGetCurrentTick()+timeoutMs;
	while((sint32)(deadline-VDGetCurrentTick())>0) {
		app.Advance(1.0/60.0);
		ATPortableTestPumpMessages();
		if(app.GetSimulator().DebugGlobalReadByte(0x2103)==0x5A) return true;
	}
	return false;
}
void InstallCPUReceiver(ATSimulator& sim) {
	// SEI; poll POKEY IRQST; read SERIN into $2100,X; acknowledge IRQEN;
	// after three bytes, write a completion marker at $2103.
	static constexpr uint8 code[]={
		0x78, 0xA2,0x00, 0xAD,0x0E,0xD2, 0x29,0x20, 0xD0,0xF9,
		0xAD,0x0D,0xD2, 0x9D,0x00,0x21, 0xE8, 0xA9,0x00, 0x8D,0x0E,0xD2,
		0xA9,0x20, 0x8D,0x0E,0xD2, 0xE0,0x03, 0xD0,0xE4,
		0xA9,0x5A, 0x8D,0x03,0x21, 0x4C,0x24,0x20
	};
	sim.GetAntic().WriteByte(0x0E,0);
	for(size_t i=0;i<sizeof code;++i) sim.DebugGlobalWriteByte(0x2000+(uint32)i,code[i]);
	for(uint32 i=0;i<4;++i) sim.DebugGlobalWriteByte(0x2100+i,0);
	auto& pokey=sim.GetPokey();
	pokey.WriteByte(8,0x28);
	pokey.WriteByte(4,86);
	pokey.WriteByte(6,0);
	pokey.WriteByte(0x0F,0x13);
	pokey.WriteByte(0x0E,0x20);
	sim.GetCPU().SetP(0x24);
	sim.GetCPU().SetPC(0x2000);
}
bool ReadPeer(ATMacApplication& app,ModemTCPPortable::NativePeer& peer,uint8 *bytes,uint32 count,uint32 timeoutMs=3000) {
	const uint32 deadline=VDGetCurrentTick()+timeoutMs;
	uint32 offset=0;
	while(offset<count && (sint32)(deadline-VDGetCurrentTick())>0) {
		app.Advance(1.0/60.0);
		ATPortableTestPumpMessages();
		peer.mDispatcher.RunCallbacks();
		if(peer.mpServer) {
			const uint32 actual=(uint32)std::max<sint32>(0,peer.mpServer->Recv(bytes+offset,count-offset));
			offset+=actual;
		}
		if(offset<count) std::this_thread::sleep_for(std::chrono::milliseconds(2));
	}
	return offset==count;
}
}

bool ATTestAltirraNetSerialConfigMacValidationAndCommit(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f;
		ATPropertySet settings;
		ATAdapterConfigAutomation *automation=[[ATAdapterConfigAutomation alloc] init];
		automation->mPort=12345;
		automation->mBaud=57600;
		const bool accepted=Configure(f.Manager(),"netserial",settings,automation,@selector(runNetSerial:));
		if(!(accepted&&automation->mPhase==6))
			fprintf(stderr,"NetSerial validation result: accepted=%d phase=%ld ticks=%lu initial=%d/%ld/%ld final=%u/%u\n",int(accepted),(long)automation->mPhase,(unsigned long)automation->mTicks,int(automation->mInitialListen),(long)automation->mInitialPort,(long)automation->mInitialBaud,settings.GetUint32("port"),settings.GetUint32("baud_rate"));
		AT_PORTABLE_TEST_ASSERT(context,accepted&&automation->mDidOpen&&automation->mPhase==6&&!automation->mInitialListen&&automation->mInitialPort==9000&&automation->mInitialBaud==31250);
		AT_PORTABLE_TEST_ASSERT(context,!settings.GetBool("listen",false)&&!std::wcscmp(settings.GetString("connect_addr"),L"127.0.0.1")&&settings.GetUint32("port")==12345&&settings.GetUint32("baud_rate")==57600);
		[automation release];
	}
	return true;
}

bool ATTestAltirraNetSerialConfigMacCancelTransactional(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f;
		ATPropertySet settings;
		settings.SetBool("listen",true);
		settings.SetString("connect_addr",L"unchanged.example");
		settings.SetUint32("port",9000);
		settings.SetUint32("baud_rate",31250);
		ATAdapterConfigAutomation *automation=[[ATAdapterConfigAutomation alloc] init];
		automation->mCancel=YES;
		automation->mPort=12345;
		automation->mBaud=57600;
		const bool accepted=Configure(f.Manager(),"netserial",settings,automation,@selector(runNetSerial:));
		AT_PORTABLE_TEST_ASSERT(context,!accepted&&automation->mDidOpen&&automation->mPhase==2);
		AT_PORTABLE_TEST_ASSERT(context,settings.GetBool("listen",false)&&!std::wcscmp(settings.GetString("connect_addr"),L"unchanged.example")&&settings.GetUint32("port")==9000&&settings.GetUint32("baud_rate")==31250);
		[automation release];
	}
	return true;
}

bool ATTestAltirraAdapterConfigMac850SoundBoard(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f;
		ATPropertySet settings850;
		ATAdapterConfigAutomation *automation=[[ATAdapterConfigAutomation alloc] init];
		AT_PORTABLE_TEST_ASSERT(context,Configure(f.Manager(),"850",settings850,automation,@selector(run850:))&&automation->mDidOpen);
		AT_PORTABLE_TEST_ASSERT(context,settings850.GetUint32("emulevel")==2&&settings850.GetBool("unthrottled",false)&&settings850.GetBool("baudex",false));
		[automation release];
		automation=[[ATAdapterConfigAutomation alloc] init];
		ATPropertySet cancelled850;
		cancelled850.SetUint32("emulevel",1);
		automation->mCancel=YES;
		const bool cancelled850Accepted=Configure(f.Manager(),"850",cancelled850,automation,@selector(run850:));
		AT_PORTABLE_TEST_ASSERT(context,!cancelled850Accepted&&cancelled850.GetUint32("emulevel")==1);
		[automation release];
		automation=[[ATAdapterConfigAutomation alloc] init];
		ATPropertySet full850;
		AT_PORTABLE_TEST_ASSERT(context,Configure(f.Manager(),"850full",full850,automation,@selector(run850Full:))&&automation->mDidOpen);
		AT_PORTABLE_TEST_ASSERT(context,full850.GetUint32("serbaud1")==15&&full850.GetUint32("serbaud2")==15&&full850.GetUint32("serbaud3")==15&&full850.GetUint32("serbaud4")==15);
		[automation release];
		automation=[[ATAdapterConfigAutomation alloc] init];
		ATPropertySet soundboard;
		AT_PORTABLE_TEST_ASSERT(context,Configure(f.Manager(),"soundboard",soundboard,automation,@selector(runSoundBoard:))&&automation->mDidOpen);
		AT_PORTABLE_TEST_ASSERT(context,automation->mInitialBase==1&&automation->mInitialVersion==1&&soundboard.GetUint32("base")==0xD2C0&&soundboard.GetUint32("version")==200);
		[automation release];
		automation=[[ATAdapterConfigAutomation alloc] init];
		automation->mCancel=YES;
		ATPropertySet cancelledSoundboard;
		cancelledSoundboard.SetUint32("base",0xD700);
		cancelledSoundboard.SetUint32("version",110);
		const bool cancelledSoundboardAccepted=Configure(f.Manager(),"soundboard",cancelledSoundboard,automation,@selector(runSoundBoard:));
		AT_PORTABLE_TEST_ASSERT(context,!cancelledSoundboardAccepted&&automation->mInitialBase==3&&automation->mInitialVersion==0&&cancelledSoundboard.GetUint32("base")==0xD700&&cancelledSoundboard.GetUint32("version")==110);
		[automation release];
	}
	return true;
}

bool ATTestAltirraNetSerialConfigMacSIOBridgeLoopback(ATPortableTestContext& context) {
	@autoreleasepool {
		// Verifies the hardware SIO bridge through R-Verter and POKEY SERIN; it does not exercise the 850 OS R: driver.
		Fixture f;
		ModemTCPPortable::NativePeer peer;
		AT_PORTABLE_TEST_ASSERT(context,peer.MakeListener(ATSocketAddressType::IPv4));
		const uint16 port=peer.mpListener->GetLocalAddress().mPort;
		AT_PORTABLE_TEST_ASSERT(context,port>0);
		ATPropertySet netSettings;
		netSettings.SetBool("listen",false);
		netSettings.SetString("connect_addr",L"127.0.0.1");
		netSettings.SetUint32("port",port);
		netSettings.SetUint32("baud_rate",9600);
		ATAdapterConfigAutomation *automation=[[ATAdapterConfigAutomation alloc] init];
		automation->mPort=port;
		automation->mBaud=9600;
		const bool accepted=Configure(f.Manager(),"netserial",netSettings,automation,@selector(runNetSerial:));
		if(!(accepted&&automation->mPhase==6))
			fprintf(stderr,"NetSerial bridge dialog result: accepted=%d phase=%ld ticks=%lu initial=%d/%ld/%ld final=%u/%u\n",int(accepted),(long)automation->mPhase,(unsigned long)automation->mTicks,int(automation->mInitialListen),(long)automation->mInitialPort,(long)automation->mInitialBaud,netSettings.GetUint32("port"),netSettings.GetUint32("baud_rate"));
		AT_PORTABLE_TEST_ASSERT(context,accepted&&automation->mPhase==6);
		[automation release];
		auto& devices=f.app->GetDevicesUI();
		ATPropertySet empty;
		auto adapter=devices.AddDevice("rverter",empty);
		AT_PORTABLE_TEST_ASSERT(context,adapter);
		auto net=devices.AddDevice("netserial",netSettings,adapter.get(),0);
		AT_PORTABLE_TEST_ASSERT(context,net&&net->GetParent()==vdpoly_cast<IATDeviceParent *>(adapter.get()));
		auto *raw=vdpoly_cast<IATDeviceRawSIO *>(adapter.get());
		AT_PORTABLE_TEST_ASSERT(context,raw);
		InstallCPUReceiver(f.app->GetSimulator());
		raw->OnMotorStateChanged(true);
		AT_PORTABLE_TEST_ASSERT(context,WaitForNetwork(*f.app,peer));
		static constexpr uint8 toPeer[]={0x00,0x7f,0x80,0xff};
		for(uint8 byte:toPeer) raw->OnReceiveByte(byte,false,186);
		uint8 received[sizeof toPeer]{};
		AT_PORTABLE_TEST_ASSERT(context,ReadPeer(*f.app,peer,received,sizeof received));
		AT_PORTABLE_TEST_ASSERT(context,!std::memcmp(received,toPeer,sizeof received));
		static constexpr uint8 toGuest[]={0xa5,0x00,0xfe};
		AT_PORTABLE_TEST_ASSERT(context,peer.SendServer(toGuest,sizeof toGuest));
		AT_PORTABLE_TEST_ASSERT(context,WaitForCPUReceive(*f.app));
		AT_PORTABLE_TEST_ASSERT(context,f.app->GetSimulator().DebugGlobalReadByte(0x2100)==toGuest[0]&&f.app->GetSimulator().DebugGlobalReadByte(0x2101)==toGuest[1]&&f.app->GetSimulator().DebugGlobalReadByte(0x2102)==toGuest[2]);
		raw->OnMotorStateChanged(false);
		devices.RemoveDevice(*adapter);
	}
	return true;
}
