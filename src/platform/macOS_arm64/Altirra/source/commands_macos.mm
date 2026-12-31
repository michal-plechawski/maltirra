#import <AppKit/AppKit.h>
#include <commands_macos.h>
#include <application_macos.h>
#include <uiresetflags.h>
#include <constants.h>
#include <uitypes.h>
#include <vd2/system/error.h>
#include <vd2/system/strutil.h>
#include <vd2/system/file.h>
#include <at/atio/image.h>
#include <cctype>
#include <string>

namespace {
struct ParsedCommand {
	std::string name;
	std::string argument;
	bool hasArgument = false;
};

ParsedCommand Parse(const char *text) {
	if (!text) throw MyError("UI command is null");
	ParsedCommand result;
	while (*text && std::isspace((unsigned char)*text)) ++text;
	while (*text && !std::isspace((unsigned char)*text)) result.name.push_back(*text++);
	while (*text && std::isspace((unsigned char)*text)) ++text;
	if (!*text) return result;
	result.hasArgument = true;
	if (*text == '"' || *text == '\'') {
		const char quote = *text++;
		while (*text && *text != quote) result.argument.push_back(*text++);
		if (*text != quote) throw MyError("Unterminated quoted argument for UI command '%s'", result.name.c_str());
		++text;
		while (*text && std::isspace((unsigned char)*text)) ++text;
		if (*text) throw MyError("UI command '%s' accepts one path argument", result.name.c_str());
	} else {
		while (*text && !std::isspace((unsigned char)*text)) result.argument.push_back(*text++);
		while (*text && std::isspace((unsigned char)*text)) ++text;
		if (*text) throw MyError("UI command '%s' accepts one path argument", result.name.c_str());
	}
	if (result.argument.empty()) throw MyError("UI command '%s' requires a path", result.name.c_str());
	return result;
}

void RequireNoArgument(const ParsedCommand& command) {
	if (command.hasArgument) throw MyError("UI command '%s' does not accept arguments", command.name.c_str());
}

VDStringW SelectPath(ATMacApplication& app,const ParsedCommand& command,bool save) {
	if(command.hasArgument) return VDTextU8ToW(command.argument.c_str(),(int)command.argument.size());
	if(!app.AreFilePanelsAllowed()) throw MyError("UI command '%s' requires a file path.",command.name.c_str());
	NSSavePanel *panel=save ? NSSavePanel.savePanel : NSOpenPanel.openPanel;
	panel.title=save ? @"Save State" : command.name=="Cart.AttachSecond" ? @"Attach Secondary Cartridge" : command.name=="Cart.Attach" ? @"Attach Cartridge" : @"Open Image or State";
	if(save) panel.nameFieldStringValue=@"Altirra.atstate2";
	if([panel runModal]!=NSModalResponseOK) return {};
	const char *path=panel.URL.path.fileSystemRepresentation;
	return VDTextU8ToW(path,-1);
}

void OpenPath(ATMacApplication& app,const ParsedCommand& command,bool boot) {
	const VDStringW path=SelectPath(app,command,false);
	if(path.empty()) return;
	if(command.name=="File.LoadState") {
		// Modern save states are ZIP containers; inspect the decoded image.
		const auto image=ATImageLoadFromFile(path.c_str(),nullptr);
		if(!image || (image->GetImageType()!=kATImageType_SaveState && image->GetImageType()!=kATImageType_SaveState2))
			throw MyError("The selected file is not an emulator save state.");
	}
	const auto result=app.OpenFile(path.c_str(),false,boot);
	if(result==ATMacMediaResult::Loaded || result==ATMacMediaResult::Cancelled) return;
	if(!app.AreFilePanelsAllowed()) throw MyError("UI command '%s' requires a machine configuration change.",command.name.c_str());
	NSAlert *question=[[[NSAlert alloc] init] autorelease];
	question.messageText=@"Change machine configuration?";
	question.informativeText=result==ATMacMediaResult::NeedsBasicDisabled ? @"Disable BASIC and restart to load this image?" : result==ATMacMediaResult::Needs5200 ? @"Switch to an Atari 5200 and restart to load this image?" : @"Switch to an Atari 800XL and restart to load this image?";
	[question addButtonWithTitle:@"Load and restart"]; [question addButtonWithTitle:@"Cancel"];
	if([question runModal]==NSAlertFirstButtonReturn) app.OpenFile(path.c_str(),true,boot);
}
}

void ATExecuteMacUICommand(ATMacApplication& app, const char *commandText, bool quiet) {
	(void)quiet;
	const ParsedCommand command = Parse(commandText);
	if (command.name.empty()) throw MyError("UI command is empty");

	if (command.name == "Options.ToggleAutoResetCartridge") { RequireNoArgument(command); app.SetResetFlags(app.GetResetFlags() ^ kATUIResetFlag_CartridgeChange); return; }
	if (command.name == "Options.ToggleAutoResetBasic") { RequireNoArgument(command); app.SetResetFlags(app.GetResetFlags() ^ kATUIResetFlag_BasicChange); return; }
	if (command.name == "Options.ToggleAutoResetVideoStandard") { RequireNoArgument(command); app.SetResetFlags(app.GetResetFlags() ^ kATUIResetFlag_VideoStandardChange); return; }
	if (command.name == "Options.ToggleBootUnloadCartridges") { RequireNoArgument(command); app.SetBootUnloadStorageMask(app.GetBootUnloadStorageMask() ^ kATStorageTypeMask_Cartridge); return; }
	if (command.name == "Options.ToggleBootUnloadDisks") { RequireNoArgument(command); app.SetBootUnloadStorageMask(app.GetBootUnloadStorageMask() ^ kATStorageTypeMask_Disk); return; }
	if (command.name == "Options.ToggleBootUnloadTapes") { RequireNoArgument(command); app.SetBootUnloadStorageMask(app.GetBootUnloadStorageMask() ^ kATStorageTypeMask_Tape); return; }
	if (command.name == "System.TogglePause") { RequireNoArgument(command); app.Pause(app.GetSimulator().IsRunning()); return; }
	if (command.name == "System.PowerOnDelayAuto") { RequireNoArgument(command); app.SetPowerOnDelay(-1); return; }
	if (command.name == "System.PowerOnDelayNone") { RequireNoArgument(command); app.SetPowerOnDelay(0); return; }
	if (command.name == "System.PowerOnDelay1s") { RequireNoArgument(command); app.SetPowerOnDelay(10); return; }
	if (command.name == "System.PowerOnDelay2s") { RequireNoArgument(command); app.SetPowerOnDelay(20); return; }
	if (command.name == "System.PowerOnDelay3s") { RequireNoArgument(command); app.SetPowerOnDelay(30); return; }
	if (command.name == "System.TogglePauseWhenInactive") { RequireNoArgument(command); app.SetPauseWhenInactiveEnabled(!app.IsPauseWhenInactiveEnabled()); return; }
	if (command.name == "System.ToggleWarpSpeed") { RequireNoArgument(command); app.SetTurboEnabled(!app.IsTurboEnabled()); return; }
	if (command.name == "System.PulseWarpOn") { RequireNoArgument(command); app.SetTurboPulse(true); return; }
	if (command.name == "System.PulseWarpOff") { RequireNoArgument(command); app.SetTurboPulse(false); return; }
	if (command.name == "System.ToggleSlowMotion") { RequireNoArgument(command); app.SetSlowMotionEnabled(!app.IsSlowMotionEnabled()); return; }
	if (command.name == "System.FrameRateModeHardware") { RequireNoArgument(command); app.SetFrameRateMode(kATFrameRateMode_Hardware); return; }
	if (command.name == "System.FrameRateModeBroadcast") { RequireNoArgument(command); app.SetFrameRateMode(kATFrameRateMode_Broadcast); return; }
	if (command.name == "System.FrameRateModeIntegral") { RequireNoArgument(command); app.SetFrameRateMode(kATFrameRateMode_Integral); return; }
	if (command.name == "System.WarmReset") { RequireNoArgument(command); app.Reset(false); return; }
	if (command.name == "System.ColdReset") { RequireNoArgument(command); app.Reset(true); return; }
	if (command.name == "System.ColdResetComputerOnly") { RequireNoArgument(command); app.GetSimulator().ColdResetComputerOnly(); app.Pause(false); return; }
	if (command.name == "System.ToggleBASIC") { RequireNoArgument(command); app.RequestBASIC(!app.GetSimulator().IsBASICEnabled()); return; }
	if (command.name == "Video.EnhancedTextOff") { RequireNoArgument(command); app.SetEnhancedTextMode(kATUIEnhancedTextMode_None); return; }
	if (command.name == "Video.EnhancedTextHardware") { RequireNoArgument(command); app.SetEnhancedTextMode(kATUIEnhancedTextMode_Hardware); return; }
	if (command.name == "Video.EnhancedTextSoftware") { RequireNoArgument(command); app.SetEnhancedTextMode(kATUIEnhancedTextMode_Software); return; }
	if (command.name == "Video.StandardNTSC") { RequireNoArgument(command); app.RequestVideoStandard(kATVideoStandard_NTSC); return; }
	if (command.name == "Video.StandardPAL") { RequireNoArgument(command); app.RequestVideoStandard(kATVideoStandard_PAL); return; }
	if (command.name == "Video.StandardNTSC50") { RequireNoArgument(command); app.RequestVideoStandard(kATVideoStandard_NTSC50); return; }
	if (command.name == "Video.StandardPAL60") { RequireNoArgument(command); app.RequestVideoStandard(kATVideoStandard_PAL60); return; }
	if (command.name == "Video.ToggleStandardNTSCPAL") { RequireNoArgument(command); app.RequestVideoStandard(app.GetSimulator().GetVideoStandard()==kATVideoStandard_NTSC ? kATVideoStandard_PAL : kATVideoStandard_NTSC); return; }
	if (command.name == "Debug.ToggleDebugger") { RequireNoArgument(command); if(app.GetDebuggerUI().IsVisible()) app.GetDebuggerUI().Hide(); else app.ShowDebugger(); return; }
	if (command.name == "Audio.ToggleMonitor") { RequireNoArgument(command); auto& sim = app.GetSimulator(); sim.SetAudioMonitorEnabled(!sim.IsAudioMonitorEnabled()); return; }
	if (command.name == "Cart.Attach" || command.name == "Cart.AttachSecond") {
		const bool secondary=command.name=="Cart.AttachSecond";
		ParsedCommand pathCommand=command; pathCommand.name=secondary ? "Cart.AttachSecond" : "Cart.Attach";
		const VDStringW path=SelectPath(app,pathCommand,false);
		if(path.empty()) return;
		ATMacMediaResult result=app.AttachCartridge(path.c_str(),secondary,false);
		if(result==ATMacMediaResult::Loaded || result==ATMacMediaResult::Cancelled) return;
		if(!app.AreFilePanelsAllowed()) throw MyError("UI command '%s' requires a machine configuration change.",command.name.c_str());
		NSAlert *question=[[[NSAlert alloc] init] autorelease];
		question.messageText=@"Change machine configuration?";
		question.informativeText=result==ATMacMediaResult::NeedsBasicDisabled ? @"Disable BASIC and restart to attach this cartridge?" : result==ATMacMediaResult::Needs5200 ? @"Switch to an Atari 5200 and restart to attach this cartridge?" : @"Switch to an Atari 800XL and restart to attach this cartridge?";
		[question addButtonWithTitle:@"Attach and restart"]; [question addButtonWithTitle:@"Cancel"];
		if([question runModal]==NSAlertFirstButtonReturn) app.AttachCartridge(path.c_str(),secondary,true);
		return;
	}
	if (command.name == "Cart.Detach" || command.name == "Cart.DetachSecond") { RequireNoArgument(command); app.DetachCartridge(command.name=="Cart.DetachSecond"); return; }
	if (command.name == "File.OpenImage" || command.name == "File.LoadState") { OpenPath(app,command,false); return; }
	if (command.name == "File.BootImage") { OpenPath(app,command,true); return; }
	if (command.name == "File.SaveState") { const auto path=SelectPath(app,command,true); if(!path.empty()) app.SaveSnapshot(path.c_str()); return; }
	if (command.name == "File.QuickLoadState") { RequireNoArgument(command); app.QuickLoadState(); return; }
	if (command.name == "File.QuickSaveState") { RequireNoArgument(command); app.QuickSaveState(); return; }
	throw MyError("Unknown UI command '%s'", command.name.c_str());
}
