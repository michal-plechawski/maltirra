// Shared palette configuration; notifications run on the emulation/UI thread.
#ifndef f_AT_PALETTECONFIG_H
#define f_AT_PALETTECONFIG_H
#include <at/atcore/configvar.h>
#include <vd2/system/function.h>
extern ATConfigVarRGBColor g_ATCVDisplayMonoColorWhite;
void ATAddPaletteConfigChangedHandler(const vdfunction<void()> *handler);
void ATRemovePaletteConfigChangedHandler(const vdfunction<void()> *handler);
#endif
