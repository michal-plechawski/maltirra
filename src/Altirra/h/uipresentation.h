#ifndef f_AT_UIPRESENTATION_H
#define f_AT_UIPRESENTATION_H
#include <uirender.h>
#include <vd2/system/VDString.h>
VDStringW ATUIFormatWatchValue(uint32 value,IATUIRenderer::WatchFormat format);
VDStringW ATUIFormatPendingHeldInput(bool holdMode,int key,uint8 buttons);
VDStringW ATUIFormatFPS(float fps);
VDStringW ATUIFormatTraceSize(sint64 bytes);
#endif
