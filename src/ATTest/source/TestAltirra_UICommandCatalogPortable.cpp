#include <at/attest/portabletest.h>
#include <uicommandcatalog.h>
#include <algorithm>
#include <cctype>
#include <cstring>

namespace {

int CompareCaseInsensitive(const char *a, const char *b) {
	for(;; ++a, ++b) {
		const unsigned char ca = static_cast<unsigned char>(*a);
		const unsigned char cb = static_cast<unsigned char>(*b);
		const int la = std::tolower(ca);
		const int lb = std::tolower(cb);
		if (la != lb || !ca || !cb)
			return la - lb;
	}
}

bool ContainsCommand(std::span<const char *const> names, const char *target) {
	return std::find_if(names.begin(), names.end(), [target](const char *name) { return !std::strcmp(name, target); }) != names.end();
}

}

bool ATTestAltirraUICommandCatalogSortedUniqueAndStable(ATPortableTestContext& context) {
	const auto names = ATGetUICommandNames();
	const auto namesAgain = ATGetUICommandNames();
	AT_PORTABLE_TEST_ASSERT(context, names.size() == 502);
	AT_PORTABLE_TEST_ASSERT(context, names.data() == namesAgain.data());
	for(size_t i = 0; i < names.size(); ++i) {
		AT_PORTABLE_TEST_ASSERT(context, names[i] && *names[i]);
		AT_PORTABLE_TEST_ASSERT(context, std::strchr(names[i], '.') != nullptr);
		if (i)
			AT_PORTABLE_TEST_ASSERT(context, CompareCaseInsensitive(names[i - 1], names[i]) < 0);
	}
	return true;
}

bool ATTestAltirraUICommandCatalogContainsEveryDefaultAcceleratorCommand(ATPortableTestContext& context) {
	const auto names = ATGetUICommandNames();
	const char *const defaultAcceleratorCommands[] = {
		"Cheat.CheatDialog", "File.BootImage", "File.OpenImage", "Debug.OpenSourceFile", "Disk.DrivesDialog",
		"Pane.Display", "Pane.Console", "Pane.Registers", "Pane.Disassembly", "Pane.CallStack", "Pane.History",
		"Pane.Memory1", "Pane.PrinterOutput", "Pane.ProfileView", "System.Configure", "Debug.RunStop",
		"Debug.StepInto", "Debug.StepOver", "Debug.StepOut", "Debug.Break", "System.PulseWarpOn",
		"System.PulseWarpOff", "Input.CycleQuickMaps", "Console.HoldKeys", "System.WarmReset", "System.ColdReset",
		"Video.ToggleStandardNTSCPAL", "View.NextANTICVisMode", "View.NextGTIAVisMode", "System.TogglePause",
		"Input.CaptureMouse", "View.ToggleFullScreen", "System.ToggleSlowMotion", "Audio.ToggleChannel1",
		"Audio.ToggleChannel2", "Audio.ToggleChannel3", "Audio.ToggleChannel4", "Edit.PasteText", "Edit.SaveFrame",
		"Edit.CopyText", "Edit.CopyFrame", "Edit.SelectAll", "Edit.Deselect", "Debug.Run", "Debug.ToggleBreakpoint",
		"Debug.NewBreakpoint"
	};
	AT_PORTABLE_TEST_ASSERT(context, sizeof defaultAcceleratorCommands / sizeof defaultAcceleratorCommands[0] == 46);
	for(const char *command : defaultAcceleratorCommands)
		AT_PORTABLE_TEST_ASSERT(context, ContainsCommand(names, command));
	return true;
}

bool ATTestAltirraUICommandCatalogIncludesRegisteredAndHiddenCommands(ATPortableTestContext& context) {
	const auto names = ATGetUICommandNames();
	const char *const expected[] = {
		"System.ToggleProgramLaunchDelayRandomization",
		"System.ProgramLoadModeDefault",
		"System.ProgramLoadModeDeferred",
		"System.ProgramLoadModeDiskBoot",
		"System.ProgramLoadModeType3Poll",
		"Cart.AttachTheCart128MB",
		"Input.ToggleImmediateLightPenUpdate",
		"View.ToggleAutoHideMenu",
		"Options.SetFileAssocForAll",
		"Debug.PostStartSymbolLoadEnabled",
		"Cassette.TurboDecoderPeakHiLo"
	};
	for(const char *command : expected)
		AT_PORTABLE_TEST_ASSERT(context, ContainsCommand(names, command));
	return true;
}

bool ATTestAltirraUICommandCatalogContainsAllNamespaces(ATPortableTestContext& context) {
	const auto names = ATGetUICommandNames();
	const char *const expected[] = {
		"Audio.ToggleStereoAsMono", "Cart.Attach", "Cassette.Load", "Cheat.CheatDialog", "Console.HoldKeys",
		"Debug.Run", "Devices.ToggleSIOPatch", "Disk.Attach1", "Edit.CopyText", "File.OpenImage", "Help.About",
		"Input.KeyboardLayoutNatural", "Options.UseDarkTheme", "Pane.Display", "Record.Audio", "System.Configure",
		"Tools.KeyboardShortcutsDialog", "Video.StandardNTSC", "View.ToggleFullScreen", "Window.Close"
	};
	for(const char *command : expected)
		AT_PORTABLE_TEST_ASSERT(context, ContainsCommand(names, command));
	return true;
}
