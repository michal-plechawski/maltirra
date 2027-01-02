#ifndef f_AT_KEYBOARDSHORTCUTSEDITOR_MACOS_H
#define f_AT_KEYBOARDSHORTCUTSEDITOR_MACOS_H

class ATMacApplication;

bool ATCanShowMacKeyboardShortcutsDialog(ATMacApplication& application);
bool ATUIShowMacKeyboardShortcutsDialog(ATMacApplication& application,const char *preSelectedCommand=nullptr);

#endif
