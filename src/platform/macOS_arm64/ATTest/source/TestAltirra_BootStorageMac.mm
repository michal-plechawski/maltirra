// Exercise native boot-time storage unloading through the real application and simulator.
#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <commands_macos.h>
#include <cassette.h>
#include <cartridge.h>
#include <diskinterface.h>
#include <mediamanager.h>
#include <at/atio/cassetteimage.h>
#include <at/atio/cartridgeimage.h>
#include <at/atio/diskimage.h>
#include <at/attest/portabletest.h>
#include <vd2/system/Error.h>
#include <vd2/system/file.h>
#include <vd2/system/registrymemory.h>
#include <vd2/system/strutil.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>

namespace {
constexpr uint32 kMaskDisk=kATStorageTypeMask_Disk;
constexpr uint32 kMaskCart=kATStorageTypeMask_Cartridge;
constexpr uint32 kMaskTape=kATStorageTypeMask_Tape;
constexpr uint32 kMaskAll=kATStorageTypeMask_All;
constexpr const char *kPreferenceKey="Altirra.Mac.BootUnloadStorageMask";

struct DefaultsGuard {
	id mValue=nil; bool mHad=false;
	DefaultsGuard() { NSString *key=[NSString stringWithUTF8String:kPreferenceKey]; mValue=[NSUserDefaults.standardUserDefaults objectForKey:key]; if(mValue) [mValue retain]; mHad=mValue!=nil; [NSUserDefaults.standardUserDefaults removeObjectForKey:key]; }
	~DefaultsGuard() { NSString *key=[NSString stringWithUTF8String:kPreferenceKey]; if(mHad) [NSUserDefaults.standardUserDefaults setObject:mValue forKey:key]; else [NSUserDefaults.standardUserDefaults removeObjectForKey:key]; [mValue release]; }
};

struct TempFile {
	NSString *path=nil;
	explicit TempFile(NSString *name) { NSString *dir=[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString]; [[NSFileManager defaultManager] createDirectoryAtPath:dir withIntermediateDirectories:YES attributes:nil error:nil]; path=[[dir stringByAppendingPathComponent:name] copy]; }
	~TempFile() { if(path) { [[NSFileManager defaultManager] removeItemAtPath:path.stringByDeletingLastPathComponent error:nil]; [path release]; } }
	VDStringW Wide() const { return VDTextU8ToW(path.fileSystemRepresentation,-1); }
	std::string Command(const char *name) const { return std::string(name)+" \""+path.fileSystemRepresentation+"\""; }
	bool Write(const void *p,size_t n) const { return [[NSData dataWithBytes:p length:n] writeToFile:path atomically:YES]; }
};

bool CreateATR(const TempFile& file,uint8 fill) {
	ATDiskGeometryInfo geometry{}; geometry.mSectorSize=128; geometry.mBootSectorCount=3; geometry.mTrackCount=40; geometry.mSectorsPerTrack=18; geometry.mSideCount=1; geometry.mTotalSectorCount=geometry.mTrackCount*geometry.mSectorsPerTrack;
	vdrefptr<IATDiskImage> image; ATCreateDiskImage(geometry,~image); if(!image) return false;
	std::array<uint8,128> data; data.fill(fill); if(!image->WriteVirtualSector(3,data.data(),data.size())) return false;
	image->Save(file.Wide().c_str(),kATDiskImageFormat_ATR); return [[NSFileManager defaultManager] fileExistsAtPath:file.path];
}
bool CreateCAR(const TempFile& file,uint8 fill,ATCartridgeMode mode=kATCartridgeMode_8K) {
	vdrefptr<IATCartridgeImage> image; ATCreateCartridgeImage(mode,~image); if(!image) return false;
	std::memset(image->GetBuffer(),fill,image->GetImageSize()); image->SetClean(); ATSaveCartridgeImage(image,file.Wide().c_str(),true);
	return [[NSFileManager defaultManager] fileExistsAtPath:file.path];
}
bool CreateCAS(const TempFile& file) {
	vdrefptr<IATCassetteImage> image; ATCreateNewCassetteImage(~image); if(!image) return false;
	ATCassetteWriteCursor cursor{}; image->WriteBlankData(cursor,1800,false); image->WriteStdData(cursor,0x52,600,false);
	VDFileStream output(file.Wide().c_str(),nsVDFile::kWrite|nsVDFile::kCreateAlways); ATSaveCassetteImageCAS(output,image);
	return [[NSFileManager defaultManager] fileExistsAtPath:file.path];
}
bool CreateXEX(const TempFile& file,uint8 byte=0x5A) {
	const uint8 data[]={0xFF,0xFF,0x00,0x20,0x07,0x20,0xA9,byte,0x8D,0x00,0x70,0x4C,0x05,0x20,0xE0,0x02,0xE1,0x02,0x00,0x20};
	return file.Write(data,sizeof data);
}
bool CreateTruncatedATR(const TempFile& file) {
	const uint8 header[]={0x96,0x02,0x00,0x00};
	return file.Write(header,sizeof header);
}

struct Fixture {
	IVDRegistryProvider *mPreviousProvider=VDGetRegistryProvider(); VDStringA mPreviousKey{VDRegistryAppKey::getDefaultKey()}; VDRegistryProviderMemory mRegistry; DefaultsGuard mDefaults;
	vdrefptr<ATMacApplication> mApp=ATCreateMacApplication();
	Fixture() { VDSetRegistryProvider(&mRegistry); VDRegistryAppKey::setDefaultKey("NativeBootStorageTests"); }
	~Fixture() { if(mApp) mApp->Destroy(); VDRegistryAppKey::setDefaultKey(mPreviousKey.c_str()); VDSetRegistryProvider(mPreviousProvider); }
	void Create(bool panels=false,bool persist=false) { ATMacApplicationOptions o; o.observeApplicationActivity=false; o.visible=false; o.runTimer=false; o.persistPreferences=persist; o.muted=true; o.allowFilePanels=panels; mApp->Create(o); }
	ATSimulator& Sim() { return mApp->GetSimulator(); }
	bool Mount(const TempFile& disk,const TempFile& cart,const TempFile& tape) {
		return mApp->OpenFile(disk.Wide().c_str(),false,false)==ATMacMediaResult::Loaded
			&& mApp->OpenFile(cart.Wide().c_str(),false,false)==ATMacMediaResult::Loaded
			&& mApp->OpenFile(tape.Wide().c_str(),false,false)==ATMacMediaResult::Loaded;
	}
	bool HasDiskAt(int index,const TempFile& file) { auto& d=Sim().GetDiskInterface(index); return d.IsDiskLoaded() && VDStringW(d.GetPath())==file.Wide(); }
	bool HasCartAt(int index,const TempFile& file) { auto *cart=Sim().GetCartridge(index); return Sim().IsCartridgeAttached(index) && cart && cart->GetImage() && cart->GetPath() && VDStringW(cart->GetPath())==file.Wide(); }
	void DirtyDisk(int index=0) { auto *image=Sim().GetDiskInterface(index).GetDiskImage(); if(image) { std::array<uint8,128> bytes; bytes.fill(0xA9); image->WriteVirtualSector(3,bytes.data(),bytes.size()); } }
};
}

NSButton *FindButtonWithTitle(NSView *view,NSString *title);
NSTextField *FindTextWithString(NSView *view,NSString *text);
@interface ATBootStorageAlertAutomation : NSObject {
@public ATMacApplication *mApp; NSInteger mChoice; BOOL mBoot; BOOL mDestroyApp; BOOL mDidRespond; BOOL mSawExpectedAlert; BOOL mDidNestedCalls; BOOL mTimedOut; NSUInteger mTicks; ATMacMediaResult mNestedResult; BOOL mQuickSaveResult; BOOL mQuickLoadResult;
}
-(id)init;
-(void)fire:(NSTimer *)timer;
@end
@implementation ATBootStorageAlertAutomation
-(id)init { self=[super init]; if(self) mBoot=YES; return self; }
-(void)fire:(NSTimer *)timer {
	if(mDidRespond) return;
	if(++mTicks>600) { mTimedOut=YES; mDidRespond=YES; [timer invalidate]; [NSApp stopModalWithCode:NSAlertSecondButtonReturn]; return; }
	NSWindow *window=NSApp.modalWindow;
	if(!window) return;
	NSString *discardTitle=mBoot ? @"Discard and Boot" : @"Discard and Open";
	NSButton *discard=FindButtonWithTitle(window.contentView,discardTitle), *cancel=FindButtonWithTitle(window.contentView,@"Cancel");
	if(!discard || !cancel || !FindTextWithString(window.contentView,@"Unsaved Items")) return;
	mSawExpectedAlert=YES;
	if(mDestroyApp) { mApp->Destroy(); mDidRespond=YES; [timer invalidate]; [NSApp stopModalWithCode:NSAlertSecondButtonReturn]; return; }
	if(!mDidNestedCalls) { mDidNestedCalls=YES; mNestedResult=mApp->OpenFile(L"/definitely/not/a/real/image.xex",false,true); mQuickSaveResult=mApp->QuickSaveState(); mQuickLoadResult=mApp->QuickLoadState(); }
	mDidRespond=YES; [timer invalidate]; [(mChoice==0 ? discard : cancel) performClick:nil];
}
@end
void ScheduleAlertAutomation(ATBootStorageAlertAutomation *target) {
	NSTimer *timer=[NSTimer timerWithTimeInterval:0.005 target:target selector:@selector(fire:) userInfo:nil repeats:YES]; [[NSRunLoop currentRunLoop] addTimer:timer forMode:NSModalPanelRunLoopMode];
}
NSButton *FindButtonWithTitle(NSView *view,NSString *title) {
	if([view isKindOfClass:[NSButton class]] && [((NSButton *)view).title isEqualToString:title]) return (NSButton *)view;
	for(NSView *child in view.subviews) if(NSButton *button=FindButtonWithTitle(child,title)) return button;
	return nil;
}
NSTextField *FindTextWithString(NSView *view,NSString *text) {
	if([view isKindOfClass:[NSTextField class]] && [((NSTextField *)view).stringValue isEqualToString:text]) return (NSTextField *)view;
	for(NSView *child in view.subviews) if(NSTextField *field=FindTextWithString(child,text)) return field;
	return nil;
}
namespace {
void RunCommand(ATMacApplication& app,const std::string& command) { ATExecuteMacUICommand(app,command.c_str(),true); }

bool AllStorageMounted(Fixture& f,const TempFile& disk,const TempFile& cart,const TempFile& tape) {
	return f.HasDiskAt(0,disk) && f.HasCartAt(0,cart)
		&& f.Sim().GetCassette().IsLoaded() && VDStringW(f.Sim().GetCassette().GetPath())==tape.Wide();
}
}

bool ATTestAltirraBootStorageMacMaskAndSelectedTargets(ATPortableTestContext& context) {
	@autoreleasepool {
		for(uint32 mask:{0u,kMaskDisk,kMaskCart,kMaskTape,kMaskAll}) {
			for(unsigned i=0;i<3;++i) {
				Fixture f; f.Create(); TempFile oldDisk(@"old.atr"),newDisk(@"new.atr"),oldCart(@"old.car"),newCart(@"new.car"),oldTape(@"old.cas"),newTape(@"new.cas");
				AT_PORTABLE_TEST_ASSERT(context,CreateATR(oldDisk,0x11)&&CreateATR(newDisk,0x22)&&CreateCAR(oldCart,0x33)&&CreateCAR(newCart,0x44)&&CreateCAS(oldTape)&&CreateCAS(newTape));
				AT_PORTABLE_TEST_ASSERT(context,f.Mount(oldDisk,oldCart,oldTape)); f.mApp->SetBootUnloadStorageMask(mask);
				const TempFile *targets[]={&newDisk,&newCart,&newTape}; const uint32 types[]={kMaskDisk,kMaskCart,kMaskTape};
				AT_PORTABLE_TEST_ASSERT(context,f.mApp->OpenFile(targets[i]->Wide().c_str(),false,true)==ATMacMediaResult::Loaded);
				if(types[i]==kMaskDisk) AT_PORTABLE_TEST_ASSERT(context,f.HasDiskAt(0,*targets[i]));
				else AT_PORTABLE_TEST_ASSERT(context,!(mask&kMaskDisk) ? f.HasDiskAt(0,oldDisk) : !f.Sim().GetDiskInterface(0).IsDiskLoaded());
				if(types[i]==kMaskCart) AT_PORTABLE_TEST_ASSERT(context,f.HasCartAt(0,*targets[i]));
				else AT_PORTABLE_TEST_ASSERT(context,f.Sim().IsCartridgeAttached(0)==!(mask&kMaskCart));
				if(types[i]==kMaskTape) AT_PORTABLE_TEST_ASSERT(context,f.Sim().GetCassette().IsLoaded() && VDStringW(f.Sim().GetCassette().GetPath())==targets[i]->Wide());
				else AT_PORTABLE_TEST_ASSERT(context,f.Sim().GetCassette().IsLoaded()==!(mask&kMaskTape));
			}
		}
	}
	return true;
}

bool ATTestAltirraBootStorageMacOpenImagePreservesUnselected(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(); TempFile oldDisk(@"old.atr"),newDisk(@"new.atr"),oldCart(@"old.car"),oldTape(@"old.cas");
		AT_PORTABLE_TEST_ASSERT(context,CreateATR(oldDisk,0x10)&&CreateATR(newDisk,0x20)&&CreateCAR(oldCart,0x30)&&CreateCAS(oldTape));
		AT_PORTABLE_TEST_ASSERT(context,f.Mount(oldDisk,oldCart,oldTape)); f.mApp->SetBootUnloadStorageMask(kMaskAll);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->OpenFile(newDisk.Wide().c_str(),false,false)==ATMacMediaResult::Loaded);
		AT_PORTABLE_TEST_ASSERT(context,f.HasDiskAt(0,newDisk)
			&& f.HasCartAt(0,oldCart)
			&& f.Sim().GetCassette().IsLoaded() && VDStringW(f.Sim().GetCassette().GetPath())==oldTape.Wide());
	}
	return true;
}

bool ATTestAltirraBootStorageMacCommandsAndArguments(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(); TempFile disk(@"command.atr"),state(@"command.atstate2"); AT_PORTABLE_TEST_ASSERT(context,CreateATR(disk,0x62));
		for(const char *name:{"File.OpenImage","File.BootImage","File.LoadState"}) {
			bool noPathRejected=false; try { RunCommand(*f.mApp,name); } catch(const MyError&) { noPathRejected=true; }
			AT_PORTABLE_TEST_ASSERT(context,noPathRejected);
		}
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->OpenFile(disk.Wide().c_str(),false,false)==ATMacMediaResult::Loaded);
		f.mApp->SaveSnapshot(state.Wide().c_str());
		RunCommand(*f.mApp,disk.Command("File.OpenImage"));
		RunCommand(*f.mApp,disk.Command("File.BootImage"));
		RunCommand(*f.mApp,state.Command("File.LoadState"));
		AT_PORTABLE_TEST_ASSERT(context,f.HasDiskAt(0,disk));
		const char *toggleCommands[]={"Options.ToggleBootUnloadCartridges","Options.ToggleBootUnloadDisks","Options.ToggleBootUnloadTapes"};
		const uint32 toggleBits[]={kMaskCart,kMaskDisk,kMaskTape}; f.mApp->SetBootUnloadStorageMask(0);
		for(unsigned i=0;i<3;++i) {
			const uint32 mask=f.mApp->GetBootUnloadStorageMask(); const uint64 tick=f.Sim().GetScheduler()->GetTick64(); const uint16 pc=f.Sim().GetCPU().GetPC(); const uint32 cold=f.Sim().GetColdStartId(); const bool running=f.Sim().IsRunning();
			RunCommand(*f.mApp,toggleCommands[i]);
			AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetBootUnloadStorageMask()==(mask^toggleBits[i])&&f.Sim().GetScheduler()->GetTick64()==tick&&f.Sim().GetCPU().GetPC()==pc&&f.Sim().GetColdStartId()==cold&&f.Sim().IsRunning()==running);
			bool rejected=false; try { std::string bad=toggleCommands[i]; bad+=" extra"; RunCommand(*f.mApp,bad); } catch(const MyError&) { rejected=true; }
			AT_PORTABLE_TEST_ASSERT(context,rejected&&f.mApp->GetBootUnloadStorageMask()==(mask^toggleBits[i])&&f.Sim().GetScheduler()->GetTick64()==tick&&f.Sim().GetCPU().GetPC()==pc&&f.Sim().GetColdStartId()==cold&&f.Sim().IsRunning()==running);
		}
	}
	return true;
}

bool ATTestAltirraBootStorageMacInvalidAndIncompatiblePreserveState(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(); TempFile disk(@"old.atr"),cart(@"old.car"),tape(@"old.cas"),bad(@"truncated.atr"),cart5200(@"5200.car"),overlap(@"overlap.xex");
		AT_PORTABLE_TEST_ASSERT(context,CreateATR(disk,0x73)&&CreateCAR(cart,0x83)&&CreateCAS(tape)&&CreateCAR(cart5200,0xA1,kATCartridgeMode_5200_8K)&&CreateTruncatedATR(bad));
		const uint8 conflict[]={0xFF,0xFF,0x00,0xA0,0x00,0xA0,0x60}; AT_PORTABLE_TEST_ASSERT(context,overlap.Write(conflict,sizeof conflict));
		AT_PORTABLE_TEST_ASSERT(context,f.Mount(disk,cart,tape)); f.mApp->SetBootUnloadStorageMask(kMaskAll); auto& sim=f.Sim(); sim.DebugGlobalWriteByte(0x7123,0x5C); const uint16 pc=sim.GetCPU().GetPC(); const bool running=sim.IsRunning(); const uint32 cold=sim.GetColdStartId();
		for(const TempFile *invalid:{&bad,&cart5200,&overlap}) {
			ATMacMediaResult result=ATMacMediaResult::Loaded; bool threw=false;
			try { result=f.mApp->OpenFile(invalid->Wide().c_str(),false,true); } catch(const MyError&) { threw=true; }
			AT_PORTABLE_TEST_ASSERT(context,(threw || result!=ATMacMediaResult::Loaded) && AllStorageMounted(f,disk,cart,tape)
				&& sim.DebugReadByte(0x7123)==0x5C && sim.GetCPU().GetPC()==pc && sim.IsRunning()==running && sim.GetColdStartId()==cold);
		}
		bool missingThrew=false; try { f.mApp->OpenFile(L"/no/such/altirra-image.xex",false,true); } catch(const MyError&) { missingThrew=true; }
		AT_PORTABLE_TEST_ASSERT(context,missingThrew && AllStorageMounted(f,disk,cart,tape) && sim.DebugReadByte(0x7123)==0x5C && sim.GetCPU().GetPC()==pc);
	}
	return true;
}

bool ATTestAltirraBootStorageMacDirtyHeadlessCancelAndAlertChoices(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(false); TempFile disk(@"dirty.atr"),cart(@"old.car"),tape(@"old.cas"),program(@"boot.xex");
		AT_PORTABLE_TEST_ASSERT(context,CreateATR(disk,0x19)&&CreateCAR(cart,0x29)&&CreateCAS(tape)&&CreateXEX(program));
		AT_PORTABLE_TEST_ASSERT(context,f.Mount(disk,cart,tape)); f.DirtyDisk(); AT_PORTABLE_TEST_ASSERT(context,f.Sim().GetDiskInterface(0).IsDirty());
		f.mApp->SetBootUnloadStorageMask(kMaskDisk); f.Sim().DebugGlobalWriteByte(0x7331,0xD4); const uint16 pc=f.Sim().GetCPU().GetPC(); const bool running=f.Sim().IsRunning();
		vdrefptr<IATDiskImage> originalImage(f.Sim().GetDiskInterface(0).GetDiskImage());
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->OpenFile(program.Wide().c_str(),false,true)==ATMacMediaResult::Cancelled);
		std::array<uint8,128> preserved{};
		AT_PORTABLE_TEST_ASSERT(context,f.Sim().GetDiskInterface(0).GetDiskImage()==originalImage.get() && originalImage->ReadVirtualSector(3,preserved.data(),preserved.size())==preserved.size());
		AT_PORTABLE_TEST_ASSERT(context,std::all_of(preserved.begin(),preserved.end(),[](uint8 c) { return c==0xA9; }));
		AT_PORTABLE_TEST_ASSERT(context,f.HasDiskAt(0,disk)&&f.Sim().GetDiskInterface(0).IsDirty()&&f.Sim().DebugReadByte(0x7331)==0xD4&&f.Sim().GetCPU().GetPC()==pc&&f.Sim().IsRunning()==running);
		f.mApp->Destroy(); f.Create(true,false); f.mApp->SetBootUnloadStorageMask(kMaskDisk); AT_PORTABLE_TEST_ASSERT(context,f.Mount(disk,cart,tape)); f.DirtyDisk();
		for(NSInteger choice:{1,0}) {
			ATBootStorageAlertAutomation *automation=[[ATBootStorageAlertAutomation alloc] init]; automation->mApp=f.mApp; automation->mChoice=choice; automation->mBoot=YES; automation->mNestedResult=ATMacMediaResult::Loaded; ScheduleAlertAutomation(automation);
			vdrefptr<IATDiskImage> beforeAlert(f.Sim().GetDiskInterface(0).GetDiskImage());
			const auto result=f.mApp->OpenFile(program.Wide().c_str(),false,true); const bool sawAlert=automation->mSawExpectedAlert, timedOut=automation->mTimedOut; [automation release];
			if(choice==1) {
				AT_PORTABLE_TEST_ASSERT(context,result==ATMacMediaResult::Cancelled&&f.HasDiskAt(0,disk)&&f.Sim().GetDiskInterface(0).IsDirty());
				AT_PORTABLE_TEST_ASSERT(context,f.Sim().GetDiskInterface(0).GetDiskImage()==beforeAlert.get() && beforeAlert->ReadVirtualSector(3,preserved.data(),preserved.size())==preserved.size());
				AT_PORTABLE_TEST_ASSERT(context,std::all_of(preserved.begin(),preserved.end(),[](uint8 c) { return c==0xA9; }));
			}
			else AT_PORTABLE_TEST_ASSERT(context,result==ATMacMediaResult::Loaded&&!f.Sim().GetDiskInterface(0).IsDiskLoaded()&&f.HasCartAt(0,cart)&&f.Sim().GetCassette().IsLoaded());
			AT_PORTABLE_TEST_ASSERT(context,sawAlert&&!timedOut);
			if(choice==1) { f.Sim().UnloadAll(kMaskAll); AT_PORTABLE_TEST_ASSERT(context,f.Mount(disk,cart,tape)); f.DirtyDisk(); }
		}
	}
	return true;
}

bool ATTestAltirraBootStorageMacOpenReplacementDirtySlot(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(true,false); TempFile first(@"first.atr"),second(@"second.atr"),replacement(@"replacement.atr"),third(@"third.atr");
		AT_PORTABLE_TEST_ASSERT(context,CreateATR(first,0x21)&&CreateATR(second,0x31)&&CreateATR(replacement,0x41)&&CreateATR(third,0x51));
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->OpenFile(first.Wide().c_str(),false,false)==ATMacMediaResult::Loaded);
		ATImageLoadContext imageContext{}; imageContext.mLoadIndex=ATImageLoadContext::kLoadIndexNextFree;
		ATMediaLoadContext mediaContext{}; mediaContext.mOriginalPath=second.Wide().c_str(); mediaContext.mImageName=mediaContext.mOriginalPath; mediaContext.mWriteMode=kATMediaWriteMode_RO; mediaContext.mpImageLoadContext=&imageContext;
		AT_PORTABLE_TEST_ASSERT(context,f.Sim().Load(mediaContext)&&f.HasDiskAt(1,second));
		f.mApp->SetBootUnloadStorageMask(0); f.DirtyDisk(0);
		ATBootStorageAlertAutomation *automation=[[ATBootStorageAlertAutomation alloc] init]; automation->mApp=f.mApp; automation->mChoice=0; automation->mBoot=NO; ScheduleAlertAutomation(automation);
		const auto result=f.mApp->OpenFile(replacement.Wide().c_str(),false,false); const bool sawAlert=automation->mSawExpectedAlert, timedOut=automation->mTimedOut; [automation release];
		AT_PORTABLE_TEST_ASSERT(context,result==ATMacMediaResult::Loaded&&sawAlert&&!timedOut&&f.HasDiskAt(0,replacement)&&f.HasDiskAt(1,second));
		f.DirtyDisk(1);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->OpenFile(third.Wide().c_str(),false,false)==ATMacMediaResult::Loaded&&f.HasDiskAt(1,second));
	}
	return true;
}

bool ATTestAltirraBootStorageMacSnapshotAndProgramUnload(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(); TempFile disk(@"snapshot-disk.atr"),cart(@"snapshot-cart.car"),tape(@"snapshot-tape.cas"),state(@"with-media.atstate2"),program(@"replacement.xex");
		AT_PORTABLE_TEST_ASSERT(context,CreateATR(disk,0x39)&&CreateCAR(cart,0x49)&&CreateCAS(tape)&&CreateXEX(program,0x66)); AT_PORTABLE_TEST_ASSERT(context,f.Mount(disk,cart,tape));
		f.mApp->SaveSnapshot(state.Wide().c_str()); f.DirtyDisk(); f.mApp->SetBootUnloadStorageMask(kMaskAll);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->OpenFile(state.Wide().c_str(),false,true)==ATMacMediaResult::Loaded);
		// Existing save-state handling owns restoration; this test asserts only that the boot mask did not pre-unload it.
		f.Sim().UnloadAll(kMaskAll); AT_PORTABLE_TEST_ASSERT(context,f.Mount(disk,cart,tape));
		f.mApp->SetBootUnloadStorageMask(0);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->OpenFile(program.Wide().c_str(),false,false)==ATMacMediaResult::Loaded && f.Sim().GetProgramLoader());
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->OpenFile(disk.Wide().c_str(),false,true)==ATMacMediaResult::Loaded);
		AT_PORTABLE_TEST_ASSERT(context,!f.Sim().GetProgramLoader() && AllStorageMounted(f,disk,cart,tape));
		f.mApp->SetBootUnloadStorageMask(kMaskAll);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->OpenFile(program.Wide().c_str(),false,true)==ATMacMediaResult::Loaded);
		AT_PORTABLE_TEST_ASSERT(context,!f.Sim().GetDiskInterface(0).IsDiskLoaded()&&!f.Sim().IsCartridgeAttached(0)&&!f.Sim().GetCassette().IsLoaded());
	}
	return true;
}

bool ATTestAltirraBootStorageMacPreferencesAndEmbedding(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; NSUserDefaults *defaults=NSUserDefaults.standardUserDefaults; NSString *key=[NSString stringWithUTF8String:kPreferenceKey];
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetBootUnloadStorageMask()==kMaskAll); f.Create(true,true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetBootUnloadStorageMask()==kMaskAll); f.mApp->SetBootUnloadStorageMask(kMaskDisk|kMaskTape); f.mApp->Destroy(); f.Create(true,true);
		AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetBootUnloadStorageMask()==(kMaskDisk|kMaskTape));
		[defaults setInteger:5 forKey:key]; f.mApp->Destroy(); f.Create(false,false); AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetBootUnloadStorageMask()==kMaskAll);
		f.mApp->SetBootUnloadStorageMask(kMaskCart); f.mApp->Destroy(); AT_PORTABLE_TEST_ASSERT(context,[[defaults objectForKey:key] integerValue]==5);
		id malformed[]={@"5",@5.5,@(-1),@((unsigned long long)UINT32_MAX+1),@((double)NAN),@((double)INFINITY)};
		for(id value:malformed) { [defaults setObject:value forKey:key]; f.Create(true,true); AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetBootUnloadStorageMask()==kMaskAll); f.mApp->Destroy(); }
		[defaults setObject:@((unsigned long long)UINT32_MAX) forKey:key]; f.Create(true,true); AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetBootUnloadStorageMask()==kMaskAll); f.mApp->Destroy();
		[defaults setInteger:8 forKey:key]; f.Create(true,true); AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetBootUnloadStorageMask()==0); f.mApp->SetBootUnloadStorageMask(UINT32_MAX); AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetBootUnloadStorageMask()==kMaskAll);
	}
	return true;
}

bool ATTestAltirraBootStorageMacReentrantBusyAndDestroy(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(true); TempFile disk(@"reentrant.atr"),cart(@"reentrant.car"),tape(@"reentrant.cas"),program(@"reentrant.xex");
		AT_PORTABLE_TEST_ASSERT(context,CreateATR(disk,0xA0)&&CreateCAR(cart,0xB0)&&CreateCAS(tape)&&CreateXEX(program)); AT_PORTABLE_TEST_ASSERT(context,f.Mount(disk,cart,tape)); f.DirtyDisk(); f.mApp->SetBootUnloadStorageMask(kMaskDisk);
		ATBootStorageAlertAutomation *automation=[[ATBootStorageAlertAutomation alloc] init]; automation->mApp=f.mApp; automation->mChoice=1; automation->mBoot=YES; ScheduleAlertAutomation(automation);
		const auto result=f.mApp->OpenFile(program.Wide().c_str(),false,true);
		AT_PORTABLE_TEST_ASSERT(context,automation->mSawExpectedAlert&&!automation->mTimedOut&&automation->mDidNestedCalls&&automation->mNestedResult==ATMacMediaResult::Cancelled&&!automation->mQuickSaveResult&&!automation->mQuickLoadResult&&result==ATMacMediaResult::Cancelled&&f.HasDiskAt(0,disk)); [automation release];
		f.DirtyDisk(); automation=[[ATBootStorageAlertAutomation alloc] init]; automation->mApp=f.mApp; automation->mChoice=1; automation->mBoot=YES; automation->mDestroyApp=YES; ScheduleAlertAutomation(automation);
		const auto destroyedResult=f.mApp->OpenFile(program.Wide().c_str(),false,true);
		AT_PORTABLE_TEST_ASSERT(context,automation->mSawExpectedAlert&&!automation->mTimedOut&&destroyedResult==ATMacMediaResult::Cancelled&&!f.mApp->GetWindow().IsValid()); [automation release];
		f.Create(false,false); AT_PORTABLE_TEST_ASSERT(context,f.mApp->GetWindow().IsValid());
	}
	return true;
}
