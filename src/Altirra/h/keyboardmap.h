// Shared Unicode/scancode mappings used by the native hosts.
#ifndef f_AT_KEYBOARDMAP_H
#define f_AT_KEYBOARDMAP_H
#include <span>
#include <vd2/system/vdtypes.h>
struct ATUICharacterKeyMapping { uint8 character, scanCode; };
std::span<const ATUICharacterKeyMapping> ATUIGetDefaultCharacterMappings();
bool ATUIGetDefaultScanCodeForCharacter(uint32 character, uint8& scanCode);
bool ATUIGetTextScanCode(uint32 character, bool control, uint8& scanCode);
const wchar_t *ATUIGetNameForKeyCode(uint32 scanCode);
enum ATUIKeyScanCode : uint32 {
	kATUIKeyScanCodeFirst = 0x100,
	kATUIKeyScanCode_Start = 0x100,
	kATUIKeyScanCode_Select = 0x101,
	kATUIKeyScanCode_Option = 0x102,
	kATUIKeyScanCode_Break = 0x103,
	kATUIKeyScanCodeLast = 0x103
};
#endif
