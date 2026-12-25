// Derived from the original Windows misccvars.cpp. GPL v2 or later.
#include <paletteconfig.h>
#include <at/atcore/notifylist.h>
namespace {
ATNotifyList<const vdfunction<void()> *>& Handlers() {
	static ATNotifyList<const vdfunction<void()> *> handlers;
	return handlers;
}
void Changed() { Handlers().NotifyAll([](const auto *handler) { (*handler)(); }); }
}
ATConfigVarRGBColor g_ATCVDisplayMonoColorWhite("display.mono_color_white",0xffffff,Changed);
void ATAddPaletteConfigChangedHandler(const vdfunction<void()> *handler) { Handlers().AddUnique(handler); }
void ATRemovePaletteConfigChangedHandler(const vdfunction<void()> *handler) { Handlers().Remove(handler); }
