// Native Windows B: request prompt and launch. GPL v2 or later.
#include <stdafx.h>
#include <at/atnativeui/genericdialog.h>
#include <browser.h>
#include <oshelper.h>
#include <uiaccessors.h>

bool ATBrowserRequestOpenURL(const char *url, const char *authority) {
	VDStringW message;
	message.sprintf(L"The running program would like to open the website:\n\n\t%hs", authority);
	ATUIGenericDialogOptions opts {};
	opts.mhParent = ATUIGetMainWindow();
	opts.mpMessage = message.c_str();
	opts.mpTitle = L"Browser request";
	opts.mpIgnoreTag = "browser";
	opts.mIconType = kATUIGenericIconType_Info;
	opts.mResultMask = kATUIGenericResultMask_AllowDeny;
	opts.mValidIgnoreMask = kATUIGenericResultMask_Allow;
	if (ATUIShowGenericDialog(opts) != kATUIGenericResult_Allow) return false;
	ATLaunchURL(VDTextAToW(url).c_str());
	return true;
}
