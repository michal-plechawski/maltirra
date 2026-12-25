// Presentation rules shared with the original Windows HUD. GPL v2 or later.
#include <uipresentation.h>
#include <keyboardmap.h>
#include <cmath>

VDStringW ATUIFormatWatchValue(uint32 value,IATUIRenderer::WatchFormat format) {
	VDStringW text;
	switch(format) {
		case IATUIRenderer::WatchFormat::None: break;
		case IATUIRenderer::WatchFormat::Dec: text.sprintf(L"%d",sint32(value)); break;
		case IATUIRenderer::WatchFormat::Hex8: text.sprintf(L"%02X",value); break;
		case IATUIRenderer::WatchFormat::Hex16: text.sprintf(L"%04X",value); break;
		case IATUIRenderer::WatchFormat::Hex32: text.sprintf(L"%08X",value); break;
	}
	return text;
}
VDStringW ATUIFormatPendingHeldInput(bool holdMode,int key,uint8 buttons) {
	VDStringW text;
	if(holdMode) text=L"Press keys to hold on next reset: ";
	if(buttons&1) text+=L"Start+";
	if(buttons&2) text+=L"Select+";
	if(buttons&4) text+=L"Option+";
	if(key>=0) {
		if(const wchar_t *name=ATUIGetNameForKeyCode(uint32(key))) text+=name;
		else text.append_sprintf(L"[$%02X]",unsigned(key));
	}
	if(!text.empty() && text.back()==L'+') text.pop_back();
	return text;
}
VDStringW ATUIFormatFPS(float fps) {
	VDStringW text;
	if(std::isfinite(fps) && fps>=0) text.sprintf(L"%.3f fps",fps);
	return text;
}
VDStringW ATUIFormatTraceSize(sint64 bytes) {
	VDStringW text;
	if(bytes>=0) text.sprintf(L"Tracing %.1fM",double(bytes)/1048576.0);
	return text;
}
