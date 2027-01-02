// Application adapter for the native, reusable keyboard shortcut editor.
#import <AppKit/AppKit.h>
#include <application_macos.h>
#include <keyboardshortcutseditor_macos.h>
#include <uicommandcatalog.h>
#include <at/atnativeui/acceleditdialog.h>

bool ATCanShowMacKeyboardShortcutsDialog(ATMacApplication& application) {
	if(!application.GetWindow().IsValid() || !application.AreFilePanelsAllowed() || NSApp.modalWindow) return false;
	NSWindow *parent=reinterpret_cast<NSWindow *>(application.GetWindow().GetWindowHandle());
	return parent && parent.visible;
}

bool ATUIShowMacKeyboardShortcutsDialog(ATMacApplication& application,const char *preSelectedCommand) {
	if(!ATCanShowMacKeyboardShortcutsDialog(application)) return false;
	vdrefptr<ATMacApplication> pin(&application);
	auto accelerators=application.GetKeyboardAccelerators();
	vdfastvector<VDAccelToCommandEntry> commands;
	const auto names=ATGetUICommandNames();
	commands.reserve(names.size());
	for(const char *name:names) commands.push_back(VDAccelToCommandEntry{0,name});
	static const wchar_t *const contexts[]={L"Global",L"Display",L"Debugger"};
	static_assert(sizeof contexts/sizeof contexts[0]==kATUIAccelContextCount);
	if(!ATUIShowDialogEditAccelerators(application.GetWindow().GetWindowHandle(),commands.data(),
		static_cast<uint32>(commands.size()),accelerators.GetTables(),accelerators.GetDefaultTables(),
		kATUIAccelContextCount,contexts,preSelectedCommand)) return false;
	if(!ATCanShowMacKeyboardShortcutsDialog(application)) return false;
	return application.SetKeyboardAccelerators(accelerators);
}
