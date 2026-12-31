// Native enhanced-text presentation and input tests over the production machine.
#import <AppKit/AppKit.h>
#include <Carbon/Carbon.h>
#include <application_macos.h>
#include <at/atcore/ksyms.h>
#include <commands_macos.h>
#include <virtualscreen.h>
#include <at/attest/portabletest.h>
#include <vd2/system/error.h>
#include <vd2/system/registrymemory.h>
#include <cmath>
#include <cstdio>
#include <string>

namespace {
struct Fixture {
	IVDRegistryProvider *previous=VDGetRegistryProvider();
	VDStringA previousKey {VDRegistryAppKey::getDefaultKey()};
	VDRegistryProviderMemory registry;
	vdrefptr<ATMacApplication> app=ATCreateMacApplication();
	Fixture() { VDSetRegistryProvider(&registry); VDRegistryAppKey::setDefaultKey("NativeEnhancedTextTests"); }
	~Fixture() { if(app) app->Destroy(); VDRegistryAppKey::setDefaultKey(previousKey.c_str()); VDSetRegistryProvider(previous); }
	void Create() {
		ATMacApplicationOptions options; options.observeApplicationActivity=false;
		options.visible=false; options.runTimer=false; options.persistPreferences=false; options.muted=true; options.allowFilePanels=false;
		app->Create(options);
	}
	std::string Screen() const {
		auto& sim=app->GetSimulator(); std::string text;
		if(auto *terminal=sim.GetVirtualScreenHandler(); terminal && !terminal->IsPassThroughEnabled()) {
			uint32 width=0,height=0; const uint8 *screen=nullptr;
			terminal->GetScreen(width,height,screen);
			if(screen) for(uint32 i=0;i<width*height;++i) text.push_back(char(screen[i]&127));
			return text;
		}
		const uint16 base=sim.DebugReadWord(0x58);
		for(unsigned i=0;i<960;++i) { const uint8 c=sim.DebugReadByte(uint16(base+i))&127; text.push_back(char(c<64?c+32:c<96?c-64:c)); }
		return text;
	}
	bool Until(const vdfunction<bool()>& ready) {
		for(unsigned i=0;i<900;++i) { if(ready()) return true; app->Advance(1.0/60); CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.001,false); }
		return ready();
	}
	bool BootReady() {
		Create();
		return Until([&] { const auto s=Screen(); return s.find("Altirra 8K BASIC")!=std::string::npos && s.find("Ready")!=std::string::npos; });
	}
	bool WaitSoftwareInputReady() {
		const bool ready=Until([&] { auto *vs=app->GetSimulator().GetVirtualScreenHandler(); return vs && vs->IsReadyForInput() && !vs->IsRawInputActive(); });
		if(!ready) {
			auto& sim=app->GetSimulator(); auto *vs=sim.GetVirtualScreenHandler();
			std::fprintf(stderr,"Enhanced-text input timeout: PC=%04X tick=%llu ready=%u raw=%u pass=%u powered=%u running=%u BRKKEY=%02X editor=%04X screen=%04X\n",
				sim.GetCPU().GetPC(),(unsigned long long)sim.GetScheduler()->GetTick64(),vs && vs->IsReadyForInput(),vs && vs->IsRawInputActive(),vs && vs->IsPassThroughEnabled(),sim.IsPowered(),sim.IsRunning(),sim.DebugReadByte(0x11),uint16(sim.DebugReadWord(0xE404)+1),uint16(sim.DebugReadWord(0xE414)+1));
		}
		return ready;
	}
};

bool Contains(const std::u32string& text,const std::u32string& needle) {
	return text.find(needle)!=std::u32string::npos;
}

std::u32string CurrentInputRow(ATMacApplication& app) {
	auto *terminal=app.GetSimulator().GetVirtualScreenHandler();
	if(!terminal) return {};
	uint32 x=0,y=0,width=0,height=0; const uint8 *screen=nullptr;
	if(!terminal->GetCursorInfo(x,y)) return {};
	terminal->GetScreen(width,height,screen);
	const auto text=app.GetEnhancedTextUI().GetText();
	const size_t index=size_t(y)*(width+1)+x;
	if(x>=width || y>=height || index>=text.size()) return {};
	return text.substr(index,width-x);
}

bool HasRenderedContent(NSView *view) {
	if(!view || NSIsEmptyRect(view.bounds)) return false;
	[view displayIfNeeded];
	NSBitmapImageRep *rep=[view bitmapImageRepForCachingDisplayInRect:view.bounds];
	if(!rep) return false;
	[view cacheDisplayInRect:view.bounds toBitmapImageRep:rep];
	const NSInteger w=rep.pixelsWide, h=rep.pixelsHigh;
	if(w<8 || h<8) return false;
	NSColor *first=[[rep colorAtX:0 y:0] colorUsingColorSpace:NSColorSpace.deviceRGBColorSpace];
	if(!first) return false;
	NSUInteger different=0;
	for(NSInteger y=0;y<h;y+=2) for(NSInteger x=0;x<w;x+=2) {
		NSColor *c=[[rep colorAtX:x y:y] colorUsingColorSpace:NSColorSpace.deviceRGBColorSpace];
		if(c && (fabs(c.redComponent-first.redComponent)>0.08 || fabs(c.greenComponent-first.greenComponent)>0.08 || fabs(c.blueComponent-first.blueComponent)>0.08)) ++different;
		if(different>24) return true;
	}
	return false;
}

bool SaveRenderEvidence(NSView *view,NSString *filename) {
	if(!view || NSIsEmptyRect(view.bounds)) return false;
	[view displayIfNeeded];
	NSBitmapImageRep *rep=[view bitmapImageRepForCachingDisplayInRect:view.bounds];
	if(!rep) return false;
	[view cacheDisplayInRect:view.bounds toBitmapImageRep:rep];
	NSData *data=[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
	if(!data) return false;
	NSString *directory=[[[NSFileManager defaultManager] currentDirectoryPath] stringByAppendingPathComponent:@"out/macOS_arm64"];
	if(![[NSFileManager defaultManager] createDirectoryAtPath:directory withIntermediateDirectories:YES attributes:nil error:nil]) return false;
	NSString *path=[directory stringByAppendingPathComponent:filename];
	return [data writeToFile:path atomically:YES];
}
}

bool ATTestAltirraEnhancedTextMacHardwarePresentation(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.BootReady());
		auto& enhanced=f.app->GetEnhancedTextUI();
		ATExecuteMacUICommand(*f.app,"Video.EnhancedTextHardware",true);
		AT_PORTABLE_TEST_ASSERT(context,f.app->GetEnhancedTextMode()==kATUIEnhancedTextMode_Hardware && enhanced.GetMode()==kATUIEnhancedTextMode_Hardware);
		const auto text=enhanced.GetText();
		AT_PORTABLE_TEST_ASSERT(context,Contains(text,U"Altirra 8K BASIC") && Contains(text,U"Ready"));
		NSView *view=reinterpret_cast<NSView *>(enhanced.GetView());
		AT_PORTABLE_TEST_ASSERT(context,view && view.superview && !view.hidden && HasRenderedContent(view));
		AT_PORTABLE_TEST_ASSERT(context,SaveRenderEvidence(view,@"enhanced-text-hardware.png"));
		ATExecuteMacUICommand(*f.app,"Video.EnhancedTextOff",true);
		AT_PORTABLE_TEST_ASSERT(context,enhanced.GetMode()==kATUIEnhancedTextMode_None && view.hidden);
	}
	return true;
}

bool ATTestAltirraEnhancedTextMacSoftwareCIO(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.BootReady());
		ATExecuteMacUICommand(*f.app,"Video.EnhancedTextSoftware",true);
		AT_PORTABLE_TEST_ASSERT(context,f.app->GetEnhancedTextMode()==kATUIEnhancedTextMode_Software);
		AT_PORTABLE_TEST_ASSERT(context,f.WaitSoftwareInputReady());
		f.app->TypeText(U"PRINT 2+2\r");
		AT_PORTABLE_TEST_ASSERT(context,f.Until([&] {
			const auto s=f.Screen(); const auto cmd=s.find("PRINT 2+2");
			return cmd!=std::string::npos && s.find('4',cmd+9)!=std::string::npos && s.find("Ready",cmd+9)!=std::string::npos;
		}));
		const auto terminal=f.app->GetEnhancedTextUI().GetText();
		AT_PORTABLE_TEST_ASSERT(context,Contains(terminal,U"PRINT 2+2") && Contains(terminal,U"4"));
		NSView *view=reinterpret_cast<NSView *>(f.app->GetEnhancedTextUI().GetView());
		AT_PORTABLE_TEST_ASSERT(context,HasRenderedContent(view));
		AT_PORTABLE_TEST_ASSERT(context,SaveRenderEvidence(view,@"enhanced-text-software.png"));
	}
	return true;
}

bool ATTestAltirraEnhancedTextMacModeTransitions(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; f.Create(); auto& enhanced=f.app->GetEnhancedTextUI();
		AT_PORTABLE_TEST_ASSERT(context,f.app->GetEnhancedTextMode()==kATUIEnhancedTextMode_None);
		struct Step { const char *command; ATUIEnhancedTextMode mode; };
		const Step steps[]={{"Video.EnhancedTextHardware",kATUIEnhancedTextMode_Hardware},
			{"Video.EnhancedTextSoftware",kATUIEnhancedTextMode_Software},
			{"Video.EnhancedTextOff",kATUIEnhancedTextMode_None}};
		for(const auto& step:steps) {
			ATExecuteMacUICommand(*f.app,step.command,true);
			AT_PORTABLE_TEST_ASSERT(context,enhanced.GetMode()==step.mode && f.app->GetEnhancedTextMode()==step.mode);
			AT_PORTABLE_TEST_ASSERT(context,(f.app->GetSimulator().GetVirtualScreenHandler()!=nullptr)==(step.mode==kATUIEnhancedTextMode_Software));
		}
		bool rejected=false;
		try { ATExecuteMacUICommand(*f.app,"Video.EnhancedTextSoftware unexpected",true); }
		catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && enhanced.GetMode()==kATUIEnhancedTextMode_None);
		rejected=false;
		try { f.app->SetEnhancedTextMode((ATUIEnhancedTextMode)kATUIEnhancedTextModeCount); }
		catch(const MyError&) { rejected=true; }
		AT_PORTABLE_TEST_ASSERT(context,rejected && enhanced.GetMode()==kATUIEnhancedTextMode_None);
	}
	return true;
}

bool ATTestAltirraEnhancedTextMacSoftwareRoutingAndPaste(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.BootReady());
		ATExecuteMacUICommand(*f.app,"Video.EnhancedTextSoftware",true);
		AT_PORTABLE_TEST_ASSERT(context,f.WaitSoftwareInputReady());
		f.app->GetEnhancedTextUI().Paste(U"PRINT 2+2\r\nPRINT 5+6\n\r");
		AT_PORTABLE_TEST_ASSERT(context,f.Until([&] {
			const auto s=f.Screen(); const auto second=s.find("PRINT 5+6");
			return s.find("PRINT 2+2")!=std::string::npos && s.find('4')!=std::string::npos && second!=std::string::npos && s.find("11",second+9)!=std::string::npos;
		}));
		AT_PORTABLE_TEST_ASSERT(context,f.WaitSoftwareInputReady());
		const auto afterPaste=f.app->GetEnhancedTextUI().GetText();
		AT_PORTABLE_TEST_ASSERT(context,Contains(afterPaste,U"PRINT 2+2") && Contains(afterPaste,U"4"));
		auto& sim=f.app->GetSimulator(); auto& enhanced=f.app->GetEnhancedTextUI();
		auto *terminal=sim.GetVirtualScreenHandler();
		const uint16 displayList=sim.DebugReadWord(ATKernelSymbols::SDLSTL);
		const uint8 previous=sim.DebugReadByte(0x5003);
		sim.GetCPUMemory().CPUWriteByte(0x5003,0);
		sim.GetCPUMemory().CPUWriteByte(ATKernelSymbols::SDLSTL,0);
		sim.GetCPUMemory().CPUWriteByte(ATKernelSymbols::SDLSTH,0x50);
		enhanced.Refresh();
		NSView *surface=reinterpret_cast<NSView *>(enhanced.GetView());
		AT_PORTABLE_TEST_ASSERT(context,terminal->IsPassThroughEnabled() && surface.hidden);
		sim.GetCPUMemory().CPUWriteByte(ATKernelSymbols::SDLSTL,uint8(displayList));
		sim.GetCPUMemory().CPUWriteByte(ATKernelSymbols::SDLSTH,uint8(displayList>>8));
		sim.GetCPUMemory().CPUWriteByte(0x5003,previous);
		enhanced.Refresh();
		AT_PORTABLE_TEST_ASSERT(context,!terminal->IsPassThroughEnabled() && !surface.hidden);
		ATExecuteMacUICommand(*f.app,"Video.EnhancedTextOff",true);
		const auto before=f.Screen();
		f.app->TypeText(U"PRINT 3+4\r");
		const bool returned=f.Until([&] { const auto s=f.Screen(); return s!=before && s.find("PRINT 3+4")!=std::string::npos && s.find('7')!=std::string::npos; });
		if(!returned) std::fprintf(stderr,"After returning to GTIA: PC=%04X running=%u screen=[%s]\n",f.app->GetSimulator().GetCPU().GetPC(),f.app->GetSimulator().IsRunning(),f.Screen().c_str());
		AT_PORTABLE_TEST_ASSERT(context,returned);
	}
	return true;
}

bool ATTestAltirraEnhancedTextMacNativeInputEvents(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.BootReady());
		ATExecuteMacUICommand(*f.app,"Video.EnhancedTextSoftware",true);
		AT_PORTABLE_TEST_ASSERT(context,f.WaitSoftwareInputReady());
		for(char c : std::string("PRINT 2+3X")) {
			ATNativeInputEvent event; event.mType=ATNativeInputType::Text; event.mCodePoint=uint32(c);
			AT_PORTABLE_TEST_ASSERT(context,f.app->HandleInput(event));
		}
		const auto press=[&](uint32 code) { ATNativeInputEvent key; key.mType=ATNativeInputType::KeyDown; key.mNativeKeyCode=code; return f.app->HandleInput(key); };
		AT_PORTABLE_TEST_ASSERT(context,press(kVK_Delete) && press(kVK_LeftArrow) && press(kVK_ForwardDelete));
		ATNativeInputEvent correction; correction.mType=ATNativeInputType::Text; correction.mCodePoint='2';
		AT_PORTABLE_TEST_ASSERT(context,f.app->HandleInput(correction));
		AT_PORTABLE_TEST_ASSERT(context,CurrentInputRow(*f.app).starts_with(U"PRINT 2+2"));
		ATNativeInputEvent enter; enter.mType=ATNativeInputType::KeyDown; enter.mNativeKeyCode=kVK_Return;
		AT_PORTABLE_TEST_ASSERT(context,f.app->HandleInput(enter));
		AT_PORTABLE_TEST_ASSERT(context,f.Until([&] { const auto s=f.Screen(); return s.find("PRINT 2+2")!=std::string::npos && s.find('4')!=std::string::npos && s.find("Ready")!=std::string::npos; }));
		AT_PORTABLE_TEST_ASSERT(context,Contains(f.app->GetEnhancedTextUI().GetText(),U"PRINT 2+2") && Contains(f.app->GetEnhancedTextUI().GetText(),U"4"));
		AT_PORTABLE_TEST_ASSERT(context,f.WaitSoftwareInputReady());
		AT_PORTABLE_TEST_ASSERT(context,press(kVK_UpArrow) && CurrentInputRow(*f.app).starts_with(U"PRINT 2+2"));
		AT_PORTABLE_TEST_ASSERT(context,press(kVK_DownArrow) && !CurrentInputRow(*f.app).starts_with(U"PRINT 2+2"));
	}
	return true;
}

bool ATTestAltirraEnhancedTextMacResizeAndLifecycle(ATPortableTestContext& context) {
	@autoreleasepool {
		Fixture f; AT_PORTABLE_TEST_ASSERT(context,f.BootReady());
		ATExecuteMacUICommand(*f.app,"Video.EnhancedTextHardware",true);
		auto& enhanced=f.app->GetEnhancedTextUI();
		NSView *view=reinterpret_cast<NSView *>(enhanced.GetView());
		AT_PORTABLE_TEST_ASSERT(context,view && view.superview);
		const NSSize initial=view.bounds.size;
		enhanced.SetFrame(vdrect32(0,0,(sint32)initial.width+96,(sint32)initial.height+64));
		[view setNeedsDisplay:YES]; [view displayIfNeeded];
		AT_PORTABLE_TEST_ASSERT(context,view.bounds.size.width==initial.width+96 && view.bounds.size.height==initial.height+64);
		AT_PORTABLE_TEST_ASSERT(context,HasRenderedContent(view));
		f.app->Destroy();
		f.Create();
		AT_PORTABLE_TEST_ASSERT(context,f.app->GetEnhancedTextMode()==kATUIEnhancedTextMode_None);
		AT_PORTABLE_TEST_ASSERT(context,f.app->GetEnhancedTextUI().GetMode()==kATUIEnhancedTextMode_None);
		ATExecuteMacUICommand(*f.app,"Video.EnhancedTextSoftware",true);
		AT_PORTABLE_TEST_ASSERT(context,f.app->GetEnhancedTextMode()==kATUIEnhancedTextMode_Software);
	}
	return true;
}
