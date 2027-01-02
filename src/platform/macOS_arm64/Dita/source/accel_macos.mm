#include <vd2/Dita/accel.h>
#include <vd2/Dita/accelformat.h>
#include <vd2/Dita/accel_macos.h>
#include <Carbon/Carbon.h>
#include <algorithm>
#include <iterator>

uint32 VDUIGetVirtualKeyForMacKey(uint32 code,bool& extended) {
	extended=false;
	switch(code) {
		case 0x00:return 'A'; case 0x01:return 'S'; case 0x02:return 'D'; case 0x03:return 'F'; case 0x04:return 'H'; case 0x05:return 'G'; case 0x06:return 'Z'; case 0x07:return 'X'; case 0x08:return 'C'; case 0x09:return 'V'; case 0x0B:return 'B';
		case 0x0C:return 'Q'; case 0x0D:return 'W'; case 0x0E:return 'E'; case 0x0F:return 'R'; case 0x10:return 'Y'; case 0x11:return 'T'; case 0x1F:return 'O'; case 0x20:return 'U'; case 0x22:return 'I'; case 0x23:return 'P'; case 0x25:return 'L'; case 0x26:return 'J'; case 0x28:return 'K'; case 0x2D:return 'N'; case 0x2E:return 'M';
		case 0x12:return '1'; case 0x13:return '2'; case 0x14:return '3'; case 0x15:return '4'; case 0x16:return '6'; case 0x17:return '5'; case 0x19:return '9'; case 0x1A:return '7'; case 0x1C:return '8'; case 0x1D:return '0';
		case 0x18:return 0xBB; case 0x1B:return 0xBD; case 0x1E:return 0xDD; case 0x21:return 0xDB; case 0x27:return 0xDE; case 0x29:return 0xBA; case 0x2A:return 0xDC; case 0x2B:return 0xBC; case 0x2C:return 0xBF; case 0x2F:return 0xBE; case 0x32:return 0xC0;
		case 0x0A:return 0xE2; // ISO section key.
		case 0x5D:return 0xDC; // JIS Yen.
		case 0x5E:return 0xE2; // JIS Underscore.
		case 0x5F:return 0x6C; // JIS keypad comma.
		case 0x24:return 0x0D; case 0x30:return 0x09; case 0x31:return 0x20; case 0x33:return 0x08; case 0x35:return 0x1B;
		case 0x38:case 0x3C:return 0x10;
		case 0x3B:case 0x3E: extended=code==0x3E; return 0x11;
		case 0x3A:case 0x3D: extended=code==0x3D; return 0x12;
		case 0x37:return 0x5B; case 0x36:extended=true; return 0x5C;
		case 0x39:return 0x14;
		case 0x66:return 0x19; // JIS Eisu.
		case 0x68:return 0x15; // JIS Kana.
		case 0x7A:return 0x70; case 0x78:return 0x71; case 0x63:return 0x72; case 0x76:return 0x73; case 0x60:return 0x74; case 0x61:return 0x75; case 0x62:return 0x76; case 0x64:return 0x77; case 0x65:return 0x78; case 0x6D:return 0x79; case 0x67:return 0x7A; case 0x6F:return 0x7B;
		case 0x69:return 0x7C; case 0x6B:return 0x7D; case 0x71:return 0x7E; case 0x6A:return 0x7F; case 0x40:return 0x80; case 0x4F:return 0x81; case 0x50:return 0x82; case 0x5A:return 0x83;
		case 0x7B:extended=true; return 0x25; case 0x7C:extended=true; return 0x27; case 0x7D:extended=true; return 0x28; case 0x7E:extended=true; return 0x26;
		case 0x73:extended=true; return 0x24; case 0x77:extended=true; return 0x23; case 0x74:extended=true; return 0x21; case 0x79:extended=true; return 0x22; case 0x72:extended=true; return 0x2D; case 0x75:extended=true; return 0x2E;
		case 0x4C:extended=true; return 0x0D;
		case 0x41:return 0x6E; case 0x43:return 0x6A; case 0x45:return 0x6B; case 0x4B:return 0x6F; case 0x4E:return 0x6D;
		case 0x52:return 0x60; case 0x53:return 0x61; case 0x54:return 0x62; case 0x55:return 0x63; case 0x56:return 0x64; case 0x57:return 0x65; case 0x58:return 0x66; case 0x59:return 0x67; case 0x5B:return 0x68; case 0x5C:return 0x69;
		case 0x47:return 0x0C;
		default:return 0;
	}
}

namespace {
bool GetCurrentLayout(const UCKeyboardLayout **layout,TISInputSourceRef *source) {
	*source=TISCopyCurrentKeyboardLayoutInputSource();
	if(!*source) return false;
	CFDataRef data=(CFDataRef)TISGetInputSourceProperty(*source,kTISPropertyUnicodeKeyLayoutData);
	if(!data || !CFDataGetLength(data)) { CFRelease(*source); *source=nullptr; return false; }
	*layout=(const UCKeyboardLayout *)CFDataGetBytePtr(data);
	if(!*layout) { CFRelease(*source); *source=nullptr; return false; }
	return true;
}
UInt32 CarbonModifierState(uint32 modifiers) {
	UInt32 state=0;
	if(modifiers&VDUIAccelerator::kModShift) state|=(1u<<shiftKeyBit);
	if(modifiers&VDUIAccelerator::kModCtrl) state|=(1u<<controlKeyBit);
	if(modifiers&VDUIAccelerator::kModAlt) state|=(1u<<optionKeyBit);
	return state>>8;
}
bool TranslateHostKey(const UCKeyboardLayout *layout,uint16 keyCode,uint32 modifiers,uint16& character) {
	UInt32 deadState=0; UniChar output[8]={}; UniCharCount length=0;
	const OSStatus status=UCKeyTranslate(layout,keyCode,kUCKeyActionDown,CarbonModifierState(modifiers),LMGetKbdType(),kUCKeyTranslateNoDeadKeysMask,&deadState,(UniCharCount)std::size(output),&length,output);
	if(status!=noErr || length!=1 || !output[0] || (output[0]>=0xD800 && output[0]<=0xDFFF)) return false;
	character=output[0]; return true;
}
bool IsInvalidCharacter(uint32 character) {
	return !character || character>0xFFFF || (character>=0xD800 && character<=0xDFFF);
}
bool NameForVirtualKey(const VDUIAccelerator& accel,VDStringW& output) {
	const uint32 vk=accel.mVirtKey;
	if(!vk) return false;
	switch(vk) {
		case 0x08:output+=L"Delete"; return true; case 0x09:output+=L"Tab"; return true; case 0x0D:output+=accel.mModifiers&VDUIAccelerator::kModExtended ? L"Keypad Enter" : L"Return"; return true; case 0x10:output+=L"Shift"; return true; case 0x11:output+=L"Control"; return true; case 0x12:output+=L"Option"; return true; case 0x14:output+=L"Caps Lock"; return true; case 0x1B:output+=L"Escape"; return true; case 0x20:output+=L"Space"; return true;
		case 0x21:output+=L"Page Up"; return true; case 0x22:output+=L"Page Down"; return true; case 0x23:output+=L"End"; return true; case 0x24:output+=L"Home"; return true; case 0x25:output+=L"Left"; return true; case 0x26:output+=L"Up"; return true; case 0x27:output+=L"Right"; return true; case 0x28:output+=L"Down"; return true; case 0x2D:output+=L"Insert"; return true; case 0x2E:output+=L"Forward Delete"; return true;
		case 0x5B:output+=L"Left Command"; return true; case 0x5C:output+=L"Right Command"; return true;
		case 0x6A:output+=L"Keypad *"; return true; case 0x6B:output+=L"Keypad +"; return true; case 0x6C:output+=L"Keypad ,"; return true; case 0x6D:output+=L"Keypad -"; return true; case 0x6E:output+=L"Keypad ."; return true; case 0x6F:output+=L"Keypad /"; return true;
		default:break;
	}
	if(vk>=0x70 && vk<=0x83) { output.append_sprintf(L"F%u",(unsigned)(vk-0x6F)); return true; }
	if(vk>='A' && vk<='Z') { output+=(wchar_t)vk; return true; }
	if(vk>='0' && vk<='9') { output+=(wchar_t)vk; return true; }
	const uint8 extended=(accel.mModifiers&VDUIAccelerator::kModExtended)!=0;
	const UCKeyboardLayout *layout=nullptr; TISInputSourceRef source=nullptr;
	if(!GetCurrentLayout(&layout,&source)) return false;
	bool found=false;
	for(uint16 code=0;code<128 && !found;++code) {
		bool keyExtended=false;
		if(VDUIGetVirtualKeyForMacKey(code,keyExtended)!=vk || keyExtended!=bool(extended)) continue;
		uint16 character=0;
		if(TranslateHostKey(layout,code,0,character)) {
			if(character>='a' && character<='z') character-=('a'-'A');
			output+=(wchar_t)character; found=true;
		}
	}
	CFRelease(source);
	return found;
}
}

void VDUIGetAcceleratorString(const VDUIAccelerator& accel,VDStringW& output) {
	VDUIFormatAccelerator(accel,output,[](const VDUIAccelerator& key,VDStringW& name) { NameForVirtualKey(key,name); });
}

bool VDUIGetVkAcceleratorForChar(VDUIAccelerator& accel,wchar_t character) {
	const uint32 codePoint=(uint32)character;
	if(IsInvalidCharacter(codePoint)) return false;
	const UCKeyboardLayout *layout=nullptr; TISInputSourceRef source=nullptr;
	if(!GetCurrentLayout(&layout,&source)) return false;
	VDUIAccelerator result{};
	bool found=false;
	for(uint32 modifiers=0;modifiers<8 && !found;++modifiers) {
		for(uint16 code=0;code<128;++code) {
			uint16 translated=0;
			if(!TranslateHostKey(layout,code,modifiers,translated) || translated!=codePoint) continue;
			bool extended=false;
			const uint32 virtualKey=VDUIGetVirtualKeyForMacKey(code,extended);
			if(!virtualKey) continue;
			result.mVirtKey=virtualKey;
			result.mModifiers=modifiers|(extended ? VDUIAccelerator::kModExtended : 0);
			found=true; break;
		}
	}
	CFRelease(source);
	if(!found) return false;
	accel=result;
	return true;
}

bool VDUIGetCharAcceleratorForVk(VDUIAccelerator& accel) {
	if(accel.mModifiers&VDUIAccelerator::kModCooked) return true;
	if(!accel.mVirtKey) return false;
	const UCKeyboardLayout *layout=nullptr; TISInputSourceRef source=nullptr;
	if(!GetCurrentLayout(&layout,&source)) return false;
	uint16 character=0;
	bool found=false;
	for(uint16 code=0;code<128;++code) {
		bool extended=false;
		if(VDUIGetVirtualKeyForMacKey(code,extended)!=accel.mVirtKey || extended!=bool(accel.mModifiers&VDUIAccelerator::kModExtended)) continue;
		if(TranslateHostKey(layout,code,accel.mModifiers,character)) { found=true; break; }
	}
	CFRelease(source);
	if(!found || IsInvalidCharacter(character)) return false;
	accel.mVirtKey=character;
	accel.mModifiers=VDUIAccelerator::kModCooked;
	return true;
}
